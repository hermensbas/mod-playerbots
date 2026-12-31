/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WHOACTION_H
#define PLAYERBOTS_WHOACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The order "who": the bot answers when it has this skill, item or talent build.
class WhoAction : public InventoryAction
{
public:
    /// The action "who" of a bot.
    WhoAction(PlayerbotAI* botAI) : InventoryAction(botAI, "who") {}

    /// Whispers to the one who asks, when it fits.
    bool Execute(Event event) override;

private:
    /// The items that fit, or an empty text.
    std::string const QueryTrade(std::string const text);
    /// The skill with its number, or an empty text.
    std::string const QuerySkill(std::string const text);
    /// Race, class, talents and level as text.
    std::string const QuerySpec(std::string const text);
};

#endif
