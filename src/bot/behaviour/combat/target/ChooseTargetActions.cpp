/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ChooseTargetActions.h"

#include "Battleground.h"
#include "Event.h"
#include "GrindTargetValue.h"
#include "LootObjectStack.h"
#include "LootStore.h"
#include "NewRpgHelpers.h"
#include "NewRpgStrategy.h"
#include "Playerbots.h"
#include "PossibleRpgTargetsValue.h"
#include "PullStrategy.h"
#include "PvpTriggers.h"
#include "PvpValues.h"
#include "RtiTargetValue.h"
#include "ServerFacade.h"
#include <algorithm>

bool AttackEnemyPlayerAction::isUseful()
{
    // cmangos has no such rule: there a carrier fights everybody. Here only an enemy that has reached it.
    constexpr float FIGHT_BACK_RANGE = 8.0f;
    Unit* target = GetTarget();
    if (PlayerHasFlag::IsCapturingFlag(bot) && (!target || !bot->IsWithinCombatRange(target, FIGHT_BACK_RANGE)))
    {
        return false;
    }

    return !sPlayerbotAIConfig.IsPvpProhibited(bot->GetZoneId(), bot->GetAreaId());
}

bool AttackEnemyFlagCarrierAction::isUseful()
{
    Unit* target = context->GetValue<Unit*>("enemy flag carrier")->Get();
    Battleground* bg = bot->GetBattleground();
    if (bg && bg->GetBgTypeID(true) == BATTLEGROUND_WS)
    {
        if (botAI->GetState() == BOT_STATE_COMBAT && AI_VALUE(Unit*, "current target") == target)
        {
            return false;
        }
        // A queued action can outlive the trigger that selected the carrier.
        return CanRespondToWsgCarrier(botAI, target);
    }

    if (!target || !ServerFacade::instance().IsDistanceLessOrEqualThan(
                       ServerFacade::instance().GetDistance2d(bot, target), 100.0f))
    {
        return false;
    }

    return PlayerHasFlag::IsCapturingFlag(bot);
}

bool AggressiveTargetAction::isUseful()
{
    if (bot->IsInCombat())
    {
        return false;
    }

    return true;
}

bool DropTargetAction::Execute(Event /*event*/)
{
    Unit* target = context->GetValue<Unit*>("current target")->Get();
    if (target && target->isDead())
    {
        ObjectGuid guid = target->GetGUID();
        if (guid)
        {
            context->GetValue<LootObjectStack*>("available loot")->Get()->Add(guid);
        }
    }

    // As in cmangos ("attack target"): the order of the player to attack ends when that enemy is out of sight.
    GuidVector const ordered = AI_VALUE(GuidVector, "prioritized targets");
    if (!ordered.empty())
    {
        GuidVector const possible = AI_VALUE(GuidVector, "possible targets no los");
        if (std::ranges::find_first_of(ordered, possible) == ordered.end())
        {
            context->GetValue<GuidVector>("prioritized targets")->Reset();
        }
    }

    context->GetValue<Unit*>("current target")->Set(nullptr);

    // As in cmangos: the pet gives it up too.
    if (Pet* pet = bot->GetPet(); target && target->IsAlive() && pet && pet->GetVictim() == target)
    {
        botAI->PetFollow();
    }

    bot->SetTarget(ObjectGuid::Empty);
    bot->SetSelection(ObjectGuid());
    botAI->ChangeEngine(BOT_STATE_NON_COMBAT);
    if (bot->getClass() == CLASS_HUNTER)  // Check for Hunter Class
    {
        Spell const* spell =
            bot->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);  // Get the current spell being cast by the bot
        if (spell && spell->m_spellInfo->Id == 75)           // Check spell is not nullptr before accessing m_spellInfo
        {
            bot->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);  // Interrupt Auto Shot
        }
    }
    bot->AttackStop();

    return true;
}

bool TargetRequesterAction::Execute(Event event)
{
    Player* requester = event.getOwner();

    if (!requester)
    {
        return false;
    }

    bot->SetSelection(requester->GetGUID());

    botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "target_requester_success", "Targeting %target", {{"%target", requester->GetName()}}));

    return true;
}

/// cmangos AttackAnythingAction::Execute: a tank starts the fight from a distance and waits for the enemy where it
/// stands, so that the creatures next to the enemy stay out of it. The bot must know the spell and have it ready: it
/// does nothing else until the pull ends.
static bool PullTarget(PlayerbotAI* botAI, Unit* target)
{
    if (!botAI->HasStrategy("pull", BOT_STATE_COMBAT) || botAI->GetBot()->InBattleground())
    {
        return false;
    }

    PullStrategy* strategy = PullStrategy::Get(botAI);
    if (!strategy || !strategy->CanDoPullAction(target))
    {
        return false;
    }

    std::string const actionName = strategy->GetPullActionNameFor(target);
    if (actionName != "shoot")
    {
        uint32 const spellId = botAI->GetAiObjectContext()->GetValue<uint32>("spell id", actionName)->Get();
        if (!spellId || botAI->GetBot()->GetSpellHistory()->HasCooldown(spellId))
        {
            return false;
        }
    }

    return botAI->DoSpecificAction("pull my target", Event("attack anything", target->GetGUID()), true);
}

bool AttackAnythingAction::Execute(Event event)
{
    bool result = AttackAction::Execute(event);
    if (result)
    {
        if (Unit* grindTarget = GetTarget())
        {
            if (PullTarget(botAI, grindTarget))
            {
                return true;
            }

            context->GetValue<ObjectGuid>("pull target")->Set(grindTarget->GetGUID());
            bot->GetMotionMaster()->Clear();
            // bot->StopMoving();
        }
    }

    return result;
}

/// True when this creature IS a quest objective for the bot: a kill-credit
/// target still needed, or a mob that drops a quest item the bot still
/// needs. Used to exempt such mobs from the travel-focus attack gate — a
/// spider that drops the venom we are questing for is the objective, not a
/// distraction to walk past.
static bool IsQuestObjectiveCreature(Player* bot, Creature* creature)
{
    if (!creature)
    {
        return false;
    }

    uint32 const entry = creature->GetEntry();
    if (NewRpgHelpers::IsCorpseNeeded(bot, entry))
    {
        return true;
    }

    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        {
            continue;
        }
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            continue;
        }

        QuestStatusData const& qs = bot->getQuestStatusMap().at(questId);
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 req = quest->RequiredNpcOrGo[i];
            if (req > 0 && qs.CreatureOrGOCount[i] < quest->RequiredNpcOrGoCount[i] &&
                NewRpgHelpers::CountsAs(entry, uint32(req)))
            {
                return true;
            }
        }
    }

    // Mob drops a still-needed quest item (HaveQuestLootForPlayer already
    // filters by what this player still needs).
    if (CreatureTemplate const* ct = sObjectMgr->GetCreatureTemplate(entry))
    {
        if (uint32 lootId = ct->lootid)
        {
            if (LootTemplates_Creature.HaveQuestLootForPlayer(lootId, bot))
            {
                return true;
            }
        }
    }

    return false;
}

bool AttackAnythingAction::isUseful()
{
    if (!bot || !botAI)  // Prevents invalid accesses
    {
        return false;
    }

    if (!botAI->AllowActivity(GRIND_ACTIVITY))  // Bot cannot be active
    {
        return false;
    }

    if (bot->IsInCombat())
    {
        return false;
    }

    // From cmangos: not during a trade, and not before the members of its group have rested.
    if (!AI_VALUE(bool, "can move around"))
    {
        return false;
    }

    Unit* target = GetTarget();
    if (!target || !target->IsInWorld())  // Checks if the target is valid and in the world
    {
        return false;
    }

    if (GrindTargetValue::IsTrainingTarget(target))
    {
        return false;
    }

    // As in cmangos: a bot that stays attacks what it can hit from there.
    if (botAI->HasStrategy("stay", BOT_STATE_NON_COMBAT) &&
        !(PlayerbotAI::IsRanged(bot) ? bot->IsWithinCombatRange(target, botAI->GetRange("spell"))
                                     : bot->IsWithinMeleeRange(target)))
    {
        return false;
    }

    // From cmangos: a guard waits until something comes near.
    if (botAI->HasStrategy("guard", BOT_STATE_NON_COMBAT) && bot->GetDistance(target) >= botAI->GetRange("spell"))
    {
        return false;
    }

    // From cmangos: on the way to a place far away it only fights what is about to attack it, and not something three
    // levels higher. Without this a bot starts one fight after the other on each trip to explore, gather or fish.
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.GetStatus() != RPG_DO_QUEST && info.IsTraveling() &&
        info.GetTravelLeft(WorldPosition(bot)) > sPlayerbotAIConfig.SightDistance &&
        !GrindTargetValue::IsAboutToAttack(bot, target))
    {
        return false;
    }

    // Quest focus: while traveling for a quest — to the POI or back to
    // the turn-in — grinding is not useful at all. A relevance damp
    // cannot enforce this (the engine executes any popped action whose
    // multiplied relevance stays above zero), so gate it here. The one
    // exception is a target that would aggro us anyway: hostile, in
    // front, inside 1.5x its aggro range and within our level band —
    // fighting that on our own terms beats being jumped mid-travel.
    if (botAI->rpgInfo.GetStatus() == RPG_DO_QUEST)
    {
        auto* data = std::get_if<NewRpgInfo::DoQuest>(&botAI->rpgInfo.data);
        bool const headingToTurnIn =
            data && data->questId && bot->GetQuestStatus(data->questId) == QUEST_STATUS_COMPLETE;
        bool const travelingToPOI = data && !data->lastReachPOI;
        if (headingToTurnIn || travelingToPOI)
        {
            Creature* creature = target->ToCreature();
            // Exempt quest objectives while traveling TO the POI: a mob
            // that gives kill credit or drops a needed quest item IS the
            // objective (Webwood Venom spiders), so engage it rather than
            // walk past. Not exempt while heading to turn-in — that quest
            // is already complete, so its mobs are just distractions.
            if (travelingToPOI && IsQuestObjectiveCreature(bot, creature))
            {
                return true;
            }

            if (!GrindTargetValue::IsAboutToAttack(bot, creature))
            {
                return false;
            }
        }
    }

    return true;
}

bool AttackAnythingAction::isPossible()
{
    return GetTarget() && AttackAction::isPossible();
}

bool DpsAssistAction::isUseful()
{
    if (PlayerHasFlag::IsCapturingFlag(bot))
    {
        return false;
    }

    // From cmangos: not the target that the bot just gave up, because it could not reach it. Else it runs into the same
    // wall again. A target with a raid icon, or one within reach, is fine.
    Unit* target = GetTarget();
    if (!target || !botAI->IsStuckDroppedTarget(target->GetGUID()))
    {
        return true;
    }

    return AI_VALUE(Unit*, "rti target") == target ||
           ServerFacade::instance().GetDistance2d(bot, target) <= botAI->GetRange("spell");
}

bool AttackRtiTargetAction::Execute(Event /*event*/)
{
    Unit* rtiTarget = AI_VALUE(Unit*, "rti target");

    // Fallback: if the "rti target" value did not resolve a valid unit yet,
    // try to resolve the raid icon directly from the group.
    if (!rtiTarget)
    {
        if (Group* group = bot->GetGroup())
        {
            std::string const rti = AI_VALUE(std::string, "rti");
            int32 const index = RtiTargetValue::GetRtiIndex(rti);
            if (index >= 0)
            {
                ObjectGuid const guid = group->GetTargetIcon(index);
                if (!guid.IsEmpty())
                {
                    rtiTarget = botAI->GetUnit(guid);
                }
            }
        }
    }

    if (rtiTarget && rtiTarget->IsInWorld() && rtiTarget->GetMapId() == bot->GetMapId())
    {
        botAI->GetAiObjectContext()->GetValue<GuidVector>("prioritized targets")->Set({rtiTarget->GetGUID()});
        bool result = Attack(botAI->GetUnit(rtiTarget->GetGUID()));
        if (result)
        {
            context->GetValue<ObjectGuid>("pull target")->Set(rtiTarget->GetGUID());
            return true;
        }
    }
    else
    {
        botAI->TellError("I dont see my rti attack target");
    }

    return false;
}

bool AttackRtiTargetAction::isUseful()
{
    if (botAI->ContainsStrategy(STRATEGY_TYPE_HEAL))
    {
        return false;
    }

    return true;
}
