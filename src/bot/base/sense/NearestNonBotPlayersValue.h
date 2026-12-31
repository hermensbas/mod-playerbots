/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTNONBOTPLAYERSVALUE_H
#define PLAYERBOTS_NEARESTNONBOTPLAYERSVALUE_H

#include "NearestUnitsValue.h"
#include "PlayerbotAIConfig.h"

class PlayerbotAI;

/// The real players near the bot.
class NearestNonBotPlayersValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot.
    NearestNonBotPlayersValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : NearestUnitsValue(botAI, "nearest non bot players", range, true)
    {
    }

protected:
    /// Everybody within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only real players, and no hidden game master.
    bool AcceptUnit(Unit* unit) override;
};

#endif
