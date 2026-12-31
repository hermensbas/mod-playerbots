/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HEALTHTRIGGERS_H
#define PLAYERBOTS_HEALTHTRIGGERS_H

#include "PlayerbotAIConfig.h"
#include "Trigger.h"
#include <stdexcept>

class PlayerbotAI;

/// Whether the bot is a healer, and somebody has less health than this. Then other things have to wait.
bool MustHealFirst(PlayerbotAI* botAI, uint32 health);

/// The base for triggers about a number between two limits.
class ValueInRangeTrigger : public Trigger
{
public:
    ValueInRangeTrigger(PlayerbotAI* botAI, std::string const name, float maxValue, float minValue)
        : Trigger(botAI, name), maxValue(maxValue), minValue(minValue)
    {
    }

    virtual float GetValue() = 0;
    bool IsActive() override
    {
        float value = GetValue();
        return value < maxValue && value >= minValue;
    }

protected:
    float maxValue, minValue;
};

/// The health of somebody is between these limits.
class HealthInRangeTrigger : public ValueInRangeTrigger
{
public:
    HealthInRangeTrigger(PlayerbotAI* botAI, std::string const name, float maxValue, float minValue = 0)
        : ValueInRangeTrigger(botAI, name, maxValue, minValue)
    {
    }

    bool IsActive() override;
    float GetValue() override;
};

/// The bot has less health than this.
class LowHealthTrigger : public HealthInRangeTrigger
{
public:
    LowHealthTrigger(PlayerbotAI* botAI, std::string const name = "low health",
                     float value = sPlayerbotAIConfig.LowHealth, float minValue = 0)
        : HealthInRangeTrigger(botAI, name, value, minValue)
    {
    }

    std::string const GetTargetName() override { return "self target"; }
};

/// In a group, and none of its healers is near. Not in raids.
class LowHealthWithoutHealerTrigger : public LowHealthTrigger
{
public:
    LowHealthWithoutHealerTrigger(PlayerbotAI* botAI) : LowHealthTrigger(botAI, "low health without healer") {}

    bool IsActive() override;
};

/// The health of the bot is below the value CriticalHealth.
class CriticalHealthTrigger : public LowHealthTrigger
{
public:
    CriticalHealthTrigger(PlayerbotAI* botAI)
        : LowHealthTrigger(botAI, "critical health", sPlayerbotAIConfig.CriticalHealth, 0)
    {
    }
};

/// The health of the bot is below the value MediumHealth.
class MediumHealthTrigger : public LowHealthTrigger
{
public:
    MediumHealthTrigger(PlayerbotAI* botAI)
        : LowHealthTrigger(botAI, "medium health", sPlayerbotAIConfig.MediumHealth, 0)
    {
    }
};

/// The health of the bot is between the values MediumHealth and AlmostFullHealth.
class AlmostFullHealthTrigger : public LowHealthTrigger
{
public:
    AlmostFullHealthTrigger(PlayerbotAI* botAI)
        : LowHealthTrigger(botAI, "almost full health", sPlayerbotAIConfig.AlmostFullHealth,
                           sPlayerbotAIConfig.MediumHealth)
    {
    }
};

/// The most hurt member of the group has less health than this.
class PartyMemberLowHealthTrigger : public HealthInRangeTrigger
{
public:
    PartyMemberLowHealthTrigger(PlayerbotAI* botAI, std::string const name = "party member low health",
                                float value = sPlayerbotAIConfig.LowHealth, float minValue = 0)
        : HealthInRangeTrigger(botAI, name, value, minValue)
    {
    }

    std::string const GetTargetName() override { return "party member to heal"; }
};

/// The health of a member is below the value CriticalHealth.
class PartyMemberCriticalHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    PartyMemberCriticalHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member critical health", sPlayerbotAIConfig.CriticalHealth, 0)
    {
    }
};

/// The health of a member is below the value MediumHealth.
class PartyMemberMediumHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    PartyMemberMediumHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member medium health", sPlayerbotAIConfig.MediumHealth, 0)
    {
    }
};

/// The health of a member is below the value AlmostFullHealth.
class PartyMemberAlmostFullHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    PartyMemberAlmostFullHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member almost full health", sPlayerbotAIConfig.AlmostFullHealth, 0)
    {
    }
};

/// The enemy has less health than this.
class TargetLowHealthTrigger : public HealthInRangeTrigger
{
public:
    TargetLowHealthTrigger(PlayerbotAI* botAI, float value, float minValue = 0)
        : HealthInRangeTrigger(botAI, "target low health", value, minValue)
    {
    }

    std::string const GetTargetName() override { return "current target"; }
};

/// The enemy has less than 20% health.
class TargetCriticalHealthTrigger : public TargetLowHealthTrigger
{
public:
    TargetCriticalHealthTrigger(PlayerbotAI* botAI) : TargetLowHealthTrigger(botAI, 20) {}
};

/// A healer of the group has little mana.
class HealerLowManaTrigger : public Trigger
{
public:
    HealerLowManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "healer low mana") {}

    std::string const GetTargetName() override { return "healer low mana"; }
    bool IsActive() override;
};

/// A member of the group is dead, and the bot can help.
class PartyMemberDeadTrigger : public Trigger
{
public:
    PartyMemberDeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "resurrect", 1 * IN_MILLISECONDS) {}

    std::string const GetTargetName() override { return "party member to resurrect"; }
    bool IsActive() override;
};

/// The same in a fight.
class CombatPartyMemberDeadTrigger : public Trigger
{
public:
    CombatPartyMemberDeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "combat party member to resurrect", 1) {}
    std::string const GetTargetName() override { return "party member to resurrect"; }
    bool IsActive() override;
};

/// The bot is dead.
class DeadTrigger : public Trigger
{
public:
    DeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "dead") {}

    std::string const GetTargetName() override { return "self target"; }
    bool IsActive() override;
};

/// At least this many members are hurt.
class AoeHealTrigger : public Trigger
{
public:
    AoeHealTrigger(PlayerbotAI* botAI, std::string const name, std::string const type, int32 count)
        : Trigger(botAI, name), count(count), type(type)
    {
    }  // reorder args - whipowill
    bool IsActive() override;

protected:
    int32 count;
    std::string const type;
};

/// From cmangos: two hurt members are enough, in a group of any size. AoeInGroupTrigger is for many hurt members.
class MediumAoeHealTrigger : public Trigger
{
public:
    MediumAoeHealTrigger(PlayerbotAI* botAI) : Trigger(botAI, "medium aoe heal") {}

    bool IsActive() override;
};

/// A large part of the group is hurt.
class AoeInGroupTrigger : public Trigger
{
public:
    AoeInGroupTrigger(PlayerbotAI* botAI, std::string name, std::string type) : Trigger(botAI, name), type(type) {}
    bool IsActive() override;

protected:
    std::string type;
};

#endif
