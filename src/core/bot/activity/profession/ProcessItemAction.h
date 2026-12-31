/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PROCESSITEMACTION_H
#define PLAYERBOTS_PROCESSITEMACTION_H

#include "InventoryAction.h"
#include "SharedDefines.h"

class Item;
class PlayerbotAI;

/// Turns five herbs into pigments, or five pieces of ore into gems (from cmangos). By order, and random bots also by
/// themselves with what they do not need.
class ProcessItemAction : public InventoryAction
{
public:
    /// For one spell, such as milling: `effect` is what the spell does, `itemFlag` which items it works on.
    ProcessItemAction(PlayerbotAI* botAI, std::string const& name, SpellEffects effect, SkillType skill,
                      uint32 itemFlag)
        : InventoryAction(botAI, name), _effect(effect), _skill(skill), _itemFlag(itemFlag)
    {
    }

    /// Turns five of an item into something else. By order it says why not when it cannot.
    bool Execute(Event event) override;

private:
    /// The spell of the bot with this effect, or 0.
    uint32 FindSpell() const;
    /// The largest stack that the bot can use, or nullptr. Tells `reason` why not.
    Item* FindItem(std::string const& text, std::string& reason);

    SpellEffects const _effect;
    SkillType const _skill;
    uint32 const _itemFlag;
};

/// A scribe mills herbs.
class MillItemAction : public ProcessItemAction
{
public:
    /// The action "mill" of a bot.
    MillItemAction(PlayerbotAI* botAI);
};

/// A jewelcrafter looks for gems in ore.
class ProspectItemAction : public ProcessItemAction
{
public:
    /// The action "prospect" of a bot.
    ProspectItemAction(PlayerbotAI* botAI);
};

#endif
