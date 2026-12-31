/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACTIVESPELLVALUE_H
#define PLAYERBOTS_ACTIVESPELLVALUE_H

#include "Value.h"

class PlayerbotAI;

/// The spell that the bot casts now.
class ActiveSpellValue : public CalculatedValue<uint32>
{
public:
    /// Its name is "active spell", unless a class that builds on it gives another one.
    ActiveSpellValue(PlayerbotAI* botAI, std::string const name = "active spell") : CalculatedValue<uint32>(botAI, name)
    {
    }

    /// 0 when it casts nothing.
    uint32 Calculate() override;
};

#endif
