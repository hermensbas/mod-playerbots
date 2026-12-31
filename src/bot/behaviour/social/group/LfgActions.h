/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LFGACTIONS_H
#define PLAYERBOTS_LFGACTIONS_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The bot signs up for the dungeon finder.
class LfgJoinAction : public InventoryAction
{
public:
    /// Its name is "lfg join", unless a class that builds on it gives another one.
    LfgJoinAction(PlayerbotAI* botAI, std::string const name = "lfg join") : InventoryAction(botAI, name) {}

    /// Signs up.
    bool Execute(Event event) override;
    /// Yes for a bot of the world that has time, when players wait too.
    bool isUseful() override;

protected:
    /// Chooses dungeons and roles, and signs up.
    bool JoinLFG();
    /// Tank, healer or damage dealer, by its talents.
    uint32 GetRoles();
};

/// The bot accepts a group of the dungeon finder.
class LfgAcceptAction : public LfgJoinAction
{
public:
    /// The action "lfg accept" of a bot.
    LfgAcceptAction(PlayerbotAI* botAI) : LfgJoinAction(botAI, "lfg accept") {}

    /// Accepts, when it is not busy.
    bool Execute(Event event) override;
    /// Always.
    bool isUseful() override { return true; }
};

/// The bot tells the dungeon finder its role.
class LfgRoleCheckAction : public LfgJoinAction
{
public:
    /// The action "lfg role check" of a bot.
    LfgRoleCheckAction(PlayerbotAI* botAI) : LfgJoinAction(botAI, "lfg role check") {}

    /// Tells it.
    bool Execute(Event event) override;
    /// Always.
    bool isUseful() override { return true; }
};

/// Somebody wants to kick a member out of a group of the dungeon finder.
class LfgBootVoteAction : public Action
{
public:
    /// The action "lfg boot vote" of a bot.
    LfgBootVoteAction(PlayerbotAI* botAI) : Action(botAI, "lfg boot vote") {}

    /// Votes yes.
    bool Execute(Event event) override;
};

/// The bot stops waiting for the dungeon finder.
class LfgLeaveAction : public Action
{
public:
    /// The action "lfg leave" of a bot.
    LfgLeaveAction(PlayerbotAI* botAI) : Action(botAI, "lfg leave") {}

    /// Leaves the queue.
    bool Execute(Event event) override;
    /// Always.
    bool isUseful() override;
};

/// The bot goes into the dungeon of the dungeon finder, or out of it.
class LfgTeleportAction : public Action
{
public:
    /// The action "lfg teleport" of a bot.
    LfgTeleportAction(PlayerbotAI* botAI) : Action(botAI, "lfg teleport") {}

    /// Goes in or out.
    bool Execute(Event event) override;
};

#endif
