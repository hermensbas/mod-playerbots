/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTACTION_H
#define PLAYERBOTS_LOOTACTION_H

#include "InventoryAction.h"
#include "MovementActions.h"

class GameObject;
class LootObject;
class PlayerbotAI;
class SpellInfo;

/// The bot chooses the nearest thing to loot.
class LootAction : public MovementAction
{
public:
    /// The action "loot" of a bot.
    LootAction(PlayerbotAI* botAI) : MovementAction(botAI, "loot") {}

    /// Takes the nearest one as target.
    bool Execute(Event event) override;
    /// Yes when there is something new to loot. In a group without rules only when the settings allow it.
    bool isUseful() override;
};

/// The bot opens what it wants to loot, or gathers it.
class OpenLootAction : public MovementAction
{
public:
    /// The action "open loot" of a bot.
    OpenLootAction(PlayerbotAI* botAI) : MovementAction(botAI, "open loot") {}

    /// Opens it, and remembers that the window should come.
    bool Execute(Event event) override;

private:
    /// Opens a body, or a chest, herb or ore with the right spell.
    bool DoLoot(LootObject& lootObject);
    /// The spell that opens it.
    uint32 GetOpeningSpell(LootObject& lootObject);
    /// The spell that opens this object, or 0.
    uint32 GetOpeningSpell(LootObject& lootObject, GameObject* go);
    /// Does this spell open the lock of the object?
    bool CanOpenLock(LootObject& lootObject, SpellInfo const* spellInfo, GameObject* go);
    /// Is the skill of the bot good enough?
    bool CanOpenLock(uint32 skillId, uint32 reqSkillValue);
};

/// The bot takes the items and the money out of an open loot window.
class StoreLootAction : public InventoryAction
{
public:
    /// The action "store loot" of a bot.
    StoreLootAction(PlayerbotAI* botAI) : InventoryAction(botAI, "store loot") {}

    /// Takes what it wants, and closes the window.
    bool Execute(Event event) override;
    /// May and should the bot take this item?
    static bool IsLootAllowed(uint32 itemid, PlayerbotAI* botAI);
    /// Gives the turn to loot to somebody who needs a key or quest item that lies there.
    static void HandOffKeyClaim(Creature* creature);
};

#endif
