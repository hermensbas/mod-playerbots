/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ShareQuestAction.h"
#include "Event.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

bool ShareQuestAction::Execute(Event event)
{
    std::string const link = event.getParam();
    if (!GetMaster())
    {
        return false;
    }

    PlayerbotChatHandler handler(GetMaster());
    uint32 entry = handler.extractQuestId(link);
    if (!entry)
    {
        return false;
    }

    Quest const* quest = sObjectMgr->GetQuestTemplate(entry);
    if (!quest)
    {
        return false;
    }

    // remove all quest entries for 'entry' from quest log
    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 logQuest = bot->GetQuestSlotQuestId(slot);
        if (logQuest == entry)
        {
            // Members of the group can be on other maps.
            WorldPacket* pushQuest = new WorldPacket(CMSG_PUSHQUESTTOPARTY, 4);
            *pushQuest << entry;
            bot->GetSession()->QueuePacket(pushQuest);
            botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("quest_shared", "Quest shared", {}));
            return true;
        }
    }

    return false;
}

bool AutoShareQuestAction::Execute(Event /*event*/)
{
    bool shared = false;

    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 logQuest = bot->GetQuestSlotQuestId(slot);
        Quest const* quest = sObjectMgr->GetQuestTemplate(logQuest);

        if (!quest)
        {
            continue;
        }

        bool partyNeedsQuest = false;

        for (GroupReference* itr = bot->GetGroup()->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* player = itr->GetSource();

            if (!player || player == bot || !player->IsInWorld() || !botAI->IsSafe(player))  // skip self
            {
                continue;
            }

            if (bot->GetDistance(player) > 10)
            {
                continue;
            }

            if (!player->SatisfyQuestStatus(quest, false))
            {
                continue;
            }

            if (player->GetQuestStatus(logQuest) == QUEST_STATUS_COMPLETE)
            {
                continue;
            }

            if (!player->CanTakeQuest(quest, false))
            {
                continue;
            }

            if (!player->SatisfyQuestLog(false))
            {
                continue;
            }

            if (player->GetDivider())
            {
                continue;
            }

            // A bot accepts it like a player does ("quest details").
            if (!GET_PLAYERBOT_AI(player) || PAI_VALUE(uint8, "free quest log slots") < 15 || !urand(0, 5))
            {
                partyNeedsQuest = true;
            }
        }

        if (!partyNeedsQuest)
        {
            continue;
        }

        // Members of the group can be on other maps.
        WorldPacket* pushQuest = new WorldPacket(CMSG_PUSHQUESTTOPARTY, 4);
        *pushQuest << logQuest;
        bot->GetSession()->QueuePacket(pushQuest);
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("quest_shared", "Quest shared", {}));
        shared = true;
    }

    return shared;
}

bool AutoShareQuestAction::isUseful()
{
    return bot->GetGroup() && !IsRealPlayer(botAI->GetMaster());
}
