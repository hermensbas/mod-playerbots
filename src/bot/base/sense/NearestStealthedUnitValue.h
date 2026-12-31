/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEARESTSTEALTHEDUNITVALUE_H
#define PLAYERBOTS_NEARESTSTEALTHEDUNITVALUE_H

#include "Value.h"

class PlayerbotAI;
class Unit;

/// An enemy in stealth or invisible that the bot notices (from cmangos). A bot must not know more than a player, so an
/// enemy that it cannot see does not count.
class NearestStealthedUnitValue : public UnitCalculatedValue
{
public:
    /// The value "nearest stealthed unit" of a bot.
    NearestStealthedUnitValue(PlayerbotAI* botAI) : UnitCalculatedValue(botAI, "nearest stealthed unit") {}

    /// The nearest one, or nullptr.
    Unit* Calculate() override;
};

#endif
