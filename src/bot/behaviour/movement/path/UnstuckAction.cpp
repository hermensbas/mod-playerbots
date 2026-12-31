/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "UnstuckAction.h"
#include "Event.h"
#include "Log.h"
#include "Player.h"
#include "Playerbots.h"

namespace
{
// The bot leaves a target that it cannot reach alone for this long.
constexpr uint32 UNREACHED_TARGET_WAIT = 5 * MINUTE * IN_MILLISECONDS;
}  // namespace

bool UnstuckAction::Execute(Event event)
{
    std::string const source = event.GetSource();
    bool const longStuck = source == "move long stuck" || source == "combat long stuck";
    botAI->MarkFreed(source);

    std::string method = "reset";
    if (longStuck)
    {
        method = bot->IsAlive() && AI_VALUE2(bool, "action useful", "hearthstone") ? "hearthstone" : "repop";
    }

    LOG_DEBUG("playerbots", "[Unstuck] {} ({}): {} at ({:.0f},{:.0f},{:.0f}) map {}", bot->GetName(), source, method,
              bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());

    return botAI->DoSpecificAction(method, event, true);
}

bool DropStandoffAction::Execute(Event /*event*/)
{
    LOG_DEBUG("playerbots", "[Unstuck] {} (combat standoff): end the fight at ({:.0f},{:.0f},{:.0f}) map {}",
              bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());

    // Without this the bot chooses the same creature again, for example an eel in the water next to the shore.
    Unit* target = AI_VALUE(Unit*, "current target");
    if (target && target->IsCreature())
    {
        botAI->rpgInfo.SetQuestTargetUsed(target->GetGUID(), UNREACHED_TARGET_WAIT);
    }

    bot->AttackStop();
    bot->SetSelection(ObjectGuid::Empty);
    SET_AI_VALUE(Unit*, "old target", nullptr);
    SET_AI_VALUE(Unit*, "current target", nullptr);
    bot->CombatStopWithPets();
    return true;
}

bool ReleaseStuckMovementAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    Unit* target = AI_VALUE(Unit*, "current target");
    if (!target && !info.IsTraveling())
    {
        // On a short way, to an NPC in town, a quest spawn or a herb: the bot chooses something else (cmangos).
        if (info.GetStatus() == RPG_IDLE || info.GetStatus() == RPG_DO_REST)
        {
            return false;
        }

        SET_AI_VALUE(uint32, "movement loop age", 0);
        LOG_DEBUG("playerbots", "[Unstuck] {} (movement loop): ends status {}", bot->GetName(),
                  uint32(info.GetStatus()));
        info.activity = RPG_STATUS_END;
        info.ChangeToIdle();
        return true;
    }

    SET_AI_VALUE(uint32, "movement loop age", 0);
    if (!target && JumpDown(info.moveFarPos))
    {
        return true;
    }

    LOG_DEBUG("playerbots", "[Unstuck] {} (movement loop): {}{} at ({:.0f},{:.0f},{:.0f}) map {}, last step {} {}",
              bot->GetName(), target ? "drops its target " : "gives up its trip", target ? target->GetName() : "",
              bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId(), info.lastMoveStep,
              info.lastMoveResult);

    if (!target)
    {
        // The status update ends the trip, as for a goal without a path.
        info.moveFarRetry = NewRpgInfo::MOVE_FAR_MAX_RETRY + 1;
        info.lastFailedStep = "movement loop,";
        info.lastFailedResult = info.lastMoveStep;
        return true;
    }

    info.SetQuestTargetUsed(target->GetGUID(), UNREACHED_TARGET_WAIT);
    botAI->SetStuckDroppedTarget(target->GetGUID());
    SET_AI_VALUE(Unit*, "old target", nullptr);
    SET_AI_VALUE(Unit*, "current target", nullptr);
    bot->SetSelection(ObjectGuid::Empty);
    bot->AttackStop();
    return true;
}
