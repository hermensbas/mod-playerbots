/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_FOODACTIONS_H
#define PLAYERBOTS_FOODACTIONS_H

#include "UseItemAction.h"

class PlayerbotAI;

/// The bot drinks to get mana.
class DrinkAction : public UseItemAction
{
public:
    /// The action "drink" of a bot.
    DrinkAction(PlayerbotAI* botAI) : UseItemAction(botAI, "drink") {}

    /// Drinks. With the cheat it needs nothing for it.
    bool Execute(Event event) override;
    /// Yes when its mana is not full, and its group is not far away.
    bool isUseful() override;
    /// Yes outside of a fight, when it has a drink or the cheat.
    bool isPossible() override;
};

/// The bot eats to get health.
class EatAction : public UseItemAction
{
public:
    /// "food" is the inventory category; the action and chat command are named "eat".
    EatAction(PlayerbotAI* botAI) : UseItemAction(botAI, "eat", false, "food") {}

    /// Eats. With the cheat it needs nothing for it.
    bool Execute(Event event) override;
    /// Yes when its health is not full, and its group is not far away.
    bool isUseful() override;
    /// Yes outside of a fight, when it has food or the cheat.
    bool isPossible() override;
};

#endif
