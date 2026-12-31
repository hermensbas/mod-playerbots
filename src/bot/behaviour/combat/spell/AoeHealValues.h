/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AOEHEALVALUES_H
#define PLAYERBOTS_AOEHEALVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// How many members near the bot are hurt this much.
class AoeHealValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "aoe heal", unless a class that builds on it gives another one.
    AoeHealValue(PlayerbotAI* botAI, std::string const name = "aoe heal") : Uint8CalculatedValue(botAI, name) {}

    /// "low", "medium", "critical" or "almost full": below which health a member counts.
    uint8 Calculate() override;

    /// The members of the group within this range that have at most this much health, in percent.
    static uint8 CountHurt(PlayerbotAI* botAI, float maxHealth, float range, bool isOwnSubgroupOnly = false);
};

#endif
