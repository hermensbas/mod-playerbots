/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgDoQuest.h"
#include "BotEventCounter.h"
#include "BotMovementFlags.h"
#include "BroadcastHelper.h"
#include "Creature.h"
#include "IVMapMgr.h"
#include "LastMovementValue.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "NewRpgHelpers.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "PossibleRpgTargetsValue.h"
#include "QuestDef.h"
#include "Random.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "G3D/Vector3.h"
#include <algorithm>
#include <iterator>
#include <vector>

namespace
{
// A place to explore can be small.
constexpr float EXPLORE_REACH_DISTANCE = 2.0f;

// How far from its place a bot walks around, in yards.
constexpr float ROAM_RANGE = 40.0f;

// How long a bot works at one spawn.
constexpr uint32 WORK_TIME = MINUTE * IN_MILLISECONDS;

// A quest creature that the bot cannot go to is left alone for this time.
constexpr uint32 UNREACHED_MOB_WAIT = MINUTE * IN_MILLISECONDS;
}  // namespace

bool NewRpgDoQuestAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    info.questStep = "at a quest giver";
    if (SearchQuestGiverAndAcceptOrReward())
    {
        return true;
    }

    info.questStep = "chooses a place";
    auto* dataPtr = std::get_if<NewRpgInfo::DoQuest>(&info.data);
    if (!dataPtr)
    {
        return false;
    }
    auto& data = *dataPtr;
    uint32 questId = data.questId;
    QuestStatus const questStatus = data.GetQuest() ? bot->GetQuestStatus(questId) : QUEST_STATUS_NONE;
    switch (questStatus)
    {
        case QUEST_STATUS_INCOMPLETE:
            // As in cmangos (TravelTarget::CheckStatus) also on the way: a bot that dies there each time never arrives.
            // Now it repairs its gear, and does something easier until it is healthy again.
            if (NewRpgHelpers::IsTooWeakForQuest(botAI, data.GetQuest()))
            {
                LOG_DEBUG("playerbots", "[New RPG] {} (level {}) leaves quest {}: too weak now, gear {}%",
                          bot->GetName(), bot->GetLevel(), questId, AI_VALUE(uint8, "durability"));
                break;
            }

            return DoIncompleteQuest(data);
        case QUEST_STATUS_COMPLETE:
            return DoCompletedQuest(data);
        default:
            break;
    }
    info.ChangeToIdle();
    return true;
}

void NewRpgDoQuestAction::ComeUp()
{
    // Three points: with two the core searches a path, and that can lead over the ground to the shore.
    G3D::Vector3 const start(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const end(start.x, start.y, bot->GetLiquidData().Level - BotMovementFlags::GetSwimDepth(bot));
    Movement::PointsArray points = {start, (start + end) / 2.0f, end};
    bot->GetMotionMaster()->Clear();
    bot->GetMotionMaster()->MoveSplinePath(&points);
    WaitForReach(end.z - start.z);
}

bool NewRpgDoQuestAction::HasArrived(NewRpgInfo::DoQuest const& data, float distance)
{
    if (GetDistanceTo(data.pos) <= distance)
    {
        return true;
    }

    // As in cmangos (TravelDestination::IsIn), at any spawn of the creature: the bot can meet one on the way. Not at
    // the one that it just leaves, and not at an empty one.
    constexpr float LEAVE_DISTANCE = 2.0f * INTERACTION_DISTANCE;
    bool const isLeaving = data.from != WorldPosition() && GetDistanceTo(data.from) <= LEAVE_DISTANCE;
    return !isLeaving && IsAtSpawn(data.entry, distance) && (!data.isPrey || HasLivingTarget(data.entry));
}

bool NewRpgDoQuestAction::DoIncompleteQuest(NewRpgInfo::DoQuest& data)
{
    uint32 questId = data.questId;
    char const*& step = botAI->rpgInfo.questStep;
    // This part of the quest is done. As in cmangos the bot chooses again between all its quests, the nearest first.
    if (data.pos != WorldPosition() && !NewRpgHelpers::IsQuestMarkerOpen(bot, data.GetQuest(), data.objectiveIdx))
    {
        ChooseAgain(data);
        return true;
    }

    if (data.pos == WorldPosition())
    {
        std::vector<QuestPlace> const places = GetQuestPlaces(questId);
        if (places.empty())
        {
            // Nothing of this quest is in reach: the bot does something else, as in cmangos.
            botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }

        data.startProgress = NewRpgHelpers::GetQuestProgress(bot, questId);
        GoToPlace(data, PickQuestPlace(places));
    }

    bool const isExploring =
        data.objectiveIdx == NewRpgHelpers::QUEST_MARKER_EXPLORE && !NewRpgHelpers::GetExplorePlaces(questId).empty();
    if (isExploring && !data.lastReachPOI && TryExploreQuestPlace(data.GetQuest()))
    {
        // Once for each visit, as the client of a player does.
        data.lastReachPOI = getMSTime();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }

    // Not in cmangos: the bot sees from afar which objects are still there. It takes the nearest one, and does not go
    // to a place where others took it already. An empty place on the way is not the end of the trip.
    bool const isToLoot = IsLootObject(data.entry);
    bool const seesObject = isToLoot && !data.lastReachPOI &&
                            GetDistanceTo(data.pos) < PossibleNewRpgTargetsValue::GetSearchRange(bot) &&
                            FindQuestObjectToLoot(uint32(-data.entry));

    float const reach = isExploring ? EXPLORE_REACH_DISTANCE : INTERACTION_DISTANCE;
    bool const hasArrived = seesObject || (isToLoot ? GetDistanceTo(data.pos) <= reach : HasArrived(data, reach));
    if (!data.lastReachPOI && !hasArrived)
    {
        // yield to attack-anything if a quest mob is right next to us
        step = "leaves a quest creature on the way to the attack";
        // not while a creature hunts the bot that is too strong for it: it runs on (AttackersValue::RunsPast)
        if (!bot->IsInCombat() && !NewRpgHelpers::IsWeakSwimmer(bot) && HasNearbyQuestMob(15.0f))
        {
            return false;
        }

        // ... or to a creature that attacks the bot anyway. The status moves the bot before "attack anything" gets its
        // turn, so it must step back here.
        step = "leaves a creature on the way to the attack";
        if (HasCreatureAboutToAttack())
        {
            return false;
        }

        // Note: previously yielded ~10%/tick when any hostile was
        // within 25y. That overrode the do-quest multiplier in
        // practice (combined with bots getting aggroed on the way,
        // which ALSO bypasses the multiplier via combat engine) and
        // bots ended up grinding their way to POIs instead of
        // travelling. Quest-mob exception above is kept so we don't
        // walk past a quest target while gathering. Anything else
        // hostile is the multiplier's job to throttle — and bots
        // that DO get aggroed switch to combat engine where the
        // class strategy handles it.

        step = "goes to the place";
        return MoveFarTo(data.pos, /*countRetry*/ true, /*isBeside*/ !isExploring);
    }
    // Now we are near the quest objective
    // kill mobs and looting quest should be done automatically by grind strategy

    if (!data.lastReachPOI)
    {
        // It met another spawn on the way.
        if (GetDistanceTo(data.pos) > INTERACTION_DISTANCE)
        {
            data.pos = WorldPosition(bot);
        }

        data.lastReachPOI = getMSTime();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }
    // A bot cannot eat or drink in the water, and does not attack now (NewRpgRestMultiplier). The visit of this place
    // begins after the rest.
    step = "comes up to rest";
    if (NewRpgHelpers::IsWeakDiver(botAI))
    {
        data.lastReachPOI = getMSTime();
        ComeUp();
        return true;
    }

    step = "rests on the water";
    if (NewRpgHelpers::IsWeakSwimmer(bot))
    {
        data.lastReachPOI = getMSTime();
        return true;
    }

    // As in cmangos a bot works one minute at a spawn (QuestTravelDestination::SetExpireFast), or longer as long as it
    // has something to attack or to take for a quest. Without a living one of the creature in sight it does not wait.
    // Then it goes to another spawn of the same creature, or chooses something else.
    step = "is done here";
    bool const isTimeOver = GetMSTimeDiffToNow(data.lastReachPOI) >= WORK_TIME && !data.pursuedLootGO &&
                            !HasNearbyQuestMob(sPlayerbotAIConfig.SightDistance);
    if (isTimeOver || (data.isPrey && !HasLivingTarget(data.entry)))
    {
        if (!GoToNextSpawn(data))
        {
            std::unordered_map<uint32, uint32>& blocks = botAI->rpgInfo.nothingDoneBlocks;
            if (NewRpgHelpers::GetQuestProgress(bot, questId) != data.startProgress)
            {
                blocks.erase(questId);
            }
            else if (!botAI->rpgInfo.isOrder && !botAI->rpgInfo.onlyQuests.contains(questId))
            {
                uint32& block = blocks[questId];
                block = std::clamp(2 * block, QUEST_BLOCK_NOTHING_DONE, QUEST_BLOCK_NOTHING_DONE_MAX);
                botAI->BlockQuest(questId, block);
            }

            ChooseAgain(data);
        }

        return true;
    }

    // at POI: drive toward specific objectives first
    step = "uses a quest item";
    if (TryUseQuestItem(data.pursuedUseGO, data.pursuedUseTarget))
    {
        return true;
    }
    step = "casts a spell for the quest";
    if (TryCastQuestSpell())
    {
        return true;
    }
    step = "talks for the quest";
    if (TryTalkToQuestCreature())
    {
        return true;
    }
    step = "clicks a creature";
    if (TryClickQuestCreature())
    {
        return true;
    }
    step = "buys a quest item";
    if (TryBuyQuestItem())
    {
        return true;
    }
    // On the way to an object too, a creature that attacks the bot anyway comes first.
    step = "leaves a creature on the way to the attack";
    if (data.pursuedLootGO && HasCreatureAboutToAttack())
    {
        return false;
    }
    step = "loots an object";
    if (TryLootQuestGO(data.pursuedLootGO))
    {
        return true;
    }
    step = "uses an object";
    if (TryUseQuestGO(data.pursuedUseGO))
    {
        return true;
    }

    // A creature that the quest needs is near: "attack anything" takes it.
    step = "leaves a quest creature to the attack";
    if (HasNearbyQuestMob(30.0f))
    {
        return false;
    }

    // It is in sight, but too far for the attack.
    step = "goes to a quest creature";
    if (Creature* mob = NearestQuestMob(sPlayerbotAIConfig.SightDistance))
    {
        if (MoveWorldObjectTo(mob->GetGUID()))
        {
            return true;
        }

        // Under water, on another level, or next to the bot but not a target: take another one.
        if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        {
            botAI->rpgInfo.SetQuestTargetUsed(mob->GetGUID(), UNREACHED_MOB_WAIT);
        }
    }

    // Others took them all: as with creatures, it does not wait when there is another place.
    step = "goes on to another place";
    if (isToLoot && !data.pursuedLootGO && botAI->rpgInfo.questLootSearch && GoToNextSpawn(data))
    {
        return true;
    }

    step = "looks around";
    return RoamNear(data.pos, ROAM_RANGE, 20.0f);
}

bool NewRpgDoQuestAction::DoCompletedQuest(NewRpgInfo::DoQuest& data)
{
    uint32 questId = data.questId;
    Quest const* quest = data.GetQuest();

    // The last part of the quest is done. As in cmangos the bot chooses again between all its quests: another one can
    // be nearer than the way to hand this one in.
    if (data.objectiveIdx != -1 && data.pos != WorldPosition())
    {
        ChooseAgain(data);
        return true;
    }

    if (data.objectiveIdx != -1)
    {
        BroadcastHelper::BroadcastQuestUpdateComplete(botAI, bot, quest);
        botAI->RecordQuestCompleted(questId);
        std::vector<QuestPlace> const places = GetQuestPlaces(questId);
        if (places.empty())
        {
            // Nobody in reach takes the quest.
            botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }

        GoToPlace(data, PickQuestPlace(places));
    }

    if (data.pos == WorldPosition())
    {
        return false;
    }

    if (!data.lastReachPOI && !HasArrived(data, INTERACTION_DISTANCE))
    {
        // As on the way to the objective.
        if (HasCreatureAboutToAttack())
        {
            return false;
        }

        return MoveFarTo(data.pos, /*countRetry*/ true, /*isBeside*/ true);
    }

    // Now we are near the qoi of reward
    // the quest should be rewarded by SearchQuestGiverAndAcceptOrReward
    if (!data.lastReachPOI)
    {
        // It met another spawn on the way.
        if (GetDistanceTo(data.pos) > INTERACTION_DISTANCE)
        {
            data.pos = WorldPosition(bot);
        }

        data.lastReachPOI = getMSTime();
        // A new try, also with one that the bot gave up before.
        botAI->rpgInfo.ignoredQuestGivers.clear();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }
    // The one who takes the quest is not here.
    if (GetMSTimeDiffToNow(data.lastReachPOI) >= poiStayTime)
    {
        // Without a pause the bot would wait here again and again.
        constexpr uint32 BLOCK_TIME = 10 * MINUTE;
        botAI->BlockQuest(questId, BLOCK_TIME);

        botAI->RecordQuestAbandoned(questId, QuestAbandonReason::CannotTurnIn);
        LOG_DEBUG("playerbots", "[New RPG] {} marked as abandoned quest {}", bot->GetName(), questId);
        botAI->rpgInfo.ChangeToIdle();
        return true;
    }
    // waiting for SearchQuestGiverAndAcceptOrReward to pick up the NPC;
    // wander instead of false so we don't fall through to grind
    return RoamNear(data.pos, ROAM_RANGE, 15.0f);
}
