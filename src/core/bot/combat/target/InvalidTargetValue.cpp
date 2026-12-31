/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "InvalidTargetValue.h"
#include "AttackersValue.h"
#include "EnemyPlayerValue.h"
#include "Playerbots.h"
#include "PvpValues.h"
#include "Unit.h"

// The bot walks to an enemy that it does not see (cmangos), as far as it looks for enemies. In a raid it drops the
// enemy.
bool InvalidTargetValue::IsLostFromSight(Unit* target)
{
    if (bot->GetMap()->IsRaid())
    {
        return !bot->IsWithinLOSInMap(target);
    }

    return !bot->IsWithinDistInMap(target, sPlayerbotAIConfig.SightDistance) &&
           AttackersValue::IsOutOfSight(target, bot);
}

bool InvalidTargetValue::Calculate()
{
    Unit* target = AI_VALUE(Unit*, qualifier);
    if (IsUnavailableCombatTarget(bot, target))
    {
        return true;
    }

    Unit* enemy = AI_VALUE(Unit*, "enemy player target");
    if (target && enemy && target == enemy && target->IsAlive())
    {
        return false;
    }

    if (target && qualifier == "current target")
    {
        // Not when it is the last creature of the fight or has the skull of the group, see AttackersValue. Otherwise
        // the bot drops it and chooses it again until the fear ends, and has no time to heal itself.
        bool isOutOfFight =
            AttackersValue::IsCrowdControlled(target) || (target->HasFearAura() && AttackersValue::IsOwnFight(botAI));
        if (isOutOfFight)
        {
            GuidVector const attackers = AI_VALUE(GuidVector, "attackers");
            isOutOfFight = std::find(attackers.begin(), attackers.end(), target->GetGUID()) == attackers.end();
        }

        return target->GetMapId() != bot->GetMapId() || target->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE) ||
               target->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE) || target->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE_2) ||
               !target->IsVisible() || !target->IsAlive() || isOutOfFight ||
               (target->IsCharmed() && target->IsPlayer() &&  // only a mind-controlled teammate is off limits
                target->ToPlayer()->GetTeamId(true) == bot->GetTeamId(true)) ||
               target->HasUnitState(UNIT_STATE_ISOLATED) || target->IsFriendlyTo(bot) ||
               !AttackersValue::IsPossibleTarget(target, bot) || IsLostFromSight(target) ||
               (target->IsPlayer() && !EnemyPlayerValue::IsReachable(bot, target));
    }

    return !target;
}
