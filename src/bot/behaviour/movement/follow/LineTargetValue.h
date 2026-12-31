/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LINETARGETVALUE_H
#define PLAYERBOTS_LINETARGETVALUE_H

#include "Value.h"

class PlayerbotAI;
class Unit;

/// The member that walks before the bot in a queue.
class LineTargetValue : public UnitCalculatedValue
{
public:
    /// Its name is "line target", unless a class that builds on it gives another one.
    LineTargetValue(PlayerbotAI* botAI, std::string const name = "line target") : UnitCalculatedValue(botAI, name) {}

    /// The leader for the first bot in the queue.
    Unit* Calculate() override;
};

#endif
