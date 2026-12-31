/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_IMBUEACTION_H
#define PLAYERBOTS_IMBUEACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot puts a sharpening stone on its weapons.
class ImbueWithStoneAction : public Action
{
public:
    /// The action "apply stone" of a bot.
    ImbueWithStoneAction(PlayerbotAI* botAI);

    /// Does it for one weapon that has nothing on it.
    bool Execute(Event event) override;
};

/// The bot puts oil on its weapon.
class ImbueWithOilAction : public Action
{
public:
    /// The action "apply oil" of a bot.
    ImbueWithOilAction(PlayerbotAI* botAI);

    /// Does it for the weapon in the main hand.
    bool Execute(Event event) override;
};

#endif
