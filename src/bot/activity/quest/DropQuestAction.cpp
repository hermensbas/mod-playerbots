/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DropQuestAction.h"
#include "ChatHelper.h"
#include "Event.h"
#include "NewRpgHelpers.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

bool DropQuestAction::Execute(Event event)
{
    std::string const link = event.getParam();

    Player* master = GetMaster();
    if (!master)
    {
        return false;
    }

    // From cmangos.
    if (link == "all")
    {
        uint32 dropped = 0;
        for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        {
            if (uint32 const questId = bot->GetQuestSlotQuestId(slot))
            {
                bot->SetQuestSlot(slot, 0);
                bot->TakeQuestSourceItem(questId, false);
                bot->RemoveActiveQuest(questId, false);
                ++dropped;
            }
        }

        botAI->TellMaster("I dropped " + std::to_string(dropped) + " quests");
        return dropped > 0;
    }

    PlayerbotChatHandler handler(master);
    uint32 entry = handler.extractQuestId(link);

    // Only a quest of the log, as in cmangos: a finished quest must not become open again.
    bool dropped = false;
    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 logQuest = bot->GetQuestSlotQuestId(slot);

        Quest const* quest = sObjectMgr->GetQuestTemplate(logQuest);
        if (!quest)
        {
            continue;
        }

        if (logQuest == entry || link.find(quest->GetTitle()) != std::string::npos)
        {
            bot->SetQuestSlot(slot, 0);

            // we ignore unequippable quest items in this case, its' still be equipped
            bot->TakeQuestSourceItem(logQuest, false);
            entry = logQuest;
            dropped = true;
            break;
        }
    }

    if (!dropped)
    {
        return false;
    }

    bot->RemoveRewardedQuest(entry);
    bot->RemoveActiveQuest(entry, false);

    if (botAI->HasStrategy("debug quest", BotState::BOT_STATE_NON_COMBAT) ||
        botAI->HasStrategy("debug rpg", BotState::BOT_STATE_COMBAT))
    {
        Quest const* pQuest = sObjectMgr->GetQuestTemplate(entry);
        const std::string text_quest = ChatHelper::FormatQuest(pQuest);
        LOG_INFO("playerbots", "{} => Quest [ {} ] removed", bot->GetName(), pQuest->GetTitle());
        std::string text = PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "quest_removed_debug", "Quest [%quest] removed", {{"%quest", text_quest}});
        bot->Say(text, LANG_UNIVERSAL);
    }

    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("quest_remove", "Quest removed", {}));
    return true;
}

// For every bot, also for one that does no quests by itself. cmangos leaves the log of a player's bots alone, but with
// a full log they take no new quests.
bool CleanQuestLogAction::Execute(Event /*event*/)
{
    // Never for the character that the player plays.
    if (GetMaster() == bot || (botAI->HasGameClientMaster() && !sPlayerbotAIConfig.DropObsoleteQuests))
    {
        return false;
    }

    NewRpgHelpers::CleanQuestLog(botAI);
    return true;
}
