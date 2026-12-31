/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DESTROYITEMACTION_H
#define PLAYERBOTS_DESTROYITEMACTION_H

#include "InventoryAction.h"

class FindItemVisitor;
class PlayerbotAI;
struct ItemTemplate;

/// The order "destroy": the bot destroys items.
class DestroyItemAction : public InventoryAction
{
public:
    /// Its name is "destroy", unless a class that builds on it gives another one.
    DestroyItemAction(PlayerbotAI* botAI, std::string const name = "destroy") : InventoryAction(botAI, name) {}

    /// Reads the order and does it.
    bool Execute(Event event) override;

protected:
    /// Destroys every match. An unsaved Item is deleted here, so callers must not hold Item* across this.
    void DestroyItem(FindItemVisitor* visitor);
};

/// With full bags the bot destroys what it needs least.
class SmartDestroyItemAction : public DestroyItemAction
{
public:
    /// The action "smart destroy" of a bot.
    SmartDestroyItemAction(PlayerbotAI* botAI) : DestroyItemAction(botAI, "smart destroy") {}

    /// Destroys one kind of item after the other, the least useful first, until there is room.
    bool Execute(Event event) override;
    /// Not for the bot of a player, and not for a character that plays by itself.
    bool isUseful() override;

private:
    /// Destroys these items one after the other.
    /// @return true when there is room again
    bool DestroyUntilBagSpace(std::vector<uint32> const& itemIds);
    /// What the bot has no use for and no vendor buys: items of quests that are over, and odds and ends.
    bool DestroyWorthless();
    /// Has this item no price and no use for the bot?
    bool IsWorthless(ItemTemplate const* proto) const;
};

#endif
