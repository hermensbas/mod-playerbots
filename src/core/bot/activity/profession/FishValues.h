/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FISHVALUES_H
#define PLAYERBOTS_FISHVALUES_H

#include "NamedObjectContext.h"
#include "TravelMgr.h"
#include "Value.h"

class Item;
class Player;
class PlayerbotAI;

namespace FishingHelpers
{
constexpr uint32 FISHING_SPELL = 7620;
// The first fishing pole. It is not sold by every vendor, so a random bot gets one.
constexpr uint32 FISHING_POLE = 6256;
// How far a bot may be from the player that it fishes with, and from its own spot.
constexpr float FISHING_RANGE = 30.0f;
// A bot that is farther from its player looks for a new place.
constexpr float NEXT_TO_PLAYER_RANGE = 16.0f;

bool IsFishingPole(Item const* item);
bool HasPoleInHand(Player const* player);
// In the hand or in the bags.
Item* FindFishingPole(Player* bot);
// The same, and a random bot gets a pole when it has none.
Item* GetFishingPole(Player* bot);
// The line is in the water.
bool IsFishing(Player const* player);
bool IsAtSpot(Player const* bot, WorldPosition const& spot);
// The water is deep enough and in sight, at the distance where the bobber lands (Spell, TARGET_DEST_CASTER_FISHING).
bool HasWaterInFront(Player const* bot, WorldPosition const& spot);
}  // namespace FishingHelpers

/// Where the bot fishes now: the place of its RPG status, or the one next to the player. Empty when it does not fish.
class FishSpotValue : public CalculatedValue<WorldPosition>
{
public:
    FishSpotValue(PlayerbotAI* botAI) : CalculatedValue<WorldPosition>(botAI, "fish spot") {}
    WorldPosition Calculate() override;
};

/// The place next to the player, or the leader of the group, that the bot fishes with (JoinFishingAction).
class FishSpotWithPlayerValue : public ManualSetValue<WorldPosition>
{
public:
    FishSpotWithPlayerValue(PlayerbotAI* botAI)
        : ManualSetValue<WorldPosition>(botAI, WorldPosition(), "fish spot with player")
    {
    }
};

/// The last time that the bot could not fish next to the player. It does not try again at once.
class FishSpotFailedValue : public ManualSetValue<uint32>
{
public:
    FishSpotFailedValue(PlayerbotAI* botAI) : ManualSetValue<uint32>(botAI, 0, "fish spot failed") {}
};

/// The weapons that the bot takes in its hands again after it has fished.
struct FishingWeapons
{
    ObjectGuid mainHand;
    ObjectGuid offHand;
    // A fight allows one weapon change at a time, so it can take more than one try.
    static constexpr uint32 MAX_TRIES = 5;
    uint32 tries{0};
    uint32 lastTry{0};
};

/// The weapons that the bot puts back on after fishing.
class FishingWeaponsValue : public ManualSetValue<FishingWeapons&>
{
public:
    FishingWeaponsValue(PlayerbotAI* botAI) : ManualSetValue<FishingWeapons&>(botAI, _weapons, "fishing weapons") {}

private:
    FishingWeapons _weapons;
};

/// The player that the bot follows has its line in the water, and the bot does not fish yet.
class CanJoinFishingValue : public BoolCalculatedValue
{
public:
    CanJoinFishingValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can join fishing") {}
    bool Calculate() override;
};

/// Whether the bot can fish at this place now.
class CanFishValue : public BoolCalculatedValue
{
public:
    CanFishValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can fish") {}
    bool Calculate() override;
};

/// Whether the line of the bot is in the water.
class CanOpenFishingBobberValue : public BoolCalculatedValue
{
public:
    CanOpenFishingBobberValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "can open fishing bobber") {}
    bool Calculate() override;
};

/// Whether the bot should put its weapons back on.
class DoneFishingValue : public BoolCalculatedValue
{
public:
    DoneFishingValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "done fishing") {}
    bool Calculate() override;
};

#endif
