/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LootRollAction.h"

#include <optional>

#include "Event.h"
#include "Group.h"
#include "ItemUsageValue.h"
#include "LootAction.h"
#include "ObjectMgr.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"

bool LootRollAction::MustWaitForPlayer(Group* group, Roll const* roll)
{
    // The bot votes before the roll ends (after 60 seconds).
    constexpr uint32 TIME_TO_VOTE = 15 * IN_MILLISECONDS;
    if (!sPlayerbotAIConfig.LootRollWaitForPlayer || !botAI->HasGameClientMaster() ||
        !group->IsMember(botAI->GetMaster()->GetGUID()))
    {
        return false;
    }

    auto const vote = roll->playerVote.find(botAI->GetMaster()->GetGUID());
    return vote != roll->playerVote.end() && vote->second == NOT_EMITED_YET && roll->GetTimeLeft() > TIME_TO_VOTE;
}

bool LootRollAction::Execute(Event event)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    // The rolls of the group are shared with members on other maps. There is seldom something to roll for, so the bot
    // goes on with something else.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return false;
    }

    // "roll need [item]" and so on
    std::string const order = event.GetSource() == "roll" ? event.getParam() : "";
    ItemIds const orderedItems = chat->parseItems(order);
    std::optional<RollVote> orderedVote;
    for (auto const& [name, vote] :
         {std::pair{"need", NEED}, std::pair{"greed", GREED}, std::pair{"pass", PASS}, std::pair{"de", DISENCHANT}})
    {
        if (order.starts_with(name))
        {
            orderedVote = vote;
        }
    }

    std::vector<Roll const*> rolls = group->GetRolls();
    bool voted = false;
    for (Roll const* roll : rolls)
    {
        auto voteItr = roll->playerVote.find(bot->GetGUID());
        if (voteItr == roll->playerVote.end() || voteItr->second != NOT_EMITED_YET)
        {
            continue;
        }

        if (order.empty() ? MustWaitForPlayer(group, roll)
                          : !orderedItems.empty() && !orderedItems.contains(roll->itemid))
        {
            continue;
        }

        ObjectGuid guid = roll->itemGUID;
        uint32 itemId = roll->itemid;
        int32 randomProperty = 0;
        if (roll->itemRandomPropId)
        {
            randomProperty = roll->itemRandomPropId;
        }
        else if (roll->itemRandomSuffix)
        {
            randomProperty = -((int)roll->itemRandomSuffix);
        }

        RollVote vote = PASS;
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
        {
            continue;
        }

        std::string itemUsageParam;
        if (randomProperty != 0)
        {
            itemUsageParam = std::to_string(itemId) + "," + std::to_string(randomProperty);
        }
        else
        {
            itemUsageParam = std::to_string(itemId);
        }

        ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", itemUsageParam);

        // Armor Tokens are classed as MISC JUNK (Class 15, Subclass 0), luckily no other items I found have class bits
        // and epic quality.
        if (proto->Class == ITEM_CLASS_MISC && proto->SubClass == ITEM_SUBCLASS_JUNK &&
            proto->Quality == ITEM_QUALITY_EPIC)
        {
            if (CanBotUseToken(proto, bot))
            {
                vote = NEED;  // Eligible for "Need"
            }
            else
            {
                vote = GREED;  // Not eligible, so "Greed"
            }
        }
        else if (usage == ITEM_USAGE_DISENCHANT)
        {
            vote = sPlayerbotAIConfig.LootRollDisenchant ? DISENCHANT : GREED;
        }
        else
        {
            switch (proto->Class)
            {
                case ITEM_CLASS_WEAPON:
                case ITEM_CLASS_ARMOR:
                    if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE || usage == ITEM_USAGE_BAD_EQUIP)
                    {
                        if (!RollUniqueCheck(proto, bot))
                        {
                            vote = NEED;
                        }
                        else if (sPlayerbotAIConfig.LootRollDisenchant && CanBotDisenchant(proto, bot))
                        {
                            vote = DISENCHANT;
                        }
                        else
                        {
                            vote = GREED;
                        }
                    }
                    else if (usage != ITEM_USAGE_NONE)
                    {
                        vote = GREED;
                    }
                    break;
                case ITEM_CLASS_RECIPE:
                    if (!sPlayerbotAIConfig.LootRollRecipe)
                    {
                        vote = PASS;
                    }
                    else if (usage == ITEM_USAGE_SKILL)
                    {
                        vote = NEED;  // Bot can learn this recipe
                    }
                    else if (proto->Bonding != BIND_WHEN_PICKED_UP)
                    {
                        vote = GREED;  // BoE recipe bot can't learn - GREED for AH/trade
                    }
                    break;
                default:
                    if (StoreLootAction::IsLootAllowed(itemId, botAI))
                    {
                        vote = CalculateRollVote(proto, usage);
                    }
                    break;
            }
        }
        // As in cmangos: what does not fit in the bags would stay on the corpse, where nobody else may take it.
        if (ItemPosCountVec dest; (vote == NEED || vote == GREED) &&
                                  bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
        {
            vote = PASS;
        }

        if (vote == NEED)
        {
            if (sPlayerbotAIConfig.LootNeedRollLevel == 0)
            {
                vote = PASS;
            }
            else if (sPlayerbotAIConfig.LootNeedRollLevel == 1)
            {
                vote = GREED;
            }
        }
        else if (vote == GREED && !sPlayerbotAIConfig.LootGreedRollLevel)
        {
            vote = PASS;
        }

        // "keep need" and "keep greed"
        if (usage == ITEM_USAGE_FORCE_NEED || usage == ITEM_USAGE_FORCE_GREED)
        {
            vote = usage == ITEM_USAGE_FORCE_NEED ? NEED : GREED;
        }

        if (orderedVote)
        {
            vote = *orderedVote;
        }

        // A refused Need becomes Greed. A refused Disenchant follows LootGreedRollLevel.
        if (!roll->IsVoteAllowed(bot->GetGUID(), vote))
        {
            vote = (vote == NEED || sPlayerbotAIConfig.LootGreedRollLevel) ? GREED : PASS;
        }

        switch (group->GetLootMethod())
        {
            case MASTER_LOOT:
            case FREE_FOR_ALL:
                group->CountRollVote(bot->GetGUID(), guid, PASS);
                break;
            default:
                group->CountRollVote(bot->GetGUID(), guid, vote);
                break;
        }
        voted = true;
    }

    return voted;
}

RollVote LootRollAction::CalculateRollVote(ItemTemplate const* proto, ItemUsage usage)
{
    if (usage == ITEM_USAGE_NONE)
    {
        std::ostringstream out;
        out << proto->ItemId;
        usage = AI_VALUE2(ItemUsage, "item usage", out.str());
    }

    RollVote needVote = PASS;
    switch (usage)
    {
        case ITEM_USAGE_EQUIP:
        case ITEM_USAGE_REPLACE:
        case ITEM_USAGE_BAD_EQUIP:
            needVote = NEED;
            break;
        case ITEM_USAGE_SKILL:
        case ITEM_USAGE_USE:
        case ITEM_USAGE_AH:
        case ITEM_USAGE_BROKEN_AH:
        case ITEM_USAGE_BANK:
        case ITEM_USAGE_VENDOR:
            needVote = GREED;
            break;
        case ITEM_USAGE_KEEP:
            // An epic item that the bot of a player does not need, but may take.
            needVote = proto->Quality >= ITEM_QUALITY_EPIC ? GREED : PASS;
            break;
        case ITEM_USAGE_DISENCHANT:
            needVote = sPlayerbotAIConfig.LootRollDisenchant ? DISENCHANT : GREED;
            break;
        default:
            break;
    }

    return StoreLootAction::IsLootAllowed(proto->ItemId, GET_PLAYERBOT_AI(bot)) ? needVote : PASS;
}

bool CanBotUseToken(ItemTemplate const* proto, Player* bot)
{
    // Get the bitmask for the bot's class
    uint32 botClassMask = (1 << (bot->getClass() - 1));

    // Check if the bot's class is allowed to use the token
    if (proto->AllowableClass & botClassMask)
    {
        return true;  // Bot's class is eligible to use this token
    }

    return false;  // Bot's class cannot use this token
}

bool RollUniqueCheck(ItemTemplate const* proto, Player* bot)
{
    if (proto->HasFlag(ITEM_FLAG_UNIQUE_EQUIPPABLE) || proto->MaxCount == 1)
    {
        return (bot->GetItemCount(proto->ItemId, true) > 0);
    }

    return false;
}

bool CanBotDisenchant(ItemTemplate const* proto, Player* bot)
{
    // A DE win on an item without DisenchantID destroys it
    return proto->DisenchantID && proto->Bonding == BIND_WHEN_PICKED_UP && bot->HasSkill(SKILL_ENCHANTING) &&
           bot->GetSkillValue(SKILL_ENCHANTING) >= proto->RequiredDisenchantSkill;
}

bool RollAction::Execute(Event event)
{
    std::string link = event.getParam();

    if (link.empty())
    {
        bot->DoRandomRoll(1, 100);
        return false;
    }

    // From cmangos: for the open rolls of the group, all or only some items. "auto" = as the bot likes.
    for (char const* const order : {"need", "greed", "pass", "de", "auto"})
    {
        if (link == order || link.starts_with(std::string(order) + " "))
        {
            return botAI->DoSpecificAction("loot roll", Event("roll", link), true);
        }
    }

    // "roll 1 50" and "roll emote 1 50" (cmangos)
    std::istringstream words(link.starts_with("emote ") ? link.substr(6) : link);
    uint32 low = 0;
    uint32 high = 0;
    if (words >> low >> high)
    {
        constexpr uint32 MAX_ROLL = 10000;
        if (low <= high && high <= MAX_ROLL)
        {
            bot->DoRandomRoll(low, high);
        }

        return low <= high && high <= MAX_ROLL;
    }

    ItemIds itemIds = chat->parseItems(link);
    if (itemIds.empty())
    {
        return false;
    }
    uint32 itemId = *itemIds.begin();
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto)
    {
        return false;
    }

    if (RollUniqueCheck(proto, bot))
    {
        return false;
    }

    std::string itemUsageParam;
    itemUsageParam = std::to_string(itemId);

    ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", itemUsageParam);
    switch (proto->Class)
    {
        case ITEM_CLASS_WEAPON:
        case ITEM_CLASS_ARMOR:
            if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE || usage == ITEM_USAGE_BAD_EQUIP)
            {
                bot->DoRandomRoll(1, 100);
            }
    }
    return true;
}
