/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FOLLOWACTIONS_H
#define PLAYERBOTS_FOLLOWACTIONS_H

#include "MovementActions.h"

class PlayerbotAI;

/// From cmangos: ends following when the bot is near enough ("wander").
class StopFollowAction : public MovementAction
{
public:
    StopFollowAction(PlayerbotAI* botAI) : MovementAction(botAI, "stop follow") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot goes after its leader, in the formation that was chosen.
class FollowAction : public MovementAction
{
public:
    FollowAction(PlayerbotAI* botAI, std::string const name = "follow") : MovementAction(botAI, name) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool CanDeadFollow(Unit* target);

private:
    bool IsOnOtherTransport(Player* master);
    bool IsBehindOnLift(Player* master);
    Position GetPlaceOnTransport(Player* master, Transport* transport);
    float GetDistanceOnTransport();
    bool FollowOnTransport(Player* master);
    bool IsFarFromPlayer();
    bool JourneyToPlayer(Player* master);

    // The bot travels to its far player.
    bool isTravelling = false;
    // The time of the last search for a way that found none.
    uint32 noWayTime = 0;
    uint32 mountTime = 0;
};

#endif
