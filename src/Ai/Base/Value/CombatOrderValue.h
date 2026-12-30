/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_COMBATORDERVALUE_H
#define PLAYERBOTS_COMBATORDERVALUE_H

#include "ObjectGuid.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// The order of the player for fights: "order assist <name>" or "order protect <name>" (from cmangos).
struct CombatOrder
{
    ObjectGuid member;
    bool isToProtect{false};
};

class CombatOrderValue : public ManualSetValue<CombatOrder>
{
public:
    CombatOrderValue(PlayerbotAI* botAI) : ManualSetValue<CombatOrder>(botAI, {}, "combat order") {}

    /**
     * The enemy that the member fights, or the one that attacks it. Nothing without an order. `isTank`: the one that
     * the bot has the least threat with, else the one with the least health.
     */
    static Unit* FindTarget(PlayerbotAI* botAI, bool isTank);
};

class FollowTargetValue : public ManualSetValue<ObjectGuid>
{
public:
    FollowTargetValue(PlayerbotAI* botAI) : ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, "follow target") {}
};

#endif
