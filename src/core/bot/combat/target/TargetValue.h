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

GuidSet GatherStrategyTargetExclusions(PlayerbotAI* botAI, TargetValueExclusionType type);
bool HasEnoughAoeTargets(PlayerbotAI* botAI, Position const& center, float range, uint32 minCount);
// Whether damage to all enemies there would wake up one that somebody put to sleep. Never in raids: they have their own
// scripts.
bool IsSleeperNear(PlayerbotAI* botAI, Position const& center, float range);

/// The base for choosing one of the attackers.
class FindTargetStrategy
{
public:
    FindTargetStrategy(PlayerbotAI* botAI) : result(nullptr), botAI(botAI) {}

    Unit* GetResult();
    virtual void CheckAttacker(Unit* attacker, ThreatManager* threatMgr) = 0;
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
    FindNonCcTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI) {}

protected:
    virtual bool IsCcTarget(Unit* attacker);
};

/// The base for values that choose one of the attackers.
class TargetValue : public UnitCalculatedValue
{
public:
    TargetValue(PlayerbotAI* botAI, std::string const name = "target", int checkInterval = 1)
        : UnitCalculatedValue(botAI, name, checkInterval)
    {
    }

protected:
    Unit* FindTarget(FindTargetStrategy* strategy, GuidSet const& exclusions = {});
};

/// Where the last long way of the bot ends.
class LastLongMoveValue : public CalculatedValue<WorldPosition>
{
public:
    LastLongMoveValue(PlayerbotAI* botAI)
        : CalculatedValue<WorldPosition>(botAI, "last long move", 30 * IN_MILLISECONDS)
    {
    }

    WorldPosition Calculate() override;
};

/// The home of the bot.
class HomeBindValue : public CalculatedValue<WorldPosition>
{
public:
    HomeBindValue(PlayerbotAI* botAI) : CalculatedValue<WorldPosition>(botAI, "home bind", 30 * IN_MILLISECONDS) {}

    WorldPosition Calculate() override;
};

/// With whom the bot stands and talks.
class TalkTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    TalkTargetValue(PlayerbotAI* botAI, std::string const name = "talk target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy that the bot goes to, to begin a fight.
class PullTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    PullTargetValue(PlayerbotAI* botAI, std::string const name = "pull target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy that the bot brings to the group, with the strategy "pull".
class PullStrategyTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    PullStrategyTargetValue(PlayerbotAI* botAI, std::string const name = "pull strategy target")
        : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, name)
    {
    }
};

/// The enemy with this name that fights the bot.
class FindTargetValue : public UnitCalculatedValue, public Qualified
{
public:
    FindTargetValue(PlayerbotAI* botAI) : UnitCalculatedValue(botAI, "find target", /*2 * IN_MILLISECONDS*/ 1) {}

public:
    Unit* Calculate();
};

/// Finds a boss among the attackers.
class FindBossTargetStrategy : public FindTargetStrategy
{
public:
    FindBossTargetStrategy(PlayerbotAI* botAI) : FindTargetStrategy(botAI) {}
    virtual void CheckAttacker(Unit* attacker, ThreatManager* threatManager);
};

/// The boss that fights against the group.
class BossTargetValue : public TargetValue, public Qualified
{
public:
    BossTargetValue(PlayerbotAI* botAI) : TargetValue(botAI, "boss target", 2 * IN_MILLISECONDS) {}

public:
    Unit* Calculate();
};

/// The members that the bot heals, by order of a player.
class FocusHealTargetValue : public ManualSetValue<std::list<ObjectGuid>>
{
public:
    FocusHealTargetValue(PlayerbotAI* botAI) : ManualSetValue<std::list<ObjectGuid>>(botAI, {}, "focus heal targets") {}
};

#endif
