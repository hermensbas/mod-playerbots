/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ISFACINGVALUE_H
#define PLAYERBOTS_ISFACINGVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether the bot looks at somebody.
class IsFacingValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "is facing", unless a class that builds on it gives another one.
    IsFacingValue(PlayerbotAI* botAI, std::string const name = "is facing") : BoolCalculatedValue(botAI, name) {}

    /// Yes when it is in the quarter in front of the bot.
    bool Calculate() override;
};

#endif
