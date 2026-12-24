/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGACTION_H
#define PLAYERBOTS_NEWRPGACTION_H

#include "Duration.h"
#include "MovementActions.h"
#include "NewRpgBaseAction.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PlayerbotAI.h"
#include "QuestDef.h"
#include "TravelMgr.h"
#include <string>

class Player;

class TellRpgStatusAction : public NewRpgBaseAction
{
public:
    TellRpgStatusAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "rpg status") {}

    bool Execute(Event event) override;

private:
    static constexpr char const* RPG_STATUS_CHANGED_KEY = "rpg_status_changed";
    static constexpr char const* RPG_STATUS_CHANGED_DEFAULT = "rpg status -> %status";

    void WhisperStatusChange(Player* owner, std::string const& statusName);
};

class StartRpgDoQuestAction : public Action
{
public:
    StartRpgDoQuestAction(PlayerbotAI* botAI) : Action(botAI, "start rpg do quest") {}

    bool Execute(Event event) override;
};

class NewRpgStatusUpdateAction : public NewRpgBaseAction
{
public:
    NewRpgStatusUpdateAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg status update")
    {
        // int statusCount = RPG_STATUS_END - 1;

        // transitionMat.resize(statusCount, std::vector<int>(statusCount, 0));

        // transitionMat[RPG_IDLE][RPG_GO_GRIND] = 20;
        // transitionMat[RPG_IDLE][RPG_GO_CAMP] = 15;
        // transitionMat[RPG_IDLE][RPG_WANDER_NPC] = 30;
        // transitionMat[RPG_IDLE][RPG_DO_QUEST] = 35;
    }
    bool Execute(Event event) override;

protected:
    // Whether a wandering bot can hand in a finished quest. Looks at the quest log every handInCheckInterval.
    bool CanHandInQuest();

    // Whether the bot travelled to a quest giver and nobody near it has a quest for it (any more).
    bool IsDoneAtQuestGiver();

    // Leave the quest or the quest giver of this status alone for some time.
    void BlockDestination();

    // static NewRpgStatusTransitionProb transitionMat;
    const int32 statusWanderNpcDuration = 5 * MINUTE  * IN_MILLISECONDS;
    const int32 statusWanderRandomDuration = 5 * MINUTE  * IN_MILLISECONDS;
    const int32 statusRestDuration = 30 * IN_MILLISECONDS;
    const int32 statusDoQuestDuration = 30 * MINUTE  * IN_MILLISECONDS;
    const int32 statusOutDoorPvPDuration = HOUR * IN_MILLISECONDS;
    const int32 statusDoGatherDuration = 15 * MINUTE * IN_MILLISECONDS;
    // The walk to the flight master can include a wait for a ship at a dock (up to 10 minutes).
    const int32 statusTravelFlightDuration = 30 * MINUTE * IN_MILLISECONDS;
    // GO_GRIND and GO_CAMP end on arrival. This is only the backstop, like the expiry of a cmangos
    // travel target.
    const int32 statusGoTravelDuration = 30 * MINUTE * IN_MILLISECONDS;
    // The interval of the "has nearby quest taker" trigger of cmangos.
    const uint32 handInCheckInterval = 30 * IN_MILLISECONDS;
    // A bot at a quest giver looks for quests at least this long.
    const uint32 questGiverVisitTime = 20 * IN_MILLISECONDS;

private:
    uint32 _lastHandInCheck{0};
};

#endif
