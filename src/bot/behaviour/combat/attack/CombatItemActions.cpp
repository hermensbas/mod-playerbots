/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CombatItemActions.h"

#include "Event.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TargetValue.h"

namespace
{
// So many of a kind the bot gets with the cheat "item".
constexpr uint32 FREE_ITEMS = 5;
}  // namespace

bool UseCombatItemAction::CanGetForFree() const
{
    return botAI->HasCheat(BotCheatMask::item);
}

bool UseCombatItemAction::CanDrinkPotion() const
{
    return !bot->GetLastPotionId() && !bot->InArena();
}

uint32 UseCombatItemAction::Choose(std::span<Choice const> choices, uint32 skillOrLevel) const
{
    for (Choice const& choice : choices)
    {
        if (skillOrLevel >= choice.requirement && (CanGetForFree() || bot->HasItemCount(choice.itemId)))
        {
            return choice.itemId;
        }
    }

    return 0;
}

SpellInfo const* UseCombatItemAction::GetItemSpell() const
{
    uint32 const itemId = GetItemId();
    ItemTemplate const* proto = itemId ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
    return proto ? sSpellMgr->GetSpellInfo(proto->Spells[0].SpellId) : nullptr;
}

bool UseCombatItemAction::isPossible()
{
    uint32 const itemId = GetItemId();
    SpellInfo const* spell = GetItemSpell();
    return spell && bot->CanUseItem(sObjectMgr->GetItemTemplate(itemId)) == EQUIP_ERR_OK &&
           !bot->GetSpellHistory()->HasCooldown(spell->Id, itemId) && !bot->IsNonMeleeSpellCast(false, false, true);
}

bool UseCombatItemAction::Execute(Event /*event*/)
{
    uint32 const itemId = GetItemId();
    SpellInfo const* spell = GetItemSpell();
    if (!spell)
    {
        return false;
    }

    Item* item = bot->GetItemByEntry(itemId);
    if (!item && bot->StoreNewItemInBestSlots(itemId, FREE_ITEMS))
    {
        item = bot->GetItemByEntry(itemId);
        // Nobody can trade and sell what is free.
        if (item)
        {
            item->SetBinding(true);
        }
    }

    Unit* target = GetThrowTarget();
    if (!item || !botAI->CanCastSpell(spell->Id, target ? target : bot, false, nullptr, item))
    {
        return false;
    }

    if (spell->CalcCastTime() && bot->isMoving())
    {
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }

    WorldPacket packet(CMSG_USE_ITEM);
    packet << item->GetBagSlot() << item->GetSlot() << uint8(1) << spell->Id << item->GetGUID() << uint32(0)
           << uint8(0);
    if (target)
    {
        packet << uint32(TARGET_FLAG_DEST_LOCATION) << ObjectGuid::Empty.WriteAsPacked() << target->GetPositionX()
               << target->GetPositionY() << target->GetPositionZ();
    }
    else
    {
        packet << uint32(TARGET_FLAG_NONE);
    }

    LOG_DEBUG("playerbots", "[CombatItem] {} (level {}) \"{}\": {}{}{}", bot->GetName(), bot->GetLevel(), getName(),
              item->GetTemplate()->Name1, target ? " at " : "", target ? target->GetName() : "");
    bot->GetSession()->HandleUseItemOpcode(packet);
    return true;
}

bool UseExplosiveAction::isUseful()
{
    if (bot->InArena() || bot->IsMounted() || !GetItemId())
    {
        return false;
    }

    // Some reach only 15 yards. The core refuses them, and a caster would try it again each turn.
    Unit* target = GetThrowTarget();
    SpellInfo const* spell = GetItemSpell();
    return !target || !spell || bot->IsWithinCombatRange(target, spell->GetMaxRange(false, bot));
}

bool UseExplosiveAction::IsSafeBlast(Unit* center, float radius)
{
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "possible targets"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && unit->IsAlive() && center->GetDistance(unit) <= radius &&
            (!unit->IsInCombat() || unit->HasBreakableByDamageCrowdControlAura()))
        {
            return false;
        }
    }

    return true;
}

Unit* ThrowBombAction::GetThrowTarget()
{
    return AI_VALUE(Unit*, "current target");
}

uint32 ThrowBombAction::GetItemId() const
{
    // Saronite Bomb, Adamantite Grenade, Fel Iron Bomb, Dark Iron Bomb, Thorium Grenade, Hi-Explosive Bomb,
    // Mithril Frag Bomb, Iron Grenade
    static constexpr Choice BOMBS[] = {{350, 41119}, {325, 23737}, {300, 23736}, {285, 16005},
                                       {260, 15993}, {235, 10562}, {205, 10514}, {175, 4390}};
    return Choose(BOMBS, bot->GetSkillValue(SKILL_ENGINEERING));
}

bool ThrowBombAction::isUseful()
{
    Unit* target = GetThrowTarget();
    if (!target || !UseExplosiveAction::isUseful())
    {
        return false;
    }

    SpellInfo const* spell = GetItemSpell();
    if (!spell)
    {
        return false;
    }

    // Many of them reach only 3 yards.
    float const radius = spell->Effects[EFFECT_0].CalcRadius(bot);
    uint32 const minTargets = radius < 5.0f ? 2 : 3;
    return HasEnoughAoeTargets(botAI, target->GetPosition(), radius, minTargets) && IsSafeBlast(target, radius);
}

Unit* ThrowGrenadeAction::GetThrowTarget()
{
    return AI_VALUE(Unit*, "current target");
}

uint32 ThrowGrenadeAction::GetItemId() const
{
    // Cobalt Frag Bomb, Adamantite Grenade, Fel Iron Bomb, Thorium Grenade, Hi-Explosive Bomb, Mithril Frag Bomb,
    // Iron Grenade
    static constexpr Choice GRENADES[] = {{330, 40771}, {325, 23737}, {300, 23736}, {260, 15993},
                                          {235, 10562}, {205, 10514}, {175, 4390}};
    return Choose(GRENADES, bot->GetSkillValue(SKILL_ENGINEERING));
}

bool ThrowGrenadeAction::isUseful()
{
    Unit* target = GetThrowTarget();
    if (!target || !UseExplosiveAction::isUseful())
    {
        return false;
    }

    SpellInfo const* spell = GetItemSpell();
    return spell && botAI->IsInterruptableSpellCasting(target, spell->Id) &&
           IsSafeBlast(target, spell->Effects[EFFECT_0].CalcRadius(bot));
}

uint32 UseSapperChargeAction::GetItemId() const
{
    // Global Thermal Sapper Charge, Super Sapper Charge, Goblin Sapper Charge
    static constexpr Choice CHARGES[] = {{400, 42641}, {340, 23827}, {205, 10646}};
    return Choose(CHARGES, bot->GetSkillValue(SKILL_ENGINEERING));
}

bool UseSapperChargeAction::isUseful()
{
    if (!UseExplosiveAction::isUseful())
    {
        return false;
    }

    SpellInfo const* spell = GetItemSpell();
    if (!spell)
    {
        return false;
    }

    // cmangos: ten enemies, and more than 1,000 health. A pull in a dungeon has five, and the bot must still be healthy
    // after the blast.
    constexpr uint32 MIN_TARGETS = 5;
    constexpr float MIN_HEALTH_LEFT = 0.5f;
    int32 const ownDamage = spell->Effects[EFFECT_1].CalcValue(bot);
    float const radius = spell->Effects[EFFECT_0].CalcRadius(bot);
    return float(bot->GetHealth()) - ownDamage > bot->GetMaxHealth() * MIN_HEALTH_LEFT &&
           HasEnoughAoeTargets(botAI, bot->GetPosition(), radius, MIN_TARGETS) && IsSafeBlast(bot, radius);
}

uint32 DrinkArmorPotionAction::GetItemId() const
{
    // Indestructible Potion, Ironshield Potion, Greater Stoneshield Potion, Lesser Stoneshield Potion
    static constexpr Choice POTIONS[] = {{70, 40093}, {60, 22849}, {46, 13455}, {33, 4623}};
    return Choose(POTIONS, bot->GetLevel());
}

bool DrinkArmorPotionAction::isUseful()
{
    // Later in the fight the bot keeps its potion for its health.
    constexpr float MIN_BOSS_HEALTH = 50.0f;
    Unit* target = AI_VALUE(Unit*, "current target");
    return CanDrinkPotion() && bot->IsInCombat() && bot->GetGroup() && PlayerbotAI::IsBoss(target) &&
           target->GetVictim() == bot && target->GetHealthPct() > MIN_BOSS_HEALTH && PlayerbotAI::IsTank(bot) &&
           bot->GetHealthPct() > sPlayerbotAIConfig.LowHealth;
}

uint32 DrinkFreeActionPotionAction::GetItemId() const
{
    static constexpr Choice POTIONS[] = {{20, 5634}};
    return Choose(POTIONS, bot->GetLevel());
}

bool DrinkFreeActionPotionAction::isUseful()
{
    // It works for 30 seconds, so not before an enemy is near.
    return CanDrinkPotion() && bot->InBattleground() && AI_VALUE(Unit*, "enemy player target");
}

uint32 UseDarkRuneAction::GetItemId() const
{
    // They come from Scholomance.
    static constexpr Choice RUNES[] = {{50, 20520}, {50, 12662}};
    return Choose(RUNES, bot->GetLevel());
}

bool UseDarkRuneAction::isUseful()
{
    // It gives 900 to 1,500 mana for 600 to 1,000 health. At level 80 that is not worth it. The mana gem of a mage has
    // the same cooldown.
    constexpr uint32 MAX_MANA = 12000;
    constexpr uint32 MIN_HEALTH = 2000;
    return bot->GetMaxPower(POWER_MANA) && bot->GetMaxPower(POWER_MANA) <= MAX_MANA && bot->GetHealth() > MIN_HEALTH &&
           bot->GetHealthPct() > sPlayerbotAIConfig.MediumHealth && !bot->IsClass(CLASS_MAGE) && !bot->InArena() &&
           bot->IsInCombat();
}

uint32 UseAntiVenomAction::GetItemId() const
{
    // Powerful, Strong, and the first one
    static constexpr Choice VENOMS[] = {{300, 19440}, {130, 6453}, {80, 6452}};
    return Choose(VENOMS, bot->GetSkillValue(SKILL_FIRST_AID));
}

bool UseAntiVenomAction::isUseful()
{
    return GetItemId() && botAI->HasAuraToDispel(bot, DISPEL_POISON);
}
