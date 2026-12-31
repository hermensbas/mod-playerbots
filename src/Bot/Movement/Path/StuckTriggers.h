/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STUCKTRIGGERS_H
#define PLAYERBOTS_STUCKTRIGGERS_H

#include "Trigger.h"
#include <ctime>

/// A bot that was just freed gets some time to go on before the same trigger can free it again.
class StuckRearmTrigger : public Trigger
{
public:
    StuckRearmTrigger(PlayerbotAI* botAI, std::string const& name) : Trigger(botAI, name, 5) {}

    bool IsActive() override;

protected:
    virtual bool IsStuck() = 0;
};

/// A bot without a player makes no progress for some minutes.
class MoveStuckTrigger : public StuckRearmTrigger
{
public:
    MoveStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "move stuck") {}

protected:
    bool IsStuck() override;
};

/// A bot without a player makes no progress for a long time.
class MoveLongStuckTrigger : public StuckRearmTrigger
{
public:
    MoveLongStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "move long stuck") {}

protected:
    bool IsStuck() override;
};

/// A fight takes too long.
class CombatStuckTrigger : public StuckRearmTrigger
{
public:
    CombatStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "combat stuck") {}

protected:
    bool IsStuck() override;
};

/// A fight takes very long.
class CombatLongStuckTrigger : public StuckRearmTrigger
{
public:
    CombatLongStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "combat long stuck") {}

protected:
    bool IsStuck() override;
};

/// The bot stands still in a fight and nobody loses health, for example with a creature that cannot reach it.
class CombatStandoffTrigger : public Trigger
{
public:
    CombatStandoffTrigger(PlayerbotAI* botAI) : Trigger(botAI, "combat standoff", 5) {}

    bool IsActive() override;

private:
    time_t _standsSince = 0;
};

/// Another bot leads the group, and it is paused.
class LeaderIsAfkTrigger : public Trigger
{
public:
    LeaderIsAfkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "leader is afk", 10) {}

    bool IsActive() override;
};

/// The bot repeats one movement action and does not get anywhere, for example at a cliff.
class MovementLoopStuckTrigger : public Trigger
{
public:
    MovementLoopStuckTrigger(PlayerbotAI* botAI) : Trigger(botAI, "movement loop stuck", 5) {}

    bool IsActive() override;
};

#endif
