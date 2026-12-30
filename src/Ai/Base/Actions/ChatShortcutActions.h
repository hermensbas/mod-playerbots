/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATSHORTCUTACTIONS_H
#define PLAYERBOTS_CHATSHORTCUTACTIONS_H

#include "MovementActions.h"

class PlayerbotAI;

class PositionsResetAction : public Action
{
public:
    PositionsResetAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    void ResetReturnPosition();
    void SetReturnPosition(float x, float y, float z);
    void ResetStayPosition();
    void SetStayPosition(float x, float y, float z);
    void SetGuardPosition(float x, float y, float z);
};

class FollowChatShortcutAction : public MovementAction
{
public:
    FollowChatShortcutAction(PlayerbotAI* botAI) : MovementAction(botAI, "follow chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

class StayChatShortcutAction : public PositionsResetAction
{
public:
    StayChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "stay chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

// Follows loosely (from cmangos).
class WanderChatShortcutAction : public PositionsResetAction
{
public:
    WanderChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "wander chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

/// The end of follow, stay and guard: the bot does its own things.
class FreeChatShortcutAction : public PositionsResetAction
{
public:
    FreeChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "free chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

// Stays around this place and comes back to it after a fight (from cmangos).
class GuardChatShortcutAction : public PositionsResetAction
{
public:
    GuardChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "guard chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

class MoveFromGroupChatShortcutAction : public Action
{
public:
    MoveFromGroupChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "move from group chat shortcut") {}

    bool Execute(Event event) override;
};

class FleeChatShortcutAction : public PositionsResetAction
{
public:
    FleeChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "flee chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

class GoawayChatShortcutAction : public PositionsResetAction
{
public:
    GoawayChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "runaway chat shortcut") {}

    bool Execute(Event event) override;
};

class GrindChatShortcutAction : public PositionsResetAction
{
public:
    GrindChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "grind chat shortcut") {}

    bool Execute(Event event) override;
    bool isUsefulWithoutControl() override { return true; }
};

class TankAttackChatShortcutAction : public PositionsResetAction
{
public:
    TankAttackChatShortcutAction(PlayerbotAI* botAI) : PositionsResetAction(botAI, "tank attack chat shortcut") {}

    bool Execute(Event event) override;
};

class MaxDpsChatShortcutAction : public Action
{
public:
    MaxDpsChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "max dps chat shortcut") {}

    bool Execute(Event event) override;
};

class NaxxChatShortcutAction : public Action
{
public:
    NaxxChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "naxx chat shortcut") {}
    virtual bool Execute(Event event);
};

class BwlChatShortcutAction : public Action
{
public:
    BwlChatShortcutAction(PlayerbotAI* botAI) : Action(botAI, "bwl chat shortcut") {}
    virtual bool Execute(Event event);
};
#endif
