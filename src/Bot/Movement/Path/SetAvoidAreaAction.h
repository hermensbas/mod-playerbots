/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SETAVOIDAREAACTION_H
#define PLAYERBOTS_SETAVOIDAREAACTION_H

#include "Action.h"

class PlayerbotAI;

/// Port of cmangos SetAvoidAreaAction. Marks the navmesh around hostile mobs near the bot as mob
/// proximity and mob aggro areas, so the bot pathfinder routes bots around them.
class SetAvoidAreaAction : public Action
{
public:
    SetAvoidAreaAction(PlayerbotAI* botAI) : Action(botAI, "set avoid area") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
