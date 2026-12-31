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
    /// The action "use quest item" of a bot.
    UseQuestItemAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "use quest item") {}

    /// Yes for a bot that follows somebody, and now and then for a free one. Not in a fight, on a mount or in a
    /// battleground.
    bool isUseful() override;
    /// Uses the item of a quest on something near.
    bool Execute(Event event) override;

private:
    ObjectGuid _object;
    ObjectGuid _target;
};

#endif
