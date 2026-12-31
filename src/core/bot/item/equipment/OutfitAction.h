/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_OUTFITACTION_H
#define PLAYERBOTS_OUTFITACTION_H

#include "ChatHelper.h"
#include "EquipAction.h"

class PlayerbotAI;

/// The order "outfit": sets of gear with a name.
class OutfitAction : public EquipAction
{
public:
    /// The action "outfit" of a bot.
    OutfitAction(PlayerbotAI* botAI) : EquipAction(botAI, "outfit") {}

    /// Reads the order: shows, saves, puts on or forgets a set.
    bool Execute(Event event) override;

private:
    /// Shows all sets.
    void List();
    /// Saves these items as a set with this name.
    void Save(std::string const name, ItemIds outfit);
    /// Saves what the bot wears now as a set with this name.
    void Update(std::string const name);
};

#endif
