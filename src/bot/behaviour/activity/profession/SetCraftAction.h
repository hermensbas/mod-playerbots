/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SETCRAFTACTION_H
#define PLAYERBOTS_SETCRAFTACTION_H

#include "Action.h"
#include "CraftValue.h"

class Player;
class PlayerbotAI;

/// The order "craft": what the bot should make for the player.
class SetCraftAction : public Action
{
public:
    /// The action "craft" of a bot.
    SetCraftAction(PlayerbotAI* botAI) : Action(botAI, "craft") {}

    /// Remembers what to make, shows it again, or forgets it.
    bool Execute(Event event) override;

    /// What the bot asks for its work, in copper.
    static uint32 GetCraftFee(CraftData& craftData);

private:
    /// Tells what it will make, what it needs for it and what it costs.
    void TellCraft();
    /// Tells the player its professions, as links.
    void TellProfessions(Player* requester);
};

#endif
