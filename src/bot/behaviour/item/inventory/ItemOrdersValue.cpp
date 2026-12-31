/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ItemOrdersValue.h"

#include "Playerbots.h"

std::string const ItemOrdersValue::Save()
{
    std::string text;
    for (auto const& [itemId, order] : orders)
    {
        text += Acore::StringFormat("{}{}={}", text.empty() ? "" : ",", itemId, uint32(order));
    }

    return text;
}

bool ItemOrdersValue::Load(std::string const text)
{
    orders.clear();
    for (std::string const& entry : split(text, ','))
    {
        if (std::size_t const sign = entry.find('='); sign != std::string::npos)
        {
            uint32 const itemId = atoi(entry.substr(0, sign).c_str());
            uint32 const order = atoi(entry.substr(sign + 1).c_str());
            if (itemId && order && order <= uint32(ItemOrder::Bag))
            {
                orders[itemId] = ItemOrder(order);
            }
        }
    }

    return true;
}
