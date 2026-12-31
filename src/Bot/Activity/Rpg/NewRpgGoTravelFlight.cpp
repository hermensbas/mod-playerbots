/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgGoTravelFlight.h"
#include "AreaDefines.h"
#include "Creature.h"
#include "LastMovementValue.h"
#include "NewRpgInfo.h"
#include "ObjectDefines.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "TravelMgr.h"
#include "WithinAreaTrigger.h"

namespace
{
// The area trigger at Rut'theran Village that teleports to Darnassus.
constexpr uint32 RUT_THERAN_PORTAL_TRIGGER = 542;
}  // namespace

bool NewRpgGoTravelFlightAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    auto* dataPtr = std::get_if<NewRpgInfo::GoTravelFlight>(&info.data);
    if (!dataPtr)
    {
        return false;
    }

    auto& data = *dataPtr;
    if (!bot->IsInFlight() && SearchQuestGiverAndAcceptOrReward())
    {
        return true;
    }

    // Arrival: we had boarded a flight (data.inFlight) and we're no longer in
    // it → we just landed. Special-case Rut'theran: walk to the portal GO so
    // it teleports the bot into Darnassus, flipping the zone to AREA_DARNASSUS
    // so this branch falls through to ChangeToIdle on the next tick.
    if (data.inFlight && !bot->IsInFlight())
    {
        if (bot->GetZoneId() == AREA_TELDRASSIL)
        {
            // A bot fires an area trigger only through the "within area trigger" trigger: in the zone
            // of the portal, mark it so that its action teleports the bot.
            AreaTrigger const* portal = sObjectMgr->GetAreaTrigger(RUT_THERAN_PORTAL_TRIGGER);
            if (!portal)
            {
                info.ChangeToIdle();
                return true;
            }

            if (WithinAreaTrigger::IsPointInAreaTriggerZone(portal, bot->GetMapId(), bot->GetPositionX(),
                                                            bot->GetPositionY(), bot->GetPositionZ(), 0.5f))
            {
                AI_VALUE(LastMovement&, "last area trigger").lastAreaTrigger = RUT_THERAN_PORTAL_TRIGGER;
                return false;
            }

            static WorldPosition const rutTheranPortalEntrance(1, 8799.41f, 969.787f, 26.2409f, 0.0f);
            return MoveFarTo(rutTheranPortalEntrance);
        }
        info.ChangeToIdle();
        return true;
    }

    // Only the flight that this status takes counts (data.inFlight is set after TakeFlight). A flight
    // of the route to the flight master is not the arrival of this status.
    if (bot->IsInFlight())
    {
        ContinueTaxi();
        return false;
    }

    if (bot->GetDistance(data.flightMasterPos) > INTERACTION_DISTANCE)
    {
        return MoveFarTo(data.flightMasterPos);
    }

    info.EndTravel();

    Creature* flightMaster = bot->FindNearestCreature(data.flightMasterEntry, INTERACTION_DISTANCE * 3);
    if (!flightMaster || !flightMaster->IsAlive())
    {
        info.ChangeToIdle();
        return true;
    }

    if (!TakeFlight(data.path, flightMaster))
    {
        info.ChangeToIdle();
        return true;
    }

    data.inFlight = true;
    return true;
}
