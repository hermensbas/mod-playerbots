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
    /// Its name is "health", unless a class that builds on it gives another one.
    HealthValue(PlayerbotAI* botAI, std::string const name = "health") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// 100 when there is nobody.
    uint8 Calculate() override;
};

/// Whether somebody is dead.
class IsDeadValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "dead", unless a class that builds on it gives another one.
    IsDeadValue(PlayerbotAI* botAI, std::string const name = "dead") : BoolCalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Yes when it is not alive.
    bool Calculate() override;
};

/// Whether the pet of the bot is dead.
class PetIsDeadValue : public BoolCalculatedValue
{
public:
    /// Its name is "pet dead", unless a class that builds on it gives another one.
    PetIsDeadValue(PlayerbotAI* botAI, std::string const name = "pet dead") : BoolCalculatedValue(botAI, name) {}

    /// Yes also when the dead pet is not there any more. No for somebody without a pet.
    bool Calculate() override;
};

/// Whether the pet of the bot is happy. Without a pet: yes.
class PetIsHappyValue : public BoolCalculatedValue
{
public:
    /// Its name is "pet happy", unless a class that builds on it gives another one.
    PetIsHappyValue(PlayerbotAI* botAI, std::string const name = "pet happy") : BoolCalculatedValue(botAI, name) {}

    /// Yes only when it is really happy.
    bool Calculate() override;
};

/// The rage of somebody.
class RageValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "rage", unless a class that builds on it gives another one.
    RageValue(PlayerbotAI* botAI, std::string const name = "rage") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// From 0 to 100.
    uint8 Calculate() override;
};

/// The energy of somebody.
class EnergyValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "energy", unless a class that builds on it gives another one.
    EnergyValue(PlayerbotAI* botAI, std::string const name = "energy") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// From 0 to 100, with talents a bit more.
    uint8 Calculate() override;
};

/// The mana of somebody in percent.
class ManaValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "mana", unless a class that builds on it gives another one.
    ManaValue(PlayerbotAI* botAI, std::string const name = "mana") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// 100 when there is nobody, 0 for somebody without mana.
    uint8 Calculate() override;
};

/// Whether somebody uses mana.
class HasManaValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "has mana", unless a class that builds on it gives another one.
    HasManaValue(PlayerbotAI* botAI, std::string const name = "has mana")
        : BoolCalculatedValue(botAI, name, 2 * IN_MILLISECONDS)
    {
    }

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Yes when it has a mana bar.
    bool Calculate() override;
};

/// The combo points of the bot on somebody.
class ComboPointsValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "combo points", unless a class that builds on it gives another one.
    ComboPointsValue(PlayerbotAI* botAI, std::string const name = "combo points") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// 0 when the points are on somebody else.
    uint8 Calculate() override;
};

/// Whether somebody rides.
class IsMountedValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "mounted", unless a class that builds on it gives another one.
    IsMountedValue(PlayerbotAI* botAI, std::string const name = "mounted") : BoolCalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Yes when it sits on a mount.
    bool Calculate() override;
};

/// Whether somebody is in a fight. For the bot itself also when its group fights near it.
class IsInCombatValue : public MemoryCalculatedValue<bool>, public Qualified
{
public:
    /// Its name is "combat", unless a class that builds on it gives another one.
    IsInCombatValue(PlayerbotAI* botAI, std::string const name = "combat") : MemoryCalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Yes when it fights.
    bool Calculate() override;
    /// Is it as before?
    bool EqualToLast(bool value) override;
};

/// How full the bags are, in percent.
class BagSpaceValue : public Uint8CalculatedValue
{
public:
    /// Its name is "bag space", unless a class that builds on it gives another one.
    BagSpaceValue(PlayerbotAI* botAI, std::string const name = "bag space") : Uint8CalculatedValue(botAI, name) {}

    /// 0 = empty, 100 = full.
    uint8 Calculate() override;
};

/// How full the bank of the bot is, in percent.
class BankSpaceValue : public Uint8CalculatedValue
{
public:
    /// Its name is "bank space", unless a class that builds on it gives another one.
    BankSpaceValue(PlayerbotAI* botAI, std::string const name = "bank space") : Uint8CalculatedValue(botAI, name) {}

    /// 0 = empty, 100 = full.
    uint8 Calculate() override;
};

/// The state of all gear of the bot, in percent.
class DurabilityValue : public Uint8CalculatedValue
{
public:
    /// Its name is "durability", unless a class that builds on it gives another one.
    DurabilityValue(PlayerbotAI* botAI, std::string const name = "durability") : Uint8CalculatedValue(botAI, name) {}

    /// 100 = as new. Only what the bot wears.
    uint8 Calculate() override;
};

/// The state of its most broken item, in percent.
class LowestDurabilityValue : public Uint8CalculatedValue
{
public:
    /// The value "lowest durability" of a bot.
    LowestDurabilityValue(PlayerbotAI* botAI) : Uint8CalculatedValue(botAI, "lowest durability") {}

    /// 100 = as new. What the bot wears, and what is in its backpack.
    uint8 Calculate() override;
};

/// How fast somebody runs, in percent of the normal speed.
class SpeedValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "speed", unless a class that builds on it gives another one.
    SpeedValue(PlayerbotAI* botAI, std::string const name = "speed") : Uint8CalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// 100 = the normal speed.
    uint8 Calculate() override;
};

/// Whether the bot is in a group.
class IsInGroupValue : public BoolCalculatedValue
{
public:
    /// Its name is "in group", unless a class that builds on it gives another one.
    IsInGroupValue(PlayerbotAI* botAI, std::string const name = "in group") : BoolCalculatedValue(botAI, name) {}

    /// Yes when it has one.
    bool Calculate() override;
};

/// How often the bot has died.
class DeathCountValue : public ManualSetValue<uint32>
{
public:
    /// Its name is "death count", unless a class that builds on it gives another one.
    DeathCountValue(PlayerbotAI* botAI, std::string const name = "death count") : ManualSetValue<uint32>(botAI, 0, name)
    {
    }
};

/// The experience of the bot, and since when it has not changed.
class ExperienceValue : public MemoryCalculatedValue<uint32>
{
public:
    /// `checkInterval`: the time between two checks, in seconds.
    ExperienceValue(PlayerbotAI* botAI, std::string const name = "experience", uint32 checkInterval = 60)
        : MemoryCalculatedValue<uint32>(botAI, name, checkInterval)
    {
    }

    /// Is it as before?
    bool EqualToLast(uint32 value) override;
    /// The points since the last level.
    uint32 Calculate() override;
};

/// Changes when the bot gets anywhere: experience, money, quest objectives, kills or items. A bot that stands on one
/// spot and makes progress is not stuck.
class ProgressValue : public MemoryCalculatedValue<uint32>
{
public:
    /// The value "progress" of a bot, looked up again after 20 seconds.
    ProgressValue(PlayerbotAI* botAI) : MemoryCalculatedValue<uint32>(botAI, "progress", 20) {}

    /// Is it as before?
    bool EqualToLast(uint32 value) override { return value == lastValue; }
    /// A number that goes up with each change.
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

        /// Is all the same?
        bool operator==(Snapshot const& other) const = default;
    };

    /// All that counts, as it is now.
    Snapshot TakeSnapshot() const;

    Snapshot _last;
    uint32 _changes = 0;
};

#endif
