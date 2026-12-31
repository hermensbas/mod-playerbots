/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_VEHICLEACTIONS_H
#define PLAYERBOTS_VEHICLEACTIONS_H

#include "Event.h"
#include "MovementActions.h"

class PlayerbotAI;

/// The bot gets into a vehicle.
class EnterVehicleAction : public MovementAction
{
public:
    /// Its name is "enter vehicle", unless a class that builds on it gives another one.
    EnterVehicleAction(PlayerbotAI* botAI, std::string const& name = "enter vehicle") : MovementAction(botAI, name) {}

    /// Gets into the vehicle of its target, or the nearest one with a free seat.
    bool Execute(Event event) override;

protected:
    /// Gets into this one. `moveIfFar`: goes there first.
    bool EnterVehicle(Unit* vehicleBase, bool moveIfFar);
};

/// The bot gets out of its vehicle.
class LeaveVehicleAction : public MovementAction
{
public:
    /// Its name is "leave vehicle", unless a class that builds on it gives another one.
    LeaveVehicleAction(PlayerbotAI* botAI, std::string const& name = "leave vehicle") : MovementAction(botAI, name) {}

    /// Gets out.
    bool Execute(Event event) override;
};

#endif
