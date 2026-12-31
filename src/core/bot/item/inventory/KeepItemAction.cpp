/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "KeepItemAction.h"

#include <algorithm>
#include <array>

#include "Event.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"

bool KeepItemAction::Execute(Event event)
{
    struct Word
    {
        char const* name;
        ItemOrder order;
        char const* answer;
    };
    constexpr std::array WORDS = {Word{"keep", ItemOrder::Keep, "I keep it"},
                                  Word{"equip", ItemOrder::Equip, "I wear it"},
                                  Word{"greed", ItemOrder::Greed, "I roll greed for it"},
                                  Word{"need", ItemOrder::Need, "I roll need for it"},
                                  Word{"bag", ItemOrder::Bag, "It stays in my bags"},
                                  Word{"none", ItemOrder::None, "I do with it what I like"}};
    ItemOrders& orders = AI_VALUE(ItemOrders&, "item orders");
    std::string text = event.getParam();
    if (text.empty() || text == "?")
    {
        for (auto const& [itemId, order] : orders)
        {
            auto const word = std::ranges::find(WORDS, order, &Word::order);
            if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
            {
                botAI->TellMaster(chat->FormatItem(proto) + ": " + word->answer);
            }
        }

        if (orders.empty())
        {
            botAI->TellMaster(
                "There is nothing that I must keep. Say: keep [item], or keep need, greed, equip, bag or "
                "none with an [item]");
        }

        return true;
    }

    auto word = WORDS.begin();
    std::string const first = text.substr(0, text.find(' '));
    if (auto const found = std::ranges::find(WORDS, first, &Word::name); found != WORDS.end() && first != text)
    {
        word = found;
        text = text.substr(first.size() + 1);
    }

    ItemIds itemIds = chat->parseItems(text);
    if (itemIds.empty())
    {
        for (Item const* item : parseItems(text, IterateItemsMask(ITERATE_ITEMS_IN_BAGS | ITERATE_ITEMS_IN_EQUIP)))
        {
            itemIds.insert(item->GetEntry());
        }
    }

    if (itemIds.empty())
    {
        botAI->TellError("I do not know this item");
        return false;
    }

    for (uint32 const itemId : itemIds)
    {
        if (word->order == ItemOrder::None)
        {
            orders.erase(itemId);
        }
        else
        {
            orders[itemId] = word->order;
        }

        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
        {
            botAI->TellMaster(chat->FormatItem(proto) + ": " + word->answer);
        }
    }

    PlayerbotRepository::instance().Save(botAI);
    if (word->order == ItemOrder::Equip)
    {
        botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
    }

    return true;
}
