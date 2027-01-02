/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ReleaseSpiritAction.h"
#include "Battleground.h"
#include "Corpse.h"
#include "Event.h"
#include "GameGraveyard.h"
#include "Log.h"
#include "NearestNpcsValue.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "ServerFacade.h"

// ReleaseSpiritAction implementation
bool ReleaseSpiritAction::Execute(Event event)
{
    // The client of a player gives this order by itself when the player releases. The living go on.
    if (bot->IsAlive())
    {
        return false;
    }

    if (bot->GetCorpse() && bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault("release_spirit_already_spirit",
                                                                                   "I am already a spirit", {}));
        return false;
    }

    WorldPacket const& packet = event.getPacket();
    const std::string message =
        !packet.empty() && packet.GetOpcode() == CMSG_REPOP_REQUEST
            ? PlayerbotTextMgr::instance().GetBotTextOrDefault("release_spirit_releasing", "Releasing...", {})
            : PlayerbotTextMgr::instance().GetBotTextOrDefault("release_spirit_meet_graveyard",
                                                               "Meet me at the graveyard", {});
    botAI->TellMasterNoFacing(message);

    RepairForPlayer();
    LogRelease("released");

    WorldPacket releasePacket(CMSG_REPOP_REQUEST);
    releasePacket << uint8(0);
    bot->GetSession()->HandleRepopRequestOpcode(releasePacket);

    return true;
}

// A player should not have to think of the gear of the bots in the group. Other bots go to a vendor, as in cmangos.
void ReleaseSpiritAction::RepairForPlayer()
{
    if (botAI->HasGameClientMaster())
    {
        bot->DurabilityRepairAll(false, 1.0f, false);
    }
}

void ReleaseSpiritAction::LogRelease(std::string const& releaseMsg) const
{
    const std::string teamPrefix = bot->GetTeamId() == TEAM_ALLIANCE ? "A" : "H";

    LOG_DEBUG("playerbots", "Bot {} {}:{} <{}> {}", bot->GetGUID().ToString().c_str(), teamPrefix, bot->GetLevel(),
              bot->GetName().c_str(), releaseMsg.c_str());
}

// AutoReleaseSpiritAction implementation
bool AutoReleaseSpiritAction::Execute(Event /*event*/)
{
    // In a battleground the ghost waits for the spirit healer, and this action comes again until then.
    if (!bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        RepairForPlayer();
        LogRelease("auto released");

        WorldPacket packet(CMSG_REPOP_REQUEST);
        packet << uint8(0);
        bot->GetSession()->HandleRepopRequestOpcode(packet);
    }

    if (bot->InBattleground())
    {
        HandleBattlegroundSpiritHealer();
    }

    botAI->SetNextCheckDelay(1000);
    return true;
}

bool AutoReleaseSpiritAction::isUseful()
{
    if (!bot->isDead() || bot->InArena())
    {
        return false;
    }

    if (bot->InBattleground())
    {
        return ShouldDelayBattlegroundRelease();
    }

    if (bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        return false;
    }

    return ShouldAutoRelease();
}

void AutoReleaseSpiritAction::HandleBattlegroundSpiritHealer()
{
    constexpr uint32_t RESURRECT_DELAY = 15;
    const time_t now = time(nullptr);

    if ((now - m_bgGossipTime < RESURRECT_DELAY) && bot->HasAura(SPELL_WAITING_FOR_RESURRECT))
    {
        return;
    }

    float bgRange = 2000.0f;
    // Also without line of sight: before the start the graveyard of Warsong Gulch is inside the base.
    GuidVector npcs = NearestNpcsValue(botAI, bgRange, /*ignoreLos*/ true);
    Unit* spiritHealer = nullptr;

    for (auto const& guid : npcs)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (unit && unit->IsFriendlyTo(bot) && unit->IsSpiritService() &&
            (!spiritHealer || bot->GetDistance(unit) < bot->GetDistance(spiritHealer)))
        {
            spiritHealer = unit;  // nearest: the list is not sorted
        }
    }

    if (!spiritHealer)
    {
        return;
    }

    if (bot->GetDistance(spiritHealer) >= INTERACTION_DISTANCE)
    {
        // Bot needs to actually click spirit-healer in BG to get res timer going
        // and in IOC it's not within clicking range when they res in own base

        // Teleport to nearest friendly Spirit Healer when not currently in range of one.
        bot->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED | AURA_INTERRUPT_FLAG_CHANGE_MAP);
        bot->GetMovementMgr().TeleportTo(bot->GetMapId(), spiritHealer->GetPositionX(), spiritHealer->GetPositionY(),
                                         spiritHealer->GetPositionZ(), 0.f);
        RESET_AI_VALUE(bool, "combat::self target");
        RESET_AI_VALUE(WorldPosition, "current position");
    }
    else if (!IsSelfBot(bot))
    {
        m_bgGossipTime = now;
        WorldPacket packet(CMSG_GOSSIP_HELLO);
        packet << spiritHealer->GetGUID();
        bot->GetSession()->HandleGossipHelloOpcode(packet);
    }
}

bool AutoReleaseSpiritAction::ShouldAutoRelease() const
{
    if (!bot->GetGroup())
    {
        return true;
    }

    Player* groupLeader = botAI->GetGroupLeader();
    if (!groupLeader || (groupLeader == bot && !IsSelfBot(bot)))
    {
        return true;
    }

    if (!botAI->HasGameClientMaster())
    {
        return true;
    }

    if (groupLeader->GetMapId() == bot->GetMapId() && bot->GetMap() &&
        (bot->GetMap()->IsRaid() || bot->GetMap()->IsDungeon()))
    {
        return false;
    }

    return ServerFacade::instance().IsDistanceGreaterThan(AI_VALUE2(float, "distance", "group leader"),
                                                          sPlayerbotAIConfig.SightDistance);
}

bool AutoReleaseSpiritAction::ShouldDelayBattlegroundRelease() const
{
    // The below delays release to spirit with 6 seconds.
    // This prevents currently casted (ranged) spells to be re-directed to the died bot's ghost.

    // If the bot already is a spirit, reset release time and return true
    if (bot->HasPlayerFlag(PLAYER_FLAGS_GHOST))
    {
        botAI->bgReleaseAttemptTime = 0;
        return true;
    }

    // Delay release to spirit.
    const time_t now = time(nullptr);
    constexpr time_t RELEASE_DELAY = 6;

    if (botAI->bgReleaseAttemptTime == 0)
    {
        botAI->bgReleaseAttemptTime = now;
    }

    if (now - botAI->bgReleaseAttemptTime < RELEASE_DELAY)
    {
        return false;
    }

    botAI->bgReleaseAttemptTime = 0;
    return true;
}

bool RepopAction::Execute(Event /*event*/)
{
    LOG_DEBUG("playerbots", "Bot {} <{}> repops from ({:.0f},{:.0f},{:.0f}) map {}", bot->GetGUID().ToString(),
              bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());

    context->GetValue<uint32>("death count")->Set(0);

    if (bot->isDead())
    {
        bot->ResurrectPlayer(1.0f);
        bot->SpawnCorpseBones();
    }

    botAI->LeaveOrDisbandGroup();

    WorldLocation destination(bot->m_homebindMapId, bot->m_homebindX, bot->m_homebindY, bot->m_homebindZ, 0.0f);
    if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(bot->getRace(), bot->getClass()))
    {
        destination = WorldLocation(info->mapId, info->positionX, info->positionY, info->positionZ, info->orientation);
    }

    botAI->TeleportTo(destination, true);
    RESET_AI_VALUE(bool, "combat::self target");
    RESET_AI_VALUE(WorldPosition, "current position");
    return true;
}

bool RepopAction::isUseful()
{
    return !bot->InBattleground() && !botAI->HasGameClientMaster();
}

// SelfResurrectAction implementation for Warlock's Soulstone Resurrection/Shaman's Reincarnation
bool SelfResurrectAction::Execute(Event /*event*/)
{
    if (!bot->IsAlive() && bot->GetUInt32Value(PLAYER_SELF_RES_SPELL))
    {
        WorldPacket packet(CMSG_SELF_RES);
        bot->GetSession()->HandleSelfResOpcode(packet);
        return true;
    }
    return false;
}
bool SelfResurrectAction::isUseful()
{
    return !bot->IsAlive() && bot->GetUInt32Value(PLAYER_SELF_RES_SPELL);
}
