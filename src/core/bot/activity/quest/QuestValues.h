/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUESTVALUES_H
#define PLAYERBOTS_QUESTVALUES_H

#include "Value.h"

class PlayerbotAI;

/// How many more quests the bot can take.
class FreeQuestLogSlotValue : public Uint8CalculatedValue
{
public:
    /// The value "free quest log slots" of a bot, looked up again after 2 seconds.
    FreeQuestLogSlotValue(PlayerbotAI* botAI) : Uint8CalculatedValue(botAI, "free quest log slots", 2) {}

    /// Counts the free places in its quest log.
    uint8 Calculate() override;
};

#endif
