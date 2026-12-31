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
    MoveToFishAction(PlayerbotAI* botAI) : MovementAction(botAI, "move to fish") {}

    bool Execute(Event event) override;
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
    FishAction(PlayerbotAI* botAI) : Action(botAI, "fish") {}

    bool Execute(Event event) override;
    bool isUseful() override;

private:
    bool TakePole();
    // To a school of fish in reach, or else straight at the water.
    float GetCastOrientation(WorldPosition const& spot);

    uint32 _lastCast{0};
    uint32 _failedCasts{0};
};

/// The bot pulls the fish out when the bobber moves.
class UseFishingBobberAction : public Action
{
public:
    UseFishingBobberAction(PlayerbotAI* botAI) : Action(botAI, "use fishing bobber") {}

    bool Execute(Event event) override;
};

/// The weapons that the bot had before it fished, in its hands again.
class PutAwayFishingPoleAction : public Action
{
public:
    PutAwayFishingPoleAction(PlayerbotAI* botAI) : Action(botAI, "put away fishing pole") {}

    bool Execute(Event event) override;
};

/// The player, or the leader of the group, has its line in the water: find a place next to it.
class JoinFishingAction : public Action
{
public:
    JoinFishingAction(PlayerbotAI* botAI) : Action(botAI, "join fishing") {}

    bool Execute(Event event) override;

private:
    WorldPosition FindSpotNextTo(Player* player);
    bool IsSpotTaken(WorldPosition const& spot);

    uint32 _lastTold{0};
};

#endif
