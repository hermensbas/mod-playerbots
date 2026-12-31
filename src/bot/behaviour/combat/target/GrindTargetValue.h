/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GRINDTARGETVALUE_H
#define PLAYERBOTS_GRINDTARGETVALUE_H

#include "TargetValue.h"

class Player;
class PlayerbotAI;
class Unit;

/// The best creature near the bot to fight, for its quests or for experience.
class GrindTargetValue : public TargetValue
{
public:
    /// Its name is "grind target", unless a class that builds on it gives another one.
    GrindTargetValue(PlayerbotAI* botAI, std::string const name = "grind target")
        : TargetValue(botAI, name, ONCE_PER_TURN)
    {
    }

    /// One that fewer members attack comes first. nullptr when there is none.
    Unit* Calculate() override;

    /// cmangos "Attack before being attacked": the bot walks towards this creature, and it attacks the bot soon.
    static bool IsAboutToAttack(Player* bot, Unit* unit);
    /// Is this only a target to train on?
    static bool IsTrainingTarget(Unit const* unit);

private:
    /// How many of the group fight this one.
    uint32 GetTargetingPlayerCount(Unit* unit);
    /// The best creature that at most this many members fight, or nullptr.
    Unit* FindTargetForGrinding(uint32 assistCount);
    /// Does the bot need this creature for a quest or an order of its guild?
    bool needForQuest(Unit* target);
};

#endif
