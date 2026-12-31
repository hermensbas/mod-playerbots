/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTFRIENDLYPLAYERSVALUE_H
#define PLAYERBOTS_NEARESTFRIENDLYPLAYERSVALUE_H

#include "NearestUnitsValue.h"
#include "PlayerbotAIConfig.h"

class PlayerbotAI;

/// The friendly players near the bot.
class NearestFriendlyPlayersValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot.
    NearestFriendlyPlayersValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : NearestUnitsValue(botAI, "nearest friendly players", range)
    {
    }

protected:
    /// All friends within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only other players, and only those that the bot can see.
    bool AcceptUnit(Unit* unit) override;
};

#endif
