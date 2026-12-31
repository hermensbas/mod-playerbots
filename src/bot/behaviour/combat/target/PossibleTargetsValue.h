/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_POSSIBLETARGETSVALUE_H
#define PLAYERBOTS_POSSIBLETARGETSVALUE_H

#include "NearestUnitsValue.h"
#include "PlayerbotAIConfig.h"

class PlayerbotAI;

/// The enemies near the bot that it could fight.
class PossibleTargetsValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot. `ignoreLos`: also those behind a wall.
    PossibleTargetsValue(PlayerbotAI* botAI, std::string const name = "possible targets",
                         float range = sPlayerbotAIConfig.SightDistance, bool ignoreLos = false)
        : NearestUnitsValue(botAI, name, range, ignoreLos)
    {
    }

protected:
    /// All enemies within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only those that the bot may fight. A player of the other side only sometimes, by the levels.
    bool AcceptUnit(Unit* unit) override;
};

/// The enemies near the bot, also those that it cannot see.
class AllTargetsValue : public PossibleTargetsValue
{
public:
    /// `range`: how far around the bot.
    AllTargetsValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.SightDistance)
        : PossibleTargetsValue(botAI, "all targets", range, true)
    {
    }
};

/// The invisible helpers near the bot whose spells hurt.
class PossibleTriggersValue : public NearestUnitsValue
{
public:
    /// `range`: how far around the bot. `ignoreLos`: also those behind a wall.
    PossibleTriggersValue(PlayerbotAI* botAI, std::string const name = "possible triggers", float range = 15.0f,
                          bool ignoreLos = true)
        : NearestUnitsValue(botAI, name, range, ignoreLos, 1 * IN_MILLISECONDS)
    {
    }

protected:
    /// All enemies within the range.
    void FindUnits(std::list<Unit*>& targets) override;
    /// Only helpers that nobody can select, with a spell that makes damage again and again.
    bool AcceptUnit(Unit* unit) override;
};
#endif
