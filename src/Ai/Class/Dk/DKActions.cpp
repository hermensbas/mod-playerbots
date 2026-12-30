/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DKActions.h"
#include "Duration.h"
#include "GenericSpellActions.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
constexpr uint32 GLYPH_OF_DISEASE = 63334;
constexpr float PESTILENCE_RADIUS = 10.0f;
constexpr int32 PESTILENCE_REFRESH_TIME = 3 * IN_MILLISECONDS;
}  // namespace

std::vector<NextAction> CastDeathchillAction::getPrerequisites()
{
    return NextAction::merge({ NextAction("frost presence") },
                             CastSpellAction::getPrerequisites());
}

std::vector<NextAction> CastUnholyMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({ NextAction("unholy presence") },
                             CastMeleeSpellAction::getPrerequisites());
}

std::vector<NextAction> CastFrostMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({ NextAction("frost presence") },
                             CastMeleeSpellAction::getPrerequisites());
}

std::vector<NextAction> CastBloodMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({ NextAction("blood presence") },
                             CastMeleeSpellAction::getPrerequisites());
}

bool CastRaiseDeadAction::Execute(Event event)
{
    const bool result = CastBuffSpellAction::Execute(event);

    if (!result)
        return false;

    const uint32_t spellId = AI_VALUE2(uint32_t, "spell id", spell);

    bot->GetSpellHistory()->AddCooldown(spellId, 0, Milliseconds(3 * MINUTE * IN_MILLISECONDS));

    return true;
}

Unit* CastHysteriaAction::GetTarget()
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        if (!bot->HasAura(49016))
            return bot;
        return nullptr;
    }

    Unit* rangedDps = nullptr;
    Unit* tank = nullptr;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || !member->IsAlive())
            continue;

        if (member->GetMap() != bot->GetMap() || bot->GetDistance(member) > sPlayerbotAIConfig.SpellDistance)
            continue;

        // Skip if already has hysteria
        if (member->HasAura(49016))
            continue;

        // Priority 1: Melee DPS
        if (PlayerbotAI::IsMelee(member) && PlayerbotAI::IsDps(member))
            return member;

        // Priority 2: Ranged DPS (physical, not casters)
        if (!rangedDps && PlayerbotAI::IsRanged(member) && PlayerbotAI::IsDps(member) && !PlayerbotAI::IsCaster(member))
            rangedDps = member;

        // Priority 3: Tank
        if (!tank && PlayerbotAI::IsTank(member))
            tank = member;
    }

    if (rangedDps)
        return rangedDps;

    if (tank)
        return tank;

    // Fallback to self if no hysteria
    if (!bot->HasAura(49016))
        return bot;

    return nullptr;
}

bool CastChainsOfIceAction::isUseful()
{
    Unit* target = GetTarget();
    return target && bot->GetDistance(target) <= 20.0f && CastSpellAction::isUseful();
}

// To spread the diseases of the target, or to refresh them with the glyph. After that the rune is for Blood Boil.
bool CastPestilenceAction::isUseful()
{
    Unit* target = GetTarget();
    if (!target || !CastSpellAction::isUseful())
        return false;

    Aura* const fever = botAI->GetAura("frost fever", target, true, true);
    Aura* const plague = botAI->GetAura("blood plague", target, true, true);
    if (!fever && !plague)
        return false;

    if (bot->HasAura(GLYPH_OF_DISEASE) && ((fever && fever->GetDuration() <= PESTILENCE_REFRESH_TIME) ||
                                           (plague && plague->GetDuration() <= PESTILENCE_REFRESH_TIME)))
        return true;

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && unit != target && unit->IsAlive() && target->IsWithinDistInMap(unit, PESTILENCE_RADIUS) &&
            ((fever && !botAI->HasAura("frost fever", unit, false, true)) ||
             (plague && !botAI->HasAura("blood plague", unit, false, true))))
            return true;
    }

    return false;
}

Unit* CastRaiseAllyAction::FindTarget(PlayerbotAI* botAI)
{
    constexpr float RANGE = 30.0f;
    constexpr uint32 SPELL_RAISE_ALLY_GHOUL = 46619;

    Player* bot = botAI->GetBot();
    Group* group = bot->GetGroup();
    if (!group || bot->InBattleground())
        return nullptr;

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        // Somebody with a soulstone or a resurrection of a healer can fight on without it.
        Player* member = ref->GetSource();
        if (botAI->IsSafe(member) && !member->IsAlive() && IsRealPlayer(member) &&
            !member->HasPlayerFlag(PLAYER_FLAGS_GHOST) && !member->HasAura(SPELL_RAISE_ALLY_GHOUL) &&
            !member->isResurrectRequested() && !member->GetUInt32Value(PLAYER_SELF_RES_SPELL) &&
            bot->IsWithinDistInMap(member, RANGE) && bot->IsWithinLOSInMap(member))
            return member;
    }

    return nullptr;
}

bool CastRaiseAllyAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target || !botAI->CastSpell(spell, target))
        return false;

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) raises {} as a ghoul", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastDeathAndDecayAction::IsWorthTheRunes(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    return (bot->GetGroup() && !bot->InBattleground()) ||
           botAI->GetAiObjectContext()->GetValue<uint8>("attacker count")->Get() >= 2;
}

bool CastDeathAndDecayAction::isUseful() { return CastSpellAction::isUseful() && IsWorthTheRunes(botAI); }
