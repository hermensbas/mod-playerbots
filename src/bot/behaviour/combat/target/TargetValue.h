/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TARGETVALUE_H
#define PLAYERBOTS_TARGETVALUE_H

#include "NamedObjectContext.h"
#include "TravelMgr.h"
#include "Value.h"

class PlayerbotAI;
class ThreatManager;
class Unit;
struct Position;
enum class TargetValueExclusionType : uint8;

/// All targets that the strategies want to be left alone.
GuidSet GatherStrategyTargetExclusions(PlayerbotAI* botAI, TargetValueExclusionType type);
/// Are there at least this many enemies around this place?
bool HasEnoughAoeTargets(PlayerbotAI* botAI, Position const& center, float range, uint32 minCount);
/// Whether damage to all enemies there would wake up one that somebody put to sleep. Never in raids: they have their
/// own scripts.
bool IsSleeperNear(PlayerbotAI* botAI, Position const& center, float range);

/// The base for choosing one of the attackers.
class FindTargetStrategy
{
public:
    /// The strategy of a bot.
    FindTargetStrategy(PlayerbotAI* botAI) : result(nullptr), botAI(botAI) {}

    /// The best one, or nullptr.
    Unit* GetResult();
    /// Looks at one attacker, and keeps it when it is better than the last.
    virtual void CheckAttacker(Unit* attacker, ThreatManager* threatMgr) = 0;
    /// Is this the first one to kill: with the skull, or on the list of the bot?
    bool IsHighPriority(Unit* attacker);

protected:
    Unit* result;
    PlayerbotAI* botAI;
    bool foundHighPriority = false;
};

/// Chooses one of the attackers, but none that is taken out of the fight.
class FindNonCcTargetStrategy : public FindTargetStrategy
{
public:
    /// The strategy of a bot.
    FindNonCcTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI) {}

protected:
    /// Does somebody in the group keep this one out of the fight, or has it the icon for it?
    virtual bool IsCcTarget(Unit* attacker);
};

/// The base for values that choose one of the attackers.
class TargetValue : public UnitCalculatedValue
{
public:
    /// `checkInterval`: how long an answer is good, in seconds.
    TargetValue(PlayerbotAI* botAI, std::string const name = "target", int checkInterval = 1)
        : UnitCalculatedValue(botAI, name, checkInterval)
    {
    }

protected:
    /// Shows all attackers to the strategy. `exclusions`: these not.
    Unit* FindTarget(FindTargetStrategy* strategy, GuidSet const& exclusions = {});
};

/// Where the last long way of the bot ends.
class LastLongMoveValue : public CalculatedValue<WorldPosition>
{
public:
    /// The value "last long move" of a bot, looked up again after 30 seconds.
    LastLongMoveValue(PlayerbotAI* botAI)
        : CalculatedValue<WorldPosition>(botAI, "last long move", 30 * IN_MILLISECONDS)
    {
    }

    /// An empty place when there is none.
    WorldPosition Calculate() override;
};

/// The home of the bot.
class HomeBindValue : public CalculatedValue<WorldPosition>
{
public:
    /// The value "home bind" of a bot, looked up again after 30 seconds.
    HomeBindValue(PlayerbotAI* botAI) : CalculatedValue<WorldPosition>(botAI, "home bind", 30 * IN_MILLISECONDS) {}

    /// The place where its hearthstone brings it.
    WorldPosition Calculate() override;
};

/// With whom the bot stands and talks.
class TalkTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    /// Its name is "talk target", unless a class that builds on it gives another one.
    TalkTargetValue(PlayerbotAI* botAI, std::string const name = "talk target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy that the bot goes to, to begin a fight.
class PullTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    /// Its name is "pull target", unless a class that builds on it gives another one.
    PullTargetValue(PlayerbotAI* botAI, std::string const name = "pull target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy that the bot brings to the group, with the strategy "pull".
class PullStrategyTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    /// Its name is "pull strategy target", unless a class that builds on it gives another one.
    PullStrategyTargetValue(PlayerbotAI* botAI, std::string const name = "pull strategy target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy with this name that fights the bot.
class FindTargetValue : public UnitCalculatedValue, public Qualified
{
public:
    /// The value "find target" of a bot.
    FindTargetValue(PlayerbotAI* botAI) : UnitCalculatedValue(botAI, "find target", /*2 * IN_MILLISECONDS*/ 1) {}

public:
    /// nullptr when there is none.
    Unit* Calculate();
};

/// Finds a boss among the attackers.
class FindBossTargetStrategy : public FindTargetStrategy
{
public:
    /// The strategy of a bot.
    FindBossTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI) {}
    /// Keeps this one when it is a boss with a script.
    virtual void CheckAttacker(Unit* attacker, ThreatManager* threatManager);
};

/// The boss that fights against the group.
class BossTargetValue : public TargetValue, public Qualified
{
public:
    /// The value "boss target" of a bot, looked up again after 2 seconds.
    BossTargetValue(PlayerbotAI* botAI) : TargetValue(botAI, "boss target", 2 * IN_MILLISECONDS) {}

public:
    /// nullptr when there is none.
    Unit* Calculate();
};

/// The members that the bot heals, by order of a player.
class FocusHealTargetValue : public ManualSetValue<std::list<ObjectGuid>>
{
public:
    /// The value of a bot.
    FocusHealTargetValue(PlayerbotAI* botAI) : ManualSetValue<std::list<ObjectGuid>>(botAI, {}, "focus heal targets") {}
};

#endif
