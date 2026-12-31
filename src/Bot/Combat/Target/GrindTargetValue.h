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
    GrindTargetValue(PlayerbotAI* botAI, std::string const name = "grind target")
        : TargetValue(botAI, name, ONCE_PER_TURN)
    {
    }

    Unit* Calculate() override;

    // cmangos "Attack before being attacked": the bot walks towards this creature, and it attacks the bot soon.
    static bool IsAboutToAttack(Player* bot, Unit* unit);
    static bool IsTrainingTarget(Unit const* unit);

private:
    uint32 GetTargetingPlayerCount(Unit* unit);
    Unit* FindTargetForGrinding(uint32 assistCount);
    bool needForQuest(Unit* target);
};

#endif
