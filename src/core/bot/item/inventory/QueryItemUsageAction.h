/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUERYITEMUSAGEACTION_H
#define PLAYERBOTS_QUERYITEMUSAGEACTION_H

#include "InventoryAction.h"

class Quest;
class PlayerbotAI;

struct ItemTemplate;
struct QuestStatusData;

/// Tells the player what an item is good for, when somebody shows it.
class QueryItemUsageAction : public InventoryAction
{
public:
    /// Its name is "query item usage", unless a class that builds on it gives another one.
    QueryItemUsageAction(PlayerbotAI* botAI, std::string const name = "query item usage") : InventoryAction(botAI, name)
    {
    }

    /// Tells what it is good for.
    bool Execute(Event event) override;

protected:
    /// How many of it the bot has.
    uint32 GetCount(ItemTemplate const* item);
    /// All about this item as one text.
    std::string const QueryItem(ItemTemplate const* item, uint32 count, uint32 total);
    /// What it is good for, as text.
    std::string const QueryItemUsage(ItemTemplate const* item);
    /// For how much a bot of the world sells or buys it. Empty for others.
    std::string const QueryItemPrice(ItemTemplate const* item);
    /// How many of it this quest still needs.
    std::string const QueryQuestItem(uint32 itemId, Quest const* questTemplate, QuestStatusData const* questStatus);
    /// The quests of the bot that need it.
    std::string const QueryQuestItem(uint32 itemId);

private:
    std::ostringstream out;
};

#endif
