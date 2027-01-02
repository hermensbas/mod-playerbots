/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BotActivity.h"
#include "BotActiveAloneNormalizer.h"
#include "Group.h"
#include "GuildOrderMgr.h"
#include "LFGMgr.h"
#include "LastMovementValue.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "SocialMgr.h"
#include "Timer.h"
#include "UpdateTime.h"
#include <algorithm>
#include <cmath>

namespace
{
// An answer is used this long (in ms). The second value spreads the checks of the bots.
constexpr uint32 ANSWER_TIME = 4500;
constexpr uint32 ANSWER_TIME_SPREAD = 500;

// A bot that wakes up (WakeUp) is active this long (in ms), to walk to a flight master or to board a ship.
constexpr uint32 WAKE_UP_TIME = 30 * IN_MILLISECONDS;

// Without this a bot that does not get on with its flight or ship would wake up again as soon as its pause begins.
constexpr uint32 MIN_PAUSE_TIME = MINUTE * IN_MILLISECONDS;

// A paused bot without a way is active at 1 in this many checks, to choose something to do. Less often when there are
// fewer turns (BotActiveAloneNormalizer).
constexpr float NO_PATH_CHANCE = 6.0f;

/// The state of a bot between two maps says nothing about its activity.
bool IsReady(Player const* bot)
{
    return bot && bot->GetSession() && !bot->GetSession()->IsLoggingOut() && bot->IsInWorld() &&
           !bot->GetMovementMgr().IsBeingTeleported() && !bot->IsDuringRemoveFromWorld();
}

/// Is there a player in the group of this bot?
bool IsGroupedWithPlayer(Player const* bot)
{
    Group const* group = bot->GetGroup();
    if (!group)
    {
        return false;
    }

    for (GroupReference const* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (!member || member == bot || !member->IsInWorld())
        {
            continue;
        }

        PlayerbotAI* memberAI = GET_PLAYERBOT_AI(member);
        if (!memberAI || memberAI->HasGameClientMaster())
        {
            return true;
        }
    }

    return false;
}

/// Each member of a group in the queue has the state itself. The core makes an entry for everyone that it is asked
/// about. A bot has one since its login (PlayerbotsMgr::AddPlayerbotData). A group would get it here, in a map thread.
bool IsInLfgQueue(Player const* bot)
{
    return sLFGMgr->isOptionEnabled(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER | lfg::LFG_OPTION_ENABLE_RAID_BROWSER |
                                    lfg::LFG_OPTION_ENABLE_SEASONAL_BOSSES) &&
           sLFGMgr->GetState(bot->GetGUID()) != lfg::LFG_STATE_NONE;
}
}  // namespace

BotActivity::Bracket BotActivity::GetBracket(Priority priority)
{
    switch (priority)
    {
        case Priority::WITH_PLAYER:
        case Priority::NEAR_PLAYER:
        case Priority::BATTLEGROUND:
            return {0.0f, 0.0f};
        case Priority::INSTANCE:
            return {0.0f, 5.0f};
        case Priority::COMBAT:
            return {0.0f, 10.0f};
        case Priority::BATTLEGROUND_QUEUE:
            return {0.0f, 20.0f};
        case Priority::LFG_QUEUE:
            return {0.0f, 30.0f};
        case Priority::AROUND_PLAYER:
            return {0.0f, 40.0f};
        case Priority::FORCED:
        case Priority::GUILD_WORK:
        case Priority::FLYING:
        case Priority::WOKEN_UP:
            return {0.0f, 50.0f};
        case Priority::NO_PATH:
            return {50.0f, 99.0f};
        case Priority::EMPTY_SERVER:
            return {0.0f, 100.0f};
        case Priority::PLAYER_ZONE:
            return {50.0f, 100.0f};
        case Priority::PLAYER_MAP:
            return {70.0f, 100.0f};
        case Priority::OTHER_MAP:
        default:
            return {80.0f, 100.0f};
    }
}

BotActivity::Priority BotActivity::GetPriority(ActivityType type) const
{
    Player* bot = _botAI->GetBot();

    if (_botAI->HasGameClientMaster() || IsGroupedWithPlayer(bot))
    {
        return Priority::WITH_PLAYER;
    }

    if (bot->InBattleground())
    {
        return Priority::BATTLEGROUND;
    }

    // The places of the players that the bot can meet. A hidden game master does not count.
    bool isAround = false, isInZone = false, isOnMap = false, isFriend = false, hasPlayers = false;
    float const radius = float(sPlayerbotAIConfig.BotActiveAloneForceWhenInRadius);
    float const farRadius = std::max(radius, bot->GetVisibilityRange() + sPlayerbotAIConfig.ReactDistance);
    for (Player* player : sRandomPlayerbotMgr.GetPlayers())
    {
        if (!player || !player->IsInWorld() || (player->IsGameMaster() && !player->isGMVisible()))
        {
            continue;
        }

        hasPlayers = true;
        if (sPlayerbotAIConfig.BotActiveAloneForceWhenIsFriend && player->GetSocial() &&
            player->GetSocial()->HasFriend(bot->GetGUID()))
        {
            isFriend = true;
        }

        if (player->FindMap() != bot->FindMap())
        {
            continue;
        }

        isOnMap = true;
        isInZone = isInZone || player->GetZoneId() == bot->GetZoneId();

        // A player can also look through the eyes of something else.
        float distance = bot->GetExactDist(player);
        if (WorldObject const* view = player->GetViewpoint())
        {
            distance = std::min(distance, bot->GetExactDist(view));
        }

        // Nothing below comes before this.
        if (distance < radius)
        {
            return Priority::NEAR_PLAYER;
        }

        isAround = isAround || distance < farRadius;
    }

    if (bot->GetMap()->IsDungeon())
    {
        return Priority::INSTANCE;
    }

    // Also on the way to its target.
    if (bot->IsInCombat() || bot->GetVictim())
    {
        return Priority::COMBAT;
    }

    if (bot->InBattlegroundQueue())
    {
        return Priority::BATTLEGROUND_QUEUE;
    }

    if (sPlayerbotAIConfig.RandomBotJoinLfg && IsInLfgQueue(bot))
    {
        return Priority::LFG_QUEUE;
    }

    if (isAround || (isInZone && sPlayerbotAIConfig.BotActiveAloneForceWhenInZone))
    {
        return Priority::AROUND_PLAYER;
    }

    if (isFriend || (isOnMap && sPlayerbotAIConfig.BotActiveAloneForceWhenInMap) ||
        (sPlayerbotAIConfig.BotActiveAloneForceWhenInGuild && _botAI->IsInRealGuild()))
    {
        return Priority::FORCED;
    }

    if (sPlayerbotAIConfig.BotActiveAloneForceWhenGuildOrder && HasGuildWork())
    {
        return Priority::GUILD_WORK;
    }

    if (_botAI->IsAirborne())
    {
        return Priority::FLYING;
    }

    if (_wakeUpTime && GetMSTimeDiffToNow(_wakeUpTime) < WAKE_UP_TIME)
    {
        return Priority::WOKEN_UP;
    }

    if (ShouldChooseSomething(type))
    {
        return Priority::NO_PATH;
    }

    if (!hasPlayers)
    {
        return Priority::EMPTY_SERVER;
    }

    if (!isOnMap)
    {
        return Priority::OTHER_MAP;
    }

    return isInZone ? Priority::PLAYER_ZONE : Priority::PLAYER_MAP;
}

bool BotActivity::ShouldChooseSomething(ActivityType type) const
{
    // Not for a bot that is active already, or it could pause in the middle of its turn. MinimalMove does not move the
    // members of a group.
    return sPlayerbotAIConfig.EnableMinimalMove && !_answers[type].isAllowed &&
           frand(0.0f, NO_PATH_CHANCE) < sBotActiveAloneNormalizer.GetTurnPart() &&
           (_botAI->GetBot()->GetGroup() ||
            _botAI->GetAiObjectContext()->GetValue<LastMovement&>("last movement")->Get().lastPath.empty());
}

bool BotActivity::HasGuildWork() const
{
    GuildPlanPtr const plan = sGuildOrderMgr.GetPlan(_botAI->GetBot()->GetGuildId());
    return plan && (plan->isMeeting || _botAI->GetAiObjectContext()->GetValue<GuildOrderPtr>("guild order")->Get());
}

bool BotActivity::IsServerSlow()
{
    return sPlayerbotAIConfig.BotActiveAloneSmartScale &&
           sWorldUpdateTime.GetAverageUpdateTime() > sPlayerbotAIConfig.BotActiveAloneSmartScaleStartAtMean;
}

// SmartScale. 100 percent while the server is fast, less when its average update time ("Mean" in ".server info") comes
// near the limit. It is for a server that gets slow for a while, and not for the normal number of active bots: that is
// the work of BotActiveAloneNormalizer. cmangos moves this value step by step to hold an update time
// (RandomPlayerbotMgr::ScaleBotActivity), which takes minutes. Here it follows from the time, so players feel it at
// once.
float BotActivity::GetServerActivity()
{
    if (!sPlayerbotAIConfig.BotActiveAloneSmartScale)
    {
        return 100.0f;
    }

    float const updateTime = float(sWorldUpdateTime.GetAverageUpdateTime());
    float const start = float(sPlayerbotAIConfig.BotActiveAloneSmartScaleStartAtMean);
    float const full = float(sPlayerbotAIConfig.BotActiveAloneSmartScaleFullAtMean);
    if (updateTime <= start)
    {
        return 100.0f;
    }

    return updateTime < full ? 100.0f * (full - updateTime) / (full - start) : 0.0f;
}

// A number from 0 to 100, different for each bot. The bots with the lowest numbers are active. The numbers move up
// slowly, so each bot has its turn. How long a turn takes is different for each bot: from
// BotActiveAlone.DurationSeconds.Min to .Max. So they do not wake up together.
float BotActivity::GetTurn() const
{
    // The bots of a group are active together.
    Player const* bot = _botAI->GetBot();
    Group const* group = bot->GetGroup();
    ObjectGuid const guid = group ? group->GetLeaderGUID() : bot->GetGUID();

    float const shortest = float(std::max<uint32>(1, sPlayerbotAIConfig.BotActiveAloneMinDurationSeconds));
    float const longest = std::max(shortest, float(sPlayerbotAIConfig.BotActiveAloneMaxDurationSeconds));
    float const duration = shortest + (longest - shortest) / 99.0f *
                                          float(PlayerbotAI::GetFixedNumber(guid, BotTypeNumber::TURN_TYPE_NUMBER));
    double const turns = sBotActiveAloneNormalizer.GetTurnClock() / duration;
    return float(std::fmod(PlayerbotAI::GetFixedNumber(guid, BotTypeNumber::ACTIVITY_TYPE_NUMBER) + turns, 100.0));
}

void BotActivity::WakeUp()
{
    _wakeUpTime = getMSTime();
    _answers[ALL_ACTIVITY].time = 0;
}

void BotActivity::UpdatePeace()
{
    // The surroundings as in cmangos (Map::Update), where they rest for all bots, not only for the paused ones. Without
    // the flag an attack would wake the bot up, for a fight that nobody sees. In a fight it is active, so none ends
    // here.
    Player* bot = _botAI->GetBot();
    bool const shouldHavePeace = !IsActive() && !bot->IsInCombat();
    if (shouldHavePeace ? bot->IsImmuneToNPC() : !_isInPeace)
    {
        return;
    }

    _isInPeace = shouldHavePeace;
    bot->SetKeepsSurroundingsActive(!shouldHavePeace);
    bot->SetImmuneToNPC(shouldHavePeace, /*keepCombat*/ true);
    if (Guardian* pet = bot->GetGuardianPet())
    {
        pet->SetImmuneToNPC(shouldHavePeace, /*keepCombat*/ true);
    }
}

bool BotActivity::HasRested() const
{
    return GetMSTimeDiffToNow(_pauseStart) >= MIN_PAUSE_TIME;
}

bool BotActivity::Calculate(ActivityType type)
{
    if (sPlayerbotAIConfig.BotActiveAlone >= 100 && !sPlayerbotAIConfig.BotActiveAloneSmartScale)
    {
        return true;
    }

    // A new bot is paused.
    if (!_pauseStart)
    {
        _pauseStart = getMSTime();
    }

    Priority const priority = GetPriority(type);
    if (type == ALL_ACTIVITY)
    {
        _isNeededByPlayer = priority == Priority::WITH_PLAYER || priority == Priority::NEAR_PLAYER ||
                            priority == Priority::BATTLEGROUND || priority == Priority::AROUND_PLAYER ||
                            priority == Priority::FORCED;
    }

    // Where a player can see it, or when it counts, a bot really walks and has all its reactions.
    if (type == DETAILED_MOVE_ACTIVITY &&
        (priority == Priority::INSTANCE || priority == Priority::COMBAT || priority == Priority::AROUND_PLAYER))
    {
        return true;
    }

    if (type == REACT_ACTIVITY && priority == Priority::INSTANCE)
    {
        return true;
    }

    Bracket const bracket = GetBracket(priority);
    float const serverActivity = GetServerActivity();
    float activePercent = 0.0f;
    if (serverActivity >= bracket.all)
    {
        activePercent = 100.0f;
    }
    else if (serverActivity > bracket.first)
    {
        activePercent = 100.0f * (serverActivity - bracket.first) / (bracket.all - bracket.first);
    }

    // No reason of its own: the bots take turns.
    if (bracket.all >= 100.0f)
    {
        activePercent *= sBotActiveAloneNormalizer.GetTurnPercent() / 100.0f;
    }

    return GetTurn() < activePercent;
}

bool BotActivity::IsAllowed(ActivityType type, bool checkNow)
{
    // Packets are always handled, for example an invitation to a group.
    if (type == PACKET_ACTIVITY)
    {
        return true;
    }

    if (type != DETAILED_MOVE_ACTIVITY && type != REACT_ACTIVITY && type != GRIND_ACTIVITY)
    {
        type = ALL_ACTIVITY;
    }

    Answer& answer = _answers[type];
    Player const* bot = _botAI->GetBot();
    if (!IsReady(bot))
    {
        return answer.isAllowed;
    }

    uint32 const answerTime = ANSWER_TIME + bot->GetGUID().GetCounter() % ANSWER_TIME_SPREAD;
    if (checkNow || !answer.time || GetMSTimeDiffToNow(answer.time) >= answerTime)
    {
        bool const wasAllowed = answer.isAllowed;
        answer.isAllowed = Calculate(type);
        answer.time = getMSTime();

        // The time limits of a trip or a quest place stand still while the bot is paused.
        if (type == ALL_ACTIVITY && wasAllowed && !answer.isAllowed)
        {
            _pauseStart = answer.time;
        }
        else if (type == ALL_ACTIVITY && !wasAllowed && answer.isAllowed && _pauseStart)
        {
            _botAI->rpgInfo.AddPause(GetMSTimeDiffToNow(_pauseStart));
        }
    }

    return answer.isAllowed;
}
