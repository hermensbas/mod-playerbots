/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "EquipAction.h"
#include "Event.h"
#include "ItemCountValue.h"
#include "ItemPackets.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "StatsWeightCalculator.h"
#include <algorithm>
#include <functional>
#include <set>
#include <utility>

bool EquipAction::Execute(Event event)
{
    std::string text = event.getParam();
    if (text == "?")
    {
        TellItems();
        return true;
    }

    uint8 slot = NULL_SLOT;
    if (text.starts_with("mh "))
    {
        slot = EQUIPMENT_SLOT_MAINHAND;
    }
    else if (text.starts_with("oh "))
    {
        slot = EQUIPMENT_SLOT_OFFHAND;
    }

    if (slot != NULL_SLOT)
    {
        text.erase(0, 3);
    }

    ItemIds const ids = chat->parseItems(text);
    if (ids.empty() || slot != NULL_SLOT)
    {
        EquipByName(text, slot);
    }
    else
    {
        EquipItems(ids, /*isOrder*/ true);
    }

    return true;
}

void EquipAction::TellItems()
{
    std::string text;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        if (Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            text += (text.empty() ? "" : " ") + chat->FormatItem(item->GetTemplate());
            // A message has room for a few links.
            if (constexpr std::size_t MAX_LENGTH = 180; text.size() > MAX_LENGTH)
            {
                botAI->TellMasterNoFacing(text);
                text.clear();
            }
        }
    }

    if (!text.empty())
    {
        botAI->TellMasterNoFacing(text);
    }
}

void EquipAction::EquipByName(std::string const& name, uint8 slot)
{
    std::vector<Item*> items = parseItems(name, ITERATE_ITEMS_IN_BAGS);
    std::ranges::stable_sort(items, std::greater(), [](Item const* item) { return item->GetTemplate()->ItemLevel; });
    std::set<uint16> places;
    ItemIds ordered;
    for (Item* item : items)
    {
        uint16 place = 0;
        if (bot->CanEquipItem(slot, place, item, true) != EQUIP_ERR_OK)
        {
            continue;
        }

        // The second ring goes on the other finger.
        if (uint8 const chosen = slot == NULL_SLOT ? ChooseSlot(item, ordered) : slot; chosen != NULL_SLOT)
        {
            place = chosen;
        }

        if (!places.insert(place).second)
        {
            continue;
        }

        ordered.insert(item->GetEntry());
        if (slot == NULL_SLOT)
        {
            EquipItem(item, &ordered);
        }
        else
        {
            EquipInSlot(item, slot);
        }
    }

    if (places.empty())
    {
        botAI->TellError("I have nothing in my bags to equip for this");
    }
}

void EquipAction::EquipInSlot(Item* item, uint8 slot)
{
    WorldPacket packet(CMSG_AUTOEQUIP_ITEM_SLOT, 9);
    packet << item->GetGUID() << slot;
    WorldPackets::Item::AutoEquipItemSlot request(std::move(packet));
    request.Read();
    std::string const name = chat->FormatItem(item->GetTemplate());
    bot->GetSession()->HandleAutoEquipItemSlotOpcode(request);
    botAI->TellMaster("Equipping " + name);
}

void EquipAction::EquipItems(ItemIds ids, bool isOrder)
{
    for (ItemIds::iterator i = ids.begin(); i != ids.end(); i++)
    {
        FindItemByIdVisitor visitor(*i);
        EquipItem(&visitor, isOrder ? &ids : nullptr);
    }
}

float EquipAction::GetWornScore(uint8 slot)
{
    Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
    if (!item || item->IsBroken())
    {
        return 0.0f;
    }

    StatsWeightCalculator calculator(bot);
    calculator.SetItemSetBonus(false);
    calculator.SetOverflowPenalty(false);
    return calculator.CalculateItem(item->GetEntry(), item->GetItemRandomPropertyId());
}

uint8 EquipAction::ChooseSlot(Item* item, ItemIds const& ordered)
{
    ItemTemplate const* proto = item->GetTemplate();
    uint8 const first = botAI->FindEquipSlot(proto, NULL_SLOT, true);
    bool const isPair = first == EQUIPMENT_SLOT_FINGER1 || first == EQUIPMENT_SLOT_TRINKET1 ||
                        (first == EQUIPMENT_SLOT_MAINHAND && bot->CanDualWield());
    uint8 const second = first + 1;
    uint16 place = 0;
    if (!isPair || bot->CanEquipItem(second, place, item, true) != EQUIP_ERR_OK)
    {
        return first;
    }

    if (bot->CanEquipItem(first, place, item, true) != EQUIP_ERR_OK)
    {
        return second;
    }

    Item const* const worn[] = {bot->GetItemByPos(INVENTORY_SLOT_BAG_0, first),
                                bot->GetItemByPos(INVENTORY_SLOT_BAG_0, second)};
    if (!worn[0] || !worn[1])
    {
        return worn[0] ? second : first;
    }

    bool const isOrdered[] = {ordered.contains(worn[0]->GetEntry()), ordered.contains(worn[1]->GetEntry())};
    if (isOrdered[0] != isOrdered[1])
    {
        return isOrdered[0] ? second : first;
    }

    return GetWornScore(first) > GetWornScore(second) ? second : first;
}

// Return bagslot with smalest bag.
uint8 EquipAction::GetSmallestBagSlot()
{
    int8 curBag = 0;
    uint32 curSlots = 0;
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
    {
        Bag const* const pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, bag);
        if (pBag)
        {
            if (pBag->GetTemplate()->Class == ITEM_CLASS_QUIVER)
            {
                continue;
            }

            if (curBag > 0 && curSlots < pBag->GetBagSize())
            {
                continue;
            }

            curBag = bag;
            curSlots = pBag->GetBagSize();
        }
        else
        {
            return bag;
        }
    }

    return curBag;
}

void EquipAction::EquipItem(FindItemVisitor* visitor, ItemIds const* ordered)
{
    IterateItems(visitor);
    std::vector<Item*> items = visitor->GetResult();
    if (!items.empty())
    {
        EquipItem(*items.begin(), ordered);
    }
}

void EquipAction::EquipItem(Item* item, ItemIds const* ordered)
{
    uint8 bagIndex = item->GetBagSlot();
    uint8 slot = item->GetSlot();
    ItemTemplate const* itemProto = item->GetTemplate();
    uint32 itemId = itemProto->ItemId;
    uint8 invType = itemProto->InventoryType;
    if (invType == INVTYPE_NON_EQUIP)
    {
        botAI->TellError("I cannot equip " + chat->FormatItem(itemProto));
        return;
    }

    // Handle ammunition separately
    if (invType == INVTYPE_AMMO)
    {
        bot->SetAmmo(itemId);
        std::ostringstream out;
        out << "equipping " << chat->FormatItem(itemProto);
        botAI->TellMaster(out);
        return;
    }

    // Handle bags first
    bool equippedBag = false;
    if (itemProto->Class == ITEM_CLASS_CONTAINER)
    {
        // Attempt to equip as a bag
        uint8 newBagSlot = GetSmallestBagSlot();

        // The core does not swap a bag with the one that it lies in, so first to the backpack (cmangos). Always to its
        // first place, also a full backpack works then: what lies there takes the place of the new bag.
        if (newBagSlot > 0 && bagIndex == newBagSlot)
        {
            bot->SwapItem(item->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_ITEM_START);
            bagIndex = item->GetBagSlot();
            if (bagIndex == newBagSlot)
            {
                return;
            }

            slot = item->GetSlot();
        }

        if (newBagSlot > 0)
        {
            uint16 src = ((bagIndex << 8) | slot);
            uint16 dst = ((INVENTORY_SLOT_BAG_0 << 8) | newBagSlot);
            bot->SwapItem(src, dst);
            equippedBag = true;
        }
    }

    // If we didn't equip as a bag, try to equip as gear
    if (!equippedBag)
    {
        // Ranged weapons aren't handled by the rest of the weapon equip logic
        // Handle them early here to avoid issues.
        if (invType == INVTYPE_RANGED || invType == INVTYPE_THROWN || invType == INVTYPE_RANGEDRIGHT)
        {
            WorldPacket packet(CMSG_AUTOEQUIP_ITEM_SLOT, 2);
            ObjectGuid itemguid = item->GetGUID();
            packet << itemguid << uint8(EQUIPMENT_SLOT_RANGED);

            WorldPackets::Item::AutoEquipItemSlot nicePacket(std::move(packet));
            nicePacket.Read();
            bot->GetSession()->HandleAutoEquipItemSlotOpcode(nicePacket);

            std::ostringstream out;
            out << "Equipping " << chat->FormatItem(itemProto) << " in ranged slot";
            botAI->TellMaster(out);
            return;
        }

        // As in cmangos: what the player orders goes on, however bad it is.
        bool const isOrder = ordered && itemProto->Class != ITEM_CLASS_QUIVER;
        if (uint8 const slot = isOrder ? ChooseSlot(item, *ordered) : NULL_SLOT; slot != NULL_SLOT)
        {
            if (!item->IsEquipped())
            {
                EquipInSlot(item, slot);
            }

            return;
        }

        uint8 dstSlot = botAI->FindEquipSlot(itemProto, NULL_SLOT, true);
        if (itemProto->Class == ITEM_CLASS_QUIVER)
        {
            if (Bag* quiver = ItemUsageValue::GetEquippedQuiver(bot))
            {
                dstSlot = quiver->GetSlot();  // only one quiver can be equipped
            }
        }

        // Check if the item is a weapon and whether the bot can dual wield or use Titan Grip
        bool isWeapon = (itemProto->Class == ITEM_CLASS_WEAPON);
        bool canTitanGrip = bot->CanTitanGrip();
        bool canDualWield = bot->CanDualWield();

        bool isTwoHander = (invType == INVTYPE_2HWEAPON);
        bool isValidTGWeapon = false;
        if (canTitanGrip && isTwoHander)
        {
            // Titan Grip-valid 2H weapon subclasses: Axe2, Mace2, Sword2
            isValidTGWeapon = (itemProto->SubClass == ITEM_SUBCLASS_WEAPON_AXE2 ||
                               itemProto->SubClass == ITEM_SUBCLASS_WEAPON_MACE2 ||
                               itemProto->SubClass == ITEM_SUBCLASS_WEAPON_SWORD2);
        }

        // Check if the main hand currently has a 2H weapon equipped
        Item* currentMHItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        bool have2HWeaponEquipped = (currentMHItem && currentMHItem->GetTemplate()->InventoryType == INVTYPE_2HWEAPON);

        // bool canDualWieldOrTG = (canDualWield || (canTitanGrip && isTwoHander));
        bool canDualWieldOrTG = (canDualWield || isTwoHander);

        // If this is a weapon and we can dual wield or Titan Grip, check if we can improve main/off-hand setup
        if (isWeapon && canDualWieldOrTG)
        {
            // Fetch current main hand and offhand items
            Item* mainHandItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
            Item* offHandItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);

            // Set up the stats calculator once and reuse results for performance
            StatsWeightCalculator calculator(bot);
            calculator.SetItemSetBonus(false);
            calculator.SetOverflowPenalty(false);

            // Calculate item scores once and store them
            float newItemScore = calculator.CalculateItem(itemId, item->GetItemRandomPropertyId());
            float const mainHandScore = GetWornScore(EQUIPMENT_SLOT_MAINHAND);
            float const offHandScore = GetWornScore(EQUIPMENT_SLOT_OFFHAND);

            // Determine where this weapon can go
            bool canGoMain = (invType == INVTYPE_WEAPON || invType == INVTYPE_WEAPONMAINHAND || isTwoHander);

            bool canTGOff = false;
            if (canTitanGrip && isTwoHander && isValidTGWeapon)
            {
                canTGOff = true;
            }

            bool canGoOff = (invType == INVTYPE_WEAPON || invType == INVTYPE_WEAPONOFFHAND || canTGOff);

            // Check if the main hand item can go to offhand if needed
            bool mainHandCanGoOff = false;
            if (mainHandItem)
            {
                ItemTemplate const* mhProto = mainHandItem->GetTemplate();
                bool mhIsValidTG = false;
                if (canTitanGrip && mhProto->InventoryType == INVTYPE_2HWEAPON)
                {
                    mhIsValidTG = (mhProto->SubClass == ITEM_SUBCLASS_WEAPON_AXE2 ||
                                   mhProto->SubClass == ITEM_SUBCLASS_WEAPON_MACE2 ||
                                   mhProto->SubClass == ITEM_SUBCLASS_WEAPON_SWORD2);
                }

                mainHandCanGoOff =
                    (mhProto->InventoryType == INVTYPE_WEAPON || mhProto->InventoryType == INVTYPE_WEAPONOFFHAND ||
                     (mhProto->InventoryType == INVTYPE_2HWEAPON && mhIsValidTG));
            }

            // Priority 1: Replace main hand if the new weapon is strictly better
            // and if conditions allow (e.g. no conflicting 2H logic)
            bool betterThanMH = (newItemScore > mainHandScore);
            // If a one-handed weapon is better, we can still use it instead of a two-handed weapon
            bool mhConditionOK =
                (invType != INVTYPE_2HWEAPON || (isTwoHander && !canTitanGrip) || (canTitanGrip && isValidTGWeapon));

            if (canGoMain && betterThanMH && mhConditionOK)
            {
                // Equip new weapon in main hand
                {
                    WorldPacket eqPacket(CMSG_AUTOEQUIP_ITEM_SLOT, 2);
                    ObjectGuid newItemGuid = item->GetGUID();
                    eqPacket << newItemGuid << uint8(EQUIPMENT_SLOT_MAINHAND);
                    WorldPackets::Item::AutoEquipItemSlot nicePacket(std::move(eqPacket));
                    nicePacket.Read();
                    bot->GetSession()->HandleAutoEquipItemSlotOpcode(nicePacket);
                }

                // Try moving old main hand weapon to offhand if beneficial
                if (mainHandItem && mainHandCanGoOff && (!offHandItem || mainHandScore > offHandScore))
                {
                    ItemTemplate const* oldMHProto = mainHandItem->GetTemplate();

                    WorldPacket offhandPacket(CMSG_AUTOEQUIP_ITEM_SLOT, 2);
                    ObjectGuid oldMHGuid = mainHandItem->GetGUID();
                    offhandPacket << oldMHGuid << uint8(EQUIPMENT_SLOT_OFFHAND);
                    WorldPackets::Item::AutoEquipItemSlot nicePacket(std::move(offhandPacket));
                    nicePacket.Read();
                    bot->GetSession()->HandleAutoEquipItemSlotOpcode(nicePacket);

                    std::ostringstream moveMsg;
                    moveMsg << "Main hand upgrade found. Moving " << chat->FormatItem(oldMHProto) << " to offhand";
                    botAI->TellMaster(moveMsg);
                }

                std::ostringstream out;
                out << "Equipping " << chat->FormatItem(itemProto) << " in main hand";
                botAI->TellMaster(out);
                return;
            }

            // Priority 2: If not better than main hand, check if better than offhand
            else if (canGoOff && newItemScore > offHandScore)
            {
                // Equip in offhand
                WorldPacket eqPacket(CMSG_AUTOEQUIP_ITEM_SLOT, 2);
                ObjectGuid newItemGuid = item->GetGUID();
                eqPacket << newItemGuid << uint8(EQUIPMENT_SLOT_OFFHAND);
                WorldPackets::Item::AutoEquipItemSlot nicePacket(std::move(eqPacket));
                nicePacket.Read();
                bot->GetSession()->HandleAutoEquipItemSlotOpcode(nicePacket);

                std::ostringstream out;
                out << "Equipping " << chat->FormatItem(itemProto) << " in offhand";
                botAI->TellMaster(out);
                return;
            }
            else
            {
                // No improvement, do nothing
                return;
            }
        }

        // If not a special dual-wield/TG scenario or no improvement found, fall back to original logic
        if (dstSlot == EQUIPMENT_SLOT_FINGER1 || dstSlot == EQUIPMENT_SLOT_TRINKET1 ||
            (dstSlot == EQUIPMENT_SLOT_MAINHAND && canDualWield &&
             ((invType != INVTYPE_2HWEAPON && !have2HWeaponEquipped) || (canTitanGrip && isValidTGWeapon))))
        {
            // Handle ring/trinket dual-slot logic
            Item* const equippedItems[2] = {bot->GetItemByPos(INVENTORY_SLOT_BAG_0, dstSlot),
                                            bot->GetItemByPos(INVENTORY_SLOT_BAG_0, dstSlot + 1)};

            if (equippedItems[0])
            {
                if (equippedItems[1])
                {
                    // Both slots are full - pick the worst item to replace, but only if new item is better
                    StatsWeightCalculator calc(bot);
                    calc.SetItemSetBonus(false);
                    calc.SetOverflowPenalty(false);

                    // Calculate new item score with random properties
                    int32 newItemRandomProp = item->GetItemRandomPropertyId();
                    float newItemScore = calc.CalculateItem(itemId, newItemRandomProp);

                    float const firstItemScore = GetWornScore(dstSlot);
                    float const secondItemScore = GetWornScore(dstSlot + 1);

                    // Determine which slot (if any) should be replaced
                    bool betterThanFirst = newItemScore > firstItemScore;
                    bool betterThanSecond = newItemScore > secondItemScore;

                    // Early return if new item is not better than either equipped item
                    if (!betterThanFirst && !betterThanSecond)
                    {
                        return;
                    }

                    if (betterThanFirst && betterThanSecond)
                    {
                        // New item is better than both - replace the worse of the two equipped items
                        if (firstItemScore > secondItemScore)
                        {
                            dstSlot++;  // Replace second slot (worse)
                        }
                        // else: keep dstSlot as-is (replace first slot)
                    }
                    else if (betterThanSecond)
                    {
                        dstSlot++;  // Only better than second slot - replace it
                    }
                }
                else
                {
                    // Second slot empty, use it
                    dstSlot++;
                }
            }
        }

        // Equip the item in the chosen slot
        {
            WorldPacket packet(CMSG_AUTOEQUIP_ITEM_SLOT, 2);
            ObjectGuid itemguid = item->GetGUID();
            packet << itemguid << dstSlot;
            WorldPackets::Item::AutoEquipItemSlot nicePacket(std::move(packet));
            nicePacket.Read();
            bot->GetSession()->HandleAutoEquipItemSlotOpcode(nicePacket);
        }
    }

    std::ostringstream out;
    out << "Equipping " << chat->FormatItem(itemProto);
    botAI->TellMaster(out);
}

ItemIds EquipAction::SelectInventoryItemsToEquip()
{
    CollectItemsVisitor visitor;
    IterateItems(&visitor, ITERATE_ITEMS_IN_BAGS);

    ItemIds items;
    for (auto i = visitor.items.begin(); i != visitor.items.end(); ++i)
    {
        Item* item = *i;
        if (!item)
        {
            continue;
        }

        ItemTemplate const* itemTemplate = item->GetTemplate();
        if (!itemTemplate)
        {
            continue;
        }

        // TODO Expand to Glyphs and Gems, that can be placed in equipment
        // Pre-filter non-equipable items
        if (itemTemplate->InventoryType == INVTYPE_NON_EQUIP)
        {
            continue;
        }

        int32 randomProperty = item->GetItemRandomPropertyId();
        uint32 itemId = item->GetTemplate()->ItemId;
        std::string itemUsageParam;
        if (randomProperty != 0)
        {
            itemUsageParam = std::to_string(itemId) + "," + std::to_string(randomProperty);
        }
        else
        {
            itemUsageParam = std::to_string(itemId);
        }

        ItemUsage usage = AI_VALUE2(ItemUsage, "item upgrade", itemUsageParam);
        if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE || usage == ITEM_USAGE_BAD_EQUIP)
        {
            items.insert(itemId);
        }
    }
    return items;
}

bool EquipUpgradesPacketAction::Execute(Event event)
{
    if (!sPlayerbotAIConfig.AutoEquipUpgradeLoot && !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return false;
    }
    std::string const source = event.GetSource();
    if (source == "trade status")
    {
        WorldPacket p(event.getPacket());
        p.rpos(0);
        uint32 status;
        p >> status;

        if (status != TRADE_STATUS_TRADE_ACCEPT)
        {
            return false;
        }
    }

    else if (source == "item push result")
    {
        WorldPacket p(event.getPacket());
        p.rpos(0);
        ObjectGuid playerGuid;
        uint32 received, created, sendChatMessage, itemSlot, itemId;
        uint8 bagSlot;

        p >> playerGuid;
        p >> received;
        p >> created;
        p >> sendChatMessage;
        p >> bagSlot;
        p >> itemSlot;
        p >> itemId;

        ItemTemplate const* item = sObjectMgr->GetItemTemplate(itemId);
        if (item->InventoryType == INVTYPE_NON_EQUIP)
        {
            return false;
        }
    }

    // With nothing to put on, the bot does something else in this turn (cmangos).
    ItemIds items = SelectInventoryItemsToEquip();
    EquipItems(items);
    return !items.empty();
}

bool EquipUpgradeAction::Execute(Event /*event*/)
{
    ItemIds items = SelectInventoryItemsToEquip();
    EquipItems(items);
    return true;
}

// cmangos HunterEquipAmmoAction
bool EquipAmmoAction::Execute(Event /*event*/)
{
    ItemTemplate const* best = nullptr;
    for (Item const* item : parseItems("ammo", ITERATE_ITEMS_IN_BAGS))
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (bot->CanUseAmmo(proto->ItemId) == EQUIP_ERR_OK && (!best || proto->ItemLevel > best->ItemLevel))
        {
            best = proto;
        }
    }

    if (best)
    {
        bot->SetAmmo(best->ItemId);
    }
    else if (bot->getClass() == CLASS_HUNTER && botAI->HasCheat(BotCheatMask::item))
    {
        // The bot of a player keeps what is in its bags.
        PlayerbotFactory(bot, bot->GetLevel()).InitAmmo(/*destroysOld*/ sRandomPlayerbotMgr.IsRandomBot(bot));
    }

    return botAI->HasUsableAmmo();
}
