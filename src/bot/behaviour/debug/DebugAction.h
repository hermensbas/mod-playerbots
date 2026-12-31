/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DEBUGACTION_H
#define PLAYERBOTS_DEBUGACTION_H

#include "Action.h"
#include "ObjectGuid.h"
#include "TravelMgr.h"

class PlayerbotAI;
class Unit;

/// The order "debug": shows an admin what a bot knows and does.
class DebugAction : public Action
{
public:
    /// The action "Debug" of a bot.
    DebugAction(PlayerbotAI* botAI) : Action(botAI, "Debug") {}

    /// Reads the order and shows it. Only for an admin.
    bool Execute(Event event) override;

    /// Shows the look of a spell without casting it.
    void FakeSpell(uint32 spellId, Unit* truecaster, Unit* caster, ObjectGuid target = ObjectGuid::Empty,
                   GuidVector otherTargets = {}, GuidVector missTargets = {}, WorldPosition source = WorldPosition(),
                   WorldPosition dest = WorldPosition(), bool forceDest = false);
    /// Puts an aura on somebody, for a test.
    void addAura(uint32 spellId, Unit* target);
};

#endif
