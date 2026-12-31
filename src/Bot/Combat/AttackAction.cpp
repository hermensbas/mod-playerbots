/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AttackAction.h"
#include "CreatureAI.h"
#include "Event.h"
#include "LastMovementValue.h"
#include "LootObjectStack.h"
#include "PlayerbotAI.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PvpValues.h"
#include "ServerFacade.h"
#include "SpellAuraEffects.h"
#include "Unit.h"
#include "WaitForAttackStrategy.h"
#include <algorithm>

bool AttackAction::Execute(Event /*event*/)
{
    Unit* target = GetTarget();
    if (!target)
    {
        return false;
    }

    if (!target->IsInWorld())
    {
        return false;
    }

    return Attack(target);
}

// As in cmangos: a healer without a damage strategy goes on with its heals.
bool AttackMyTargetAction::isUseful()
{
    return !botAI->ContainsStrategy(STRATEGY_TYPE_HEAL) || botAI->HasStrategy("healer dps", BOT_STATE_COMBAT);
}

bool AttackMyTargetAction::ShouldReactionInterruptCast() const
{
    Player const* master = botAI->GetMaster();
    Unit const* victim = bot->GetVictim();
    return !master || !victim || master->GetTarget() != victim->GetGUID();
}

bool AttackMyTargetAction::Execute(Event /*event*/)
{
    Player* master = GetMaster();
    if (!master)
    {
        return false;
    }

    ObjectGuid guid = master->GetTarget();
    if (!guid)
    {
        if (verbose)
        {
            botAI->TellError(
                PlayerbotTextMgr::instance().GetBotTextOrDefault("pull_no_target_error", "You have no target", {}));
        }

        return false;
    }

    // As for "tank attack": after "flee" a bot is passive, and casts only what takes no time.
    for (BotState const state : {BOT_STATE_NON_COMBAT, BOT_STATE_COMBAT})
    {
        if (botAI->HasStrategy("passive", state) || botAI->HasStrategy("move from group", state))
        {
            botAI->ChangeStrategy("-passive,-move from group", state);
        }
    }

    botAI->GetAiObjectContext()->GetValue<GuidVector>("prioritized targets")->Set({guid});
    bool result = Attack(botAI->GetUnit(guid));
    if (result)
    {
        context->GetValue<ObjectGuid>("pull target")->Set(guid);
    }

    return result;
}

bool AttackAction::Attack(Unit* target, bool /*with_pet*/ /*true*/)
{
    if (!target)
    {
        if (verbose)
        {
            botAI->TellError(
                PlayerbotTextMgr::instance().GetBotTextOrDefault("attack_no_target_error", "I have no target", {}));
        }

        return false;
    }

    if (!target->IsInWorld())
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("attack_target_not_in_world_error",
                                                                              "%target is no longer in the world.",
                                                                              {{"%target", target->GetName()}}));
        }

        return false;
    }

    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FLIGHT_MOTION_TYPE ||
        bot->HasUnitState(UNIT_STATE_IN_FLIGHT) || botAI->IsAirborne())
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("attack_in_flight_error",
                                                                              "I cannot attack in flight", {}));
        }

        botAI->rpgInfo.attackFailure = "in the air";
        return false;
    }

    // Check if bot OR target is in prohibited zone/area (skip for duels)
    if ((target->IsPlayer() || target->IsPet()) && (!bot->duel || bot->duel->Opponent != target) &&
        (sPlayerbotAIConfig.IsPvpProhibited(bot->GetZoneId(), bot->GetAreaId()) ||
         sPlayerbotAIConfig.IsPvpProhibited(target->GetZoneId(), target->GetAreaId())))
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_pvp_prohibited_error", "I cannot attack other players in PvP prohibited areas.", {}));
        }

        return false;
    }

    if (bot->IsFriendlyTo(target))
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_target_friendly_error", "%target is friendly to me.", {{"%target", target->GetName()}}));
        }

        botAI->rpgInfo.attackFailure = "target is friendly";
        return false;
    }

    if (target->isDead())
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_target_dead_error", "%target is dead.", {{"%target", target->GetName()}}));
        }

        botAI->rpgInfo.attackFailure = "target is dead";
        return false;
    }

    if (IsUnavailableCombatTarget(bot, target))
    {
        botAI->rpgInfo.attackFailure = "target is not available";
        return false;
    }

    // cmangos: too far away, but not out of sight. The bot walks until it sees its target.
    if (ServerFacade::instance().GetDistance2d(bot, target) > sPlayerbotAIConfig.SightDistance)
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_target_too_far_error", "%target is too far away.", {{"%target", target->GetName()}}));
        }

        botAI->rpgInfo.attackFailure = "target is too far away";
        return false;
    }

    if (bot->GetMap()->IsRaid() && !bot->IsWithinLOSInMap(target))
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_target_not_in_sight_error", "%target is not in my sight.", {{"%target", target->GetName()}}));
        }

        botAI->rpgInfo.attackFailure = "target is not in sight";
        return false;
    }

    // Infantry attacks are not allowed from vehicles drivers.
    // Check is needed to stop some auto-attack situations.
    if (botAI->IsInVehicle() && !botAI->IsInVehicle(false, false, true))
    {
        return false;
    }

    Unit* oldTarget = context->GetValue<Unit*>("current target")->Get();
    bool shouldMelee = bot->IsWithinMeleeRange(target) || PlayerbotAI::IsMelee(bot);

    if (shouldMelee && HurtsToHit(bot, target))
    {
        if (PlayerbotAI::IsMelee(bot))
        {
            bot->AttackStop();
            botAI->rpgInfo.attackFailure = "target hurts whoever hits it";
            return false;
        }

        shouldMelee = false;
    }

    bool sameTarget = oldTarget == target && bot->GetVictim() == target;
    bool inCombat = botAI->GetState() == BOT_STATE_COMBAT;
    bool sameAttackMode = bot->HasUnitState(UNIT_STATE_MELEE_ATTACKING) == shouldMelee;

    if (sameTarget && inCombat && sameAttackMode)
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_already_attacking_error", "I am already attacking %target.", {{"%target", target->GetName()}}));
        }

        botAI->rpgInfo.attackFailure = "fights it already";
        return false;
    }

    if (!bot->IsValidAttackTarget(target))
    {
        if (verbose)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "attack_invalid_target_error", "I cannot attack an invalid target.", {}));
        }

        botAI->rpgInfo.attackFailure = "target is not valid";
        return false;
    }

    // if (bot->IsMounted() && bot->IsWithinLOSInMap(target))
    // {
    //     WorldPacket emptyPacket;
    //     bot->GetSession()->HandleCancelMountAuraOpcode(emptyPacket);
    // }

    ObjectGuid guid = target->GetGUID();
    bot->SetSelection(target->GetGUID());

    context->GetValue<Unit*>("old target")->Set(oldTarget);
    context->GetValue<Unit*>("current target")->Set(target);
    context->GetValue<LootObjectStack*>("available loot")->Get()->Add(guid);

    LastMovement& lastMovement = AI_VALUE(LastMovement&, "last movement");
    bool moveControlled = bot->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED) != NULL_MOTION_TYPE;
    if (lastMovement.priority < MovementPriority::MOVEMENT_COMBAT && bot->isMoving() && !moveControlled)
    {
        lastMovement.KeepTrip(WorldPosition(bot));
        lastMovement.clear();
        bot->GetMotionMaster()->Clear(false);
        bot->StopMoving();
    }

    if (botAI->CanMove() && !bot->HasInArc(CAST_ANGLE_IN_FRONT, target))
    {
        ServerFacade::instance().SetFacingTo(bot, target);
    }

    botAI->ChangeEngine(BOT_STATE_COMBAT);

    // From cmangos: a battle cry now and then.
    constexpr uint32 CRY_CHANCE = 20;
    if (sPlayerbotAIConfig.RandomBotEmote && !inCombat && !IsHidden(botAI) && !urand(0, CRY_CHANCE))
    {
        bot->HandleEmoteCommand(EMOTE_ONESHOT_BATTLE_ROAR);
    }

    if (!WaitForAttackStrategy::ShouldWait(botAI) && !IsHidden(botAI))
    {
        bot->Attack(target, shouldMelee);
    }
    /* prevent pet dead immediately in group */
    // if (bot->GetMap()->IsDungeon() && bot->GetGroup() && !target->IsInCombat())
    // {
    //     with_pet = false;
    // }
    // if (Pet* pet = bot->GetPet())
    // {
    //     if (with_pet)
    //     {
    //         pet->SetReactState(REACT_DEFENSIVE);
    //         pet->SetTarget(target->GetGUID());
    //         pet->GetCharmInfo()->SetIsCommandAttack(true);
    //         pet->AI()->AttackStart(target);
    //     }
    //     else
    //     {
    //         pet->SetReactState(REACT_PASSIVE);
    //         pet->GetCharmInfo()->SetIsCommandFollow(true);
    //         pet->GetCharmInfo()->IsReturning();
    //     }
    // }
    return true;
}

// Not when the enemy attacks the bot: standing still would be worse, most of all for a tank or a bot that is alone. And
// not in raids, which have their own scripts.
bool AttackAction::HurtsToHit(Player* bot, Unit* target)
{
    if (target->GetVictim() == bot || bot->GetMap()->IsRaid())
    {
        return false;
    }

    auto const& shields = target->GetAuraEffectsByType(SPELL_AURA_DAMAGE_SHIELD);
    return std::any_of(shields.begin(), shields.end(), [bot](AuraEffect const* shield)
                       { return shield->GetAmount() * 10 >= int32(bot->GetMaxHealth()); });
}

bool AttackAction::IsHidden(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    return bot->GetShapeshiftForm() == FORM_STEALTH || (bot->getClass() == CLASS_DRUID && botAI->HasAura("prowl", bot));
}

bool AttackDuelOpponentAction::isUseful()
{
    return AI_VALUE(Unit*, "duel target");
}

bool AttackDuelOpponentAction::Execute(Event /*event*/)
{
    return Attack(AI_VALUE(Unit*, "duel target"));
}

bool MeleeAction::isUseful()
{
    // do not allow if can't attack from vehicle
    if (botAI->IsInVehicle() && !botAI->IsInVehicle(false, false, true))
    {
        return false;
    }

    return !IsHidden(botAI);
}
