/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   David Parra Ausina (davidonete/Flekz) <davidparraausina@gmail.com> - original author
 */

#ifndef PLAYERBOTS_WAITFORATTACKTIMEVALUE_H
#define PLAYERBOTS_WAITFORATTACKTIMEVALUE_H

#include "Value.h"

class PlayerbotAI;

/// How many seconds the bot waits before it attacks, by order of a player.
class WaitForAttackTimeValue : public ManualSetValue<uint8>
{
public:
    /// The value "wait for attack time" of a bot.
    WaitForAttackTimeValue(PlayerbotAI* botAI) : ManualSetValue<uint8>(botAI, 10, "wait for attack time") {}
};

/// When the fight began.
class CombatStartTimeValue : public ManualSetValue<time_t>
{
public:
    /// The value "combat start time" of a bot.
    CombatStartTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0, "combat start time") {}
};

#endif
