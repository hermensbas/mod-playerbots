/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STATSCOLLECTOR_H
#define PLAYERBOTS_STATSCOLLECTOR_H

#include "ItemTemplate.h"
#include "SpellInfo.h"

class Player;

struct ScalingStatDistributionEntry;
struct ScalingStatValuesEntry;

enum StatsType : uint8
{
    // Basic stats
    STATS_TYPE_AGILITY = 0,
    STATS_TYPE_STRENGTH,
    STATS_TYPE_INTELLECT,
    STATS_TYPE_SPIRIT,
    STATS_TYPE_STAMINA,
    STATS_TYPE_HIT,
    STATS_TYPE_CRIT,
    STATS_TYPE_HASTE,
    // Stats for tank
    STATS_TYPE_ARMOR,
    STATS_TYPE_DEFENSE,
    STATS_TYPE_DODGE,
    STATS_TYPE_PARRY,
    STATS_TYPE_BLOCK_VALUE,
    STATS_TYPE_BLOCK_RATING,
    STATS_TYPE_RESILIENCE,
    STATS_TYPE_HEALTH_REGENERATION,
    // Stats for spell damage
    STATS_TYPE_SPELL_POWER,
    STATS_TYPE_SPELL_PENETRATION,
    // Stats for heal
    STATS_TYPE_HEAL_POWER,
    STATS_TYPE_MANA_REGENERATION,
    // Stats for physical damage and melee
    STATS_TYPE_ATTACK_POWER,
    STATS_TYPE_ARMOR_PENETRATION,
    STATS_TYPE_EXPERTISE,
    // Stats for weapon dps
    STATS_TYPE_MELEE_DPS,
    STATS_TYPE_RANGED_DPS,
    // Threat reduction in percent (+2% threat counts as -2) and resistance to all magic schools
    STATS_TYPE_THREAT_REDUCTION,
    STATS_TYPE_RESISTANCE,
    // Bonus for unrecognized stats
    STATS_TYPE_BONUS,
    STATS_TYPE_MAX = 28
};

enum CollectorType : uint8
{
    MELEE_DMG = 1,
    MELEE_TANK = 2,
    RANGED = 4,
    SPELL_DMG = 8,
    SPELL_HEAL = 16,
    MELEE = MELEE_DMG | MELEE_TANK,
    SPELL = SPELL_DMG | SPELL_HEAL
};

/// Adds up the stats of an item, also those of its spells.
class StatsCollector
{
public:
    /// `type`: melee, ranged, tank, spells or heals. `cls`, `lvl`: for whom, -1 = for everybody.
    StatsCollector(CollectorType type, int32 cls = -1, int32 lvl = -1, Player* player = nullptr);
    /// Begins empty.
    StatsCollector(StatsCollector& stats) = default;
    /// All stats back to 0.
    void Reset();
    /// Adds all stats of an item, with its spells, sockets and enchantments.
    void CollectItemStats(ItemTemplate const* proto);
    /// Adds what a spell gives, by its time and its chance.
    void CollectSpellStats(uint32 spellId, float multiplier = 1.0f, Milliseconds spellCooldown = -1ms);
    /// Adds what an enchantment gives.
    void CollectEnchantStats(SpellItemEnchantmentEntry const* enchant, uint32 default_enchant_amount = 0,
                             uint32 weaponDelay = 0, bool isRanged = false);
    /// Would this kind of fighter set this spell off?
    bool CanBeTriggeredByType(SpellInfo const* spellInfo, uint32 procFlags, bool strict = true);
    /// Does this kind of fighter use the spells that this one is for?
    bool CheckSpellValidation(uint32 spellFamilyName, flag96 spelFalimyFlags, bool strict = true);

public:
    float stats[STATS_TYPE_MAX];

private:
    /// Adds the damage of a weapon.
    void CollectWeaponDamageStats(ItemTemplate const* proto, ScalingStatValuesEntry const* ssv);
    /// Adds the numbers that stand on the item.
    void CollectItemStatValues(ItemTemplate const* proto, ScalingStatDistributionEntry const* ssd,
                               ScalingStatValuesEntry const* ssv);
    /// Adds one number that stands on the item.
    void CollectByItemStatType(uint32 itemStatType, int32 val);
    /// Adds resistance against magic.
    void CollectMagicResistance(uint32 schoolMask, float val);
    /// Spells that need numbers of their own.
    /// @return true when this is one
    bool SpecialSpellFilter(uint32 spellId);
    /// Enchantments that need numbers of their own.
    /// @return true when this is one
    bool SpecialEnchantFilter(uint32 enchantSpellId);

    /// Adds what an aura gives, by the time that it is there.
    void HandleApplyAura(SpellEffectInfo const& effectInfo, SpellInfo const* spellInfo, float multiplier,
                         bool canNextTrigger, Milliseconds triggerCooldown, bool permanent);
    /// The average number of an effect at this level.
    float AverageValue(SpellEffectInfo const& effectInfo, SpellInfo const* spellInfo);

    /// Gets the value of the buff that a core script casts on proc. The spell_proc cooldown sets the uptime.
    void CollectScriptedProcBuff(uint32 procSpellId, uint32 buffSpellId, float multiplier = 1.0f);
    /// Adds the numbers of a spell that only a script knows.
    /// @return true when there are any
    bool ApplyScriptedProcValues(uint32 spellId);
    /// For spell_item_trinket_stack procs: gets the value of the trigger spell over stacks x ICD.
    void CollectStackTriggerProc(uint32 procSpellId, uint32 triggerSpellId);

private:
    CollectorType type_;
    uint32 cls_;
    int32 lvl_;
    Player* player_ = nullptr;
};

#endif
