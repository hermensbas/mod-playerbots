/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BotEventCounter.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include <cmath>

namespace
{
constexpr std::array<char const*, static_cast<std::size_t>(BotEvent::COUNT)> EVENT_NAMES = {
    "Quests accepted",
    "Quests handed in",
    "Quests given up without progress",
    "Creatures killed",
    "Levels gained",
    "Deaths by creatures",
    "Deaths by players in the world",
    "Deaths in battlegrounds and arenas",
    "Revived at the own corpse",
    "Revived at the graveyard",
    "Dead again within 5 minutes",
    "Journeys, changed its mind",
    "Journeys that took too long",
    "Journeys that ended without a path",
    "Random teleports",
    "Flights on an own mount",
    "Flights with a flight master",
    "Ships and zeppelins",
    "Portals",
    "Lifts and trams",
    "Hearthstone and teleport spells",
    "Journeys to another continent",
    "Fish caught",
    "Herbs gathered",
    "Ore veins mined",
    "Creatures skinned",
    "Areas discovered on a journey",
    "Things crafted, herbs milled, ore prospected",
    "Enchantments on gear",
    "Items given for the share list of a guild",
    "Joined a group of random bots",
    "Journeys to a boss, only groups of 4 or more",
    "Battlegrounds finished",
    "Battlegrounds won",
    "Runs away from a fight",
    "Bots that stood still for 10 minutes"};

// A bot that moved less than this still stands at the same place.
constexpr float SAME_PLACE_RANGE = 3.0f;
constexpr uint32 STOOD_STILL_MINUTES = 10;
}  // namespace

BotEventCounter& BotEventCounter::instance()
{
    static BotEventCounter counter;
    return counter;
}

void BotEventCounter::Add(Player* bot, BotEvent event)
{
    if (sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        _events[static_cast<std::size_t>(event)].fetch_add(1, std::memory_order_relaxed);
    }
}

void BotEventCounter::Update(PlayerBotMap const& bots)
{
    uint32 const now = getMSTime();
    if (!_lastUpdate)
    {
        _lastUpdate = now;
        _history.push_back(GetTotals());
        return;
    }

    uint32 const passed = getMSTimeDiff(_lastUpdate, now);
    if (passed < MINUTE * IN_MILLISECONDS)
    {
        return;
    }

    _lastUpdate = now;
    _botHours += double(bots.size()) * passed / (HOUR * IN_MILLISECONDS);
    CountStandingBots(bots);

    _history.push_back(GetTotals());
    if (_history.size() > WINDOW + 1)
    {
        _history.erase(_history.begin());
    }
}

void BotEventCounter::CountStandingBots(PlayerBotMap const& bots)
{
    std::unordered_map<ObjectGuid, StandingBot> standingBots;
    _stuckBots = 0;
    for (auto const& [guid, bot] : bots)
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (!botAI || !bot->IsInWorld() || botAI->HasReasonToStandStill())
        {
            continue;
        }

        StandingBot standing{bot->GetPosition(), 0};
        if (auto const last = _standingBots.find(guid);
            last != _standingBots.end() && last->second.position.GetExactDist(bot) < SAME_PLACE_RANGE)
        {
            standing = {last->second.position, last->second.minutes + 1};
        }

        if (standing.minutes == STOOD_STILL_MINUTES)
        {
            Add(bot, BotEvent::STOOD_STILL);
        }

        if (standing.minutes >= STOOD_STILL_MINUTES)
        {
            ++_stuckBots;
        }

        standingBots.emplace(guid, standing);
    }

    _standingBots = std::move(standingBots);
}

BotEventCounter::Totals BotEventCounter::GetTotals() const
{
    Totals totals;
    for (std::size_t i = 0; i < EVENT_COUNT; ++i)
    {
        totals.events[i] = _events[i].load(std::memory_order_relaxed);
    }

    totals.botHours = _botHours;
    return totals;
}

std::string BotEventCounter::FormatRate(std::size_t event, Totals const& from, Totals const& to)
{
    double const botHours = to.botHours - from.botHours;
    uint32 const count = to.events[event] - from.events[event];
    return botHours > 0.0 ? Acore::StringFormat("{}", std::lround(count * 1000.0 / botHours)) : "-";
}

std::vector<std::string> BotEventCounter::GetTable(bool isForChat) const
{
    std::vector<std::string> lines;
    if (isForChat)
    {
        lines.push_back("What happened, for 1,000 bots and one hour, in the last 10 minutes (and since the start):");
    }
    else
    {
        lines = {"What happened, for 1,000 bots and one hour:",
                 Acore::StringFormat("    {:<46}{:>16}{:>16}", "", "last 10 minutes", "since the start")};
    }

    if (_history.empty())
    {
        return lines;
    }

    // Whole minutes, so that the events and the time of the bots belong together.
    Totals const& now = _history.back();
    for (std::size_t i = 0; i < EVENT_COUNT; ++i)
    {
        // One bot that stands still is one bug, also on a large server.
        bool const isRate = static_cast<BotEvent>(i) != BotEvent::STOOD_STILL;
        std::string const lately =
            isRate ? FormatRate(i, _history.front(), now) : Acore::StringFormat("{} bots now", _stuckBots);
        std::string const sinceStart =
            isRate ? FormatRate(i, Totals(), now) : Acore::StringFormat("{} bots", now.events[i]);
        if (!isForChat)
        {
            lines.push_back(Acore::StringFormat("    {:<46}{:>16}{:>16}", EVENT_NAMES[i], lately, sinceStart));
        }
        else if (now.events[i])
        {
            lines.push_back(Acore::StringFormat("  {}: {} ({})", EVENT_NAMES[i], lately, sinceStart));
        }
    }

    return lines;
}
