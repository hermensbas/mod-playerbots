/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_USELIGHTWELLACTION_H
#define PLAYERBOTS_USELIGHTWELLACTION_H

#include "MovementActions.h"

class Creature;
class PlayerbotAI;

/// Goes to the lightwell of a priest in its group and clicks it (from cmangos). In Wrath of the Lich King it is a
/// creature and no object, and a large hit ends the heal.
class UseLightwellAction : public MovementAction
{
public:
    /// The action "use lightwell" of a bot.
    UseLightwellAction(PlayerbotAI* botAI) : MovementAction(botAI, "use lightwell") {}

    /// Goes there and clicks it.
    bool Execute(Event event) override;
    /// Yes when it is hurt, nothing attacks it, and there is one.
    bool isUseful() override;

    /// The one of a member of its group, the nearest first.
    static Creature* Find(Player* bot, float range);
};

#endif
