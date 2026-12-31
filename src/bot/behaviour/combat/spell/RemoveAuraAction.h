/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_REMOVEAURAACTION_H
#define PLAYERBOTS_REMOVEAURAACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "ra": takes an aura away from the bot.
class RemoveAuraAction : public Action
{
public:
    /// The action "ra" of a bot.
    RemoveAuraAction(PlayerbotAI* botAI);

    /// Takes it away.
    bool Execute(Event event) override;
};

#endif
