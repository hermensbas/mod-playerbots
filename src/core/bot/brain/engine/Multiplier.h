/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MULTIPLIER_H
#define PLAYERBOTS_MULTIPLIER_H

#include "AiObject.h"

class Action;
class PlayerbotAI;

/// Makes an action more or less important, or forbids it with 0.
class Multiplier : public AiNamedObject
{
public:
    /// The multiplier with this name.
    Multiplier(PlayerbotAI* botAI, std::string const name) : AiNamedObject(botAI, name) {}
    /// Nothing to clean up.
    virtual ~Multiplier() {}

    /// 0 = never now, 1 = as important as before, more = more important.
    virtual float GetValue([[maybe_unused]] Action* action) { return 1.0f; }
};

#endif
