/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RandomItemMgr.h"
#include "DatabaseEnv.h"
#include "PlayerbotsDatabase.h"
#include "DBCStores.h"
#include "ItemSourceMgr.h"
#include "ItemTemplate.h"
#include "Playerbots.h"

RandomItemMgr::RandomItemMgr()
{
    InitWeaponProficiency();
    InitViableSlots();
}

RandomItemMgr::~RandomItemMgr() = default;

void RandomItemMgr::Init()
{
    // Prevent double initialization when the reload command is executed.
    // Use exchange so only the first caller continues; others stop.
    // NOTE: If someone implements reload/rebuild hash, update all getters from
    //       returning by reference to returning by value. Also, replace all
    //       DEFAULT_MAX_LEVEL maxLevel with randomBotMaxLevel and clear caches
    //       before processing.
    if (m_initialized.exchange(true))
    {
        return;
    }

    BuildCacheEquipNew();
    BuildCacheAmmo();
    BuildCachePotion();
    LoadEnchantmentPool();
}

void RandomItemMgr::InitRarity()
{
    if (rarityCache.empty() && !LoadCacheRarity())
    {
        BuildCacheRarity();
    }
}

bool RandomItemMgr::HandleConsoleCommand(ChatHandler* /*handler*/, char const* args)
{
    if (!args || !*args)
    {
        LOG_ERROR("playerbots", "Usage: rnditem");
        return false;
    }

    return false;
}

RandomItemList const& RandomItemMgr::GetEquipmentNew(uint32 level, InventoryType invType) const
{
    static RandomItemList const empty;

    level = NormalizeLevel(level);

    auto const levelItr = equipCacheNew.find(level);
    if (levelItr == equipCacheNew.end())
    {
        return empty;
    }

    auto const typeItr = levelItr->second.find(invType);
    if (typeItr == levelItr->second.end())
    {
        return empty;
    }

    return typeItr->second;
}

bool RandomItemMgr::IsQuestRewardFor(uint32 itemId, uint32 raceMask) const
{
    auto const itr = questItemRaces.find(itemId);
    return itr == questItemRaces.end() || (itr->second & raceMask);
}

uint32 RandomItemMgr::GetAmmo(uint32 level, uint32 subClass) const
{
    level = NormalizeLevel(level);

    auto const levelItr = ammoCache.find(level);
    if (levelItr == ammoCache.end())
    {
        return 0;
    }

    auto const subItr = levelItr->second.find(subClass);
    if (subItr == levelItr->second.end() || subItr->second.empty())
    {
        return 0;
    }

    std::vector<uint32> const& ammo = subItr->second;
    if (!sPlayerbotAIConfig.LimitGearExpansion)
    {
        return ammo.front();
    }

    static constexpr uint32 EXPANSION_ITEM_ID_TBC = 23728;    // approx. first item in TBC content (patch 2.0)
    static constexpr uint32 EXPANSION_ITEM_ID_WOTLK = 35570;  // approx. first item in WotLK content (patch 3.0)
    uint32 const maxEntryId = level <= 60   ? EXPANSION_ITEM_ID_TBC
                              : level <= 70 ? EXPANSION_ITEM_ID_WOTLK
                                            : std::numeric_limits<uint32>::max();

    for (uint32 entry : ammo)
    {
        if (entry < maxEntryId)
        {
            return entry;
        }
    }

    return 0;
}

uint32 RandomItemMgr::GetRandomPotion(uint32 level, uint32 effect) const
{
    level = NormalizeLevel(level);

    auto const levelItr = potionCache.find(level);
    if (levelItr == potionCache.end())
    {
        return 0;
    }

    auto const effectItr = levelItr->second.find(effect);
    if (effectItr == levelItr->second.end() || effectItr->second.empty())
    {
        return 0;
    }

    return Acore::Containers::SelectRandomContainerElement(effectItr->second);
}

float RandomItemMgr::GetItemRarity(uint32 itemId) const
{
    auto const itr = rarityCache.find(itemId);
    return itr != rarityCache.end() ? itr->second : 0.0f;
}

std::vector<uint32> const& RandomItemMgr::GetEnchantmentPool(uint32 entry) const
{
    static std::vector<uint32> const empty;
    auto it = enchPoolCache.find(entry);
    if (it == enchPoolCache.end())
    {
        return empty;
    }
    return it->second;
}

bool RandomItemMgr::CanEquipArmor(ItemTemplate const* proto, uint8 clazz, uint32 level) const
{
    // skip null proto or invalid class
    if (!proto || clazz >= MAX_CLASSES)
    {
        return false;
    }

    // skip non-armor and out-of-range armor subclasses
    if (proto->Class != ITEM_CLASS_ARMOR || proto->SubClass >= MAX_ITEM_SUBCLASS_ARMOR)
    {
        return false;
    }

    // skip items with no viable equip slot
    if (!GetViableSlots(static_cast<InventoryType>(proto->InventoryType)))
    {
        return false;
    }

    // skip additional checks for tabards - always equippable
    if (proto->InventoryType == INVTYPE_TABARD)
    {
        return true;
    }

    if ((clazz == CLASS_WARRIOR || clazz == CLASS_PALADIN || clazz == CLASS_SHAMAN) &&
        proto->SubClass == ITEM_SUBCLASS_ARMOR_SHIELD)
    {
        return true;
    }

    uint32 const requiredSubClass = [&]() -> uint32
    {
        if (clazz == CLASS_WARRIOR || clazz == CLASS_PALADIN)
        {
            return level >= 40 ? ITEM_SUBCLASS_ARMOR_PLATE : ITEM_SUBCLASS_ARMOR_MAIL;
        }
        if (clazz == CLASS_HUNTER || clazz == CLASS_SHAMAN)
        {
            return level >= 40 ? ITEM_SUBCLASS_ARMOR_MAIL : ITEM_SUBCLASS_ARMOR_LEATHER;
        }
        if (clazz == CLASS_DRUID || clazz == CLASS_ROGUE)
        {
            return ITEM_SUBCLASS_ARMOR_LEATHER;
        }
        return ITEM_SUBCLASS_ARMOR_CLOTH;  // mage/warlock/priest
    }();

    // skip armor of wrong subclass (cloaks are exempt)
    if (proto->InventoryType != INVTYPE_CLOAK && proto->SubClass != requiredSubClass)
    {
        return false;
    }

    // skip stats calculation for poor/normal quality items (grey/white)
    if (proto->Quality < ITEM_QUALITY_UNCOMMON)
    {
        return true;
    }

    uint8 sp = 0;
    uint8 ap = 0;
    uint8 tank = 0;

    for (uint8 j = 0; j < MAX_ITEM_PROTO_STATS; ++j)
    {
        // skip items with no stats value
        if (!proto->ItemStat[j].ItemStatValue)
        {
            continue;
        }

        AddItemStats(proto->ItemStat[j].ItemStatType, sp, ap, tank);
    }

    return CanUseItemStats(clazz, sp, ap, tank);
}

bool RandomItemMgr::CanEquipWeapon(ItemTemplate const* proto, uint8 clazz) const
{
    // skip null proto or invalid class
    if (!proto || clazz >= MAX_CLASSES)
    {
        return false;
    }

    // skip non-weapon and out-of-range weapon subclasses
    if (proto->Class != ITEM_CLASS_WEAPON || proto->SubClass >= MAX_ITEM_SUBCLASS_WEAPON)
    {
        return false;
    }

    // skip items with no viable equip slot
    if (!GetViableSlots(static_cast<InventoryType>(proto->InventoryType)))
    {
        return false;
    }

    // skip weapons the class has no proficiency for
    return (m_weaponProficiency[clazz] & (1u << proto->SubClass)) != 0;
}

// From the list of cmangos: green and blue items that have no source in the database of AzerothCore either, such as
// "Savage Gladiator's Endgame" and "Mail Melee Leatherworking Chest". Sorted.
static constexpr uint32 ITEMS_WITHOUT_SOURCE[] = {
    913,   2016,  2273,  2664,  5748,  5968,  7187,  12258, 12469, 12615, 12616, 12617, 12904, 18023, 18303, 18304,
    18316, 18341, 18342, 18355, 20353, 25145, 25159, 25173, 25285, 25667, 29210, 33197, 33350, 34138, 34139, 36454,
    36561, 37174, 37175, 37176, 37244, 37245, 37649, 37697, 37698, 37699, 38387, 38388, 38389, 38390, 38442, 38443,
    38444, 38445, 38468, 38572, 39707, 39708, 39709, 39710, 39711, 40832, 40839, 42206, 42212, 42213, 42214, 42215,
    42216, 42217, 42218, 42219, 42220, 42221, 42222, 42223, 42224, 42294, 42295, 42296, 42297, 42343, 42344, 42382,
    42388, 42444, 42445, 42446, 42447, 42448, 42511, 42517, 42523, 42529, 42535, 42556, 42557, 42568, 42574, 42575,
    42576, 42593, 42594, 42595, 42611, 42612, 42618, 43475, 43476, 44191, 44416, 45629, 46331};

bool RandomItemMgr::IsInternalItem(ItemTemplate const* proto)
{
    if (!proto)
    {
        return false;
    }

    if (proto->HasFlag(ITEM_FLAG_DEPRECATED) || std::ranges::binary_search(ITEMS_WITHOUT_SOURCE, proto->ItemId))
    {
        return true;
    }

    char const* name = proto->Name1.c_str();
    return strstr(name, "NPC ") ||         // 4859
           strstr(name, "Monster ") ||     // 574
           strstr(name, "Test") ||         // 427 -- "(Test)", "Test ", " Test"
           strstr(name, "Deprecated ") ||  // 399
           strstr(name, "[PH]") ||         // 138
           strstr(name, "TEST") ||         // 108 -- "(TEST)", "TEST ", " TEST", "(JEFFTEST)"
           strstr(name, "Unused ") ||      // 19
           strstr(name, "zzOLD") ||        // 11
           strstr(name, "(test)") ||       // 8
           strstr(name, "(OLD)") ||        // 7
           strstr(name, "QR") ||           // 5
           strstr(name, "2200 ");          // 4
}

bool RandomItemMgr::IsValidItem(ItemTemplate const* proto)
{
    if (!proto)
    {
        return false;
    }

    // check items with no item level
    if (proto->ItemLevel == 0)
    {
        return false;
    }

    // check temporary/expiring items
    if (proto->Duration)
    {
        return false;
    }

    // check area-, or map-restricted items
    if (proto->Area || proto->Map)
    {
        return false;
    }

    // check city-rank-, or pvp-rank-restricted items
    if (proto->RequiredCityRank || proto->RequiredHonorRank)
    {
        return false;
    }

    // check class-restricted items
    if ((proto->AllowableClass & CLASSMASK_ALL_PLAYABLE) == 0)
    {
        return false;
    }

    constexpr uint32 RACEMASK_ALL_PLAYABLE =
        (1 << (RACE_HUMAN - 1)) | (1 << (RACE_ORC - 1)) | (1 << (RACE_DWARF - 1)) | (1 << (RACE_NIGHTELF - 1)) |
        (1 << (RACE_UNDEAD_PLAYER - 1)) | (1 << (RACE_TAUREN - 1)) | (1 << (RACE_GNOME - 1)) | (1 << (RACE_TROLL - 1)) |
        (1 << (RACE_BLOODELF - 1)) | (1 << (RACE_DRAENEI - 1));

    // check race-restricted items
    if ((proto->AllowableRace & RACEMASK_ALL_PLAYABLE) == 0)
    {
        return false;
    }

    // check test/internal items
    if (IsInternalItem(proto))
    {
        return false;
    }

    // skip items flagged as unobtainable
    if (sPlayerbotAIConfig.UnobtainableItems.contains(proto->ItemId))
    {
        return false;
    }

    return true;
}

/// cmangos ItemUsageValue::PopulateProfessionReagentIds: the materials of a profession, and here also what it makes.
/// The list is made at the first question and never changes after that: bots of all maps read it.
static std::unordered_map<uint32, std::unordered_set<uint32>> const& GetItemsOfProfessions()
{
    static std::unordered_map<uint32, std::unordered_set<uint32>> const itemsOfProfessions = []
    {
        std::unordered_map<uint32, std::unordered_set<uint32>> result;
        for (SkillLineAbilityEntry const* ability : sSkillLineAbilityStore)
        {
            SpellInfo const* spellInfo =
                IsProfessionSkill(ability->SkillLine) ? sSpellMgr->GetSpellInfo(ability->Spell) : nullptr;
            if (!spellInfo)
            {
                continue;
            }

            std::unordered_set<uint32>& items = result[ability->SkillLine];
            for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
            {
                if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i])
                {
                    items.insert(spellInfo->Reagent[i]);
                }
            }

            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                if (ItemSourceMgr::MakesItem(effect))
                {
                    items.insert(effect.ItemType);
                }
            }
        }

        return result;
    }();

    return itemsOfProfessions;
}

bool RandomItemMgr::IsUsedBySkill(ItemTemplate const* proto, uint32 skillId)
{
    if (!proto || (proto->Class != ITEM_CLASS_TRADE_GOODS && proto->Class != ITEM_CLASS_MISC &&
                   proto->Class != ITEM_CLASS_REAGENT && proto->Class != ITEM_CLASS_GEM))
    {
        return false;
    }

    auto const items = GetItemsOfProfessions().find(skillId);
    return items != GetItemsOfProfessions().end() && items->second.contains(proto->ItemId);
}

/// The skill for this kind of weapon.
static uint32 GetWeaponSkillId(uint32 subClass)
{
    switch (subClass)
    {
        case ITEM_SUBCLASS_WEAPON_AXE:
            return SKILL_AXES;
        case ITEM_SUBCLASS_WEAPON_AXE2:
            return SKILL_2H_AXES;
        case ITEM_SUBCLASS_WEAPON_BOW:
            return SKILL_BOWS;
        case ITEM_SUBCLASS_WEAPON_GUN:
            return SKILL_GUNS;
        case ITEM_SUBCLASS_WEAPON_MACE:
            return SKILL_MACES;
        case ITEM_SUBCLASS_WEAPON_MACE2:
            return SKILL_2H_MACES;
        case ITEM_SUBCLASS_WEAPON_POLEARM:
            return SKILL_POLEARMS;
        case ITEM_SUBCLASS_WEAPON_SWORD:
            return SKILL_SWORDS;
        case ITEM_SUBCLASS_WEAPON_SWORD2:
            return SKILL_2H_SWORDS;
        case ITEM_SUBCLASS_WEAPON_STAFF:
            return SKILL_STAVES;
        case ITEM_SUBCLASS_WEAPON_FIST:
            return SKILL_FIST_WEAPONS;
        case ITEM_SUBCLASS_WEAPON_DAGGER:
            return SKILL_DAGGERS;
        case ITEM_SUBCLASS_WEAPON_THROWN:
            return SKILL_THROWN;
        case ITEM_SUBCLASS_WEAPON_CROSSBOW:
            return SKILL_CROSSBOWS;
        case ITEM_SUBCLASS_WEAPON_WAND:
            return SKILL_WANDS;
        default:
            return SKILL_NONE;
    }
}

void RandomItemMgr::InitWeaponProficiency()
{
    m_weaponProficiency.fill(0);

    for (uint32 subClass = 0; subClass < MAX_ITEM_SUBCLASS_WEAPON; ++subClass)
    {
        uint32 const skillId = GetWeaponSkillId(subClass);
        if (!skillId)
        {
            continue;  // ITEM_SUBCLASS_WEAPON_SPEAR, FISHING_POLE, OBSOLETE, etc.
        }

        for (uint8 cls = CLASS_WARRIOR; cls < MAX_CLASSES; ++cls)
        {
            if (!((1u << (cls - 1)) & CLASSMASK_ALL_PLAYABLE))
            {
                continue;
            }

            // Weapon proficiencies in WotLK are class-based, not race-based, so
            // using RACE_HUMAN here is acceptable as a placeholder. Otherwise,
            // method GetSkillRaceClassInfo should be splitted into two separate
            // methods for race and class.
            if (GetSkillRaceClassInfo(skillId, RACE_HUMAN, cls))
            {
                m_weaponProficiency[cls] |= (1u << subClass);
            }
        }
    }
}

void RandomItemMgr::InitViableSlots()
{
    auto addEquipmentSlot = [&](InventoryType invType, EquipmentSlots slot) { viableSlots[invType].push_back(slot); };

    addEquipmentSlot(INVTYPE_HEAD, EQUIPMENT_SLOT_HEAD);
    addEquipmentSlot(INVTYPE_NECK, EQUIPMENT_SLOT_NECK);
    addEquipmentSlot(INVTYPE_SHOULDERS, EQUIPMENT_SLOT_SHOULDERS);
    addEquipmentSlot(INVTYPE_BODY, EQUIPMENT_SLOT_BODY);
    addEquipmentSlot(INVTYPE_CHEST, EQUIPMENT_SLOT_CHEST);
    addEquipmentSlot(INVTYPE_ROBE, EQUIPMENT_SLOT_CHEST);
    addEquipmentSlot(INVTYPE_WAIST, EQUIPMENT_SLOT_WAIST);
    addEquipmentSlot(INVTYPE_LEGS, EQUIPMENT_SLOT_LEGS);
    addEquipmentSlot(INVTYPE_FEET, EQUIPMENT_SLOT_FEET);
    addEquipmentSlot(INVTYPE_WRISTS, EQUIPMENT_SLOT_WRISTS);
    addEquipmentSlot(INVTYPE_HANDS, EQUIPMENT_SLOT_HANDS);
    addEquipmentSlot(INVTYPE_FINGER, EQUIPMENT_SLOT_FINGER1);
    addEquipmentSlot(INVTYPE_FINGER, EQUIPMENT_SLOT_FINGER2);
    addEquipmentSlot(INVTYPE_TRINKET, EQUIPMENT_SLOT_TRINKET1);
    addEquipmentSlot(INVTYPE_TRINKET, EQUIPMENT_SLOT_TRINKET2);

    addEquipmentSlot(INVTYPE_WEAPON, EQUIPMENT_SLOT_MAINHAND);
    addEquipmentSlot(INVTYPE_2HWEAPON, EQUIPMENT_SLOT_MAINHAND);
    addEquipmentSlot(INVTYPE_WEAPONMAINHAND, EQUIPMENT_SLOT_MAINHAND);

    addEquipmentSlot(INVTYPE_WEAPON, EQUIPMENT_SLOT_OFFHAND);
    addEquipmentSlot(INVTYPE_WEAPONOFFHAND, EQUIPMENT_SLOT_OFFHAND);
    addEquipmentSlot(INVTYPE_SHIELD, EQUIPMENT_SLOT_OFFHAND);
    addEquipmentSlot(INVTYPE_HOLDABLE, EQUIPMENT_SLOT_OFFHAND);

    addEquipmentSlot(INVTYPE_RANGED, EQUIPMENT_SLOT_RANGED);
    addEquipmentSlot(INVTYPE_THROWN, EQUIPMENT_SLOT_RANGED);
    addEquipmentSlot(INVTYPE_RANGEDRIGHT, EQUIPMENT_SLOT_RANGED);
    addEquipmentSlot(INVTYPE_RELIC, EQUIPMENT_SLOT_RANGED);

    addEquipmentSlot(INVTYPE_TABARD, EQUIPMENT_SLOT_TABARD);
    addEquipmentSlot(INVTYPE_CLOAK, EQUIPMENT_SLOT_BACK);
}

bool RandomItemMgr::LoadCacheRarity()
{
    uint32 const oldMSTime = getMSTime();

    LOG_INFO("server.loading", "Loading items rarity cache...");

    PreparedQueryResult result =
        PlayerbotsDatabase.Query(PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_RARITY_CACHE));

    if (!result)
    {
        LOG_WARN("server.loading", ">> Loaded 0 rarity items. DB table `playerbots_rarity_cache` is empty!");
        LOG_INFO("server.loading", " ");
        return false;
    }

    do
    {
        Field* fields = result->Fetch();
        uint32 itemId = fields[0].Get<uint32>();
        float rarity = fields[1].Get<float>();

        rarityCache[itemId] = rarity;
    } while (result->NextRow());

    LOG_INFO("server.loading", ">> Loaded {} items rarity records in {} ms", rarityCache.size(),
             GetMSTimeDiffToNow(oldMSTime));
    LOG_INFO("server.loading", " ");

    return true;
}

void RandomItemMgr::LoadEnchantmentPool()
{
    enchPoolCache.clear();

    QueryResult result = WorldDatabase.Query("SELECT entry, ench FROM item_enchantment_template");
    if (!result)
    {
        LOG_WARN("playerbots", "item_enchantment_template empty; bot autogear cannot evaluate random suffixes");
        return;
    }

    uint32 count = 0;
    do
    {
        Field* fields = result->Fetch();
        uint32 entry = fields[0].Get<uint32>();
        uint32 ench = fields[1].Get<uint32>();
        enchPoolCache[entry].push_back(ench);
        ++count;
    } while (result->NextRow());

    LOG_INFO("playerbots", "Loaded {} item enchantment pool rows for bot autogear", count);
}

void RandomItemMgr::BuildCacheEquipNew()
{
    uint32 const oldMSTime = getMSTime();

    LOG_INFO("server.loading", "Building equipment cache (new) for {} levels...", DEFAULT_MAX_LEVEL);

    std::unordered_set<uint32> questItemIds;
    uint32 count = 0;

    auto processQuestItem = [&](uint32 itemId, int32 itemQuestLevel, uint32 races)
    {
        // Quests of both sides can give the same item.
        uint32& allRaces = questItemRaces[itemId];
        allRaces |= races ? races : std::numeric_limits<uint32>::max();
        // skip empty or already-processed item ids
        if (!itemId || questItemIds.contains(itemId))
        {
            return;
        }

        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
        {
            return;
        }

        // skip non-equipment classes
        if (proto->Class != ITEM_CLASS_WEAPON && proto->Class != ITEM_CLASS_ARMOR)
        {
            return;
        }

        // skip legendary, artifact and heirloom quality
        if (proto->Quality > ITEM_QUALITY_EPIC)
        {
            return;
        }

        // skip items that fail basic validatoin (level, duration, flags, etc.)
        if (!IsValidItem(proto))
        {
            return;
        }

        // skip items with no viable equip slot
        InventoryType invType = static_cast<InventoryType>(proto->InventoryType);
        if (!GetViableSlots(invType))
        {
            return;
        }

        uint32 const requiredLevel =
            static_cast<uint32>(std::max(0, std::max(static_cast<int32>(proto->RequiredLevel), itemQuestLevel)));

        equipCacheNew[requiredLevel][invType].push_back(itemId);
        questItemIds.insert(itemId);
        ++count;
    };

    for (auto const& [_, quest] : sObjectMgr->GetQuestTemplates())
    {
        // skip repeatable quests
        if (quest->IsRepeatable())
        {
            continue;
        }

        // skip quests with invalid or out-of-range level
        int32 const questLevel = quest->GetQuestLevel();
        if (questLevel <= 0 || static_cast<uint32>(questLevel) > DEFAULT_MAX_LEVEL)
        {
            continue;
        }

        // skip class-restricted quests
        if (quest->GetRequiredClasses())
        {
            continue;
        }

        for (uint32 i = 0; i < quest->GetRewItemsCount(); ++i)
        {
            processQuestItem(quest->RewardItemId[i], questLevel, quest->GetAllowableRaces());
        }

        for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            processQuestItem(quest->RewardChoiceItemId[i], questLevel, quest->GetAllowableRaces());
        }
    }

    ItemTemplateContainer const* itemTemplates = sObjectMgr->GetItemTemplateStore();
    for (auto const& itr : *itemTemplates)
    {
        ItemTemplate const* proto = &itr.second;

        // skip non-equipment classes
        if (proto->Class != ITEM_CLASS_WEAPON && proto->Class != ITEM_CLASS_ARMOR)
        {
            continue;
        }

        // skip legendary, artifact and heirloom quality
        if (proto->Quality > ITEM_QUALITY_EPIC)
        {
            continue;
        }

        // skip items already added from quests
        if (questItemIds.contains(proto->ItemId))
        {
            continue;
        }

        // skip items that fail basic validatoin (level, duration, flags, etc.)
        if (!IsValidItem(proto))
        {
            continue;
        }

        // skip items with no viable equip slot
        InventoryType invType = static_cast<InventoryType>(proto->InventoryType);
        if (!GetViableSlots(invType))
        {
            continue;
        }

        equipCacheNew[proto->RequiredLevel][invType].push_back(proto->ItemId);
        ++count;
    }

    LOG_INFO("server.loading", ">> Cached total {} equipment entries in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
    LOG_INFO("server.loading", " ");
}

void RandomItemMgr::BuildCacheAmmo()
{
    uint32 const oldMSTime = getMSTime();

    LOG_INFO("server.loading", "Building ammo cache for {} levels...", DEFAULT_MAX_LEVEL);

    struct AmmoEntry
    {
        uint32 entry;
        uint32 subClass;
        uint32 itemLevel;
        uint32 requiredLevel;
        uint32 stackable;
    };

    std::vector<AmmoEntry> ammoItems;

    ItemTemplateContainer const* itemTemplates = sObjectMgr->GetItemTemplateStore();
    for (auto const& itr : *itemTemplates)
    {
        ItemTemplate const* proto = &itr.second;

        // skip non-projectile items
        if (proto->Class != ITEM_CLASS_PROJECTILE)
        {
            continue;
        }

        // skip non-arrow and non-bullet subclasses
        if (proto->SubClass != ITEM_SUBCLASS_ARROW && proto->SubClass != ITEM_SUBCLASS_BULLET)
        {
            continue;
        }

        // skip items that fail basic validatoin (level, duration, flags, etc.)
        if (!IsValidItem(proto))
        {
            continue;
        }

        // skip items with no required level
        // NOTE: This filters only three items: 3464 (Feathered Arrow), 3465
        //       (Exploding Shot), and 4960 (Flash Pellet). In theory we could
        //       set RequiredLevel = ItemLevel and use that instead.
        if (proto->RequiredLevel == 0)
        {
            continue;
        }

        // skip items with no damage value
        if (proto->Damage[0].DamageMin == 0.0f)
        {
            continue;
        }

        ammoItems.push_back(
            {itr.first, proto->SubClass, proto->ItemLevel, proto->RequiredLevel, proto->GetMaxStackSize()});
    }

    // we want higher stack sizes first, then higher item levels, to ensure bots
    // use the best available ammo for their current level
    std::sort(ammoItems.begin(), ammoItems.end(),
              [](AmmoEntry const& a, AmmoEntry const& b)
              {
                  if (a.stackable != b.stackable)
                  {
                      return a.stackable > b.stackable;
                  }
                  return a.itemLevel > b.itemLevel;
              });

    uint32 count = 0;
    for (uint32 level = 1; level <= DEFAULT_MAX_LEVEL; ++level)
    {
        for (AmmoEntry const& ammo : ammoItems)
        {
            // skip ammo above bot's current level
            if (ammo.requiredLevel > level)
            {
                continue;
            }

            ammoCache[level][ammo.subClass].push_back(ammo.entry);
            ++count;
        }
    }

    LOG_INFO("server.loading", ">> Cached total {} ammo entries in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
    LOG_INFO("server.loading", " ");
}

void RandomItemMgr::BuildCachePotion()
{
    uint32 const oldMSTime = getMSTime();

    LOG_INFO("server.loading", "Building potion cache for {} levels...", DEFAULT_MAX_LEVEL);

    constexpr uint32 MAX_POTION_LEVEL_DELTA = 13;

    uint32 count = 0;
    ItemTemplateContainer const* itemTemplates = sObjectMgr->GetItemTemplateStore();
    for (auto const& itr : *itemTemplates)
    {
        ItemTemplate const* proto = &itr.second;

        // skip non-consumable items
        if (proto->Class != ITEM_CLASS_CONSUMABLE)
        {
            continue;
        }

        // skip non-potion and non-flask subclasses
        if (proto->SubClass != ITEM_SUBCLASS_POTION && proto->SubClass != ITEM_SUBCLASS_FLASK)
        {
            continue;
        }

        // skip bound items
        if (proto->Bonding != NO_BIND)
        {
            continue;
        }

        // skip items that fail basic validatoin (level, duration, flags, etc.)
        if (!IsValidItem(proto))
        {
            continue;
        }

        // skip items requiring a profession skill
        if (proto->RequiredSkill)
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(proto->Spells[0].SpellId);
        if (!spellInfo)
        {
            continue;
        }

        // skip potions whose primary effect is not heal or energize
        if (spellInfo->Effects[EFFECT_0].Effect != SPELL_EFFECT_HEAL &&
            spellInfo->Effects[EFFECT_0].Effect != SPELL_EFFECT_ENERGIZE)
        {
            continue;
        }

        if (spellInfo->Effects[EFFECT_0].Effect == SPELL_EFFECT_ENERGIZE &&
            spellInfo->Effects[EFFECT_0].MiscValue != POWER_MANA)
        {
            continue;
        }

        // do not accept potions/flasks with more than one spell effects, only
        // first one effect (EFFECT_0) should be set and eq. heal/energize
        bool hasOtherEffects = false;
        for (uint8 i = EFFECT_1; i < MAX_SPELL_EFFECTS; ++i)
        {
            if (spellInfo->Effects[i].Effect != 0)
            {
                hasOtherEffects = true;
                break;
            }
        }

        // skip potions with secondary spell effects
        if (hasOtherEffects)
        {
            continue;
        }

        uint32 requiredLevel = proto->RequiredLevel;
        uint32 effect = spellInfo->Effects[EFFECT_0].Effect;
        for (uint32 level = std::max(1u, requiredLevel); level <= DEFAULT_MAX_LEVEL; ++level)
        {
            // skip levels outside the potion relevance window
            if (level > MAX_POTION_LEVEL_DELTA && level - requiredLevel > MAX_POTION_LEVEL_DELTA)
            {
                break;
            }

            potionCache[level][effect].push_back(itr.first);
            ++count;
        }
    }

    LOG_INFO("server.loading", ">> Cached total {} potion entries in {} ms", count, GetMSTimeDiffToNow(oldMSTime));
    LOG_INFO("server.loading", " ");
}

void RandomItemMgr::BuildCacheRarity()
{
    uint32 const oldMSTime = getMSTime();

    LOG_INFO("server.loading", "Building items rarity cache...");

    QueryResult result = WorldDatabase.Query(
        "SELECT item, MAX(q.chance) AS max_chance FROM ( "
        // <-- creature
        "SELECT lt.item, "
        "    AVG(CASE "
        "        WHEN lt.GroupId = 0 THEN lt.Chance "
        "        WHEN lt.Chance > 0  THEN lt.Chance "
        "        ELSE IFNULL(100 - lt.group_sum, 100) / NULLIF(lt.group_zero, 0) "
        "    END) AS chance "
        "FROM ( "
        "    SELECT *, "
        "        SUM(CASE WHEN Chance > 0 THEN Chance ELSE 0 END) OVER (PARTITION BY entry, GroupId) AS group_sum, "
        "        SUM(CASE WHEN Chance = 0 THEN 1 ELSE 0 END)      OVER (PARTITION BY entry, GroupId) AS group_zero "
        "    FROM creature_loot_template WHERE item != 0) lt "
        "JOIN creature_template ct ON ct.LootId = lt.entry "
        "JOIN creature c ON c.id = ct.entry "
        "GROUP BY lt.item "
        "UNION ALL "
        // <-- gameobject
        "SELECT lt.item, "
        "    AVG(CASE "
        "        WHEN lt.GroupId = 0 THEN lt.Chance "
        "        WHEN lt.Chance > 0  THEN lt.Chance "
        "        ELSE IFNULL(100 - lt.group_sum, 100) / NULLIF(lt.group_zero, 0) "
        "    END) AS chance "
        "FROM (SELECT *, "
        "        SUM(CASE WHEN Chance > 0 THEN Chance ELSE 0 END) OVER (PARTITION BY entry, GroupId) AS group_sum, "
        "        SUM(CASE WHEN Chance = 0 THEN 1 ELSE 0 END)      OVER (PARTITION BY entry, GroupId) AS group_zero "
        "    FROM gameobject_loot_template WHERE item != 0) lt "
        "JOIN gameobject_template ct ON ct.data1 = lt.entry "
        "JOIN gameobject c ON c.id = ct.entry "
        "GROUP BY lt.item "
        "UNION ALL "
        // <-- disenchant
        "SELECT lt.item, "
        "    AVG(CASE "
        "        WHEN lt.GroupId = 0 THEN lt.Chance "
        "        WHEN lt.Chance > 0  THEN lt.Chance "
        "        ELSE IFNULL(100 - lt.group_sum, 100) / NULLIF(lt.group_zero, 0) "
        "    END) AS chance "
        "FROM (SELECT *, "
        "        SUM(CASE WHEN Chance > 0 THEN Chance ELSE 0 END) OVER (PARTITION BY entry, GroupId) AS group_sum, "
        "        SUM(CASE WHEN Chance = 0 THEN 1 ELSE 0 END)      OVER (PARTITION BY entry, GroupId) AS group_zero "
        "    FROM disenchant_loot_template WHERE item != 0) lt "
        "JOIN item_template ct ON ct.DisenchantID = lt.entry "
        "GROUP BY lt.item "
        "UNION ALL "
        // <-- fishing
        "SELECT lt.item, "
        "    AVG(CASE "
        "        WHEN lt.GroupId = 0 THEN lt.Chance "
        "        WHEN lt.Chance > 0  THEN lt.Chance "
        "        ELSE IFNULL(100 - lt.group_sum, 100) / NULLIF(lt.group_zero, 0) "
        "    END) AS chance "
        "FROM (SELECT *, "
        "        SUM(CASE WHEN Chance > 0 THEN Chance ELSE 0 END) OVER (PARTITION BY entry, GroupId) AS group_sum, "
        "        SUM(CASE WHEN Chance = 0 THEN 1 ELSE 0 END)      OVER (PARTITION BY entry, GroupId) AS group_zero "
        "    FROM fishing_loot_template WHERE item != 0) lt "
        "GROUP BY lt.item "
        "UNION ALL "
        // <-- skinning
        "SELECT lt.item, "
        "    AVG(CASE "
        "        WHEN lt.GroupId = 0 THEN lt.Chance "
        "        WHEN lt.Chance > 0  THEN lt.Chance "
        "        ELSE IFNULL(100 - lt.group_sum, 100) * IFNULL(1.0 / NULLIF(lt.group_zero, 0), 1) "
        "    END) AS chance "
        "FROM (SELECT *, "
        "       SUM(CASE WHEN Chance > 0 THEN Chance ELSE 0 END) OVER (PARTITION BY entry, GroupId) AS group_sum, "
        "       SUM(CASE WHEN Chance = 0 THEN 1 ELSE 0 END)      OVER (PARTITION BY entry, GroupId) AS group_zero "
        "   FROM skinning_loot_template WHERE item != 0) lt "
        "JOIN creature_template ct ON ct.skinloot = lt.entry "
        "JOIN creature c ON c.id = ct.entry "
        "GROUP BY lt.item) q GROUP BY item HAVING max_chance > 0.01 ORDER BY item");

    if (!result)
    {
        LOG_WARN("server.loading", ">> Cached 0 rarity entries. SQL query result is empty!");
        LOG_INFO("server.loading", " ");
        return;
    }

    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();

    do
    {
        Field* fields = result->Fetch();
        uint32 itemId = fields[0].Get<uint32>();
        float rarity = fields[1].Get<float>();

        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
        if (!proto)
        {
            continue;
        }

        // skip poor, legendary, artifact and heirloom quality
        // NOTE: There are only 5 items with loot source and above Epic quality:
        //       Warglaive of Azzinoth (2), Bindings of the Windseeker (2), and
        //       Shadowfrost Shard. The last two are quest-related items.
        if (proto->Quality < ITEM_QUALITY_NORMAL || proto->Quality > ITEM_QUALITY_EPIC)
        {
            continue;
        }

        // skip items that fail basic validatoin (level, duration, flags, etc.)
        if (!IsValidItem(proto))
        {
            continue;
        }

        rarityCache[itemId] = rarity;

        PlayerbotsDatabasePreparedStatement* stmt =
            PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_RARITY_CACHE);
        stmt->SetData(0, itemId);
        stmt->SetData(1, rarity);
        trans->Append(stmt);
    } while (result->NextRow());

    PlayerbotsDatabase.CommitTransaction(trans);

    LOG_INFO("server.loading", ">> Cached total {} rarity entries in {} ms", rarityCache.size(),
             GetMSTimeDiffToNow(oldMSTime));
    LOG_INFO("server.loading", " ");
}

void RandomItemMgr::AddItemStats(uint32 mod, uint8& sp, uint8& ap, uint8& tank)
{
    switch (mod)
    {
        case ITEM_MOD_HEALTH:
        case ITEM_MOD_STAMINA:
            ++sp;
            ++ap;
            ++tank;  // universal stats - benefit all roles
            break;
        case ITEM_MOD_AGILITY:
        case ITEM_MOD_STRENGTH:
            ++ap;
            ++tank;  // physical stats - no spellpower benefit
            break;
        case ITEM_MOD_MANA:
        case ITEM_MOD_INTELLECT:
        case ITEM_MOD_SPIRIT:
            ++sp;  // caster-only stats
            break;
        default:
            break;
    }
}

bool RandomItemMgr::CanUseItemStats(uint8 clazz, uint8 sp, uint8 ap, uint8 tank)
{
    switch (clazz)
    {
        case CLASS_MAGE:
        case CLASS_PRIEST:
        case CLASS_WARLOCK:
            // pure casters: must have sp, and sp must dominate
            if (!sp || ap > sp || tank > sp)
            {
                return false;
            }
            break;
        case CLASS_DEATH_KNIGHT:
        case CLASS_PALADIN:
        case CLASS_WARRIOR:
            // pure melee/tank: must have ap and tank, sp must not dominate
            if ((!ap && !tank) || sp > ap || sp > tank)
            {
                return false;
            }
            break;
        case CLASS_HUNTER:
        case CLASS_ROGUE:
            // physical DPS: must have ap, sp must not dominate
            if (!ap || sp > ap || sp > tank)
            {
                return false;
            }
            break;
        default:
            // CLASS_SHAMAN, CLASS_DRUID - hybrid classes, accept any item that
            // has at least one relevant stat
            break;
    }

    return sp || ap || tank;
}

bool RandomItemMgr::CanEquipItem(ItemTemplate const* proto, uint32 level) const
{
    if (!proto)
    {
        return false;
    }

    // skip items whose required level exceeds the bot's level
    if (proto->RequiredLevel && proto->RequiredLevel > level)
    {
        return false;
    }

    // skip use-bound and quest-bound items
    if (proto->Bonding > BIND_WHEN_EQUIPPED)
    {
        return false;
    }

    // skip items with no viable equip slot
    if (!GetViableSlots(static_cast<InventoryType>(proto->InventoryType)))
    {
        return false;
    }

    if (proto->Quality > ITEM_QUALITY_NORMAL)
    {
        uint32 requiredLevel = proto->RequiredLevel;
        if (!requiredLevel)
        {
            requiredLevel = level;
        }

        uint32 delta = 2;
        if (level < 15)
        {
            delta = 15;
        }
        else if (level < 40)
        {
            delta = 10;
        }
        else if (level < 60)
        {
            delta = 6;
        }
        else
        {
            delta = 9;
        }

        // junk (poor/normal) - take anything that fits the slot; real gear should
        // match the level relevance window
        if (requiredLevel > level || (level >= delta && requiredLevel < level - delta))
        {
            return false;
        }
    }

    return true;
}

std::vector<EquipmentSlots> const* RandomItemMgr::GetViableSlots(InventoryType invType) const
{
    auto it = viableSlots.find(invType);
    return it != viableSlots.end() ? &it->second : nullptr;
}

uint32 RandomItemMgr::NormalizeLevel(uint32 level) const
{
    uint32 const levelCap = std::min(sPlayerbotAIConfig.RandomBotMaxLevel, static_cast<uint32>(DEFAULT_MAX_LEVEL));
    return std::min(level, levelCap);
}
