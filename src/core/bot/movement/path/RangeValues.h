/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANGEVALUES_H
#define PLAYERBOTS_RANGEVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// A distance that a player chose with "range". 0 = the value from the settings.
class RangeValue : public ManualSetValue<float>, public Qualified
{
public:
    /// The value "range" of a bot.
    RangeValue(PlayerbotAI* botAI);

    /// The distance as text.
    std::string const Save() override;
    /// Reads the distance.
    bool Load(std::string const value) override;
};

#endif
