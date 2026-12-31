/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDVALUES_H
#define PLAYERBOTS_GUILDVALUES_H

#include "Value.h"

class PlayerbotAI;

/// How many names stand on the charter of the bot.
class PetitionSignsValue : public SingleCalculatedValue<uint8>
{
public:
    /// The value "petition signs" of a bot.
    PetitionSignsValue(PlayerbotAI* botAI) : SingleCalculatedValue<uint8>(botAI, "petition signs") {}

    /// 0 without a charter.
    uint8 Calculate();
};

#endif
