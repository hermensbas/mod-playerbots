/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_COLLISIONVALUE_H
#define PLAYERBOTS_COLLISIONVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether somebody stands inside somebody else.
class CollisionValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "collision", unless a class that builds on it gives another one.
    CollisionValue(PlayerbotAI* botAI, std::string const name = "collision")
        : BoolCalculatedValue(botAI, name), Qualified()
    {
    }

    /// Yes when another one stands at the same place.
    bool Calculate() override;
};

#endif
