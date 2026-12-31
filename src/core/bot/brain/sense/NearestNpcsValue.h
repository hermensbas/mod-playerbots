/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTNPCSVALUE_H
#define PLAYERBOTS_NEARESTNPCSVALUE_H

#include "NearestUnitsValue.h"
#include "PlayerbotAIConfig.h"

class PlayerbotAI;

/// The creatures near the bot.
class NearestNpcsValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot. `ignoreLos`: also those behind a wall.
    NearestNpcsValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance, bool ignoreLos = false)
        : NearestUnitsValue(botAI, "nearest npcs", range, ignoreLos)
    {
    }

protected:
    /// Everybody within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Everybody but players.
    bool AcceptUnit(Unit* unit) override;
};

/// The hostile creatures near the bot.
class NearestHostileNpcsValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot.
    NearestHostileNpcsValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : NearestUnitsValue(botAI, "nearest hostile npcs", range)
    {
    }

protected:
    /// Everybody within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only creatures that are an enemy of the bot.
    bool AcceptUnit(Unit* unit) override;
};

/// The vehicles near the bot with a free seat.
class NearestVehiclesValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot.
    NearestVehiclesValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : NearestUnitsValue(botAI, "nearest vehicles", range)
    {
    }

protected:
    /// Everybody within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only vehicles with a free seat.
    bool AcceptUnit(Unit* unit) override;
};

/// The enemies near the bot, also the invisible helpers of traps and spells.
class NearestTriggersValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot.
    NearestTriggersValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : NearestUnitsValue(botAI, "nearest triggers", range)
    {
    }

protected:
    /// All enemies within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Everybody but players.
    bool AcceptUnit(Unit* unit) override;
};

#endif
