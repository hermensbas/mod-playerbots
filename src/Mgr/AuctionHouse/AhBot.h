/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOT_AHBOT_H
#define PLAYERBOT_AHBOT_H

#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "AhCatalog.h"
#include "AuctionHouseMgr.h"
#include "ObjectGuid.h"

/// Fills the auction houses in the names of the random bots, and buys from players (from cmangos ahbot).
/// The items are new: no bot loses anything, and what a bot loots still goes to a vendor.
class AhBot
{
public:
    static AhBot& instance()
    {
        static AhBot instance;
        return instance;
    }

    // Also after a reload of the configuration.
    void Initialize();
    void Update(uint32 diff);

    [[nodiscard]] bool IsEnabled() const { return _enabled; }
    // Offers of the random bots, who do not want their mail about them.
    [[nodiscard]] static bool IsFromBot(ObjectGuid owner);
    static void DeleteItem(AuctionEntry const* auction);

    void StartPass() { _nextPass = 0; }
    uint32 EndAuctions();
    [[nodiscard]] std::vector<std::string> GetStats() const;
    [[nodiscard]] std::vector<std::string> GetPrices(ItemTemplate const* proto) const;

private:
    struct Offer
    {
        AuctionHouseId house;
        uint32 itemId;
        AhCategory const* category;
    };

    AhBot() = default;

    [[nodiscard]] static std::vector<AuctionHouseId> GetHouses();
    [[nodiscard]] static char const* GetHouseName(AuctionHouseId house);

    void LoadBots();
    // An existing bot of the right faction, if possible with the level for the item.
    [[nodiscard]] ObjectGuid GetRandomBot(AuctionHouseId house, ItemTemplate const* proto) const;

    void PlanOffers(AuctionHouseId house);
    void AddAuction(Offer const& offer) const;

    void BuyFromPlayers(AuctionHouseId house);
    [[nodiscard]] time_t GetBuyTime(AuctionEntry const* auction, AhCategory const* category, double priceLevel);
    static void PlaceBid(AuctionEntry* auction, ObjectGuid bot, uint32 bid);
    static void BuyOut(AuctionHouseObject* auctionHouse, AuctionEntry* auction, ObjectGuid bot);
    static void ReturnMoneyToBidder(AuctionEntry* auction, ObjectGuid bot, uint32 bid,
                                    CharacterDatabaseTransaction trans);
    void AskForLowerPrice(AuctionEntry const* auction, ObjectGuid bot, double price);

    bool _enabled{false};
    bool _askForLowerPrice{false};
    uint32 _passInterval{0};
    uint32 _money{0};
    uint32 _buyMinInterval{0};
    uint32 _buyMaxInterval{0};
    uint32 _stackReducePrice{0};
    float _bargainChance{0.0f};

    uint32 _timer{0};
    time_t _nextPass{0};
    AhCatalog _catalog;
    std::vector<ObjectGuid> _allianceBots;
    std::vector<ObjectGuid> _hordeBots;
    std::vector<Offer> _offers;  // still to put up

    std::unordered_map<uint32, time_t> _auctionBuyTimes;
    std::unordered_map<uint32, time_t> _itemBuyTimes;
    std::map<std::string, time_t> _categoryBuyTimes;
    std::unordered_map<ObjectGuid, time_t> _nextLetters;
};

#define sAhBot AhBot::instance()

#endif
