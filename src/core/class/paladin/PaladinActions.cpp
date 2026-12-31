/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PaladinActions.h"
#include "AiFactory.h"
#include "EstimatedLifetimeValue.h"
#include "Event.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "PaladinHelper.h"
#include "Pet.h"
#include "Playerbots.h"
#include "PvpTriggers.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "ThreatManager.h"
#include <algorithm>
#include <vector>

CastHolyShieldAction::CastHolyShieldAction(PlayerbotAI* botAI)
    : CastBuffSpellAction(botAI, "holy shield", false, ai::paladin::HOLY_SHIELD_REFRESH_MS)
{
}

bool CastSealSpellAction::isUseful()
{
    return AI_VALUE2(bool, "combat", "self target");
}

bool CastAvengingWrathAction::isUseful()
{
    // The core does not allow both at the same time.
    constexpr uint32 SPELL_HYSTERIA = 49016;
    return !bot->HasAura(SPELL_HYSTERIA) && CastBuffSpellAction::isUseful();
}

bool CastHolyWrathAction::isUseful()
{
    Unit* target = GetTarget();
    return target && (target->GetCreatureTypeMask() & CREATURE_TYPEMASK_DEMON_OR_UNDEAD) &&
           CastMeleeSpellAction::isUseful();
}

Value<Unit*>* CastTurnEvilAction::GetTargetValue()
{
    return context->GetValue<Unit*>("cc target", getName());
}

Unit* CastHandOfFreedomOnPartyAction::GetTarget()
{
    bool const selfImpaired = botAI->IsMovementImpaired(bot);
    bool const hasSelfHand = selfImpaired && ai::paladin::HasAnyPaladinHandFromCaster(bot, bot);

    if (!bot->GetGroup())
    {
        if (selfImpaired && !hasSelfHand)
        {
            return bot;
        }

        return nullptr;
    }

    if (selfImpaired && !hasSelfHand)
    {
        return bot;
    }

    return CastBuffSpellAction::GetTarget();
}

Value<Unit*>* CastHandOfFreedomOnPartyAction::GetTargetValue()
{
    return context->GetValue<Unit*>("party member snared target");
}

bool CastHandOfFreedomOnPartyAction::isUseful()
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    return CastBuffSpellAction::isUseful() && !ai::paladin::HasAnyPaladinHandFromCaster(target, bot);
}

Unit* CastHandOfSalvationOnPartyAction::FindTarget(PlayerbotAI* botAI)
{
    constexpr float RANGE = 30.0f;
    constexpr float DURATION = 10.0f;
    // Of the threat of the tank. An enemy turns around at 110% in melee range and at 130% elsewhere.
    constexpr float DANGEROUS_PART = 0.9f;

    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    Group* group = bot->GetGroup();
    if (!group || bot->InBattleground())
    {
        return nullptr;
    }

    std::vector<Player*> tanks;
    std::vector<Player*> others;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!botAI->IsSafe(member) || !member->IsAlive())
        {
            continue;
        }

        if (PlayerbotAI::IsTank(member))
        {
            tanks.push_back(member);
        }
        else if (bot->IsWithinDistInMap(member, RANGE) && !member->HasAura(ai::paladin::SPELL_HAND_OF_SALVATION) &&
                 !ai::paladin::HasAnyPaladinHandFromCaster(member, bot))
        {
            others.push_back(member);
        }
    }

    if (tanks.empty() || others.empty())
    {
        return nullptr;
    }

    Unit* target = nullptr;
    float highestPart = DANGEROUS_PART;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        Creature* enemy = unit ? unit->ToCreature() : nullptr;
        if (!enemy || !enemy->IsAlive() || !enemy->isElite() || !LivesLongEnough(botAI, enemy, DURATION))
        {
            continue;
        }

        float tankThreat = 0.0f;
        for (Player* tank : tanks)
        {
            tankThreat = std::max(tankThreat, enemy->GetThreatMgr().GetThreat(tank));
        }

        if (tankThreat <= 0.0f)
        {
            continue;
        }

        for (Player* member : others)
        {
            float const part = enemy->GetThreatMgr().GetThreat(member) / tankThreat;
            if (part > highestPart)
            {
                target = member;
                highestPart = part;
            }
        }
    }

    return target;
}

bool CastHandOfSalvationOnPartyAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target || !botAI->CastSpell(spell, target))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) casts hand of salvation on {}", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

Unit* CastRighteousDefenseAction::GetTarget()
{
    Unit* current_target = AI_VALUE(Unit*, "current target");
    if (!current_target)
    {
        return nullptr;
    }

    return current_target->GetVictim();
}

bool CastDivineSacrificeAction::isUseful()
{
    return GetTarget() && (GetTarget() != nullptr) && CastSpellAction::isUseful() &&
           !botAI->HasAura("divine guardian", GetTarget(), false, false, -1, true);
}

bool CastCancelDivineSacrificeAction::Execute(Event /*event*/)
{
    botAI->RemoveAura("divine sacrifice");
    return true;
}

bool CastCancelDivineSacrificeAction::isUseful()
{
    return botAI->HasAura("divine sacrifice", GetTarget(), false, true, -1, true);
}

// All enemies would leave the tank and run to its group.
bool CastDivineShieldAction::isUseful()
{
    return !PlayerHasFlag::CarriesFlag(bot) && CastBuffSpellAction::isUseful() &&
           (!bot->GetGroup() || bot->InBattleground() || !PlayerbotAI::IsTank(bot));
}

/// Whether another paladin gives this aura too. Of two bots one changes, and next to a player always the bot.
static bool IsGivenTwice(Player* bot, std::string const& name)
{
    for (auto const& [spellId, application] : bot->GetAppliedAuras())
    {
        Aura const* aura = application->GetBase();
        ObjectGuid const caster = aura->GetCasterGUID();
        if (caster == bot->GetGUID() || !caster.IsPlayer() ||
            !StringEqualI(aura->GetSpellInfo()->SpellName[LOCALE_enUS], name))
        {
            continue;
        }

        Player* paladin = ObjectAccessor::GetPlayer(*bot, caster);
        if (paladin && (IsRealPlayer(paladin) || caster < bot->GetGUID()))
        {
            return true;
        }
    }

    return false;
}

bool CastFreeAuraAction::IsGivenByOther(Player* bot, std::string const& name)
{
    // Twice the range of an aura: one that is a bit too far away for a moment comes back.
    constexpr float RANGE = 80.0f;
    Group* group = bot->GetGroup();
    for (GroupReference* ref = group ? group->GetFirstMember() : nullptr; ref; ref = ref->next())
    {
        Player* paladin = ref->GetSource();
        if (!paladin || paladin == bot || !paladin->IsClass(CLASS_PALADIN) || !paladin->IsInMap(bot) ||
            bot->GetExactDist(paladin) > RANGE)
        {
            continue;
        }

        for (auto const& [spellId, application] : paladin->GetAppliedAuras())
        {
            if (Aura const* aura = application->GetBase();
                aura->GetCasterGUID() == paladin->GetGUID() &&
                StringEqualI(aura->GetSpellInfo()->SpellName[LOCALE_enUS], name))
            {
                return true;
            }
        }
    }

    return false;
}

std::string CastFreeAuraAction::FindAura(PlayerbotAI* botAI)
{
    static std::vector<std::string> const auras = {"devotion aura",         "retribution aura",
                                                   "concentration aura",    "shadow resistance aura",
                                                   "frost resistance aura", "fire resistance aura"};
    Player* bot = botAI->GetBot();
    // Crusader Aura ("bspeed") is only for the ride.
    if (!bot->GetGroup() || (bot->IsMounted() && botAI->HasAura("crusader aura", bot, false, true)))
    {
        return "";
    }

    std::string free;
    for (std::string const& aura : auras)
    {
        if (botAI->HasAura(aura, bot, false, /*checkIsOwner*/ true) && !IsGivenTwice(bot, aura))
        {
            return "";
        }

        if (free.empty() && botAI->HasSpell(aura) && !botAI->HasAura(aura, bot))
        {
            free = aura;
        }
    }

    return free;
}

bool CastFreeAuraAction::Execute(Event /*event*/)
{
    std::string const aura = FindAura(botAI);
    return !aura.empty() && botAI->CastSpell(aura, bot);
}
