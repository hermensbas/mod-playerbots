/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_JUMPARC_H
#define PLAYERBOTS_JUMPARC_H

#include "TravelMgr.h"

class Player;

/// The flight of a bot that jumps or is knocked back (cmangos: JumpAction::CalculateJumpParameters). For a player the
/// client calculates it; a bot has none.
class JumpArc
{
public:
    // The speed of a player that jumps up. It gets 1.64 yards high.
    static constexpr float JUMP_SPEED = 7.96f;

    enum class Facing
    {
        AHEAD,
        BACK,
        // As before the flight.
        FIXED
    };

    /// Empty when there is a wall, lava, or no ground up to `maxDrop` yards below.
    static JumpArc Jump(Player const* bot, WorldPosition const& start, float angle, float speed, float maxDrop);

    /// At a wall the bot falls down. Empty when it would land where it cannot walk on.
    static JumpArc Knockback(Player* bot, float angle, float speed, float verticalSpeed);

    /// Where the core stops a knockback (MotionMaster::MoveKnockbackFrom): at a wall, or at the edge of the navmesh.
    /// The core takes the time from the way and the speed, which can be 10 seconds for a push that goes almost straight
    /// up. Empty when the bot stays where it is.
    static JumpArc KnockbackToEdge(Player* bot, float angle, float speed, float verticalSpeed);

    /// Falls from where the bot is now, after something stopped it in the air.
    static void Drop(Player* bot);

    /// Is there no jump?
    bool IsEmpty() const { return !_time; }
    /// Where the bot comes down.
    WorldPosition const& GetLanding() const { return _landing; }
    /// Does the bot come down in water?
    bool IsInLiquid() const { return _isInLiquid; }
    /// In seconds.
    float GetTime() const { return _time; }
    /// From the highest point, as the core counts the damage.
    float GetFallHeight() const { return _top - _landing.GetPositionZ(); }
    /// Without damage at the landing.
    bool IsHarmless() const;

    /// The move of the bot before the flight goes on after it. `isKnocked`: the bot can still act in the air.
    void Fly(Player* bot, Facing facing, bool isKnocked = false) const;

private:
    /// Finds out where the bot comes down. Empty when it would fall too deep. `isKnocked`: something throws it.
    static JumpArc Calculate(Player const* bot, WorldPosition const& start, float angle, float speed,
                             float verticalSpeed, float maxDrop, bool isKnocked);

    WorldPosition _landing;
    float _time = 0.0f;
    float _top = 0.0f;
    bool _isInLiquid = false;
    bool _isInLava = false;
};

#endif
