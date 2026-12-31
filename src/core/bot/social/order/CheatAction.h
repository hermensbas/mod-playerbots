/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHEATACTION_H
#define PLAYERBOTS_CHEATACTION_H

#include "Action.h"

class PlayerbotAI;

enum class BotCheatMask : uint32;

/// The order "cheat", only for game masters: which help the bot gets.
class CheatAction : public Action
{
public:
    /// The action "cheat" of a bot.
    CheatAction(PlayerbotAI* botAI) : Action(botAI, "cheat") {}

    /// Reads the order: shows them, or switches them on and off.
    bool Execute(Event event) override;

private:
    /// The help with this name, or none.
    static BotCheatMask GetCheatMask(std::string const cheat);
    /// The name of this help.
    static std::string const GetCheatName(BotCheatMask cheatMask);
    /// Shows what the bot gets.
    void ListCheats();
};

#endif
