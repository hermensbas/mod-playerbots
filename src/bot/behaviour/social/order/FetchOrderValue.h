/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FETCHORDERVALUE_H
#define PLAYERBOTS_FETCHORDERVALUE_H

#include <string>

#include "ObjectGuid.h"
#include "Value.h"

class PlayerbotAI;

/// "get [object]": what the bot fetches, since when, and what it did before.
struct FetchOrder
{
    ObjectGuid object;
    uint32 since{0};
    std::string lastStrategy;
    bool isOpened{false};
};

/// The object that the bot should use, and where it comes back to.
class FetchOrderValue : public ManualSetValue<FetchOrder>
{
public:
    /// The value of a bot.
    FetchOrderValue(PlayerbotAI* botAI) : ManualSetValue<FetchOrder>(botAI, {}, "fetch order") {}
};

#endif
