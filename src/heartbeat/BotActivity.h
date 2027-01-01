/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOTACTIVITY_H
#define PLAYERBOTS_BOTACTIVITY_H

#include "PlayerbotAI.h"
#include <array>

/// Whether a bot is active or paused, as in cmangos (PlayerbotAI::GetPriorityType, GetPriorityBracket, AllowActive). A
/// paused bot only does the most important things, and thinks once per WhenBotInactive. The reason why a bot is active
/// gives its priority: when the server gets slow, the bots that no player sees pause first.
///
/// Two helpers change how many bots may be active:
/// - SmartScale (GetServerActivity) protects the server when it gets slow for a while: a raid, many players in one
/// place,
///   a backup. It works within half a minute, and ends by itself when the server is fast again.
/// - BotActiveAloneNormalizer makes sure that the number in BotActiveAlone is true in the long run, also on a fast
///   server.
class BotActivity
{
public:
    /// For one bot.
    explicit BotActivity(PlayerbotAI* botAI) : _botAI(botAI) {}

    /// The answer stays the same for some seconds, unless checkNow is set.
    bool IsAllowed(ActivityType type, bool checkNow);

    /// The last answer, for all activity.
    [[nodiscard]] bool IsActive() const { return _answers[ALL_ACTIVITY].isAllowed; }

    /// A player is near, in its zone, its group or its battleground, at the last answer.
    [[nodiscard]] bool IsNeededByPlayer() const { return _isNeededByPlayer; }

    /// Needs the server too much time for an update? Then SmartScale lets fewer bots be active.
    static bool IsServerSlow();

    /// A paused bot has something to do that needs all of its actions. It gets active for some time.
    void WakeUp();

    /// Creatures do not attack a paused bot and its pet, and those that only paused bots see stand still. When it gets
    /// active, all goes on. Only for the thread of its map.
    void UpdatePeace();

    /// The pause was long enough to wake up again.
    [[nodiscard]] bool HasRested() const;

private:
    enum class Priority : uint8
    {
        WITH_PLAYER,  // its master or a member of its group is a player
        NEAR_PLAYER,  // within BotActiveAloneForce.WhenInRadius
        BATTLEGROUND,
        INSTANCE,
        COMBAT,
        BATTLEGROUND_QUEUE,
        LFG_QUEUE,
        AROUND_PLAYER,  // just out of sight of a player, or in the same zone (ForceWhenInZone)
        FORCED,         // same map, friend or guild of a player (the other ForceWhen settings)
        GUILD_WORK,     // an order or a meeting of its guild (ForceWhenGuildOrder)
        FLYING,         // on its own mount: a flight has many parts
        WOKEN_UP,       // for a flight, a ship or a portal on its way (WakeUp)
        NO_PATH,        // has no way to go on, so it may choose something to do (EnableMinimalMove)
        EMPTY_SERVER,   // no player is online
        PLAYER_ZONE,
        PLAYER_MAP,
        OTHER_MAP
    };

    /// The server activity in percent (GetServerActivity) at which the first bots of a priority get active, and the one
    /// at which all are active. With 100 as the second value not all of them get active, but BotActiveAlone percent.
    struct Bracket
    {
        float first;
        float all;
    };

    /// Whether the bot was allowed to do something, and when somebody asked.
    struct Answer
    {
        bool isAllowed = false;
        uint32 time = 0;
    };

    /// From which to which activity of the server a bot with this priority is active.
    static Bracket GetBracket(Priority priority);
    /// SmartScale: how active the bots may be now, in %. Less when the server needs too much time for an update.
    static float GetServerActivity();

    /// Why this bot should be active. The first reason that fits counts.
    [[nodiscard]] Priority GetPriority(ActivityType type) const;
    /// A paused bot that has no way to go on: now and then it may choose something to do.
    [[nodiscard]] bool ShouldChooseSomething(ActivityType type) const;
    /// An order of the guild or a meeting.
    [[nodiscard]] bool HasGuildWork() const;
    /// The place of this bot in the row, from 0 to 100. It moves slowly, so that every bot has its turn.
    [[nodiscard]] float GetTurn() const;
    /// Decides whether the bot is active now.
    bool Calculate(ActivityType type);

    PlayerbotAI* _botAI;
    std::array<Answer, MAX_ACTIVITY_TYPE> _answers;
    bool _isNeededByPlayer = false;
    bool _isInPeace = false;
    uint32 _wakeUpTime = 0;
    uint32 _pauseStart = 0;
};

#endif
