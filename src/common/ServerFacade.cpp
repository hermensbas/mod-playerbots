/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ServerFacade.h"
#include "Creature.h"
#include "Player.h"
#include "TargetedMovementGenerator.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include <algorithm>

float ServerFacade::GetDistance2d(Unit* unit, WorldObject* wo)
{
    ASSERT_NOTNULL(unit);
    ASSERT_NOTNULL(wo);

    float dist = unit->GetDistance2d(wo);
    return std::round(dist * 10.0f) / 10.0f;
}

float ServerFacade::GetDistance2d(Unit* unit, float x, float y)
{
    float dist = unit->GetDistance2d(x, y);
    return std::round(dist * 10.0f) / 10.0f;
}

float ServerFacade::GetAttackDistance(Unit const* attacker, Player const* target)
{
    if (Creature const* creature = attacker->ToCreature())
    {
        return creature->GetAttackDistance(target);
    }

    constexpr float DETECTION_RANGE = 18.0f;
    constexpr float MIN_DISTANCE = 5.0f;
    constexpr int32 MAX_LEVELS_BELOW = -25;
    int32 const levelDiff = std::max(int32(target->GetLevel()) - int32(attacker->GetLevel()), MAX_LEVELS_BELOW);
    float const distance = DETECTION_RANGE - float(levelDiff) +
                           attacker->GetTotalAuraModifier(SPELL_AURA_MOD_DETECT_RANGE) +
                           target->GetTotalAuraModifier(SPELL_AURA_MOD_DETECTED_RANGE);
    return std::max(distance, MIN_DISTANCE) * sWorld->getFloatConfig(RATE_CREATURE_AGGRO);
}

bool ServerFacade::IsDistanceLessThan(float dist1, float dist2)
{
    // return dist1 - dist2 < sPlayerbotAIConfig.TargetPosRecalcDistance;
    return dist1 < dist2;
}

bool ServerFacade::IsDistanceGreaterThan(float dist1, float dist2)
{
    // return dist1 - dist2 > sPlayerbotAIConfig.TargetPosRecalcDistance;
    return dist1 > dist2;
}

bool ServerFacade::IsDistanceGreaterOrEqualThan(float dist1, float dist2)
{
    return !IsDistanceLessThan(dist1, dist2);
}

bool ServerFacade::IsDistanceLessOrEqualThan(float dist1, float dist2)
{
    return !IsDistanceGreaterThan(dist1, dist2);
}

void ServerFacade::SetFacingTo(Player* bot, WorldObject* wo, bool /*force*/)
{
    if (!bot)
    {
        return;
    }

    float angle = bot->GetAngle(wo);

    // if (!force && bot->isMoving())
    //     bot->SetFacingTo(bot->GetAngle(wo));
    // else
    // {
    bot->SetOrientation(angle);

    if (!bot->IsRooted())
    {
        // enforce (bool self) true otherwhise when using real-client with SelfBot wont
        // recieve update; e.g. will not face the target when using (mostly ranged) attack
        bot->SendMovementFlagUpdate(true);
    }
}

Unit* ServerFacade::GetChaseTarget(Unit* target)
{
    MovementGenerator* movementGen = target->GetMotionMaster()->top();
    if (movementGen && movementGen->GetMovementGeneratorType() == CHASE_MOTION_TYPE)
    {
        if (target->IsPlayer())
        {
            return static_cast<ChaseMovementGenerator<Player> const*>(movementGen)->GetTarget();
        }

        return static_cast<ChaseMovementGenerator<Creature> const*>(movementGen)->GetTarget();
    }

    return nullptr;
}

void ServerFacade::SendPacket(Player* player, WorldPacket* packet)
{
    player->GetSession()->SendPacket(packet);
}
