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
    /// Its name is "talents", unless a class that builds on it gives another one.
    ChangeTalentsAction(PlayerbotAI* botAI, std::string const name = "talents") : Action(botAI, name) {}

    /// Reads the order and does it.
    bool Execute(Event event);

private:
    /// The strategies of the build that the bot has now.
    void ResetForNewBuild();
    /// How to use the order.
    std::string TalentsHelp();
    /// All builds from the settings for this class.
    std::string SpecList();
    /// Takes the build with this name.
    std::string SpecPick(std::string param);
    /// Takes the talents of this link.
    std::string SpecApply(std::string param);
};

#endif
