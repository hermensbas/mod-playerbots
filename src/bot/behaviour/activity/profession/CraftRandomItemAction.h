/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CRAFTRANDOMITEMACTION_H
#define PLAYERBOTS_CRAFTRANDOMITEMACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// Makes one item with a profession, from the materials in the bags (from cmangos). It walks to the forge, the anvil or
/// the fire when the recipe needs one.
class CraftRandomItemAction : public MovementAction
{
public:
    /// Its name is "craft random item", unless a class that builds on it gives another one.
    CraftRandomItemAction(PlayerbotAI* botAI, std::string const& name = "craft random item")
        : MovementAction(botAI, name)
    {
    }

    /// Goes to the forge or the fire when that is needed, and makes one item.
    bool Execute(Event event) override;
    /// Only the walk to the forge. At its work a bot does the same again and again at one place, and it is not stuck.
    bool IsMovement() const override { return !_isAtWork; }

protected:
    /// `canBeFree`: also without materials, when the bot may do that.
    bool Craft(uint32 spellId, bool canBeFree = false);

private:
    bool _isAtWork = false;
};

#endif
