/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgDoQuest.h"
#include "BroadcastHelper.h"
#include "Creature.h"
#include "IVMapMgr.h"
#include "LastMovementValue.h"
#include "Log.h"
#include "Map.h"
#include "NewRpgHelpers.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "QuestDef.h"
#include "Random.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "G3D/Vector2.h"
#include <algorithm>
#include <cassert>
#include <iterator>
#include <numeric>
#include <vector>

namespace
{
// A bot within this 2D distance of a quest marker has arrived when the navmesh has no path to the
// height of the marker (a roof or a tree top above the bot).
constexpr float POI_REACH_DISTANCE = 10.0f;

// A place to explore can be small.
constexpr float EXPLORE_REACH_DISTANCE = 2.0f;

// A quest without progress at this many markers in a row is left alone.
constexpr uint32 MAX_EMPTY_MARKERS = 5;

// A quest creature that the bot cannot go to is left alone for this time.
constexpr uint32 UNREACHED_MOB_WAIT = MINUTE * IN_MILLISECONDS;

// All that the bot has for the objectives of the quest, to see whether it changes.
uint32 GetQuestProgress(Player* bot, uint32 questId)
{
    auto const itr = bot->getQuestStatusMap().find(questId);
    if (itr == bot->getQuestStatusMap().end())
        return 0;

    QuestStatusData const& status = itr->second;
    uint32 materials = 0;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        for (uint32 const material : quest->ItemDrop)
            if (material)
                materials += bot->GetItemCount(material);

    return std::accumulate(std::begin(status.CreatureOrGOCount), std::end(status.CreatureOrGOCount), materials) +
           std::accumulate(std::begin(status.ItemCount), std::end(status.ItemCount), 0u);
}
}  // namespace

bool NewRpgDoQuestAction::Execute(Event /*event*/)
{
    NewRpgInfo& info = botAI->rpgInfo;
    info.questStep = "at a quest giver";
    if (SearchQuestGiverAndAcceptOrReward())
        return true;

    info.questStep = "chooses a place";
    auto* dataPtr = std::get_if<NewRpgInfo::DoQuest>(&info.data);
    if (!dataPtr)
        return false;
    auto& data = *dataPtr;
    uint32 questId = data.questId;
    uint8 questStatus = bot->GetQuestStatus(questId);
    switch (questStatus)
    {
        case QUEST_STATUS_INCOMPLETE:
            return DoIncompleteQuest(data);
        case QUEST_STATUS_COMPLETE:
            return DoCompletedQuest(data);
        default:
            break;
    }
    info.ChangeToIdle();
    return true;
}

bool NewRpgDoQuestAction::IsSurfaceArrival(NewRpgInfo::DoQuest const& data)
{
    // Only a real failure to find a path (not a wait or a bot that cannot move now), only near the
    // marker in 2D, and only for a marker on the top surface. A marker at the height of a spawn on
    // another level (a cave under the bot) is not reached from above.
    return data.posFromSurface && botAI->CanMove() && !IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) &&
           data.pos.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(data.pos) <= POI_REACH_DISTANCE;
}

void NewRpgDoQuestAction::LogOtherContinent(uint32 questId, WorldPosition const& pos)
{
    if (pos.GetMapId() == bot->GetMapId())
        return;

    LOG_DEBUG("playerbots", "[New RPG] {} (level {}) travels to another continent for quest {}: map {} to {}, {:.0f} "
              "yards", bot->GetName(), bot->GetLevel(), questId, bot->GetMapId(), pos.GetMapId(),
              WorldPosition(bot).distance(pos));
}

bool NewRpgDoQuestAction::DoIncompleteQuest(NewRpgInfo::DoQuest& data)
{
    uint32 questId = data.questId;
    char const*& step = botAI->rpgInfo.questStep;
    if (data.pos != WorldPosition())
    {
        // the current objective is completed, clear and find a new objective later. objectiveIdx is -1 while heading to
        // turn-in; if the quest fell out of COMPLETE again there is no valid objective, so pick a fresh one as well.
        if (!NewRpgHelpers::IsQuestMarkerOpen(bot, data.quest, data.objectiveIdx))
        {
            data.lastReachPOI = 0;
            data.pos = WorldPosition();
            data.objectiveIdx = 0;
            data.pursuedLootGO.Clear();
            data.pursuedUseGO.Clear();
            data.pursuedUseTarget.Clear();
        }
    }
    if (data.pos == WorldPosition())
    {
        std::vector<POIInfo> poiInfo;
        if (!GetQuestPOIPosAndObjectiveIdx(questId, poiInfo, /*toComplete*/ false, /*otherMaps*/ true))
        {
            // can't find a poi pos to go, stop doing quest for now
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }
        POIInfo const& poi = poiInfo[PickQuestPoi(poiInfo)];
        int32 const objectiveIdx = poi.objectiveIdx;
        float dx = poi.pos.x, dy = poi.pos.y;

        // The probe from above gives the top surface: a roof, or the hill above a cave. The marker gives
        // the area; the destination is a spawn of the objective in it, near the bot.
        float const surfaceZ = GetSurfaceHeight(poi.mapId, dx, dy);
        float const dz = ResolveQuestPOIDest(data.quest, objectiveIdx, poi.mapId, dx, dy, surfaceZ);
        if (dz <= INVALID_HEIGHT)
        {
            botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }

        WorldPosition pos(poi.mapId, dx, dy, dz);
        LogOtherContinent(questId, pos);
        data.lastReachPOI = 0;
        data.pos = pos;
        data.posFromSurface = dz == surfaceZ;
        data.objectiveIdx = objectiveIdx;
        data.pursuedLootGO.Clear();
        data.pursuedUseGO.Clear();
        data.pursuedUseTarget.Clear();
    }

    bool const isExploring = data.objectiveIdx == NewRpgHelpers::QUEST_MARKER_EXPLORE &&
                             !NewRpgHelpers::GetExplorePlaces(questId).empty();
    if (isExploring && !data.lastReachPOI && TryExploreQuestPlace(data.quest))
    {
        // Once for each visit, as the client of a player does.
        data.lastReachPOI = getMSTime();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }

    if (GetDistanceTo(data.pos) > (isExploring ? EXPLORE_REACH_DISTANCE : 10.0f) && !data.lastReachPOI)
    {
        // yield to attack-anything if a quest mob is right next to us
        step = "leaves a quest creature on the way to the attack";
        // not while a creature hunts the bot that is too strong for it: it runs on (AttackersValue::RunsPast)
        if (!bot->IsInCombat() && HasNearbyQuestMob(15.0f))
            return false;

        // ... or to a creature that attacks the bot anyway. The status moves the bot before "attack anything" gets its
        // turn, so it must step back here.
        step = "leaves a creature on the way to the attack";
        if (HasCreatureAboutToAttack())
            return false;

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
        if (MoveFarTo(data.pos))
            return true;

        // The marker can be on a roof or a tree top above the bot, where the navmesh has no path. Near
        // it in 2D, the bot has arrived; otherwise nudge so next tick tries a new pos.
        if (!IsSurfaceArrival(data))
            return MoveRandomNear(10.0f);

        botAI->rpgInfo.moveFarRetry = 0;
    }
    // Now we are near the quest objective
    // kill mobs and looting quest should be done automatically by grind strategy

    if (!data.lastReachPOI)
    {
        NewRpgHelpers::CountPlaceReached(bot, data.pos);
        data.lastReachPOI = getMSTime();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }
    // stayed at this POI for more than 5 minutes
    if (GetMSTimeDiffToNow(data.lastReachPOI) >= poiStayTime)
    {
        bool hasProgression = false;
        int32 currentObjective = data.objectiveIdx;
        // check if the objective has progression
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        auto statusItr = bot->getQuestStatusMap().find(questId);
        if (statusItr == bot->getQuestStatusMap().end())
        {
            // Quest vanished from the log (rewarded/dropped) while this
            // state was still active — stop pursuing it.
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }
        QuestStatusData const& q_status = statusItr->second;
        if (currentObjective >= 0 && currentObjective < QUEST_OBJECTIVES_COUNT)
        {
            if (q_status.CreatureOrGOCount[currentObjective] != 0 && quest->RequiredNpcOrGoCount[currentObjective])
                hasProgression = true;
        }
        else if (currentObjective >= QUEST_OBJECTIVES_COUNT &&
                 currentObjective < QUEST_OBJECTIVES_COUNT + QUEST_ITEM_OBJECTIVES_COUNT)
        {
            if (q_status.ItemCount[currentObjective - QUEST_OBJECTIVES_COUNT] != 0 &&
                quest->RequiredItemCount[currentObjective - QUEST_OBJECTIVES_COUNT])
                hasProgression = true;
        }
        else if (NewRpgHelpers::IsMaterialMarker(currentObjective))
            hasProgression = bot->HasItemCount(NewRpgHelpers::GetQuestMarkerItem(quest, currentObjective));
        if (!hasProgression)
        {
            // we has reach the poi for more than 5 mins but no progession
            // may not be able to complete this quest, marked as abandoned
            botAI->BlockQuest(questId, QUEST_BLOCK_NO_PROGRESS);
            botAI->RecordQuestAbandoned(questId, QuestAbandonReason::NoProgress);
            LOG_DEBUG("playerbots", "[New RPG] {} marked as abandoned quest {}", bot->GetName(), questId);
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }
        // clear and select another poi later
        data.lastReachPOI = 0;
        data.pos = WorldPosition();
        data.objectiveIdx = 0;
        data.pursuedLootGO.Clear();
        data.pursuedUseGO.Clear();
        data.pursuedUseTarget.Clear();
        return true;
    }

    // at POI: drive toward specific objectives first
    step = "uses a quest item";
    if (TryUseQuestItem(data.pursuedUseGO, data.pursuedUseTarget))
        return true;
    step = "casts a spell for the quest";
    if (TryCastQuestSpell())
        return true;
    step = "talks for the quest";
    if (TryTalkToQuestCreature())
        return true;
    step = "clicks a creature";
    if (TryClickQuestCreature())
        return true;
    step = "buys a quest item";
    if (TryBuyQuestItem())
        return true;
    step = "loots an object";
    if (TryLootQuestGO(data.pursuedLootGO))
        return true;
    step = "uses an object";
    if (TryUseQuestGO(data.pursuedUseGO))
        return true;

    // How long a POI may stay dry (no quest mob/GO in sight) before the
    // scout below rotates to a different cluster.
    constexpr uint32 scoutTimeoutMs = 30 * 1000;

    // gather quests: roam for spawns. kill quests: yield to grind.
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (quest)
    {
        int32 obj = data.objectiveIdx;
        bool isGatherObjective = false;
        if (obj < QUEST_OBJECTIVES_COUNT)
        {
            int32 entry = quest->RequiredNpcOrGo[obj];
            if (entry < 0)  // GO objective
                isGatherObjective = true;
            if (entry == 0 && obj < QUEST_ITEM_OBJECTIVES_COUNT && quest->RequiredItemId[obj])
                isGatherObjective = true;
        }
        else if (NewRpgHelpers::GetQuestMarkerItem(quest, obj))
        {
            isGatherObjective = true;
        }
        // source-item quest: need to find the target to use it on
        if (quest->GetSrcItemId())
            isGatherObjective = true;

        if (isGatherObjective)
        {
            // Item objectives sourced from mob drops are kill quests in
            // disguise (venom sacs, spider legs): when a mob that can
            // drop the item is nearby, yield the tick so the grind
            // action picks it up. Under per-tick movement resolution
            // MoveRandomNear succeeds almost every tick, so without
            // this yield the bot roams the camp forever, surrounded by
            // the very mobs it needs to kill.
            step = "leaves a quest creature to the attack";
            if (HasNearbyQuestMob(30.0f))
                return false;

            // If the source mobs are in SIGHT but farther out, head to
            // the nearest one instead of camping the spot for local
            // respawns. Travel gets us within grind range, then the
            // yield above hands off to combat.
            step = "goes to a quest creature";
            if (Creature* mob = NearestQuestMob(sPlayerbotAIConfig.SightDistance))
            {
                if (MoveWorldObjectTo(mob->GetGUID()))
                    return true;

                // Under water, on another level, or next to the bot but not a target: take another one.
                if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
                    botAI->rpgInfo.SetQuestTargetUsed(mob->GetGUID(), UNREACHED_MOB_WAIT);
            }

            // Nothing to kill or gather in sight: roam briefly, but once
            // this cluster has been dry for the scout window, fall
            // THROUGH to the POI-rotation scout below and move to
            // another cluster (other Grellkin camps) instead of camping
            // respawns here forever.
            step = "looks around";
            if (!data.lastReachPOI || GetMSTimeDiffToNow(data.lastReachPOI) < scoutTimeoutMs)
                return MoveRandomNear(20.0f);
        }
    }

    // POI scout (kill AND dried-up gather): at POI for 30s+ with no
    // quest mob in sight means this cluster is empty. Switch to a
    // different POI candidate (>50y away) if one exists; otherwise roam
    // in place.
    if (data.lastReachPOI && GetMSTimeDiffToNow(data.lastReachPOI) >= scoutTimeoutMs &&
        !HasNearbyQuestMob(30.0f))
    {
        step = "found nothing, looks around";
        std::vector<POIInfo> poiInfo;
        if (GetQuestPOIPosAndObjectiveIdx(questId, poiInfo))
        {
            std::erase_if(poiInfo, [&](POIInfo const& poi)
                          { return data.pos.GetExactDist2d(poi.pos.x, poi.pos.y) <= 50.0f; });
            if (!poiInfo.empty())
            {
                // cmangos refreshes a travel target 5 times at most. Without a limit the bot walks from one
                // empty marker to the next, and the check on progress at one marker never comes.
                if (uint32 const progress = GetQuestProgress(bot, questId); progress != data.lastProgress)
                {
                    data.lastProgress = progress;
                    data.emptyMarkers = 0;
                }

                if (++data.emptyMarkers > MAX_EMPTY_MARKERS)
                {
                    botAI->BlockQuest(questId, QUEST_BLOCK_NO_PROGRESS);
                    botAI->RecordQuestAbandoned(questId, QuestAbandonReason::NoProgress);
                    LOG_DEBUG("playerbots", "[New RPG] {} marked as abandoned quest {}: {} empty markers",
                              bot->GetName(), questId, MAX_EMPTY_MARKERS);
                    botAI->rpgInfo.ChangeToIdle();
                    return true;
                }

                POIInfo const& poi = poiInfo[PickQuestPoi(poiInfo)];
                float px = poi.pos.x, py = poi.pos.y;

                // As for the first POI: go to a spawn of the objective, but not one at this spot.
                float const surfaceZ = GetSurfaceHeight(poi.mapId, px, py);
                float const dz =
                    ResolveQuestPOIDest(data.quest, poi.objectiveIdx, poi.mapId, px, py, surfaceZ, &data.pos);
                if (dz > INVALID_HEIGHT)
                {
                    data.pos = WorldPosition(poi.mapId, px, py, dz);
                    data.posFromSurface = dz == surfaceZ;
                    data.objectiveIdx = poi.objectiveIdx;
                    data.lastReachPOI = 0;
                    data.pursuedLootGO.Clear();
                    data.pursuedUseGO.Clear();
                    data.pursuedUseTarget.Clear();
                    return true;
                }
            }
        }
        return MoveRandomNear(20.0f);
    }

    // kill quest: walk toward the marker before handing off to grind.
    // lastReachPOI trips at ~10y so without this the bot fights on the
    // edge and never reaches the dense cluster. Skip if a quest mob is
    // in sight (might be the target) or a hostile is mid-pull.
    step = "leaves the creatures here to the attack";
    if (bot->GetDistance(data.pos) > 5.0f)
    {
        if (HasNearbyQuestMob(30.0f))
            return false;

        GuidVector nearby = AI_VALUE(GuidVector, "possible targets");
        bool hostileClose = false;
        for (ObjectGuid guid : nearby)
        {
            Unit* u = botAI->GetUnit(guid);
            if (u && u->IsAlive() && bot->GetDistance(u) < 15.0f)
            {
                hostileClose = true;
                break;
            }
        }
        if (!hostileClose)
            return MoveFarTo(data.pos);
    }

    // yield to grind
    return false;
}

bool NewRpgDoQuestAction::DoCompletedQuest(NewRpgInfo::DoQuest& data)
{
    uint32 questId = data.questId;
    Quest const* quest = data.quest;

    if (data.objectiveIdx != -1)
    {
        // if quest is completed, back to poi with -1 idx to reward
        BroadcastHelper::BroadcastQuestUpdateComplete(botAI, bot, quest);
        botAI->RecordQuestCompleted(questId);
        std::vector<POIInfo> poiInfo;
        if (!GetQuestPOIPosAndObjectiveIdx(questId, poiInfo, /*toComplete*/ true, /*otherMaps*/ true))
        {
            // can't find a poi pos to reward, stop doing quest for now
            botAI->rpgInfo.ChangeToIdle();
            return false;
        }
        assert(poiInfo.size() > 0);
        // now we get the place to get rewarded
        POIInfo const& poi = poiInfo[PickQuestPoi(poiInfo)];
        float dx = poi.pos.x, dy = poi.pos.y;

        // The probe from above gives the terrain. A quest ender can be on a platform or in a tower, so
        // go to its spawn.
        float const surfaceZ = GetSurfaceHeight(poi.mapId, dx, dy);
        float const dz = ResolveQuestTurnInDest(questId, poi.mapId, dx, dy, surfaceZ);
        if (dz <= INVALID_HEIGHT)
        {
            botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }

        WorldPosition pos(poi.mapId, dx, dy, dz);
        LogOtherContinent(questId, pos);
        data.lastReachPOI = 0;
        data.pos = pos;
        data.posFromSurface = dz == surfaceZ;
        data.objectiveIdx = -1;
    }

    if (data.pos == WorldPosition())
        return false;

    if (GetDistanceTo(data.pos) > 10.0f && !data.lastReachPOI)
    {
        // As on the way to the objective.
        if (HasCreatureAboutToAttack())
            return false;

        if (MoveFarTo(data.pos))
            return true;

        // As for the objective: near the marker in 2D, the bot has arrived.
        if (!IsSurfaceArrival(data))
            return MoveRandomNear(10.0f);

        botAI->rpgInfo.moveFarRetry = 0;
    }

    // Now we are near the qoi of reward
    // the quest should be rewarded by SearchQuestGiverAndAcceptOrReward
    if (!data.lastReachPOI)
    {
        NewRpgHelpers::CountPlaceReached(bot, data.pos);
        data.lastReachPOI = getMSTime();
        botAI->rpgInfo.startT += botAI->rpgInfo.EndTravel();
        return true;
    }
    // stayed at this POI for more than 5 minutes
    if (GetMSTimeDiffToNow(data.lastReachPOI) >= poiStayTime)
    {
        // e.g. Can not reward quest to gameobjects
        botAI->BlockQuest(questId, QUEST_BLOCK_NO_PROGRESS);
        botAI->RecordQuestAbandoned(questId, QuestAbandonReason::CannotTurnIn);
        LOG_DEBUG("playerbots", "[New RPG] {} marked as abandoned quest {}", bot->GetName(), questId);
        botAI->rpgInfo.ChangeToIdle();
        return true;
    }
    // waiting for SearchQuestGiverAndAcceptOrReward to pick up the NPC;
    // wander instead of false so we don't fall through to grind
    return MoveRandomNear(15.0f);
}
