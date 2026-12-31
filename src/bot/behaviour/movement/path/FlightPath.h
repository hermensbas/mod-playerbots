/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FLIGHTPATH_H
#define PLAYERBOTS_FLIGHTPATH_H

#include "MoveSplineInitArgs.h"
#include "TravelMgr.h"

class Player;
class TravelPath;

/// The way of a bot on its flying mount (cmangos: MovementAction::FlyDirect). cmangos sends the bot along a straight
/// line, and the line that makes it climb is commented out there. This way follows the ground: it has a point every
/// STEP yards, above the highest thing around it, and it goes around the places where nobody may fly.
class FlightPath
{
public:
    // A landing place nearer than this: straight to it.
    static constexpr float STEP = 15.0f;

    /// One part of the way: the status of a bot, a fight or the goal can change before the end. `side`: on which side
    /// it goes around a no-fly zone, 1 or -1, or 0 when it is free. It stays the same on the way to one goal.
    FlightPath(Player const* bot, WorldPosition const& start, WorldPosition const& landing, float& side);

    /// Where the bot lands for a goal: there, or at the last place of the way to it that is under the open sky, for
    /// example the entrance of a cave, or a portal to another map. `lastPath`: the trip that is in progress.
    static bool FindLanding(Player* bot, WorldPosition start, WorldPosition goal, TravelPath& lastPath,
                            WorldPosition& landing);
    /// Is there nothing above this place?
    static bool IsUnderOpenSky(Player const* bot, WorldPosition const& position);

    /// The server takes the mount away in a no-fly zone, and the bot falls on a roof or into a tower (Dalaran).
    [[nodiscard]] bool IsAllowed() const;
    /// Does this way end on the ground?
    [[nodiscard]] bool IsLanding() const { return _isLanding; }
    /// Over the ground, in yards.
    [[nodiscard]] float GetGroundLength() const { return _groundLength; }
    /// With the climb.
    [[nodiscard]] float GetLength() const;
    /// The points of the way.
    [[nodiscard]] Movement::PointsArray const& GetPoints() const { return _points; }

private:
    /// The highest thing at this place: ground, water, houses.
    [[nodiscard]] float GetTop(float x, float y) const;
    /// `turn`: away from the straight line, in radians.
    void SetPoints(float turn);
    /// Turns to the side until the way is free. `side`: the last side, so that it does not turn back.
    void TurnAround(float& side);
    /// Lifts the points until nothing is in the way.
    void ClimbOverObstacles();

    Player const* _bot;
    WorldPosition const _start;
    WorldPosition const _landing;
    float const _distance;
    float _groundLength = 0.0f;
    bool _isLanding = false;
    // The first point after the climb at the start.
    size_t _firstPoint = 0;
    Movement::PointsArray _points;
};

#endif
