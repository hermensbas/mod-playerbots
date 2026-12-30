/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ImbueAction.h"
#include "DBCStores.h"
#include "Event.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
// A stone or an oil takes three seconds, and the bot stands still for it. So first ask what the core asks, or a bot on
// a trip stops for nothing.
bool CanUseStoneOrOil(Player const* bot)
{
    if (bot->IsInCombat() || bot->IsMounted() || bot->GetVehicle() || bot->InArena() ||
        bot->HasUnitState(UNIT_STATE_CASTING))
        return false;

    // As CanUseItemInShapeshiftForm in the core: not as a cat or a bear, but a stance is fine.
    SpellShapeshiftFormEntry const* form = sSpellShapeshiftFormStore.LookupEntry(bot->GetShapeshiftForm());
    return !form || (form->flags1 & (SHAPESHIFT_FLAG_STANCE | SHAPESHIFT_FLAG_CAN_USE_ITEMS));
}

// The weapon in this slot, when it has no stone, oil or poison yet.
Item* GetWeaponWithoutImbue(Player const* bot, uint8 slot)
{
    Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
    return weapon && !weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) ? weapon : nullptr;
}

// As Spell::CheckItems in the core: no stone or oil works on a weapon above item level 165.
bool IsAllowedOnWeapon(Item const* item, Item const* weapon)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(item->GetTemplate()->Spells[0].SpellId);
    if (!spellInfo)
        return false;

    ItemTemplate const* proto = weapon->GetTemplate();
    if (spellInfo->MaxLevel && proto->ItemLevel > spellInfo->MaxLevel)
        return false;

    uint32 const level = proto->RequiredLevel ? proto->RequiredLevel : proto->ItemLevel;
    return level >= spellInfo->BaseLevel || spellInfo->HasAttribute(SPELL_ATTR2_ALLOW_LOW_LEVEL_BUFF);
}

void UseOnWeapon(PlayerbotAI* botAI, Item* item, uint8 slot)
{
    Player* bot = botAI->GetBot();
    if (bot->HasStealthAura())
        bot->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);

    if (bot->getStandState() != UNIT_STAND_STATE_STAND)
        bot->SetStandState(UNIT_STAND_STATE_STAND);

    // As in cmangos: moving breaks the cast.
    bot->StopMoving();

    LOG_DEBUG("playerbots", "[Craft] {} puts {} on its weapon", bot->GetName(), item->GetTemplate()->Name1);
    botAI->ImbueItem(item, slot);
    botAI->SetNextCheckDelay(5);
}
}  // namespace

ImbueWithPoisonAction::ImbueWithPoisonAction(PlayerbotAI* botAI) : Action(botAI, "apply poison") {}

bool ImbueWithPoisonAction::Execute(Event /*event*/)
{
    if (bot->IsInCombat())
        return false;

    // remove stealth
    if (bot->HasAura(SPELL_AURA_MOD_STEALTH))
        bot->RemoveAurasByType(SPELL_AURA_MOD_STEALTH);

    if (bot->getStandState() != UNIT_STAND_STATE_STAND)
        bot->SetStandState(UNIT_STAND_STATE_STAND);

    Item* const deadlyPoison = botAI->FindDeadlyPoison();
    Item* const instantPoison = botAI->FindInstantPoison();

    // Mainhand
    Item* poison = nullptr;
    Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    if (weapon && weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) == 0)
    {
        if (instantPoison && deadlyPoison)
        {
            poison = instantPoison;
        }
        else if (deadlyPoison)
        {
            poison = deadlyPoison;
        }
        else if (instantPoison)
        {
            poison = instantPoison;
        }

        if (poison)
        {
            botAI->ImbueItem(poison, EQUIPMENT_SLOT_MAINHAND);
            botAI->SetNextCheckDelay(5);
        }
    }

    // Offhand
    poison = nullptr;
    weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    if (weapon && weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) == 0)
    {
        if (deadlyPoison && instantPoison)
        {
            poison = deadlyPoison;
        }
        else if (instantPoison)
        {
            poison = instantPoison;
        }
        else if (deadlyPoison)
        {
            poison = deadlyPoison;
        }

        if (poison)
        {
            botAI->ImbueItem(poison, EQUIPMENT_SLOT_OFFHAND);
            botAI->SetNextCheckDelay(5);
        }
    }

    return true;
}

// Search and apply stone to weapons
ImbueWithStoneAction::ImbueWithStoneAction(PlayerbotAI* botAI) : Action(botAI, "apply stone") {}

bool ImbueWithStoneAction::Execute(Event /*event*/)
{
    if (!CanUseStoneOrOil(bot))
        return false;

    // One weapon for each turn, as in cmangos: the core refuses a second cast during the first one.
    for (uint8 slot : {EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND})
    {
        Item* weapon = GetWeaponWithoutImbue(bot, slot);
        Item* stone = botAI->FindStoneFor(weapon);
        if (stone && IsAllowedOnWeapon(stone, weapon))
        {
            UseOnWeapon(botAI, stone, slot);
            return true;
        }
    }

    return false;
}

// Search and apply oil to weapons
ImbueWithOilAction::ImbueWithOilAction(PlayerbotAI* botAI) : Action(botAI, "apply oil") {}

bool ImbueWithOilAction::Execute(Event /*event*/)
{
    if (!CanUseStoneOrOil(bot))
        return false;

    Item* weapon = GetWeaponWithoutImbue(bot, EQUIPMENT_SLOT_MAINHAND);
    Item* oil = botAI->FindOilFor(weapon);
    if (!oil || !IsAllowedOnWeapon(oil, weapon))
        return false;

    UseOnWeapon(botAI, oil, EQUIPMENT_SLOT_MAINHAND);
    return true;
}

static const uint32 uPrioritizedHealingItemIds[19] = {
    HEALTHSTONE,
    FEL_REGENERATION_POTION,
    SUPER_HEALING_POTION,
    CRYSTAL_HEALING_POTION,
    MAJOR_DREAMLESS_SLEEP_POTION,
    VOLATILE_HEALING_POTION,
    MAJOR_HEALING_POTION,
    WHIPPER_ROOT_TUBER,
    NIGHT_DRAGON_BREATH,
    LIMITED_INVULNERABILITY_POTION,
    GREATER_DREAMLESS_SLEEP_POTION,
    SUPERIOR_HEALING_POTION,
    CRYSTAL_RESTORE,
    DREAMLESS_SLEEP_POTION,
    GREATER_HEALING_POTION,
    HEALING_POTION,
    LESSER_HEALING_POTION,
    DISCOLORED_HEALING_POTION,
    MINOR_HEALING_POTION,
};

TryEmergencyAction::TryEmergencyAction(PlayerbotAI* botAI) : Action(botAI, "try emergency") {}

bool TryEmergencyAction::Execute(Event /*event*/)
{
    // Do not use consumable if bot can heal self
    if ((PlayerbotAI::IsHeal(bot)) && (bot->GetPowerPct(POWER_MANA) > 20))
        return false;

    // If bot does not have aggro: use bandage instead of potion/stone/crystal
    if ((!AI_VALUE(uint8, "my attacker count")) && !bot->HasAura(11196))  // Recently bandaged
    {
        if (Item* bandage = botAI->FindBandage())
        {
            botAI->ImbueItem(bandage, bot);
            botAI->SetNextCheckDelay(8);
        }
    }

    // Else loop over the list of health consumable to pick one
    for (uint8 i = 0; i < std::size(uPrioritizedHealingItemIds); ++i)
    {
        if (Item* healthItem = botAI->FindConsumable(uPrioritizedHealingItemIds[i]))
        {
            botAI->ImbueItem(healthItem);
        }
    }

    return true;
}
