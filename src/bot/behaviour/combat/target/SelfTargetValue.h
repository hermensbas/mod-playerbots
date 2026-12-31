/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SELFTARGETVALUE_H
#define PLAYERBOTS_SELFTARGETVALUE_H

#include "Value.h"

class PlayerbotAI;
class Unit;

/// The bot itself.
class SelfTargetValue : public UnitCalculatedValue
{
public:
    /// Its name is "self target", unless a class that builds on it gives another one.
    SelfTargetValue(PlayerbotAI* botAI, std::string const name = "self target") : UnitCalculatedValue(botAI, name) {}

    /// Always the bot.
    Unit* Calculate() override;
};

#endif
