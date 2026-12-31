/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ISMOVINGVALUE_H
#define PLAYERBOTS_ISMOVINGVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether somebody moves.
class IsMovingValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "is moving", unless a class that builds on it gives another one.
    IsMovingValue(PlayerbotAI* botAI, std::string const name = "is moving") : BoolCalculatedValue(botAI, name) {}

    /// Yes when it moves.
    bool Calculate() override;
};

/// Whether somebody swims.
class IsSwimmingValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "is swimming", unless a class that builds on it gives another one.
    IsSwimmingValue(PlayerbotAI* botAI, std::string const name = "is swimming") : BoolCalculatedValue(botAI, name) {}

    /// Yes when it swims.
    bool Calculate() override;
};

#endif
