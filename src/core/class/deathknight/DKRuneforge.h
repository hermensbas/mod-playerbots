/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DKRUNEFORGE_H
#define PLAYERBOTS_DKRUNEFORGE_H

#include "MovementActions.h"
#include "Trigger.h"

class Item;
class PlayerbotAI;

/// The runes that a death knight puts on its weapon instead of an enchantment (from cmangos).
namespace Runeforge
{
/// The spell of the best rune that the death knight knows for this weapon, or 0.
uint32 FindBestRune(Player* bot, Item const* weapon);
/// The enchantment that the spell gives.
uint32 GetEnchantment(uint32 spellId);
/// A weapon in its hands without its best rune, or nullptr.
Item* FindWeaponToForge(Player* bot);
}  // namespace Runeforge

/// Near a runeforge, with a weapon that has not its best rune.
class CanRuneforgeTrigger : public Trigger
{
public:
    /// The trigger "can runeforge" of a bot.
    CanRuneforgeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "can runeforge", 10) {}

    /// Yes outside of a fight, when the forge is near.
    bool IsActive() override;
};

/// Walks to the runeforge and puts the rune on the weapon. A player can name another rune: "runeforge <spell link>".
class RuneforgeAction : public MovementAction
{
public:
    /// The action "runeforge" of a bot.
    RuneforgeAction(PlayerbotAI* botAI) : MovementAction(botAI, "runeforge") {}

    /// Walks there, and puts it on.
    bool Execute(Event event) override;
    /// It gives itself the order again on its way.
    bool ShouldReactionInterruptMovement() const override { return false; }
};

#endif
