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
    /// The action "stop follow" of a bot.
    StopFollowAction(PlayerbotAI* botAI) : MovementAction(botAI, "stop follow") {}

    /// Stops.
    bool Execute(Event event) override;
    /// Yes while it follows somebody.
    bool isUseful() override;
};

/// The bot goes after its leader, in the formation that was chosen.
class FollowAction : public MovementAction
{
public:
    /// Its name is "follow", unless a class that builds on it gives another one.
    FollowAction(PlayerbotAI* botAI, std::string const name = "follow") : MovementAction(botAI, name) {}

    /// Goes to its place in the formation: on foot, onto a ship, or on a journey when it is far.
    bool Execute(Event event) override;
    /// Yes when the bot is too far from its place.
    bool isUseful() override;
    /// A ghost only follows another ghost.
    bool CanDeadFollow(Unit* target);

private:
    /// Is the player on another ship or lift than the bot, and near?
    bool IsOnOtherTransport(Player* master);
    /// Is the bot too far from the player on the same lift?
    bool IsBehindOnLift(Player* master);
    /// A free place next to the player on the ship.
    Position GetPlaceOnTransport(Player* master, Transport* transport);
    /// How near to the player it stands on a ship.
    float GetDistanceOnTransport();
    /// Puts the bot on the ship of its player, or off it.
    /// @return true when it did
    bool FollowOnTransport(Player* master);
    /// Is the player so far away that the bot should travel?
    bool IsFarFromPlayer();
    /// Travels to the player.
    /// @return false when there is no way, and then not again for some time
    bool JourneyToPlayer(Player* master);

    // The bot travels to its far player.
    bool isTravelling = false;
    // The time of the last search for a way that found none.
    uint32 noWayTime = 0;
    uint32 mountTime = 0;
};

#endif
