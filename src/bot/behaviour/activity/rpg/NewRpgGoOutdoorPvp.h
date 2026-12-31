/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGGOOUTDOORPVP_H
#define PLAYERBOTS_NEWRPGGOOUTDOORPVP_H

#include "NewRpgBaseAction.h"
#include "OutdoorPvP.h"

/// The bot takes and guards the towers of a zone.
class NewRpgGoOutdoorPvpAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg go outdoor pvp" of a bot.
    NewRpgGoOutdoorPvpAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go outdoor pvp") {}

    /// Goes to a tower that is not its own yet, and walks around there.
    virtual bool Execute(Event event) override;
    /// Chooses a tower: one of the enemy or without an owner first. nullptr when there is none.
    OPvPCapturePoint* SelectNewObjective(OutdoorPvP::OPvPCapturePointMap const& capturePointMap);

private:
    /// Walks around the tower, so that it counts for its side.
    bool PatrolCapturePoint(GameObject* objectiveGO, float radius);
};

#endif
