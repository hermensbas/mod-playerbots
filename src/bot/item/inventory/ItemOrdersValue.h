/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ITEMORDERSVALUE_H
#define PLAYERBOTS_ITEMORDERSVALUE_H

#include "ItemUsageValue.h"
#include "Value.h"

class PlayerbotAI;

/// The items that the player gave an order for ("keep"). The bot remembers them.
class ItemOrdersValue : public ManualSetValue<ItemOrders&>
{
public:
    ItemOrdersValue(PlayerbotAI* botAI) : ManualSetValue<ItemOrders&>(botAI, orders, "item orders") {}

    std::string const Save() override;
    bool Load(std::string const text) override;

private:
    ItemOrders orders;
};

#endif
