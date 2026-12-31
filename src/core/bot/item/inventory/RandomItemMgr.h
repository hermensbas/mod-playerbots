/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANDOMITEMMGR_H
#define PLAYERBOTS_RANDOMITEMMGR_H

#include "AiFactory.h"
#include "ItemTemplate.h"
#include "Player.h"
#include <array>
#include <atomic>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class ChatHandler;

struct ItemTemplate;

typedef std::vector<uint32> RandomItemList;

typedef std::unordered_map<InventoryType, RandomItemList> EquipByInventoryType;
typedef std::unordered_map<uint32, EquipByInventoryType> BotEquipCacheNew;

/// Lists of gear, food, potions and ammunition for each level.
class RandomItemMgr
{
public:
    /// The only one, for the whole server.
    static RandomItemMgr& instance()
    {
        static RandomItemMgr instance;

        return instance;
    }

public:
    /// Builds the lists. Only once.
    void Init();
    /// How often items drop. Takes a few seconds the first time, so only for those who use it.
    void InitRarity();

    /// The command `rnditem` of the console.
    [[nodiscard]] static bool HandleConsoleCommand(ChatHandler* handler, char const* args);

    /// False for a reward that only the other side gets. Items without a quest count for everybody.
    bool IsQuestRewardFor(uint32 itemId, uint32 raceMask) const;
    /// The gear for this level and slot.
    [[nodiscard]] RandomItemList const& GetEquipmentNew(uint32 level, InventoryType invType) const;
    /// The best ammunition for this level and kind, or 0.
    [[nodiscard]] uint32 GetAmmo(uint32 level, uint32 subClass) const;
    /// A potion for this level with this effect, or 0.
    [[nodiscard]] uint32 GetRandomPotion(uint32 level, uint32 effect) const;
    /// How likely it is that somebody has this item. 0 = unknown.
    [[nodiscard]] float GetItemRarity(uint32 itemId) const;
    /// What an "of the ..." of this item can be.
    [[nodiscard]] std::vector<uint32> const& GetEnchantmentPool(uint32 entry) const;

    /// Can this class wear the armor at this level, and are its stats of any use to it?
    [[nodiscard]] bool CanEquipArmor(ItemTemplate const* proto, uint8 clazz, uint32 level) const;
    /// Can this class ever use this weapon?
    [[nodiscard]] bool CanEquipWeapon(ItemTemplate const* proto, uint8 clazz) const;

    /// Is this an item for tests or old times, which nobody can get?
    [[nodiscard]] static bool IsInternalItem(ItemTemplate const* proto);
    /// Is this a real item that a bot may get?
    [[nodiscard]] static bool IsValidItem(ItemTemplate const* proto);
    /// Does this profession use the item up?
    [[nodiscard]] static bool IsUsedBySkill(ItemTemplate const* proto, uint32 skillId);

private:
    /// Finds out which class can learn which weapons.
    void InitWeaponProficiency();
    /// Notes which kind of gear goes into which slots.
    void InitViableSlots();

    /// Reads from the database how often items drop.
    /// @return false when nothing is there yet
    [[nodiscard]] bool LoadCacheRarity();
    /// Reads which "of the ..." belong to which item.
    void LoadEnchantmentPool();

    /// Builds the lists of gear for each level and slot.
    void BuildCacheEquipNew();
    /// Builds the lists of ammunition for each level.
    void BuildCacheAmmo();
    /// Builds the lists of potions for each level.
    void BuildCachePotion();
    /// Finds out how often items drop, and saves that in the database.
    void BuildCacheRarity();

    /// Counts a stat for spells, for weapons or for a tank.
    static void AddItemStats(uint32 mod, uint8& sp, uint8& ap, uint8& tank);
    /// Are these stats of any use to this class?
    [[nodiscard]] static bool CanUseItemStats(uint8 clazz, uint8 sp, uint8 ap, uint8 tank);
    /// Is the level of this item right for a bot of this level?
    [[nodiscard]] bool CanEquipItem(ItemTemplate const* proto, uint32 level) const;
    /// The slots for this kind of gear, or nullptr.
    [[nodiscard]] std::vector<EquipmentSlots> const* GetViableSlots(InventoryType invType) const;
    /// The level, but not above the highest one for bots.
    [[nodiscard]] uint32 NormalizeLevel(uint32 level) const;

private:
    /// Notes the weapons of the classes and the slots.
    RandomItemMgr();
    /// Nothing to clean up.
    ~RandomItemMgr();

    /// It cannot be copied.
    RandomItemMgr(RandomItemMgr const&) = delete;
    /// It cannot be assigned.
    RandomItemMgr& operator=(RandomItemMgr const&) = delete;

    /// It cannot be moved.
    RandomItemMgr(RandomItemMgr&&) = delete;
    /// It cannot be moved.
    RandomItemMgr& operator=(RandomItemMgr&&) = delete;

    std::atomic<bool> m_initialized{false};
    std::array<uint32, MAX_CLASSES> m_weaponProficiency = {};

    BotEquipCacheNew equipCacheNew;
    // The races that can do a quest with this reward.
    std::unordered_map<uint32, uint32> questItemRaces;

    std::unordered_map<InventoryType, std::vector<EquipmentSlots>> viableSlots;
    std::unordered_map<uint32, std::unordered_map<uint32, RandomItemList>> ammoCache;
    std::unordered_map<uint32, std::unordered_map<uint32, RandomItemList>> potionCache;
    std::unordered_map<uint32, float> rarityCache;

    // enchPoolCache[item_enchantment_template.entry] -> list of enchantment ids
    std::unordered_map<uint32, std::vector<uint32>> enchPoolCache;
};

#define sRandomItemMgr RandomItemMgr::instance()

#endif
