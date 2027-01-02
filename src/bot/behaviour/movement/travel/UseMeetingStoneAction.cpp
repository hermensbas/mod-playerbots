/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UseMeetingStoneAction.h"
#include "Battleground.h"
#include "Event.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "PositionValue.h"

bool UseMeetingStoneAction::Execute(Event event)
{
    // It looks around the player, who can be on another map.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    Player* master = GetMaster();
    if (!master)
    {
        return false;
    }

    WorldPacket p(event.getPacket());
    p.rpos(0);
    ObjectGuid guid;
    p >> guid;

    if (master->GetTarget() && master->GetTarget() != bot->GetGUID())
    {
        return false;
    }

    if (!master->GetTarget() && master->GetGroup() != bot->GetGroup())
    {
        return false;
    }

    if (master->GetMovementMgr().IsBeingTeleported())
    {
        return false;
    }

    if (bot->IsInCombat())
    {
        botAI->TellError(
            PlayerbotTextMgr::instance().GetBotTextOrDefault("meeting_stone_in_combat", "I am in combat", {}));
        return false;
    }

    Map* map = master->GetMap();
    if (!map)
    {
        return false;
    }

    GameObject* gameObject = map->GetGameObject(guid);
    if (!gameObject)
    {
        return false;
    }

    GameObjectTemplate const* goInfo = gameObject->GetGOInfo();
    if (!goInfo || goInfo->entry != 179944)
    {
        return false;
    }

    return Teleport(master, bot, false);
}

bool SummonAction::Execute(Event event)
{
    // It looks around the player, who can be on another map.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    Player* master = GetMaster();
    if (!master)
    {
        return false;
    }

    if (bot->GetPet())
    {
        botAI->PetFollow();
    }

    // For everybody, everywhere: as cmangos with its setting nonGmFreeSummon.
    AI_VALUE(std::list<FleeInfo>&, "recently flee info").clear();
    return Teleport(master, bot, true);
}

bool SummonAction::MayCome(Player* summoner)
{
    if (summoner->IsInCombat() && !sPlayerbotAIConfig.AllowSummonInCombat)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "meeting_stone_cannot_summon_master_in_combat", "You cannot summon me while you're in combat", {}));
        return false;
    }

    if (!summoner->IsAlive() && !sPlayerbotAIConfig.AllowSummonWhenMasterIsDead)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "meeting_stone_cannot_summon_master_dead", "You cannot summon me while you're dead", {}));
        return false;
    }

    if (bot->isDead() && !bot->HasPlayerFlag(PLAYER_FLAGS_GHOST) && !sPlayerbotAIConfig.AllowSummonWhenBotIsDead)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "meeting_stone_cannot_summon_bot_dead",
            "You cannot summon me while I'm dead, you need to release my spirit first", {}));
        return false;
    }

    // Nobody comes back to life in an arena.
    if (bot->isDead() && bot->InArena())
    {
        botAI->TellError("I am dead until this match is over");
        return false;
    }

    return true;
}

bool SummonAction::Teleport(Player* summoner, Player* player, bool preserveAuras)
{
    // Player* master = GetMaster();
    if (!summoner || summoner == player)
    {
        return false;
    }

    if (player->GetVehicle())
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "meeting_stone_cannot_summon_vehicle", "You cannot summon me while I'm on a vehicle", {}));
        return false;
    }

    if (!MayCome(summoner))
    {
        return false;
    }

    if (!summoner->GetMovementMgr().IsBeingTeleported() && !player->GetMovementMgr().IsBeingTeleported())
    {
        constexpr float MAX_HEIGHT_DIFFERENCE = 6.0f;
        float followAngle = GetFollowAngle();
        for (float angle = followAngle - M_PI; angle <= followAngle + M_PI; angle += M_PI / 4)
        {
            uint32 mapId = summoner->GetMapId();
            float x = summoner->GetPositionX() + cos(angle) * botAI->GetRange("follow");
            float y = summoner->GetPositionY() + sin(angle) * botAI->GetRange("follow");
            float z = summoner->GetPositionZ();
            // As in cmangos: on the ground, and at the place of the summoner itself when nothing around it is free.
            if (!summoner->IsFlying() && !summoner->IsInWater() && !summoner->GetTransport())
            {
                summoner->UpdateGroundPositionZ(x, y, z);
            }

            bool const isLastTry = angle + M_PI / 4 > followAngle + M_PI;
            bool const isFree = summoner->IsWithinLOS(x, y, z + 0.5f) &&
                                std::fabs(z - summoner->GetPositionZ()) < MAX_HEIGHT_DIFFERENCE;
            if (!isFree && isLastTry)
            {
                summoner->GetPosition(x, y, z);
            }

            if (isFree || isLastTry)
            {
                if (sPlayerbotAIConfig
                        .BotRepairWhenSummon)  // .conf option to repair bot gear when summoned 0 = off, 1 = on
                {
                    bot->DurabilityRepairAll(false, 1.0f, false);
                }

                bool revive =
                    sPlayerbotAIConfig.ReviveBotWhenSummoned == 2 ||
                    (sPlayerbotAIConfig.ReviveBotWhenSummoned == 1 && !summoner->IsInCombat() && summoner->IsAlive());

                if (bot->isDead() && revive)
                {
                    bot->ResurrectPlayer(1.0f, false);
                    bot->SpawnCorpseBones();
                    botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault("meeting_stone_revived",
                                                                                               "I live, again!", {}));
                    botAI->GetAiObjectContext()->GetValue<GuidVector>("prioritized targets")->Reset();
                }

                player->GetMotionMaster()->Clear();
                AI_VALUE(LastMovement&, "last movement").clear();

                // As in Player::SummonIfPossible: nobody carries a flag home that way.
                if (Battleground* battleground = player->GetBattleground())
                {
                    battleground->EventPlayerDroppedFlag(player);
                }

                if (!preserveAuras)
                {
                    player->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED |
                                                          AURA_INTERRUPT_FLAG_CHANGE_MAP);
                }
                if (!player->GetMovementMgr().TeleportTo(mapId, x, y, z, 0))
                {
                    if (player == bot)
                    {
                        botAI->TellError(
                            "I may not enter there. It can be a quest, a key, my level, the size of the "
                            "group, or more than 5 dungeons in this hour");
                    }

                    return false;
                }

                if (player->GetPet())
                {
                    player->GetPet()->NearTeleportTo(x, y, z, player->GetOrientation());
                }
                if (player->GetGuardianPet())
                {
                    player->GetGuardianPet()->NearTeleportTo(x, y, z, player->GetOrientation());
                }
                for (char const* order : {"stay", "guard"})
                {
                    if (botAI->HasStrategy(order, botAI->GetState()))
                    {
                        AI_VALUE(PositionMap&, "position")[order].Set(x, y, z, mapId);
                    }
                }

                return true;
            }
        }
    }

    if (summoner != player)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("meeting_stone_not_enough_space",
                                                                          "Not enough place to summon", {}));
    }
    return false;
}

// From cmangos: the summon of a warlock or a meeting stone.
bool AcceptSummonAction::Execute(Event event)
{
    // A player that uses the bot AI has the question on the screen.
    if (IsSelfBot(bot))
    {
        return false;
    }

    WorldPacket request(event.getPacket());
    request.rpos(0);
    ObjectGuid summoner;
    request >> summoner;

    WorldPacket* response = new WorldPacket(CMSG_SUMMON_RESPONSE, 8 + 1);
    *response << summoner;
    *response << uint8(1);
    bot->GetSession()->QueuePacket(response);
    return true;
}
