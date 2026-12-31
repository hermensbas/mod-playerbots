/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SAVEAIACTION_H
#define PLAYERBOTS_SAVEAIACTION_H

#include "Action.h"

class PlayerbotAI;

/// "save ai <name>", "load ai <name>" and "list ai": the strategies and settings of the bot, under a name.
class SaveAiAction : public Action
{
public:
    /// `name`: one of the three orders.
    SaveAiAction(PlayerbotAI* botAI, std::string const& name) : Action(botAI, name) {}

    /// Saves, loads or shows them.
    bool Execute(Event event) override;
};

#endif
