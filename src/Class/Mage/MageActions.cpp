/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MageActions.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "PvpTriggers.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "UseItemAction.h"
#include <algorithm>
#include <cmath>
#include <iterator>

// Also on a target that is immune to stuns: it does damage there.
bool CastDeepFreezeAction::isPossible()
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(AI_VALUE2(uint32, "spell id", spell));
    return spellInfo && !bot->GetSpellHistory()->HasCooldown(spellInfo->Id) &&
           !bot->GetSpellHistory()->HasGlobalCooldown(spellInfo);
}

std::vector<NextAction> CastMoltenArmorAction::getAlternatives()
{
    if (!botAI->HasSpell("molten armor"))
    {
        return NextAction::merge({NextAction("mage armor")}, CastBuffSpellAction::getAlternatives());
    }

    return CastBuffSpellAction::getAlternatives();
}

std::vector<NextAction> CastMageArmorAction::getAlternatives()
{
    if (!botAI->HasSpell("mage armor"))
    {
        return NextAction::merge({NextAction("ice armor")}, CastBuffSpellAction::getAlternatives());
    }

    return CastBuffSpellAction::getAlternatives();
}

bool UseManaSapphireAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(33312, false) > 0;  // Mana Sapphire
}

bool UseManaEmeraldAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(22044, false) > 0;  // Mana Emerald
}

bool UseManaRubyAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(8008, false) > 0;  // Mana Ruby
}

bool UseManaCitrineAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(8007, false) > 0;  // Mana Citrine
}

bool UseManaJadeAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(5513, false) > 0;  // Mana Jade
}

bool UseManaAgateAction::isUseful()
{
    Player* bot = botAI->GetBot();
    return AI_VALUE2(bool, "combat", "self target") && bot->GetItemCount(5514, false) > 0;  // Mana Agate
}

bool CastFrostNovaAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target || !target->IsInWorld() || target->isFrozen() ||
        (target->ToCreature() && target->ToCreature()->HasMechanicTemplateImmunity(1 << (MECHANIC_FREEZE - 1))))
    {
        return false;
    }

    return ServerFacade::instance().IsDistanceLessOrEqualThan(AI_VALUE2(float, "distance", GetTargetName()), 10.f);
}

bool CastConeOfColdAction::isUseful()
{
    bool facingTarget = AI_VALUE2(bool, "facing", "current target");
    bool targetClose =
        ServerFacade::instance().IsDistanceLessOrEqualThan(AI_VALUE2(float, "distance", GetTargetName()), 10.f);

    return facingTarget && targetClose;
}

bool CastDragonsBreathAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    bool facingTarget = AI_VALUE2(bool, "facing", "current target");
    bool targetClose = bot->IsWithinCombatRange(target, 10.0f);
    return facingTarget && targetClose;
}

bool CastBlastWaveAction::isUseful()
{
    if (!CastKnockbackSpellAction::isUseful())
    {
        return false;
    }

    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    bool targetClose = bot->IsWithinCombatRange(target, 10.0f);
    return targetClose;
}

Unit* CastFocusMagicOnPartyAction::GetTarget()
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return nullptr;
    }

    Unit* casterDps = nullptr;
    Unit* healer = nullptr;
    Unit* target = nullptr;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap() ||
            bot->GetDistance(member) > sPlayerbotAIConfig.SpellDistance || member->HasAura(54646))  // Focus Magic
        {
            continue;
        }

        if (member->getClass() == CLASS_MAGE)
        {
            return member;
        }

        if (!casterDps && PlayerbotAI::IsCaster(member) && PlayerbotAI::IsDps(member))
        {
            casterDps = member;
        }

        if (!healer && PlayerbotAI::IsHeal(member))
        {
            healer = member;
        }

        if (!target)
        {
            target = member;
        }
    }

    if (casterDps)
    {
        return casterDps;
    }

    if (healer)
    {
        return healer;
    }

    return target;
}

// It is against the threat of creatures. Players have none, and the flag of a battleground would be lost.
bool CastInvisibilityAction::isUseful()
{
    return !bot->InBattleground() && CastBuffSpellAction::isUseful();
}

bool CastIceBlockAction::isUseful()
{
    return !PlayerHasFlag::CarriesFlag(bot) && CastBuffSpellAction::isUseful();
}

// Away from the enemy. A stunned mage cannot turn, so it blinks where it looks.
bool CastBlinkAction::Execute(Event event)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && !bot->HasUnitState(UNIT_STATE_CONTROLLED))
    {
        bot->SetOrientation(target->GetAngle(bot));
    }

    return CastBuffSpellAction::Execute(event);
}

// Only from an enemy that is very close. From the others the mage walks away, to a place without other creatures.
bool CastBlinkBackAction::isUseful()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->IsWithinCombatRange(bot, sPlayerbotAIConfig.TooCloseDistance) &&
           CastSpellAction::isUseful();
}

bool CastBlinkBackAction::Execute(Event event)
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
    {
        return false;
    }

    bot->SetOrientation(bot->GetAngle(target) + M_PI);
    return CastSpellAction::Execute(event);
}

// From cmangos: a mage that knows the pig, the turtle and so on takes one of them by chance.
bool CastPolymorphAction::Execute(Event event)
{
    constexpr uint32 OTHERS[] = {/*pig*/ 28272, /*turtle*/ 28271, /*black cat*/ 61305, /*rabbit*/ 61721,
                                 /*turkey*/ 61780};
    std::vector<uint32> known;
    std::ranges::copy_if(OTHERS, std::back_inserter(known), [this](uint32 spellId) { return bot->HasSpell(spellId); });
    Unit* target = GetTarget();
    if (target && !known.empty() && roll_chance_i(50) && botAI->CastSpell(known[urand(0, known.size() - 1)], target))
    {
        return true;
    }

    return CastCrowdControlSpellAction::Execute(event);
}
