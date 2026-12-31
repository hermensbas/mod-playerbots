/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_USEQUESTITEMACTION_H
#define PLAYERBOTS_USEQUESTITEMACTION_H

#include "NewRpgBaseAction.h"

/// From cmangos: a bot that follows somebody uses the items of its quests when something for them is near. A bot on its
/// own does it at the place of the quest (NewRpgDoQuestAction).
class UseQuestItemAction : public NewRpgBaseAction
{
public:
    UseQuestItemAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "use quest item") {}

    bool isUseful() override;
    bool Execute(Event event) override;

private:
    ObjectGuid _object;
    ObjectGuid _target;
};

#endif
