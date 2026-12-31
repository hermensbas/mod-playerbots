/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTUNITSVALUE_H
#define PLAYERBOTS_NEARESTUNITSVALUE_H

#include "PlayerbotAIConfig.h"
#include "Unit.h"
#include "Value.h"

class PlayerbotAI;

/// The base for lists of players and creatures near the bot.
class NearestUnitsValue : public ObjectGuidListCalculatedValue
{
public:
    /// `range`: how far around the bot. `ignoreLos`: also those behind a wall.
    NearestUnitsValue(PlayerbotAI* botAI, std::string const name = "nearest units",
                      float range = sPlayerbotAIConfig.SightDistance, bool ignoreLos = false,
                      uint32 checkInterval = ONCE_PER_TURN)
        : ObjectGuidListCalculatedValue(botAI, name, checkInterval), range(range), ignoreLos(ignoreLos)
    {
    }

    /// Those that fit, and that the bot can see.
    GuidVector Calculate() override;

protected:
    /// Collects who is near.
    virtual void FindUnits(std::list<Unit*>& targets) = 0;
    /// Does this one belong in the list?
    virtual bool AcceptUnit(Unit* unit) = 0;

    float range;
    bool ignoreLos;
};

#endif
