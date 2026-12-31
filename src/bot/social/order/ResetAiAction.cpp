/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ResetAiAction.h"
#include "Event.h"
#include "Formations.h"
#include "Group.h"
#include "ItemUsageValue.h"
#include "LootStrategyValue.h"
#include "ObjectGuid.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "PositionValue.h"
#include "WorldPacket.h"

bool ResetAiAction::Execute(Event event)
{
    if (!event.getPacket().empty())
    {
        WorldPacket packet = event.getPacket();
        if (packet.GetOpcode() == SMSG_GROUP_LIST)
        {
            uint8 groupType;
            Group::MemberSlot slot;
            packet >> groupType;
            packet >> slot.group;
            packet >> slot.flags;
            packet >> slot.roles;
            if (groupType & GROUPTYPE_LFG)
            {
                uint8 status;
                uint32 dungeon;
                packet >> status;
                packet >> dungeon;
            }
            ObjectGuid guid;
            uint32 counter;
            uint32 membersCount;
            packet >> guid;
            packet >> counter;
            packet >> membersCount;
            if (membersCount != 0)
            {
                return false;
            }
        }
    }
    // Only a random bot changes its master. The bot of a player keeps that player, also when they are not in its group.
    Group* group = bot->GetGroup();
    if (group && sRandomPlayerbotMgr.IsRandomBot(bot))
    {
        Player* master = botAI->GetMaster();
        if (master && master->GetGroup() != group)
        {
            master = nullptr;
            botAI->SetMaster(nullptr);
        }

        if (!bot->InBattleground() && (!master || GET_PLAYERBOT_AI(master)))
        {
            if (Player* newMaster = botAI->FindNewMaster())
            {
                botAI->SetMaster(newMaster);
            }
        }
    }

    // From cmangos: with another leader, or without the group, the bot of a player keeps what its player told it. A
    // random bot without a player forgets it.
    if (!_isFull && (!sRandomPlayerbotMgr.IsRandomBot(bot) || (group && botAI->HasGameClientMaster())))
    {
        botAI->ResetStrategies(true);
        return true;
    }

    // Its player is away: the bot does its own things, and gets its orders back when the player returns.
    if (!_isFull && PlayerbotAI::HasPlayer(group))
    {
        botAI->ResetStrategies(false);
        return true;
    }

    PlayerbotRepository::instance().Reset(botAI);
    ResetValues();
    botAI->ResetStrategies(false);
    botAI->TellMaster("AI was reset to defaults");
    return true;
}

bool ResetAction::Execute(Event /*event*/)
{
    botAI->Reset(true);
    return true;
}

// As in cmangos ("reset values"): also what the bot has in its memory. Else it keeps all this until its next login.
void ResetAiAction::ResetValues()
{
    static_cast<FormationValue*>(context->GetValue<Formation*>("formation"))->Reset();
    RESET_AI_VALUE(LootStrategy*, "loot strategy");
    RESET_AI_VALUE(std::string, "rti");
    RESET_AI_VALUE(std::string, "rti cc");
    for (char const* list : {"always loot list", "skip loot list", "skip object list", "skip spells list"})
    {
        AI_VALUE(std::set<uint32>&, list).clear();
    }

    for (char const* range : {"spell", "heal", "shoot", "flee", "follow", "loot"})
    {
        SET_AI_VALUE2(float, "range", range, 0.0f);
    }

    AI_VALUE(ItemOrders&, "item orders").clear();
    AI_VALUE(PositionMap&, "position").clear();
}
