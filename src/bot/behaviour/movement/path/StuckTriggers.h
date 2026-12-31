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
    /// `name`: the name of the trigger.
    StuckRearmTrigger(PlayerbotAI* botAI, std::string const& name) : Trigger(botAI, name, 5) {}

    /// Yes when the bot is stuck, and was not freed a short while ago.
    bool IsActive() override;

protected:
    /// Is the bot stuck?
    virtual bool IsStuck() = 0;
};

/// A bot without a player makes no progress for some minutes.
class MoveStuckTrigger : public StuckRearmTrigger
{
public:
    /// The trigger "move stuck" of a bot.
    MoveStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "move stuck") {}

protected:
    /// Yes when it did nothing useful and hardly moved.
    bool IsStuck() override;
};

/// A bot without a player makes no progress for a long time.
class MoveLongStuckTrigger : public StuckRearmTrigger
{
public:
    /// The trigger "move long stuck" of a bot.
    MoveLongStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "move long stuck") {}

protected:
    /// Yes when it did nothing useful and hardly moved.
    bool IsStuck() override;
};

/// A fight takes too long.
class CombatStuckTrigger : public StuckRearmTrigger
{
public:
    /// The trigger "combat stuck" of a bot.
    CombatStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "combat stuck") {}

protected:
    /// Yes when nobody loses health.
    bool IsStuck() override;
};

/// A fight takes very long.
class CombatLongStuckTrigger : public StuckRearmTrigger
{
public:
    /// The trigger "combat long stuck" of a bot.
    CombatLongStuckTrigger(PlayerbotAI* botAI) : StuckRearmTrigger(botAI, "combat long stuck") {}

protected:
    /// Yes when nobody loses health.
    bool IsStuck() override;
};

/// The bot stands still in a fight and nobody loses health, for example with a creature that cannot reach it.
class CombatStandoffTrigger : public Trigger
{
public:
    /// The trigger "combat standoff" of a bot.
    CombatStandoffTrigger(PlayerbotAI* botAI) : Trigger(botAI, "combat standoff", 5) {}

    /// Yes after some seconds without a change.
    bool IsActive() override;

private:
    time_t _standsSince = 0;
};

/// Another bot leads the group, and it is paused.
class LeaderIsAfkTrigger : public Trigger
{
public:
    /// The trigger "leader is afk" of a bot.
    LeaderIsAfkTrigger(PlayerbotAI* botAI) : Trigger(botAI, "leader is afk", 10) {}

    /// Yes when it is.
    bool IsActive() override;
};

/// The bot repeats one movement action and does not get anywhere, for example at a cliff.
class MovementLoopStuckTrigger : public Trigger
{
public:
    /// The trigger "movement loop stuck" of a bot.
    MovementLoopStuckTrigger(PlayerbotAI* botAI) : Trigger(botAI, "movement loop stuck", 5) {}

    /// Yes when this goes on for too long.
    bool IsActive() override;
};

#endif
