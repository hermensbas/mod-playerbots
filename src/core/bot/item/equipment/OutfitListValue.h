/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_OUTFITLISTVALUE_H
#define PLAYERBOTS_OUTFITLISTVALUE_H

#include "Value.h"

class PlayerbotAI;

typedef std::vector<std::string> Outfit;

/// The sets of gear of the bot.
class OutfitListValue : public ManualSetValue<Outfit&>
{
public:
    /// Its name is "outfit list", unless a class that builds on it gives another one.
    OutfitListValue(PlayerbotAI* botAI, std::string const name = "outfit list")
        : ManualSetValue<Outfit&>(botAI, list, name)
    {
    }

    /// All sets as one text.
    std::string const Save() override;
    /// Reads the sets.
    bool Load(std::string const value) override;

private:
    Outfit list;
};

#endif
