/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOT_AHBOT_H
#define PLAYERBOT_AHBOT_H

#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AhCatalog.h"
#include "AuctionHouseMgr.h"
#include "DatabaseEnv.h"
#include "ObjectGuid.h"

/// One auction, for a bot that looks what there is to buy.
struct AuctionOffer
{
    uint32 id;
    uint32 itemId;
    int32 randomPropertyId;
    uint32 count;
    uint32 nextBid;
    uint32 buyout;
    ObjectGuid owner;
    // A bot put it up itself.
    bool isFromBags;
};
/// All that is for sale in one auction house.
struct AuctionOffers
{
    std::vector<AuctionOffer> all;
    std::unordered_map<uint32, std::vector<uint32>> byItem;  // the numbers of the offers in `all`
};
using AuctionOffersPtr = std::shared_ptr<AuctionOffers const>;

/// Fills the auction houses in the names of the random bots, and buys from players (from cmangos ahbot).
/// The items are new: no bot loses anything. What a bot finds it sells itself (AuctionSellAction).
class AhBot
{
public:
    /// The only one, for the whole server.
    static AhBot& instance()
    {
        static AhBot instance;
        return instance;
    }

    /// Also after a reload of the configuration.
    void Initialize();
    /// Puts new offers up, and looks from time to time what players sell. `diff`: milliseconds since the last update.
    void Update(uint32 diff);

    /// Is it switched on in the settings?
    [[nodiscard]] bool IsEnabled() const { return _enabled; }
    /// Is this the character of a random bot?
    [[nodiscard]] static bool IsFromBot(ObjectGuid owner);
    /// An offer in the name of a random bot that knows nothing about it. For its own things a bot pays a deposit.
    [[nodiscard]] static bool IsMadeUp(AuctionEntry const* auction);
    /// Deletes the item of an auction.
    static void DeleteItem(AuctionEntry const* auction);

    /// Begins the next round at once.
    void StartPass() { _nextPass = 0; }
    /// Ends all auctions of the bots.
    /// @return how many
    uint32 EndAuctions();
    /// How many auctions there are in each house, for the command.
    [[nodiscard]] std::vector<std::string> GetStats() const;
    /// For how much the bots sell and buy this item, for the command.
    [[nodiscard]] std::vector<std::string> GetPrices(ItemTemplate const* proto) const;
    /// The most that a bot should pay for one piece, in copper.
    [[nodiscard]] double GetHighestPrice(ItemTemplate const* proto) const;
    /// What a bot asks for one piece of its own, in copper.
    [[nodiscard]] double GetUsualPrice(ItemTemplate const* proto) const;
    /// Bots never sell for less: a vendor or AhBot would pay as much, and somebody could earn money with that.
    [[nodiscard]] double GetLowestPrice(ItemTemplate const* proto) const;

    /// What a bot pays at most for one piece that it only wants to sell again, at a vendor or at the auction house.
    [[nodiscard]] double GetResalePrice(ItemTemplate const* proto, bool isForAuction) const;

    // For how long a bot offers its own things, in seconds.
    static constexpr uint32 OFFER_TIME = 12 * HOUR;
    /// Only the neutral one when both factions share their auctions (AllowTwoSide.Interaction.Auction).
    [[nodiscard]] static std::vector<AuctionHouseId> GetHouses();
    /// The house in which this bot buys and sells.
    [[nodiscard]] static AuctionHouseId GetHouseOf(Player const* bot);
    /// For an offer in that house. 0 when the server asks no deposits (Rate.Auction.Deposit).
    [[nodiscard]] static uint32 GetDeposit(Player const* bot, ItemTemplate const* proto, uint32 count);
    /// Whether the auction house of the bot has not enough of this item yet, and nobody sells it for much less.
    /// `justNow`: how many the bot put up since the list was made.
    [[nodiscard]] bool HasRoomFor(Player const* bot, ItemTemplate const* proto, uint32 justNow = 0);
    /// All auctions of a house, in any thread. Each question makes a new list when the last one is older than a minute,
    /// so the first bot after a quiet time gets an old one. Nothing before the first question.
    [[nodiscard]] AuctionOffersPtr GetOffers(AuctionHouseId house);

private:
    /// Something that a bot could put into an auction house.
    struct Offer
    {
        AuctionHouseId house;
        uint32 itemId;
        AhCategory const* category;
    };

    /// Begins empty.
    AhBot() = default;

    /// The name of the house.
    [[nodiscard]] static char const* GetHouseName(AuctionHouseId house);
    /// 0 for what the bots do not trade in.
    [[nodiscard]] double GetCatalogPrice(ItemTemplate const* proto) const;

    /// Makes the list of all offers from time to time, when a bot asked for it.
    void ListOffers(uint32 diff);

    /// Reads the names of the random bots from the database.
    void LoadBots();
    /// An existing bot of the right faction, if possible with the level for the item.
    [[nodiscard]] ObjectGuid GetRandomBot(AuctionHouseId house, ItemTemplate const* proto) const;

    /// Chooses what is missing in this house.
    void PlanOffers(AuctionHouseId house);
    /// Puts one new item up, in the name of a random bot.
    void AddAuction(Offer const& offer) const;

    /// Looks at the auctions of players, and buys or bids when the price is good.
    void BuyFromPlayers(AuctionHouseId house);
    /// When a bot would buy this one. A good price goes faster.
    [[nodiscard]] time_t GetBuyTime(AuctionEntry const* auction, AhCategory const* category, double priceLevel);
    /// Bids, and gives the last bidder their money back.
    static void PlaceBid(AuctionEntry* auction, ObjectGuid bot, uint32 bid);
    /// Buys the item, and sends the money to the seller.
    static void BuyOut(AuctionHouseObject* auctionHouse, AuctionEntry* auction, ObjectGuid bot);
    /// Sends the money of the last bidder back by mail.
    static void ReturnMoneyToBidder(AuctionEntry* auction, ObjectGuid bot, uint32 bid,
                                    CharacterDatabaseTransaction trans);
    /// Writes a letter to a player whose price is too high.
    void AskForLowerPrice(AuctionEntry const* auction, ObjectGuid bot, double price);

    bool _enabled{false};
    bool _askForLowerPrice{false};
    uint32 _passInterval{0};
    uint32 _money{0};
    uint32 _buyMinInterval{0};
    uint32 _buyMaxInterval{0};
    uint32 _stackReducePrice{0};
    float _bargainChance{0.0f};

    std::mutex _listLock;
    std::map<AuctionHouseId, AuctionOffersPtr> _lists;
    std::atomic<bool> _isListWanted{false};
    uint32 _listAge{0};

    uint32 _timer{0};
    time_t _nextPass{0};
    AhCatalog _catalog;
    std::vector<ObjectGuid> _allianceBots;
    std::vector<ObjectGuid> _hordeBots;
    std::vector<Offer> _offers;  // still to put up

    std::unordered_map<uint32, time_t> _auctionBuyTimes;
    std::map<std::pair<AuctionHouseId, uint32>, time_t> _itemBuyTimes;
    std::map<std::pair<AuctionHouseId, std::string>, time_t> _categoryBuyTimes;
    std::unordered_map<ObjectGuid, time_t> _nextLetters;
    // The player and the item of a letter, until that auction ends.
    std::map<std::pair<ObjectGuid, uint32>, time_t> _letters;
};

#define sAhBot AhBot::instance()

#endif
