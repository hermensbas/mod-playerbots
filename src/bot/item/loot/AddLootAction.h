/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ADDLOOTACTION_H
#define PLAYERBOTS_ADDLOOTACTION_H

#include "Action.h"

class ObjectGuid;
class PlayerbotAI;

/// The bot remembers one thing to loot.
class AddLootAction : public Action
{
public:
    AddLootAction(PlayerbotAI* botAI) : Action(botAI, "add loot") {}
    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot remembers everything near it that it can loot.
class AddAllLootAction : public Action
{
public:
    AddAllLootAction(PlayerbotAI* botAI, std::string const name = "add all loot") : Action(botAI, name) {}
    bool Execute(Event event) override;
    bool isUseful() override;

protected:
    virtual bool AddLoot(ObjectGuid guid);
    // How far from the one that the bot follows, or else from the bot.
    virtual float GetMaxDistance();

private:
    bool IsNear(ObjectGuid guid);
    bool IsGuardedNode(ObjectGuid guid);
    // For a member of a group: an enemy that would attack the bot at the loot.
    bool IsNextToEnemies(ObjectGuid guid);
};

/// The bot remembers herbs, ore and skins near it.
class AddGatheringLootAction : public AddAllLootAction
{
public:
    AddGatheringLootAction(PlayerbotAI* botAI) : AddAllLootAction(botAI, "add gathering loot") {}
    bool isUseful() override;

protected:
    bool AddLoot(ObjectGuid guid) override;
    float GetMaxDistance() override;
};

#endif
