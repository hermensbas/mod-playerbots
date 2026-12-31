/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SnareTargetValue.h"
#include "AiObjectContext.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "ServerFacade.h"

/// Is this one rooted or stunned?
static bool IsHeld(Unit const* unit)
{
    return unit->HasAuraType(SPELL_AURA_MOD_ROOT) || unit->HasAuraType(SPELL_AURA_MOD_STUN);
}

Unit* SnareTargetValue::Calculate()
{
    std::string const spell = qualifier;

    // cmangos: first the enemy player. The check on the way of moving below is for creatures and finds no player.
    Unit* enemy = AI_VALUE(Unit*, "enemy player target");
    if (enemy && enemy->IsPlayer() && !IsHeld(enemy) && botAI->IsInSpellReach(spell, enemy) &&
        (enemy->isMoving() || enemy->IsNonMeleeSpellCast(false) || enemy->GetVictim() == bot))
    {
        return enemy;
    }

    GuidVector attackers = botAI->GetAiObjectContext()->GetValue<GuidVector>("attackers")->Get();
    for (ObjectGuid const guid : attackers)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit)
        {
            continue;
        }

        if (!botAI->IsInSpellReach(spell, unit))
        {
            continue;
        }

        // cmangos: another player that fights somebody.
        if (unit->IsPlayer() && unit->GetVictim() && !IsHeld(unit))
        {
            return unit;
        }

        Unit* chaseTarget;
        switch (unit->GetMotionMaster()->GetCurrentMovementGeneratorType())
        {
            case FLEEING_MOTION_TYPE:
                return unit;
            case CHASE_MOTION_TYPE:
            {
                chaseTarget = ServerFacade::instance().GetChaseTarget(unit);
                if (!chaseTarget)
                {
                    continue;
                }
                Player* chaseTargetPlayer = ObjectAccessor::FindPlayer(chaseTarget->GetGUID());
                // check if need to snare
                bool shouldSnare = true;

                // do not slow down if bot is melee and mob/bot attack each other
                if (chaseTargetPlayer && !PlayerbotAI::IsRanged(bot) && chaseTargetPlayer == bot)
                {
                    shouldSnare = false;
                }

                if (!unit->isMoving())
                {
                    shouldSnare = false;
                }

                if (unit->HasAuraType(SPELL_AURA_MOD_ROOT))
                {
                    shouldSnare = false;
                }

                if (chaseTargetPlayer && shouldSnare && !PlayerbotAI::IsTank(chaseTargetPlayer))
                {
                    return unit;
                }
                break;
            }
            default:
                break;
        }
    }

    return nullptr;
}
