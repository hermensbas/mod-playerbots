/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Playerbots.h"
#include "CraftValue.h"
#include "PlayerbotRepository.h"
#include "AhBot.h"
#include "AuctionHouseScript.h"
#include "BattleGroundTactics.h"
#include "BotActiveAloneNormalizer.h"
#include "BotEventCounter.h"
#include "BotPathGenerator.h"
#include "BroadcastHelper.h"
#include "Channel.h"
#include "CheckMountStateAction.h"
#include "Config.h"
#include "BuiltInConfig.h"
#include "DBUpdater.h"
#include "DatabaseEnv.h"
#include "Formulas.h"
#include "PlayerbotsDatabase.h"
#include "WorldConfig.h"
#include <mysqld_error.h>
#include "AllMapScript.h"
#include "GatherNodeMgr.h"
#include "GlobalScript.h"
#include "Guild.h"
#include "GuildOrderMgr.h"
#include "GuildScript.h"
#include "ItemSourceMgr.h"
#include "LlmClient.h"
#include "LootAction.h"
#include "PerfMonitor.h"
#include "PlayerScript.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotCommands.h"
#include "PlayerbotGuildMgr.h"
#include "PlayerbotSpellRepository.h"
#include "RandomPlayerbotMgr.h"
#include "ScriptMgr.h"
#include "ServerScript.h"
#include "SessionScript.h"
#include "WorldObjectScript.h"
#include "WorldScript.h"
#include "WorldThread.h"
#include <cmath>
#include <exception>
#include <utility>

/// Opens, updates and closes the database of the module together with those of the core.
class PlayerbotsDatabaseScript : public DatabaseScript
{
public:
    /// The one "PlayerbotsDatabaseScript" of a bot.
    PlayerbotsDatabaseScript() : DatabaseScript("PlayerbotsDatabaseScript") {}

    /// Opens the database, and brings it up to date.
    bool OnModuleDatabasesLoading() override
    {
        std::string const dbString = sConfigMgr->GetOption<std::string>("PlayerbotsDatabaseInfo", "");
        if (dbString.empty())
        {
            LOG_ERROR("server.playerbots", "Playerbots database is not specified in configuration file");
            return false;
        }

        uint8 const workerThreads = sConfigMgr->GetOption<uint8>("PlayerbotsDatabase.WorkerThreads", 1);
        uint8 const synchThreads = sConfigMgr->GetOption<uint8>("PlayerbotsDatabase.SynchThreads", 1);
        PlayerbotsDatabase.SetConnectionInfo(dbString, workerThreads, synchThreads);

        bool const updatesEnabled = sConfigMgr->GetOption<bool>("Playerbots.Updates.EnableDatabases", true);
        if (updatesEnabled && !DBUpdaterUtil::CheckExecutable())
        {
            return false;
        }

        uint32 error = PlayerbotsDatabase.Open();
        if (error == ER_BAD_DB_ERROR && updatesEnabled)
        {
            // Database missing: create it through the mysql CLI and connect again
            if (!ModuleDBUpdater::Create(PlayerbotsDatabase))
            {
                return false;
            }

            error = PlayerbotsDatabase.Open();
        }

        if (error)
        {
            LOG_ERROR("server.playerbots", "Cannot connect to the playerbots database, error {}", error);
            return false;
        }

        if (updatesEnabled)
        {
            DBUpdaterInfo const info = {
                "Playerbots", BuiltInConfig::GetSourceDirectory() + "/modules/mod-playerbots",
                BuiltInConfig::GetSourceDirectory() + "/modules/mod-playerbots/data/sql/playerbots/base/",
                "db_playerbot"};

            if (!ModuleDBUpdater::Populate(PlayerbotsDatabase, info))
            {
                LOG_ERROR("server.playerbots", "Could not populate the playerbots database, see log for details.");
                return false;
            }

            if (!ModuleDBUpdater::Update(PlayerbotsDatabase, info))
            {
                LOG_ERROR("server.playerbots", "Could not update the playerbots database, see log for details.");
                return false;
            }
        }

        if (!PlayerbotsDatabase.PrepareStatements())
        {
            LOG_ERROR("server.playerbots",
                      "Could not prepare statements of the playerbots database, see log for details.");
            return false;
        }

        return true;
    }

    /// Keeps the connections open.
    void OnModuleDatabasesKeepAlive() override { PlayerbotsDatabase.KeepAlive(); }

    /// Closes the database.
    void OnModuleDatabasesClosing() override { PlayerbotsDatabase.Close(); }

    /// Warns about slow questions to the database while the server runs.
    void OnDatabaseWarnAboutSyncQueries(bool apply) override { PlayerbotsDatabase.WarnAboutSyncQueries(apply); }

    /// Adds the version of the database for the command `.server info`.
    void OnDatabaseGetDBRevision(std::map<std::string, std::string>& revisions) override
    {
        std::string revision;
        if (QueryResult resultPlayerbot =
                PlayerbotsDatabase.Query("SELECT date FROM version_db_playerbots ORDER BY date DESC LIMIT 1"))
        {
            Field* fields = resultPlayerbot->Fetch();
            revision = fields[0].Get<std::string>();
        }

        if (revision.empty())
        {
            revision = "Unknown Playerbots Database Revision";
        }

        revisions["Playerbots"] = revision;
    }
};

namespace
{
/// Counts the death of a bot for the statistics.
void CountBotDeath(PlayerbotAI* botAI, bool isByPlayer)
{
    constexpr uint32 DEAD_AGAIN_TIME = 5 * MINUTE * IN_MILLISECONDS;
    Player* bot = botAI->GetBot();
    if (bot->InBattleground())
    {
        sBotEventCounter.Add(bot, BotEvent::DEATH_IN_BATTLEGROUND);
        return;
    }

    if (isByPlayer)
    {
        sBotEventCounter.Add(bot, BotEvent::DEATH_BY_PLAYER);
        return;
    }

    sBotEventCounter.Add(bot, BotEvent::DEATH_BY_CREATURE);
    if (botAI->creatureDeathTime && GetMSTimeDiffToNow(botAI->creatureDeathTime) < DEAD_AGAIN_TIME)
    {
        sBotEventCounter.Add(bot, BotEvent::DEAD_AGAIN);
    }

    botAI->creatureDeathTime = getMSTime();
}

/// Logs who killed a bot, and how many enemies attacked it. The core has already cleared the enemies of the bot, but
/// its AI still has the list of the last second.
void LogBotDeath(Player* bot, Unit* killer)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI || IsSelfBot(bot))
    {
        return;
    }

    AiObjectContext* context = botAI->GetAiObjectContext();
    uint32 attackers = 0;
    std::ostringstream levels;
    for (ObjectGuid const guid : context->GetValue<GuidVector>("attackers")->LazyGet())
    {
        if (Unit* unit = botAI->GetUnit(guid))
        {
            levels << (attackers++ ? "," : "") << uint32(unit->GetLevel());
        }
    }

    Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself();
    Creature* creature = killer->ToCreature();
    CountBotDeath(botAI, player != nullptr);
    NewRpgInfo& info = botAI->rpgInfo;
    auto const* doQuest = std::get_if<NewRpgInfo::DoQuest>(&info.data);
    time_t const lastFlee = context->GetValue<LastMovement&>("last movement")->Get().lastFlee;
    std::string const trip = info.IsTraveling() && info.moveFarPos.GetMapId() == bot->GetMapId()
                                 ? "on a trip, " + std::to_string(uint32(bot->GetExactDist2d(info.moveFarPos))) +
                                       " of " + std::to_string(uint32(info.travelDistance)) + " yards left"
                                 : "not on a trip";
    time_t const combatStart = context->GetValue<time_t>("combat start time")->Get();

    LOG_DEBUG(
        "playerbots",
        "[Death] {} (level {}, class {}) in zone {}: killed by {} {} (level {}, entry {}, rank {}), {} attackers "
        "(levels {}), status {}, quest {}, {}, {}, fight of {} seconds, began at {}% health and {}% mana, {} kills",
        bot->GetName(), bot->GetLevel(), bot->getClass(), bot->GetZoneId(), player ? "player" : "creature",
        player ? player->GetName() : killer->GetName(), killer->GetLevel(), creature ? creature->GetEntry() : 0,
        creature ? creature->GetCreatureTemplate()->rank : 0, attackers, levels.str(), uint32(info.GetStatus()),
        doQuest ? doQuest->questId : 0, lastFlee && time(nullptr) - lastFlee < 15 ? "ran away" : "did not run", trip,
        combatStart ? uint32(time(nullptr) - combatStart) : 0, botAI->fightStart.health, botAI->fightStart.mana,
        botAI->progressKills - botAI->fightStart.kills);
}
}  // namespace

/// What happens to a player or a bot: login, logout, chat, death, money, and the turn of a bot.
class PlayerbotsPlayerScript : public PlayerScript
{
public:
    /// The one "PlayerbotsPlayerScript" of a bot.
    PlayerbotsPlayerScript()
        : PlayerScript("PlayerbotsPlayerScript", {PLAYERHOOK_ON_CREATE,
                                                  PLAYERHOOK_ON_CREATE_ITEM,
                                                  PLAYERHOOK_ON_DELETE_FROM_DB,
                                                  PLAYERHOOK_ON_LOGIN,
                                                  PLAYERHOOK_ON_BEFORE_LOGOUT,
                                                  PLAYERHOOK_CAN_MARK_ACCOUNT_OFFLINE,
                                                  PLAYERHOOK_ON_AFTER_UPDATE,
                                                  PLAYERHOOK_ON_CREATURE_KILL_CREDIT,
                                                  PLAYERHOOK_ON_LEVEL_CHANGED,
                                                  PLAYERHOOK_ON_PVP_KILL,
                                                  PLAYERHOOK_ON_PLAYER_KILLED_BY_CREATURE,
                                                  PLAYERHOOK_ON_BEFORE_PETITION_SIGN,
                                                  PLAYERHOOK_ON_BEFORE_ACHI_COMPLETE,
                                                  PLAYERHOOK_CAN_PLAYER_USE_CHAT,
                                                  PLAYERHOOK_CAN_PLAYER_USE_PRIVATE_CHAT,
                                                  PLAYERHOOK_CAN_PLAYER_USE_GROUP_CHAT,
                                                  PLAYERHOOK_CAN_PLAYER_USE_GUILD_CHAT,
                                                  PLAYERHOOK_CAN_PLAYER_USE_CHANNEL_CHAT,
                                                  PLAYERHOOK_ON_GIVE_EXP,
                                                  PLAYERHOOK_ON_MAP_CHANGED,
                                                  PLAYERHOOK_ON_CALCULATE_TALENTS_POINTS,
                                                  PLAYERHOOK_ON_UPDATE_GATHERING_SKILL})
    {
    }

    /// Each herb, vein and skin, also without a point for the skill.
    void OnPlayerUpdateGatheringSkill(Player* player, uint32 skillId, uint32 /*current*/, uint32 /*gray*/,
                                      uint32 /*green*/, uint32 /*yellow*/, uint32& /*gain*/) override
    {
        if (skillId == SKILL_HERBALISM)
        {
            sBotEventCounter.Add(player, BotEvent::HERB_GATHERED);
        }
        else if (skillId == SKILL_MINING)
        {
            sBotEventCounter.Add(player, BotEvent::ORE_GATHERED);
        }
        else if (skillId == SKILL_SKINNING)
        {
            sBotEventCounter.Add(player, BotEvent::SKINNED);
        }
    }

    /// After a restart the core gives the numbers of deleted characters to new ones. Without this a new character gets
    /// the strategies and places of the deleted one.
    void OnPlayerCreate(Player* player) override
    {
        PlayerbotRepository::instance().Delete(player->GetGUID().GetCounter());
        sRandomPlayerbotMgr.DeleteStoredEvents(player->GetGUID().GetCounter());
    }

    /// Deletes what the module knows about a deleted character.
    void OnPlayerDeleteFromDB(CharacterDatabaseTransaction /*trans*/, uint32 guid) override
    {
        PlayerbotRepository::instance().Delete(guid);
        sRandomPlayerbotMgr.DeleteStoredEvents(guid);
    }

    /// Makes the manager of a player, and tells them about the bots.
    void OnPlayerLogin(Player* player) override
    {
        if (!player->GetSession()->IsHeadless())
        {
            PlayerbotsMgr::instance().AddPlayerbotData(player, false);
            sRandomPlayerbotMgr.OnPlayerLogin(player);

            // Before modifying the following messages, please make sure it does not violate the GNU GPLv2
            // license especially if you are distributing a repack or hosting a public server
            // e.g. you can replace the URL with your own repository,
            // but it should be publicly accessible and include all modifications you've made
            if (sPlayerbotAIConfig.Enabled)
            {
                ChatHandler(player->GetSession())
                    .SendSysMessage(
                        "|cff00ff00This server runs with |cff00ccffmod-playerbots|r "
                        "|cffcccccchttps://github.com/hermensbas/mod-playerbots|r");
            }

            if (sPlayerbotAIConfig.Enabled || sPlayerbotAIConfig.RandomBotAutologin)
            {
                std::string maxAllowedBotCount = std::to_string(sRandomPlayerbotMgr.GetMaxAllowedBotCount());

                ChatHandler(player->GetSession())
                    .SendSysMessage("|cff00ff00Playerbots:|r The server is configured with " + maxAllowedBotCount +
                                    " bots.");
            }
        }
    }

    /// Takes an item away that a bot has made only to train its skill.
    void OnPlayerCreateItem(Player* player, Item* item, uint32 count) override
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(player);
        if (!botAI || item->GetEntry() != std::exchange(botAI->rpgInfo.itemForShow, 0) || IsSelfBot(player) ||
            !SpellToCraftValue::IsFreeCrafter(botAI))
        {
            return;
        }

        // Not here: the spell still uses the item.
        botAI->RunInWorldThread([entry = item->GetEntry(), count](Player* bot)
                                { bot->DestroyItemCount(entry, count, /*update*/ true); });
    }

    /// Logs the bots of the player out with them.
    void OnPlayerBeforeLogout(Player* player) override
    {
        if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
        {
            PlayerbotAI* botAI = PlayerbotsMgr::instance().GetPlayerbotAI(player);

            if (botAI == nullptr || IsSelfBot(player))
            {
                playerbotMgr->LogoutAllBots();
            }
        }

        // It came with "bot self", and the core saves it: the player would keep free flights and all flight points.
        if (IsSelfBot(player))
        {
            player->SetTaxiCheater(false);
        }

        sRandomPlayerbotMgr.OnPlayerLogout(player);
    }

    /// From cmangos: other characters of the account can be in the world as bots, so only this one is offline now.
    bool OnPlayerCanMarkAccountOffline(ObjectGuid guid, uint32 /*accountId*/) override
    {
        if (!sPlayerbotAIConfig.Enabled)
        {
            return true;
        }

        CharacterDatabase.Execute("UPDATE characters SET online = 0 WHERE guid = {}", guid.GetCounter());
        return false;
    }

    /// Counts a kill, and passes the turn to loot on.
    void OnPlayerCreatureKillCredit(Player* player, Creature* killed) override
    {
        StoreLootAction::HandOffKeyClaim(killed);

        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(player))
        {
            ++botAI->progressKills;
            sBotEventCounter.Add(player, BotEvent::CREATURE_KILLED);
            // At the highest level there is no experience, which sets this to 0 for the others (XpGainAction).
            bool const isGrey = killed->GetLevel() <= Acore::XP::GetGrayLevel(player->GetLevel());
            if (!isGrey && (player->GetLevel() >= sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) ||
                            player->HasPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN)))
            {
                botAI->GetAiObjectContext()->GetValue<uint32>("death count")->Set(0);
            }
        }
    }

    /// One level by experience. More at once is a bot that starts over or gets a new level.
    void OnPlayerLevelChanged(Player* player, uint8 oldLevel) override
    {
        if (player->GetLevel() == oldLevel + 1 && GET_PLAYERBOT_AI(player))
        {
            sBotEventCounter.Add(player, BotEvent::LEVEL_GAINED);
        }
    }

    /// Counts a kill of a player, and tells it in the chat.
    void OnPlayerPVPKill(Player* killer, Player* killed) override
    {
        if (killer == killed)
        {
            return;
        }

        LogBotDeath(killed, killer);

        // cmangos HonorGainAction
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(killer);
        if (!botAI || IsSelfBot(killer))
        {
            return;
        }

        Value<uint32>* deathCount = botAI->GetAiObjectContext()->GetValue<uint32>("death count");
        if (deathCount->Get())
        {
            deathCount->Set(deathCount->Get() - 1);
        }

        if (!killer->InBattleground())
        {
            BroadcastHelper::BroadcastPlayerKill(botAI, killer, killed);
        }
    }

    /// Counts a death.
    void OnPlayerKilledByCreature(Creature* killer, Player* killed) override { LogBotDeath(killed, killer); }

    /// Lets bots of one account sign the charter of each other.
    void OnPlayerBeforePetitionSign(Player* player, ObjectGuid /*petitionGuid*/, bool& alreadySignedByAccount) override
    {
        if (!alreadySignedByAccount)
        {
            return;
        }

        // bots share accounts, so the same-account rule must not stop them from signing each other
        if (PlayerbotsMgr::instance().GetPlayerbotAI(player) != nullptr)
        {
            alreadySignedByAccount = false;
        }
    }

    /// On its start map a death knight has only the talent points of its quests, and the core takes the others away. A
    /// random bot does not do those quests.
    void OnPlayerCalculateTalentsPoints(Player const* player, uint32& points) override
    {
        if (player->getClass() != CLASS_DEATH_KNIGHT || player->GetMapId() != MAP_EBON_HOLD || !player->GetSession() ||
            !sPlayerbotAIConfig.IsInRandomAccountList(player->GetSession()->GetAccountId()))
        {
            return;
        }

        constexpr uint32 LEVEL_WITHOUT_TALENTS = 9;
        points = std::max<uint32>(points, player->GetLevel() - LEVEL_WITHOUT_TALENTS);
    }

    /// Bots update map strategies in HandleTeleportAck, which selfbots never reach.
    void OnPlayerMapChanged(Player* player) override
    {
        if (!IsSelfBot(player))
        {
            return;
        }

        PlayerbotAI* botAI = GET_PLAYERBOT_AI(player);

        if (sPlayerbotAIConfig.ApplyInstanceStrategies)
        {
            botAI->ApplyInstanceStrategies(player->GetMapId(), true);
        }

        if (sPlayerbotAIConfig.RestrictHealerDPS)
        {
            botAI->EvaluateHealerDpsStrategy();
        }
    }

    /// The turn of a bot, and of the manager of a player.
    void OnPlayerAfterUpdate(Player* player, uint32 diff) override
    {
        PlayerbotAI* const botAI = PlayerbotsMgr::instance().GetPlayerbotAI(player);

        if (botAI != nullptr)
        {
            // An error that nobody catches, such as a faulty packet or number, stops the server. So it ends only what
            // this bot does now.
            try
            {
                botAI->UpdateAI(diff);
            }
            catch (std::exception const& error)
            {
                constexpr uint32 DELAY_AFTER_ERROR = 5 * IN_MILLISECONDS;
                LOG_ERROR("playerbots", "Error in the AI of {}: {}", player->GetName(), error.what());
                botAI->SetNextCheckDelay(DELAY_AFTER_ERROR);
            }
        }

        if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
        {
            playerbotMgr->UpdateAI(diff);
        }
    }

    using PlayerScript::OnPlayerCanUseChat;  // keep the base overloads visible

    /// From cmangos: the bots nearby hear what a player says or yells.
    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 lang, std::string& msg) override
    {
        if ((type != CHAT_MSG_SAY && type != CHAT_MSG_YELL) || lang == LANG_ADDON || IsSaidByBot(player))
        {
            return true;
        }

        sRandomPlayerbotMgr.HandleCommand(type, msg, player);
        if (PlayerbotMgr* playerbotMgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player))
        {
            for (auto itr = playerbotMgr->GetPlayerBotsBegin(); itr != playerbotMgr->GetPlayerBotsEnd(); ++itr)
            {
                if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(itr->second);
                    botAI && RandomPlayerbotMgr::CanHear(itr->second, type, player))
                {
                    botAI->HandleCommand(type, msg, player);
                }
            }
        }

        return true;
    }

    /// A whisper: gives it to the bot as an order.
    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 lang, std::string& msg, Player* receiver) override
    {
        if (type != CHAT_MSG_WHISPER || lang == LANG_ADDON || IsSaidByBot(player))
        {
            return true;
        }

        PlayerbotAI* const botAI = PlayerbotsMgr::instance().GetPlayerbotAI(receiver);

        if (botAI == nullptr)
        {
            return true;
        }

        botAI->HandleCommand(type, msg, player);
        return true;
    }

    /// A message to the group: gives it to its bots as an order.
    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 lang, std::string& msg, Group* group) override
    {
        // Addon traffic (DBM, Carbonite, ...) is no bot command; its text used to trigger item commands like trade.
        if (lang == LANG_ADDON || IsSaidByBot(player))
        {
            return true;
        }

        for (GroupReference* itr = group->GetFirstMember(); itr != nullptr; itr = itr->next())
        {
            Player* const member = itr->GetSource();

            if (member == nullptr)
            {
                continue;
            }

            PlayerbotAI* const botAI = PlayerbotsMgr::instance().GetPlayerbotAI(member);

            if (botAI == nullptr)
            {
                continue;
            }

            botAI->HandleCommand(type, msg, player);
        }

        return true;
    }

    /// A message to the guild: gives it to its bots as an order.
    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 lang, std::string& msg, Guild* /*guild*/) override
    {
        if (type != CHAT_MSG_GUILD || lang == LANG_ADDON || IsSaidByBot(player))
        {
            return true;
        }

        sRandomPlayerbotMgr.HandleCommand(type, msg, player);

        PlayerbotMgr* playerbotMgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);

        if (playerbotMgr == nullptr)
        {
            return true;
        }

        for (PlayerBotMap::const_iterator it = playerbotMgr->GetPlayerBotsBegin();
             it != playerbotMgr->GetPlayerBotsEnd(); ++it)
        {
            Player* const bot = it->second;

            if (bot == nullptr)
            {
                continue;
            }

            if (bot->GetGuildId() != player->GetGuildId())
            {
                continue;
            }

            if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
            {
                botAI->HandleCommand(type, msg, player);
            }
        }

        return true;
    }

    /// A message in a channel: gives it to the bots as an order.
    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 /*lang*/, std::string& msg, Channel* channel) override
    {
        if (IsSaidByBot(player))
        {
            return true;
        }

        PlayerbotMgr* const playerbotMgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);

        if (playerbotMgr != nullptr && channel->GetFlags() & 0x18)
        {
            playerbotMgr->HandleCommand(type, msg);
        }

        sRandomPlayerbotMgr.HandleCommand(type, msg, player);

        return true;
    }

    /// No bot of the world gets an achievement as the first of the realm.
    bool OnPlayerBeforeAchievementComplete(Player* player, AchievementEntry const* achievement) override
    {
        if ((sRandomPlayerbotMgr.IsRandomBot(player) || sRandomPlayerbotMgr.IsAddclassBot(player)) &&
            (achievement->flags & (ACHIEVEMENT_FLAG_REALM_FIRST_REACH | ACHIEVEMENT_FLAG_REALM_FIRST_KILL)))
        {
            return false;
        }

        return true;
    }

    /// Changes the experience of bots, as the settings say.
    void OnPlayerGiveXP(Player* player, uint32& amount, Unit* /*victim*/, uint8 /*xpSource*/) override
    {
        // early return
        if (sPlayerbotAIConfig.RandomBotXPRate == 1.0 || !player)
        {
            return;
        }

        // no XP multiplier, when player is no bot.
        if (!player->GetSession()->IsHeadless() || !sRandomPlayerbotMgr.IsRandomBot(player))
        {
            return;
        }

        // no XP multiplier, when bot is in a group with a real player.
        if (Group* group = player->GetGroup())
        {
            for (GroupReference* gref = group->GetFirstMember(); gref; gref = gref->next())
            {
                Player* member = gref->GetSource();
                if (!member)
                {
                    continue;
                }

                if (!member->GetSession()->IsHeadless())
                {
                    return;
                }
            }
        }

        // otherwise apply bot XP multiplier.
        amount = static_cast<uint32>(std::round(static_cast<float>(amount) * sPlayerbotAIConfig.RandomBotXPRate));
    }

private:
    /// It is no command for other bots: a language model can write it, and the bot can be on the account of a game
    /// master.
    static bool IsSaidByBot(Player* player) { return GET_PLAYERBOT_AI(player) && !IsSelfBot(player); }
};

/// Cleans up when the core takes a player out of the memory.
class PlayerbotsMiscScript : public MiscScript
{
public:
    /// The one "PlayerbotsMiscScript" of a bot.
    PlayerbotsMiscScript() : MiscScript("PlayerbotsMiscScript", {MISCHOOK_ON_DESTRUCT_PLAYER}) {}

    /// Forgets the player.
    void OnDestructPlayer(Player* player) override { PlayerbotsMgr::instance().OnDestructPlayer(player); }
};

/// Shows a bot the packets that the server sends to it, and to its player.
class PlayerbotsServerScript : public ServerScript
{
public:
    /// The one "PlayerbotsServerScript" of a bot.
    PlayerbotsServerScript()
        : ServerScript("PlayerbotsServerScript", {SERVERHOOK_ON_PACKET_SENT, SERVERHOOK_CAN_PACKET_RECEIVE})
    {
    }

    /// Shows the packet to the bot, or to the bots of the player.
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        Player* player = session->GetPlayer();

        if (player == nullptr)
        {
            return;
        }

        PlayerbotAI* botAI = PlayerbotsMgr::instance().GetPlayerbotAI(player);

        if (botAI != nullptr)
        {
            botAI->HandleBotOutgoingPacket(packet);
        }

        if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
        {
            playerbotMgr->HandleMasterOutgoingPacket(packet);
        }
    }

    /// Shows a packet of a player to their bots.
    bool CanPacketReceive(WorldSession* session, WorldPacket const& packet) override
    {
        if (Player* player = session->GetPlayer())
        {
            if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
            {
                playerbotMgr->HandleMasterIncomingPacket(packet);
            }
        }

        return true;
    }
};

/// Handles the waiting packets of the bots of a real player.
class PlayerbotsSessionScript : public SessionScript
{
public:
    /// The one "PlayerbotsSessionScript" of a bot.
    PlayerbotsSessionScript() : SessionScript("PlayerbotsSessionScript", {SESSIONHOOK_ON_UPDATE}) {}

    /// Runs on the world thread for every real session: drains the packet queues of the bots it owns
    void OnSessionUpdate(WorldSession* session, uint32 /*diff*/) override
    {
        if (Player* player = session->GetPlayer())
        {
            if (PlayerbotMgr* playerbotMgr = GET_PLAYERBOT_MGR(player))
            {
                playerbotMgr->UpdateSessions();
            }
        }
    }
};

/// Forgets the paths of a map that is gone, and sends no updates of objects to a bot without a client.
class PlayerbotsAllMapScript : public AllMapScript
{
public:
    /// The one "PlayerbotsAllMapScript" of a bot.
    PlayerbotsAllMapScript()
        : AllMapScript("PlayerbotsAllMapScript",
                       {ALLMAPHOOK_ON_DESTROY_MAP, ALLMAPHOOK_CAN_SEND_OBJECT_UPDATES_TO_PLAYER})
    {
    }

    /// Forgets the paths.
    void OnDestroyMap(Map* map) override { BotPathGenerator::ForgetMap(map); }

    /// Bots have no client to render object updates; only self bots still need them
    bool CanSendObjectUpdatesToPlayer(Map* /*map*/, Player* player) override
    {
        PlayerbotAI* botAI = PlayerbotsMgr::instance().GetPlayerbotAI(player);

        if (botAI == nullptr)
        {
            return true;
        }

        return IsSelfBot(player);
    }
};

/// Gives a bot its own search for a path.
class PlayerbotsWorldObjectScript : public WorldObjectScript
{
public:
    /// The one "PlayerbotsWorldObjectScript" of a bot.
    PlayerbotsWorldObjectScript()
        : WorldObjectScript("PlayerbotsWorldObjectScript", {WORLDOBJECTHOOK_CAN_CALCULATE_PATH})
    {
    }

    /// No client steers a bot or a SelfBot, so it gets its own path search
    bool CanCalculatePath(WorldObject const* object, PathGenerator& path, bool forceDest) override
    {
        return !BotPathGenerator::CalculateFor(object, path, forceDest);
    }
};

/// Keeps the dungeon finder from making a group of only bots.
class PlayerbotsGlobalScript : public GlobalScript
{
public:
    /// The one "PlayerbotsGlobalScript" of a bot.
    PlayerbotsGlobalScript() : GlobalScript("PlayerbotsGlobalScript", {GLOBALHOOK_CAN_CREATE_LFG_PROPOSAL}) {}

    /// Never form a dungeon group made only of bots
    bool CanCreateLfgProposal(lfg::Lfg5Guids const& guids) override
    {
        for (ObjectGuid const& guid : guids.guids)
        {
            Player* player = ObjectAccessor::FindPlayer(guid);

            if (guid.IsGroup() || IsRealPlayer(player) || IsSelfBot(player))
            {
                return true;
            }
        }

        return false;
    }
};

/// Starts the bots with the server, updates their managers, and stops them with the server.
class PlayerbotsWorldScript : public WorldScript
{
public:
    /// The one "PlayerbotsWorldScript" of a bot.
    PlayerbotsWorldScript()
        : WorldScript("PlayerbotsWorldScript",
                      {WORLDHOOK_ON_BEFORE_WORLD_INITIALIZED, WORLDHOOK_ON_UPDATE, WORLDHOOK_ON_SHUTDOWN})
    {
    }

    /// Reads the settings and builds the first lists, before the world opens.
    void OnBeforeWorldInitialized() override
    {
        // Before modifying the following messages, please make sure it does not violate the GNU GPLv2
        // license especially if you are distributing a repack or hosting a public server
        // e.g. you can replace the URL with your own repository,
        // but it should be publicly accessible and include all modifications you've made
        LOG_INFO("server.loading", "╔══════════════════════════════════════════════════════════╗");
        LOG_INFO("server.loading", "║                                                          ║");
        LOG_INFO("server.loading", "║              AzerothCore Playerbots Module               ║");
        LOG_INFO("server.loading", "║                                                          ║");
        LOG_INFO("server.loading", "╟──────────────────────────────────────────────────────────╢");
        LOG_INFO("server.loading", "║     mod-playerbots is a community-driven open-source     ║");
        LOG_INFO("server.loading", "║  project based on AzerothCore, licensed under GNU GPLv2  ║");
        LOG_INFO("server.loading", "╟──────────────────────────────────────────────────────────╢");
        LOG_INFO("server.loading", "║       https://github.com/hermensbas/mod-playerbots       ║");
        LOG_INFO("server.loading", "╚══════════════════════════════════════════════════════════╝");

        uint32 oldMSTime = getMSTime();

        LOG_INFO("server.loading", " ");
        LOG_INFO("server.loading", "Load Playerbots Config...");

        sPlayerbotAIConfig.Initialize();
        // Only here: when the settings are read again, a running measurement goes on.
        PerfMonitor::SetEnabled(sPlayerbotAIConfig.PerfMonEnabled);

        LOG_INFO("server.loading", ">> Loaded playerbots config in {} ms", GetMSTimeDiffToNow(oldMSTime));
        LOG_INFO("server.loading", " ");

        PlayerbotSpellRepository::Instance().Initialize();
        CheckMountStateAction::LoadPreferredMounts();

        LOG_INFO("server.loading", "Loading gather node index...");
        GatherNodeMgr::instance().Load();
        sItemSourceMgr.Load();
    }

    /// World thread only. All maps wait for it, so each part is measured.
    void OnUpdate(uint32 diff) override
    {
        sPerfMonitor.CountTick(diff);
        auto const measure = [](char const* name, auto const& update)
        {
            PerfMonitorOperation pmo(PERF_MON_RNDBOT, name);
            update();
        };

        // Headless sessions whose login holder is in flight
        measure("UpdatePendingLogins", [] { PlayerbotHolder::UpdatePendingLogins(); });
        // Per-bot packet queues
        measure("UpdateSessions", [] { sRandomPlayerbotMgr.UpdateSessions(); });
        measure("WorldThread", [] { WorldThread::Update(); });
        measure("UpdateDatabaseDelay", [] { sRandomPlayerbotMgr.UpdateDatabaseDelay(); });
        sRandomPlayerbotMgr.UpdateAI(diff);  // It measures itself
        measure("UpdateBots", [] { sRandomPlayerbotMgr.UpdateBots(); });
        measure("UpdateOrders", [] { sRandomPlayerbotMgr.UpdateOrders(); });
        measure("Normalizer", [] { sBotActiveAloneNormalizer.Update(sRandomPlayerbotMgr.GetAllBots()); });
        measure("LoginBots", [] { sRandomPlayerbotMgr.LoginBots(); });
        measure("LoginFreeAlts", [] { sRandomPlayerbotMgr.LoginFreeAlts(); });
        measure("ClearExpiredValues", [] { PlayerbotsMgr::instance().ClearExpiredValues(); });
        measure("AuctionHouse", [diff] { sAhBot.Update(diff); });
        measure("GuildOrders", [diff] { sGuildOrderMgr.Update(diff); });
    }

    /// Runs before the sessions are kicked on server shutdown
    void OnShutdown() override
    {
        LlmClient::instance().Stop();
        LOG_INFO("playerbots", "Logging out all bots...");
        sRandomPlayerbotMgr.LogoutAllBots();
        PlayerbotHolder::ClearPendingLogins();
    }
};

/// Tells the guild orders that something changed in the bank of a guild.
class PlayerbotsGuildScript : public GuildScript
{
public:
    /// The one "PlayerbotsGuildScript" of a bot.
    PlayerbotsGuildScript() : GuildScript("PlayerbotsGuildScript", {GUILDHOOK_ON_ITEM_MOVE}) {}

    /// Tells it.
    void OnItemMove(Guild* guild, Player* /*player*/, Item* /*item*/, bool /*isSrcBank*/, uint8 /*srcContainer*/,
                    uint8 /*srcSlotId*/, bool /*isDestBank*/, uint8 /*destContainer*/, uint8 /*destSlotId*/) override
    {
        sGuildOrderMgr.OnBankItemMove(guild->GetId());
    }
};

/// The offers of AhBot: the bots in whose names it makes them know nothing about them.
class PlayerbotsAuctionHouseScript : public AuctionHouseScript
{
public:
    /// The one "PlayerbotsAuctionHouseScript" of a bot.
    PlayerbotsAuctionHouseScript()
        : AuctionHouseScript("PlayerbotsAuctionHouseScript",
                             {AUCTIONHOUSEHOOK_ON_AUCTION_EXPIRE,
                              AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_SEND_AUCTION_SALE_PENDING_MAIL,
                              AUCTIONHOUSEHOOK_ON_BEFORE_AUCTIONHOUSEMGR_SEND_AUCTION_EXPIRED_MAIL})
    {
    }

    /// The core would lose track of an item that nobody bought and nobody gets back.
    void OnAuctionExpire(AuctionHouseObject* /*ah*/, AuctionEntry* entry) override
    {
        if (AhBot::IsMadeUp(entry))
        {
            AhBot::DeleteItem(entry);
        }
    }

    /// A letter without money, for all bots.
    void OnBeforeAuctionHouseMgrSendAuctionSalePendingMail(AuctionHouseMgr* /*auctionHouseMgr*/, AuctionEntry* auction,
                                                           Player* /*owner*/, uint32& /*owner_accId*/,
                                                           bool& sendMail) override
    {
        if (AhBot::IsFromBot(auction->owner))
        {
            sendMail = false;
        }
    }

    /// No mail for an offer that belongs to no bot.
    void OnBeforeAuctionHouseMgrSendAuctionExpiredMail(AuctionHouseMgr* /*auctionHouseMgr*/, AuctionEntry* auction,
                                                       Player* /*owner*/, uint32& /*owner_accId*/,
                                                       bool& /*sendNotification*/, bool& sendMail) override
    {
        if (AhBot::IsMadeUp(auction))
        {
            sendMail = false;
        }
    }
};

/// Chooses the tactics for both sides when a battleground starts, and forgets them at its end.
class PlayerBotsBGScript : public BGScript
{
public:
    /// The one "PlayerBotsBGScript" of a bot.
    PlayerBotsBGScript()
        : BGScript("PlayerBotsBGScript",
                   {ALLBATTLEGROUNDHOOK_ON_BATTLEGROUND_START, ALLBATTLEGROUNDHOOK_ON_BATTLEGROUND_END_REWARD,
                    ALLBATTLEGROUNDHOOK_ON_BATTLEGROUND_DESTROY})
    {
    }

    /// Chooses the tactics by chance.
    void OnBattlegroundStart(Battleground* bg) override
    {
        BGStrategyData data;
        BattlegroundTypeId bgType = bg->GetBgTypeID();
        if (bgType == BATTLEGROUND_RB)  // a random-queue game: the rolled map
        {
            bgType = bg->GetBgTypeID(true);
        }

        switch (bgType)
        {
            case BATTLEGROUND_WS:
                data.allianceStrategy = urand(0, WS_STRATEGY_MAX - 1);
                data.hordeStrategy = urand(0, WS_STRATEGY_MAX - 1);
                break;
            case BATTLEGROUND_AB:
                data.allianceStrategy = urand(0, AB_STRATEGY_MAX - 1);
                data.hordeStrategy = urand(0, AB_STRATEGY_MAX - 1);
                break;
            case BATTLEGROUND_AV:
                data.allianceStrategy = urand(0, AV_STRATEGY_MAX - 1);
                data.hordeStrategy = urand(0, AV_STRATEGY_MAX - 1);
                break;
            case BATTLEGROUND_EY:
                data.allianceStrategy = urand(0, EY_STRATEGY_MAX - 1);
                data.hordeStrategy = urand(0, EY_STRATEGY_MAX - 1);
                break;
            default:
                break;
        }

        BGTactics::SetBotStrategies(bg->GetInstanceID(), data);
    }

    /// Counts it for the statistics.
    void OnBattlegroundEndReward(Battleground* bg, Player* player, TeamId winnerTeamId) override
    {
        if (!GET_PLAYERBOT_AI(player))
        {
            return;
        }

        sBotEventCounter.Add(player, BotEvent::BATTLEGROUND_FINISHED);
        if (player->GetBgTeamId() == winnerTeamId && !bg->isArena())
        {
            sBotEventCounter.Add(player, BotEvent::BATTLEGROUND_WON);
        }
    }

    /// Not at its end: a battleground that all players leave has none.
    void OnBattlegroundDestroy(Battleground* bg) override { BGTactics::ClearBotStrategies(bg->GetInstanceID()); }
};

void AddPlayerbotsSecureLoginScripts();
void AddPlayerbotsSelfBotAfkScripts();
void AddSC_Aq40BotScripts();
void AddSC_BlackTempleBotScripts();
void AddSC_HyjalBotScripts();
void AddSC_IcecrownBotScripts();
void AddSC_MagtheridonBotScripts();
void AddSC_RubySanctumBotScripts();
void AddSC_SerpentshrineCavernBotScripts();
void AddSC_TempestKeepBotScripts();
void AddSC_SunwellBotScripts();
void AddSC_randombot_level_mgr();

/// Registers all scripts of the module. The core calls it.
void AddPlayerbotsScripts()
{
    new PlayerbotsDatabaseScript();
    new PlayerbotsPlayerScript();
    new PlayerbotsMiscScript();
    new PlayerbotsServerScript();
    new PlayerbotsSessionScript();
    new PlayerbotsAllMapScript();
    new PlayerbotsWorldObjectScript();
    new PlayerbotsGlobalScript();
    new PlayerbotsWorldScript();
    new PlayerbotsAuctionHouseScript();
    new PlayerbotsGuildScript();
    new PlayerBotsBGScript();
    AddPlayerbotsSecureLoginScripts();
    AddPlayerbotsSelfBotAfkScripts();
    AddPlayerbotsCommandscripts();
    PlayerBotsGuildValidationScript();
    AddSC_Aq40BotScripts();
    AddSC_BlackTempleBotScripts();
    AddSC_HyjalBotScripts();
    AddSC_IcecrownBotScripts();
    AddSC_MagtheridonBotScripts();
    AddSC_RubySanctumBotScripts();
    AddSC_SerpentshrineCavernBotScripts();
    AddSC_TempestKeepBotScripts();
    AddSC_SunwellBotScripts();
    AddSC_randombot_level_mgr();
}
