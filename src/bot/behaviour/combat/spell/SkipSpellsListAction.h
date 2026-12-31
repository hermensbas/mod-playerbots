/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SKIPSPELLSLISTACTION_H
#define PLAYERBOTS_SKIPSPELLSLISTACTION_H

#include "Action.h"
#include "ChatHelper.h"

class PlayerbotAI;

/// The order "ss": the list of spells that the bot may not use.
class SkipSpellsListAction : public Action
{
public:
    /// The action "ss" of a bot.
    SkipSpellsListAction(PlayerbotAI* botAI) : Action(botAI, "ss") {}

    /// Shows or changes the list, and saves it.
    bool Execute(Event event) override;

private:
    /// Reads numbers with commas between them.
    SpellIds parseIds(std::string const text);
    /// Adds a spell to the list or takes it off.
    bool Change(std::string spell);
};

#endif
