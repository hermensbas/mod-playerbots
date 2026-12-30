/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "RangeTriggers.h"
#include "AttackersValue.h"
#include "MoveSplineInit.h"
#include "Pet.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include "SharedDefines.h"

// From cmangos EnemyTooCloseForSpellTrigger: a bot that is much faster than the enemy can win distance.
static bool IsSlowedAgainst(Unit* target, Player* bot, float maxPart = 0.65f)
{
    return target->GetSpeed(MOVE_RUN) <= bot->GetSpeed(MOVE_RUN) * maxPart;
}

// cmangos HasBreakableCC and HasUnBreakableCC: the enemy cannot follow now. Not for fear, that enemy leaves by itself.
bool CannotFollow(Unit* target)
{
    return target->isFrozen() || target->HasRootAura() || target->HasStunAura() || target->HasConfuseAura();
}

// An enemy player that casts has a target, but no victim.
static bool IsAttacking(Unit* target, Player* bot)
{
    return target->GetVictim() == bot || target->GetTarget() == bot->GetGUID();
}

bool IsEnemyWithin(PlayerbotAI* botAI, float distance)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsWithinCombatRange(bot, distance))
        return true;

    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
        if (Unit* attacker = botAI->GetUnit(guid); attacker && attacker->IsWithinCombatRange(bot, distance))
            return true;

    return false;
}

// The distance that all ranged bots keep in cmangos: 60% of the spell range to an enemy that attacks the bot, 40% to
// another one. In a dungeon only an enemy next to the bot is too close, because other creatures stand around the fight.
static bool IsTooClose(PlayerbotAI* botAI, Unit* target, Player* bot)
{
    if (botAI->HasStrategy("stay", BOT_STATE_COMBAT) || botAI->HasStrategy("guard", BOT_STATE_COMBAT) ||
        botAI->HasStrategy("follow", BOT_STATE_COMBAT))
        return false;

    // As in cmangos: "range flee 5" or less, and the bot stands and shoots.
    constexpr float NO_FLEE_RANGE = 5.0f;
    if (botAI->GetRange("flee") <= NO_FLEE_RANGE)
        return false;

    if (bot->GetMap()->IsDungeon())
        return target->IsWithinCombatRange(bot, MIN_MELEE_REACH);

    return target->IsWithinCombatRange(bot, botAI->GetRange("spell") * (target->GetVictim() == bot ? 0.6f : 0.4f));
}

// From cmangos SwitchToRangedTrigger: a hunter wins the distance for a shot only from an enemy that is half as fast. And
// without a pet it stays, and finishes a creature that is weaker than itself.
static bool CanHunterWinDistance(Unit* target, Player* bot)
{
    constexpr float HALF = 0.5f;

    Pet const* pet = bot->GetPet();
    bool const isAlmostDead = (!pet || !pet->IsAlive()) && target->IsCreature() && target->GetHealthPct() < 50.0f &&
                              target->GetHealth() < bot->GetHealth();
    return IsSlowedAgainst(target, bot, HALF) && !isAlmostDead;
}

// An enemy at full speed that attacks the bot keeps up with it.
static bool CanWinDistance(Unit* target, Player* bot)
{
    return !IsAttacking(target, bot) || CannotFollow(target) || IsSlowedAgainst(target, bot);
}

bool EnemyTooCloseForSpellTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && target->GetObjectSize() <= 10.0f && IsTooClose(botAI, target, bot) && CanWinDistance(target, bot);
}

bool EnemyTooCloseForAutoShotTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target)
        return false;

    // A player: the distance of the other ranged bots.
    if (target->IsPlayer())
        return IsTooClose(botAI, target, bot) && CanWinDistance(target, bot);

    // hunter move away after casting immolation/explosive trap
    uint32 const spellId = AI_VALUE2(uint32, "spell id", "immolation trap");
    if (spellId && bot->getClass() == CLASS_HUNTER && !bot->GetSpellHistory()->HasCooldown(spellId))
        return false;

    // A creature mostly fights the pet. A hunter that kept more distance from it walked instead of shooting, and handed in
    // a third fewer quests.
    return bot->IsWithinMeleeRange(target) &&
           (target->GetVictim() != bot || CannotFollow(target) || CanHunterWinDistance(target, bot));
}

bool EnemyTooCloseForShootTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    // target->IsWithinCombatRange()

    return target && (target->GetVictim() != bot || target->isFrozen() || target->HasRootAura()) &&
           target->IsWithinCombatRange(bot, MIN_MELEE_REACH);

    //     Unit* target = AI_VALUE(Unit*, "current target");
    //     if (!target)
    //         return false;

    //     if (target->GetTarget() == bot->GetGUID() && !bot->GetGroup() && !target->HasUnitState(UNIT_STATE_ROOT) &&
    //     GetSpeedInMotion(target) > GetSpeedInMotion(bot) * 0.65f)
    //         return false;

    //     bool isBoss = false;
    //     bool isRaid = false;
    //     float combatReach = bot->GetCombatReach() + target->GetCombatReach();
    //     float targetDistance = ServerFacade::instance().GetDistance2d(bot, target) + combatReach;
    //     if (target->IsCreature())
    //     {
    //         Creature* creature = botAI->GetCreature(target->GetGUID());
    //         if (creature)
    //         {
    //             isBoss = creature->isWorldBoss();
    //         }
    //     }

    //     if (bot->GetMap() && bot->GetMap()->IsRaid())
    //         isRaid = true;

    // //    if (isBoss || isRaid)
    // //        return ServerFacade::instance().IsDistanceLessThan(targetDistance, botAI->GetRange("shoot") + combatReach);

    //     return ServerFacade::instance().IsDistanceLessOrEqualThan(targetDistance, (botAI->GetRange("shoot") + combatReach /
    //     2));
}

bool EnemyTooCloseForMeleeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsPlayer())
        return false;

    return target && AI_VALUE2(bool, "inside target", "current target");
}

bool EnemyIsCloseTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && ServerFacade::instance().IsDistanceLessOrEqualThan(AI_VALUE2(float, "distance", "current target"),
                                                              sPlayerbotAIConfig.TooCloseDistance);
}

bool EnemyInRangeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && AI_VALUE2(float, "distance", "current target") <= distance;
}

bool CloseEnemyPlayerTrigger::IsActive()
{
    auto const isClose = [this](Unit* unit)
    {
        return unit && unit->IsPlayer() && unit->IsAlive() && !unit->IsFriendlyTo(bot) && !CannotFollow(unit) &&
               !unit->HasFearAura() && unit->IsWithinCombatRange(bot, distance);
    };

    if (!onlyAttackers && isClose(AI_VALUE(Unit*, "current target")))
        return true;

    for (ObjectGuid const guid : AI_VALUE(GuidVector, "attackers"))
        if (Unit* attacker = botAI->GetUnit(guid); isClose(attacker) && IsAttacking(attacker, bot))
            return true;

    return false;
}

// As in cmangos: when the core does not let the bot hit it. That depends on the size of both.
bool EnemyOutOfMeleeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && (!bot->IsWithinMeleeRange(target) || AttackersValue::IsOutOfSight(target, bot));
}

bool EnemyWithinMeleeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, "current target");
    return target && bot->IsWithinMeleeRange(target);
}

bool OutOfRangeTrigger::IsActive()
{
    Unit* target = AI_VALUE(Unit*, GetTargetName());
    if (!target)
        return false;

    // increase contact distance to prevent calculation error
    return !bot->IsWithinCombatRange(target, distance + CONTACT_DISTANCE) || AttackersValue::IsOutOfSight(target, bot);
}

EnemyOutOfSpellRangeTrigger::EnemyOutOfSpellRangeTrigger(PlayerbotAI* botAI)
    : OutOfRangeTrigger(botAI, "enemy out of spell range", botAI->GetRange("spell"))
{
}

bool EnemyOutOfSpellRangeTrigger::IsActive() { return bot->GetMap()->IsRaid() && OutOfRangeTrigger::IsActive(); }

bool PartyMemberToHealOutOfSpellRangeTrigger::IsActive()
{
    Unit* target = bot->GetMap()->IsRaid() ? AI_VALUE(Unit*, GetTargetName()) : nullptr;
    if (!target)
        return false;

    return target && (ServerFacade::instance().GetDistance2d(bot, target) > (distance + sPlayerbotAIConfig.ContactDistance) ||
                      !bot->IsWithinLOSInMap(target));
}

PartyMemberToHealOutOfSpellRangeTrigger::PartyMemberToHealOutOfSpellRangeTrigger(PlayerbotAI* botAI)
    : OutOfRangeTrigger(botAI, "party member to heal out of spell range", botAI->GetRange("heal") + 1.0f)
{
}

bool WanderFarTrigger::IsActive() { return AI_VALUE(float, "follow distance") > botAI->GetRange("wandermax"); }

bool WanderMediumTrigger::IsActive()
{
    float const distance = AI_VALUE(float, "follow distance");
    return distance > botAI->GetRange("wandermin") && distance <= botAI->GetRange("wandermax");
}

bool WanderNearTrigger::IsActive() { return AI_VALUE(float, "follow distance") <= botAI->GetRange("wandermin"); }

bool FarFromMasterTrigger::IsActive()
{
    return ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "group leader"), distance);
}

bool TooCloseToCreatureTrigger::TooCloseToCreature(uint32 creatureId, float range, bool alive)
{
    Creature* nearestCreature = bot->FindNearestCreature(creatureId, range, alive);
    return nearestCreature != nullptr;
}

bool TooCloseToPlayerWithDebuffTrigger::TooCloseToPlayerWithDebuff(uint32 spellId, float range)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    std::vector<Player*> debuffedPlayers;

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (botAI->IsSafe(player) && player->IsAlive() && player->HasAura(spellId))
        {
            debuffedPlayers.push_back(player);
        }
    }

    if (debuffedPlayers.empty())
    {
        return false;
    }

    for (Unit* debuffedPlayer : debuffedPlayers)
    {
        float dist = debuffedPlayer->GetExactDist2d(bot->GetPositionX(), bot->GetPositionY());
        if (dist < range)
        {
            return true;
        }
    }

    return false;
}

bool TooFarFromPlayerWithAuraTrigger::TooFarFromPlayerWithAura(uint32 spellId, float range, bool selfInclude)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    std::vector<Player*> debuffedPlayers;

    for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
    {
        Player* player = gref->GetSource();
        if (botAI->IsSafe(player) && player->IsAlive() && player->HasAura(spellId) &&
            (selfInclude || (!selfInclude && player->GetGUID() != bot->GetGUID())))
        {
            debuffedPlayers.push_back(player);
        }
    }

    return !debuffedPlayers.empty();

    if (debuffedPlayers.empty())
    {
        return false;
    }

    for (Unit* debuffedPlayer : debuffedPlayers)
    {
        float dist = debuffedPlayer->GetExactDist2d(bot->GetPositionX(), bot->GetPositionY());
        if (dist > range)
        {
            return true;
        }
    }

    return false;
}
