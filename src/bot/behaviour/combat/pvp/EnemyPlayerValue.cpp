/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "EnemyPlayerValue.h"
#include "AttackersValue.h"
#include "BattlegroundEY.h"
#include "BattlegroundWS.h"
#include "CombatManager.h"
#include "Playerbots.h"
#include "PvpValues.h"
#include "ServerFacade.h"
#include "Vehicle.h"
#include <algorithm>
#include <limits>

/// In Warsong Gulch the flag of the own team, in the Eye of the Storm the only one.
static bool CarriesFlag(Player* bot, Unit* enemy)
{
    return enemy->HasAura(bot->GetTeamId() == TEAM_HORDE ? BG_WS_SPELL_WARSONG_FLAG : BG_WS_SPELL_SILVERWING_FLAG) ||
           enemy->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL);
}

/// Not an enemy under Polymorph and the like, or one that takes no damage now.
static bool CanFightNow(Player* bot, Unit* enemy)
{
    return AttackersValue::IsPossibleTarget(enemy, bot) && !AttackersValue::IsCrowdControlled(enemy) &&
           !enemy->HasUnitState(UNIT_STATE_ISOLATED);
}

bool NearestEnemyPlayersValue::AcceptUnit(Unit* unit)
{
    // Apply parent's filtering first (includes level difference checks)
    if (!PossibleTargetsValue::AcceptUnit(unit))
    {
        return false;
    }

    bool inCannon = botAI->IsInVehicle(false, true);
    Player* enemy = dynamic_cast<Player*>(unit);
    if (enemy && botAI->IsOpposing(enemy) && enemy->IsPvP() &&
        !sPlayerbotAIConfig.IsPvpProhibited(enemy->GetZoneId(), enemy->GetAreaId()) &&
        !enemy->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NON_ATTACKABLE_2) &&
        ((inCannon || !enemy->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE))) &&
        /*!enemy->HasStealthAura() && !enemy->HasInvisibilityAura()*/
        (bot->InBattleground() ? bot->CanSeeOrDetect(enemy) : enemy->CanSeeOrDetect(bot)) &&
        !(enemy->HasSpiritOfRedemptionAura()))
    {
        // If with master, only attack if master is PvP flagged
        Player* master = botAI->GetMaster();
        if (master && !master->IsPvP() && !master->IsFFAPvP())
        {
            return false;
        }

        return true;
    }

    return false;
}

Unit* EnemyPlayerValue::Calculate()
{
    bool controllingCannon = false;
    bool controllingVehicle = false;
    bool passenger = false;
    if (Vehicle* vehicle = bot->GetVehicle())
    {
        VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(bot);
        if (!seat || (!seat->CanControl() && !(seat->m_flags & VEHICLE_SEAT_FLAG_CAN_ATTACK)))
        {
            return nullptr;  // a passenger seat that can't attack
        }
        if (!seat->CanControl())
        {
            passenger = true;  // fights from its seat: it can't close in
        }
        else if (botAI->IsInVehicle(false, false, false, false, true))
        {
            controllingCannon = true;
        }
        else
        {
            controllingVehicle = true;
        }
    }

    // 1. Check units we are currently in PvP combat with, also the one that the bot attacks (cmangos). Without that one
    // the bot always finds another enemy, and changes its target all the time.
    Unit* best = nullptr;
    float bestScore = std::numeric_limits<float>::max();
    bool const isRanged = PlayerbotAI::IsRanged(bot);
    Unit* pVictim = bot->GetVictim();
    for (auto const& [guid, combatRef] : bot->GetCombatManager().GetPvPCombatRefs())
    {
        Unit* pTarget = combatRef->GetOther(bot);
        if (IsUnavailableCombatTarget(bot, pTarget))
        {
            continue;
        }
        if (!pTarget->IsPlayer() || !CanFightNow(bot, pTarget) ||
            !(bot->InBattleground() ? bot->CanSeeOrDetect(pTarget) : pTarget->CanSeeOrDetect(bot)) ||
            !bot->IsWithinDist(pTarget, VISIBILITY_DISTANCE_NORMAL))
        {
            continue;
        }

        if (CarriesFlag(bot, pTarget) && IsReachable(bot, pTarget))
        {
            return pTarget;
        }

        // cmangos: the weakest enemy for a ranged bot, the nearest one for a melee bot. Unlike there, a ranged bot does
        // not run to a weak enemy that is out of its range, and a melee bot stays on the one that it can hit.
        constexpr float outOfRange = 1.0e7f;
        float score = bot->GetDistance(pTarget);
        if (isRanged)
        {
            score = bot->IsWithinCombatRange(pTarget, botAI->GetRange("spell")) && bot->IsWithinLOSInMap(pTarget)
                        ? float(pTarget->GetHealth())
                        : outOfRange + score;
        }
        else if (pTarget == pVictim && bot->IsWithinMeleeRange(pTarget))
        {
            score = -1.0f;
        }

        if (score < bestScore && IsReachable(bot, pTarget))
        {
            best = pTarget;
            bestScore = score;
        }
    }

    if (best)
    {
        return best;
    }

    // 2. Find enemy player in range.

    GuidVector players = AI_VALUE(GuidVector, "nearest enemy players");
    float const maxAggroDistance = GetMaxAttackDistance();
    bool const isVictimNear = pVictim &&
                              std::find(players.begin(), players.end(), pVictim->GetGUID()) != players.end() &&
                              !IsUnavailableCombatTarget(bot, pVictim) && CanFightNow(bot, pVictim);
    for (auto const& gTarget : players)
    {
        Unit* pUnit = botAI->GetUnit(gTarget);
        if (!pUnit || IsUnavailableCombatTarget(bot, pUnit))
        {
            continue;
        }

        Player* pTarget = dynamic_cast<Player*>(pUnit);
        if (!pTarget)
        {
            continue;
        }

        if (pTarget == pVictim)
        {
            continue;
        }

        if (CarriesFlag(bot, pTarget) && IsReachable(bot, pTarget))
        {
            return pTarget;
        }

        // The bot attacks an enemy player already, only the first hit is still on its way.
        if (isVictimNear)
        {
            continue;
        }

        // Aggro weak enemies from further away.
        // If controlling mobile vehicle only agro close enemies (otherwise will never reach objective)
        uint32 const aggroDistance = passenger                                                        ? 30.0f
                                     : controllingVehicle                                             ? 5.0f
                                     : (controllingCannon || bot->GetHealth() > pTarget->GetHealth()) ? maxAggroDistance
                                                                                                      : 20.0f;
        if (!bot->IsWithinDist(pTarget, aggroDistance))
        {
            continue;
        }

        if (bot->IsWithinLOSInMap(pTarget) &&
            (controllingCannon || (fabs(bot->GetPositionZ() - pTarget->GetPositionZ()) < 30.0f)) &&
            IsReachable(bot, pTarget))
        {
            return pTarget;
        }
    }

    if (isVictimNear)
    {
        return pVictim;
    }

    // 3. Check party attackers.

    if (Group* pGroup = bot->GetGroup())
    {
        for (GroupReference* itr = pGroup->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* pMember = itr->GetSource();
            if (botAI->IsSafe(pMember))
            {
                if (pMember == bot)
                {
                    continue;
                }

                if (ServerFacade::instance().GetDistance2d(bot, pMember) > 30.0f)
                {
                    continue;
                }

                if (Unit* pAttacker = pMember->getAttackerForHelper())
                {
                    if (!IsUnavailableCombatTarget(bot, pAttacker) && pAttacker->IsPlayer() &&
                        bot->IsWithinDist(pAttacker, maxAggroDistance * 2.0f) && bot->IsWithinLOSInMap(pAttacker) &&
                        pAttacker != pVictim &&
                        (bot->InBattleground() ? bot->CanSeeOrDetect(pAttacker) : pAttacker->CanSeeOrDetect(bot)))
                    {
                        return pAttacker;
                    }
                }
            }
        }
    }

    return nullptr;
}

bool EnemyPlayerValue::IsReachable(Player* bot, Unit* enemy)
{
    // Slopes and stairs stay below this. So the search for a path is rare.
    constexpr float MAX_HEIGHT_WITHOUT_PATH = 10.0f;

    if (std::fabs(enemy->GetPositionZ() - bot->GetPositionZ()) <= MAX_HEIGHT_WITHOUT_PATH || bot->GetVehicle())
    {
        return true;
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (PlayerbotAI::IsRanged(bot) && botAI && bot->IsWithinCombatRange(enemy, botAI->GetRange("spell")) &&
        bot->IsWithinLOSInMap(enemy))
    {
        return true;
    }

    return WorldPosition(bot).canPathTo(WorldPosition(enemy), bot);
}

float EnemyPlayerValue::GetMaxAttackDistance()
{
    if (!bot->GetBattleground())
    {
        return 60.0f;
    }

    Battleground* bg = bot->GetBattleground();
    if (!bg)
    {
        return 40.0f;
    }

    BattlegroundTypeId bgType = bg->GetBgTypeID();
    if (bgType == BATTLEGROUND_RB)
    {
        bgType = bg->GetBgTypeID(true);
    }

    if (bgType == BATTLEGROUND_IC)
    {
        if (botAI->IsInVehicle(false, true))
        {
            return 120.0f;
        }
    }

    // From cmangos: after a while everybody goes for the goals.
    constexpr uint32 LONG_BATTLE = 20 * MINUTE * IN_MILLISECONDS;
    if (bgType == BATTLEGROUND_AV && bg->GetStartTime() > LONG_BATTLE)
    {
        return 10.0f;
    }

    return 40.0f;
}
