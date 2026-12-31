/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STATSVALUES_H
#define PLAYERBOTS_STATSVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// The health of somebody in percent.
class HealthValue : public Uint8CalculatedValue, public Qualified
{
public:
    HealthValue(PlayerbotAI* botAI, std::string const name = "health") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// Whether somebody is dead.
class IsDeadValue : public BoolCalculatedValue, public Qualified
{
public:
    IsDeadValue(PlayerbotAI* botAI, std::string const name = "dead") : BoolCalculatedValue(botAI, name) {}

    Unit* GetTarget();
    bool Calculate() override;
};

/// Whether the pet of the bot is dead.
class PetIsDeadValue : public BoolCalculatedValue
{
public:
    PetIsDeadValue(PlayerbotAI* botAI, std::string const name = "pet dead") : BoolCalculatedValue(botAI, name) {}

    bool Calculate() override;
};

/// Whether the pet of the bot is happy. Without a pet: yes.
class PetIsHappyValue : public BoolCalculatedValue
{
public:
    PetIsHappyValue(PlayerbotAI* botAI, std::string const name = "pet happy") : BoolCalculatedValue(botAI, name) {}

    bool Calculate() override;
};

/// The rage of somebody.
class RageValue : public Uint8CalculatedValue, public Qualified
{
public:
    RageValue(PlayerbotAI* botAI, std::string const name = "rage") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// The energy of somebody.
class EnergyValue : public Uint8CalculatedValue, public Qualified
{
public:
    EnergyValue(PlayerbotAI* botAI, std::string const name = "energy") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// The mana of somebody in percent.
class ManaValue : public Uint8CalculatedValue, public Qualified
{
public:
    ManaValue(PlayerbotAI* botAI, std::string const name = "mana") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// Whether somebody uses mana.
class HasManaValue : public BoolCalculatedValue, public Qualified
{
public:
    HasManaValue(PlayerbotAI* botAI, std::string const name = "has mana")
        : BoolCalculatedValue(botAI, name, 2 * IN_MILLISECONDS)
    {
    }

    Unit* GetTarget();
    bool Calculate() override;
};

/// The combo points of the bot on somebody.
class ComboPointsValue : public Uint8CalculatedValue, public Qualified
{
public:
    ComboPointsValue(PlayerbotAI* botAI, std::string const name = "combo points") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// Whether somebody rides.
class IsMountedValue : public BoolCalculatedValue, public Qualified
{
public:
    IsMountedValue(PlayerbotAI* botAI, std::string const name = "mounted") : BoolCalculatedValue(botAI, name) {}

    Unit* GetTarget();
    bool Calculate() override;
};

/// Whether somebody is in a fight. For the bot itself also when its group fights near it.
class IsInCombatValue : public MemoryCalculatedValue<bool>, public Qualified
{
public:
    IsInCombatValue(PlayerbotAI* botAI, std::string const name = "combat") : MemoryCalculatedValue(botAI, name) {}

    Unit* GetTarget();
    bool Calculate() override;
    bool EqualToLast(bool value) override;
};

/// How full the bags are, in percent.
class BagSpaceValue : public Uint8CalculatedValue
{
public:
    BagSpaceValue(PlayerbotAI* botAI, std::string const name = "bag space") : Uint8CalculatedValue(botAI, name) {}

    uint8 Calculate() override;
};

/// How full the bank of the bot is, in percent.
class BankSpaceValue : public Uint8CalculatedValue
{
public:
    BankSpaceValue(PlayerbotAI* botAI, std::string const name = "bank space") : Uint8CalculatedValue(botAI, name) {}

    uint8 Calculate() override;
};

/// The state of all gear of the bot, in percent.
class DurabilityValue : public Uint8CalculatedValue
{
public:
    DurabilityValue(PlayerbotAI* botAI, std::string const name = "durability") : Uint8CalculatedValue(botAI, name) {}

    uint8 Calculate() override;
};

/// The state of its most broken item, in percent.
class LowestDurabilityValue : public Uint8CalculatedValue
{
public:
    LowestDurabilityValue(PlayerbotAI* botAI) : Uint8CalculatedValue(botAI, "lowest durability") {}

    uint8 Calculate() override;
};

/// How fast somebody runs, in percent of the normal speed.
class SpeedValue : public Uint8CalculatedValue, public Qualified
{
public:
    SpeedValue(PlayerbotAI* botAI, std::string const name = "speed") : Uint8CalculatedValue(botAI, name) {}

    Unit* GetTarget();
    uint8 Calculate() override;
};

/// Whether the bot is in a group.
class IsInGroupValue : public BoolCalculatedValue
{
public:
    IsInGroupValue(PlayerbotAI* botAI, std::string const name = "in group") : BoolCalculatedValue(botAI, name) {}

    bool Calculate() override;
};

/// How often the bot has died.
class DeathCountValue : public ManualSetValue<uint32>
{
public:
    DeathCountValue(PlayerbotAI* botAI, std::string const name = "death count") : ManualSetValue<uint32>(botAI, 0, name)
    {
    }
};

/// The experience of the bot, and since when it has not changed.
class ExperienceValue : public MemoryCalculatedValue<uint32>
{
public:
    ExperienceValue(PlayerbotAI* botAI, std::string const name = "experience", uint32 checkInterval = 60)
        : MemoryCalculatedValue<uint32>(botAI, name, checkInterval)
    {
    }

    bool EqualToLast(uint32 value) override;
    uint32 Calculate() override;
};

/// Changes when the bot gets anywhere: experience, money, quest objectives, kills or items. A bot that stands on one
/// spot and makes progress is not stuck.
class ProgressValue : public MemoryCalculatedValue<uint32>
{
public:
    ProgressValue(PlayerbotAI* botAI) : MemoryCalculatedValue<uint32>(botAI, "progress", 20) {}

    bool EqualToLast(uint32 value) override { return value == lastValue; }
    uint32 Calculate() override;

private:
    /// What counts as progress: experience, money, quests, kills and items.
    struct Snapshot
    {
        uint32 xp = 0;
        uint32 money = 0;
        uint32 questObjectives = 0;
        uint32 kills = 0;
        uint32 items = 0;

        bool operator==(Snapshot const& other) const = default;
    };

    Snapshot TakeSnapshot() const;

    Snapshot _last;
    uint32 _changes = 0;
};

#endif
