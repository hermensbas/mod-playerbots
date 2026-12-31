/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HASTOTEMVALUE_H
#define PLAYERBOTS_HASTOTEMVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether a totem of the bot of this kind stands near it.
class HasTotemValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "has totem", unless a class that builds on it gives another one.
    HasTotemValue(PlayerbotAI* botAI, std::string const name = "has totem") : BoolCalculatedValue(botAI, name) {}

    /// Yes when a totem with this name stands near enough.
    bool Calculate() override;
};

#endif
