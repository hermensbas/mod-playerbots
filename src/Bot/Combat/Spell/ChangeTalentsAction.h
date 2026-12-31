/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHANGETALENTSACTION_H
#define PLAYERBOTS_CHANGETALENTSACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "talents": shows, chooses and switches the talents.
class ChangeTalentsAction : public Action
{
public:
    ChangeTalentsAction(PlayerbotAI* botAI, std::string const name = "talents") : Action(botAI, name) {}

    bool Execute(Event event);

private:
    // The strategies of the build that the bot has now.
    void ResetForNewBuild();
    std::string TalentsHelp();
    std::string SpecList();
    std::string SpecPick(std::string param);
    std::string SpecApply(std::string param);
};

#endif
