/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ORDERACTIONS_H
#define PLAYERBOTS_ORDERACTIONS_H

#include "Action.h"

class Player;
class PlayerbotAI;

/// Orders that name a member of the group.
class OrderAction : public Action
{
protected:
    OrderAction(PlayerbotAI* botAI, std::string const& name) : Action(botAI, name) {}

    // Not the bot itself. Tells the player when there is nobody with this name.
    Player* FindMember(std::string name);
};

/// "follow target <name>": the bot walks behind somebody else, and "follow target none" ends that.
class FollowTargetAction : public OrderAction
{
public:
    FollowTargetAction(PlayerbotAI* botAI) : OrderAction(botAI, "follow target") {}

    bool Execute(Event event) override;
};

/// "order assist <name>", "order protect <name>" and "order none".
class CombatOrderAction : public OrderAction
{
public:
    CombatOrderAction(PlayerbotAI* botAI) : OrderAction(botAI, "order") {}

    bool Execute(Event event) override;
};

#endif
