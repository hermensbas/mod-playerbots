/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BudgetValues.h"
#include "AhBot.h"
#include "DBCStores.h"
#include "Item.h"
#include "ItemUsageValue.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"

uint32 RepairCostValue::GetRepairCost(Item const* item, bool isFullCost)
{
    uint32 const maxDurability = item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
    uint32 const lostDurability =
        isFullCost ? maxDurability : maxDurability - item->GetUInt32Value(ITEM_FIELD_DURABILITY);
    if (!lostDurability)
    {
        return 0;
    }

    ItemTemplate const* proto = item->GetTemplate();
    DurabilityCostsEntry const* costs = sDurabilityCostsStore.LookupEntry(proto->ItemLevel);
    DurabilityQualityEntry const* quality = sDurabilityQualityStore.LookupEntry((proto->Quality + 1) * 2);
    if (!costs || !quality)
    {
        return 0;
    }

    uint32 const multiplier = costs->multiplier[ItemSubClassToDurabilityMultiplierId(proto->Class, proto->SubClass)];
    return uint32(lostDurability * multiplier * double(quality->quality_mod));
}

uint32 RepairCostValue::Calculate()
{
    uint32 totalCost = 0;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        if (Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            totalCost += GetRepairCost(item);
        }
    }

    return totalCost;
}

uint32 MaxGearRepairCostValue::Calculate()
{
    uint32 totalCost = 0;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        // Only the items that it wears, or that are damaged already.
        if (item && (slot < EQUIPMENT_SLOT_END || RepairCostValue::GetRepairCost(item)))
        {
            totalCost += RepairCostValue::GetRepairCost(item, true);
        }
    }

    return totalCost;
}

// cmangos: with a broken weapon the price of the weapon is enough reason to repair.
uint32 MinRepairCostValue::Calculate()
{
    for (uint8 const slot : {EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_RANGED, EQUIPMENT_SLOT_OFFHAND})
    {
        Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (item && item->IsBroken())
        {
            return RepairCostValue::GetRepairCost(item);
        }
    }

    return AI_VALUE(uint32, "repair cost");
}

uint32 TrainCostValue::Calculate()
{
    return GetCost(bot, Trainer::Type(stoi(getQualifier())));
}

uint32 TrainCostValue::GetCost(Player* bot, Trainer::Type type)
{
    uint32 totalCost = 0;
    // Several trainers teach the same.
    std::unordered_set<uint32> spells;
    for (std::vector<uint32> const& entries : PlayerbotFactory::GetTrainerGroups(bot))
    {
        Trainer::Trainer const* trainer = sObjectMgr->GetTrainer(entries.front());
        if (!trainer || trainer->GetTrainerType() != type)
        {
            continue;
        }

        for (Trainer::Spell const& spell : trainer->GetSpells())
        {
            if (PlayerbotFactory::CanLearnFrom(bot, trainer, spell) && spells.insert(spell.SpellId).second)
            {
                // Not in cmangos: for riding only the cheapest. Else the bot waits until it can also pay the 5,000 gold
                // for fast flying.
                if (type == Trainer::Type::Mount && totalCost)
                {
                    totalCost = std::min(totalCost, spell.MoneyCost);
                }
                else
                {
                    totalCost += spell.MoneyCost;
                }
            }
        }
    }

    return totalCost;
}

uint32 MoneyNeededForValue::Calculate()
{
    NeedMoneyFor needMoneyFor = NeedMoneyFor(stoi(getQualifier()));

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    AiObjectContext* context = botAI->GetAiObjectContext();

    uint32 moneyWanted = 0;

    uint32 level = bot->GetLevel();

    switch (needMoneyFor)
    {
        case NeedMoneyFor::none:
            moneyWanted = 0;
            break;
        case NeedMoneyFor::repair:
            moneyWanted = AI_VALUE(uint32, "max repair cost");
            break;
        case NeedMoneyFor::ammo:
            moneyWanted = (bot->getClass() == CLASS_HUNTER)
                              ? (level * level * level) / 10
                              : 0;  // Or level^3 (1s @ lvl10, 30s @ lvl30, 2g @ lvl60, 5g @ lvl80): Todo replace
                                    // (should be best ammo buyable x 8 stacks cost)
            break;
        case NeedMoneyFor::spells:
            moneyWanted = AI_VALUE2(uint32, "train cost", uint32(Trainer::Type::Class));
            break;
        case NeedMoneyFor::travel:
            moneyWanted =
                bot->isTaxiCheater()
                    ? 0
                    : 1500;  // 15s for traveling half a continent. Todo: Add better calculation (Should be ???)
            break;
        case NeedMoneyFor::gear:
            moneyWanted = level * level * level;  // Or level^3 (10s @ lvl10, 3g @ lvl30, 20g @ lvl60, 50g @ lvl80):
                                                  // Todo replace (Should be ~total cost of all >green gear equiped)
            break;
        case NeedMoneyFor::consumables:
            moneyWanted =
                (level * level * level) / 10;  // Or level^3 (1s @ lvl10, 30s @ lvl30, 2g @ lvl60, 5g @ lvl80): Todo
                                               // replace (Should be best food/drink x 2 stacks cost)
            break;
        case NeedMoneyFor::guild:
        {
            constexpr uint32 TABARD_LEVEL = 21;
            constexpr uint32 CHARTER_LEVEL = 11;
            if (!botAI->HasStrategy("guild", BOT_STATE_NON_COMBAT))
            {
                break;
            }

            if (bot->GetGuildId())
            {
                if (level >= TABARD_LEVEL && !AI_VALUE2(uint32, "item count", chat->FormatQItem(5976)))
                {
                    moneyWanted = 1 * GOLD;
                }
            }
            else if (level >= CHARTER_LEVEL && !AI_VALUE2(uint32, "item count", chat->FormatQItem(5863)))
            {
                moneyWanted = 10 * SILVER;
            }

            break;
        }
        case NeedMoneyFor::skilltraining:
            moneyWanted = AI_VALUE2(uint32, "train cost", uint32(Trainer::Type::Tradeskill));
            break;
        case NeedMoneyFor::mount:
        {
            // The next rank of riding, and the mount for it. cmangos also counts the mounts of all later ranks.
            constexpr uint32 PRICES[] = {1 * GOLD, 10 * GOLD, 50 * GOLD, 100 * GOLD};
            if (uint32 const training = AI_VALUE2(uint32, "train cost", uint32(Trainer::Type::Mount)))
            {
                moneyWanted = training + PRICES[std::min<uint32>(bot->GetPureSkillValue(SKILL_RIDING) / 75, 3)];
            }
            break;
        }
        case NeedMoneyFor::ah:
            // The deposits for all that it wants to sell, and the repair that has to come first.
            for (ItemUsage const usage : {ITEM_USAGE_AH, ITEM_USAGE_BROKEN_AH})
            {
                for (Item const* item :
                     AI_VALUE2(std::vector<Item*>, "inventory items", "usage " + std::to_string(usage)))
                {
                    moneyWanted += AhBot::GetDeposit(bot, item->GetTemplate(), item->GetCount()) +
                                   RepairCostValue::GetRepairCost(item);
                }
            }
            break;
        case NeedMoneyFor::tradeskill:
            moneyWanted = (level * level *
                           level);  // Or level^3 (10s @ lvl10, 3g @ lvl30, 20g @ lvl60, 50g @ lvl80): Todo replace
                                    // (Should be buyable reagents that combined allow crafting of usefull items)
            break;
        default:
            break;
    }

    return moneyWanted;
};

uint32 TotalMoneyNeededForValue::Calculate()
{
    NeedMoneyFor needMoneyFor = NeedMoneyFor(stoi(getQualifier()));

    uint32 moneyWanted = AI_VALUE2(uint32, "money needed for", (uint32)needMoneyFor);

    auto needPtr = std::find(saveMoneyFor.begin(), saveMoneyFor.end(), needMoneyFor);

    while (needPtr != saveMoneyFor.begin())
    {
        needPtr--;

        NeedMoneyFor alsoNeed = *needPtr;

        moneyWanted = moneyWanted + AI_VALUE2(uint32, "money needed for", (uint32)alsoNeed);
    }

    return moneyWanted;
}

uint32 FreeMoneyForValue::Calculate()
{
    uint32 money = bot->GetMoney();

    if (botAI->HasCheat(BotCheatMask::gold))
    {
        return 10000000;
    }

    if (IsRealPlayer(botAI->GetMaster()))
    {
        return money;
    }

    uint32 savedMoney = AI_VALUE2(uint32, "total money needed for", getQualifier()) -
                        AI_VALUE2(uint32, "money needed for", getQualifier());

    if (savedMoney > money)
    {
        return 0;
    }

    return money - savedMoney;
};

bool HasAllMoneyForValue::Calculate()
{
    if (botAI->HasCheat(BotCheatMask::gold))
    {
        return true;
    }

    char const* const need = IsRealPlayer(botAI->GetMaster()) ? "money needed for" : "total money needed for";
    return AI_VALUE2(uint32, need, getQualifier()) <= bot->GetMoney();
}

bool ShouldGetMoneyValue::Calculate()
{
    constexpr uint8 MIN_LEVEL = 7;
    return bot->GetLevel() >= MIN_LEVEL && !AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::ammo));
}
