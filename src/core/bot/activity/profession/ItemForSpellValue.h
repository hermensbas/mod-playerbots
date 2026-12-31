/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ITEMFORSPELLVALUE_H
#define PLAYERBOTS_ITEMFORSPELLVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class Item;
class PlayerbotAI;
class SpellInfo;

/// The item on which the bot casts this spell.
class ItemForSpellValue : public CalculatedValue<Item*>, public Qualified
{
public:
    /// Its name is "item for spell", unless a class that builds on it gives another one.
    ItemForSpellValue(PlayerbotAI* botAI, std::string const name = "item for spell")
        : CalculatedValue<Item*>(botAI, name, 1)
    {
    }

    /// The item for the spell in the qualifier: one from a trade, or something that the bot wears.
    Item* Calculate() override;

private:
    /// What the bot wears in this slot, when the spell fits on it and it has no other temporary enchantment.
    Item* GetItemFitsToSpellRequirements(uint8 slot, SpellInfo const* spellInfo);
};

#endif
