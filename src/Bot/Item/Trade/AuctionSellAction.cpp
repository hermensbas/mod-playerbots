/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AuctionSellAction.h"

#include <algorithm>
#include <unordered_map>

#include "BudgetValues.h"
#include "Creature.h"
#include "Playerbots.h"

bool AuctionSellAction::isUseful()
{
    // What the bots and characters of a player have is for the player.
    return !bot->IsInCombat() && !botAI->HasGameClientMaster() && !sRandomPlayerbotMgr.IsFreeAlt(bot) &&
           AI_VALUE(bool, "can ah sell") && FindAuctioneer();
}

bool AuctionSellAction::Execute(Event /*event*/)
{
    botAI->RunInWorldThread([](Player* bot) { AuctionSellAction(GET_PLAYERBOT_AI(bot)).Sell(); });
    return true;
}

void AuctionSellAction::Sell()
{
    Creature* auctioneer = FindAuctioneer();
    if (!auctioneer)
    {
        return;
    }

    // The same price for all stacks of an item: 75% to 100% of the usual one.
    std::unordered_map<uint32, double> prices;
    std::unordered_map<uint32, uint32> offers;
    std::vector<Item*> const items =
        AI_VALUE2(std::vector<Item*>, "inventory items", "usage " + std::to_string(ITEM_USAGE_AH));
    uint32 sold = 0;
    for (Item* item : items)
    {
        // The one before it can have changed that.
        ItemTemplate const* proto = item->GetTemplate();
        std::string const itemKey = std::to_string(proto->ItemId);
        RESET_AI_VALUE2(ItemUsage, "item usage", itemKey);
        if (AI_VALUE2(ItemUsage, "item usage", itemKey) != ITEM_USAGE_AH || !item->CanBeTraded() ||
            RepairCostValue::GetRepairCost(item) || !sAhBot.HasRoomFor(bot, proto, offers[proto->ItemId]))
        {
            continue;
        }

        auto const [price, isNew] = prices.try_emplace(proto->ItemId, 0.0);
        if (isNew)
        {
            price->second = std::max(sAhBot.GetUsualPrice(proto) * urand(75, 100) / 100, sAhBot.GetLowestPrice(proto));
        }

        // The rounding can make a few copper less of it.
        uint32 const count = item->GetCount();
        if (!PutUp(auctioneer, item, std::max(AhCatalog::RoundPrice(price->second * count), proto->SellPrice * count)))
        {
            break;
        }

        // As in cmangos it does not always go on, but with a lot to sell for longer.
        ++offers[proto->ItemId];
        ++sold;
        if (!urand(0, 5 + (items.size() - sold) / 10))
        {
            break;
        }
    }
}

bool AuctionSellAction::PutUp(Creature* auctioneer, Item* item, uint32 price)
{
    ItemTemplate const* proto = item->GetTemplate();
    uint32 const count = item->GetCount();
    uint32 const purse = uint32(NeedMoneyFor::ah);
    RESET_AI_VALUE2(uint32, "free money for", purse);
    if (AhBot::GetDeposit(bot, proto, count) > std::min(bot->GetMoney(), AI_VALUE2(uint32, "free money for", purse)))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Auction] {} (level {}) offers {} x{} for {} copper", bot->GetName(), bot->GetLevel(),
              proto->Name1, count, price);
    PostItem(auctioneer, item, price);
    return true;
}
