/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATSHORTCUTACTIONS_H
#define PLAYERBOTS_CHATSHORTCUTACTIONS_H

#include "MovementActions.h"

class PlayerbotAI;

/// The base for orders that change where the bot stays, guards or returns to.
class PositionsResetAction : public Action
{
public:
    /// The action with this name.
    PositionsResetAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    /// Forgets the place to return to.
    void ResetReturnPosition();
    /// Sets the place to return to.
    void SetReturnPosition(float x, float y, float z);
    /// Forgets where to stay.
    void ResetStayPosition();
    /// Sets where to stay.
    void SetStayPosition(float x, float y, float z);
    /// Sets what to guard.
    void SetGuardPosition(float x, float y, float z);
};

/// The order "follow".
class FollowChatShortcutAction : public MovementAction
{
public:
    /// The action "follow chat shortcut" of a bot.
    FollowChatShortcutAction(PlayerbotAI* botAI) : MovementAction(botAI, "follow chat shortcut") {}

    /// Follows its player from now on, and comes to them.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// The order "stay".
class StayChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "stay chat shortcut" of a bot.
    StayChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "stay chat shortcut") {}

    /// Stays where it is from now on.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// Follows loosely (from cmangos).
class WanderChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "wander chat shortcut" of a bot.
    WanderChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "wander chat shortcut") {}

    /// Follows loosely from now on.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// The end of follow, stay and guard: the bot does its own things.
class FreeChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "free chat shortcut" of a bot.
    FreeChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "free chat shortcut") {}

    /// Switches the other orders for moving off.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// Stays around this place and comes back to it after a fight (from cmangos).
class GuardChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "guard chat shortcut" of a bot.
    GuardChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "guard chat shortcut") {}

    /// Guards this place from now on.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// The order "move from group": the bot keeps away from the others.
class MoveFromGroupChatShortcutAction : public Action
{
public:
    /// The action "move from group chat shortcut" of a bot.
    MoveFromGroupChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "move from group chat shortcut") {}

    /// Switches the strategy on.
    bool Execute(Event event) override;
};

/// The order "flee": the bot follows, and does not fight.
class FleeChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "flee chat shortcut" of a bot.
    FleeChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "flee chat shortcut") {}

    /// Follows from now on, and does nothing else.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// The order "runaway": the bot runs away from its player.
class GoawayChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "runaway chat shortcut" of a bot.
    GoawayChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "runaway chat shortcut") {}

    /// Runs away from now on.
    bool Execute(Event event) override;
};

/// The order "grind": the bot fights what is near it.
class GrindChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "grind chat shortcut" of a bot.
    GrindChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "grind chat shortcut") {}

    /// Fights from now on.
    bool Execute(Event event) override;
    /// Yes: an order counts always.
    bool isUsefulWithoutControl() override { return true; }
};

/// The order "tank attack": only tanks attack.
class TankAttackChatShortcutAction : public PositionsResetAction
{
public:
    /// The action "tank attack chat shortcut" of a bot.
    TankAttackChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "tank attack chat shortcut") {}

    /// Attacks the target of its player, when it is a tank.
    bool Execute(Event event) override;
};

/// The order "max dps": the bot does all the damage it can.
class MaxDpsChatShortcutAction : public Action
{
public:
    /// The action "max dps chat shortcut" of a bot.
    MaxDpsChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "max dps chat shortcut") {}

    /// Switches the strategies for it on.
    bool Execute(Event event) override;
};

#endif
