/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ItemUsageValue.h"
#include "AhBot.h"
#include "AiFactory.h"
#include "BudgetValues.h"
#include "ChatHelper.h"
#include "CraftValue.h"
#include "DBCStores.h"
#include "GlyphHelpers.h"
#include "GuildOrderValues.h"
#include "Item.h"
#include "ItemSourceMgr.h"
#include "LootObjectStack.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "QuestAction.h"
#include "RandomItemMgr.h"
#include "ServerFacade.h"
#include "StatsWeightCalculator.h"
#include "UseItemAction.h"
#include "World.h"
#include "WorldConfig.h"

#include <algorithm>
#include <iterator>
#include <unordered_set>

static bool IsRoguePoison(ItemTemplate const* proto);

ItemUsage ItemUsageValue::Calculate()
{
    ParsedItemUsage const parsed = GetItemIdFromQualifier();
    uint32 itemId = parsed.itemId;
    uint32 randomPropertyId = parsed.randomPropertyId;
    if (!itemId)
    {
        return ITEM_USAGE_NONE;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto)
    {
        return ITEM_USAGE_NONE;
    }

    if (ItemOrder const order = GetOrder(itemId); order != ItemOrder::None)
    {
        if (order == ItemOrder::Need)
        {
            return ITEM_USAGE_FORCE_NEED;
        }

        if (order == ItemOrder::Greed)
        {
            return ITEM_USAGE_FORCE_GREED;
        }

        ItemUsage const equip =
            order == ItemOrder::Bag ? ITEM_USAGE_NONE : QueryItemUsageForEquip(proto, randomPropertyId);
        return equip != ITEM_USAGE_NONE ? equip : ITEM_USAGE_KEEP;
    }

    if (GuildOrderHelpers::IsKept(botAI, itemId))
    {
        return ITEM_USAGE_KEEP;
    }

    // As in cmangos: up to ten.
    constexpr uint32 SOUL_SHARD = 6265;
    if (bot->getClass() == CLASS_WARLOCK && itemId == SOUL_SHARD && CurrentStacks(proto) <= 10)
    {
        return ITEM_USAGE_KEEP;
    }

    if (IsRealPlayer(botAI->GetMaster()))
    {
        // One stack of a material, one tool, one recipe (cmangos). Else "b vendor" buys more each time.
        if (IsItemUsefulForSkill(proto) || IsItemNeededForSkill(proto))
        {
            return CurrentStacks(proto) < 1 ? ITEM_USAGE_SKILL : ITEM_USAGE_KEEP;
        }

        if ((proto->Class == ITEM_CLASS_TRADE_GOODS || proto->Class == ITEM_CLASS_MISC ||
             proto->Class == ITEM_CLASS_REAGENT) &&
            IsItemNeededForClassSpell(proto))
        {
            return ITEM_USAGE_KEEP;
        }
    }
    else
    {
        bool needItem = false;

        if (IsItemNeededForSkill(proto))
        {
            needItem = true;
        }
        else
        {
            bool lowBagSpace = AI_VALUE(uint8, "bag space") > 50;

            if (proto->Class == ITEM_CLASS_TRADE_GOODS || proto->Class == ITEM_CLASS_MISC ||
                proto->Class == ITEM_CLASS_REAGENT || proto->Class == ITEM_CLASS_GEM)
            {
                needItem =
                    IsItemNeededForUsefullSpell(proto, lowBagSpace) || (!lowBagSpace && IsToMillOrProspect(proto));
            }
            else if (proto->Class == ITEM_CLASS_RECIPE)
            {
                if (bot->HasSpell(GetRecipeSpell(proto)))
                {
                    needItem = false;
                }
                else
                {
                    needItem = bot->CanUseItem(proto) == EQUIP_ERR_OK;
                }
            }
        }

        if (needItem)
        {
            float stacks = CurrentStacks(proto);
            if (stacks < 1)
            {
                return ITEM_USAGE_SKILL;  // Buy more.
            }
            if (stacks <= 2)
            {
                return ITEM_USAGE_KEEP;
            }
        }
    }

    if (proto->Class == ITEM_CLASS_KEY)
    {
        return ITEM_USAGE_USE;
    }

    const uint32_t maxCount = proto->MaxCount;

    if (proto->Class == ITEM_CLASS_CONSUMABLE && (maxCount == 0 || bot->GetItemCount(itemId, false) < maxCount))
    {
        std::string const foodType = GetConsumableType(proto, bot->GetMaxPower(POWER_MANA));

        // As in cmangos: a bot that eats for free keeps no food.
        bool const isFree = (foodType == "food" || foodType == "drink") && sRandomPlayerbotMgr.IsRandomBot(bot) &&
                            !botAI->HasGameClientMaster() && botAI->HasCheat(BotCheatMask::food);
        if (!foodType.empty() && !isFree && bot->CanUseItem(proto) == EQUIP_ERR_OK)
        {
            float stacks = BetterStacks(proto, foodType);
            if (stacks < 2)
            {
                stacks += CurrentStacks(proto);

                if (stacks < 2)
                {
                    return ITEM_USAGE_USE;  // Buy some to get to 2 stacks
                }
                else if (stacks < 3)  // Keep the item if less than 3 stacks
                {
                    return ITEM_USAGE_KEEP;
                }
            }
        }
    }

    // Starters the bot can take, now or later, stay in the bags and are used from there; the core deletes the
    // starting item on accept unless the quest also requires it, so they are never equipped.
    if (IsStartQuestItemUsefulFor(bot, proto))
    {
        return ITEM_USAGE_QUEST;
    }

    if (ItemUsage const mount = QueryItemUsageForMount(proto); mount != ITEM_USAGE_NONE)
    {
        return mount;
    }

    if (proto->Class == ITEM_CLASS_GLYPH &&
        std::ranges::any_of(GlyphHelpers::GetMissing(botAI),
                            [itemId](GlyphHelpers::WantedGlyph const& glyph) { return glyph.itemId == itemId; }))
    {
        return bot->HasItemCount(itemId) ? ITEM_USAGE_KEEP : ITEM_USAGE_EQUIP;
    }

    ItemUsage equip = QueryItemUsageForEquip(proto, randomPropertyId);
    if (equip != ITEM_USAGE_NONE)
    {
        return equip;
    }

    // Get item instance to check if it's soulbound
    Item* item = bot->GetItemByEntry(proto->ItemId);
    bool isSoulbound = item && item->IsSoulBound();

    if ((proto->Class == ITEM_CLASS_ARMOR || proto->Class == ITEM_CLASS_WEAPON) && botAI->HasSkill(SKILL_ENCHANTING) &&
        proto->Quality >= ITEM_QUALITY_UNCOMMON)
    {
        // Retrieve the bot's Enchanting skill level
        uint32 enchantingSkill = bot->GetSkillValue(SKILL_ENCHANTING);

        // As in cmangos: a bot takes apart what it could also sell, when it has the money for another one.
        bool const canReplace =
            sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster() &&
            (!bot->HasItemCount(itemId, 1, /*inBankAlso*/ true) ||
             AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::tradeskill)) > uint32(proto->BuyPrice));
        // Only disenchant if skilled enough and binding allows it
        if (proto->DisenchantID && enchantingSkill >= proto->RequiredDisenchantSkill &&
            (canReplace || proto->Bonding == BIND_WHEN_PICKED_UP ||
             (proto->Bonding == BIND_WHEN_EQUIPPED && isSoulbound)))
        {
            return ITEM_USAGE_DISENCHANT;
        }
    }

    Player* master = botAI->GetMaster();
    bool botNeedsItemForQuest = IsItemUsefulForQuest(bot, proto);
    bool masterNeedsItemForQuest =
        botAI->IsSafe(master) && sPlayerbotAIConfig.SyncQuestWithPlayer && IsItemUsefulForQuest(master, proto);

    // Identify the source of loot
    LootObject lootObject = AI_VALUE(LootObject, "loot target");

    // Get GUID of loot source
    ObjectGuid lootGuid = lootObject.guid;

    // Check if loot source is an item
    bool isLootFromItem = lootGuid.IsItem();

    // If the loot is from an item in the bot’s bags, ignore syncQuestWithPlayer
    if (isLootFromItem && botNeedsItemForQuest)
    {
        return ITEM_USAGE_QUEST;
    }

    // If this is not a SelfBot acting alone and the master needs this quest item, defer to the master
    if (!IsSelfBot(bot) && masterNeedsItemForQuest)
    {
        return ITEM_USAGE_NONE;
    }

    // If the bot itself needs the item for a quest, allow looting
    if (botNeedsItemForQuest)
    {
        return ITEM_USAGE_QUEST;
    }

    // If the bot has what the quest needs, keep it to prevent a sell/buy cycle
    for (auto const& questPair : botAI->GetCurrentQuestsRequiringItemId(proto->ItemId))
    {
        Quest const* quest = questPair.first;
        if (!quest)
        {
            continue;
        }

        for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; i++)
        {
            if (quest->RequiredItemId[i] != proto->ItemId)
            {
                continue;
            }

            uint32 currentCount = AI_VALUE2(uint32, "item count", proto->Name1);
            uint32 requiredCount = quest->RequiredItemCount[i];

            // As in cmangos also a few more, such as after the last drop was a pair. Else all of them get sold.
            if (currentCount == requiredCount || (currentCount > requiredCount && CurrentStacks(proto) < 2))
            {
                return ITEM_USAGE_KEEP;
            }
        }
    }

    if (proto->Class == ITEM_CLASS_PROJECTILE && bot->CanUseItem(proto) == EQUIP_ERR_OK)
    {
        ItemUsage ammoUsage = QueryItemUsageForAmmo(proto);
        if (ammoUsage != ITEM_USAGE_NONE)
        {
            return ammoUsage;
        }
    }

    // Keep only the best stone/oil per weapon and the best poison per family; obsolete or
    // mismatched enhancements fall through to VENDOR/AH.
    if (proto->Class == ITEM_CLASS_CONSUMABLE && IsTemporaryWeaponEnchantment(proto) &&
        bot->CanUseItem(proto) == EQUIP_ERR_OK)
    {
        // Rogue poisons only: stones/oils share consumable subclass 8 but use family-less spells,
        // so they take the weapon branch below instead of being sold as obsolete poisons.
        if (IsRoguePoison(proto))
        {
            if (IsBestPoison(proto))
            {
                return ITEM_USAGE_KEEP;
            }
        }
        else
        {
            Item* mainHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
            Item* offHand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);

            bool isBest = false;
            if (mainHand)
            {
                if (Item* stone = botAI->FindStoneFor(mainHand))
                {
                    isBest = stone->GetEntry() == proto->ItemId;
                }
                if (!isBest)
                {
                    if (Item* oil = botAI->FindOilFor(mainHand))
                    {
                        isBest = oil->GetEntry() == proto->ItemId;
                    }
                }
            }
            if (!isBest && offHand)
            {
                if (Item* stone = botAI->FindStoneFor(offHand))
                {
                    isBest = stone->GetEntry() == proto->ItemId;
                }
                if (!isBest)
                {
                    if (Item* oil = botAI->FindOilFor(offHand))
                    {
                        isBest = oil->GetEntry() == proto->ItemId;
                    }
                }
            }

            if (isBest)
            {
                return CurrentStacks(proto) < 1 ? ITEM_USAGE_USE : ITEM_USAGE_KEEP;
            }
        }
    }

    // As in cmangos. Without it "smart destroy item" can destroy the hearthstone.
    if (proto->ItemId == ITEM_HEARTHSTONE || proto->ItemId == ITEM_SCOURGESTONE)
    {
        return ITEM_USAGE_KEEP;
    }

    // What the quest giver gave, and what a quest needs on the way: it never comes back, or is not in the list of
    // required items.
    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slot));
        if (!quest)
        {
            continue;
        }

        if (quest->GetSrcItemId() == proto->ItemId || std::find(std::begin(quest->ItemDrop), std::end(quest->ItemDrop),
                                                                proto->ItemId) != std::end(quest->ItemDrop))
        {
            return ITEM_USAGE_KEEP;
        }
    }

    // From cmangos (BotsSaveEpics): the bot of a player sells and destroys no epic item on its own.
    if (proto->Quality >= ITEM_QUALITY_EPIC && !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return ITEM_USAGE_KEEP;
    }

    // As in cmangos. The bot of a player keeps nothing for later.
    if (sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster() &&
        (IsItemUsefulForFutureEquip(proto) || IsItemUsefulForFutureCraft(proto)))
    {
        // What a quest needs would come back from the bank at once.
        return botAI->GetCurrentQuestsRequiringItemId(proto->ItemId).empty() ? ITEM_USAGE_BANK : ITEM_USAGE_KEEP;
    }

    return QueryItemUsageForSale(proto);
}

// cmangos GetBotSellPrice, with the prices of AhBot.
double ItemUsageValue::GetSellPrice(Player* bot, ItemTemplate const* proto)
{
    return std::max(sAhBot.GetUsualPrice(proto) * sRandomPlayerbotMgr.GetSellMultiplier(bot),
                    sAhBot.GetLowestPrice(proto));
}

double ItemUsageValue::GetOffer(Player* bot, ItemTemplate const* proto, ItemUsage usage)
{
    bool const isGoods = usage == ITEM_USAGE_VENDOR || usage == ITEM_USAGE_AH || usage == ITEM_USAGE_BROKEN_AH ||
                         usage == ITEM_USAGE_DISENCHANT || usage == ITEM_USAGE_KEEP;
    bool const isServerBot = sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId());
    return isGoods && isServerBot ? proto->SellPrice : GetBuyPrice(bot, proto);
}

double ItemUsageValue::GetBuyPrice(Player* bot, ItemTemplate const* proto)
{
    // With the best reputation a player pays 80% at a vendor.
    constexpr double BELOW_VENDORS = 0.75;
    // Most bots ask for at least 75% there.
    constexpr double BELOW_AUCTIONS = 0.7;
    // Nobody else wants it.
    if (proto->Quality < ITEM_QUALITY_NORMAL)
    {
        return proto->SellPrice;
    }

    // Of a pack, such as 200 arrows
    double const vendorPrice = double(proto->BuyPrice) / std::max(1u, proto->BuyCount);
    bool const isFromVendor =
        !sItemSourceMgr.GetVendors(proto->ItemId).empty() || sItemSourceMgr.IsInSmallStock(proto->ItemId);
    double const highest = isFromVendor ? vendorPrice * BELOW_VENDORS : sAhBot.GetUsualPrice(proto) * BELOW_AUCTIONS;
    return std::min(vendorPrice * sRandomPlayerbotMgr.GetBuyMultiplier(bot), highest);
}

SpellInfo const* ItemUsageValue::GetMountSpell(ItemTemplate const* proto)
{
    if (proto->Class != ITEM_CLASS_MISC)
    {
        return nullptr;
    }

    for (_Spell const& itemSpell : proto->Spells)
    {
        if (SpellInfo const* spellInfo = itemSpell.SpellId > 0 ? sSpellMgr->GetSpellInfo(itemSpell.SpellId) : nullptr;
            spellInfo && spellInfo->HasAura(SPELL_AURA_MOUNTED))
        {
            return spellInfo;
        }
    }

    return nullptr;
}

// From cmangos (MountValue).
ItemUsage ItemUsageValue::QueryItemUsageForMount(ItemTemplate const* proto)
{
    SpellInfo const* mount = GetMountSpell(proto);
    if (!mount || bot->HasSpell(mount->Id) || bot->CanUseItem(proto) != EQUIP_ERR_OK)
    {
        return ITEM_USAGE_NONE;
    }

    // "use random recipe" learns it.
    if (bot->HasItemCount(proto->ItemId))
    {
        return ITEM_USAGE_KEEP;
    }

    auto const getSpeed = [](SpellInfo const* spellInfo, AuraType aura)
    {
        int32 speed = 0;
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.ApplyAuraName == aura)
            {
                speed = std::max(speed, effect.BasePoints);
            }
        }

        return speed;
    };

    // A flying mount only for its speed in the air.
    AuraType const aura = mount->HasAura(SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED)
                              ? SPELL_AURA_MOD_INCREASE_MOUNTED_FLIGHT_SPEED
                              : SPELL_AURA_MOD_INCREASE_MOUNTED_SPEED;
    int32 fastest = 0;
    auto const consider = [&](SpellInfo const* spellInfo)
    {
        if (spellInfo && spellInfo->HasAura(SPELL_AURA_MOUNTED))
        {
            fastest = std::max(fastest, getSpeed(spellInfo, aura));
        }
    };

    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        if (spell->State != PLAYERSPELL_REMOVED && spell->Active)
        {
            consider(sSpellMgr->GetSpellInfo(spellId));
        }
    }

    for (Item const* item : botAI->GetInventoryItems())
    {
        consider(GetMountSpell(item->GetTemplate()));
    }

    return getSpeed(mount, aura) > fastest ? ITEM_USAGE_EQUIP : ITEM_USAGE_NONE;
}

// The last part of ItemUsageValue::Calculate of cmangos.
ItemUsage ItemUsageValue::QueryItemUsageForSale(ItemTemplate const* proto)
{
    constexpr uint32 MAP_EBON_HOLD = 609;
    constexpr uint8 FULL_BAGS = 80;
    // 0.2% of its money
    constexpr uint32 MIN_GAIN = 500;

    // cmangos: a whole stack is worth less than 0.1% of its money. Here only with full bags: nobody can skin a corpse
    // with something left on it, also no player. What is in the bags already goes to a vendor, however cheap it is.
    constexpr uint32 WORTHLESS = 1000;
    bool const isWorthless = sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster() &&
                             AI_VALUE(uint8, "bag space") > FULL_BAGS &&
                             uint64(proto->SellPrice) * proto->GetMaxStackSize() < bot->GetMoney() / WORTHLESS &&
                             !CurrentItem(proto);
    ItemUsage const vendor = proto->SellPrice && !isWorthless ? ITEM_USAGE_VENDOR : ITEM_USAGE_NONE;
    if (bot->GetMapId() == MAP_EBON_HOLD || !IsKindForAuction(proto))
    {
        return vendor;
    }

    Item const* item = CurrentItem(proto);
    uint32 const count = item ? item->GetCount() : 1;
    uint32 const deposit = AhBot::GetDeposit(bot, proto, count);
    double const price = sAhBot.GetUsualPrice(proto) * count;
    uint32 const repairCost = item ? RepairCostValue::GetRepairCost(item) : 0;
    double const gain = price - deposit - repairCost - double(proto->SellPrice) * count;
    // Without a deposit nobody can tell the things of a bot from the offers of AhBot.
    if (!deposit || (item && !item->CanBeTraded()) || gain < bot->GetMoney() / MIN_GAIN)
    {
        return vendor;
    }

    if (deposit > AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::ah)) &&
        AI_VALUE(uint8, "bag space") > FULL_BAGS)
    {
        return vendor;
    }

    if (!sAhBot.HasRoomFor(bot, proto))
    {
        return vendor;
    }

    return repairCost ? ITEM_USAGE_BROKEN_AH : ITEM_USAGE_AH;
}

// cmangos IsMoreProfitableToSellToAHThanToVendor.
bool ItemUsageValue::IsKindForAuction(ItemTemplate const* proto)
{
    if (proto->Bonding == BIND_WHEN_PICKED_UP || proto->Bonding == BIND_QUEST_ITEM ||
        proto->Bonding == BIND_QUEST_ITEM1 || proto->HasFlag(ITEM_FLAG_CONJURED) || proto->Duration)
    {
        return false;
    }

    if (sPlayerbotAIConfig.OnlyVendorItemIds.contains(proto->ItemId))
    {
        return false;
    }

    if (sPlayerbotAIConfig.AlwaysAuctionItemIds.contains(proto->ItemId))
    {
        return true;
    }

    bool const isScroll = proto->Class == ITEM_CLASS_CONSUMABLE && proto->SubClass == ITEM_SUBCLASS_SCROLL;
    bool const isAtVendors = !sItemSourceMgr.GetVendors(proto->ItemId).empty();
    if (proto->Class == ITEM_CLASS_QUEST || (!isAtVendors && sItemSourceMgr.IsMaterial(proto->ItemId)) ||
        (!isScroll && sItemSourceMgr.IsInSmallStock(proto->ItemId)))
    {
        return true;
    }

    if (proto->Quality != ITEM_QUALITY_NORMAL)
    {
        return proto->Quality > ITEM_QUALITY_NORMAL && proto->Quality <= ITEM_QUALITY_ARTIFACT;
    }

    switch (proto->Class)
    {
        case ITEM_CLASS_WEAPON:
        case ITEM_CLASS_PROJECTILE:
            return false;
        case ITEM_CLASS_ARMOR:
        {
            // Shirts, but not those of a new character.
            constexpr uint32 MIN_PRICE = 10;
            return proto->SubClass == ITEM_SUBCLASS_ARMOR_MISC && proto->SellPrice > MIN_PRICE;
        }
        case ITEM_CLASS_REAGENT:
            return !isAtVendors;
        case ITEM_CLASS_CONSUMABLE:
            if (isScroll)
            {
                return false;
            }

            return !isAtVendors ||
                   (proto->SubClass != ITEM_SUBCLASS_CONSUMABLE && proto->SubClass != ITEM_SUBCLASS_FOOD);
        default:
            return true;
    }
}

bool ItemUsageValue::IsItemUsefulForFutureEquip(ItemTemplate const* proto)
{
    constexpr uint32 MAX_LEVELS_AHEAD = 10;
    if (proto->InventoryType == INVTYPE_NON_EQUIP || proto->Quality < ITEM_QUALITY_UNCOMMON ||
        proto->Bonding == BIND_WHEN_PICKED_UP)
    {
        return false;
    }

    return proto->RequiredLevel > bot->GetLevel() && proto->RequiredLevel <= bot->GetLevel() + MAX_LEVELS_AHEAD &&
           (proto->AllowableClass & bot->getClassMask()) && (proto->AllowableRace & bot->getRaceMask());
}

bool ItemUsageValue::IsItemUsefulForFutureCraft(ItemTemplate const* proto)
{
    if ((proto->Class != ITEM_CLASS_TRADE_GOODS && proto->Class != ITEM_CLASS_MISC &&
         proto->Class != ITEM_CLASS_REAGENT) ||
        proto->Quality < ITEM_QUALITY_NORMAL)
    {
        return false;
    }

    // What the bot needs now stays in its bags.
    return sItemSourceMgr.IsMaterialForSkillOf(bot, proto->ItemId) && !IsItemNeededForUsefullSpell(proto);
}

ItemOrder ItemUsageValue::GetOrder(uint32 itemId)
{
    ItemOrders const& orders = AI_VALUE(ItemOrders&, "item orders");
    auto const order = orders.find(itemId);
    return order != orders.end() ? order->second : ItemOrder::None;
}

ItemUsage ItemUsageValue::QueryItemUsageForEquip(ItemTemplate const* itemProto, int32 randomPropertyId)
{
    if (bot->CanUseItem(itemProto) != EQUIP_ERR_OK)
    {
        return ITEM_USAGE_NONE;
    }

    if (itemProto->InventoryType == INVTYPE_NON_EQUIP)
    {
        return ITEM_USAGE_NONE;
    }

    if (itemProto->Class == ITEM_CLASS_QUIVER)
    {
        return QueryItemUsageForQuiver(itemProto);
    }

    std::unique_ptr<Item> const item = PlayerbotAI::CreateTrialItem(itemProto->ItemId, bot);
    if (!item)
    {
        return ITEM_USAGE_NONE;
    }

    uint16 dest;
    InventoryResult result = botAI->CanEquipItem(NULL_SLOT, dest, item.get(), true, true);

    if (result != EQUIP_ERR_OK && result != EQUIP_ERR_CANT_CARRY_MORE_OF_THIS)
    {
        return ITEM_USAGE_NONE;
    }

    // Check if unique items are equipped or not
    bool needToCheckUnique =
        result == EQUIP_ERR_CANT_CARRY_MORE_OF_THIS || itemProto->HasFlag(ITEM_FLAG_UNIQUE_EQUIPPABLE);

    if (needToCheckUnique && bot->HasItemOrGemWithIdEquipped(itemProto->ItemId, 1))
    {
        return ITEM_USAGE_NONE;  // Item is already equipped
    }

    if (itemProto->Class == ITEM_CLASS_CONTAINER)
    {
        if (itemProto->SubClass != ITEM_SUBCLASS_CONTAINER)
        {
            return ITEM_USAGE_NONE;  // Todo add logic for non-bag containers. We want to look at professions/class and
                                     // only replace if non-bag is larger than bag.
        }
        if (GetSmallestBagSize() >= itemProto->ContainerSlots)
        {
            return ITEM_USAGE_NONE;
        }

        return ITEM_USAGE_EQUIP;
    }

    if (itemProto->Class == ITEM_CLASS_WEAPON && itemProto->SubClass == ITEM_SUBCLASS_WEAPON_MISC)
    {
        return ITEM_USAGE_NONE;
    }

    bool shouldEquip = false;
    // uint32 statWeight = sRandomItemMgr.GetLiveStatWeight(bot, itemProto->ItemId);
    StatsWeightCalculator calculator(bot);
    calculator.SetItemSetBonus(false);
    calculator.SetOverflowPenalty(false);

    // Apply PvP weights if the bot is specced for PvP
    bool isPvp = sRandomPlayerbotMgr.IsSpecPvp(bot->GetGUID().GetCounter(), bot->getClass());
    if (isPvp)
    {
        calculator.SetPvpSpec(true);
    }

    float itemScore = calculator.CalculateItem(itemProto->ItemId, randomPropertyId);

    if (itemScore)
    {
        shouldEquip = true;
    }

    if (itemProto->Class == ITEM_CLASS_WEAPON && !sRandomItemMgr.CanEquipWeapon(itemProto, bot->getClass()))
    {
        shouldEquip = false;
    }
    if (itemProto->Class == ITEM_CLASS_ARMOR &&
        !sRandomItemMgr.CanEquipArmor(itemProto, bot->getClass(), bot->GetLevel()))
    {
        shouldEquip = false;
    }

    uint8 possibleSlots = 1;
    uint8 dstSlot = botAI->FindEquipSlot(itemProto, NULL_SLOT, true);
    // Check if dest wasn't set correctly by CanEquipItem and use FindEquipSlot instead
    // This occurs with unique items that are already in the bots bags when CanEquipItem is called
    if (dest == 0 && dstSlot != NULL_SLOT)
    {
        // Construct dest from dstSlot
        dest = (INVENTORY_SLOT_BAG_0 << 8) | dstSlot;
    }

    // From cmangos: a second tabard stays in the bags, and now and then the bot wears the other one. The tabard of an
    // altbot is the choice of its player.
    if (Item const* worn = itemProto->InventoryType == INVTYPE_TABARD ? bot->GetItemByPos(dest) : nullptr)
    {
        bool const hasItem = bot->HasItemCount(itemProto->ItemId, 1);
        if (!sRandomPlayerbotMgr.IsRandomBot(bot))
        {
            return hasItem ? ITEM_USAGE_KEEP : ITEM_USAGE_NONE;
        }

        if (hasItem && (worn->GetEntry() == itemProto->ItemId || urand(1, 100) > 10))
        {
            return ITEM_USAGE_KEEP;
        }

        return ITEM_USAGE_EQUIP;
    }

    if (dstSlot == EQUIPMENT_SLOT_FINGER1 || dstSlot == EQUIPMENT_SLOT_TRINKET1)
    {
        possibleSlots = 2;
    }

    // Check weapon case separately to keep things a bit cleaner
    bool have2HWeapon = false;
    bool isValidTGWeapon = false;

    if (dstSlot == EQUIPMENT_SLOT_MAINHAND)
    {
        Item* currentWeapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        have2HWeapon = currentWeapon && currentWeapon->GetTemplate()->InventoryType == INVTYPE_2HWEAPON;

        // Determine if the new weapon is a valid Titan Grip weapon
        isValidTGWeapon =
            (itemProto->SubClass == ITEM_SUBCLASS_WEAPON_AXE2 || itemProto->SubClass == ITEM_SUBCLASS_WEAPON_MACE2 ||
             itemProto->SubClass == ITEM_SUBCLASS_WEAPON_SWORD2);

        // If the bot can Titan Grip, ignore any 2H weapon that isn't a 2H sword, mace, or axe.
        // If this weapon is 2H but not one of the valid TG weapon types, do not equip it at all.
        if (bot->CanTitanGrip() && itemProto->InventoryType == INVTYPE_2HWEAPON && !isValidTGWeapon)
        {
            return ITEM_USAGE_NONE;
        }

        // Now handle the logic for equipping and possible offhand slots
        // If the bot can Dual Wield and:
        // - The weapon is not 2H and we currently don't have a 2H weapon equipped
        // OR
        // - The bot can Titan Grip and it is a valid TG weapon
        // Then we can consider the offhand slot as well.
        if (bot->CanDualWield() && ((itemProto->InventoryType != INVTYPE_2HWEAPON && !have2HWeapon) ||
                                    (bot->CanTitanGrip() && isValidTGWeapon)))
        {
            possibleSlots = 2;
        }
    }

    for (uint8 i = 0; i < possibleSlots; i++)
    {
        bool shouldEquipInSlot = shouldEquip;
        Item* oldItem = bot->GetItemByPos(dest + i);

        // No item equipped
        if (!oldItem)
        {
            if (shouldEquipInSlot)
            {
                return ITEM_USAGE_EQUIP;
            }
            else
            {
                return ITEM_USAGE_BAD_EQUIP;
            }
        }

        ItemTemplate const* oldItemProto = oldItem->GetTemplate();
        // What the player wants it to wear stays on, and the bot takes it when it wears something else.
        bool const isOldOrdered = GetOrder(oldItemProto->ItemId) == ItemOrder::Equip;
        if (GetOrder(itemProto->ItemId) == ItemOrder::Equip && !isOldOrdered)
        {
            return ITEM_USAGE_EQUIP;
        }

        if (isOldOrdered)
        {
            continue;
        }

        float oldScore =
            calculator.CalculateItem(oldItemProto->ItemId, oldItem->GetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID));
        if (oldItem)
        {
            // uint32 oldStatWeight = sRandomItemMgr.GetLiveStatWeight(bot, oldItemProto->ItemId);
            if (itemScore || oldScore)
            {
                shouldEquipInSlot = itemScore > oldScore * sPlayerbotAIConfig.EquipUpgradeThreshold;
            }
        }

        bool existingShouldEquip = true;
        if (oldItemProto->Class == ITEM_CLASS_WEAPON && !sRandomItemMgr.CanEquipWeapon(oldItemProto, bot->getClass()))
        {
            existingShouldEquip = false;
        }

        if (oldItemProto->Class == ITEM_CLASS_ARMOR &&
            !sRandomItemMgr.CanEquipArmor(oldItemProto, bot->getClass(), bot->GetLevel()))
        {
            existingShouldEquip = false;
        }

        // Compare items based on item level, quality or itemId.
        bool isBetter = false;
        if (itemScore > oldScore)
        {
            isBetter = true;
        }
        // else if (newItemPower == oldScore && itemProto->Quality > oldItemProto->Quality)
        //     isBetter = true;
        // else if (newItemPower == oldScore && itemProto->Quality == oldItemProto->Quality && itemProto->ItemId >
        // oldItemProto->ItemId)
        //     isBetter = true;

        Item* item = CurrentItem(itemProto);
        bool itemIsBroken = item && item->GetUInt32Value(ITEM_FIELD_DURABILITY) == 0 &&
                            item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) > 0;
        bool oldItemIsBroken = oldItem->GetUInt32Value(ITEM_FIELD_DURABILITY) == 0 &&
                               oldItem->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) > 0;

        if (itemProto->ItemId != oldItemProto->ItemId && (shouldEquipInSlot || !existingShouldEquip) && isBetter)
        {
            switch (itemProto->Class)
            {
                case ITEM_CLASS_ARMOR:
                    if (oldItemProto->SubClass <= itemProto->SubClass)
                    {
                        // Need to add some logic to check second slot before returning, but as it happens, all three of
                        // these return vals will result in an attempted equip action so it wouldn't have much effect
                        // currently
                        if (itemIsBroken && !oldItemIsBroken)
                        {
                            return ITEM_USAGE_BROKEN_EQUIP;
                        }
                        else if (shouldEquipInSlot)
                        {
                            return ITEM_USAGE_REPLACE;
                        }
                        else
                        {
                            return ITEM_USAGE_BAD_EQUIP;
                        }
                    }
                    // A lower-subclass armor piece is handled by the default case below.
                    [[fallthrough]];
                default:
                {
                    if (itemIsBroken && !oldItemIsBroken)
                    {
                        return ITEM_USAGE_BROKEN_EQUIP;
                    }
                    else if (shouldEquipInSlot)
                    {
                        return ITEM_USAGE_EQUIP;
                    }
                    else
                    {
                        return ITEM_USAGE_BAD_EQUIP;
                    }
                }
            }
        }

        // Item is not better but current item is broken and new one is not.
        if (oldItemIsBroken && !itemIsBroken)
        {
            return ITEM_USAGE_EQUIP;
        }
    }
    return ITEM_USAGE_NONE;
}

ItemUsage ItemUsageValue::QueryItemUsageForAmmo(ItemTemplate const* proto)
{
    if (bot->getClass() != CLASS_HUNTER && bot->getClass() != CLASS_ROGUE && bot->getClass() != CLASS_WARRIOR)
    {
        return ITEM_USAGE_NONE;
    }

    Item* rangedWeapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED);
    uint32 requiredSubClass = 0;

    if (rangedWeapon)
    {
        switch (rangedWeapon->GetTemplate()->SubClass)
        {
            case ITEM_SUBCLASS_WEAPON_GUN:
                requiredSubClass = ITEM_SUBCLASS_BULLET;
                break;
            case ITEM_SUBCLASS_WEAPON_BOW:
            case ITEM_SUBCLASS_WEAPON_CROSSBOW:
                requiredSubClass = ITEM_SUBCLASS_ARROW;
                break;
        }
    }

    // Ensure the item is the correct ammo type for the equipped ranged weapon
    if (proto->SubClass == requiredSubClass)
    {
        float ammoCount = BetterStacks(proto, "ammo");
        float requiredAmmo = (bot->getClass() == CLASS_HUNTER) ? 8 : 2;  // Hunters get 8 stacks, others 2
        uint32 currentAmmoId = bot->GetUInt32Value(PLAYER_AMMO_ID);

        // No ammo in use, or ammo of the weapon that the bot had before
        ItemTemplate const* currentAmmoProto = sObjectMgr->GetItemTemplate(currentAmmoId);
        if (!currentAmmoProto || currentAmmoProto->SubClass != requiredSubClass)
        {
            return ITEM_USAGE_EQUIP;
        }
        {
            uint32 currentAmmoDPS =
                (currentAmmoProto->Damage[0].DamageMin + currentAmmoProto->Damage[0].DamageMax) * 1000 / 2;
            uint32 newAmmoDPS = (proto->Damage[0].DamageMin + proto->Damage[0].DamageMax) * 1000 / 2;

            if (newAmmoDPS > currentAmmoDPS)  // New ammo meets upgrade condition
            {
                return ITEM_USAGE_EQUIP;
            }

            if (newAmmoDPS < currentAmmoDPS)  // New ammo is worse
            {
                return ITEM_USAGE_NONE;
            }
        }
        // Ensure we have enough ammo in the inventory
        if (ammoCount < requiredAmmo)
        {
            ammoCount += CurrentStacks(proto);

            if (ammoCount < requiredAmmo)  // Buy ammo to reach the proper supply
            {
                return ITEM_USAGE_AMMO;
            }
            else if (ammoCount < requiredAmmo + 1)
            {
                return ITEM_USAGE_KEEP;  // Keep the ammo if we don't have too much.
            }
        }
    }
    return ITEM_USAGE_NONE;
}

ParsedItemUsage ItemUsageValue::GetItemIdFromQualifier()
{
    ParsedItemUsage parsed;

    size_t const pos = qualifier.find(",");
    if (pos != std::string::npos)
    {
        parsed.itemId = atoi(qualifier.substr(0, pos).c_str());
        parsed.randomPropertyId = atoi(qualifier.substr(pos + 1).c_str());
        return parsed;
    }
    else
    {
        parsed.itemId = atoi(qualifier.c_str());
    }
    return parsed;
}

ItemUsage ItemUsageValue::QueryItemUsageForQuiver(ItemTemplate const* proto)
{
    if (bot->getClass() != CLASS_HUNTER)
    {
        return ITEM_USAGE_NONE;
    }

    Item* ranged = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED);
    if (!ranged)
    {
        return ITEM_USAGE_NONE;
    }

    uint32 neededSubClass;
    switch (ranged->GetTemplate()->SubClass)
    {
        case ITEM_SUBCLASS_WEAPON_BOW:
        case ITEM_SUBCLASS_WEAPON_CROSSBOW:
            neededSubClass = ITEM_SUBCLASS_QUIVER;
            break;
        case ITEM_SUBCLASS_WEAPON_GUN:
            neededSubClass = ITEM_SUBCLASS_AMMO_POUCH;
            break;
        default:
            return ITEM_USAGE_NONE;
    }

    if (proto->SubClass != neededSubClass)
    {
        return ITEM_USAGE_NONE;
    }

    Bag* quiver = GetEquippedQuiver(bot);
    if (!quiver)
    {
        for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
        {
            if (!bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                return ITEM_USAGE_EQUIP;
            }
        }

        return ITEM_USAGE_NONE;
    }

    // The core only swaps if the old contents fit into the new bag
    if (quiver->GetTemplate()->SubClass != neededSubClass)
    {
        return quiver->IsEmpty() ? ITEM_USAGE_EQUIP : ITEM_USAGE_NONE;
    }

    return quiver->GetBagSize() < proto->ContainerSlots ? ITEM_USAGE_EQUIP : ITEM_USAGE_NONE;
}

Bag* ItemUsageValue::GetEquippedQuiver(Player* bot)
{
    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
    {
        if (Bag* bag = bot->GetBagByPos(slot))
        {
            if (bag->GetTemplate()->Class == ITEM_CLASS_QUIVER)
            {
                return bag;
            }
        }
    }

    return nullptr;
}

// Return smaltest bag size equipped
uint32 ItemUsageValue::GetSmallestBagSize()
{
    int8 curSlot = 0;
    uint32 curSlots = 0;
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
    {
        if (Bag const* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, bag))
        {
            // Another bag does not replace a quiver.
            if (pBag->GetTemplate()->Class == ITEM_CLASS_QUIVER)
            {
                continue;
            }

            if (curSlot > 0 && curSlots < pBag->GetBagSize())
            {
                continue;
            }

            curSlot = pBag->GetSlot();
            curSlots = pBag->GetBagSize();
        }
        else
        {
            return 0;
        }
    }

    return curSlots;
}

bool ItemUsageValue::IsItemUsefulForQuest(Player* player, ItemTemplate const* proto)
{
    // Core loot gating predicate: also covers quest source items (ItemDrop,
    // e.g. quest keys). The local objective check below is kept because this
    // predicate skips non-raid quests for raid groups.
    if (player->HasQuestForItem(proto->ItemId))
    {
        return true;
    }

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 entry = player->GetQuestSlotQuestId(slot);
        Quest const* quest = sObjectMgr->GetQuestTemplate(entry);
        if (!quest)
        {
            continue;
        }

        // Check if the item itself is needed for the quest
        for (uint8 i = 0; i < 4; i++)
        {
            if (quest->RequiredItemId[i] == proto->ItemId)
            {
                if (player->GetItemCount(proto->ItemId, false) >= quest->RequiredItemCount[i])
                {
                    continue;
                }

                return true;  // Item is directly required for a quest
            }
        }

        // Check if the item has spells that create a required quest item
        for (uint8 i = 0; i < MAX_ITEM_SPELLS; i++)
        {
            uint32 spellId = proto->Spells[i].SpellId;
            if (!spellId)
            {
                continue;
            }

            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
            if (!spellInfo)
            {
                continue;
            }

            for (uint8 effectIndex = 0; effectIndex < MAX_SPELL_EFFECTS; effectIndex++)
            {
                if (ItemSourceMgr::MakesItem(spellInfo->Effects[effectIndex]))
                {
                    uint32 createdItemId = spellInfo->Effects[effectIndex].ItemType;

                    // Check if the created item is required for a quest
                    for (uint8 j = 0; j < 4; j++)
                    {
                        if (quest->RequiredItemId[j] == createdItemId)
                        {
                            if (player->GetItemCount(createdItemId, false) >= quest->RequiredItemCount[j])
                            {
                                continue;
                            }

                            return true;  // Item is useful because it creates a required quest item
                        }
                    }
                }
            }
        }
    }

    return false;  // Item is not useful for any active quests
}

bool ItemUsageValue::IsStartQuestItemUsefulFor(Player* player, ItemTemplate const* proto)
{
    return proto->StartQuest &&
           QuestAction::IsStartItemWorthKeeping(player, sObjectMgr->GetQuestTemplate(proto->StartQuest));
}

bool ItemUsageValue::IsItemNeededForSkill(ItemTemplate const* proto)
{
    switch (proto->ItemId)
    {
        case 756:  // Tunnel Pick
            return botAI->HasSkill(SKILL_MINING);
        case 778:  // Kobold Excavation Pick
            return botAI->HasSkill(SKILL_MINING);
        case 1819:  // Gouging Pick
            return botAI->HasSkill(SKILL_MINING);
        case 1893:  // Miner's Revenge
            return botAI->HasSkill(SKILL_MINING);
        case 1959:  // Cold Iron Pick
            return botAI->HasSkill(SKILL_MINING);
        case 2901:  // Mining Pick
            return botAI->HasSkill(SKILL_MINING);
        case 9465:  // Digmaster 5000
            return botAI->HasSkill(SKILL_MINING);
        case 20723:  // Brann's Trusty Pick
            return botAI->HasSkill(SKILL_MINING);
        case 40772:  // Gnomish Army Knife
            return botAI->HasSkill(SKILL_MINING) || botAI->HasSkill(SKILL_ENGINEERING) ||
                   botAI->HasSkill(SKILL_BLACKSMITHING) || botAI->HasSkill(SKILL_COOKING) ||
                   botAI->HasSkill(SKILL_SKINNING);
        case 40892:  // Hammer Pick
            return botAI->HasSkill(SKILL_MINING) || botAI->HasSkill(SKILL_BLACKSMITHING);
        case 40893:  // Bladed Pickaxe
            return botAI->HasSkill(SKILL_MINING) || botAI->HasSkill(SKILL_SKINNING);
        case 5956:  // Blacksmith Hammer
            return botAI->HasSkill(SKILL_BLACKSMITHING) || botAI->HasSkill(SKILL_ENGINEERING);
        case 6219:  // Arclight Spanner
            return botAI->HasSkill(SKILL_ENGINEERING);
        case 6218:  // Runed copper rod
            return botAI->HasSkill(SKILL_ENCHANTING);
        case 6339:  // Runed silver rod
            return botAI->HasSkill(SKILL_ENCHANTING);
        case 11130:  // Runed golden rod
            return botAI->HasSkill(SKILL_ENCHANTING);
        case 11145:  // Runed truesilver rod
            return botAI->HasSkill(SKILL_ENCHANTING);
        case 16207:  // Runed Arcanite Rod
        case 22461:  // Runed Fel Iron Rod
        case 22462:  // Runed Adamantite Rod
        case 22463:  // Runed Eternium Rod
        case 44452:  // Runed Titanium Rod
            return botAI->HasSkill(SKILL_ENCHANTING);
        case 20815:  // Jeweler's Kit
        case 20824:  // Simple Grinder
            return botAI->HasSkill(SKILL_JEWELCRAFTING);
        case 39505:  // Virtuoso Inking Set
            return botAI->HasSkill(SKILL_INSCRIPTION);
        case 5175:  // Earth Totem
        case 5176:  // Fire Totem
        case 5177:  // Water Totem
        case 5178:  // Air Totem
            return bot->getClass() == CLASS_SHAMAN;
        case 10498:  // Gyromatic Micro-Adjustor
            return botAI->HasSkill(SKILL_ENGINEERING);
        case 9149:  // Philosopher's Stone
            return botAI->HasSkill(SKILL_ALCHEMY);
        case 7005:  // Skinning Knife
            return botAI->HasSkill(SKILL_SKINNING);
        case 12709:
            return botAI->HasSkill(SKILL_SKINNING);
        case 19901:
            return botAI->HasSkill(SKILL_SKINNING);
        case 4471:  // Flint and Tinder
            return botAI->HasSkill(SKILL_COOKING);
        case 4470:  // Simple Wood
            return botAI->HasSkill(SKILL_COOKING);
        case 6256:  // Fishing Rod
            return botAI->HasSkill(SKILL_FISHING);
    }

    return false;
}

bool ItemUsageValue::IsToMillOrProspect(ItemTemplate const* proto) const
{
    SkillType const skill = proto->HasFlag(ITEM_FLAG_IS_MILLABLE)       ? SKILL_INSCRIPTION
                            : proto->HasFlag(ITEM_FLAG_IS_PROSPECTABLE) ? SKILL_JEWELCRAFTING
                                                                        : SKILL_NONE;
    return skill != SKILL_NONE && botAI->HasSkill(skill) && bot->GetSkillValue(skill) >= proto->RequiredSkillRank;
}

// From cmangos.
uint32 ItemUsageValue::GetRecipeSpell(ItemTemplate const* proto)
{
    // The first spell of a recipe is "Learning", and the second one is what it teaches.
    constexpr uint32 SPELL_LEARNING = 483;
    constexpr uint32 SPELL_LEARNING_COMPANION = 55884;
    uint32 const spellId = proto->Spells[0].SpellId;
    if (spellId == SPELL_LEARNING || spellId == SPELL_LEARNING_COMPANION)
    {
        return proto->Spells[1].SpellId;
    }

    // An old recipe has a spell of its own that teaches.
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId))
    {
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (effect.Effect == SPELL_EFFECT_LEARN_SPELL)
            {
                return effect.TriggerSpell;
            }
        }
    }

    return 0;
}

bool ItemUsageValue::IsItemUsefulForSkill(ItemTemplate const* proto)
{
    switch (proto->Class)
    {
        case ITEM_CLASS_TRADE_GOODS:
        case ITEM_CLASS_MISC:
        case ITEM_CLASS_REAGENT:
        case ITEM_CLASS_GEM:
        {
            if (botAI->HasSkill(SKILL_TAILORING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_TAILORING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_LEATHERWORKING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_LEATHERWORKING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_ENGINEERING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_ENGINEERING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_BLACKSMITHING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_BLACKSMITHING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_ALCHEMY) && RandomItemMgr::IsUsedBySkill(proto, SKILL_ALCHEMY))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_ENCHANTING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_ENCHANTING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_FISHING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_FISHING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_FIRST_AID) && RandomItemMgr::IsUsedBySkill(proto, SKILL_FIRST_AID))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_COOKING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_COOKING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_JEWELCRAFTING) && RandomItemMgr::IsUsedBySkill(proto, SKILL_JEWELCRAFTING))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_INSCRIPTION) && RandomItemMgr::IsUsedBySkill(proto, SKILL_INSCRIPTION))
            {
                return true;
            }
            if (IsToMillOrProspect(proto))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_MINING) && (RandomItemMgr::IsUsedBySkill(proto, SKILL_MINING) ||
                                                  RandomItemMgr::IsUsedBySkill(proto, SKILL_BLACKSMITHING) ||
                                                  RandomItemMgr::IsUsedBySkill(proto, SKILL_JEWELCRAFTING) ||
                                                  RandomItemMgr::IsUsedBySkill(proto, SKILL_ENGINEERING)))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_SKINNING) && (RandomItemMgr::IsUsedBySkill(proto, SKILL_SKINNING) ||
                                                    RandomItemMgr::IsUsedBySkill(proto, SKILL_LEATHERWORKING)))
            {
                return true;
            }
            if (botAI->HasSkill(SKILL_HERBALISM) && (RandomItemMgr::IsUsedBySkill(proto, SKILL_HERBALISM) ||
                                                     RandomItemMgr::IsUsedBySkill(proto, SKILL_ALCHEMY)))
            {
                return true;
            }

            return false;
        }
        case ITEM_CLASS_RECIPE:
        {
            if (bot->HasSpell(GetRecipeSpell(proto)))
            {
                break;
            }

            switch (proto->SubClass)
            {
                case ITEM_SUBCLASS_LEATHERWORKING_PATTERN:
                    return botAI->HasSkill(SKILL_LEATHERWORKING);
                case ITEM_SUBCLASS_TAILORING_PATTERN:
                    return botAI->HasSkill(SKILL_TAILORING);
                case ITEM_SUBCLASS_ENGINEERING_SCHEMATIC:
                    return botAI->HasSkill(SKILL_ENGINEERING);
                case ITEM_SUBCLASS_BLACKSMITHING:
                    return botAI->HasSkill(SKILL_BLACKSMITHING);
                case ITEM_SUBCLASS_COOKING_RECIPE:
                    return botAI->HasSkill(SKILL_COOKING);
                case ITEM_SUBCLASS_ALCHEMY_RECIPE:
                    return botAI->HasSkill(SKILL_ALCHEMY);
                case ITEM_SUBCLASS_FIRST_AID_MANUAL:
                    return botAI->HasSkill(SKILL_FIRST_AID);
                case ITEM_SUBCLASS_ENCHANTING_FORMULA:
                    return botAI->HasSkill(SKILL_ENCHANTING);
                case ITEM_SUBCLASS_FISHING_MANUAL:
                    return botAI->HasSkill(SKILL_FISHING);
                case ITEM_SUBCLASS_JEWELCRAFTING_RECIPE:
                    return botAI->HasSkill(SKILL_JEWELCRAFTING);
                default:
                    // The techniques of an inscriber have no kind of their own.
                    return proto->RequiredSkill && botAI->HasSkill(SkillType(proto->RequiredSkill));
            }
        }
    }

    return false;
}

namespace
{
// Crafting chains can be cyclic: Remember which items are already being evaluated
// further up the stack and stop as soon as a cycle closes.
thread_local std::unordered_set<uint32> itemsBeingEvaluated;

/// Keeps the question "what is this item good for" from asking itself without an end.
class UsefullSpellRecursionGuard
{
public:
    /// `itemId`: the item about which somebody asks.
    explicit UsefullSpellRecursionGuard(uint32 itemId)
        : _itemId(itemId), _entered(itemsBeingEvaluated.insert(itemId).second)
    {
    }

    /// The question about this item is over.
    ~UsefullSpellRecursionGuard()
    {
        if (_entered)
        {
            itemsBeingEvaluated.erase(_itemId);
        }
    }

    /// It cannot be copied.
    UsefullSpellRecursionGuard(UsefullSpellRecursionGuard const&) = delete;
    /// It cannot be assigned.
    UsefullSpellRecursionGuard& operator=(UsefullSpellRecursionGuard const&) = delete;

    /// Is this the first question about this item?
    bool Entered() const { return _entered; }

private:
    uint32 _itemId;
    bool _entered;
};
}

bool ItemUsageValue::IsItemNeededForUsefullSpell(ItemTemplate const* proto, bool checkAllReagents)
{
    UsefullSpellRecursionGuard guard(proto->ItemId);
    if (!guard.Entered())
    {
        return false;
    }

    for (auto spellId : SpellsUsingItem(proto->ItemId, bot))
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
        {
            continue;
        }

        if (checkAllReagents && !HasItemsNeededForSpell(spellId, proto))
        {
            continue;
        }

        // Class spells consume reagents without creating items; generic profession spells
        // must not make every trainer recipe's reagent worth hoarding.
        if (IsClassSpell(spellInfo))
        {
            return true;
        }

        if (SpellGivesSkillUp(spellId, bot))
        {
            return true;
        }

        uint32 newItemId = spellInfo->Effects[EFFECT_0].ItemType;
        if (newItemId && newItemId != proto->ItemId)
        {
            ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", newItemId);

            if (usage != ITEM_USAGE_REPLACE && usage != ITEM_USAGE_EQUIP && usage != ITEM_USAGE_AMMO &&
                usage != ITEM_USAGE_QUEST && usage != ITEM_USAGE_SKILL && usage != ITEM_USAGE_USE)
            {
                continue;
            }

            return true;
        }
    }

    return false;
}

bool ItemUsageValue::IsItemNeededForClassSpell(ItemTemplate const* proto)
{
    for (uint32 spellId : SpellsUsingItem(proto->ItemId, bot))
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (spellInfo && IsClassSpell(spellInfo))
        {
            return true;
        }
    }

    return false;
}

/// The spell of an item that puts something on a weapon for some time, or nullptr.
static SpellInfo const* GetTemporaryEnchantSpell(ItemTemplate const* proto)
{
    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
    {
        uint32 spellId = proto->Spells[i].SpellId;
        if (!spellId)
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
        {
            continue;
        }

        for (uint8 j = 0; j < MAX_SPELL_EFFECTS; ++j)
        {
            if (spellInfo->Effects[j].Effect == SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY)
            {
                return spellInfo;
            }
        }
    }

    return nullptr;
}

/// True for rogue poisons: their temporary enchant spell is the rogue family and carries a
/// per-poison family flag (stones/oils share the subclass but use family-less spells).
static bool IsRoguePoison(ItemTemplate const* proto)
{
    if (proto->SubClass != ITEM_SUBCLASS_CONSUMABLE_OTHER)
    {
        return false;
    }

    SpellInfo const* useSpell = GetTemporaryEnchantSpell(proto);
    return useSpell && useSpell->SpellFamilyName == SPELLFAMILY_ROGUE && !useSpell->SpellFamilyFlags.IsEqual(0, 0, 0);
}

bool ItemUsageValue::IsTemporaryWeaponEnchantment(ItemTemplate const* proto)
{
    return GetTemporaryEnchantSpell(proto) != nullptr;
}

bool ItemUsageValue::IsBestPoison(ItemTemplate const* proto)
{
    // Family comes from the use spell's SpellFamilyFlags (per poison type), not item ids.
    if (!IsRoguePoison(proto))
    {
        return false;
    }

    SpellInfo const* useSpell = GetTemporaryEnchantSpell(proto);

    // Keep only the highest-item-level poison per family (one family per weapon); lower ranks
    // fall through to VENDOR/AH.
    for (Item* item : botAI->GetInventoryItems())
    {
        ItemTemplate const* other = item->GetTemplate();
        if (!other || other->ItemId == proto->ItemId)
        {
            continue;
        }
        if (!IsRoguePoison(other))
        {
            continue;
        }

        // Unusable higher ranks (level or class restriction) must not block a usable lower rank.
        if (bot->CanUseItem(other) != EQUIP_ERR_OK)
        {
            continue;
        }

        SpellInfo const* otherUseSpell = GetTemporaryEnchantSpell(other);
        if (otherUseSpell && otherUseSpell->SpellFamilyFlags == useSpell->SpellFamilyFlags &&
            other->ItemLevel > proto->ItemLevel)
        {
            return false;
        }
    }

    return true;
}

bool ItemUsageValue::HasItemsNeededForSpell(uint32 spellId, ItemTemplate const* proto)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; i++)
    {
        // Same validity check Spell::CheckItems uses: invalid/sentinel reagent ids are skipped.
        if (spellInfo->Reagent[i] <= 0)
        {
            continue;
        }

        if (proto && proto->ItemId == uint32(spellInfo->Reagent[i]) &&
            spellInfo->ReagentCount[i] == 1)  // If we only need 1 item then current item does not need to be
                                              // checked since we are looting/buying or already have it.
        {
            continue;
        }

        ItemTemplate const* reqProto = sObjectMgr->GetItemTemplate(spellInfo->Reagent[i]);
        if (!reqProto)
        {
            continue;
        }

        uint32 count = AI_VALUE2(uint32, "item count", reqProto->Name1);

        if (count < spellInfo->ReagentCount[i])
        {
            return false;
        }
    }

    return true;
}

Item* ItemUsageValue::CurrentItem(ItemTemplate const* proto)
{
    Item* bestItem = nullptr;
    std::vector<Item*> found = AI_VALUE2(std::vector<Item*>, "inventory items", chat->FormatItem(proto));
    for (auto item : found)
    {
        if (bestItem && item->GetUInt32Value(ITEM_FIELD_DURABILITY) < bestItem->GetUInt32Value(ITEM_FIELD_DURABILITY))
        {
            continue;
        }

        if (bestItem && item->GetCount() < bestItem->GetCount())
        {
            continue;
        }

        bestItem = item;
    }

    return bestItem;
}

float ItemUsageValue::CurrentStacks(ItemTemplate const* proto)
{
    uint32 maxStack = proto->GetMaxStackSize();

    std::vector<Item*> found = AI_VALUE2(std::vector<Item*>, "inventory items", chat->FormatItem(proto));

    float itemCount = 0;

    for (auto stack : found)
    {
        itemCount += stack->GetCount();
    }

    return itemCount / maxStack;
}

float ItemUsageValue::BetterStacks(ItemTemplate const* proto, std::string const itemType)
{
    std::vector<Item*> items = AI_VALUE2(std::vector<Item*>, "inventory items", itemType);

    float stacks = 0;

    for (auto& otherItem : items)
    {
        ItemTemplate const* otherProto = otherItem->GetTemplate();

        if (otherProto->Class != proto->Class || otherProto->SubClass != proto->SubClass)
        {
            continue;
        }

        if (otherProto->ItemLevel < proto->ItemLevel)
        {
            continue;
        }

        if (otherProto->ItemId == proto->ItemId)
        {
            continue;
        }

        stacks += CurrentStacks(otherProto);
    }

    return stacks;
}

bool ItemUsageValue::IsClassSpell(SpellInfo const* spellInfo)
{
    if (spellInfo->SpellFamilyName != SPELLFAMILY_GENERIC)
    {
        return true;
    }

    // Inferno has no spell family, so fall back to its class skill line.
    SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellInfo->Id);
    for (auto itr = bounds.first; itr != bounds.second; ++itr)
    {
        SkillLineEntry const* skillLine = sSkillLineStore.LookupEntry(itr->second->SkillLine);
        if (skillLine && skillLine->categoryId == SKILL_CATEGORY_CLASS && itr->second->ClassMask)
        {
            return true;
        }
    }

    return false;
}

bool ItemUsageValue::IsFreeSupply(PlayerbotAI* botAI, ItemTemplate const* proto, ItemUsage usage)
{
    bool const isSupply = usage == ITEM_USAGE_USE || usage == ITEM_USAGE_AMMO ||
                          (usage == ITEM_USAGE_SKILL && proto->Class != ITEM_CLASS_RECIPE);
    return isSupply && SpellToCraftValue::IsFreeCrafter(botAI);
}

std::vector<uint32> ItemUsageValue::SpellsUsingItem(uint32 itemId, Player* bot)
{
    std::vector<uint32> retSpells;

    PlayerSpellMap const& spellMap = bot->GetSpellMap();

    for (auto& spell : spellMap)
    {
        uint32 spellId = spell.first;

        if (spell.second->State == PLAYERSPELL_REMOVED || !spell.second->Active)
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
        {
            continue;
        }

        bool usesItem = false;
        for (uint8 i = 0; i < MAX_SPELL_REAGENTS && !usesItem; i++)
        {
            usesItem = spellInfo->ReagentCount[i] > 0 && uint32(spellInfo->Reagent[i]) == itemId;
        }

        if (!usesItem)
        {
            continue;
        }

        // Skip only spells the server itself will not charge reagents for (Glyph of Renewed Life);
        // SPELL_ATTR_PASSIVE alone does not mean the reagent is unused.
        if (bot->CanNoReagentCast(spellInfo))
        {
            continue;
        }

        // Profession spells are generic-family; only those that make or enchant an item count.
        // Class spells (poisons, oils, water walking, ...) consume reagents without creating items.
        SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
        if (!ItemSourceMgr::MakesItem(effect) && effect.Effect != SPELL_EFFECT_ENCHANT_ITEM && !IsClassSpell(spellInfo))
        {
            continue;
        }

        retSpells.push_back(spellId);
    }

    return retSpells;
}

/// How likely it is that the skill goes up, by the colour of the recipe.
inline int32 SkillGainChance(uint32 SkillValue, uint32 GrayLevel, uint32 GreenLevel, uint32 YellowLevel)
{
    if (SkillValue >= GrayLevel)
    {
        return sWorld->getIntConfig(CONFIG_SKILL_CHANCE_GREY) * 10;
    }

    if (SkillValue >= GreenLevel)
    {
        return sWorld->getIntConfig(CONFIG_SKILL_CHANCE_GREEN) * 10;
    }

    if (SkillValue >= YellowLevel)
    {
        return sWorld->getIntConfig(CONFIG_SKILL_CHANCE_YELLOW) * 10;
    }

    return sWorld->getIntConfig(CONFIG_SKILL_CHANCE_ORANGE) * 10;
}

bool ItemUsageValue::SpellGivesSkillUp(uint32 spellId, Player* bot)
{
    SkillLineAbilityMapBounds bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellId);

    for (SkillLineAbilityMap::const_iterator _spell_idx = bounds.first; _spell_idx != bounds.second; ++_spell_idx)
    {
        SkillLineAbilityEntry const* skill = _spell_idx->second;
        if (skill->SkillLine)
        {
            uint32 SkillValue = bot->GetPureSkillValue(skill->SkillLine);
            // First a trainer has to teach the next rank.
            if (SkillValue >= bot->GetPureMaxSkillValue(skill->SkillLine))
            {
                continue;
            }

            if (SkillGainChance(SkillValue, skill->TrivialSkillLineRankHigh,
                                (skill->TrivialSkillLineRankHigh + skill->TrivialSkillLineRankLow) / 2,
                                skill->TrivialSkillLineRankLow) > 0)
            {
                return true;
            }
        }
    }

    return false;
}

std::string const ItemUsageValue::GetConsumableType(ItemTemplate const* proto, bool hasMana)
{
    std::string const foodType = "";

    if ((proto->SubClass == ITEM_SUBCLASS_CONSUMABLE || proto->SubClass == ITEM_SUBCLASS_FOOD))
    {
        if (proto->Spells[0].SpellCategory == 11)
        {
            return "food";
        }
        else if (proto->Spells[0].SpellCategory == 59 && hasMana)
        {
            return "drink";
        }
    }

    if (proto->SubClass == ITEM_SUBCLASS_POTION || proto->SubClass == ITEM_SUBCLASS_FLASK)
    {
        for (int j = 0; j < MAX_ITEM_PROTO_SPELLS; j++)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(proto->Spells[j].SpellId);
            if (spellInfo)
            {
                for (int i = 0; i < 3; i++)
                {
                    if (spellInfo->Effects[i].Effect == SPELL_EFFECT_ENERGIZE && hasMana)
                    {
                        return "mana potion";
                    }

                    if (spellInfo->Effects[i].Effect == SPELL_EFFECT_HEAL)
                    {
                        return "healing potion";
                    }
                }
            }
        }
    }

    if (proto->SubClass == ITEM_SUBCLASS_BANDAGE)
    {
        return "bandage";
    }

    return "";
}

ItemUsage ItemUpgradeValue::Calculate()
{
    ParsedItemUsage parsed = GetItemIdFromQualifier();
    uint32 itemId = parsed.itemId;
    uint32 randomPropertyId = parsed.randomPropertyId;
    if (!itemId)
    {
        return ITEM_USAGE_NONE;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto)
    {
        return ITEM_USAGE_NONE;
    }

    ItemUsage equip = QueryItemUsageForEquip(proto, randomPropertyId);
    if (equip != ITEM_USAGE_NONE)
    {
        return equip;
    }

    if (proto->Class == ITEM_CLASS_PROJECTILE && bot->CanUseItem(proto) == EQUIP_ERR_OK)
    {
        return QueryItemUsageForAmmo(proto);
    }

    return ITEM_USAGE_NONE;
}
