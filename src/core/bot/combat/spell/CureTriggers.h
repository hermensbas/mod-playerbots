/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CURETRIGGERS_H
#define PLAYERBOTS_CURETRIGGERS_H

#include "GenericTriggers.h"

class PlayerbotAI;
class Unit;

/// The bot has something bad that this spell takes away.
class NeedCureTrigger : public SpellTrigger
{
public:
    /// `dispelType`: magic, a curse, a poison or a disease.
    NeedCureTrigger(PlayerbotAI* botAI, std::string const spell, uint32 dispelType)
        : SpellTrigger(botAI, spell, 1 * IN_MILLISECONDS), dispelType(dispelType)
    {
    }

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when it has something of this kind. Somebody who is almost dead comes first.
    bool IsActive() override;

protected:
    uint32 dispelType;
};

/// The enemy has a buff that this spell takes away.
class TargetAuraDispelTrigger : public NeedCureTrigger
{
public:
    /// `dispelType`: magic, or the anger of a creature.
    TargetAuraDispelTrigger(PlayerbotAI* botAI, std::string const spell, uint32 dispelType)
        : NeedCureTrigger(botAI, spell, dispelType)
    {
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
    /// Yes when the enemy has such a buff. Of a player no buff that stays for long.
    bool IsActive() override;
};

/// A member of the group has something bad that this spell takes away.
class PartyMemberNeedCureTrigger : public NeedCureTrigger
{
public:
    /// `dispelType`: magic, a curse, a poison or a disease.
    PartyMemberNeedCureTrigger(PlayerbotAI* botAI, std::string const spell, uint32 dispelType)
        : NeedCureTrigger(botAI, spell, dispelType)
    {
    }

    /// Its target is the value "party member to dispel".
    Value<Unit*>* GetTargetValue() override;
    /// Yes when there is such a member. Somebody who is almost dead comes first.
    bool IsActive() override;
};

/// The bot misses a world buff from the settings.
class NeedWorldBuffTrigger : public Trigger
{
public:
    /// For one bot.
    NeedWorldBuffTrigger(PlayerbotAI* botAI) : Trigger(botAI) {}

    /// Yes when one of them is not there.
    bool IsActive() override;
};

#endif
