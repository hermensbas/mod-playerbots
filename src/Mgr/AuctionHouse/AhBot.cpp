/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AhBot.h"

#include <algorithm>
#include <sstream>

#include "AuctionHouseSearcher.h"
#include "CharacterCache.h"
#include "Config.h"
#include "Containers.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Item.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "Random.h"
#include "RandomItemMgr.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "World.h"
#include "WorldSession.h"

namespace
{
    constexpr uint32 STEP_INTERVAL = IN_MILLISECONDS;
    constexpr uint32 AUCTIONS_PER_STEP = 50;
    constexpr uint32 LETTER_LIFETIME = 2;  // days

    std::string FormatPrice(uint32 copper)
    {
        std::ostringstream out;
        if (copper >= GOLD)
            out << copper / GOLD << " gold ";
        if (copper % GOLD >= SILVER)
            out << copper % GOLD / SILVER << " silver ";
        if (copper % SILVER)
            out << copper % SILVER << " copper ";

        std::string text = out.str();
        if (!text.empty())
            text.pop_back();

        return text;
    }
}

void AhBot::Initialize()
{
    _enabled = sConfigMgr->GetOption<bool>("Playerbots.AH.Enabled", true);
    _askForLowerPrice = sConfigMgr->GetOption<bool>("Playerbots.AH.SendMail", true);
    _passInterval = sConfigMgr->GetOption<uint32>("Playerbots.AH.UpdateInterval", 900);
    _money = sConfigMgr->GetOption<uint32>("Playerbots.AH.AlwaysAvailableMoney", 2000000);
    _buyMinInterval = sConfigMgr->GetOption<uint32>("Playerbots.AH.ItemBuyMinInterval", 600);
    _buyMaxInterval = sConfigMgr->GetOption<uint32>("Playerbots.AH.ItemBuyMaxInterval", 7200);
    _buyMaxInterval = std::max(_buyMinInterval, _buyMaxInterval);
    _stackReducePrice = std::max(1u, sConfigMgr->GetOption<uint32>("Playerbots.AH.StackReducePrice", 1000000));
    _bargainChance = sConfigMgr->GetOption<float>("Playerbots.AH.UnderPriceProbability", 0.05f);

    _offers.clear();
    if (!_enabled)
        return;

    sRandomItemMgr.InitRarity();

    uint32 const oldMSTime = getMSTime();
    _catalog.LoadConfig();
    _catalog.Load();
    LoadBots();
    StartPass();

    uint32 items = 0;
    for (AhCategory const& category : _catalog.GetCategories())
        items += category.items.size();

    LOG_INFO("server.loading", ">> Loaded {} items in {} categories and {} sellers for the auction houses in {} ms",
             items, _catalog.GetCategories().size(), _allianceBots.size() + _hordeBots.size(),
             GetMSTimeDiffToNow(oldMSTime));
}

void AhBot::LoadBots()
{
    _allianceBots.clear();
    _hordeBots.clear();
    if (sPlayerbotAIConfig.RandomBotAccounts.empty())
        return;

    std::ostringstream accounts;
    for (uint32 account : sPlayerbotAIConfig.RandomBotAccounts)
        accounts << (accounts.tellp() > 0 ? "," : "") << account;

    QueryResult result =
        CharacterDatabase.Query("SELECT guid, race FROM characters WHERE account IN ({})", accounts.str());
    if (!result)
        return;

    do
    {
        Field* fields = result->Fetch();
        ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(fields[0].Get<uint32>());
        auto& bots = Player::TeamIdForRace(fields[1].Get<uint8>()) == TEAM_ALLIANCE ? _allianceBots : _hordeBots;
        bots.push_back(guid);
    } while (result->NextRow());
}

std::vector<AuctionHouseId> AhBot::GetHouses()
{
    if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_AUCTION))
        return {AuctionHouseId::Neutral};

    return {AuctionHouseId::Alliance, AuctionHouseId::Horde, AuctionHouseId::Neutral};
}

char const* AhBot::GetHouseName(AuctionHouseId house)
{
    switch (house)
    {
        case AuctionHouseId::Alliance:
            return "Alliance";
        case AuctionHouseId::Horde:
            return "Horde";
        default:
            return "Neutral";
    }
}

bool AhBot::IsFromBot(ObjectGuid owner)
{
    uint32 const account = sCharacterCache->GetCharacterAccountIdByGuid(owner);
    return account && sPlayerbotAIConfig.IsInRandomAccountList(account);
}

ObjectGuid AhBot::GetRandomBot(AuctionHouseId house, ItemTemplate const* proto) const
{
    // Trade goods have no required level, but come from places for about 10 levels less than their item level.
    uint32 const level =
        proto->RequiredLevel ? proto->RequiredLevel : std::min(std::max(proto->ItemLevel, 11u) - 10, 70u);
    std::vector<ObjectGuid> const* bots = house == AuctionHouseId::Horde ? &_hordeBots : &_allianceBots;
    if (house == AuctionHouseId::Neutral && (_allianceBots.empty() || (!_hordeBots.empty() && urand(0, 1))))
        bots = &_hordeBots;

    if (bots->empty())
        return ObjectGuid::Empty;

    // The first one with the level, or the highest of some.
    CharacterCacheEntry const* found = nullptr;
    for (uint32 i = 0; i < 15 && (!found || found->Level < level); ++i)
    {
        CharacterCacheEntry const* bot =
            sCharacterCache->GetCharacterCacheByGuid(Acore::Containers::SelectRandomContainerElement(*bots));
        if (bot && (!found || bot->Level > found->Level))
            found = bot;
    }

    return found ? found->Guid : ObjectGuid::Empty;
}

// A small part of the work each second, because it all happens in the world update.
void AhBot::Update(uint32 diff)
{
    if (!_enabled)
        return;

    _timer += diff;
    if (_timer < STEP_INTERVAL)
        return;

    _timer = 0;
    for (uint32 i = 0; i < AUCTIONS_PER_STEP && !_offers.empty(); ++i)
    {
        AddAuction(_offers.back());
        _offers.pop_back();
    }

    time_t const now = GameTime::GetGameTime().count();
    if (!_offers.empty() || now < _nextPass)
        return;

    _nextPass = now + _passInterval;
    std::erase_if(_auctionBuyTimes, [now](auto const& entry) { return entry.second + 2 * DAY < now; });
    std::erase_if(_nextLetters, [now](auto const& entry) { return entry.second < now; });
    for (AuctionHouseId house : GetHouses())
    {
        BuyFromPlayers(house);
        PlanOffers(house);
    }

    Acore::Containers::RandomShuffle(_offers);
    LOG_INFO("playerbots", "Auction houses: {} new offers of bots", _offers.size());
}

void AhBot::PlanOffers(AuctionHouseId house)
{
    std::unordered_map<AhCategory const*, uint32> categoryCounts;
    std::unordered_map<uint32, uint32> itemCounts;
    auto const count = [&](uint32 itemId)
    {
        ++itemCounts[itemId];
        for (AhCategory const* category : _catalog.GetCategoriesOf(itemId))
            ++categoryCounts[category];
    };

    for (auto const& [auctionId, auction] : sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions())
        count(auction->item_template);

    uint32 const otherFaction = house == AuctionHouseId::Alliance ? ITEM_FLAG2_FACTION_HORDE
                                : house == AuctionHouseId::Horde  ? ITEM_FLAG2_FACTION_ALLIANCE
                                                                  : 0;
    for (AhCategory const& category : _catalog.GetCategories())
    {
        // Some categories have fewer items than auctions to fill.
        uint32 const tries = 2 * category.maxAuctions;
        for (uint32 i = 0; i < tries && categoryCounts[&category] < category.maxAuctions; ++i)
        {
            uint32 const itemId = Acore::Containers::SelectRandomContainerElement(category.items);
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
            if (!proto || (proto->Flags2 & otherFaction) || itemCounts[itemId] >= category.maxPerItem)
                continue;

            _offers.push_back({house, itemId, &category});
            count(itemId);
        }
    }
}

void AhBot::AddAuction(Offer const& offer) const
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(offer.itemId);
    AuctionHouseEntry const* houseEntry = AuctionHouseMgr::GetAuctionHouseEntryFromHouse(offer.house);
    ObjectGuid const owner = proto ? GetRandomBot(offer.house, proto) : ObjectGuid::Empty;
    if (!owner || !houseEntry)
        return;

    double price = _catalog.GetSellPrice(proto, *offer.category);
    uint32 stack = urand(1, _catalog.GetMaxStack(proto));
    if (price > _stackReducePrice)
        stack = std::max<uint32>(1, stack / uint32(price / _stackReducePrice));

    if (roll_chance_f(_bargainChance * 100))
        price = price * 100 / urand(100, 200);

    // A buyer must not earn money at the next vendor.
    uint32 const vendorPrice = stack * proto->SellPrice;
    uint32 const startBid = std::max(vendorPrice, AhCatalog::RoundPrice(stack * price));
    uint32 const buyout = std::max(startBid, AhCatalog::RoundPrice(stack * price * urand(100, 133) / 100));

    // Gives the item its random stats as well.
    Item* item = Item::CreateItem(offer.itemId, stack);
    if (!item)
        return;

    uint32 const minutes = urand(8 * 60, 24 * 60) * sWorld->getRate(RATE_AUCTION_TIME);

    AuctionEntry* auction = new AuctionEntry;
    auction->Id = sObjectMgr->GenerateAuctionID();
    auction->houseId = offer.house;
    auction->item_guid = item->GetGUID();
    auction->item_template = item->GetEntry();
    auction->itemCount = item->GetCount();
    auction->owner = owner;
    auction->startbid = startBid;
    auction->bid = 0;
    auction->buyout = buyout;
    auction->expire_time = GameTime::GetGameTime().count() + minutes * MINUTE;
    auction->deposit = 0;
    auction->auctionHouseEntry = houseEntry;

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    item->SaveToDB(trans);
    auction->SaveToDB(trans);
    CharacterDatabase.CommitTransaction(trans);

    // The search needs the item when it learns about the auction.
    sAuctionMgr->AddAItem(item);
    sAuctionMgr->GetAuctionsMapByHouseId(offer.house)->AddAuction(auction);
}

void AhBot::BuyFromPlayers(AuctionHouseId house)
{
    struct Offered
    {
        ObjectGuid owner;
        double bid;     // for one piece
        double buyout;
    };

    AuctionHouseObject* auctionHouse = sAuctionMgr->GetAuctionsMapByHouseId(house);
    std::unordered_map<uint32, std::vector<Offered>> offeredItems;
    std::vector<AuctionEntry*> auctions;
    int64 money = _money;
    for (auto const& [auctionId, auction] : auctionHouse->GetAuctions())
    {
        double const count = std::max(auction->itemCount, 1u);
        offeredItems[auction->item_template].push_back(
            {auction->owner, std::max(auction->bid, auction->startbid) / count, auction->buyout / count});

        if (auction->bidder && IsFromBot(auction->bidder))
            money -= auction->bid;
        else if (!IsFromBot(auction->owner))
            auctions.push_back(auction);
    }

    std::sort(auctions.begin(), auctions.end(), [](AuctionEntry const* a, AuctionEntry const* b)
              { return a->startbid != b->startbid ? a->startbid < b->startbid : a->buyout < b->buyout; });

    time_t const now = GameTime::GetGameTime().count();
    for (AuctionEntry* auction : auctions)
    {
        Item const* item = sAuctionMgr->GetAItem(auction->item_guid);
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto || !item->GetCount() || !sCharacterCache->GetCharacterAccountIdByGuid(auction->owner))
            continue;

        AhCategory const* category = nullptr;
        double price = 0;
        for (AhCategory const* candidate : _catalog.GetCategoriesOf(proto->ItemId))
        {
            if (candidate->buyOnlyRare && proto->Quality < ITEM_QUALITY_RARE)
                continue;

            double const candidatePrice = _catalog.GetBuyPrice(proto, *candidate);
            if (candidatePrice > price)
            {
                price = candidatePrice;
                category = candidate;
            }
        }

        ObjectGuid const bot = category ? GetRandomBot(house, proto) : ObjectGuid::Empty;
        if (!bot)
            continue;

        uint32 const count = item->GetCount();
        double const worth = price * count;
        double const limit = worth * urand(100, 133) / 100;
        uint32 const minBid =
            auction->bid ? auction->bid + AuctionEntry::CalculateAuctionOutBid(auction->bid) : auction->startbid;
        if (minBid > limit)
        {
            AskForLowerPrice(auction, bot, limit);
            continue;
        }

        // Another seller can be cheaper.
        double cheapestBid = 0;
        double cheapestBuyout = 0;
        for (Offered const& other : offeredItems[auction->item_template])
        {
            if (other.owner == auction->owner)
                continue;

            if (other.bid && (!cheapestBid || other.bid * count < cheapestBid))
                cheapestBid = other.bid * count;

            if (other.buyout && (!cheapestBuyout || other.buyout * count < cheapestBuyout))
                cheapestBuyout = other.buyout * count;
        }

        if (cheapestBid && cheapestBid < minBid)
        {
            if (!auction->bid)
                AskForLowerPrice(auction, bot, cheapestBid);

            continue;
        }

        if (minBid > money || now < GetBuyTime(auction, category, minBid / limit))
            continue;

        uint32 const bid = minBid + urand(0, uint32(worth / 10));
        bool const isBuyoutFair = auction->buyout && auction->buyout <= bid + worth / 4 && auction->buyout <= money &&
                                  !(cheapestBuyout && cheapestBuyout < auction->buyout);
        if (!isBuyoutFair && auction->buyout && bid >= auction->buyout)
            continue;

        money -= isBuyoutFair ? auction->buyout : bid;
        if (isBuyoutFair)
            BuyOut(auctionHouse, auction, bot);
        else
            PlaceBid(auction, bot, bid);
    }
}

// Players see that somebody takes some time, and does not empty a category at once.
time_t AhBot::GetBuyTime(AuctionEntry const* auction, AhCategory const* category, double priceLevel)
{
    auto const [itr, isNew] = _auctionBuyTimes.try_emplace(auction->Id, 0);
    if (!isNew)
        return itr->second;

    time_t const now = GameTime::GetGameTime().count();
    time_t& categoryTime = _categoryBuyTimes[category->name];
    time_t& itemTime = _itemBuyTimes[auction->item_template];
    categoryTime = std::max(categoryTime, now) + time_t(urand(_buyMinInterval, _buyMaxInterval) * priceLevel);
    itemTime = std::max(itemTime, now) + time_t(urand(_buyMinInterval, _buyMaxInterval) * priceLevel /
                                                _catalog.GetRarityMultiplier(auction->item_template));
    itr->second = std::max(categoryTime, itemTime);
    return itr->second;
}

void AhBot::ReturnMoneyToBidder(AuctionEntry* auction, ObjectGuid bot, uint32 bid, CharacterDatabaseTransaction trans)
{
    if (!auction->bidder)
        return;

    // The core can only tell the old bidder about a new one that is online.
    if (Player* bidder = ObjectAccessor::FindConnectedPlayer(auction->bidder))
        bidder->GetSession()->SendAuctionBidderNotification(uint32(auction->GetHouseId()), auction->Id, bot, bid,
            AuctionEntry::CalculateAuctionOutBid(auction->bid), auction->item_template);

    sAuctionMgr->SendAuctionOutbiddedMail(auction, bid, nullptr, trans, false);
}

void AhBot::PlaceBid(AuctionEntry* auction, ObjectGuid bot, uint32 bid)
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    ReturnMoneyToBidder(auction, bot, bid, trans);
    auction->bidder = bot;
    auction->bid = bid;
    sAuctionMgr->GetAuctionHouseSearcher()->UpdateBid(auction);

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPD_AUCTION_BID);
    stmt->SetData(0, bot.GetCounter());
    stmt->SetData(1, bid);
    stmt->SetData(2, auction->Id);
    trans->Append(stmt);
    CharacterDatabase.CommitTransaction(trans);

    LOG_DEBUG("playerbots", "Auction {}: bot {} bids {} for item {} x{}", auction->Id, bot.GetCounter(), bid,
              auction->item_template, auction->itemCount);
}

void AhBot::BuyOut(AuctionHouseObject* auctionHouse, AuctionEntry* auction, ObjectGuid bot)
{
    LOG_DEBUG("playerbots", "Auction {}: bot {} buys item {} x{} for {}", auction->Id, bot.GetCounter(),
              auction->item_template, auction->itemCount, auction->buyout);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    ReturnMoneyToBidder(auction, bot, auction->buyout, trans);
    auction->bidder = bot;
    auction->bid = auction->buyout;
    sAuctionMgr->SendAuctionSalePendingMail(auction, trans);
    sAuctionMgr->SendAuctionSuccessfulMail(auction, trans);
    sAuctionMgr->SendAuctionWonMail(auction, trans);
    sScriptMgr->OnAuctionSuccessful(auctionHouse, auction);
    auction->DeleteFromDB(trans);
    CharacterDatabase.CommitTransaction(trans);

    sAuctionMgr->RemoveAItem(auction->item_guid);
    auctionHouse->RemoveAuction(auction);
}

void AhBot::AskForLowerPrice(AuctionEntry const* auction, ObjectGuid bot, double price)
{
    if (!_askForLowerPrice)
        return;

    // Not a full mailbox for somebody with many auctions.
    time_t const now = GameTime::GetGameTime().count();
    auto const [nextLetter, isFirst] = _nextLetters.try_emplace(auction->owner, 0);
    if (!isFirst && now < nextLetter->second)
        return;

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(auction->item_template);
    std::string name;
    if (!proto || !sCharacterCache->GetCharacterNameByGuid(bot, name))
        return;

    nextLetter->second = now + _buyMaxInterval;

    std::ostringstream body;
    body << "Hello,\n\nI see you posted " << proto->Name1;
    if (auction->itemCount > 1)
        body << " x" << auction->itemCount;
    body << " to the auction house and I really need that at the moment. Could you lower your price at least to "
         << FormatPrice(AhCatalog::RoundPrice(price)) << "? I'll buy it then.\n\nRegards,\n" << name << "\n";

    Player* owner = ObjectAccessor::FindConnectedPlayer(auction->owner);
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    MailDraft("AH Proposition: " + proto->Name1, body.str())
        .SendMailTo(trans, MailReceiver(owner, auction->owner.GetCounter()),
                    MailSender(MAIL_NORMAL, bot.GetCounter()), MAIL_CHECK_MASK_NONE, 0, LETTER_LIFETIME);
    CharacterDatabase.CommitTransaction(trans);
}

void AhBot::DeleteItem(AuctionEntry const* auction)
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    sAuctionMgr->RemoveAItem(auction->item_guid, true, &trans);
    CharacterDatabase.CommitTransaction(trans);
}

// The core removes them in its next update, within a minute.
uint32 AhBot::EndAuctions()
{
    uint32 ended = 0;
    _offers.clear();
    for (AuctionHouseId house : {AuctionHouseId::Alliance, AuctionHouseId::Horde, AuctionHouseId::Neutral})
        for (auto const& [auctionId, auction] : sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions())
            if (!auction->bidder && IsFromBot(auction->owner))
            {
                auction->expire_time = GameTime::GetGameTime().count();
                ++ended;
            }

    return ended;
}

std::vector<std::string> AhBot::GetStats() const
{
    std::vector<std::string> lines;
    for (AuctionHouseId house : GetHouses())
    {
        uint32 fromBots = 0;
        uint32 withBid = 0;
        auto const& auctions = sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions();
        for (auto const& [auctionId, auction] : auctions)
        {
            fromBots += IsFromBot(auction->owner);
            withBid += bool(auction->bidder);
        }

        lines.push_back(Acore::StringFormat("{} auction house: {} auctions of bots, {} of players, {} with a bid",
                                            GetHouseName(house), fromBots, auctions.size() - fromBots, withBid));
    }

    lines.push_back(Acore::StringFormat("{} offers of bots still to come, next check in {} seconds", _offers.size(),
        std::max<int64>(0, _nextPass - GameTime::GetGameTime().count())));
    return lines;
}

std::vector<std::string> AhBot::GetPrices(ItemTemplate const* proto) const
{
    std::vector<std::string> lines;
    for (AhCategory const* category : _catalog.GetCategoriesOf(proto->ItemId))
    {
        bool const canBuy = !category->buyOnlyRare || proto->Quality >= ITEM_QUALITY_RARE;
        lines.push_back(Acore::StringFormat("{}: {} auctions, {} per item. Bots ask {} and pay {}", category->name,
            category->maxAuctions, category->maxPerItem,
            FormatPrice(AhCatalog::RoundPrice(_catalog.GetSellPrice(proto, *category))),
            canBuy ? FormatPrice(AhCatalog::RoundPrice(_catalog.GetBuyPrice(proto, *category))) : "nothing"));
    }

    return lines;
}
