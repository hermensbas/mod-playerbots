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
    /// The action "add loot" of a bot.
    AddLootAction(PlayerbotAI* botAI) : Action(botAI, "add loot") {}
    /// Adds it, when the bot can loot it.
    bool Execute(Event event) override;
    /// Always.
    bool isUseful() override;
};

/// The bot remembers everything near it that it can loot.
class AddAllLootAction : public Action
{
public:
    /// Its name is "add all loot", unless a class that builds on it gives another one.
    AddAllLootAction(PlayerbotAI* botAI, std::string const name = "add all loot") : Action(botAI, name) {}
    /// Looks at the objects and bodies around it, and adds them.
    bool Execute(Event event) override;
    /// Always.
    bool isUseful() override;

protected:
    /// Adds this one, unless it is too far away, guarded, or not allowed.
    virtual bool AddLoot(ObjectGuid guid);
    /// How far from the one that the bot follows, or else from the bot.
    virtual float GetMaxDistance();

private:
    /// Is it near enough: to the bot, or to its player when it follows one?
    bool IsNear(ObjectGuid guid);
    /// Is this a herb or ore with enemies around it?
    bool IsGuardedNode(ObjectGuid guid);
    /// For a member of a group: an enemy that would attack the bot at the loot.
    bool IsNextToEnemies(ObjectGuid guid);
};

/// The bot remembers herbs, ore and skins near it.
class AddGatheringLootAction : public AddAllLootAction
{
public:
    /// The action "add gathering loot" of a bot.
    AddGatheringLootAction(PlayerbotAI* botAI) : AddAllLootAction(botAI, "add gathering loot") {}
    /// Yes for a bot with such a skill.
    bool isUseful() override;

protected:
    /// Adds this one, when the bot has the skill for it.
    bool AddLoot(ObjectGuid guid) override;
    /// How far away it may be. Less in a group with a player.
    float GetMaxDistance() override;
};

#endif
