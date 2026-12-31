/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STATSWEIGHTCALCULATOR_H
#define PLAYERBOTS_STATSWEIGHTCALCULATOR_H

#include "Player.h"
#include "StatsCollector.h"

#define ITEM_SUBCLASS_MASK_SINGLE_HAND                                                                        \
    ((1 << ITEM_SUBCLASS_WEAPON_AXE) | (1 << ITEM_SUBCLASS_WEAPON_MACE) | (1 << ITEM_SUBCLASS_WEAPON_SWORD) | \
     (1 << ITEM_SUBCLASS_WEAPON_DAGGER) | (1 << ITEM_SUBCLASS_WEAPON_FIST))

enum StatsOverflowThreshold
{
    SPELL_HIT_OVERFLOW = 14,
    MELEE_HIT_OVERFLOW = 8,
    RANGED_HIT_OVERFLOW = 8,
    EXPERTISE_OVERFLOW = 26,
    DEFENSE_OVERFLOW = 140,
    ARMOR_PENETRATION_OVERFLOW = 100
};

/// Says how good an item is for the class and talents of a bot.
class StatsWeightCalculator
{
public:
    /// `player`: for whom the items are.
    StatsWeightCalculator(Player* player);
    /// Forgets the last item.
    void Reset();
    /// How good this item is. `slot`: where it would go, -1 = anywhere.
    float CalculateItem(uint32 itemId, int32 randomPropertyId = 0, int32 slot = -1);
    /// How good this enchantment is.
    float CalculateEnchant(uint32 enchantId, uint32 weaponDelay = 0, bool isRanged = false);
    /// The best "of the ..." that this item can have, or 0.
    int32 PickBestRandomPropertyId(uint32 itemId);

    /// Should points above a limit, such as hit, count for nothing?
    void SetOverflowPenalty(bool apply) { enable_overflow_penalty_ = apply; }
    /// Should the bonus of a set count?
    void SetItemSetBonus(bool apply) { enable_item_set_bonus_ = apply; }
    /// Is it for fights against players?
    void SetPvpSpec(bool isPvp) { pvpSpec_ = isPvp; }
    /// Should resilience count for nothing?
    void SetExcludeResilience(bool exclude) { exclude_resilience_ = exclude; }

    /// Read access for diagnostics (e.g. the `calc` chat command)
    StatsCollector const* GetCollector() const { return collector_.get(); }
    /// How much each stat counts.
    float const* GetStatWeights() const { return stats_weights_; }

private:
    /// Finds out how much each stat counts for this player.
    void GenerateWeights(Player* player);
    /// How much each stat counts for its class and talents.
    void GenerateBasicWeights(Player* player);
    /// Changes for some talents and for fights against players.
    void GenerateAdditionalWeights(Player* player);

    /// Adds the numbers of an "of the ...".
    void CalculateRandomProperty(int32 randomPropertyId, uint32 itemId);
    /// Makes an item better that belongs to a set which the player has begun.
    void CalculateItemSetMod(Player* player, ItemTemplate const* proto);
    /// Adds the bonus that the set gives with this item.
    void CollectItemSetBonus(Player* player, ItemTemplate const* proto, int32 slot,
                             std::array<float, STATS_TYPE_MAX>& setBonusStats);
    /// Makes an item better for each socket.
    void CalculateSocketBonus(Player* player, ItemTemplate const* proto);

    /// Makes an item better or worse by its kind: a shield, a weapon with two hands, a slow one.
    void CalculateItemTypePenalty(ItemTemplate const* proto);
    /// Does this one cast spells and wear a shield?
    bool IsCasterWithShield() const;
    /// How much better a weapon is with the best speed or kind for these talents.
    float ApplyPreferredSpecWeapons(ItemTemplate const* proto, int32 slot);

    /// Takes away what goes above a limit, such as hit.
    void ApplyOverflowPenalty(Player* player);
    /// Changes when the player has much of something already.
    void ApplyWeightFinetune(Player* player);
    /// Adds the bonus of its race for this kind of weapon.
    void ApplyRacialWeaponBonus(ItemTemplate const* proto);

private:
    Player* player_;
    CollectorType type_;
    CollectorType hitOverflowType_;
    std::unique_ptr<StatsCollector> collector_;
    uint8 cls;
    uint8 lvl;
    int tab;
    bool healSpec_;
    bool casterSpec_;
    bool enable_overflow_penalty_;
    bool enable_item_set_bonus_;

    float weight_;
    float stats_weights_[STATS_TYPE_MAX];
    bool pvpSpec_ = false;
    bool exclude_resilience_ = false;
};

#endif
