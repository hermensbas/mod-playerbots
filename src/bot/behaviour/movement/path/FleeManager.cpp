/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FleeManager.h"
#include "BotPathGenerator.h"
#include "Playerbots.h"
#include "ServerFacade.h"

FleeManager::FleeManager(Player* bot, float maxAllowedDistance, float /*followAngle*/, bool forceMaxDistance,
                         WorldPosition startPosition)
    : bot(bot),
      maxAllowedDistance(maxAllowedDistance),
      forceMaxDistance(forceMaxDistance),
      startPosition(startPosition ? startPosition : WorldPosition(bot))
{
}

std::vector<FleeManager::Enemy> FleeManager::GetEnemies(PlayerbotAI* botAI) const
{
    std::vector<Enemy> enemies;
    GuidVector const units = *botAI->GetAiObjectContext()->GetValue<GuidVector>("possible targets no los");
    // A ghost looks for a spot beside its corpse, and can still be behind a wall or far away.
    bool const isGhost = bot->HasPlayerFlag(PLAYER_FLAGS_GHOST);
    for (ObjectGuid const guid : units)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit)
        {
            continue;
        }

        Creature* creature = unit->ToCreature();
        bool const canAttack = creature && !creature->GetVictim() && creature->IsHostileTo(bot);
        enemies.push_back({unit,
                           canAttack ? creature->GetAttackDistance(bot) + sPlayerbotAIConfig.FollowDistance : 0.0f,
                           isGhost || bot->IsWithinLOSInMap(unit)});
    }

    return enemies;
}

void FleeManager::calculateDistanceToCreatures(FleePoint* point, std::vector<Enemy> const& enemies) const
{
    point->minDistance = -1.0f;
    point->sumDistance = 0.0f;
    for (Enemy const& enemy : enemies)
    {
        float const d = ServerFacade::instance().GetDistance2d(enemy.unit, point->x, point->y);
        // One behind a wall or on another floor is no reason to stay (cmangos). It can only join the fight.
        if (enemy.isVisible)
        {
            point->sumDistance += d;
            if (point->minDistance < 0 || point->minDistance > d)
            {
                point->minDistance = d;
            }
        }

        if (d < enemy.attackRange)
        {
            point->isNearOthers = true;
        }
    }
}

/// Is this angle too near to one in the list?
bool intersectsOri(float angle, std::vector<float>& angles, float angleIncrement)
{
    for (std::vector<float>::iterator i = angles.begin(); i != angles.end(); ++i)
    {
        float ori = *i;
        if (abs(angle - ori) < angleIncrement)
        {
            return true;
        }
    }

    return false;
}

void FleeManager::calculatePossibleDestinations(std::vector<FleePoint*>& points)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }
    Unit* target = *botAI->GetAiObjectContext()->GetValue<Unit*>("current target");

    float botPosX = startPosition.GetPositionX();
    float botPosY = startPosition.GetPositionY();
    float botPosZ = startPosition.GetPositionZ();

    FleePoint start(botPosX, botPosY, botPosZ);
    // The same for each point: there are hundreds of them.
    std::vector<Enemy> const enemies = GetEnemies(botAI);
    calculateDistanceToCreatures(&start, enemies);

    std::vector<float> enemyOri;
    for (Enemy const& enemy : enemies)
    {
        enemyOri.push_back(bot->GetAngle(enemy.unit));
    }

    // Never 0, or the search has no end.
    float const distIncrement = std::max(
        {1.0f, sPlayerbotAIConfig.FollowDistance, (maxAllowedDistance - sPlayerbotAIConfig.TooCloseDistance) / 10.0f});
    for (float dist = maxAllowedDistance; dist >= sPlayerbotAIConfig.TooCloseDistance; dist -= distIncrement)
    {
        float angleIncrement = std::max(M_PI / 20, M_PI / 4 / (1.0 + dist - sPlayerbotAIConfig.TooCloseDistance));
        for (float add = 0.0f; add < M_PI / 4 + angleIncrement; add += angleIncrement)
        {
            for (float angle = add; angle < add + 2 * static_cast<float>(M_PI) + angleIncrement;
                 angle += static_cast<float>(M_PI) / 4)
            {
                if (intersectsOri(angle, enemyOri, angleIncrement))
                {
                    continue;
                }

                float x = botPosX + cos(angle) * dist, y = botPosY + sin(angle) * dist, z = botPosZ + CONTACT_DISTANCE;
                if (forceMaxDistance && ServerFacade::instance().IsDistanceLessThan(
                                            ServerFacade::instance().GetDistance2d(bot, x, y),
                                            maxAllowedDistance - sPlayerbotAIConfig.TooCloseDistance))
                {
                    continue;
                }

                BotPathGenerator::RaiseToHill(bot, x, y, z);
                bot->UpdateAllowedPositionZ(x, y, z);

                Map* map = startPosition.getMap();
                if (map && map->IsInWater(bot->GetPhaseMask(), x, y, z, bot->GetCollisionHeight()))
                {
                    continue;
                }

                if ((!bot->HasPlayerFlag(PLAYER_FLAGS_GHOST) && !bot->IsWithinLOS(x, y, z)) ||
                    (target && !target->IsWithinLOS(x, y, z)))
                {
                    continue;
                }

                FleePoint* point = new FleePoint(x, y, z);
                calculateDistanceToCreatures(point, enemies);

                if (ServerFacade::instance().IsDistanceGreaterOrEqualThan(point->minDistance - start.minDistance,
                                                                          sPlayerbotAIConfig.FollowDistance))
                {
                    points.push_back(point);
                }
                else
                {
                    delete point;
                }
            }
        }
    }
}

void FleeManager::cleanup(std::vector<FleePoint*>& points)
{
    for (std::vector<FleePoint*>::iterator i = points.begin(); i != points.end(); i++)
    {
        delete *i;
    }

    points.clear();
}

bool FleeManager::isBetterThan(FleePoint* point, FleePoint* other)
{
    if (point->isNearOthers != other->isNearOthers)
    {
        return other->isNearOthers;
    }

    return point->sumDistance - other->sumDistance > 0;
}

FleePoint* FleeManager::selectOptimalDestination(std::vector<FleePoint*>& points)
{
    FleePoint* best = nullptr;
    for (std::vector<FleePoint*>::iterator i = points.begin(); i != points.end(); i++)
    {
        FleePoint* point = *i;
        if (!best || isBetterThan(point, best))
        {
            best = point;
        }
    }

    return best;
}

bool FleeManager::CalculateDestination(float* rx, float* ry, float* rz, bool onlyQuiet)
{
    std::vector<FleePoint*> points;
    calculatePossibleDestinations(points);

    FleePoint* point = selectOptimalDestination(points);
    if (!point || (onlyQuiet && point->isNearOthers))
    {
        cleanup(points);
        return false;
    }

    *rx = point->x;
    *ry = point->y;
    *rz = point->z;

    cleanup(points);
    return true;
}

bool FleeManager::isUseful()
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return false;
    }
    GuidVector units = *botAI->GetAiObjectContext()->GetValue<GuidVector>("possible targets no los");
    for (GuidVector::iterator i = units.begin(); i != units.end(); ++i)
    {
        Unit* unit = botAI->GetUnit(*i);
        if (!unit)
        {
            continue;
        }

        float const range = ServerFacade::instance().GetAttackDistance(unit, bot);
        if (startPosition.sqDistance(WorldPosition(unit)) < range * range)
        {
            return true;
        }

        // float d = ServerFacade::instance().GetDistance2d(unit, bot);
        // if (ServerFacade::instance().IsDistanceLessThan(d, sPlayerbotAIConfig.AggroDistance)) return true;
    }

    return false;
}
