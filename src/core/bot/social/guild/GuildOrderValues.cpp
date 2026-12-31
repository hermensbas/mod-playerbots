/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildOrderValues.h"

#include <algorithm>

#include "Containers.h"
#include "CraftValue.h"
#include "GatherNodeMgr.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ItemSourceMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
constexpr uint32 MAX_PRIORITY = 4;
constexpr SkillType GATHER_SKILLS[] = {SKILL_HERBALISM, SKILL_MINING, SKILL_SKINNING};
constexpr SkillType CRAFT_SKILLS[] = {SKILL_ALCHEMY,   SKILL_BLACKSMITHING, SKILL_ENGINEERING,   SKILL_LEATHERWORKING,
                                      SKILL_TAILORING, SKILL_ENCHANTING,    SKILL_JEWELCRAFTING, SKILL_INSCRIPTION,
                                      SKILL_COOKING,   SKILL_FIRST_AID};

/// All items that are on the list for somebody.
std::unordered_set<uint32> GetSharedItems(GuildPlan const& plan)
{
    std::unordered_set<uint32> items;
    for (GuildShareEntry const& entry : plan.shareList)
    {
        items.insert(entry.itemId);
    }

    return items;
}
}  // namespace

uint32 GuildOrderHelpers::GetNeededFromBot(Player* bot, GuildPlan const& plan, uint32 itemId)
{
    auto const deficit = plan.deficits.find(itemId);
    uint32 const count = bot->GetItemCount(itemId);
    return deficit != plan.deficits.end() && deficit->second > count ? deficit->second - count : 0;
}

bool GuildOrderHelpers::NeedsForItself(Player* bot, uint32 itemId)
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    return plan && plan->sharedGoods.contains(itemId) &&
           std::any_of(
               plan->shareList.begin(), plan->shareList.end(), [bot, itemId](GuildShareEntry const& entry)
               { return entry.itemId == itemId && entry.IsFor(bot) && bot->GetItemCount(itemId) < entry.amount; });
}

bool GuildOrderHelpers::IsKept(PlayerbotAI* botAI, uint32 itemId)
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(botAI->GetBot());
    if (!plan)
    {
        return false;
    }

    if (plan->sharedGoods.contains(itemId))
    {
        return true;
    }

    // cmangos keeps only what is on the share list, and sells what an officer note asks for.
    auto const order = plan->orders.find(botAI->GetBot()->GetGUID());
    return order != plan->orders.end() && order->second->itemId == itemId;
}

bool GuildOrderHelpers::CanSpendMoney(Player* bot)
{
    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    Player const* leader = guild ? ObjectAccessor::FindConnectedPlayer(guild->GetLeaderGUID()) : nullptr;
    return leader && leader->GetSession()->GetSecurity() >= SEC_ADMINISTRATOR;
}

uint32 GuildOrderHelpers::FindCraftSpell(PlayerbotAI* botAI, uint32 itemId)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    for (uint32 const spellId : AI_VALUE(std::vector<uint32>, "craft spells"))
    {
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
            spellInfo && spellInfo->Effects[EFFECT_0].ItemType == itemId)
        {
            return spellId;
        }
    }

    return 0;
}

bool GuildOrderHelpers::IsDone(Player* bot, GuildOrder const& order)
{
    return order.amount && order.itemId && bot->GetItemCount(order.itemId) >= order.amount;
}

GuildOrderPtr GuildOrderValue::Calculate()
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    if (!plan)
    {
        return nullptr;
    }

    if (auto const order = plan->orders.find(bot->GetGUID()); order != plan->orders.end())
    {
        return order->second;
    }

    if (plan->shareList.empty())
    {
        return nullptr;
    }

    if (GuildOrderPtr order = FindCraftOrder(*plan))
    {
        return order;
    }

    if (GuildOrderPtr order = FindQuestOrder(*plan))
    {
        return order;
    }

    return FindFarmOrder(*plan);
}

// In cmangos the amount of an order is what is still missing, and it is compared with all that the bot has: a bot with
// some of them stops too early. Here the amount is always what the bot should have in the end.
GuildOrderPtr GuildOrderValue::FindCraftOrder(GuildPlan const& plan)
{
    std::vector<uint32> items;
    for (uint32 const itemId : GetSharedItems(plan))
    {
        if (uint32 const spellId = GuildOrderHelpers::GetNeededFromBot(bot, plan, itemId)
                                       ? GuildOrderHelpers::FindCraftSpell(botAI, itemId)
                                       : 0;
            spellId && AI_VALUE2(uint32, "has reagents for", spellId))
        {
            items.push_back(itemId);
        }
    }

    if (items.empty())
    {
        return nullptr;
    }

    std::shared_ptr<GuildOrder> order = std::make_shared<GuildOrder>();
    order->type = GuildOrderType::Craft;
    order->itemId = Acore::Containers::SelectRandomContainerElement(items);
    order->amount = plan.deficits.at(order->itemId);
    return order;
}

GuildOrderPtr GuildOrderValue::FindQuestOrder(GuildPlan const& plan)
{
    std::vector<std::shared_ptr<GuildOrder>> orders;
    for (GuildShareEntry const& entry : plan.shareList)
    {
        if (!entry.IsFor(bot) || bot->GetItemCount(entry.itemId) >= entry.amount ||
            !sItemSourceMgr.GetDrops(entry.itemId).empty() || GuildOrderHelpers::FindCraftSpell(botAI, entry.itemId))
        {
            continue;
        }

        for (uint32 const questId : sItemSourceMgr.GetRewardQuests(entry.itemId))
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            if (!quest || (bot->GetQuestStatus(questId) == QUEST_STATUS_NONE && !bot->CanTakeQuest(quest, false)))
            {
                continue;
            }

            std::shared_ptr<GuildOrder> order = std::make_shared<GuildOrder>();
            order->type = GuildOrderType::QuestReward;
            order->itemId = entry.itemId;
            order->amount = entry.amount;
            order->questId = questId;
            orders.push_back(std::move(order));
        }
    }

    return orders.empty() ? nullptr : Acore::Containers::SelectRandomContainerElement(orders);
}

std::unordered_map<uint32, uint32> GuildOrderValue::GetNeededGoods(GuildPlan const& plan)
{
    std::unordered_map<uint32, uint32> needed;
    for (uint32 const itemId : GetSharedItems(plan))
    {
        uint32 const amount = GuildOrderHelpers::GetNeededFromBot(bot, plan, itemId);
        if (!amount)
        {
            continue;
        }

        if (ItemRecipe const* recipe = sItemSourceMgr.GetRecipe(itemId))
        {
            uint32 const casts = (amount + recipe->count - 1) / recipe->count;
            for (auto const& [material, count] : recipe->materials)
            {
                needed[material] += count * casts;
            }
        }
        else
        {
            needed[itemId] += amount + bot->GetItemCount(itemId);
        }
    }

    std::erase_if(needed, [this](auto const& good) { return bot->GetItemCount(good.first) >= good.second; });
    return needed;
}

uint32 GuildOrderValue::GetFarmPriority(uint32 itemId)
{
    bool isFromNode = false;
    bool isFromMob = false;
    for (DropSource const& source : sItemSourceMgr.GetDrops(itemId))
    {
        if (!source.skillId)
        {
            isFromMob = true;
        }
        else if (botAI->HasSkill(SkillType(source.skillId)))
        {
            isFromNode = true;
        }
    }

    if (isFromNode)
    {
        return 0;
    }

    if (!isFromMob)
    {
        return MAX_PRIORITY;
    }

    bool const isForOwnSkill =
        std::any_of(std::begin(CRAFT_SKILLS), std::end(CRAFT_SKILLS), [&](SkillType skill)
                    { return botAI->HasSkill(skill) && sItemSourceMgr.IsMaterialOf(itemId, skill); });
    return isForOwnSkill ? 1 : 2;
}

GuildOrderPtr GuildOrderValue::FindFarmOrder(GuildPlan const& plan)
{
    auto const hasSkill = [this](SkillType skill) { return botAI->HasSkill(skill); };
    if (std::none_of(std::begin(GATHER_SKILLS), std::end(GATHER_SKILLS), hasSkill) &&
        std::none_of(std::begin(CRAFT_SKILLS), std::end(CRAFT_SKILLS), hasSkill))
    {
        return nullptr;
    }

    std::unordered_map<uint32, uint32> const needed = GetNeededGoods(plan);
    if (needed.empty())
    {
        return nullptr;
    }

    constexpr int32 AUCTION_CHANCE = 20;
    constexpr uint32 AUCTION_MONEY = 1 * SILVER;
    std::shared_ptr<GuildOrder> order = std::make_shared<GuildOrder>();
    if (bot->GetMoney() >= AUCTION_MONEY && roll_chance_i(AUCTION_CHANCE) && GuildOrderHelpers::CanSpendMoney(bot))
    {
        order->type = GuildOrderType::AuctionHouse;
    }
    else
    {
        order->type = GuildOrderType::Farm;
    }

    std::vector<uint32> best;
    uint32 bestPriority = MAX_PRIORITY;
    for (auto const& [itemId, amount] : needed)
    {
        uint32 const priority = order->type == GuildOrderType::Farm ? GetFarmPriority(itemId) : 0;
        if (priority < bestPriority)
        {
            bestPriority = priority;
            best.clear();
        }

        if (priority == bestPriority && priority < MAX_PRIORITY)
        {
            best.push_back(itemId);
        }
    }

    if (best.empty())
    {
        return nullptr;
    }

    order->itemId = Acore::Containers::SelectRandomContainerElement(best);
    order->amount = needed.at(order->itemId);
    return order;
}

std::vector<uint32> MissingReagentsValue::Calculate()
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    GuildOrderPtr const order = plan && !plan->shareList.empty() ? AI_VALUE(GuildOrderPtr, "guild order") : nullptr;
    if (!order || !GuildOrderHelpers::CanSpendMoney(bot))
    {
        return {};
    }

    std::unordered_set<uint32> all;
    std::unordered_set<uint32> forOrder;
    for (uint32 const itemId : GetSharedItems(*plan))
    {
        ItemRecipe const* recipe = sItemSourceMgr.GetRecipe(itemId);
        if (!recipe || !GuildOrderHelpers::GetNeededFromBot(bot, *plan, itemId) ||
            !GuildOrderHelpers::FindCraftSpell(botAI, itemId))
        {
            continue;
        }

        bool const isForOrder = itemId == order->itemId ||
                                std::any_of(recipe->materials.begin(), recipe->materials.end(),
                                            [&order](auto const& material) { return material.first == order->itemId; });
        for (auto const& [material, count] : recipe->materials)
        {
            if (bot->HasItemCount(material) || sItemSourceMgr.GetVendors(material).empty())
            {
                continue;
            }

            all.insert(material);
            if (isForOrder)
            {
                forOrder.insert(material);
            }
        }
    }

    std::unordered_set<uint32> const& missing = forOrder.empty() ? all : forOrder;
    return {missing.begin(), missing.end()};
}

GuildShareTarget GuildShareTargetValue::Calculate()
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    if (!plan || std::none_of(plan->shareList.begin(), plan->shareList.end(),
                              [this](GuildShareEntry const& entry) { return bot->HasItemCount(entry.itemId); }))
    {
        return {};
    }

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest friendly players"))
    {
        // Only to bots, as in cmangos: a player asks for it, or takes it from the bank.
        Player* member = ObjectAccessor::GetPlayer(*bot, guid);
        if (!member || member == bot || member->GetGuildId() != bot->GetGuildId() || !GET_PLAYERBOT_AI(member) ||
            IsSelfBot(member) || !member->IsAlive() || bot->GetDistance2d(member) > INTERACTION_DISTANCE)
        {
            continue;
        }

        for (GuildShareEntry const& entry : plan->shareList)
        {
            uint32 const own = bot->GetItemCount(entry.itemId);
            uint32 const others = member->GetItemCount(entry.itemId);
            if (!own || others >= entry.amount || !entry.IsFor(member))
            {
                continue;
            }

            uint32 amount = std::min(entry.amount - others, own);
            // When both need it, both get the same.
            if (entry.IsFor(bot))
            {
                if (own <= others + 1)
                {
                    continue;
                }

                amount = std::min(amount, own - (own + others) / 2);
            }

            return {guid, entry.itemId, amount};
        }
    }

    return {};
}
