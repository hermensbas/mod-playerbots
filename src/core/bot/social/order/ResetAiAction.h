/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RESETAIACTION_H
#define PLAYERBOTS_RESETAIACTION_H

#include "Action.h"

class PlayerbotAI;

/// The default strategies. "reset botAI" (full) also deletes all that the player told the bot. "reset ai soft" puts it
/// on top again, for a bot with a player.
class ResetAiAction : public Action
{
public:
    ResetAiAction(PlayerbotAI* botAI, bool isFull = true)
        : Action(botAI, isFull ? "reset botAI" : "reset ai soft"), _isFull(isFull)
    {
    }

    bool Execute(Event event) override;

private:
    void ResetValues();

    bool const _isFull;
};

/// Drops what the bot does now, so it chooses again. Its strategies and settings stay (cmangos ResetAction).
class ResetAction : public Action
{
public:
    ResetAction(PlayerbotAI* botAI) : Action(botAI, "reset") {}

    bool Execute(Event event) override;
};

#endif
