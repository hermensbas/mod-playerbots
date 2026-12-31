/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUPRITUALACTIONS_H
#define PLAYERBOTS_GROUPRITUALACTIONS_H

#include "GenericSpellActions.h"
#include "MovementActions.h"

class GameObject;
class PlayerbotAI;

/// Ritual of Refreshment of a mage and Ritual of Souls of a warlock. Two others of the group must click the portal, and
/// then there is a table with food or a well with healthstones for all of them.
class CastGroupRitualAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastGroupRitualAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Begins the ritual.
    bool Execute(Event event) override;
    /// Not again shortly after the last one.
    bool isUseful() override;

    /// In a dungeon, or before a battleground begins: enough members lack it, and two bots are there to help.
    static bool IsWanted(PlayerbotAI* botAI, uint32 spellId);
    /// The bot takes part in one, its own or that of a member.
    static bool IsIn(Player const* player);

private:
    uint32 _lastTime = 0;
};

/// The base for walking to a portal or a table and using it.
class GroupRitualObjectAction : public MovementAction
{
public:
    /// The action with this name.
    GroupRitualObjectAction(PlayerbotAI* botAI, std::string const name) : MovementAction(botAI, name) {}

protected:
    /// Goes to it, and clicks it when it is near enough.
    bool GoAndClick(GameObject* object);
};

/// Helps a member with its ritual, also a player.
class JoinGroupRitualAction : public GroupRitualObjectAction
{
public:
    /// The action "join group ritual" of a bot.
    JoinGroupRitualAction(PlayerbotAI* botAI) : GroupRitualObjectAction(botAI, "join group ritual") {}

    /// Goes to the portal and clicks it.
    bool Execute(Event /*event*/) override { return GoAndClick(FindPortal(botAI)); }

    /// Of a member near the bot. Only for as many bots as it still needs, the nearest ones.
    static GameObject* FindPortal(PlayerbotAI* botAI);
};

/// Takes a healthstone or food from what a ritual left.
class UseGroupRitualAction : public GroupRitualObjectAction
{
public:
    /// The action "use group ritual" of a bot.
    UseGroupRitualAction(PlayerbotAI* botAI) : GroupRitualObjectAction(botAI, "use group ritual") {}

    /// Goes to the table and clicks it.
    bool Execute(Event /*event*/) override { return GoAndClick(FindTable(botAI)); }

    /// The table of a member with something that the bot needs, or nullptr.
    static GameObject* FindTable(PlayerbotAI* botAI);
};

#endif
