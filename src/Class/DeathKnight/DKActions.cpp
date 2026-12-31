/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DKActions.h"
#include "GenericSpellActions.h"
#include "Group.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TargetValue.h"
#include <algorithm>
#include <utility>

namespace
{
constexpr uint32 SPELL_HYSTERIA = 49016;
constexpr uint32 SPELL_DEATH_WISH = 12292;
constexpr uint32 SPELL_AVENGING_WRATH = 31884;
constexpr uint32 SPELL_THE_BEAST_WITHIN = 34471;
constexpr uint32 GLYPH_OF_DISEASE = 63334;
constexpr float PESTILENCE_RADIUS = 10.0f;
constexpr int32 PESTILENCE_REFRESH_TIME = 3 * IN_MILLISECONDS;
}  // namespace

std::vector<NextAction> CastUnholyMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({NextAction("unholy presence")}, CastMeleeSpellAction::getPrerequisites());
}

std::vector<NextAction> CastFrostMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({NextAction("frost presence")}, CastMeleeSpellAction::getPrerequisites());
}

std::vector<NextAction> CastBloodMeleeSpellAction::getPrerequisites()
{
    return NextAction::merge({NextAction("blood presence")}, CastMeleeSpellAction::getPrerequisites());
}

bool CastRaiseDeadAction::isUseful()
{
    return !bot->GetGuardianPet() && CastBuffSpellAction::isUseful();
}

// The core takes the turn also when there is no corpse to explode. The same rules as CorpseExplosionCheck there.
bool CastCorpseExplosionAction::isUseful()
{
    Unit* target = GetTarget();
    if (!target || !CastMeleeSpellAction::isUseful())
    {
        return false;
    }

    constexpr float BLAST_RANGE = 10.0f;
    return std::ranges::any_of(
        AI_VALUE(GuidVector, "nearest corpses"),
        [&](ObjectGuid const& guid)
        {
            Unit* corpse = botAI->GetUnit(guid);
            return corpse && corpse->isDead() && corpse->IsWithinDistInMap(target, BLAST_RANGE) &&
                   !(corpse->GetCreatureTypeMask() & CREATURE_TYPEMASK_MECHANICAL_OR_ELEMENTAL) &&
                   corpse->GetDisplayId() == corpse->GetNativeDisplayId();
        });
}

// From the original mod-playerbots: the best of those whose damage is physical. Without a group the bot itself.
Unit* CastHysteriaAction::FindTarget(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    // It takes 30% of the health, and the core ends one of them when a target gets two (spell_group 1107).
    auto const canTakeIt = [](Player* player)
    {
        constexpr float MIN_HEALTH = 50.0f;
        return player->IsAlive() && player->GetHealthPct() >= MIN_HEALTH && !player->HasAura(SPELL_HYSTERIA) &&
               !player->HasAura(SPELL_DEATH_WISH) && !player->HasAura(SPELL_AVENGING_WRATH) &&
               !player->HasAura(SPELL_THE_BEAST_WITHIN);
    };

    Group* group = bot->GetGroup();
    if (!group)
    {
        return canTakeIt(bot) ? bot : nullptr;
    }

    // Nearly all damage of these classes is physical. A death knight, paladin or shaman comes after them.
    auto const isPhysicalClass = [](Player* player)
    {
        return player->IsClass(CLASS_WARRIOR) || player->IsClass(CLASS_ROGUE) || player->IsClass(CLASS_DRUID) ||
               player->IsClass(CLASS_HUNTER);
    };

    Player* best = nullptr;
    std::pair<bool, float> bestScore;
    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!botAI->IsSafe(member) || member == bot || !canTakeIt(member) ||
            bot->GetDistance(member) > sPlayerbotAIConfig.SpellDistance || !PlayerbotAI::IsDps(member) ||
            PlayerbotAI::IsTank(member) || PlayerbotAI::IsCaster(member) || !bot->IsWithinLOSInMap(member))
        {
            continue;
        }

        std::pair<bool, float> const score = {
            isPhysicalClass(member),
            member->GetTotalAttackPowerValue(member->IsClass(CLASS_HUNTER) ? RANGED_ATTACK : BASE_ATTACK)};
        if (!best || score > bestScore)
        {
            best = member;
            bestScore = score;
        }
    }

    return best;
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
    {
        return false;
    }

    Aura* const fever = botAI->GetAura("frost fever", target, true, true);
    Aura* const plague = botAI->GetAura("blood plague", target, true, true);
    if (!fever && !plague)
    {
        return false;
    }

    if (bot->HasAura(GLYPH_OF_DISEASE) && ((fever && fever->GetDuration() <= PESTILENCE_REFRESH_TIME) ||
                                           (plague && plague->GetDuration() <= PESTILENCE_REFRESH_TIME)))
    {
        return true;
    }

    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && unit != target && unit->IsAlive() && target->IsWithinDistInMap(unit, PESTILENCE_RADIUS) &&
            ((fever && !botAI->HasAura("frost fever", unit, false, true)) ||
             (plague && !botAI->HasAura("blood plague", unit, false, true))))
        {
            return true;
        }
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
    {
        return nullptr;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        // Somebody with a soulstone or a resurrection of a healer can fight on without it.
        Player* member = ref->GetSource();
        if (botAI->IsSafe(member) && !member->IsAlive() && IsRealPlayer(member) &&
            !member->HasPlayerFlag(PLAYER_FLAGS_GHOST) && !member->HasAura(SPELL_RAISE_ALLY_GHOUL) &&
            !member->isResurrectRequested() && !member->GetUInt32Value(PLAYER_SELF_RES_SPELL) &&
            bot->IsWithinDistInMap(member, RANGE) && bot->IsWithinLOSInMap(member))
        {
            return member;
        }
    }

    return nullptr;
}

bool CastRaiseAllyAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target || !botAI->CastSpell(spell, target))
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[ClassSpell] {} (level {}) raises {} as a ghoul", bot->GetName(), bot->GetLevel(),
              target->GetName());
    return true;
}

bool CastDeathAndDecayAction::IsWorthTheRunes(PlayerbotAI* botAI)
{
    constexpr float RANGE = 10.0f;
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && !IsSleeperNear(botAI, target->GetPosition(), RANGE) &&
           ((bot->GetGroup() && !bot->InBattleground()) || AI_VALUE(uint8, "attacker count") >= 2);
}

bool CastDeathAndDecayAction::isUseful()
{
    return CastSpellAction::isUseful() && IsWorthTheRunes(botAI);
}
