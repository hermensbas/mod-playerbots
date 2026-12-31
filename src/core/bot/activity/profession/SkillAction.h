/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SKILLACTION_H
#define PLAYERBOTS_SKILLACTION_H

#include "Action.h"

class PlayerbotAI;

/// From cmangos: "skill" tells all skills, "skill cooking" one, and "skill unlearn mining" forgets a profession.
class SkillAction : public Action
{
public:
    /// The action "skill" of a bot.
    SkillAction(PlayerbotAI* botAI) : Action(botAI, "skill") {}

    /// Tells its skills, or unlearns one.
    bool Execute(Event event) override;
};

#endif
