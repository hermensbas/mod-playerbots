/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDBUFFACTION_H
#define PLAYERBOTS_WORLDBUFFACTION_H

#include "Action.h"

class PlayerbotAI;
class Unit;

/// Gives the bot the world buffs from the settings.
class WorldBuffAction : public Action
{
public:
    /// The action "world buff" of a bot.
    WorldBuffAction(PlayerbotAI* botAI) : Action(botAI, "world buff") {}

    /// Gives those that are missing.
    bool Execute(Event event) override;

    /// The buffs from the settings that fit to this class, build and level, and are not there.
    static std::vector<uint32> NeedWorldBuffs(Unit* unit);
};

#endif
