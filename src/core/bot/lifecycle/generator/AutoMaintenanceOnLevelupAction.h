/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_AUTOMAINTENANCEONLEVELUPACTION_H
#define PLAYERBOTS_AUTOMAINTENANCEONLEVELUPACTION_H

#include "Action.h"

class PlayerbotAI;

/// After a new level: talents, spells, gear, and a place of the new level.
class AutoMaintenanceOnLevelupAction : public Action
{
public:
    /// Its name is "auto maintenance on levelup", unless a class that builds on it gives another one.
    AutoMaintenanceOnLevelupAction(PlayerbotAI* botAI, std::string const name = "auto maintenance on levelup")
        : Action(botAI, name)
    {
    }

    /// Does all of it.
    bool Execute(Event event);

protected:
    /// Sends a free bot of the world to a place for its level.
    void AutoTeleportForLevel();
    /// Chooses talents for the new points, when the settings want it.
    void AutoPickTalents();
    /// Learns spells, and tells which.
    void AutoLearnSpell();
    /// Gives new gear, food and so on, when the settings want it.
    void AutoUpgradeEquip();
    /// Learns what trainers and quests teach, when the settings want it.
    void LearnSpells(std::ostringstream* out);
    /// Learns the spells that quests of its class teach.
    void LearnQuestSpells(std::ostringstream* out);
    /// The link of a spell.
    std::string const FormatSpell(SpellInfo const* sInfo);
};

#endif
