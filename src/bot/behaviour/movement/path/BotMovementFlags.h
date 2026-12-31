/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOTMOVEMENTFLAGS_H
#define PLAYERBOTS_BOTMOVEMENTFLAGS_H

#include "Define.h"

class Player;
class Unit;

/// Swimming, walking on water and flying. The client of a player sets these flags and reports them. A bot has no
/// client, so this does it, as Creature::UpdateMovementFlags of the core does for a creature.
class BotMovementFlags
{
public:
    // On a flying mount, not higher than this above the ground: the bot has landed.
    static constexpr float LANDED_HEIGHT = 5.0f;

    /// Some times each second: into the water and out of it, take-off after the player of the bot, and landing.
    static void Update(Player* bot, Player const* master);

    /// The bot flies from now on.
    static void TakeOff(Player* bot);
    /// The bot walks from now on.
    static void Land(Player* bot);
    /// The mount or the form that flies is gone. In the air the bot falls.
    static void EndFlight(Player* bot);

    /// The spell of somebody else lets the bot fly, such as Gravity Lapse: no mount and no flight form. Not in dungeons
    /// and raids, where the strategies move the bot. A ghost can have such a spell to get to its corpse.
    static bool IsLiftedBySpell(Player const* bot);
    /// It is in the air by such a spell. It fights and stays with its player there, but it does not travel, eat or
    /// mount: it falls when the spell ends.
    static bool IsFloating(Player const* bot);
    /// A floating bot flies in a straight line, so it must see the place. Not down to the ground: Gravity Lapse throws
    /// everybody up again who comes nearer than 4 yards to it.
    static bool CanFloatTo(Player const* bot, float x, float y, float z);

    /// Somebody flies, and the bot has nothing to fly with: it stays on the ground below.
    static bool StaysBelow(Player const* bot, Unit const* flyer);
    /// Moves the place to the ground or the water below it. False when there is none, such as between the islands of
    /// Outland.
    static bool PutBelow(Player const* bot, float x, float y, float& z);

    /// The ground, the roof or the water below a bot. The functions of the core only look for a roof 50 yards down.
    /// `ground`: without the water.
    static float GetSurfaceBelow(Unit const* unit, float* ground = nullptr);

    /// After a login or a change of map: a bot that was in the air there has no mount and no flight any more. A player
    /// would fall.
    static void PutOnGround(Player* bot);

    /// Can this one walk on water?
    static bool WalksOnWater(Unit const* unit);
    /// Before the bot goes under water. Not an effect of its own that others walk on too (Path of Frost): a player in
    /// the group would fall into the water.
    static void EndWaterWalking(Player* bot);
    /// The player of the bot is under water. With Water Walking the bot cannot follow.
    static bool IsMasterDiving(Player const* bot, Player const* master);
    /// In less deep water a player stands on the ground.
    static float GetSwimDepth(Unit const* unit);
};

#endif
