/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ReviveFromCorpseAction.h"
#include "BotEventCounter.h"
#include "Corpse.h"
#include "Event.h"
#include "FleeManager.h"
#include "GameGraveyard.h"
#include "MapMgr.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "RandomPlayerbotMgr.h"
#include "ServerFacade.h"
#include <algorithm>

// Top of the default start-zone brackets (Playerbots.ZoneBracket.*).
constexpr uint32 START_ZONE_GRAVEYARD_MAX_LEVEL = 12;

// After this many deaths without experience in between, a random bot revives at another place. At its corpse 3 of 10
// bots die again within 5 minutes, at the graveyard 2 of 10, and at a random place 1 of 20.
constexpr uint32 DEATHS_BEFORE_TELEPORT = 2;
// After this many, a bot does not run to its corpse any more.
constexpr uint32 DEATHS_BEFORE_SPIRIT_HEALER = 3;

// A ghost that is dead for longer than this, in seconds, teleports to the graveyard (cmangos).
constexpr time_t MAX_GRAVEYARD_WALK_TIME = 10 * MINUTE;

// A safe spot beside the corpse counts this long, in milliseconds. The search for it looks at hundreds of places.
constexpr uint32 SAFE_SPOT_KEEP_TIME = 3 * IN_MILLISECONDS;

/// Sends a bot that died too often at one place to another one.
/// @return true when it did
static bool GoElsewhereAfterDeaths(PlayerbotAI* botAI)
{
    // Not away from a player or a group.
    Player* bot = botAI->GetBot();
    if (botAI->HasGameClientMaster() || bot->GetGroup() || !sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        return false;
    }

    AiObjectContext* context = botAI->GetAiObjectContext();
    if (AI_VALUE(uint32, "death count") < DEATHS_BEFORE_TELEPORT)
    {
        return false;
    }

    SET_AI_VALUE(uint32, "death count", 0);
    LOG_DEBUG("playerbots", "Bot {} died {} times in a row, revives at another place", bot->GetName(),
              DEATHS_BEFORE_TELEPORT);
    sRandomPlayerbotMgr.Revive(bot);
    return true;
}

bool ReviveFromCorpseAction::Execute(Event event)
{
    // BG ghosts are revived by spirit healer waves; teleporting to a world graveyard removes them from the BG.
    if (bot->InBattleground())
    {
        return false;
    }

    Player* groupLeader = botAI->GetGroupLeader();
    Corpse* corpse = bot->GetCorpse();

    // follow group Leader when group Leader revives
    WorldPacket& p = event.getPacket();
    if (!p.empty() && p.GetOpcode() == CMSG_RECLAIM_CORPSE && groupLeader && !corpse && bot->IsAlive())
    {
        if (ServerFacade::instance().IsDistanceLessThan(AI_VALUE2(float, "distance", "group leader"),
                                                        sPlayerbotAIConfig.FarDistance))
        {
            if (!botAI->HasFollowStrategy())
            {
                botAI->TellMasterNoFacing("Welcome back!");
                botAI->ChangeStrategy(std::string("-stay,+") + sPlayerbotAIConfig.GetFollowStrategy(),
                                      BOT_STATE_NON_COMBAT);
                return true;
            }
        }
    }

    if (!corpse)
    {
        return false;
    }

    // The core refuses the request before the end of the delay after a death.
    if (corpse->GetGhostTime() + bot->GetCorpseReclaimDelay(corpse->GetType() == CORPSE_RESURRECTABLE_PVP) >
        time(nullptr))
    {
        return false;
    }

    if (groupLeader)
    {
        // First the map: the corpse is in a list of the map of the leader, and another thread can change that list.
        // Also a bot (cmangos): so the group starts again together.
        if (groupLeader != bot && botAI->IsSafe(groupLeader) && groupLeader->isDead() && groupLeader->GetCorpse() &&
            ServerFacade::instance().IsDistanceLessThan(AI_VALUE2(float, "distance", "group leader"),
                                                        sPlayerbotAIConfig.FarDistance))
        {
            return false;
        }
    }

    LOG_DEBUG("playerbots", "Bot {} {}:{} <{}> revives at body", bot->GetGUID().ToString().c_str(),
              bot->GetTeamId() == TEAM_ALLIANCE ? "A" : "H", bot->GetLevel(), bot->GetName().c_str());
    sBotEventCounter.Add(bot, BotEvent::REVIVED_AT_CORPSE);

    bot->GetMotionMaster()->Clear();
    bot->StopMoving();

    WorldPacket packet(CMSG_RECLAIM_CORPSE);
    packet << bot->GetGUID();
    bot->GetSession()->HandleReclaimCorpseOpcode(packet);

    return true;
}

WorldPosition FindCorpseAction::GetSafeSpot(WorldPosition const& corpsePos, float maxDistance)
{
    // A ghost that waits for its player, or for an enemy to leave, asks ten times in a second.
    if (_safeSpotTime && GetMSTimeDiffToNow(_safeSpotTime) < SAFE_SPOT_KEEP_TIME &&
        _safeSpot.fDist(corpsePos) <= CORPSE_RECLAIM_RADIUS)
    {
        return _safeSpot;
    }

    _safeSpot = SearchSafeSpot(corpsePos, maxDistance);
    _safeSpotTime = getMSTime();
    return _safeSpot;
}

WorldPosition FindCorpseAction::SearchSafeSpot(WorldPosition const& corpsePos, float maxDistance) const
{
    FleeManager manager(bot, maxDistance, 0.0f, urand(0, 1), corpsePos);
    if (!manager.isUseful())
    {
        return corpsePos;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (manager.CalculateDestination(&x, &y, &z, /*onlyQuiet*/ true))
    {
        return WorldPosition(corpsePos.GetMapId(), x, y, z);
    }

    context->GetValue<bool>("manual bool", "enemies near corpse")->Set(true);
    return corpsePos;
}

bool FindCorpseAction::Execute(Event /*event*/)
{
    if (bot->InBattleground())
    {
        return false;
    }

    Player* groupLeader = botAI->GetGroupLeader();
    Corpse* corpse = bot->GetCorpse();
    if (!corpse)
    {
        return false;
    }

    // From cmangos: next to the player who leads the group it follows.
    if (groupLeader && groupLeader != bot && !GET_PLAYERBOT_AI(groupLeader) && botAI->IsSafe(groupLeader) &&
        bot->GetDistance2d(groupLeader) < sPlayerbotAIConfig.FarDistance)
    {
        return false;
    }

    if (GoElsewhereAfterDeaths(botAI))
    {
        return true;
    }

    WorldPosition botPos(bot);
    WorldPosition corpsePos(corpse);
    WorldPosition moveToPos = corpsePos;
    WorldPosition leaderPos(groupLeader);

    float reclaimDist = CORPSE_RECLAIM_RADIUS - 5.0f;
    float corpseDist = botPos.distance(corpsePos);
    int64 deadTime = time(nullptr) - corpse->GetGhostTime();

    bool moveToLeader = groupLeader && groupLeader != bot && leaderPos.fDist(corpsePos) < reclaimDist;

    // Should we ressurect? If so, return false.
    if (corpseDist < reclaimDist)
    {
        if (moveToLeader)  // We are near group leader.
        {
            if (botPos.fDist(leaderPos) < sPlayerbotAIConfig.SpellDistance)
            {
                return false;
            }
        }
        else if (deadTime > 8 * MINUTE)  // We have walked too long already.
        {
            return false;
        }
        else
        {
            GuidVector units = AI_VALUE(GuidVector, "possible targets no los");
            if (botPos.getUnitsAggro(units, bot) == 0)
            {
                return false;
            }

            // From an enemy player no spot nearby is safe. So it waits, and does not search on each turn.
            if (std::ranges::all_of(units, [](ObjectGuid guid) { return guid.IsPlayer(); }))
            {
                return true;
            }
        }
    }

    // A ghost on its way goes on. A safe spot would change nothing now.
    bool const isActive = botAI->AllowActivity(ALL_ACTIVITY);
    if (isActive && bot->isMoving())
    {
        return true;
    }

    // If we are getting close move to a save ressurrection spot instead of just the corpse.
    if (corpseDist < sPlayerbotAIConfig.ReactDistance)
    {
        moveToPos = moveToLeader ? leaderPos : GetSafeSpot(corpsePos, reclaimDist);
    }

    // Actual mobing part.
    bool moved = false;

    if (!isActive)
    {
        uint32 delay = ServerFacade::instance().GetDistance2d(bot, corpse) /
                       bot->GetSpeed(MOVE_RUN);        // Time a bot would take to travel to it's corpse.
        delay = std::min(delay, uint32(10 * MINUTE));  // Cap time to get to corpse at 10 minutes.

        if (deadTime > delay)
        {
            bot->GetMotionMaster()->Clear();
            bot->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED | AURA_INTERRUPT_FLAG_CHANGE_MAP);
            bot->GetMovementMgr().TeleportTo(moveToPos.GetMapId(), moveToPos.GetPositionX(), moveToPos.GetPositionY(),
                                             moveToPos.GetPositionZ(), 0);
        }

        moved = true;
    }
    else
    {
        if (deadTime < 10 * MINUTE && AI_VALUE(uint32, "death count") < DEATHS_BEFORE_SPIRIT_HEALER &&
            !AI_VALUE2(bool, "manual bool", "no way to corpse"))
        {
            // The long way over the travel nodes, as in cmangos.
            moved = JourneyTo(moveToPos) || (moveToPos != corpsePos && JourneyTo(corpsePos));

            // One decision for each death. Otherwise a ghost that can walk a part of both ways goes up and down
            // between its corpse and the graveyard.
            if (!moved && corpseDist > reclaimDist && botAI->CanMove())
            {
                SET_AI_VALUE2(bool, "manual bool", "no way to corpse", true);
            }
        }

        // From cmangos: with a player as its master only by order ("revive"). It would be sick for 10 minutes.
        if (!moved && (!botAI->HasGameClientMaster() || botAI->GetMaster() == bot))
        {
            moved = botAI->DoSpecificAction("spirit healer", Event(), true);
        }
    }

    return moved;
}

bool FindCorpseAction::isUseful()
{
    if (bot->InBattleground())
    {
        return false;
    }

    return bot->GetCorpse();
}

// cmangos BestGraveyardValue: "Revive near travel target if it's far away from last death". The ghost goes past the
// place that killed the bot, and the trip goes on from there.
GraveyardStruct const* SpiritHealerAction::GetGraveNearDestination()
{
    NewRpgInfo const& info = botAI->rpgInfo;
    WorldPosition const& destination = info.moveFarPos;
    if (!info.IsTraveling() || destination.GetMapId() != bot->GetMapId() || botAI->HasGameClientMaster())
    {
        return nullptr;
    }

    uint32 zoneId = 0;
    uint32 areaId = 0;
    sMapMgr->GetZoneAndAreaId(bot->GetPhaseMask(), zoneId, areaId, destination.GetMapId(), destination.GetPositionX(),
                              destination.GetPositionY(), destination.GetPositionZ());
    GraveyardStruct const* grave = sGraveyard->GetClosestGraveyard(
        destination.GetMapId(), destination.GetPositionX(), destination.GetPositionY(), destination.GetPositionZ(),
        bot->GetTeamId(), areaId, zoneId, bot->getClass() == CLASS_DEATH_KNIGHT);
    Corpse const* corpse = bot->GetCorpse();
    if (!grave || !corpse || grave->Map != corpse->GetMapId() ||
        corpse->GetExactDist2d(grave->x, grave->y) <= sPlayerbotAIConfig.ReactDistance)
    {
        return nullptr;
    }

    return grave;
}

GraveyardStruct const* SpiritHealerAction::GetGrave(bool startZone)
{
    if (!startZone)
    {
        // From cmangos: near the one that it follows.
        Player* leader = botAI->HasFollowStrategy() ? botAI->GetGroupLeader() : nullptr;
        if (leader && leader != bot && botAI->IsSafe(leader))
        {
            if (GraveyardStruct const* grave = sGraveyard->GetClosestGraveyard(leader, bot->GetTeamId()))
            {
                return grave;
            }
        }

        if (GraveyardStruct const* grave = GetGraveNearDestination())
        {
            return grave;
        }
    }

    GraveyardStruct const* ClosestGrave = nullptr;
    GraveyardStruct const* NewGrave = nullptr;

    ClosestGrave = sGraveyard->GetClosestGraveyard(bot, bot->GetTeamId());
    GraveyardStruct const* ownGrave = ClosestGrave;

    if (!startZone && ClosestGrave)
    {
        return ClosestGrave;
    }

    if (botAI->HasFollowStrategy() && botAI->GetGroupLeader() && botAI->GetGroupLeader() != bot)
    {
        Player* groupLeader = botAI->GetGroupLeader();
        if (groupLeader && groupLeader != bot)
        {
            ClosestGrave = sGraveyard->GetClosestGraveyard(groupLeader, bot->GetTeamId());

            if (ClosestGrave)
            {
                return ClosestGrave;
            }
        }
    }

    if (ownGrave && bot->GetLevel() > START_ZONE_GRAVEYARD_MAX_LEVEL)
    {
        return ownGrave;
    }

    std::vector<uint32> races;

    if (bot->GetTeamId() == TEAM_ALLIANCE)
    {
        races = {RACE_HUMAN, RACE_DWARF, RACE_GNOME, RACE_NIGHTELF, RACE_DRAENEI};
    }
    else
    {
        races = {RACE_ORC, RACE_TROLL, RACE_TAUREN, RACE_UNDEAD_PLAYER, RACE_BLOODELF};
    }

    float graveDistance = -1;

    WorldPosition botPos(bot);

    for (auto race : races)
    {
        for (uint32 cls = 0; cls < MAX_CLASSES; cls++)
        {
            PlayerInfo const* info = sObjectMgr->GetPlayerInfo(race, cls);
            if (!info || info->mapId != bot->GetMapId())
            {
                continue;
            }

            uint32 areaId = 0;
            uint32 zoneId = 0;
            sMapMgr->GetZoneAndAreaId(bot->GetPhaseMask(), zoneId, areaId, info->mapId, info->positionX,
                                      info->positionY, info->positionZ);

            NewGrave = sGraveyard->GetClosestGraveyard(info->mapId, info->positionX, info->positionY, info->positionZ,
                                                       bot->GetTeamId(), areaId, zoneId, cls == CLASS_DEATH_KNIGHT);
            if (!NewGrave)
            {
                continue;
            }

            WorldPosition gravePos(NewGrave->Map, NewGrave->x, NewGrave->y, NewGrave->z);

            float newDist = botPos.fDist(gravePos);

            if (graveDistance < 0 || newDist < graveDistance)
            {
                ClosestGrave = NewGrave;
                graveDistance = newDist;
            }
        }
    }

    return ClosestGrave;
}

bool SpiritHealerAction::Execute(Event /*event*/)
{
    // GetGrave() picks world graveyards; teleporting there from a BG removes the bot from it.
    if (bot->InBattleground())
    {
        return false;
    }

    Corpse* corpse = bot->GetCorpse();
    if (!corpse)
    {
        botAI->TellError("I am not a spirit");
        return false;
    }

    // Most bots come back at the graveyard. cmangos too looks at the number of deaths before anything else.
    if (GoElsewhereAfterDeaths(botAI))
    {
        return true;
    }

    time_t const deadTime = time(nullptr) - corpse->GetGhostTime();

    GraveyardStruct const* grave = GetGrave(deadTime > 15 * MINUTE || AI_VALUE(uint8, "durability") < 10);
    if (!grave)
    {
        return botAI->DoSpecificAction("repop", Event(), true);
    }

    // As in cmangos, the bot revives at the graveyard also when it does not see the spirit healer.
    if (grave->Map == bot->GetMapId() && bot->GetDistance2d(grave->x, grave->y) < sPlayerbotAIConfig.SpellDistance)
    {
        LOG_DEBUG("playerbots", "Bot {} {}:{} <{}> revives at spirit healer", bot->GetGUID().ToString().c_str(),
                  bot->GetTeamId() == TEAM_ALLIANCE ? "A" : "H", bot->GetLevel(), bot->GetName());
        sBotEventCounter.Add(bot, BotEvent::REVIVED_AT_GRAVEYARD);
        // The graveyard can be past the town of the trip: go on to the destination.
        botAI->rpgInfo.routeTown = WorldPosition();
        // As for players: the sickness, and a quarter of the gear.
        bot->ResurrectPlayer(0.5f, /*applySickness*/ true);
        bot->DurabilityLossAll(0.25f, true);
        bot->SpawnCorpseBones();
        context->GetValue<Unit*>("current target")->Set(nullptr);
        bot->SetTarget();
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("hello", "Hello", {}));
        return true;
    }

    if (bot->isMoving() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return true;
    }

    if (deadTime < MAX_GRAVEYARD_WALK_TIME && JourneyTo(grave->Map, grave->x, grave->y, grave->z))
    {
        return true;
    }

    bot->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED | AURA_INTERRUPT_FLAG_CHANGE_MAP);
    return bot->GetMovementMgr().TeleportTo(grave->Map, grave->x, grave->y, grave->z, 0.0f);
}

bool SpiritHealerAction::isUseful()
{
    return bot->HasPlayerFlag(PLAYER_FLAGS_GHOST);
}
