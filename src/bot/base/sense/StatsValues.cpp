/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "StatsValues.h"
#include "AiObjectContext.h"
#include "Bag.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "ServerFacade.h"
#include <algorithm>

Unit* HealthValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 HealthValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return 100;
    }

    return (static_cast<float>(target->GetHealth()) / target->GetMaxHealth()) * 100;
}

Unit* IsDeadValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

bool IsDeadValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    return target->getDeathState() != DeathState::Alive;
}

bool PetIsDeadValue::Calculate()
{
    if ((bot->GetLevel() < 10 && bot->getClass() == CLASS_HUNTER) || bot->IsMounted())
    {
        return false;
    }

    if (Pet* pet = bot->GetPet())
    {
        return pet->getDeathState() != DeathState::Alive;
    }

    // cmangos asks the database in every turn, and the whole map waits for it. The core has the pets in memory.
    PetStable const* stable = bot->GetPetStable();
    PetStable::PetInfo const* info = stable ? Pet::GetLoadPetInfo(*stable, 0, 0, false).first : nullptr;
    return info && !info->Health;  // one that lives needs only a call
}

bool PetIsHappyValue::Calculate()
{
    return !bot->GetPet() || bot->GetPet()->GetHappinessState() == HAPPY;
}

Unit* RageValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 RageValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return 0;
    }

    return (target->GetPower(POWER_RAGE) / 10.0f);
}

Unit* EnergyValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 EnergyValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return 0;
    }

    return (static_cast<float>(target->GetPower(POWER_ENERGY)));
}

Unit* ManaValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 ManaValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return 100;
    }

    uint32 const maxMana = target->GetMaxPower(POWER_MANA);
    return maxMana ? (static_cast<float>(target->GetPower(POWER_MANA)) / maxMana) * 100 : 0;
}

Unit* HasManaValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

bool HasManaValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    constexpr uint32 PRIEST_SPIRIT_OF_REDEMPTION_SPELL_ID = 27827u;
    if (target->HasAura(PRIEST_SPIRIT_OF_REDEMPTION_SPELL_ID))
    {
        return false;
    }

    return target->GetPower(POWER_MANA);
}

Unit* ComboPointsValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 ComboPointsValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target || target->GetGUID() != bot->GetComboTargetGUID())
    {
        return 0;
    }

    return bot->GetComboPoints();
}

Unit* IsMountedValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

bool IsMountedValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    return target->IsMounted();
}

Unit* IsInCombatValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

bool IsInCombatValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    if (target->IsInCombat())
    {
        return true;
    }

    if (target == bot)
    {
        if (Group* group = bot->GetGroup())
        {
            Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
            for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
            {
                Player* member = ObjectAccessor::FindPlayer(itr->guid);
                if (!botAI->IsSafe(member) || member == bot)
                {
                    continue;
                }

                if (member->IsInCombat() && ServerFacade::instance().IsDistanceLessOrEqualThan(
                                                ServerFacade::instance().GetDistance2d(member, bot),
                                                PlayerbotAIConfig::Instance().ReactDistance))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

bool IsInCombatValue::EqualToLast(bool value)
{
    return value == lastValue;
}

/// In percent, of the slots of the backpack or the bank and its bags. Bags for one kind of item do not count.
static uint8 GetUsedSpace(Player* bot, uint8 slotStart, uint8 slotEnd, uint8 bagStart, uint8 bagEnd)
{
    uint32 used = 0;
    uint32 total = slotEnd - slotStart;
    for (uint8 slot = slotStart; slot < slotEnd; ++slot)
    {
        if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            ++used;
        }
    }

    for (uint8 slot = bagStart; slot < bagEnd; ++slot)
    {
        Bag const* bag = bot->GetBagByPos(slot);
        if (!bag || bag->GetTemplate()->Class != ITEM_CLASS_CONTAINER ||
            bag->GetTemplate()->SubClass != ITEM_SUBCLASS_CONTAINER)
        {
            continue;
        }

        total += bag->GetBagSize();
        used += bag->GetBagSize() - bag->GetFreeSlots();
    }

    return used * 100 / total;
}

uint8 BagSpaceValue::Calculate()
{
    return GetUsedSpace(bot, INVENTORY_SLOT_ITEM_START, INVENTORY_SLOT_ITEM_END, INVENTORY_SLOT_BAG_START,
                        INVENTORY_SLOT_BAG_END);
}

uint8 BankSpaceValue::Calculate()
{
    return GetUsedSpace(bot, BANK_SLOT_ITEM_START, BANK_SLOT_ITEM_END, BANK_SLOT_BAG_START, BANK_SLOT_BAG_END);
}

uint8 DurabilityValue::Calculate()
{
    uint32 totalMax = 0, total = 0;

    // Only what the bot wears (cmangos).
    for (int i = EQUIPMENT_SLOT_START; i < EQUIPMENT_SLOT_END; ++i)
    {
        uint16 pos = ((INVENTORY_SLOT_BAG_0 << 8) | i);
        Item* item = bot->GetItemByPos(pos);

        if (!item)
        {
            continue;
        }

        uint32 maxDurability = item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
        if (!maxDurability)
        {
            continue;
        }

        totalMax += maxDurability;

        uint32 curDurability = item->GetUInt32Value(ITEM_FIELD_DURABILITY);

        total += curDurability;
    }

    // Nothing that can break.
    if (!totalMax)
    {
        return 100;
    }

    return (static_cast<float>(total) / totalMax) * 100;
}

// Of the worst item that the bot wears or carries in its backpack.
uint8 LowestDurabilityValue::Calculate()
{
    uint32 lowest = 100;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        uint32 const maxDurability = item ? item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) : 0;
        if (maxDurability)
        {
            lowest = std::min(lowest, item->GetUInt32Value(ITEM_FIELD_DURABILITY) * 100 / maxDurability);
        }
    }

    return uint8(lowest);
}

Unit* SpeedValue::GetTarget()
{
    AiObjectContext* ctx = AiObject::context;
    return ctx->GetValue<Unit*>(qualifier)->Get();
}

uint8 SpeedValue::Calculate()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return 100;
    }

    return (uint8)(100.0f * target->GetSpeedRate(MOVE_RUN));
}

bool IsInGroupValue::Calculate()
{
    return bot->GetGroup();
}

bool ExperienceValue::EqualToLast(uint32 value)
{
    return value != lastValue;
}

uint32 ExperienceValue::Calculate()
{
    return bot->GetUInt32Value(PLAYER_XP);
}

ProgressValue::Snapshot ProgressValue::TakeSnapshot() const
{
    Snapshot snapshot;
    snapshot.xp = bot->GetUInt32Value(PLAYER_XP);
    snapshot.money = bot->GetMoney();
    snapshot.kills = botAI->progressKills;

    for (auto const& [questId, status] : bot->getQuestStatusMap())
    {
        for (uint16 const count : status.CreatureOrGOCount)
        {
            snapshot.questObjectives += count;
        }

        for (uint16 const count : status.ItemCount)
        {
            snapshot.questObjectives += count;
        }
    }

    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        if (Item const* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
        {
            snapshot.items += item->GetCount();
        }
    }

    for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
    {
        if (Bag const* bag = bot->GetBagByPos(bagSlot))
        {
            for (uint8 slot = 0; slot < bag->GetBagSize(); ++slot)
            {
                if (Item const* item = bag->GetItemByPos(slot))
                {
                    snapshot.items += item->GetCount();
                }
            }
        }
    }

    return snapshot;
}

uint32 ProgressValue::Calculate()
{
    Snapshot const now = TakeSnapshot();
    if (now != _last)
    {
        _last = now;
        ++_changes;
    }

    return _changes;
}
