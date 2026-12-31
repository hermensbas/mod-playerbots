/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DestroyItemAction.h"
#include "Event.h"
#include "ItemCountValue.h"
#include "ItemUsageValue.h"
#include "NewRpgHelpers.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include <algorithm>

namespace
{
// Percent of bag slots used at or above which smart destroy keeps going.
constexpr uint8 BAG_SPACE_DESTROY_THRESHOLD = 90;

/// The number of each item in the list, once.
std::vector<uint32> DistinctItemIds(std::vector<Item*> const& items)
{
    std::vector<uint32> itemIds;
    for (Item* item : items)
    {
        uint32 const itemId = item->GetEntry();
        if (std::find(itemIds.begin(), itemIds.end(), itemId) == itemIds.end())
        {
            itemIds.push_back(itemId);
        }
    }

    return itemIds;
}
}  // namespace

bool DestroyItemAction::Execute(Event event)
{
    std::string const text = event.getParam();
    ItemIds ids = chat->parseItems(text);

    for (ItemIds::iterator i = ids.begin(); i != ids.end(); i++)
    {
        FindItemByIdVisitor visitor(*i);
        DestroyItem(&visitor);
    }

    return true;
}

void DestroyItemAction::DestroyItem(FindItemVisitor* visitor)
{
    IterateItems(visitor);
    std::vector<Item*> items = visitor->GetResult();
    for (Item* item : items)
    {
        // backstop: never drop an active quest item
        if (bot->HasQuestForItem(item->GetTemplate()->ItemId))
        {
            continue;
        }

        std::ostringstream out;
        out << chat->FormatItem(item->GetTemplate()) << " destroyed";
        botAI->TellMaster(out);

        bot->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
    }
}

bool SmartDestroyItemAction::isUseful()
{
    // The character of a player that lives on its own destroys nothing.
    return !IsRealPlayer(botAI->GetMaster()) && !sRandomPlayerbotMgr.IsFreeAlt(bot);
}

bool SmartDestroyItemAction::Execute(Event event)
{
    if (event.getParam() == "worthless")
    {
        return DestroyWorthless();
    }

    uint8 bagSpace = AI_VALUE(uint8, "bag space");

    if (bagSpace < BAG_SPACE_DESTROY_THRESHOLD)
    {
        return false;
    }

    // As in cmangos only grey items with a player as master ("self" too) or in the guild of a player.
    if (botAI->HasGameClientMaster() || botAI->IsInRealGuild())
    {
        FindItemsToTradeByQualityVisitor visitor(ITEM_QUALITY_POOR, 5);
        IterateItems(&visitor, ITERATE_ITEMS_IN_BAGS);
        std::vector<uint32> itemIds = DistinctItemIds(visitor.GetResult());
        // Not with an order of the player such as "keep [item]" (cmangos).
        ItemOrders const& orders = AI_VALUE(ItemOrders&, "item orders");
        std::erase_if(itemIds, [&orders](uint32 itemId) { return orders.contains(itemId); });
        DestroyUntilBagSpace(itemIds);
        return true;
    }

    // ITEM_USAGE_QUEST is excluded — those are still-needed quest items
    std::vector<uint32> bestToDestroy = {ITEM_USAGE_NONE};  // First destroy anything useless.

    bestToDestroy.push_back(ITEM_USAGE_VENDOR);
    bestToDestroy.push_back(ITEM_USAGE_BROKEN_AH);
    bestToDestroy.push_back(ITEM_USAGE_AH);

    // If we still need room
    bestToDestroy.push_back(
        ITEM_USAGE_SKILL);  // Items that might help tradeskill are more important than above but still expenable.
    bestToDestroy.push_back(ITEM_USAGE_USE);  // These are more likely to be usefull 'soon' but still expenable.

    for (auto& usage : bestToDestroy)
    {
        std::vector<Item*> items = AI_VALUE2(std::vector<Item*>, "inventory items", "usage " + std::to_string(usage));
        std::reverse(items.begin(), items.end());

        if (DestroyUntilBagSpace(DistinctItemIds(items)))
        {
            return true;
        }
    }

    return false;
}

bool SmartDestroyItemAction::DestroyWorthless()
{
    // What a player gave or took is for the player to throw away. As in cmangos also in the guild of a player.
    if (botAI->HasGameClientMaster() || botAI->IsInRealGuild() || sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        return false;
    }

    // Not the value "inventory items": a sale puts stacks together, and an older list can hold items that are gone.
    FindItemUsageVisitor usageVisitor(bot, ITEM_USAGE_NONE);
    IterateItems(&usageVisitor);
    std::vector<Item*> items = usageVisitor.GetResult();
    std::erase_if(items, [this](Item const* item) { return !IsWorthless(item->GetTemplate()); });
    if (items.empty())
    {
        return false;
    }

    std::vector<uint32> const itemIds = DistinctItemIds(items);
    LOG_DEBUG("playerbots", "[Bags] {} throws away {} worthless items", bot->GetName(), items.size());
    for (uint32 const itemId : itemIds)
    {
        FindItemByIdVisitor visitor(itemId);
        DestroyItem(&visitor);
    }

    return true;
}

bool SmartDestroyItemAction::IsWorthless(ItemTemplate const* proto) const
{
    if (proto->SellPrice || NewRpgHelpers::IsNeededForQuest(bot, proto))
    {
        return false;
    }

    // Of a quest item without a known quest nobody can tell what it is for.
    if (proto->Class == ITEM_CLASS_QUEST)
    {
        return NewRpgHelpers::HasKnownQuest(proto->ItemId);
    }

    // Mounts and pets have no price either, a charter collects signatures, and something can be in a box. More than two
    // stacks of what a spell needs count as useless too, but here all of it would go: soul shards.
    return proto->Class == ITEM_CLASS_MISC && proto->SubClass != ITEM_SUBCLASS_JUNK_MOUNT &&
           proto->SubClass != ITEM_SUBCLASS_JUNK_PET && !proto->HasFlag(ITEM_FLAG_PETITION) &&
           !proto->HasFlag(ITEM_FLAG_HAS_LOOT) && ItemUsageValue::SpellsUsingItem(proto->ItemId, bot).empty();
}

bool SmartDestroyItemAction::DestroyUntilBagSpace(std::vector<uint32> const& itemIds)
{
    // Ids, not Item*: one destroy frees every stack of an id, including later entries.
    for (uint32 const itemId : itemIds)
    {
        // With more of it than a quest needs, all of it counts as useless.
        if (!botAI->GetCurrentQuestsRequiringItemId(itemId).empty())
        {
            continue;
        }

        FindItemByIdVisitor visitor(itemId);
        DestroyItem(&visitor);

        if (AI_VALUE(uint8, "bag space") < BAG_SPACE_DESTROY_THRESHOLD)
        {
            return true;
        }
    }

    return false;
}
