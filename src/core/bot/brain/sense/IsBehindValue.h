/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ISBEHINDVALUE_H
#define PLAYERBOTS_ISBEHINDVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether the bot stands behind somebody.
class IsBehindValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "behind" of a bot.
    IsBehindValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "behind") {}

    /// Yes when the bot is in its back half.
    bool Calculate() override;
};

#endif
