/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GuildOrderActions.h"

#include <limits>

#include "AhBot.h"
#include "AuctionHouseMgr.h"
#include "BotEventCounter.h"
#include "BudgetValues.h"
#include "CraftValue.h"
#include "DatabaseEnv.h"
#include "GameObject.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "GuildOrderValues.h"
#include "ItemSourceMgr.h"
#include "Mail.h"
#include "NewRpgHelpers.h"
#include "ObjectAccessor.h"
#include "Playerbots.h"
#include "Timer.h"

bool GuildCraftOrderAction::isUseful()
{
    if (!bot->GetGuildId() || bot->IsInCombat() || bot->IsMounted() || bot->isMoving() || bot->IsInFlight() ||
        bot->IsNonMeleeSpellCast(false))
    {
        return false;
    }

    GuildOrderPtr const order = AI_VALUE(GuildOrderPtr, "guild order");
    return order && order->type == GuildOrderType::Craft && !GuildOrderHelpers::IsDone(bot, *order);
}

bool GuildCraftOrderAction::Execute(Event /*event*/)
{
    GuildOrderPtr const order = AI_VALUE(GuildOrderPtr, "guild order");
    uint32 const spellId = order ? GuildOrderHelpers::FindCraftSpell(botAI, order->itemId) : 0;
    return spellId && SpellToCraftValue::IsPossible(botAI, spellId) && Craft(spellId);
}

bool GuildShareItemAction::isUseful()
{
    return bot->GetGuildId() && !bot->IsInCombat() && AI_VALUE(GuildShareTarget, "guild share target").itemId;
}

bool GuildShareItemAction::Give(Player* giver, Player* receiver, Item* item, uint32 count)
{
    ItemPosCountVec dest;
    if (count == item->GetCount())
    {
        if (receiver->CanStoreItem(NULL_BAG, NULL_SLOT, dest, item) != EQUIP_ERR_OK)
        {
            return false;
        }

        giver->MoveItemFromInventory(item->GetBagSlot(), item->GetSlot(), true);
        receiver->MoveItemToInventory(dest, item, true, true);
    }
    else
    {
        uint32 const itemId = item->GetEntry();
        if (receiver->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count) != EQUIP_ERR_OK)
        {
            return false;
        }

        uint32 left = count;
        giver->DestroyItemCount(item, left, true);
        receiver->StoreNewItem(dest, itemId, true);
    }

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    giver->SaveInventoryAndGoldToDB(trans);
    receiver->SaveInventoryAndGoldToDB(trans);
    CharacterDatabase.CommitTransaction(trans);
    sBotEventCounter.Add(giver, BotEvent::ITEM_GIVEN);
    return true;
}

bool GuildShareItemAction::Execute(Event /*event*/)
{
    GuildShareTarget const target = AI_VALUE(GuildShareTarget, "guild share target");
    RESET_AI_VALUE(GuildShareTarget, "guild share target");
    Player* receiver = ObjectAccessor::GetPlayer(*bot, target.receiver);
    if (!receiver || !GET_PLAYERBOT_AI(receiver) || bot->GetTradeData() || receiver->GetTradeData())
    {
        return false;
    }

    for (Item* item : botAI->GetInventoryItems())
    {
        if (item->GetEntry() != target.itemId || !item->CanBeTraded())
        {
            continue;
        }

        uint32 const count = std::min(target.amount, item->GetCount());
        std::string const link = ChatHelper::FormatItem(item->GetTemplate(), count);
        if (!Give(bot, receiver, item, count))
        {
            return false;
        }

        LOG_DEBUG("playerbots", "[Guild] {} gives {} of item {} to {}", bot->GetName(), count, target.itemId,
                  receiver->GetName());
        GET_PLAYERBOT_AI(receiver)->TellMasterNoFacing("Got " + link + " from guild member " + bot->GetName());
        return true;
    }

    return false;
}

bool GuildAcceptQuestOrderAction::isUseful()
{
    if (!bot->GetGuildId() || bot->IsInCombat())
    {
        return false;
    }

    GuildOrderPtr const order = AI_VALUE(GuildOrderPtr, "guild order");
    return order && order->questId && !GuildOrderHelpers::IsDone(bot, *order) &&
           bot->GetQuestStatus(order->questId) == QUEST_STATUS_NONE;
}

bool GuildAcceptQuestOrderAction::Execute(Event /*event*/)
{
    GuildOrderPtr const order = AI_VALUE(GuildOrderPtr, "guild order");
    Quest const* quest = order ? sObjectMgr->GetQuestTemplate(order->questId) : nullptr;
    if (!quest || !bot->CanTakeQuest(quest, false))
    {
        return false;
    }

    GuidVector givers = AI_VALUE(GuidVector, "nearest npcs");
    GuidVector const objects = AI_VALUE(GuidVector, "nearest game objects");
    givers.insert(givers.end(), objects.begin(), objects.end());
    for (ObjectGuid const& guid : givers)
    {
        WorldObject* giver = ObjectAccessor::GetWorldObject(*bot, guid);
        if (!giver || !giver->hasQuest(order->questId) || !bot->CanInteractWithQuestGiver(giver))
        {
            continue;
        }

        if (!bot->SatisfyQuestLog(false))
        {
            NewRpgHelpers::CleanQuestLog(botAI);
        }

        if (!bot->CanAddQuest(quest, false))
        {
            return false;
        }

        TurnToObject(giver);
        bool const isAccepted = AcceptQuest(quest, guid);
        LOG_DEBUG("playerbots", "[Guild] {} takes quest {} for the guild: {}", bot->GetName(), order->questId,
                  isAccepted);
        // From here on it works on the quest.
        if (isAccepted && botAI->rpgInfo.GetStatus() == RPG_GUILD_ORDER)
        {
            botAI->rpgInfo.lastGuildOrder = 0;
            botAI->rpgInfo.ChangeToIdle();
        }

        return isAccepted;
    }

    return false;
}

bool GuildAuctionBuyAction::isUseful()
{
    constexpr uint32 SEARCH_INTERVAL = 10 * IN_MILLISECONDS;
    constexpr uint8 FULL_BAGS = 90;
    if (!bot->GetGuildId() || bot->IsInCombat() || bot->GetMoney() < 1 * SILVER ||
        (_lastSearch && GetMSTimeDiffToNow(_lastSearch) < SEARCH_INTERVAL))
    {
        return false;
    }

    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    return plan && !plan->shareList.empty() && AI_VALUE(uint8, "bag space") <= FULL_BAGS && FindAuctioneer() &&
           GuildOrderHelpers::CanSpendMoney(bot);
}

uint32 GuildAuctionBuyAction::CountInMail(uint32 itemId)
{
    uint32 count = 0;
    for (Mail const* mail : bot->GetMails())
    {
        if (mail->state != MAIL_STATE_DELETED)
        {
            for (MailItemInfo const& info : mail->items)
            {
                if (info.item_template == itemId)
                {
                    if (Item* item = bot->GetMItem(info.item_guid))
                    {
                        count += item->GetCount();
                    }
                }
            }
        }
    }

    return count;
}

// The items of the share list that the guild still needs, and the materials for those that the bot can make.
std::unordered_map<uint32, uint32> GuildAuctionBuyAction::GetNeededItems(GuildPlan const& plan)
{
    std::unordered_map<uint32, uint32> needed;
    auto const add = [&](uint32 itemId, uint32 amount)
    {
        uint32 const count = bot->GetItemCount(itemId) + CountInMail(itemId);
        if (count < amount)
        {
            needed[itemId] += amount - count;
        }
    };

    for (auto const& [itemId, deficit] : plan.deficits)
    {
        add(itemId, deficit);

        ItemRecipe const* recipe = sItemSourceMgr.GetRecipe(itemId);
        if (!recipe || !GuildOrderHelpers::FindCraftSpell(botAI, itemId))
        {
            continue;
        }

        uint32 const casts = (deficit + recipe->count - 1) / recipe->count;
        for (auto const& [material, count] : recipe->materials)
        {
            if (sItemSourceMgr.GetVendors(material).empty())
            {
                add(material, count * casts);
            }
        }
    }

    return needed;
}

// The auctions are shared with players on other maps.
bool GuildAuctionBuyAction::Execute(Event /*event*/)
{
    _lastSearch = getMSTime();
    botAI->RunInWorldThread([](Player* bot) { GuildAuctionBuyAction(GET_PLAYERBOT_AI(bot)).Buy(); });
    return true;
}

void GuildAuctionBuyAction::Buy()
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    Creature* auctioneer = FindAuctioneer();
    AuctionHouseObject* house = plan && auctioneer ? sAuctionMgr->GetAuctionsMap(auctioneer->GetFaction()) : nullptr;
    if (!house)
    {
        return;
    }

    std::unordered_map<uint32, uint32> const needed = GetNeededItems(*plan);
    if (needed.empty())
    {
        return;
    }

    // The cheapest piece, and first of what is ready.
    uint32 const money = std::min(bot->GetMoney(), AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::guild)));
    AuctionEntry const* best = nullptr;
    bool isBestReady = false;
    for (auto const& [id, auction] : house->GetAuctions())
    {
        auto const need = needed.find(auction->item_template);
        if (need == needed.end() || !auction->buyout || auction->buyout > money || !auction->itemCount ||
            auction->itemCount > need->second || auction->owner == bot->GetGUID())
        {
            continue;
        }

        // Not in cmangos: with no limit a player could sell one piece of ore for all the money of the bots.
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(auction->item_template);
        if (!proto || auction->buyout > sAhBot.GetHighestPrice(proto) * auction->itemCount)
        {
            continue;
        }

        bool const isReady = plan->deficits.contains(auction->item_template);
        bool const isCheaper =
            best && uint64(auction->buyout) * best->itemCount < uint64(best->buyout) * auction->itemCount;
        if (!best || (isReady && !isBestReady) || (isReady == isBestReady && isCheaper))
        {
            best = auction;
            isBestReady = isReady;
        }
    }

    ItemPosCountVec dest;
    if (!best || bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, best->item_template, best->itemCount) != EQUIP_ERR_OK)
    {
        return;
    }

    LOG_DEBUG("playerbots", "[Guild] {} buys {} of item {} for {} copper for the guild", bot->GetName(),
              best->itemCount, best->item_template, best->buyout);
    PlaceBid(auctioneer, best, best->buyout);
}

bool BuyGuildBankTabAction::isUseful()
{
    if (!bot->GetGuildId() || bot->GetMoney() < GuildOrderMgr::BANK_TAB_PRICE)
    {
        return false;
    }

    Guild const* guild = sGuildMgr->GetGuildById(bot->GetGuildId());
    return guild && guild->GetLeaderGUID() == bot->GetGUID() && GuildOrderMgr::MayUseBank(guild->GetId()) &&
           !sGuildOrderMgr.HasBankTab(guild->GetId());
}

bool BuyGuildBankTabAction::Execute(Event /*event*/)
{
    botAI->RunInWorldThread([](Player* bot) { sGuildOrderMgr.BuyBankTab(bot); });
    return true;
}
