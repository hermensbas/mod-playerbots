/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SayAction.h"
#include "AiChat.h"
#include "AiFactory.h"
#include "Event.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "Util.h"
#include <algorithm>
#include <array>
#include <regex>
#include <string>
#include <string_view>
#include <unordered_set>

namespace
{
// Who gives an order to a bot does not wait for a chat. The lists are from cmangos.
std::unordered_set<std::string> const COMMANDS = {"all ?",
                                                  "attack",
                                                  "attack rti",
                                                  "autogear",
                                                  "bank",
                                                  "c",
                                                  "co ?",
                                                  "de ?",
                                                  "dead ?",
                                                  "do accept invitation",
                                                  "faction",
                                                  "flag",
                                                  "flee",
                                                  "follow",
                                                  "formation",
                                                  "free",
                                                  "bg free",
                                                  "give leader",
                                                  "guard",
                                                  "guild leave",
                                                  "help",
                                                  "home",
                                                  "items",
                                                  "join",
                                                  "jump",
                                                  "leave",
                                                  "lfg",
                                                  "loot",
                                                  "los",
                                                  "maintenance",
                                                  "nc ?",
                                                  "pet aggressive",
                                                  "pet defensive",
                                                  "pet passive",
                                                  "pet follow",
                                                  "pet stay",
                                                  "pet attack",
                                                  "pet dismiss",
                                                  "pet call",
                                                  "pull",
                                                  "pull rti",
                                                  "place totems",
                                                  "quests",
                                                  "quests co",
                                                  "quests in",
                                                  "quests all",
                                                  "react ?",
                                                  "release",
                                                  "repair",
                                                  "reset",
                                                  "reset ai",
                                                  "reset botAI",
                                                  "reset strats",
                                                  "revive",
                                                  "roll feedback",
                                                  "rtsc",
                                                  "rtsc cancel",
                                                  "rtsc select",
                                                  "skill",
                                                  "spells",
                                                  "stats",
                                                  "stay",
                                                  "summon",
                                                  "talents",
                                                  "talk",
                                                  "trainer",
                                                  "trainer learn",
                                                  "u go",
                                                  "wander",
                                                  "who",
                                                  "where",
                                                  "auction",
                                                  "bb",
                                                  "keep ?",
                                                  "list ai",
                                                  "load ai",
                                                  "lockpick",
                                                  "save ai",
                                                  "survey"};

constexpr auto COMMAND_STARTS = std::to_array<std::string_view>({"@",
                                                                 "accept [",
                                                                 "accept |",
                                                                 "all +",
                                                                 "all -",
                                                                 "avoid creature ",
                                                                 "flag ",
                                                                 "formation ",
                                                                 "rpg ",
                                                                 "b [",
                                                                 "b |",
                                                                 "bank -",
                                                                 "bank [",
                                                                 "bank |",
                                                                 "boost target ",
                                                                 "buff target ",
                                                                 "cast ",
                                                                 "co +",
                                                                 "co -",
                                                                 "cs ",
                                                                 "d [",
                                                                 "d |",
                                                                 "dead +",
                                                                 "dead -",
                                                                 "destroy [",
                                                                 "destroy |",
                                                                 "drop ",
                                                                 "e [",
                                                                 "e |",
                                                                 "emote ",
                                                                 "faction ",
                                                                 "focus heal ",
                                                                 "follow target ",
                                                                 "go npc ",
                                                                 "go zone ",
                                                                 "items ",
                                                                 "jump ",
                                                                 "keep ",
                                                                 "mail ",
                                                                 "nc +",
                                                                 "nc -",
                                                                 "outfit ",
                                                                 "pet autocast ",
                                                                 "q [",
                                                                 "q |",
                                                                 "r [",
                                                                 "r |",
                                                                 "ra ",
                                                                 "range ",
                                                                 "react +",
                                                                 "react -",
                                                                 "repair [",
                                                                 "repair |",
                                                                 "revive target ",
                                                                 "rti ",
                                                                 "rtsc go ",
                                                                 "rtsc save ",
                                                                 "rtsc unsave ",
                                                                 "s [",
                                                                 "s |",
                                                                 "sendmail [",
                                                                 "sendmail |",
                                                                 "share [",
                                                                 "share |",
                                                                 "skill ",
                                                                 "skill unlearn ",
                                                                 "speak ",
                                                                 "ss ",
                                                                 "t ",
                                                                 "talents ",
                                                                 "u [",
                                                                 "u |",
                                                                 "ue [",
                                                                 "ue |",
                                                                 "wait for attack time ",
                                                                 "guild promote ",
                                                                 "guild demote ",
                                                                 "ah [",
                                                                 "ah |",
                                                                 "ah bid ",
                                                                 "auction add ",
                                                                 "auction bid ",
                                                                 "auction remove ",
                                                                 "bb [",
                                                                 "bb |",
                                                                 "find [",
                                                                 "find |",
                                                                 "get [",
                                                                 "get |",
                                                                 "glyph ",
                                                                 "go how ",
                                                                 "go to ",
                                                                 "go travel ",
                                                                 "ll ",
                                                                 "load ai ",
                                                                 "order ",
                                                                 "quest reward ",
                                                                 "roll ",
                                                                 "save ai ",
                                                                 "wait "});

constexpr uint32 ITEM_THUNDERFURY = 19019;

/// Is this an order to a bot, and nothing to answer?
bool IsCommand(std::string const& msg)
{
    return COMMANDS.contains(msg) || std::any_of(COMMAND_STARTS.begin(), COMMAND_STARTS.end(),
                                                 [&msg](std::string_view start) { return msg.starts_with(start); });
}

/// The name of an area, or a word for an unknown one.
std::string GetAreaName(AreaTableEntry const* area)
{
    return area ? PlayerbotAI::GetLocalizedAreaName(area)
                : PlayerbotTextMgr::instance().GetBotText("string_unknown_area");
}

/// What a text can tell about the bot.
std::map<std::string, std::string> DescribeBot(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    return {
        {"%area_name", GetAreaName(botAI->GetCurrentArea())},
        {"%zone_name", GetAreaName(botAI->GetCurrentZone())},
        {"%my_class", ChatHelper::FormatClass(bot->getClass())},
        {"%my_race", ChatHelper::FormatRace(bot->getRace())},
        {"%my_level", std::to_string(bot->GetLevel())},
        {"%my_role", ChatHelper::FormatClass(bot, AiFactory::GetPlayerSpecTab(bot))},
    };
}

/// In the place where the bot heard the question.
bool AnswerThere(PlayerbotAI* botAI, ChatChannelSource source, std::string const& text)
{
    switch (source)
    {
        case SRC_WORLD:
            return botAI->SayToWorld(text);
        case SRC_GENERAL:
            return botAI->SayToChannel(text, ChatChannelId::GENERAL);
        case SRC_TRADE:
            return botAI->SayToChannel(text, ChatChannelId::TRADE);
        case SRC_LOCAL_DEFENSE:
            return botAI->SayToChannel(text, ChatChannelId::LOCAL_DEFENSE);
        case SRC_GUILD:
            return botAI->SayToGuild(text);
        case SRC_PARTY:
            return botAI->SayToParty(text);
        case SRC_SAY:
            return botAI->Say(text);
        case SRC_YELL:
            return botAI->Yell(text);
        default:
            return false;
    }
}

/// The bot says nothing for some seconds.
void Pause(PlayerbotAI* botAI, uint32 maxSeconds)
{
    botAI->GetAiObjectContext()->GetValue<time_t>("last said", "chat")->Set(time(nullptr) + urand(5, maxSeconds));
}
}  // namespace

SayAction::SayAction(PlayerbotAI* botAI) : Action(botAI, "say"), Qualified() {}

bool SayAction::Execute(Event /*event*/)
{
    std::string text = "";
    std::map<std::string, std::string> placeholders;
    Unit* target = AI_VALUE(Unit*, "tank target");
    if (!target)
    {
        target = AI_VALUE(Unit*, "current target");
    }

    // set replace strings
    if (target)
    {
        placeholders["<target>"] = target->GetName();
    }
    placeholders["<randomfaction>"] = IsAlliance(bot->getRace()) ? "Alliance" : "Horde";
    if (qualifier == "low ammo" || qualifier == "no ammo")
    {
        if (Item* const pItem = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED))
        {
            switch (pItem->GetTemplate()->SubClass)
            {
                case ITEM_SUBCLASS_WEAPON_GUN:
                    placeholders["<ammo>"] = "bullets";
                    break;
                case ITEM_SUBCLASS_WEAPON_BOW:
                case ITEM_SUBCLASS_WEAPON_CROSSBOW:
                    placeholders["<ammo>"] = "arrows";
                    break;
            }
        }
    }

    if (AreaTableEntry const* area = botAI->GetCurrentArea())
    {
        placeholders["<subzone>"] = PlayerbotAI::GetLocalizedAreaName(area);
    }

    // set delay before next say
    uint32 nextTime = time(nullptr) + urand(1, 30);
    botAI->GetAiObjectContext()->GetValue<time_t>("last said", qualifier)->Set(nextTime);

    Group* group = bot->GetGroup();
    if (group)
    {
        std::vector<Player*> members;
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            Player* member = ref->GetSource();
            PlayerbotAI* memberAi = GET_PLAYERBOT_AI(member);
            if (memberAi)
            {
                members.push_back(member);
            }
        }

        Acore::Containers::RandomShuffle(members);

        int index = 0;
        for (auto& member : members)
        {
            PlayerbotAI* memberAi = GET_PLAYERBOT_AI(member);
            // The thread of another map uses the values of its bots at the same moment.
            if (memberAi && member->FindMap() == bot->FindMap())
            {
                memberAi->GetAiObjectContext()
                    ->GetValue<time_t>("last said", qualifier)
                    ->Set(nextTime + (20 * ++index) + urand(1, 15));
            }
        }
    }

    // load text based on chance
    if (!PlayerbotTextMgr::instance().GetBotText(qualifier, text, placeholders))
    {
        return false;
    }

    if (text.find("/y ") == 0)
    {
        return botAI->Yell(text.substr(3));
    }

    return botAI->Say(text);
}

bool SayAction::isUseful()
{
    if (!botAI->AllowActivity())
    {
        return false;
    }

    if (botAI->HasStrategy("silent", BotState::BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    // "All off: a silent server". A bot with a player still tells it what is wrong.
    if (!sPlayerbotAIConfig.RandomBotTalk && !botAI->HasGameClientMaster())
    {
        return false;
    }

    time_t lastSaid = AI_VALUE2(time_t, "last said", qualifier);
    return (time(nullptr) - lastSaid) > 30;
}

void ChatReplyAction::ChatReplyDo(Player* bot, ChatQueuedReply const& heard)
{
    std::string const& msg = heard.m_msg;
    std::string const& name = heard.m_name;
    if (IsCommand(msg))
    {
        return;
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    ChatChannelSource const source = PlayerbotAI::GetChatChannelSource(heard.m_type, heard.m_chanName);
    if (AiChat::IsUsedBy(botAI) && source != SRC_UNDEFINED && !sPlayerbotAIConfig.Llm.blockedChannels.contains(source))
    {
        botAI->RunInWorldThread([heard, source](Player* bot)
                                { GET_PLAYERBOT_AI(bot)->GetAiChat().Answer(heard, source); });
        return;
    }

    if (!sPlayerbotAIConfig.RandomBotTalk)
    {
        return;
    }

    if ((StringStartsWithI(msg, "LFG") || StringStartsWithI(msg, "LFM")) &&
        HandleLFGQuestsReply(botAI, source, msg, name))
    {
        return;
    }

    if (StringStartsWithI(msg, "WTB") && HandleWTBItemsReply(botAI, source, msg, name))
    {
        return;
    }

    std::set<uint32> const itemIds = ChatHelper::ExtractAllItemIds(msg);
    if (StringStartsWithI(msg, sPlayerbotAIConfig.ToxicLinksPrefix) &&
        (!itemIds.empty() || !ChatHelper::ExtractAllQuestIds(msg).empty()))
    {
        HandleToxicLinksReply(botAI, source);
        return;
    }

    if (itemIds.contains(ITEM_THUNDERFURY))
    {
        HandleThunderfuryReply(botAI, source);
        return;
    }

    SendGeneralResponse(botAI, source, GenerateReplyMessage(bot, msg, heard.m_guid1, name), name);
}

void ChatReplyAction::HandleThunderfuryReply(PlayerbotAI* botAI, ChatChannelSource source)
{
    std::map<std::string, std::string> placeholders;
    placeholders["%thunderfury_link"] = ChatHelper::FormatItem(sObjectMgr->GetItemTemplate(ITEM_THUNDERFURY));

    if (source == SRC_WORLD || source == SRC_GENERAL || source == SRC_YELL)
    {
        AnswerThere(botAI, source, PlayerbotTextMgr::instance().GetBotText("thunderfury_spam", placeholders));
    }

    Pause(botAI, 25);
}

void ChatReplyAction::HandleToxicLinksReply(PlayerbotAI* botAI, ChatChannelSource source)
{
    Player* bot = botAI->GetBot();
    std::vector<Quest const*> incompleteQuests;
    for (uint32 const questId : botAI->GetAllCurrentQuestIds())
    {
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_NONE)
        {
            continue;
        }

        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            incompleteQuests.push_back(quest);
        }
    }

    std::map<std::string, std::string> placeholders = DescribeBot(botAI);
    placeholders["%prefix"] = sPlayerbotAIConfig.ToxicLinksPrefix;

    std::vector<Item*> const items = botAI->GetInventoryAndEquippedItems();
    placeholders["%random_inventory_item_link"] =
        items.empty() ? PlayerbotTextMgr::instance().GetBotText("string_empty_link")
                      : ChatHelper::FormatItem(Acore::Containers::SelectRandomContainerElement(items)->GetTemplate());
    placeholders["%random_taken_quest_or_item_link"] =
        incompleteQuests.empty()
            ? placeholders["%random_inventory_item_link"]
            : ChatHelper::FormatQuest(Acore::Containers::SelectRandomContainerElement(incompleteQuests));

    switch (source)
    {
        case SRC_WORLD:
        case SRC_GENERAL:
        case SRC_GUILD:
        case SRC_SAY:
        case SRC_YELL:
        case SRC_PARTY:
            AnswerThere(botAI, source, PlayerbotTextMgr::instance().GetBotText("suggest_toxic_links", placeholders));
            break;
        default:
            break;
    }

    Pause(botAI, 60);
}

// True when the message has links of items: then it needs no other answer.
bool ChatReplyAction::HandleWTBItemsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                          std::string const& name)
{
    std::set<uint32> const itemIds = ChatHelper::ExtractAllItemIds(msg);
    if (itemIds.empty())
    {
        return false;
    }

    std::string links;
    for (uint32 const itemId : itemIds)
    {
        if (botAI->HasItemInInventory(itemId))
        {
            links += ChatHelper::FormatItem(sObjectMgr->GetItemTemplate(itemId),
                                            botAI->GetInventoryItemsCountWithId(itemId)) +
                     " ";
        }
    }

    if (links.empty())
    {
        return true;
    }

    std::map<std::string, std::string> placeholders = DescribeBot(botAI);
    placeholders["%other_name"] = name;
    placeholders["%formatted_item_links"] = links;

    if (source == SRC_WORLD || source == SRC_GENERAL || source == SRC_TRADE)
    {
        if (urand(0, 1))
        {
            AnswerThere(botAI, source,
                        PlayerbotTextMgr::instance().GetBotText("response_wtb_items_channel", placeholders));
        }
        else
        {
            botAI->Whisper(PlayerbotTextMgr::instance().GetBotText("response_wtb_items_whisper", placeholders), name);
        }
    }

    Pause(botAI, 60);
    return true;
}

// True when the message has links of quests: then it needs no other answer.
bool ChatReplyAction::HandleLFGQuestsReply(PlayerbotAI* botAI, ChatChannelSource source, std::string const& msg,
                                           std::string const& name)
{
    std::set<uint32> const questIds = ChatHelper::ExtractAllQuestIds(msg);
    if (questIds.empty())
    {
        return false;
    }

    std::string links;
    for (uint32 const questId : botAI->GetAllCurrentQuestIds())
    {
        if (questIds.contains(questId))
        {
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
            {
                links += ChatHelper::FormatQuest(quest);
            }
        }
    }

    if (links.empty())
    {
        return true;
    }

    std::map<std::string, std::string> placeholders = DescribeBot(botAI);
    placeholders["%other_name"] = name;
    placeholders["%quest_links"] = links;

    std::string const suffix = botAI->GetBot()->GetGroup() ? "_in_group" : "";
    if ((source == SRC_WORLD || source == SRC_GENERAL) && urand(0, 1))
    {
        AnswerThere(botAI, source,
                    PlayerbotTextMgr::instance().GetBotText("response_lfg_quests_channel" + suffix, placeholders));
    }
    else if (source == SRC_WORLD || source == SRC_GENERAL || source == SRC_LOOKING_FOR_GROUP)
    {
        botAI->Whisper(PlayerbotTextMgr::instance().GetBotText("response_lfg_quests_whisper" + suffix, placeholders),
                       name);
    }

    Pause(botAI, 25);
    return true;
}

void ChatReplyAction::SendGeneralResponse(PlayerbotAI* botAI, ChatChannelSource source, std::string const& response,
                                          std::string const& name)
{
    switch (source)
    {
        case SRC_WORLD:
        case SRC_LOCAL_DEFENSE:
        case SRC_SAY:
        case SRC_YELL:
        case SRC_GUILD:
            AnswerThere(botAI, source, response);
            break;
        case SRC_GENERAL:
        case SRC_WHISPER:
            botAI->Whisper(response, name);
            break;
        default:
            break;
    }

    Pause(botAI, 25);
}

std::string ChatReplyAction::GenerateReplyMessage(Player* bot, std::string const& incomingMessage, uint32 guid1,
                                                  std::string const& name)
{
    ChatReplyType replyType = REPLY_NOT_UNDERSTAND;  // default not understand

    std::string respondsText = "";

    // Chat Logic
    int32 verb_pos = -1;
    int32 verb_type = -1;
    int32 is_quest = 0;
    bool found = false;
    std::stringstream text(incomingMessage);
    std::string segment;
    std::vector<std::string> word;
    while (std::getline(text, segment, ' '))
    {
        word.push_back(segment);
    }

    for (uint32 i = 0; i < 15; i++)
    {
        if (word.size() < i)
        {
            word.push_back("");
        }
    }

    if (incomingMessage.find("?") != std::string::npos)
    {
        is_quest = 1;
    }
    if (word[0].find("what") != std::string::npos)
    {
        is_quest = 2;
    }
    else if (word[0].find("who") != std::string::npos)
    {
        is_quest = 3;
    }
    else if (word[0] == "when")
    {
        is_quest = 4;
    }
    else if (word[0] == "where")
    {
        is_quest = 5;
    }
    else if (word[0] == "why")
    {
        is_quest = 6;
    }

    // Responds
    for (uint32 i = 0; i < 8; i++)
    {
        // blame gm with chat tag
        if (Player* plr = ObjectAccessor::FindPlayer(ObjectGuid(HighGuid::Player, guid1)))
        {
            if (plr->isGMChat())
            {
                replyType = REPLY_ADMIN_ABUSE;
                found = true;
                break;
            }
        }

        if (word[i] == "hi" || word[i] == "hey" || word[i] == "hello" || word[i] == "wazzup")
        {
            replyType = REPLY_HELLO;
            found = true;
            break;
        }

        if (verb_type < 4)
        {
            if (word[i] == "am" || word[i] == "are" || word[i] == "is")
            {
                verb_pos = i;
                verb_type = 2;  // present
                if (verb_pos == 0)
                {
                    is_quest = 1;
                }
            }
            else if (word[i] == "will")
            {
                verb_pos = i;
                verb_type = 3;  // future
            }
            else if (word[i] == "was" || word[i] == "were")
            {
                verb_pos = i;
                verb_type = 1;  // past
            }
            else if (word[i] == "shut" || word[i] == "noob")
            {
                if (incomingMessage.find(bot->GetName()) == std::string::npos)
                {
                    continue;  // not react
                    uint32 rnd = urand(0, 2);
                    std::string msg = "";
                    if (rnd == 0)
                    {
                        msg = "sorry %s, ill shut up now";
                    }
                    if (rnd == 1)
                    {
                        msg = "ok ok %s";
                    }
                    if (rnd == 2)
                    {
                        msg = "fine, i wont talk to you anymore %s";
                    }

                    msg = std::regex_replace(msg, std::regex("%s"), name);
                    respondsText = msg;
                    found = true;
                    break;
                }
                else
                {
                    replyType = REPLY_GRUDGE;
                    found = true;
                    break;
                }
            }
        }
    }
    if (verb_type < 4 && is_quest && !found)
    {
        switch (is_quest)
        {
            case 2:
            {
                uint32 rnd = urand(0, 3);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "i dont know what";
                        break;
                    case 1:
                        msg = "i dont know %s";
                        break;
                    case 2:
                        msg = "who cares";
                        break;
                    case 3:
                        msg = "afraid that was before i was around or paying attention";
                        break;
                }

                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 3:
            {
                uint32 rnd = urand(0, 4);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "nobody";
                        break;
                    case 1:
                        msg = "we all do";
                        break;
                    case 2:
                        msg = "perhaps its you, %s";
                        break;
                    case 3:
                        msg = "dunno %s";
                        break;
                    case 4:
                        msg = "is it me?";
                        break;
                }

                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 4:
            {
                uint32 rnd = urand(0, 6);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "soon perhaps %s";
                        break;
                    case 1:
                        msg = "probably later";
                        break;
                    case 2:
                        msg = "never";
                        break;
                    case 3:
                        msg = "what do i look like, a psychic?";
                        break;
                    case 4:
                        msg = "a few minutes, maybe an hour ... years?";
                        break;
                    case 5:
                        msg = "when? good question %s";
                        break;
                    case 6:
                        msg = "dunno %s";
                        break;
                }

                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 5:
            {
                uint32 rnd = urand(0, 6);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "really want me to answer that?";
                        break;
                    case 1:
                        msg = "on the map?";
                        break;
                    case 2:
                        msg = "who cares";
                        break;
                    case 3:
                        msg = "afk?";
                        break;
                    case 4:
                        msg = "none of your buisiness where";
                        break;
                    case 5:
                        msg = "yeah, where?";
                        break;
                    case 6:
                        msg = "dunno %s";
                        break;
                }

                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 6:
            {
                uint32 rnd = urand(0, 6);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "dunno %s";
                        break;
                    case 1:
                        msg = "why? just because %s";
                        break;
                    case 2:
                        msg = "why is the sky blue?";
                        break;
                    case 3:
                        msg = "dont ask me %s, im just a bot";
                        break;
                    case 4:
                        msg = "your asking the wrong person";
                        break;
                    case 5:
                        msg = "who knows?";
                        break;
                    case 6:
                        msg = "dunno %s";
                        break;
                }
                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            default:
            {
                switch (verb_type)
                {
                    case 1:
                    {
                        uint32 rnd = urand(0, 3);
                        std::string msg = "";

                        switch (rnd)
                        {
                            case 0:
                                msg = "its true, " + word[verb_pos + 1] + " " + word[verb_pos] + " " +
                                      word[verb_pos + 2] + " " + word[verb_pos + 3] + " " + word[verb_pos + 4] + " " +
                                      word[verb_pos + 4];
                                break;
                            case 1:
                                msg = "ya %s but thats in the past";
                                break;
                            case 2:
                                msg = "nah, but " + word[verb_pos + 1] + " will " + word[verb_pos + 3] +
                                      " again though %s";
                                break;
                            case 3:
                                msg = "afraid that was before i was around or paying attention";
                                break;
                        }
                        msg = std::regex_replace(msg, std::regex("%s"), name);
                        respondsText = msg;
                        found = true;
                        break;
                    }
                    case 2:
                    {
                        uint32 rnd = urand(0, 6);
                        std::string msg = "";

                        switch (rnd)
                        {
                            case 0:
                                msg = "its true, " + word[verb_pos + 1] + " " + word[verb_pos] + " " +
                                      word[verb_pos + 2] + " " + word[verb_pos + 3] + " " + word[verb_pos + 4] + " " +
                                      word[verb_pos + 5];
                                break;
                            case 1:
                                msg = "ya %s thats true";
                                break;
                            case 2:
                                msg = "maybe " + word[verb_pos + 1] + " " + word[verb_pos] + " " + word[verb_pos + 2] +
                                      " " + word[verb_pos + 3] + " " + word[verb_pos + 4] + " " + word[verb_pos + 5];
                                break;
                            case 3:
                                msg = "dunno %s";
                                break;
                            case 4:
                                msg = "i dont think so %s";
                                break;
                            case 5:
                                msg = "yes";
                                break;
                            case 6:
                                msg = "no";
                                break;
                        }
                        msg = std::regex_replace(msg, std::regex("%s"), name);
                        respondsText = msg;
                        found = true;
                        break;
                    }
                    case 3:
                    {
                        uint32 rnd = urand(0, 8);
                        std::string msg = "";

                        switch (rnd)
                        {
                            case 0:
                                msg = "dunno %s";
                                break;
                            case 1:
                                msg = "beats me %s";
                                break;
                            case 2:
                                msg = "how should i know %s";
                                break;
                            case 3:
                                msg = "dont ask me %s, im just a bot";
                                break;
                            case 4:
                                msg = "your asking the wrong person";
                                break;
                            case 5:
                                msg = "what do i look like, a psychic?";
                                break;
                            case 6:
                                msg = "sure %s";
                                break;
                            case 7:
                                msg = "i dont think so %s";
                                break;
                            case 8:
                                msg = "maybe";
                                break;
                        }
                        msg = std::regex_replace(msg, std::regex("%s"), name);
                        respondsText = msg;
                        found = true;
                        break;
                    }
                }
            }
        }
    }
    else if (!found)
    {
        switch (verb_type)
        {
            case 1:
            {
                uint32 rnd = urand(0, 2);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "yeah %s, the key word being " + word[verb_pos] + " " + word[verb_pos + 1];
                        break;
                    case 1:
                        msg = "ya %s but thats in the past";
                        break;
                    case 2:
                        msg = word[verb_pos ? verb_pos - 1 : verb_pos + 1] + " will " + word[verb_pos + 1] +
                              " again though %s";
                        break;
                }
                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 2:
            {
                uint32 rnd = urand(0, 2);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "%s, what do you mean " + word[verb_pos + 1] + "?";
                        break;
                    case 1:
                        msg = "%s, what is a " + word[verb_pos + 1] + "?";
                        break;
                    case 2:
                        msg = "yeah i know " + word[verb_pos ? verb_pos - 1 : verb_pos + 1] + " is a " +
                              word[verb_pos + 1];
                        break;
                }
                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
            case 3:
            {
                uint32 rnd = urand(0, 1);
                std::string msg = "";

                switch (rnd)
                {
                    case 0:
                        msg = "are you sure thats going to happen %s?";
                        break;
                    case 1:
                        msg = "%s, what will happen %s?";
                        break;
                    case 2:
                        msg = "are you saying " + word[verb_pos ? verb_pos - 1 : verb_pos + 1] + " will " +
                              word[verb_pos + 1] + " " + word[verb_pos + 2] + " %s?";
                        break;
                }
                msg = std::regex_replace(msg, std::regex("%s"), name);
                respondsText = msg;
                found = true;
                break;
            }
        }
    }

    // From cmangos: "hi" with the name of the bot mostly gets an answer about the name.
    if (!found || urand(0, 4))
    {
        // Name Responds
        if (incomingMessage.find(bot->GetName()) != std::string::npos)
        {
            replyType = REPLY_NAME;
            found = true;
        }
        else if (!found)  // Does not understand
        {
            replyType = REPLY_NOT_UNDERSTAND;
            found = true;
        }
    }

    // load text if needed
    if (respondsText.empty())
    {
        std::map<std::string, std::string> placeholders;
        placeholders["%s"] = name;
        placeholders["%zone_name"] = GetAreaName(GET_PLAYERBOT_AI(bot)->GetCurrentZone());
        respondsText = PlayerbotTextMgr::instance().GetBotText(replyType, placeholders);
    }

    if (respondsText.size() > 255)
    {
        respondsText.resize(255);
    }

    return respondsText;
}

bool ChatReplyAction::isUseful()
{
    return !botAI->HasStrategy("silent", BotState::BOT_STATE_NON_COMBAT);
}

bool SpeakAction::Execute(Event event)
{
    std::string const param = event.getParam();
    if (param.empty())
    {
        return false;
    }

    std::string const place = param.substr(0, 3);
    std::string const text = param.size() > place.size() ? param.substr(place.size()) : "";
    if (place == "/s ")
    {
        return botAI->Say(text, true);
    }

    if (place == "/y ")
    {
        return botAI->Yell(text, true);
    }

    if (place == "/p ")
    {
        return botAI->SayToParty(text, true);
    }

    if (place == "/g ")
    {
        return botAI->SayToGuild(text, true);
    }

    if (place == "/r ")
    {
        return botAI->SayToRaid(text);
    }

    if (place == "/1 ")
    {
        return botAI->SayToChannel(text, ChatChannelId::GENERAL);
    }

    if (place == "/2 ")
    {
        return botAI->SayToChannel(text, ChatChannelId::TRADE);
    }

    if (place == "/3 ")
    {
        return botAI->SayToChannel(text, ChatChannelId::LOCAL_DEFENSE);
    }

    if (place == "/4 ")
    {
        return botAI->SayToChannel(text, ChatChannelId::LOOKING_FOR_GROUP);
    }

    return botAI->Say(param, true);
}
