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
#include "ItemSourceMgr.h"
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
#include "WorldConfig.h"
#include "WorldSession.h"

namespace
{
// AhBot pays up to this part of its price, in percent.
constexpr uint32 MAX_PART_PAID = 133;

constexpr uint32 STEP_INTERVAL = IN_MILLISECONDS;
constexpr uint32 AUCTIONS_PER_STEP = 50;
constexpr uint32 LETTER_LIFETIME = 2;  // days

/// A price as text, such as "2 gold 5 silver".
std::string FormatPrice(uint32 copper)
{
    std::ostringstream out;
    if (copper >= GOLD)
    {
        out << copper / GOLD << " gold ";
    }
    if (copper % GOLD >= SILVER)
    {
        out << copper % GOLD / SILVER << " silver ";
    }
    if (copper % SILVER)
    {
        out << copper % SILVER << " copper ";
    }

    std::string text = out.str();
    if (!text.empty())
    {
        text.pop_back();
    }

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
    {
        return;
    }

    sRandomItemMgr.InitRarity();

    uint32 const oldMSTime = getMSTime();
    _catalog.LoadConfig();
    _catalog.Load();
    LoadBots();
    StartPass();

    uint32 items = 0;
    for (AhCategory const& category : _catalog.GetCategories())
    {
        items += category.items.size();
    }

    LOG_INFO("server.loading", ">> Loaded {} items in {} categories and {} sellers for the auction houses in {} ms",
             items, _catalog.GetCategories().size(), _allianceBots.size() + _hordeBots.size(),
             GetMSTimeDiffToNow(oldMSTime));
}

void AhBot::LoadBots()
{
    _allianceBots.clear();
    _hordeBots.clear();
    if (sPlayerbotAIConfig.RandomBotAccounts.empty())
    {
        return;
    }

    std::ostringstream accounts;
    for (uint32 account : sPlayerbotAIConfig.RandomBotAccounts)
    {
        accounts << (accounts.tellp() > 0 ? "," : "") << account;
    }

    QueryResult result =
        CharacterDatabase.Query("SELECT guid, race FROM characters WHERE account IN ({})", accounts.str());
    if (!result)
    {
        return;
    }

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
    {
        return {AuctionHouseId::Neutral};
    }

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

bool AhBot::IsMadeUp(AuctionEntry const* auction)
{
    return !auction->deposit && IsFromBot(auction->owner);
}

AuctionHouseId AhBot::GetHouseOf(Player const* bot)
{
    if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_AUCTION))
    {
        return AuctionHouseId::Neutral;
    }

    return bot->GetTeamId() == TEAM_ALLIANCE ? AuctionHouseId::Alliance : AuctionHouseId::Horde;
}

// AuctionHouseMgr::GetAuctionDeposit for OFFER_TIME, but for an item that the bot does not have yet.
uint32 AhBot::GetDeposit(Player const* bot, ItemTemplate const* proto, uint32 count)
{
    AuctionHouseEntry const* house = AuctionHouseMgr::GetAuctionHouseEntryFromHouse(GetHouseOf(bot));
    if (!house)
    {
        return 0;
    }

    constexpr uint32 PERIODS = OFFER_TIME / (12 * HOUR);
    constexpr double MIN_DEPOSIT = 100.0;
    double const deposit = CalculatePct(double(house->depositPercent), 3) * proto->SellPrice * count * PERIODS;
    return uint32(std::max(deposit, MIN_DEPOSIT) * sWorld->getFloatConfig(RATE_AUCTION_DEPOSIT));
}

// cmangos AreCurrentAHListingsTooCheap. There one offer is enough to keep all other bots away. Here they may have as
// many of an item as AhBot.
bool AhBot::HasRoomFor(Player const* bot, ItemTemplate const* proto, uint32 justNow)
{
    // Of the usual price. Bots ask for 75% to 100% of it.
    constexpr double TOO_CHEAP = 0.7;
    uint32 maxOffers = 1;
    for (AhCategory const* category : _catalog.GetCategoriesOf(proto->ItemId))
    {
        maxOffers = std::max(maxOffers, category->maxPerItem);
    }

    if (justNow >= maxOffers)
    {
        return false;
    }

    AuctionOffersPtr const offers = GetOffers(GetHouseOf(bot));
    if (!offers)
    {
        return true;
    }

    auto const found = offers->byItem.find(proto->ItemId);
    if (found == offers->byItem.end())
    {
        return true;
    }

    double const lowest = GetUsualPrice(proto) * TOO_CHEAP;
    uint32 fromBags = justNow;
    for (uint32 const index : found->second)
    {
        AuctionOffer const& offer = offers->all[index];
        fromBags += offer.isFromBags;
        if (fromBags >= maxOffers || (offer.buyout && offer.buyout < lowest * offer.count))
        {
            return false;
        }
    }

    return true;
}

ObjectGuid AhBot::GetRandomBot(AuctionHouseId house, ItemTemplate const* proto) const
{
    // Trade goods have no required level, but come from places for about 10 levels less than their item level.
    uint32 const level =
        proto->RequiredLevel ? proto->RequiredLevel : std::min(std::max(proto->ItemLevel, 11u) - 10, 70u);
    std::vector<ObjectGuid> const* bots = house == AuctionHouseId::Horde ? &_hordeBots : &_allianceBots;
    if (house == AuctionHouseId::Neutral && (_allianceBots.empty() || (!_hordeBots.empty() && urand(0, 1))))
    {
        bots = &_hordeBots;
    }

    if (bots->empty())
    {
        return ObjectGuid::Empty;
    }

    // The first one with the level, or the highest of some.
    CharacterCacheEntry const* found = nullptr;
    for (uint32 i = 0; i < 15 && (!found || found->Level < level); ++i)
    {
        CharacterCacheEntry const* bot =
            sCharacterCache->GetCharacterCacheByGuid(Acore::Containers::SelectRandomContainerElement(*bots));
        if (bot && (!found || bot->Level > found->Level))
        {
            found = bot;
        }
    }

    return found ? found->Guid : ObjectGuid::Empty;
}

AuctionOffersPtr AhBot::GetOffers(AuctionHouseId house)
{
    _isListWanted = true;
    std::lock_guard<std::mutex> guard(_listLock);
    auto const itr = _lists.find(house);
    return itr != _lists.end() ? itr->second : nullptr;
}

void AhBot::ListOffers(uint32 diff)
{
    constexpr uint32 MAX_AGE = MINUTE * IN_MILLISECONDS;

    _listAge = std::min(_listAge + diff, MAX_AGE);
    if (!_isListWanted || (_listAge < MAX_AGE && !_lists.empty()))
    {
        return;
    }

    _listAge = 0;
    _isListWanted = false;
    std::map<AuctionHouseId, AuctionOffersPtr> lists;
    for (AuctionHouseId house : GetHouses())
    {
        AuctionOffers offers;
        auto const& auctions = sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions();
        offers.all.reserve(auctions.size());
        for (auto const& [id, auction] : auctions)
        {
            if (Item const* item = auction->itemCount ? sAuctionMgr->GetAItem(auction->item_guid) : nullptr)
            {
                offers.byItem[auction->item_template].push_back(offers.all.size());
                offers.all.push_back({id, auction->item_template, item->GetItemRandomPropertyId(), auction->itemCount,
                                      auction->bid ? auction->bid + auction->GetAuctionOutBid() : auction->startbid,
                                      auction->buyout, auction->owner, auction->deposit && IsFromBot(auction->owner)});
            }
        }

        lists[house] = std::make_shared<AuctionOffers const>(std::move(offers));
    }

    std::lock_guard<std::mutex> guard(_listLock);
    _lists = std::move(lists);
}

// A small part of the work each second, because it all happens in the world update.
void AhBot::Update(uint32 diff)
{
    ListOffers(diff);
    if (!_enabled)
    {
        return;
    }

    _timer += diff;
    if (_timer < STEP_INTERVAL)
    {
        return;
    }

    _timer = 0;
    for (uint32 i = 0; i < AUCTIONS_PER_STEP && !_offers.empty(); ++i)
    {
        AddAuction(_offers.back());
        _offers.pop_back();
    }

    time_t const now = GameTime::GetGameTime().count();
    if (!_offers.empty() || now < _nextPass)
    {
        return;
    }

    _nextPass = now + _passInterval;
    _catalog.UpdateDemand();
    std::erase_if(_auctionBuyTimes, [now](auto const& entry) { return entry.second + 2 * DAY < now; });
    std::erase_if(_nextLetters, [now](auto const& entry) { return entry.second < now; });
    std::erase_if(_letters, [now](auto const& entry) { return entry.second < now; });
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
        {
            ++categoryCounts[category];
        }
    };

    for (auto const& [auctionId, auction] : sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions())
    {
        count(auction->item_template);
    }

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
            {
                continue;
            }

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
    {
        return;
    }

    double price = _catalog.GetSellPrice(proto, *offer.category);
    uint32 stack = urand(1, _catalog.GetMaxStack(proto));
    if (price > _stackReducePrice)
    {
        stack = std::max<uint32>(1, stack / uint32(price / _stackReducePrice));
    }

    if (roll_chance_f(_bargainChance * 100))
    {
        price = price * 100 / urand(100, 200);
    }

    // A buyer must not earn money at the next vendor.
    uint32 const vendorPrice = stack * proto->SellPrice;
    uint32 const startBid = std::max(vendorPrice, AhCatalog::RoundPrice(stack * price));
    uint32 const buyout = std::max(startBid, AhCatalog::RoundPrice(stack * price * urand(100, 133) / 100));

    // Gives the item its random stats as well.
    Item* item = Item::CreateItem(offer.itemId, stack);
    if (!item)
    {
        return;
    }

    uint32 const minutes = urand(8 * 60, 24 * 60) * sWorld->getFloatConfig(RATE_AUCTION_TIME);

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
        double bid;  // for one piece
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

        // Here the bots bid with their own money (AuctionBuyAction).
        if (IsFromBot(auction->owner))
        {
            continue;
        }

        if (auction->bidder && IsFromBot(auction->bidder))
        {
            money -= auction->bid;
        }
        else
        {
            auctions.push_back(auction);
        }
    }

    std::sort(auctions.begin(), auctions.end(), [](AuctionEntry const* a, AuctionEntry const* b)
              { return a->startbid != b->startbid ? a->startbid < b->startbid : a->buyout < b->buyout; });

    time_t const now = GameTime::GetGameTime().count();
    for (AuctionEntry* auction : auctions)
    {
        Item const* item = sAuctionMgr->GetAItem(auction->item_guid);
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto || !item->GetCount() || !sCharacterCache->GetCharacterAccountIdByGuid(auction->owner))
        {
            continue;
        }

        AhCategory const* category = nullptr;
        double price = 0;
        for (AhCategory const* candidate : _catalog.GetCategoriesOf(proto->ItemId))
        {
            if (candidate->buyOnlyRare && proto->Quality < ITEM_QUALITY_RARE)
            {
                continue;
            }

            double const candidatePrice = _catalog.GetBuyPrice(proto, *candidate);
            if (candidatePrice > price)
            {
                price = candidatePrice;
                category = candidate;
            }
        }

        ObjectGuid const bot = category ? GetRandomBot(house, proto) : ObjectGuid::Empty;
        if (!bot)
        {
            continue;
        }

        uint32 const count = item->GetCount();
        double const worth = price * count;
        double const limit = worth * urand(100, MAX_PART_PAID) / 100;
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
            {
                continue;
            }

            if (other.bid && (!cheapestBid || other.bid * count < cheapestBid))
            {
                cheapestBid = other.bid * count;
            }

            if (other.buyout && (!cheapestBuyout || other.buyout * count < cheapestBuyout))
            {
                cheapestBuyout = other.buyout * count;
            }
        }

        if (cheapestBid && cheapestBid < minBid)
        {
            AskForLowerPrice(auction, bot, cheapestBid);
            continue;
        }

        if (minBid > money || now < GetBuyTime(auction, category, minBid / limit))
        {
            continue;
        }

        // Never above the limit: GetLowestPrice counts on that.
        uint32 const bid = std::min(minBid + urand(0, uint32(worth / 10)), uint32(limit));
        bool const isBuyoutFair = auction->buyout && auction->buyout <= std::min(bid + worth / 4, limit) &&
                                  auction->buyout <= money && !(cheapestBuyout && cheapestBuyout < auction->buyout);
        if (!isBuyoutFair && auction->buyout && bid >= auction->buyout)
        {
            continue;
        }

        money -= isBuyoutFair ? auction->buyout : bid;
        if (isBuyoutFair)
        {
            BuyOut(auctionHouse, auction, bot);
        }
        else
        {
            PlaceBid(auction, bot, bid);
        }
    }
}

// Players see that somebody takes some time, and does not empty a category at once.
time_t AhBot::GetBuyTime(AuctionEntry const* auction, AhCategory const* category, double priceLevel)
{
    auto const [itr, isNew] = _auctionBuyTimes.try_emplace(auction->Id, 0);
    if (!isNew)
    {
        return itr->second;
    }

    time_t const now = GameTime::GetGameTime().count();
    time_t& categoryTime = _categoryBuyTimes[{auction->GetHouseId(), category->name}];
    time_t& itemTime = _itemBuyTimes[{auction->GetHouseId(), auction->item_template}];
    categoryTime = std::max(categoryTime, now) + time_t(urand(_buyMinInterval, _buyMaxInterval) * priceLevel);
    itemTime = std::max(itemTime, now) + time_t(urand(_buyMinInterval, _buyMaxInterval) * priceLevel /
                                                _catalog.GetRarityMultiplier(auction->item_template));
    itr->second = std::max(categoryTime, itemTime);
    return itr->second;
}

void AhBot::ReturnMoneyToBidder(AuctionEntry* auction, ObjectGuid bot, uint32 bid, CharacterDatabaseTransaction trans)
{
    if (!auction->bidder)
    {
        return;
    }

    // The core can only tell the old bidder about a new one that is online.
    if (Player* bidder = ObjectAccessor::FindConnectedPlayer(auction->bidder))
    {
        bidder->GetSession()->SendAuctionBidderNotification(uint32(auction->GetHouseId()), auction->Id, bot, bid,
                                                            AuctionEntry::CalculateAuctionOutBid(auction->bid),
                                                            auction->item_template);
    }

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
    // Nobody can lower the price after a bid, and the bots cannot pay more than their money.
    std::pair<ObjectGuid, uint32> const letter = {auction->owner, auction->item_template};
    if (!_askForLowerPrice || auction->bid || price > _money || _letters.contains(letter))
    {
        return;
    }

    // Not a full mailbox for somebody with many auctions.
    time_t const now = GameTime::GetGameTime().count();
    auto const [nextLetter, isFirst] = _nextLetters.try_emplace(auction->owner, 0);
    if (!isFirst && now < nextLetter->second)
    {
        return;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(auction->item_template);
    std::string name;
    if (!proto || !sCharacterCache->GetCharacterNameByGuid(bot, name))
    {
        return;
    }

    nextLetter->second = now + _buyMaxInterval;
    _letters[letter] = auction->expire_time;

    std::ostringstream body;
    body << "Hello,\n\nI see you posted " << proto->Name1;
    if (auction->itemCount > 1)
    {
        body << " x" << auction->itemCount;
    }
    body << " to the auction house and I really need that at the moment. Could you lower your price at least to "
         << FormatPrice(AhCatalog::RoundPrice(price)) << "? I'll buy it then.\n\nRegards,\n"
         << name << "\n";

    Player* owner = ObjectAccessor::FindConnectedPlayer(auction->owner);
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    MailDraft("AH Proposition: " + proto->Name1, body.str())
        .SendMailTo(trans, MailReceiver(owner, auction->owner.GetCounter()), MailSender(MAIL_NORMAL, bot.GetCounter()),
                    MAIL_CHECK_MASK_NONE, 0, LETTER_LIFETIME);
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
    for (AuctionHouseId house : GetHouses())
    {
        for (auto const& [auctionId, auction] : sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions())
        {
            if (!auction->bidder && IsMadeUp(auction))
            {
                auction->expire_time = GameTime::GetGameTime().count();
                ++ended;
            }
        }
    }

    return ended;
}

std::vector<std::string> AhBot::GetStats() const
{
    std::vector<std::string> lines;
    for (AuctionHouseId house : GetHouses())
    {
        uint32 fromBots = 0;
        uint32 fromBags = 0;
        uint32 withBid = 0;
        auto const& auctions = sAuctionMgr->GetAuctionsMapByHouseId(house)->GetAuctions();
        for (auto const& [auctionId, auction] : auctions)
        {
            bool const isFromBot = IsFromBot(auction->owner);
            fromBots += isFromBot;
            fromBags += isFromBot && !IsMadeUp(auction);
            withBid += bool(auction->bidder);
        }

        lines.push_back(Acore::StringFormat(
            "{} auction house: {} auctions of bots ({} from their bags), {} of players, {} with a bid",
            GetHouseName(house), fromBots, fromBags, auctions.size() - fromBots, withBid));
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
        lines.push_back(Acore::StringFormat(
            "{}: {} auctions, {} per item. Bots ask {} and pay {}", category->name, category->maxAuctions,
            category->maxPerItem, FormatPrice(AhCatalog::RoundPrice(_catalog.GetSellPrice(proto, *category))),
            canBuy ? FormatPrice(AhCatalog::RoundPrice(_catalog.GetBuyPrice(proto, *category))) : "nothing"));
    }

    return lines;
}

double AhBot::GetCatalogPrice(ItemTemplate const* proto) const
{
    double price = 0.0;
    for (AhCategory const* category : _catalog.GetCategoriesOf(proto->ItemId))
    {
        price = std::max(price, _catalog.GetSellPrice(proto, *category));
    }

    return price;
}

// cmangos GetBotSellPrice, with the prices of AhBot.
double AhBot::GetUsualPrice(ItemTemplate const* proto) const
{
    constexpr double ABOVE_VENDORS = 1.1;
    double const catalogPrice = GetCatalogPrice(proto);
    double const price = catalogPrice > 0.0 ? catalogPrice : double(proto->BuyPrice) / std::max(1u, proto->BuyCount);
    return std::max(price, proto->SellPrice * ABOVE_VENDORS);
}

double AhBot::GetLowestPrice(ItemTemplate const* proto) const
{
    constexpr double ABOVE_VENDORS = 1.1;
    double highestPaid = 0.0;
    for (AhCategory const* category : _catalog.GetCategoriesOf(proto->ItemId))
    {
        // The others it does not buy (BuyOnlyRare).
        if (!category->buyOnlyRare || proto->Quality >= ITEM_QUALITY_RARE)
        {
            highestPaid = std::max(highestPaid, _catalog.GetBuyPrice(proto, *category));
        }
    }

    return std::max(highestPaid * MAX_PART_PAID / 100, proto->SellPrice * ABOVE_VENDORS);
}

double AhBot::GetResalePrice(ItemTemplate const* proto, bool isForAuction) const
{
    // Of the usual price. The bot asks for 75% to 100% of it, and pays the deposit and the cut of the house.
    constexpr double BARGAIN = 0.6;
    return isForAuction ? std::max<double>(proto->SellPrice, GetUsualPrice(proto) * BARGAIN) : proto->SellPrice;
}

double AhBot::GetHighestPrice(ItemTemplate const* proto) const
{
    // Bots ask up to a third more than their usual price (AddAuction).
    constexpr double ABOVE_BOTS = 1.5;
    // For what bots do not sell, or when they do not use the auction house: only a rough guess.
    constexpr double ABOVE_VENDORS = 5.0;
    if (double const price = GetCatalogPrice(proto); price > 0.0)
    {
        return price * ABOVE_BOTS;
    }

    double const vendorPrice = double(proto->BuyPrice) / std::max(1u, proto->BuyCount);
    return sItemSourceMgr.GetVendors(proto->ItemId).empty() ? ABOVE_VENDORS * vendorPrice : vendorPrice;
}
