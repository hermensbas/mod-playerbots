/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ENEMYPLAYERVALUE_H
#define PLAYERBOTS_ENEMYPLAYERVALUE_H

#include "PlayerbotAIConfig.h"
#include "PossibleTargetsValue.h"
#include "TargetValue.h"

class PlayerbotAI;
class Unit;

/// The players of the other side near the bot.
class NearestEnemyPlayersValue : public PossibleTargetsValue
{
public:
    /// `range`: how far around the bot.
    NearestEnemyPlayersValue(PlayerbotAI* botAI, float range = sPlayerbotAIConfig.EnemyPlayerSearchDistance)
        : PossibleTargetsValue(botAI, "nearest enemy players", range)
    {
    }

public:
    /// Only players of the other side whom the bot may attack.
    bool AcceptUnit(Unit* unit) override;
};

/// The player of the other side that the bot should attack.
class EnemyPlayerValue : public UnitCalculatedValue
{
public:
    /// Its name is "enemy player", unless a class that builds on it gives another one.
    EnemyPlayerValue(PlayerbotAI* botAI, std::string const name = "enemy player")
        : UnitCalculatedValue(botAI, name, 1 * IN_MILLISECONDS)
    {
    }

    /// One that is near or attacks the group, or nullptr.
    Unit* Calculate() override;
    /// From cmangos: an enemy under the map, on a roof or on a ledge without a way is near, but the bot never gets
    /// there.
    static bool IsReachable(Player* bot, Unit* enemy);

private:
    /// How far away an enemy player may be: in a battleground less than outside.
    float GetMaxAttackDistance();
};

#endif
