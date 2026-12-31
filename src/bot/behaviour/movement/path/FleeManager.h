/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FLEEMANAGER_H
#define PLAYERBOTS_FLEEMANAGER_H

#include "Common.h"
#include "TravelMgr.h"
#include <vector>

class Player;
class PlayerbotAI;

/// A point where the bot could run to, and how far the enemies are from it.
class FleePoint
{
public:
    /// A place to run to.
    FleePoint(float x, float y, float z) : x(x), y(y), z(z), sumDistance(0.0f), minDistance(0.0f) {}

    float x;
    float y;
    float z;

    float sumDistance;
    float minDistance;
    // Another creature that does not fight yet would attack the bot here.
    bool isNearOthers{false};
};

/// Searches a good point to run to, away from all enemies.
class FleeManager
{
public:
    /// `maxAllowedDistance`: how far it may run. `followAngle`: the direction that comes first.
    FleeManager(Player* bot, float maxAllowedDistance, float followAngle, bool forceMaxDistance = false,
                WorldPosition startPosition = WorldPosition());

    /// With `onlyQuiet`, only a place where no other creature joins the fight.
    bool CalculateDestination(float* rx, float* ry, float* rz, bool onlyQuiet = false);
    /// Yes when an enemy is near.
    bool isUseful();

private:
    /// An enemy to run away from.
    struct Enemy
    {
        Unit* unit;
        // Nearer than this it attacks the bot. 0 when it fights already.
        float attackRange;
        bool isVisible;
    };

    /// Finds places in all directions.
    void calculatePossibleDestinations(std::vector<FleePoint*>& points);
    /// The enemies that count, and from how far each attacks.
    std::vector<Enemy> GetEnemies(PlayerbotAI* botAI) const;
    /// Finds out how far the place is from all enemies.
    void calculateDistanceToCreatures(FleePoint* point, std::vector<Enemy> const& enemies) const;
    /// Frees the places.
    void cleanup(std::vector<FleePoint*>& points);
    /// The best place, or nullptr.
    FleePoint* selectOptimalDestination(std::vector<FleePoint*>& points);
    /// Is the first place better than the other one?
    bool isBetterThan(FleePoint* point, FleePoint* other);

    Player* bot;
    float maxAllowedDistance;
    bool forceMaxDistance;
    WorldPosition startPosition;
};

#endif
