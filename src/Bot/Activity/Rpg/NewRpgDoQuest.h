/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGDOQUEST_H
#define PLAYERBOTS_NEWRPGDOQUEST_H

#include "Duration.h"
#include "NewRpgBaseAction.h"
#include "NewRpgInfo.h"

/// The bot does a quest, and hands it in.
class NewRpgDoQuestAction : public NewRpgBaseAction
{
public:
    NewRpgDoQuestAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg do quest") {}
    bool Execute(Event event) override;

protected:
    bool DoIncompleteQuest(NewRpgInfo::DoQuest& data);
    // Straight up to the surface of the water (NewRpgHelpers::IsWeakDiver).
    void ComeUp();
    // Whether the bot is this near to its place, or to any other spawn of the same creature or object.
    bool HasArrived(NewRpgInfo::DoQuest const& data, float distance);
    bool DoCompletedQuest(NewRpgInfo::DoQuest& data);

    const uint32 poiStayTime = 5 * MINUTE * IN_MILLISECONDS;
};

#endif
