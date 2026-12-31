/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PETITIONSIGNACTION_H
#define PLAYERBOTS_PETITIONSIGNACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot signs a charter for a guild or an arena team.
class PetitionSignAction : public Action
{
public:
    /// The action "petition sign" of a bot.
    PetitionSignAction(PlayerbotAI* botAI) : Action(botAI, "petition sign") {}

    /// Signs it, when it has no guild or team yet and likes the size.
    bool Execute(Event event) override;
};

#endif
