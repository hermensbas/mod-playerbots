/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RogueActions.h"
#include "Event.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
constexpr uint32 BG_WS_SPELL_WARSONG_FLAG = 23333;
constexpr uint32 BG_WS_SPELL_SILVERWING_FLAG = 23335;
constexpr uint32 BG_EY_NETHERSTORM_FLAG_SPELL = 34976;
constexpr uint32 SPELL_MASTER_POISONER_RANK_3 = 58410;
}

bool CastStealthAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && bot->GetDistance(target) >= sPlayerbotAIConfig.SpellDistance)
    {
        return false;
    }
    return true;
}

bool CastStealthAction::isPossible()
{
    // do not use with WSG flag or EYE flag
    return !bot->IsInCombat() && !bot->HasAura(BG_WS_SPELL_WARSONG_FLAG) &&
           !bot->HasAura(BG_WS_SPELL_SILVERWING_FLAG) && !bot->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL);
}

bool UnstealthAction::Execute(Event /*event*/)
{
    botAI->RemoveAura("stealth");
    // botAI->ChangeStrategy("+combat,-stealthed", BOT_STATE_COMBAT);

    return true;
}

bool CheckStealthAction::Execute(Event /*event*/)
{
    if (botAI->HasAura("stealth", bot))
    {
        botAI->ChangeStrategy("-combat,+stealthed", BOT_STATE_COMBAT);
    }
    else
    {
        botAI->ChangeStrategy("+combat,-stealthed", BOT_STATE_COMBAT);
    }

    return true;
}

bool CastVanishAction::Execute(Event event)
{
    if (!CastBuffSpellAction::Execute(event))
    {
        return false;
    }

    // Blind, a potion or a strike would end the stealth at once (cmangos: StealthedRogueStrategy). A bot without a
    // group leaves the fight.
    if (!bot->GetGroup())
    {
        botAI->DoSpecificAction("drop target", Event(), true);
    }

    return true;
}

bool CastVanishAction::isUseful()
{
    // do not use with WSG flag or EYE flag
    return !bot->HasAura(BG_WS_SPELL_WARSONG_FLAG) && !bot->HasAura(BG_WS_SPELL_SILVERWING_FLAG) &&
           !bot->HasAura(BG_EY_NETHERSTORM_FLAG_SPELL);
}

// It gives the enemy to somebody else.
bool CastFeintAction::isUseful()
{
    return bot->GetGroup() && CastMeleeSpellAction::isUseful() && !GetTarget()->IsPlayer();
}

bool CastEnvenomAction::isUseful()
{
    return AI_VALUE2(uint8, "energy", "self target") >= 35;
}

bool CastEnvenomAction::isPossible()
{
    // alternate to eviscerate if talents unlearned
    return bot->HasAura(SPELL_MASTER_POISONER_RANK_3);
}

bool CastTricksOfTheTradeOnMainTankAction::isUseful()
{
    return CastSpellAction::isUseful() && AI_VALUE2(float, "distance", GetTargetName()) < 20.0f;
}

namespace
{
/// The poison that it wants, or else the other one.
Item* FindPoison(PlayerbotAI* botAI, bool preferDeadly)
{
    Item* const preferred = preferDeadly ? botAI->FindDeadlyPoison() : botAI->FindInstantPoison();
    if (preferred)
    {
        return preferred;
    }
    return preferDeadly ? botAI->FindInstantPoison() : botAI->FindDeadlyPoison();
}

/// The time between two strikes with this weapon, in milliseconds.
uint32 GetWeaponDelay(Item const* item)
{
    if (!item)
    {
        return 0;
    }
    ItemTemplate const* proto = item->GetTemplate();
    return proto ? proto->Delay : 0;
}
}

bool UseBestMainHandPoisonAction::Execute(Event /*event*/)
{
    Item* const mh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    if (!mh)
    {
        return false;
    }

    Item* const oh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    bool const useDeadly = !oh || GetWeaponDelay(mh) <= GetWeaponDelay(oh);

    Item* const poison = FindPoison(botAI, useDeadly);
    if (!poison)
    {
        return false;
    }

    return UseItem(poison, ObjectGuid::Empty, mh);
}

// From cmangos: against players, so that nobody runs away from it.
bool UseBestOffHandPoisonAction::WantsCrippling(PlayerbotAI* botAI)
{
    return botAI->GetBot()->InBattleground() && botAI->FindConsumable(CRIPPLING_POISON);
}

uint32 UseBestOffHandPoisonAction::GetCripplingEnchant()
{
    static uint32 const enchantId = []() -> uint32
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(CRIPPLING_POISON);
        SpellInfo const* spellInfo = proto ? sSpellMgr->GetSpellInfo(proto->Spells[0].SpellId) : nullptr;
        return spellInfo ? spellInfo->Effects[EFFECT_0].MiscValue : 0;
    }();
    return enchantId;
}

bool UseBestOffHandPoisonAction::Execute(Event /*event*/)
{
    Item* const oh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    if (!oh)
    {
        return false;
    }

    Item* const mh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    bool const useDeadly = mh && GetWeaponDelay(oh) < GetWeaponDelay(mh);

    Item* const poison = WantsCrippling(botAI) ? botAI->FindConsumable(CRIPPLING_POISON) : FindPoison(botAI, useDeadly);
    if (!poison)
    {
        return false;
    }

    return UseItem(poison, ObjectGuid::Empty, oh);
}
