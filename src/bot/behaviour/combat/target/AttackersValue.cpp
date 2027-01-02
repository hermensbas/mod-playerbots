/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AttackersValue.h"
#include "CellImpl.h"
#include "CombatManager.h"
#include "Corpse.h"
#include "EnemyPlayerValue.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "ReputationMgr.h"
#include "ServerFacade.h"
#include "SmartScriptMgr.h"
#include "SpellAuraEffects.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>
#include <string_view>

namespace
{
// cmangos Creature::IsVisibleInGridForPlayer: the aggro range at the same level (20), plus the most that a level
// difference adds (25).
constexpr float GHOST_SIGHT_RANGE = 45.0f;

// A bot on a long trip does not stop for a creature that is more than this many levels higher (cmangos).
constexpr uint32 LEVELS_TOO_STRONG = 5;

/// A script keeps some creatures alive at 1 health, like the servants in the Blasted Lands. That fight has no end. Ask
/// for the script: every other creature can have 1 health for a moment too, most of all at a low level.
bool CannotDie(Creature* creature)
{
    if (!creature || creature->GetHealth() > 1 || creature->GetCreatureTemplate()->AIName != "SmartAI")
    {
        return false;
    }

    SmartAIEventList const scripts =
        sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE);
    return std::any_of(scripts.begin(), scripts.end(),
                       [](SmartScriptHolder const& script)
                       {
                           return script.GetActionType() == SMART_ACTION_SET_INVINCIBILITY_HP_LEVEL &&
                                  script.action.invincHP.minHP == 1;
                       });
}

/// cmangos: nobody attacks a beast that a hunter tames.
bool IsBeingTamed(Creature const* creature)
{
    auto const& effects = creature->GetAuraEffectsByType(SPELL_AURA_DUMMY);
    return std::any_of(effects.begin(), effects.end(),
                       [](AuraEffect const* effect) { return AttackersValue::IsTamingSpell(effect->GetSpellInfo()); });
}

/// Is this unit so near the body of the bot that a ghost sees it?
bool IsNearCorpse(Player* bot, Unit* unit)
{
    Corpse const* corpse = bot->GetCorpse();
    return corpse && corpse->IsWithinDistInMap(unit, GHOST_SIGHT_RANGE * sWorld->getFloatConfig(RATE_CREATURE_AGGRO));
}
}  // namespace

bool AttackersValue::IsTamingSpell(SpellInfo const* spellInfo)
{
    std::string_view const name = spellInfo->SpellName[LOCALE_enUS];
    return name.starts_with("Tame ");
}

GuidVector AttackersValue::Calculate()
{
    std::unordered_set<Unit*> targets;

    GuidVector result;
    if (!botAI->AllowActivity(ALL_ACTIVITY))
    {
        return result;
    }

    AddAttackersOf(bot, targets);

    if (Group* group = bot->GetGroup())
    {
        AddAttackersOf(group, targets);
    }

    // As in cmangos: also those of its player when the two are not in one group.
    if (Player* master = botAI->GetMaster(); master && master != bot && !bot->IsInSameGroupWith(master) &&
                                             botAI->IsSafe(master) && master->IsAlive() &&
                                             bot->IsWithinDistInMap(master, sPlayerbotAIConfig.SightDistance))
    {
        AddAttackersOf(master, targets);
    }

    // cmangos PossibleAttackTargetsValue::RemoveNonThreating, here not for a bot with a player as its master: an enemy
    // that is out of the fight for a while waits until the others are dead. The damage of the bot ends most crowd
    // control, so those are last.
    std::unordered_set<Unit*> feared;
    std::unordered_set<Unit*> crowdControlled;
    bool const isOwnFight = IsOwnFight(botAI);
    if (isOwnFight)
    {
        for (Unit* unit : targets)
        {
            if (unit->IsAlive() && IsCrowdControlled(unit) && IsValidTarget(unit, bot))
            {
                crowdControlled.insert(unit);
            }
        }
    }

    RemoveNonThreating(targets);

    if (isOwnFight)
    {
        // As in cmangos also those that cannot move, if the bot does not fight them already.
        Unit const* current = AI_VALUE(Unit*, "current target");
        for (Unit* unit : targets)
        {
            if (unit->HasFearAura() ||
                (unit != current && !unit->IsPlayer() && unit->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT)))
            {
                feared.insert(unit);
            }
        }

        for (Unit* unit : feared)
        {
            targets.erase(unit);
        }

        if (targets.empty())
        {
            targets = feared.empty() ? crowdControlled : feared;
        }
    }

    // prioritized target
    GuidVector prioritizedTargets = AI_VALUE(GuidVector, "prioritized targets");
    for (ObjectGuid target : prioritizedTargets)
    {
        Unit* unit = botAI->GetUnit(target);
        if (unit && IsValidTarget(unit, bot))
        {
            targets.insert(unit);
        }
    }
    if (Group* group = bot->GetGroup())
    {
        ObjectGuid skullGuid = group->GetTargetIcon(7);
        Unit* skullTarget = botAI->GetUnit(skullGuid);
        if (skullTarget && IsValidTarget(skullTarget, bot))
        {
            targets.insert(skullTarget);
        }
    }

    for (Unit* unit : targets)
    {
        result.push_back(unit->GetGUID());
    }

    if (bot->duel && bot->duel->Opponent)
    {
        result.push_back(bot->duel->Opponent->GetGUID());
    }

    // players are never on threat lists: add valid enemy players in arenas, and within 40 yd in battlegrounds (the
    // distance an idle bot picks enemy players from)
    if (bot->InBattleground())
    {
        GuidVector possibleTargets = AI_VALUE(GuidVector, "possible targets");
        GuidVector controlledPlayers;
        for (ObjectGuid const guid : possibleTargets)
        {
            Unit* unit = botAI->GetUnit(guid);
            if (unit && unit->IsPlayer() && IsValidTarget(unit, bot) &&
                (bot->InArena() || bot->IsWithinDist(unit, 40.0f)) && EnemyPlayerValue::IsReachable(bot, unit))
            {
                (IsCrowdControlled(unit) ? controlledPlayers : result).push_back(unit->GetGUID());
            }
        }

        if (result.empty())
        {
            result = controlledPlayers;
        }
    }

    return result;
}

void AttackersValue::AddAttackersOf(Group* group, std::unordered_set<Unit*>& targets)
{
    Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
    for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
    {
        Player* member = ObjectAccessor::FindPlayer(itr->guid);
        if (!botAI->IsSafe(member) || !member->IsAlive() || member == bot ||
            ServerFacade::instance().GetDistance2d(bot, member) > sPlayerbotAIConfig.SightDistance)
        {
            continue;
        }

        AddAttackersOf(member, targets);
    }
}

/// Collects the guardians of somebody.
struct AddGuardiansHelper
{
    /// `units`: the list that gets them.
    explicit AddGuardiansHelper(std::vector<Unit*>& units) : units(units) {}

    /// Adds this one.
    void operator()(Unit* target) const { units.push_back(target); }

    std::vector<Unit*>& units;
};

void AttackersValue::AddAttackersOf(Player* player, std::unordered_set<Unit*>& targets)
{
    if (!player || !player->IsInWorld() || player->GetMovementMgr().IsBeingTeleported())
    {
        return;
    }

    for (auto const& [guid, ref] : player->GetThreatMgr().GetThreatenedByMeList())
    {
        Unit* attacker = ref->GetOwner();
        if (!attacker)
        {
            continue;
        }

        if (player->IsValidAttackTarget(attacker) && player->GetDistance2d(attacker) < sPlayerbotAIConfig.SightDistance)
        {
            targets.insert(attacker);
        }
    }

    // An enemy player and its pet have no threat list. In a battleground Calculate adds the enemy players nearby, and
    // it always adds the opponent of a duel.
    if (bot->InBattleground())
    {
        return;
    }

    for (auto const& [guid, ref] : player->GetCombatManager().GetPvPCombatRefs())
    {
        Unit* attacker = ref->GetOther(player);
        bool const isDuel = player->duel && player->duel->Opponent == attacker;
        if (!isDuel && !ref->IsSuppressedFor(player) && player->IsValidAttackTarget(attacker) &&
            player->GetDistance2d(attacker) < sPlayerbotAIConfig.SightDistance &&
            EnemyPlayerValue::IsReachable(bot, attacker))
        {
            targets.insert(attacker);
        }
    }
}

void AttackersValue::RemoveNonThreating(std::unordered_set<Unit*>& targets)
{
    for (std::unordered_set<Unit*>::iterator tIter = targets.begin(); tIter != targets.end();)
    {
        Unit* unit = *tIter;
        if (bot->GetMapId() != unit->GetMapId() || !hasRealThreat(unit) || !IsValidTarget(unit, bot) || RunsPast(unit))
        {
            std::unordered_set<Unit*>::iterator tIter2 = tIter;
            ++tIter;
            targets.erase(tIter2);
        }
        else
        {
            ++tIter;
        }
    }
}

// cmangos AttackersValue::IgnoreTarget. A bot loses half of these fights. When the attacker does not count, the bot
// does not start to fight: it runs on, and the creature turns back when it is too far from its place.
bool AttackersValue::RunsPast(Unit* attacker)
{
    if (attacker->GetLevel() <= bot->GetLevel() + LEVELS_TOO_STRONG || botAI->GetState() != BOT_STATE_NON_COMBAT)
    {
        return false;
    }

    // On the way to a far player.
    if (botAI->HasFollowStrategy() && botAI->IsFarFromPlayer(sPlayerbotAIConfig.ReactDistance))
    {
        return true;
    }

    NewRpgInfo const& info = botAI->rpgInfo;
    return info.IsTraveling() && WorldPosition(bot).distance(info.moveFarPos) > sPlayerbotAIConfig.ReactDistance;
}

// cmangos PossibleAttackTargetsValue::HasBreakableCC: Polymorph and Hex, Shackle Undead, Sap, Gouge and Repentance, the
// traps of a hunter, and here also Hibernate, Blind and Scatter Shot. Frost Nova is a root, not a freeze.
bool AttackersValue::IsCrowdControlled(Unit const* unit)
{
    return unit->HasAuraWithMechanic((1ULL << MECHANIC_POLYMORPH) | (1ULL << MECHANIC_SHACKLE) |
                                     (1ULL << MECHANIC_SAPPED) | (1ULL << MECHANIC_SLEEP) | (1ULL << MECHANIC_FREEZE) |
                                     (1ULL << MECHANIC_KNOCKOUT) | (1ULL << MECHANIC_DISORIENTED));
}

// A player as the master decides himself what happens to the last enemy, for example a creature under Polymorph.
bool AttackersValue::IsOwnFight(PlayerbotAI* botAI)
{
    return !botAI->GetBot()->GetGroup() || !botAI->HasGameClientMaster();
}

bool AttackersValue::hasRealThreat(Unit* attacker)
{
    return attacker && attacker->IsInWorld() && attacker->IsAlive() && !IsCrowdControlled(attacker) &&
           // !attacker->isInRoots() &&
           !attacker->IsFriendlyTo(bot);
}

bool AttackersValue::IsPossibleTarget(Unit* attacker, Player* bot, float /*range*/)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return false;
    }

    // Basic check
    if (!attacker)
    {
        return false;
    }

    // bool inCannon = botAI->IsInVehicle(false, true);
    // bool enemy = botAI->GetAiObjectContext()->GetValue<Unit*>("enemy player target")->Get();

    // Validity checks
    if (!attacker->IsVisible() || !attacker->IsInWorld() || attacker->GetMapId() != bot->GetMapId())
    {
        return false;
    }

    if (attacker->isDead() || attacker->HasSpiritOfRedemptionAura())
    {
        return false;
    }

    // Flag checks
    if (attacker->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NON_ATTACKABLE_2))
    {
        return false;
    }

    if (attacker->HasUnitFlag(UNIT_FLAG_IMMUNE_TO_PC) || attacker->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
    {
        return false;
    }

    // Skip targets that are immune to all damage (e.g., Ice Block, Divine Shield)
    if (attacker->IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL) && attacker->IsImmunedToDamage(SPELL_SCHOOL_MASK_MAGIC))
    {
        return false;
    }

    if (CannotDie(attacker->ToCreature()))
    {
        return false;
    }

    // Relationship checks
    if (attacker->IsFriendlyTo(bot))
    {
        return false;
    }

    // Critter exception
    if (attacker->GetCreatureType() == CREATURE_TYPE_CRITTER && !attacker->IsInCombat())
    {
        return false;
    }

    // Visibility check. A ghost sees the living only near its own body. Without that a bot saw no enemies there, and
    // revived next to them.
    if (bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        if (!IsNearCorpse(bot, attacker) || !bot->CanSeeOrDetect(attacker, false, true))
        {
            return false;
        }
    }
    else if (!bot->CanSeeOrDetect(attacker))
    {
        return false;
    }

    // PvP prohibition checks (skip for duels)
    if ((attacker->GetGUID().IsPlayer() || attacker->GetGUID().IsPet()) &&
        (!bot->duel || bot->duel->Opponent != attacker) &&
        (sPlayerbotAIConfig.IsPvpProhibited(attacker->GetZoneId(), attacker->GetAreaId()) ||
         sPlayerbotAIConfig.IsPvpProhibited(bot->GetZoneId(), bot->GetAreaId())))
    {
        // This will stop aggresive pets from starting an attack.
        // This will stop currently attacking pets from continuing their attack.
        // This will first require the bot to change from a combat strat. It will
        // not be reached if the bot only switches targets, including NPC targets.
        for (Unit::ControlSet::const_iterator itr = bot->m_Controlled.begin(); itr != bot->m_Controlled.end(); ++itr)
        {
            Creature* creature = dynamic_cast<Creature*>(*itr);
            if (creature && creature->GetVictim() == attacker)
            {
                creature->AttackStop();
                if (CharmInfo* charmInfo = creature->GetCharmInfo())
                {
                    charmInfo->SetIsCommandAttack(false);
                }
            }
        }

        return false;
    }

    // Unflagged player check
    if (attacker->IsPlayer() && !attacker->IsPvP() && !attacker->IsFFAPvP() &&
        (!bot->duel || bot->duel->Opponent != attacker))
    {
        return false;
    }

    // Creature-specific checks
    Creature* c = attacker->ToCreature();
    if (c)
    {
        if (c->IsInEvadeMode() || IsBeingTamed(c))
        {
            return false;
        }

        bool leaderHasThreat = false;
        if (bot->GetGroup() && botAI->GetMaster())
        {
            leaderHasThreat = attacker->GetThreatMgr().GetThreat(botAI->GetMaster());
        }

        // A player claims a creature by damaging it or landing a hostile spell on it, which is what
        // sets its loot recipient. The below code covers anti-kill-stealing mechanics.
        //
        // (1) Whatever the claim, the bot may attack if it (a) is in a raid/group and has a master
        //     holding nonzero threat on the creature, (b) has, or has a raid/group member that has,
        //     already tapped it, or (c) is already in combat with the creature.
        if (leaderHasThreat || c->isTappedBy(bot) || c->IsInCombatWith(bot))
        {
            return true;
        }

        // (2) Nobody has claimed the creature, so ask who it is attacking. If it is not attacking
        //     anything, or if it is attacking (a) something with no player behind it (e.g., a
        //     critter), (b) the bot, (c) the bot's master, or (d) a member of the bot's raid/group,
        //     then the victim is considered to belong to the bot and may be attacked. Clauses (b)
        //     through (d) also include a player's pets, guardians, totems, and charms.
        if (!c->hasLootRecipient())
        {
            Unit* victim = c->GetVictim();
            Player* victimOwner = victim ? victim->GetCharmerOrOwnerPlayerOrPlayerItself() : nullptr;
            if (!victim || !victimOwner || victimOwner == bot || victimOwner == botAI->GetMaster() ||
                (bot->GetGroup() && bot->GetGroup() == victimOwner->GetGroup()))
            {
                return true;
            }
        }

        // (3) Last because it is applied automatically only in battlegrounds and arenas: the
        //     "attack tagged" strategy always allows for attacking of creatures.
        return botAI->HasStrategy("attack tagged", BOT_STATE_NON_COMBAT);
    }

    return true;
}

bool AttackersValue::IsValidTarget(Unit* attacker, Player* bot)
{
    return IsPossibleTarget(attacker, bot) && bot->IsWithinLOSInMap(attacker);
}

bool AttackersValue::IsOutOfSight(Unit* target, Player* bot)
{
    return !bot->GetMap()->IsRaid() && !bot->IsWithinLOSInMap(target, VMAP::ModelIgnoreFlags::M2);
}

bool PossibleAddsValue::Calculate()
{
    GuidVector possible = botAI->GetAiObjectContext()->GetValue<GuidVector>("possible targets no los")->Get();
    GuidVector attackers = botAI->GetAiObjectContext()->GetValue<GuidVector>("attackers")->Get();

    for (ObjectGuid const guid : possible)
    {
        if (find(attackers.begin(), attackers.end(), guid) != attackers.end())
        {
            continue;
        }
        Unit* add = botAI->GetUnit(guid);
        if (!add || !add->IsInWorld() || add->IsDuringRemoveFromWorld())
        {
            continue;
        }

        if (!add->GetTarget() && !add->GetThreatMgr().GetLastVictim() && add->IsHostileTo(bot))
        {
            for (ObjectGuid const attackerGUID : attackers)
            {
                Unit* attacker = botAI->GetUnit(attackerGUID);
                if (!attacker)
                {
                    continue;
                }

                float dist = ServerFacade::instance().GetDistance2d(attacker, add);
                if (ServerFacade::instance().IsDistanceLessOrEqualThan(dist, sPlayerbotAIConfig.AoeRadius * 1.5f))
                {
                    continue;
                }

                if (ServerFacade::instance().IsDistanceLessOrEqualThan(dist, sPlayerbotAIConfig.AggroDistance))
                {
                    return true;
                }
            }
        }
    }

    return false;
}
