/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LISTSPELLSACTION_H
#define PLAYERBOTS_LISTSPELLSACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The order "spells": shows the spells and recipes of the bot.
class ListSpellsAction : public InventoryAction
{
public:
    /// Its name is "spells", unless a class that builds on it gives another one.
    ListSpellsAction(PlayerbotAI* botAI, std::string const name = "spells") : InventoryAction(botAI, name) {}

    /// Shows them, those with this text or of this profession when the player says one.
    bool Execute(Event event) override;
    /// The spells and their links, by a part of the name, the profession or the level.
    virtual std::vector<std::pair<uint32, std::string>> GetSpellList(std::string filter = "");
};

#endif
