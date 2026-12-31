/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTIVALUE_H
#define PLAYERBOTS_RTIVALUE_H

#include "Value.h"

class PlayerbotAI;

/// The icon that the bot fights.
class RtiValue : public ManualSetValue<std::string>
{
public:
    /// The value "skull" of a bot.
    RtiValue(PlayerbotAI* botAI);

    /// The name of the icon.
    std::string const Save() override;
    /// Reads the name of the icon.
    bool Load(std::string const text) override;
};

/// The icon that the bot takes out of the fight.
class RtiCcValue : public ManualSetValue<std::string>
{
public:
    /// The value "moon" of a bot.
    RtiCcValue(PlayerbotAI* botAI);

    /// The name of the icon.
    std::string const Save() override;
    /// Reads the name of the icon.
    bool Load(std::string const text) override;
};

#endif
