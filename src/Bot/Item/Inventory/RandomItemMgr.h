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
    static RandomItemMgr& instance()
    {
        static RandomItemMgr instance;

        return instance;
    }

public:
    void Init();
    // How often items drop. Takes a few seconds the first time, so only for those who use it.
    void InitRarity();

    [[nodiscard]] static bool HandleConsoleCommand(ChatHandler* handler, char const* args);

    // False for a reward that only the other side gets. Items without a quest count for everybody.
    bool IsQuestRewardFor(uint32 itemId, uint32 raceMask) const;
    [[nodiscard]] RandomItemList const& GetEquipmentNew(uint32 level, InventoryType invType) const;
    [[nodiscard]] uint32 GetAmmo(uint32 level, uint32 subClass) const;
    [[nodiscard]] uint32 GetRandomPotion(uint32 level, uint32 effect) const;
    [[nodiscard]] float GetItemRarity(uint32 itemId) const;
    [[nodiscard]] std::vector<uint32> const& GetEnchantmentPool(uint32 entry) const;

    [[nodiscard]] bool CanEquipArmor(ItemTemplate const* proto, uint8 clazz, uint32 level) const;
    [[nodiscard]] bool CanEquipWeapon(ItemTemplate const* proto, uint8 clazz) const;

    [[nodiscard]] static bool IsInternalItem(ItemTemplate const* proto);
    [[nodiscard]] static bool IsValidItem(ItemTemplate const* proto);
    [[nodiscard]] static bool IsUsedBySkill(ItemTemplate const* proto, uint32 skillId);

private:
    void InitWeaponProficiency();
    void InitViableSlots();

    [[nodiscard]] bool LoadCacheRarity();
    void LoadEnchantmentPool();

    void BuildCacheEquipNew();
    void BuildCacheAmmo();
    void BuildCachePotion();
    void BuildCacheRarity();

    static void AddItemStats(uint32 mod, uint8& sp, uint8& ap, uint8& tank);
    [[nodiscard]] static bool CanUseItemStats(uint8 clazz, uint8 sp, uint8 ap, uint8 tank);
    [[nodiscard]] bool CanEquipItem(ItemTemplate const* proto, uint32 level) const;
    [[nodiscard]] std::vector<EquipmentSlots> const* GetViableSlots(InventoryType invType) const;
    [[nodiscard]] uint32 NormalizeLevel(uint32 level) const;

private:
    RandomItemMgr();
    ~RandomItemMgr();

    RandomItemMgr(RandomItemMgr const&) = delete;
    RandomItemMgr& operator=(RandomItemMgr const&) = delete;

    RandomItemMgr(RandomItemMgr&&) = delete;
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
