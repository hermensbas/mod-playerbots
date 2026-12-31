/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GIVEITEMACTION_H
#define PLAYERBOTS_GIVEITEMACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The bot gives an item to a member of its group that has none.
class GiveItemAction : public InventoryAction
{
public:
    /// `item`: which item, by its name or kind.
    GiveItemAction(PlayerbotAI* botAI, std::string const name, std::string const item)
        : InventoryAction(botAI, name), item(item)
    {
    }

    /// Puts it in the bags of the member, and tells it.
    bool Execute(Event event) override;
    /// Yes when somebody needs it, and the bot has mana to make more.
    bool isUseful() override;
    /// Who needs it.
    Unit* GetTarget() override;

protected:
    std::string const item;
};

/// A mage gives food.
class GiveFoodAction : public GiveItemAction
{
public:
    /// The action "give food" of a bot.
    GiveFoodAction(PlayerbotAI* botAI) : GiveItemAction(botAI, "give food", "conjured food") {}

    /// Yes when somebody needs it. Not for a bot that needs no food.
    bool isUseful() override;
    /// Who needs it.
    Unit* GetTarget() override;
};

/// A mage gives water.
class GiveWaterAction : public GiveItemAction
{
public:
    /// The action "give water" of a bot.
    GiveWaterAction(PlayerbotAI* botAI) : GiveItemAction(botAI, "give water", "conjured water") {}

    /// Yes when somebody needs it. Not for a bot that needs no water.
    bool isUseful() override;
    /// Who needs it.
    Unit* GetTarget() override;
};

#endif
