/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FISHACTION_H
#define PLAYERBOTS_FISHACTION_H

#include "Action.h"
#include "MovementActions.h"

class Item;

/// The bot goes to the water to fish (cmangos: FishAction.cpp). The place is the value "fish spot".
class MoveToFishAction : public MovementAction
{
public:
    /// The action "move to fish" of a bot.
    MoveToFishAction(PlayerbotAI* botAI) : MovementAction(botAI, "move to fish") {}

    /// Walks to the place at the water. It gives up when it does not get nearer.
    bool Execute(Event event) override;
    /// Yes while the bot can fish and is not at its place yet.
    bool isUseful() override;

private:
    WorldPosition _spot;
    float _nearest{0.0f};
    uint32 _nearestTime{0};
    uint32 _lastMove{0};
};

/// The bot takes its fishing pole and casts the line.
class FishAction : public Action
{
public:
    /// The action "fish" of a bot.
    FishAction(PlayerbotAI* botAI) : Action(botAI, "fish") {}

    /// Turns to the water, takes the pole and casts the line.
    bool Execute(Event event) override;
    /// Yes when the bot is at its place and its line is not in the water.
    bool isUseful() override;

private:
    /// Takes the fishing pole in its hands, and remembers the weapons. False without a pole.
    bool TakePole();
    /// To a school of fish in reach, or else straight at the water.
    float GetCastOrientation(WorldPosition const& spot);

    uint32 _lastCast{0};
    uint32 _failedCasts{0};
};

/// The bot pulls the fish out when the bobber moves.
class UseFishingBobberAction : public Action
{
public:
    /// The action "use fishing bobber" of a bot.
    UseFishingBobberAction(PlayerbotAI* botAI) : Action(botAI, "use fishing bobber") {}

    /// Waits until a fish bites, and pulls it out.
    bool Execute(Event event) override;
};

/// The weapons that the bot had before it fished, in its hands again.
class PutAwayFishingPoleAction : public Action
{
public:
    /// The action "put away fishing pole" of a bot.
    PutAwayFishingPoleAction(PlayerbotAI* botAI) : Action(botAI, "put away fishing pole") {}

    /// Puts its weapons back in its hands. With full bags it tries again later.
    bool Execute(Event event) override;
};

/// The player, or the leader of the group, has its line in the water: find a place next to it.
class JoinFishingAction : public Action
{
public:
    /// The action "join fishing" of a bot.
    JoinFishingAction(PlayerbotAI* botAI) : Action(botAI, "join fishing") {}

    /// Finds a place next to the player, and tells when it has no fishing pole.
    bool Execute(Event event) override;

private:
    /// A free place at the water, left or right of the player. Empty when there is none.
    WorldPosition FindSpotNextTo(Player* player);
    /// Does another member of the group fish at this place?
    bool IsSpotTaken(WorldPosition const& spot);

    uint32 _lastTold{0};
};

#endif
