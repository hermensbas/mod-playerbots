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
    NewRpgGoOutdoorPvpAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg go outdoor pvp") {}

    virtual bool Execute(Event event) override;
    OPvPCapturePoint* SelectNewObjective(OutdoorPvP::OPvPCapturePointMap const& capturePointMap);

private:
    bool PatrolCapturePoint(GameObject* objectiveGO, float radius);
};

#endif
