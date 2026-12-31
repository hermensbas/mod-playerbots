/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOTEVENTCOUNTER_H
#define PLAYERBOTS_BOTEVENTCOUNTER_H

#include "PlayerbotMgr.h"
#include "Position.h"
#include <array>
#include <atomic>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// In the order of the table of `rndbot stats`.
enum class BotEvent : uint8
{
    QUEST_ACCEPTED,
    QUEST_HANDED_IN,
    QUEST_GIVEN_UP,
    CREATURE_KILLED,
    LEVEL_GAINED,
    DEATH_BY_CREATURE,
    DEATH_BY_PLAYER,
    DEATH_IN_BATTLEGROUND,
    REVIVED_AT_CORPSE,
    REVIVED_AT_GRAVEYARD,
    DEAD_AGAIN,
    // On its way, but it changes its mind: 1 of 10, when the time is over.
    JOURNEY_GIVEN_UP,
    TRIP_TOO_LONG,
    TRIP_WITHOUT_WAY,
    RANDOM_TELEPORT,
    FLIGHT_ON_MOUNT,
    FLIGHT_MASTER,
    SHIP,
    PORTAL,
    LIFT,
    TELEPORT_SPELL,
    OTHER_CONTINENT,
    FISH_CAUGHT,
    HERB_GATHERED,
    ORE_GATHERED,
    SKINNED,
    AREA_DISCOVERED,
    ITEM_CRAFTED,
    ITEM_ENCHANTED,
    ITEM_GIVEN,
    GROUP_JOINED,
    BOSS_TRIP,
    BATTLEGROUND_FINISHED,
    BATTLEGROUND_WON,
    RAN_AWAY,
    STOOD_STILL,
    COUNT
};

/// Counts what happens to the random bots, for the command `rndbot stats`: a change that breaks something shows there.
/// A way of travelling that nobody uses any more, or many bots that stand still, is a bug.
class BotEventCounter
{
public:
    /// The only one, for the whole server.
    static BotEventCounter& instance();

    /// From any thread. The bots of players do not count.
    void Add(Player* bot, BotEvent event);

    /// From the world thread. Looks at the bots once a minute.
    void Update(PlayerBotMap const& bots);

    /// The lines of the table: the last 10 minutes, and since the start of the server.
    [[nodiscard]] std::vector<std::string> GetTable(bool isForChat) const;

private:
    static constexpr std::size_t EVENT_COUNT = static_cast<std::size_t>(BotEvent::COUNT);
    // Minutes of the first column of the table.
    static constexpr std::size_t WINDOW = 10;

    /// How often each event happened, and in how many hours of bots.
    struct Totals
    {
        std::array<uint32, EVENT_COUNT> events{};
        // One bot that is online for one hour. The numbers are for 1,000 of them, so that servers can be compared.
        double botHours = 0.0;
    };

    /// Where a bot stands since when.
    struct StandingBot
    {
        Position position;
        uint32 minutes = 0;
    };

    /// All numbers since the start of the server.
    [[nodiscard]] Totals GetTotals() const;
    /// How often this happened per 1,000 hours of a bot, between two looks. "-" without any time.
    [[nodiscard]] static std::string FormatRate(std::size_t event, Totals const& from, Totals const& to);
    /// Finds the bots that stand at one place for too long, and counts them.
    void CountStandingBots(PlayerBotMap const& bots);

    std::array<std::atomic<uint32>, EVENT_COUNT> _events{};
    double _botHours = 0.0;
    uint32 _lastUpdate = 0;
    // The totals at the end of each of the last minutes, the oldest one first.
    std::vector<Totals> _history;
    std::unordered_map<ObjectGuid, StandingBot> _standingBots;
    // Those that stand there for 10 minutes or more.
    uint32 _stuckBots = 0;
};

#define sBotEventCounter BotEventCounter::instance()

#endif
