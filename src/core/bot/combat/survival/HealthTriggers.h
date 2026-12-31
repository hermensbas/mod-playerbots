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
    /// `maxValue`: the number must be below it. `minValue`: and at least this much.
    ValueInRangeTrigger(PlayerbotAI* botAI, std::string const name, float maxValue, float minValue)
        : Trigger(botAI, name), maxValue(maxValue), minValue(minValue)
    {
    }

    /// The number.
    virtual float GetValue() = 0;
    /// Yes when the number is between the limits.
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
    /// `maxValue`: the health in % must be below it. `minValue`: and at least this much.
    HealthInRangeTrigger(PlayerbotAI* botAI, std::string const name, float maxValue, float minValue = 0)
        : ValueInRangeTrigger(botAI, name, maxValue, minValue)
    {
    }

    /// Yes when it is alive and the health is between the limits.
    bool IsActive() override;
    /// The health in %.
    float GetValue() override;
};

/// The bot has less health than this.
class LowHealthTrigger : public HealthInRangeTrigger
{
public:
    /// `value`: the health in % must be below it. `minValue`: and at least this much.
    LowHealthTrigger(PlayerbotAI* botAI, std::string const name = "low health",
                     float value = sPlayerbotAIConfig.LowHealth, float minValue = 0)
        : HealthInRangeTrigger(botAI, name, value, minValue)
    {
    }

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// In a group, and none of its healers is near. Not in raids.
class LowHealthWithoutHealerTrigger : public LowHealthTrigger
{
public:
    /// The trigger for "low health without healer".
    LowHealthWithoutHealerTrigger(PlayerbotAI* botAI) : LowHealthTrigger(botAI, "low health without healer") {}

    /// Yes when its health is low and no healer is near.
    bool IsActive() override;
};

/// The health of the bot is below the value CriticalHealth.
class CriticalHealthTrigger : public LowHealthTrigger
{
public:
    /// The trigger for "critical health".
    CriticalHealthTrigger(PlayerbotAI* botAI)
        : LowHealthTrigger(botAI, "critical health", sPlayerbotAIConfig.CriticalHealth, 0)
    {
    }
};

/// The health of the bot is below the value MediumHealth.
class MediumHealthTrigger : public LowHealthTrigger
{
public:
    /// The trigger for "medium health".
    MediumHealthTrigger(PlayerbotAI* botAI)
        : LowHealthTrigger(botAI, "medium health", sPlayerbotAIConfig.MediumHealth, 0)
    {
    }
};

/// The health of the bot is between the values MediumHealth and AlmostFullHealth.
class AlmostFullHealthTrigger : public LowHealthTrigger
{
public:
    /// The trigger for "almost full health".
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
    /// `value`: the health in % must be below it. `minValue`: and at least this much.
    PartyMemberLowHealthTrigger(PlayerbotAI* botAI, std::string const name = "party member low health",
                                float value = sPlayerbotAIConfig.LowHealth, float minValue = 0)
        : HealthInRangeTrigger(botAI, name, value, minValue)
    {
    }

    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override { return "party member to heal"; }
};

/// The health of a member is below the value CriticalHealth.
class PartyMemberCriticalHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    /// The trigger for "party member critical health".
    PartyMemberCriticalHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member critical health", sPlayerbotAIConfig.CriticalHealth, 0)
    {
    }
};

/// The health of a member is below the value MediumHealth.
class PartyMemberMediumHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    /// The trigger for "party member medium health".
    PartyMemberMediumHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member medium health", sPlayerbotAIConfig.MediumHealth, 0)
    {
    }
};

/// The health of a member is below the value AlmostFullHealth.
class PartyMemberAlmostFullHealthTrigger : public PartyMemberLowHealthTrigger
{
public:
    /// The trigger for "party member almost full health".
    PartyMemberAlmostFullHealthTrigger(PlayerbotAI* botAI)
        : PartyMemberLowHealthTrigger(botAI, "party member almost full health", sPlayerbotAIConfig.AlmostFullHealth, 0)
    {
    }
};

/// The enemy has less health than this.
class TargetLowHealthTrigger : public HealthInRangeTrigger
{
public:
    /// `value`: the health in % must be below it. `minValue`: and at least this much.
    TargetLowHealthTrigger(PlayerbotAI* botAI, float value, float minValue = 0)
        : HealthInRangeTrigger(botAI, "target low health", value, minValue)
    {
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
};

/// The enemy has less than 20% health.
class TargetCriticalHealthTrigger : public TargetLowHealthTrigger
{
public:
    /// For one bot.
    TargetCriticalHealthTrigger(PlayerbotAI* botAI) : TargetLowHealthTrigger(botAI, 20) {}
};

/// A healer of the group has little mana.
class HealerLowManaTrigger : public Trigger
{
public:
    /// The trigger "healer low mana" of a bot.
    HealerLowManaTrigger(PlayerbotAI* botAI) : Trigger(botAI, "healer low mana") {}

    /// Its target is the value "healer low mana".
    std::string const GetTargetName() override { return "healer low mana"; }
    /// Yes when there is one.
    bool IsActive() override;
};

/// A member of the group is dead, and the bot can help.
class PartyMemberDeadTrigger : public Trigger
{
public:
    /// The trigger "resurrect" of a bot.
    PartyMemberDeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "resurrect", 1 * IN_MILLISECONDS) {}

    /// Its target is the value "party member to resurrect".
    std::string const GetTargetName() override { return "party member to resurrect"; }
    /// Yes when there is one.
    bool IsActive() override;
};

/// The same in a fight.
class CombatPartyMemberDeadTrigger : public Trigger
{
public:
    /// The trigger "combat party member to resurrect" of a bot.
    CombatPartyMemberDeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "combat party member to resurrect", 1) {}
    /// Its target is the value "party member to resurrect".
    std::string const GetTargetName() override { return "party member to resurrect"; }
    /// Yes when there is one.
    bool IsActive() override;
};

/// The bot is dead.
class DeadTrigger : public Trigger
{
public:
    /// The trigger "dead" of a bot.
    DeadTrigger(PlayerbotAI* botAI) : Trigger(botAI, "dead") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when it is dead.
    bool IsActive() override;
};

/// At least this many members are hurt.
class AoeHealTrigger : public Trigger
{
public:
    /// `type`: how much they are hurt, such as "medium". `count`: how many.
    AoeHealTrigger(PlayerbotAI* botAI, std::string const name, std::string const type, int32 count)
        : Trigger(botAI, name), count(count), type(type)
    {
    }  // reorder args - whipowill
    /// Yes when there are that many.
    bool IsActive() override;

protected:
    int32 count;
    std::string const type;
};

/// From cmangos: two hurt members are enough, in a group of any size. AoeInGroupTrigger is for many hurt members.
class MediumAoeHealTrigger : public Trigger
{
public:
    /// The trigger "medium aoe heal" of a bot.
    MediumAoeHealTrigger(PlayerbotAI* botAI) : Trigger(botAI, "medium aoe heal") {}

    /// Yes when two of them are near enough.
    bool IsActive() override;
};

/// A large part of the group is hurt.
class AoeInGroupTrigger : public Trigger
{
public:
    /// `type`: how much they are hurt, such as "medium".
    AoeInGroupTrigger(PlayerbotAI* botAI, std::string name, std::string type) : Trigger(botAI, name), type(type) {}
    /// Yes when at least five are near, and about half of them are hurt.
    bool IsActive() override;

protected:
    std::string type;
};

#endif
