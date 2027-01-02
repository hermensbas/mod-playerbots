/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "TradeStatusAction.h"
#include "AiObjectContext.h"
#include "CraftValue.h"
#include "Event.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "ObjectMgr.h"
#include "PlayerbotMgr.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "SetCraftAction.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TradeAction.h"
#include <algorithm>

namespace
{
/// Adds what one side gives in a trade: how many of each item, and which ones
void CollectTradeItems(TradeData* trade, std::map<uint32, uint32>& counts, GuidVector& guids)
{
    for (uint8 slot = 0; slot < TRADE_SLOT_TRADED_COUNT; ++slot)
    {
        if (Item* item = trade->GetItem(TradeSlots(slot)))
        {
            counts[item->GetEntry()] += item->GetCount();
            guids.push_back(item->GetGUID());
        }
    }
}

/// Is one of these items not with its owner any more?
bool HasGivenAway(Player* owner, GuidVector const& items)
{
    return std::ranges::any_of(items, [owner](ObjectGuid guid) { return !owner->GetItemByGuid(guid); });
}
}  // namespace

bool TradeStatusAction::Execute(Event event)
{
    if (IsSelfBot(bot))
    {
        return false;
    }

    if (!bot->GetSession())
    {
        return false;
    }

    Player* trader = bot->GetTrader();
    if (!trader)
    {
        return false;
    }

    // In cmangos the core ends a trade when one of the two goes away. Here it can go on over two maps, and what the
    // trader offers belongs to the thread of their map.
    if (!botAI->IsSafe(trader))
    {
        botAI->RunInWorldThread(
            [](Player* bot)
            {
                WorldPacket packet;
                bot->GetSession()->HandleCancelTradeOpcode(packet);
            });
        return false;
    }

    bool const traderIsGameClientPlayer = IsRealPlayer(trader) || IsSelfBot(trader);
    Player* master = GetMaster();

    // Bots refuse to trade with a person (whether active or using SelfBot) who is neither their
    // master nor a group member. Bot traders (other than SelfBots) are handled further down.
    // The things of a character of a player are only for its player.
    bool const isOwn = !sRandomPlayerbotMgr.IsRandomBot(bot) && !sRandomPlayerbotMgr.IsAddclassBot(bot);
    if (trader != master && traderIsGameClientPlayer &&
        (isOwn || !bot->GetGroup() || !bot->GetGroup()->IsMember(trader->GetGUID())))
    {
        bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_busy_now", "I'm kind of busy now", {}),
                     LANG_UNIVERSAL, trader);
        CancelTrade();
        return false;
    }

    if (sPlayerbotAIConfig.EnableRandomBotTrading == 0 &&
        (sRandomPlayerbotMgr.IsRandomBot(bot) || sRandomPlayerbotMgr.IsAddclassBot(bot)))
    {
        bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_disabled", "Trading is disabled", {}),
                     LANG_UNIVERSAL, trader);
        CancelTrade();
        return false;
    }

    // Bots also refuse their own master when ungrouped and security withholds full access.
    if ((!bot->GetGroup() || !bot->GetGroup()->IsMember(trader->GetGUID())) &&
        (trader != master || !botAI->GetSecurity()->CheckLevelFor(PLAYERBOT_SECURITY_ALLOW_ALL, true, master)) &&
        traderIsGameClientPlayer)
    {
        CancelTrade();
        return false;
    }

    WorldPacket p(event.getPacket());
    p.rpos(0);
    uint32 status;
    p >> status;

    if (status == TRADE_STATUS_TRADE_ACCEPT ||
        (status == TRADE_STATUS_BACK_TO_TRADE && trader->GetTradeData() && trader->GetTradeData()->IsAccepted()))
    {
        WorldPacket p;
        // The core counts an accept only when it echoes the partner's current offer version.
        uint32 const offerVersion = trader->GetTradeData() ? trader->GetTradeData()->GetServerStateIndex() : 0;
        p << offerVersion;

        uint32 discount = sRandomPlayerbotMgr.GetTradeDiscount(bot, trader);
        if (CheckTrade())
        {
            std::map<uint32, uint32> givenItemIds, takenItemIds;
            GuidVector givenItems, takenItems;
            CollectTradeItems(trader->GetTradeData(), givenItemIds, givenItems);
            CollectTradeItems(bot->GetTradeData(), takenItemIds, takenItems);

            uint32 const moneyBefore = bot->GetMoney();
            bot->GetSession()->HandleAcceptTradeOpcode(p);

            // The core also closes a trade that fails, such as with full bags. Then everybody still has their own
            // things.
            bool const isDone =
                !bot->GetTradeData() &&
                (bot->GetMoney() != moneyBefore || HasGivenAway(trader, givenItems) || HasGivenAway(bot, takenItems));
            if (!isDone)
            {
                sRandomPlayerbotMgr.SetTradeDiscount(bot, trader, discount);
                return false;
            }

            for (std::map<uint32, uint32>::iterator i = givenItemIds.begin(); i != givenItemIds.end(); ++i)
            {
                uint32 itemId = i->first;
                uint32 count = i->second;

                CraftData& craftData = AI_VALUE(CraftData&, "craft");
                if (!craftData.IsEmpty() && craftData.IsRequired(itemId))
                {
                    craftData.AddObtained(itemId, count);
                }
            }

            for (std::map<uint32, uint32>::iterator i = takenItemIds.begin(); i != takenItemIds.end(); ++i)
            {
                uint32 itemId = i->first;
                uint32 count = i->second;

                CraftData& craftData = AI_VALUE(CraftData&, "craft");
                if (!craftData.IsEmpty() && craftData.itemId == itemId)
                {
                    craftData.Crafted(count);
                }
            }

            return true;
        }
    }
    else if (status == TRADE_STATUS_BEGIN_TRADE)
    {
        if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, trader))
        {
            bot->SetFacingToObject(trader);
        }

        BeginTrade();
        return true;
    }
    else if (status == TRADE_STATUS_OPEN_WINDOW)
    {
        // The window is open now: place the items/gold the bot could not add
        // when it initiated the trade (matching the client's trade-show replay).
        if (TradeAction* tradeAction = dynamic_cast<TradeAction*>(botAI->GetAiObjectContext()->GetAction("trade")))
        {
            tradeAction->PlacePendingItems();
        }
        return true;
    }
    return false;
}

void TradeStatusAction::BeginTrade()
{
    Player* trader = bot->GetTrader();
    if (!trader)
    {
        return;
    }

    // The core only accepts CMSG_BEGIN_TRADE from the non-initiator side, and
    // ignores gold, items, and accepts until the window is open, even in bot-to-bot trades.
    WorldPacket p;
    bot->GetSession()->HandleBeginTradeOpcode(p);

    // The inventory listing is only meaningful for a real master.
    if (GET_PLAYERBOT_AI(trader) && !IsSelfBot(trader))
    {
        return;
    }

    CollectItemsVisitor visitor;
    IterateItems(&visitor);

    botAI->TellMaster("=== Inventory ===");
    TellItems(visitor.items);

    if (sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        uint32 discount = sRandomPlayerbotMgr.GetTradeDiscount(bot, botAI->GetMaster());
        if (discount)
        {
            std::ostringstream out;
            out << "Discount up to: " << chat->formatMoney(discount);
            botAI->TellMaster(out);
        }
    }
}

void TradeStatusAction::CancelTrade()
{
    WorldPacket p;
    bot->GetSession()->HandleCancelTradeOpcode(p);
}

// The trader can be another one than the master.
void TradeStatusAction::Tell(Player* trader, std::string const& text)
{
    if (trader == botAI->GetMaster())
    {
        botAI->TellMaster(text);
    }
    else
    {
        bot->Whisper(text, LANG_UNIVERSAL, trader);
    }
}

bool TradeStatusAction::CheckTrade()
{
    Player* trader = bot->GetTrader();
    if (!bot->GetTradeData() || !trader || !trader->GetTradeData())
    {
        return false;
    }

    if (!botAI->HasGameClientMaster() && GET_PLAYERBOT_AI(bot->GetTrader()) && !IsSelfBot(bot->GetTrader()))
    {
        for (uint32 slot = 0; slot < TRADE_SLOT_TRADED_COUNT; ++slot)
        {
            Item* item = bot->GetTradeData()->GetItem((TradeSlots)slot);
            if (item)
            {
                break;
            }
        }
        bool isGettingItem = false;
        for (uint32 slot = 0; slot < TRADE_SLOT_TRADED_COUNT; ++slot)
        {
            Item* item = trader->GetTradeData()->GetItem((TradeSlots)slot);
            if (item)
            {
                isGettingItem = true;
                break;
            }
        }

        if (isGettingItem)
        {
            if (bot->GetGroup() && bot->GetGroup()->IsMember(bot->GetTrader()->GetGUID()) &&
                botAI->HasGameClientMaster())
            {
                botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "trade_thank_you_player", "Thank you %player", {{"%player", bot->GetTrader()->GetName()}}));
            }
            else
            {
                bot->Say(PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_thank_you_player", "Thank you %player",
                                                                          {{"%player", bot->GetTrader()->GetName()}}),
                         (bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH));
            }
        }
        return isGettingItem;
    }

    uint32 accountId = bot->GetSession()->GetAccountId();
    if (!sPlayerbotAIConfig.IsInRandomAccountList(accountId))
    {
        int32 botItemsMoney = CalculateCost(bot, true);
        int32 botMoney = bot->GetTradeData()->GetMoney() + botItemsMoney;
        int32 playerItemsMoney = CalculateCost(trader, false);
        int32 playerMoney = trader->GetTradeData()->GetMoney() + playerItemsMoney;
        if (playerMoney || botMoney)
        {
            botAI->PlaySound(playerMoney < botMoney ? TEXT_EMOTE_SIGH : TEXT_EMOTE_THANK);
        }

        return true;
    }

    int32 botItemsMoney = CalculateCost(bot, true);
    int32 botMoney = bot->GetTradeData()->GetMoney() + botItemsMoney;
    int32 playerItemsMoney = CalculateCost(trader, false);
    int32 playerMoney = trader->GetTradeData()->GetMoney() + playerItemsMoney;
    if (botItemsMoney > 0 && sPlayerbotAIConfig.EnableRandomBotTrading == 2 &&
        (sRandomPlayerbotMgr.IsRandomBot(bot) || sRandomPlayerbotMgr.IsAddclassBot(bot)))
    {
        bot->Whisper(
            PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_selling_disabled", "Selling is disabled.", {}),
            LANG_UNIVERSAL, trader);
        return false;
    }
    if (playerItemsMoney && sPlayerbotAIConfig.EnableRandomBotTrading == 3 &&
        (sRandomPlayerbotMgr.IsRandomBot(bot) || sRandomPlayerbotMgr.IsAddclassBot(bot)))
    {
        bot->Whisper(
            PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_buying_disabled", "Buying is disabled.", {}),
            LANG_UNIVERSAL, trader);
        return false;
    }
    for (uint32 slot = 0; slot < TRADE_SLOT_TRADED_COUNT; ++slot)
    {
        Item* item = bot->GetTradeData()->GetItem((TradeSlots)slot);
        if (item && !item->GetTemplate()->SellPrice && !item->GetTemplate()->IsConjuredConsumable())
        {
            std::ostringstream out;
            Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault(
                             "trade_item_not_for_sale", "%item - This is not for sale",
                             {{"%item", chat->FormatItem(item->GetTemplate())}}));
            botAI->PlaySound(TEXT_EMOTE_NO);
            return false;
        }

        item = trader->GetTradeData()->GetItem((TradeSlots)slot);
        if (item)
        {
            std::ostringstream out;
            out << item->GetTemplate()->ItemId;
            if (int32 const suffix = item->GetItemRandomPropertyId())
            {
                out << "," << suffix;
            }

            ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", out.str());
            if ((botMoney && !item->GetTemplate()->BuyPrice) || usage == ITEM_USAGE_NONE)
            {
                std::ostringstream out;
                Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault(
                                 "trade_item_not_needed", "%item - I don't need this",
                                 {{"%item", chat->FormatItem(item->GetTemplate())}}));
                botAI->PlaySound(TEXT_EMOTE_NO);
                return false;
            }
        }
    }

    if (!botMoney && !playerMoney)
    {
        return true;
    }

    if (!botItemsMoney && !playerItemsMoney)
    {
        Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_no_items_error",
                                                                      "There are no items to trade", {}));
        return false;
    }

    int32 discount = (int32)sRandomPlayerbotMgr.GetTradeDiscount(bot, trader);
    int32 delta = playerMoney - botMoney;
    int32 moneyDelta = (int32)trader->GetTradeData()->GetMoney() - (int32)bot->GetTradeData()->GetMoney();
    bool success = false;
    if (delta < 0)
    {
        if (delta + discount >= 0)
        {
            if (moneyDelta < 0)
            {
                Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault(
                                 "trade_discount_buy_only", "You can use discount to buy items only", {}));
                botAI->PlaySound(TEXT_EMOTE_NO);
                return false;
            }
            success = true;
        }
    }
    else
    {
        success = true;
    }

    if (success)
    {
        sRandomPlayerbotMgr.AddTradeDiscount(bot, trader, delta);
        switch (urand(0, 4))
        {
            case 0:
                Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault(
                                 "trade_success_pleasure", "A pleasure doing business with you", {}));
                break;
            case 1:
                Tell(trader,
                     PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_success_fair_trade", "Fair trade", {}));
                break;
            case 2:
                Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_success_thanks", "Thanks", {}));
                break;
            case 3:
                Tell(trader, PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_success_off_with_you",
                                                                              "Off with you", {}));
                break;
        }

        botAI->PlaySound(TEXT_EMOTE_THANK);
        return true;
    }

    std::ostringstream out;
    Tell(trader,
         PlayerbotTextMgr::instance().GetBotTextOrDefault("trade_want_money_for_this", "I want %money for this",
                                                          {{"%money", chat->formatMoney(-(delta + discount))}}));
    botAI->PlaySound(TEXT_EMOTE_NO);
    return false;
}

int32 TradeStatusAction::CalculateCost(Player* player, bool sell)
{
    Player* trader = bot->GetTrader();
    TradeData* data = player->GetTradeData();
    if (!data)
    {
        return 0;
    }

    uint32 sum = 0;
    CraftData& craftData = AI_VALUE(CraftData&, "craft");
    uint32 paidPieces = craftData.IsEmpty() ? 0 : craftData.CountPieces();
    // An enchantment for the item in the last place: the bot pays the dust and the shards.
    if (SpellInfo const* spellInfo =
            player == bot && sell && data->GetSpell() ? sSpellMgr->GetSpellInfo(data->GetSpell()) : nullptr)
    {
        for (uint32 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (ItemTemplate const* reagent =
                    spellInfo->Reagent[i] > 0 ? sObjectMgr->GetItemTemplate(spellInfo->Reagent[i]) : nullptr)
            {
                sum += spellInfo->ReagentCount[i] * ItemUsageValue::GetSellPrice(bot, reagent);
            }
        }
    }

    for (uint32 slot = 0; slot < TRADE_SLOT_TRADED_COUNT; ++slot)
    {
        Item* item = data->GetItem((TradeSlots)slot);
        if (!item)
        {
            continue;
        }

        ItemTemplate const* proto = item->GetTemplate();
        if (!proto)
        {
            continue;
        }

        if (!craftData.IsEmpty())
        {
            if (player == trader && !sell && craftData.IsRequired(proto->ItemId))
            {
                continue;
            }

            if (player == bot && sell && craftData.itemId == proto->ItemId && paidPieces)
            {
                // The trader gave the materials for these. The others cost their full price.
                uint32 const pieces = std::min(item->GetCount(), paidPieces);
                paidPieces -= pieces;
                sum += pieces * SetCraftAction::GetCraftFee(craftData);
                sum += (item->GetCount() - pieces) * ItemUsageValue::GetSellPrice(bot, proto);
                continue;
            }
        }

        if (!sell)
        {
            std::string key = std::to_string(proto->ItemId);
            if (int32 const suffix = item->GetItemRandomPropertyId())
            {
                key += "," + std::to_string(suffix);
            }

            sum += item->GetCount() * ItemUsageValue::GetOffer(bot, proto, AI_VALUE2(ItemUsage, "item usage", key));
            continue;
        }

        sum += item->GetCount() * ItemUsageValue::GetSellPrice(bot, proto);
    }

    return sum;
}
