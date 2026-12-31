/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AuctionBuyAction.h"

#include <algorithm>
#include <unordered_set>

#include "AuctionHouseMgr.h"
#include "BudgetValues.h"
#include "CharacterCache.h"
#include "Event.h"
#include "GlyphHelpers.h"
#include "NewRpgHelpers.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "StatsWeightCalculator.h"

namespace
{
/// Which part of its money a bot can spend on it, as in cmangos.
NeedMoneyFor GetPurse(ItemUsage usage)
{
    switch (usage)
    {
        case ITEM_USAGE_EQUIP:
        case ITEM_USAGE_REPLACE:
        case ITEM_USAGE_BAD_EQUIP:
            return NeedMoneyFor::gear;
        case ITEM_USAGE_USE:
            return NeedMoneyFor::consumables;
        case ITEM_USAGE_SKILL:
        case ITEM_USAGE_DISENCHANT:
            return NeedMoneyFor::tradeskill;
        case ITEM_USAGE_AMMO:
            return NeedMoneyFor::ammo;
        case ITEM_USAGE_QUEST:
        case ITEM_USAGE_VENDOR:
        case ITEM_USAGE_AH:
            return NeedMoneyFor::anything;
        default:
            return NeedMoneyFor::none;
    }
}

/// Is this something to wear?
bool IsGear(ItemUsage usage)
{
    return GetPurse(usage) == NeedMoneyFor::gear;
}

/// Of no use to the bot, but a bargain when a vendor or somebody else pays more for it.
bool IsForResale(ItemUsage usage)
{
    return usage == ITEM_USAGE_VENDOR || usage == ITEM_USAGE_AH;
}

/// The core refuses these. A character of the same account that is online can buy, but there are enough others.
bool IsOwnOffer(Player* bot, AuctionOffer const& offer)
{
    uint32 const accountId = bot->GetSession()->GetAccountId();
    return offer.owner == bot->GetGUID() ||
           (offer.owner && sCharacterCache->GetCharacterAccountIdByGuid(offer.owner) == accountId);
}

/// What it costs to get this one: a bid, or to buy it at once.
uint32 GetLowestPrice(AuctionOffer const& offer)
{
    return offer.buyout ? std::min(offer.buyout, offer.nextBid) : offer.nextBid;
}
}  // namespace

Creature* AuctioneerAction::FindAuctioneer()
{
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest npcs"))
    {
        if (Creature* auctioneer = bot->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_AUCTIONEER))
        {
            return auctioneer;
        }
    }

    return nullptr;
}

void AuctioneerAction::PostItem(Creature* auctioneer, Item const* item, uint32 price)
{
    // Not less than a vendor pays, or somebody could earn with it.
    uint32 const lowest = std::min<uint32>(price, item->GetTemplate()->SellPrice * item->GetCount());
    uint32 const bid = std::max({1u, uint32(uint64(price) * 95 / 100), lowest});
    WorldPacket packet(CMSG_AUCTION_SELL_ITEM);
    packet << auctioneer->GetGUID() << uint32(1) << item->GetGUID() << item->GetCount() << bid << price
           << uint32(AhBot::OFFER_TIME / MINUTE);
    bot->GetSession()->HandleAuctionSellItem(packet);
}

void AuctioneerAction::PlaceBid(Creature* auctioneer, AuctionEntry const* auction, uint32 price)
{
    WorldPacket packet(CMSG_AUCTION_PLACE_BID);
    packet << auctioneer->GetGUID() << auction->Id << price;
    bot->GetSession()->HandleAuctionPlaceBid(packet);
}

bool AuctionBuyAction::isUseful()
{
    // The money of the bots and characters of a player is for the player.
    if (bot->IsInCombat() || botAI->HasGameClientMaster() || sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        return false;
    }

    // cmangos CanAHBuyValue. What is still in the mailbox counts nowhere.
    return !AI_VALUE(bool, "should repair") && !AI_VALUE(bool, "should sell") && !AI_VALUE(bool, "can get mail") &&
           AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::anything)) && FindAuctioneer();
}

bool AuctionBuyAction::Execute(Event /*event*/)
{
    constexpr uint32 MIN_AUCTIONS = 50;
    constexpr uint32 MAX_AUCTIONS = 250;

    AuctionHouseEntry const* house =
        AuctionHouseMgr::GetAuctionHouseEntryFromFactionTemplate(FindAuctioneer()->GetFaction());
    AuctionOffersPtr const offers = house ? sAhBot.GetOffers(AuctionHouseId(house->houseId)) : nullptr;
    // The first bot after the start asks for the list, and gets it a moment later.
    if (!offers)
    {
        return false;
    }

    std::vector<Pick> picks = ChooseFrom(*offers, urand(MIN_AUCTIONS, MAX_AUCTIONS));
    if (picks.empty())
    {
        return false;
    }

    // The auctions are shared with players on other maps.
    botAI->RunInWorldThread([picks = std::move(picks)](Player* bot)
                            { AuctionBuyAction(GET_PLAYERBOT_AI(bot)).Buy(picks); });
    return true;
}

std::vector<AuctionBuyAction::Pick> AuctionBuyAction::ChooseFrom(AuctionOffers const& offers, uint32 count)
{
    std::vector<Pick> picks;
    StatsWeightCalculator calculator(bot);
    calculator.SetItemSetBonus(false);
    AddNeeded(offers, picks);
    for (uint32 i = 0; i < count && !offers.all.empty(); ++i)
    {
        AuctionOffer const& offer = offers.all[urand(0, offers.all.size() - 1)];
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(offer.itemId);
        if (!proto || IsOwnOffer(bot, offer))
        {
            continue;
        }

        std::string const item = std::to_string(offer.itemId) + "," + std::to_string(offer.randomPropertyId);
        ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", item);
        NeedMoneyFor const purse = GetPurse(usage);
        uint32 const price = GetLowestPrice(offer);
        if (purse == NeedMoneyFor::none || ItemUsageValue::IsFreeSupply(botAI, proto, usage) ||
            price > AI_VALUE2(uint32, "free money for", uint32(purse)))
        {
            continue;
        }

        if (IsForResale(usage) && price >= sAhBot.GetResalePrice(proto, usage == ITEM_USAGE_AH) * offer.count)
        {
            continue;
        }

        // Some trinkets come in a stack, and the bot can wear one.
        if (IsGear(usage) && offer.count > 1)
        {
            continue;
        }

        double value = IsForResale(usage) ? 1000.0 : 1.0;
        if (IsGear(usage))
        {
            value = calculator.CalculateItem(offer.itemId, offer.randomPropertyId);
        }

        picks.push_back({offer.id, usage, value / (price + 1.0)});
    }

    return picks;
}

std::unordered_map<uint32, uint32> AuctionBuyAction::GetNeededItems()
{
    std::unordered_map<uint32, uint32> items = NewRpgHelpers::GetMissingQuestItems(bot);
    for (GlyphHelpers::WantedGlyph const& glyph : GlyphHelpers::GetMissing(botAI))
    {
        if (!bot->HasItemCount(glyph.itemId))
        {
            items.try_emplace(glyph.itemId, 1);
        }
    }

    return items;
}

void AuctionBuyAction::AddNeeded(AuctionOffers const& offers, std::vector<Pick>& picks)
{
    for (auto const& [itemId, needed] : GetNeededItems())
    {
        if (auto const found = offers.byItem.find(itemId); found != offers.byItem.end())
        {
            for (uint32 const index : found->second)
            {
                AuctionOffer const& offer = offers.all[index];
                if (!IsOwnOffer(bot, offer))
                {
                    picks.push_back({offer.id, ITEM_USAGE_QUEST,
                                     std::min(offer.count, needed) / (GetLowestPrice(offer) + 1.0), true});
                }
            }
        }
    }
}

bool AuctionBuyAction::IsSomethingForQuest(PlayerbotAI* botAI, std::unordered_map<uint32, uint32> const& items)
{
    AuctionOffersPtr const offers = sAhBot.GetOffers(AhBot::GetHouseOf(botAI->GetBot()));
    if (!offers)
    {
        return false;
    }

    AiObjectContext* context = botAI->GetAiObjectContext();
    uint32 const money = AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::anything));
    for (auto const& [itemId, count] : items)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        auto const found = offers->byItem.find(itemId);
        if (!proto || found == offers->byItem.end())
        {
            continue;
        }

        double const highest = sAhBot.GetHighestPrice(proto);
        for (uint32 const index : found->second)
        {
            if (AuctionOffer const& offer = offers->all[index]; offer.buyout && offer.buyout <= money &&
                                                                offer.buyout <= highest * offer.count &&
                                                                !IsOwnOffer(botAI->GetBot(), offer))
            {
                return true;
            }
        }
    }

    return false;
}

void AuctionBuyAction::Buy(std::vector<Pick> picks)
{
    constexpr uint32 MAX_PURCHASES = 10;
    // Below this part of the buyout price a bid is worth a try, one time out of two.
    constexpr float LOW_BID = 0.3f;

    Creature* auctioneer = FindAuctioneer();
    AuctionHouseObject* house = auctioneer ? sAuctionMgr->GetAuctionsMap(auctioneer->GetFaction()) : nullptr;
    if (!house)
    {
        return;
    }

    // The mail comes later, so the bot must remember what it bought now. Its open bids count too.
    uint32 purchases = 0;
    std::unordered_map<uint32, uint32> boughtItems;
    std::unordered_set<uint32> boughtSlots;
    auto const remember = [&](ItemTemplate const* proto, uint32 count)
    {
        ++purchases;
        boughtItems[proto->ItemId] += count;
        boughtSlots.insert(proto->InventoryType);
    };

    for (auto const& [id, auction] : house->GetAuctions())
    {
        if (auction->bidder == bot->GetGUID())
        {
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(auction->item_template))
            {
                remember(proto, auction->itemCount);
            }
        }
    }

    // What a quest needs can be in several small stacks.
    std::unordered_map<uint32, uint32> const neededItems = GetNeededItems();
    auto const isEnough = [&](Pick const& pick, ItemTemplate const* proto)
    {
        auto const bought = boughtItems.find(proto->ItemId);
        uint32 const count = bought != boughtItems.end() ? bought->second : 0;
        if (!pick.isNeeded)
        {
            return count > 0;
        }

        auto const needed = neededItems.find(proto->ItemId);
        return needed == neededItems.end() || count >= needed->second;
    };

    std::ranges::stable_sort(
        picks, [](Pick const& a, Pick const& b) { return a.isNeeded != b.isNeeded ? a.isNeeded : a.worth > b.worth; });
    for (Pick const& pick : picks)
    {
        if (purchases >= MAX_PURCHASES)
        {
            break;
        }

        AuctionEntry const* auction = house->GetAuction(pick.auctionId);
        ItemTemplate const* proto = auction ? sObjectMgr->GetItemTemplate(auction->item_template) : nullptr;
        if (!proto || !auction->itemCount || auction->owner == bot->GetGUID() || auction->bidder == bot->GetGUID())
        {
            continue;
        }

        if (isEnough(pick, proto) || (IsGear(pick.usage) && boughtSlots.contains(proto->InventoryType)))
        {
            continue;
        }

        uint32 const purse = uint32(GetPurse(pick.usage));
        uint32 const money = std::min(bot->GetMoney(), AI_VALUE2(uint32, "free money for", purse));
        uint32 const nextBid = auction->bid ? auction->bid + auction->GetAuctionOutBid() : auction->startbid;
        // Not in cmangos: on the auction of a player no bid. AhBot leaves it alone then, and would have paid more.
        bool const isFromBot = AhBot::IsFromBot(auction->owner);
        // A quest does not wait until the auction ends.
        bool const isLow = isFromBot && !pick.isNeeded && nextBid < auction->buyout * LOW_BID && urand(0, 1);
        bool const isBid = !auction->buyout || IsForResale(pick.usage) || auction->buyout > money || isLow;
        if (isBid && !isFromBot)
        {
            continue;
        }

        uint32 const price = isBid ? nextBid : auction->buyout;
        // Not in cmangos: with no limit a player could sell one piece of ore for all the money of the bots.
        double const highest = IsForResale(pick.usage) ? sAhBot.GetResalePrice(proto, pick.usage == ITEM_USAGE_AH)
                                                       : sAhBot.GetHighestPrice(proto);
        ItemPosCountVec dest;
        if (!price || price > money || price > highest * auction->itemCount ||
            bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, proto->ItemId, auction->itemCount) != EQUIP_ERR_OK)
        {
            continue;
        }

        LOG_DEBUG("playerbots", "[Auction] {} (level {}) {} {} x{} for {} copper, usage {}", bot->GetName(),
                  bot->GetLevel(), isBid ? "bids on" : "buys", proto->Name1, auction->itemCount, price,
                  uint32(pick.usage));
        remember(proto, auction->itemCount);
        // The auction is gone after this.
        PlaceBid(auctioneer, auction, price);
        RESET_AI_VALUE2(uint32, "free money for", purse);
        // As in cmangos it does not always go on.
        if (!pick.isNeeded && !urand(0, 5))
        {
            break;
        }
    }
}
