/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ATTACKERWITHOUTAURATARGETVALUE_H
#define PLAYERBOTS_ATTACKERWITHOUTAURATARGETVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// An attacker that does not have this debuff.
class AttackerWithoutAuraTargetValue : public UnitCalculatedValue, public Qualified
{
public:
    /// Its name is "spell", unless a class that builds on it gives another one.
    AttackerWithoutAuraTargetValue(PlayerbotAI* botAI, std::string range = "spell")
        : UnitCalculatedValue(botAI, "attacker without aura"), range(range)
    {
    }

protected:
    /// The one with the most health, or nullptr.
    Unit* Calculate() override;
    std::string range;
};

/// An attacker near the bot that does not have this debuff.
class MeleeAttackerWithoutAuraTargetValue : public AttackerWithoutAuraTargetValue
{
public:
    /// `checkArc`: only those in front of the bot.
    MeleeAttackerWithoutAuraTargetValue(PlayerbotAI* botAI, bool checkArc = true)
        : AttackerWithoutAuraTargetValue(botAI, "melee"), checkArc(checkArc)
    {
    }
    /// The one with the most health, or nullptr.
    Unit* Calculate() override;
    bool checkArc;
};

#endif
