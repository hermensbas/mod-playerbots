/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BROADCASTHELPER_H
#define PLAYERBOTS_BROADCASTHELPER_H

#include "Define.h"
#include <cstdint>
#include <list>
#include <string>
#include <utility>
#include <vector>

class PlayerbotAI;
class Player;
class Quest;
class Creature;
class Group;

struct ItemTemplate;

/// What bots say in the channels: what they loot, do, sell and look for.
class BroadcastHelper
{
public:
    /// Nothing to set: all functions are static.
    BroadcastHelper();

public:
    enum ToChannel
    {
        TO_GUILD = 1,
        TO_WORLD = 2,
        TO_GENERAL = 3,
        TO_TRADE = 4,
        TO_LOOKING_FOR_GROUP = 5,
        TO_LOCAL_DEFENSE = 6,
        TO_WORLD_DEFENSE = 7,
        TO_GUILD_RECRUITMENT = 8,
        // Only when a player can hear it, and with _CITY only in a city or an inn.
        TO_SAY = 9,
        TO_YELL = 10,
        TO_SAY_CITY = 11,
        TO_YELL_CITY = 12
    };

    /// The language of the server.
    static uint8_t GetLocale();
    /// Says something in the first channel of the list for which the dice say yes. Each channel has its chance in %.
    /// @return true when it said it
    static bool BroadcastToChannelWithGlobalChance(PlayerbotAI* botAI, std::string message,
                                                   std::list<std::pair<ToChannel, uint32_t>> toChannels);
    /// Tells what the bot has looted.
    static bool BroadcastLootingItem(PlayerbotAI* botAI, Player* bot, ItemTemplate const* proto);
    /// Tells that the bot has a new quest.
    static bool BroadcastQuestAccepted(PlayerbotAI* botAI, Player* bot, Quest const* quest);
    /// Tells how many creatures the bot has killed for a quest.
    static bool BroadcastQuestUpdateAddKill(PlayerbotAI* botAI, Player* bot, Quest const* quest,
                                            uint32_t availableCount, uint32_t requiredCount, std::string obectiveName);
    /// Tells how many items the bot has for a quest.
    static bool BroadcastQuestUpdateAddItem(PlayerbotAI* botAI, Player* bot, Quest const* quest,
                                            uint32_t availableCount, uint32_t requiredCount, ItemTemplate const* proto);
    /// Tells that the time for a quest is over.
    static bool BroadcastQuestUpdateFailedTimer(PlayerbotAI* botAI, Player* bot, Quest const* quest);
    /// Tells that a quest is done.
    static bool BroadcastQuestUpdateComplete(PlayerbotAI* botAI, Player* bot, Quest const* quest);
    /// Tells that the bot has handed in a quest.
    static bool BroadcastQuestTurnedIn(PlayerbotAI* botAI, Player* bot, Quest const* quest);
    /// Tells what kind of creature the bot has killed.
    static bool BroadcastCreatureKill(PlayerbotAI* botAI, Player* bot, Creature* creature);
    /// Tells which player the bot has killed.
    static bool BroadcastPlayerKill(PlayerbotAI* botAI, Player* bot, Player* victim);
    /// Tells the new level.
    static bool BroadcastLevelup(PlayerbotAI* botAI, Player* bot);
    /// Tells the guild about the new rank of somebody.
    static bool BroadcastGuildMemberPromotion(PlayerbotAI* botAI, Player* bot, Player* player);
    /// Tells the guild about the lower rank of somebody.
    static bool BroadcastGuildMemberDemotion(PlayerbotAI* botAI, Player* bot, Player* player);
    /// Tells the guild whom the bot invites into its group.
    static bool BroadcastGuildGroupOrRaidInvite(PlayerbotAI* botAI, Player* bot, Player* player, Group* group);
    /// Looks for others for one of these dungeons.
    static bool BroadcastSuggestInstance(PlayerbotAI* botAI, std::vector<std::string>& allowedInstances, Player* bot);
    /// Looks for others for one of these quests.
    static bool BroadcastSuggestQuest(PlayerbotAI* botAI, std::vector<uint32>& quests, Player* bot);
    /// Looks for others to collect materials.
    static bool BroadcastSuggestGrindMaterials(PlayerbotAI* botAI, std::string item, Player* bot);
    /// Looks for others to earn a reputation.
    static bool BroadcastSuggestGrindReputation(PlayerbotAI* botAI, std::vector<std::string> levels,
                                                std::vector<std::string> allowedFactions, Player* bot);
    /// Offers something for sale.
    static bool BroadcastSuggestSell(PlayerbotAI* botAI, ItemTemplate const* proto, uint32_t count, uint32_t price,
                                     Player* bot);
    /// Says anything.
    static bool BroadcastSuggestSomething(PlayerbotAI* botAI, Player* bot);
    /// Says something rude. Only when the settings allow it.
    static bool BroadcastSuggestSomethingToxic(PlayerbotAI* botAI, Player* bot);
    /// Says a rude joke with a link in it. Only when the settings allow it.
    static bool BroadcastSuggestToxicLinks(PlayerbotAI* botAI, Player* bot);
    /// Says the old joke about Thunderfury.
    static bool BroadcastSuggestThunderfury(PlayerbotAI* botAI, Player* bot);
};

#endif
