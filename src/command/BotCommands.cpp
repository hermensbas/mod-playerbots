/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CharacterCache.h"
#include "Chat.h"
#include "Common.h"
#include "Config.h"
#include "Containers.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "PlayerbotFactory.h"
#include "PlayerbotGuildMgr.h"
#include "PlayerbotMgr.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "SharedDefines.h"
#include "StringConvert.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

/// Keeps a bot from getting new gear two times at the same moment.
class BotInitGuard
{
public:
    /// Claims the bot, unless somebody else is already giving it new gear.
    BotInitGuard(ObjectGuid guid) : guid(guid), active(false)
    {
        if (!botsBeingInitialized.contains(guid))
        {
            botsBeingInitialized.insert(guid);
            active = true;
        }
    }

    /// Lets go of the bot, when this guard had claimed it.
    ~BotInitGuard()
    {
        if (active)
        {
            botsBeingInitialized.erase(guid);
        }
    }

    /// Is somebody else busy with this bot?
    bool IsLocked() const { return !active; }

private:
    ObjectGuid guid;
    bool active;
    static std::unordered_set<ObjectGuid> botsBeingInitialized;
};

std::unordered_set<ObjectGuid> BotInitGuard::botsBeingInitialized;

bool PlayerbotCommands::HandleBot(ChatHandler* handler, char const* args)
{
    if (!args || !*args || !strcmp(args, "help"))
    {
        PlayerbotCommandHelp::Send(handler, "bot", "your bots", PlayerbotCommandHelp::BOT);
        return true;
    }

    return PlayerbotMgr::HandlePlayerbotMgrCommand(handler, args);
}

/// One level more for the bot, up to the level of its player. It empties the bags, so not for nothing.
static std::string LevelUp(Player* bot)
{
    Player* master = GET_PLAYERBOT_AI(bot)->GetMaster();
    if (!master || bot->GetLevel() >= master->GetLevel())
    {
        return "it has your level already";
    }

    PlayerbotFactory factory(bot, bot->GetLevel() + 1);
    factory.Randomize(true);
    factory.InitTalentsTree(/*increment*/ true);
    return "ok";
}

std::string const PlayerbotHolder::ProcessBotCommand(std::string const cmd, ObjectGuid guid, ObjectGuid masterguid,
                                                     bool admin, uint32 masterAccountId, uint32)
{
    if (!sPlayerbotAIConfig.Enabled || guid.IsEmpty())
    {
        return "bot system is disabled";
    }

    // bool isRandomBot = sRandomPlayerbotMgr.IsRandomBot(guid.GetCounter()); //not used, line marked for removal.
    // bool isRandomAccount = sPlayerbotAIConfig.IsInRandomAccountList(botAccount); //not used, shadowed, line marked
    // for removal. bool isMasterAccount = (masterAccountId == botAccount); //not used, line marked for removal.

    if (cmd == "add" || cmd == "addaccount" || cmd == "login")
    {
        // A character that lives on its own comes to its player.
        if (sCharacterCache->GetCharacterAccountIdByGuid(guid) == masterAccountId &&
            sRandomPlayerbotMgr.IsFreeAlt(ObjectAccessor::FindConnectedPlayer(guid)))
        {
            sRandomPlayerbotMgr.LogoutPlayerBot(guid);
        }

        if (ObjectAccessor::FindConnectedPlayer(guid))
        {
            return "player already logged in";
        }

        // For addaccount command, verify it's an account name
        if (cmd == "addaccount")
        {
            uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(guid);
            if (!accountId)
            {
                return "character not found";
            }

            if (!sPlayerbotAIConfig.AllowAccountBots && accountId != masterAccountId &&
                !(sPlayerbotAIConfig.AllowTrustedAccountBots && IsAccountLinked(accountId, masterAccountId)))
            {
                return "you can only add bots from your own account or linked accounts";
            }
        }

        // It tells the player the reason when it refuses.
        AddPlayerBot(guid, masterAccountId);
        return botLoading.contains(guid) ? "ok" : "refused";
    }
    else if (cmd == "remove" || cmd == "logout" || cmd == "rm")
    {
        if (!ObjectAccessor::FindPlayer(guid))
        {
            return "player is offline";
        }

        // As in cmangos: an admin can send away every random bot, for example one that hangs.
        if (!GetPlayerBot(guid))
        {
            Player* bot = sRandomPlayerbotMgr.GetPlayerBot(guid);
            if (!bot || !admin)
            {
                return "not your bot";
            }

            sRandomPlayerbotMgr.LogoutPlayerBot(guid);
            return "ok";
        }

        LogoutPlayerBot(guid);
        return "ok";
    }

    // From cmangos.
    if (cmd == "always")
    {
        uint32 const accountId = sCharacterCache->GetCharacterAccountIdByGuid(guid);
        if (!sPlayerbotAIConfig.AlwaysOnlineAlts)
        {
            return "this server does not allow it (Playerbots.AlwaysOnlineAlts)";
        }

        if (sPlayerbotAIConfig.IsInRandomAccountList(accountId) || (!admin && accountId != masterAccountId))
        {
            return "only for a character of your own account";
        }

        return sRandomPlayerbotMgr.ChangeFreeAlt(guid) ? "lives on as a bot while you are away"
                                                       : "no longer lives on while you are away";
    }

    // if (admin)
    // {
    Player* bot = GetPlayerBot(guid);
    if (!bot)
    {
        bot = sRandomPlayerbotMgr.GetPlayerBot(guid);
    }

    if (!bot)
    {
        return "bot not found";
    }

    bool addClassBot = sRandomPlayerbotMgr.IsAddclassBot(guid.GetCounter());

    if (!addClassBot)
    {
        // Only for the own ones: the list of the random bots has those of other players too.
        if (!(cmd == "refresh=raid" && sPlayerbotAIConfig.ResetInstanceIdForAltBots && GetPlayerBot(guid)))
        {
            return "ERROR: You can only use this command on addclass bots.";
        }
    }

    if (!admin)
    {
        Player* master = ObjectAccessor::FindConnectedPlayer(masterguid);
        if (master && (master->IsInCombat() || bot->IsInCombat()))
        {
            return "ERROR: You can not use this command during combat.";
        }
    }

    if (GET_PLAYERBOT_AI(bot))
    {
        if (Player* master = GET_PLAYERBOT_AI(bot)->GetMaster())
        {
            if (master->GetSession()->GetSecurity() <= SEC_PLAYER && sPlayerbotAIConfig.AutoInitOnly &&
                cmd != "init=auto")
            {
                return "The command is not allowed, use init=auto instead.";
            }

            //  Use boot guard
            BotInitGuard guard(bot->GetGUID());
            if (guard.IsLocked())
            {
                return "Initialization already in progress, please wait.";
            }

            constexpr std::string_view INIT = "init=";
            if (cmd == "init=white" || cmd == "init=common")
            {
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_NORMAL);
                factory.Randomize(false);
                return "ok";
            }
            else if (cmd == "init=green" || cmd == "init=uncommon")
            {
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_UNCOMMON);
                factory.Randomize(false);
                return "ok";
            }
            else if (cmd == "init=blue" || cmd == "init=rare")
            {
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_RARE);
                factory.Randomize(false);
                return "ok";
            }
            else if (cmd == "init=epic" || cmd == "init=purple")
            {
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_EPIC);
                factory.Randomize(false);
                return "ok";
            }
            else if (cmd == "init=legendary" || cmd == "init=yellow")
            {
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_LEGENDARY);
                factory.Randomize(false);
                return "ok";
            }
            else if (cmd == "init=auto")
            {
                uint32 mixedGearScore = PlayerbotAI::GetMixedGearScore(master, true, false, 12) *
                                        sPlayerbotAIConfig.AutoInitEquipLevelLimitRatio;
                // work around: distinguish from 0 if no gear
                if (mixedGearScore == 0)
                {
                    mixedGearScore = 1;
                }
                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_LEGENDARY, mixedGearScore);
                factory.Randomize(false);
                return "ok, gear score limit: " +
                       std::to_string(mixedGearScore /
                                      PlayerbotAI::GetItemScoreMultiplier(ItemQualities(ITEM_QUALITY_EPIC))) +
                       "(for epic)";
            }
            else if (cmd.starts_with(INIT))
            {
                Optional<uint32> const gs = Acore::StringTo<uint32>(std::string_view(cmd).substr(INIT.size()));
                if (!gs)
                {
                    return "ERROR: use init=auto, white, green, blue, epic, legendary or a number";
                }

                PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_LEGENDARY, *gs);
                factory.Randomize(false);
                float const perItemLevel = PlayerbotAI::GetItemScoreMultiplier(ITEM_QUALITY_EPIC);
                return "ok, gear score limit: " + std::to_string(*gs / perItemLevel) + "(for epic)";
            }
        }

        if (cmd == "refresh=raid")
        {  // TODO: This function is not perfect yet. If you are already in a raid,
            // after the command is executed, the AI ​​needs to go back online or exit the raid and re-enter.
            PlayerbotFactory factory(bot, bot->GetLevel());
            factory.UnbindInstance();
            return "ok";
        }
    }

    if (cmd == "levelup" || cmd == "level")
    {
        return LevelUp(bot);
    }
    else if (cmd == "refresh")
    {
        PlayerbotFactory factory(bot, bot->GetLevel());
        factory.Refresh();
        return "ok";
    }
    else if (cmd == "random")
    {
        sRandomPlayerbotMgr.Randomize(bot);
        return "ok";
    }
    else if (cmd == "quests")
    {
        PlayerbotFactory factory(bot, bot->GetLevel());
        factory.InitInstanceQuests();
        return "Initialization quests";
    }
    // }

    return "unknown command";
}

/// Added for gender choice : Returns the gender of an offline character: 0 = male, 1 = female.
static uint8 GetOfflinePlayerGender(ObjectGuid guid)
{
    QueryResult result = CharacterDatabase.Query("SELECT gender FROM characters WHERE guid = {}", guid.GetCounter());

    if (result)
    {
        return (*result)[0].Get<uint8>();  // 0 = male, 1 = female
    }

    return GENDER_MALE;  // fallback value
}

bool PlayerbotMgr::HandlePlayerbotMgrCommand(ChatHandler* handler, char const* args)
{
    if (!sPlayerbotAIConfig.Enabled)
    {
        handler->PSendSysMessage("|cffff0000Playerbot system is currently disabled!");
        return false;
    }

    WorldSession* m_session = handler->GetSession();
    if (!m_session)
    {
        handler->PSendSysMessage("You may only add bots from an active session");
        return false;
    }

    Player* player = m_session->GetPlayer();
    PlayerbotMgr* mgr = GET_PLAYERBOT_MGR(player);
    if (!mgr)
    {
        handler->PSendSysMessage("You cannot control bots yet");
        return false;
    }

    std::vector<std::string> messages = mgr->HandlePlayerbotCommand(args, player);
    if (messages.empty())
    {
        return true;
    }

    for (std::vector<std::string>::iterator i = messages.begin(); i != messages.end(); ++i)
    {
        handler->PSendSysMessage("{}", i->c_str());
    }

    return true;
}

std::vector<std::string> PlayerbotHolder::HandlePlayerbotCommand(char const* args, Player* master)
{
    std::vector<std::string> messages;

    if (!*args)
    {
        messages.push_back("usage: list/reload/self or add/addaccount/init/remove PLAYERNAME\n");
        messages.push_back("usage: addclass CLASSNAME [male|female|0|1]");
        return messages;
    }

    char* cmd = strtok((char*)args, " ");
    char* charname = strtok(nullptr, " ");
    char* genderArg = strtok(nullptr, " ");  // Added for gender choice [male|female|0|1] optionnel

    if (!cmd)
    {
        messages.push_back("usage: list/reload/self or add/init/remove PLAYERNAME or addclass CLASSNAME [male|female]");
        return messages;
    }

    if (!strcmp(cmd, "initself"))
    {
        if (master->CanBeGameMaster())
        {
            // OnBotLogin(master);
            PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_EPIC);
            factory.Randomize(false);
            messages.push_back("initself ok");
            return messages;
        }
        else
        {
            messages.push_back("ERROR: Only GM can use this command.");
            return messages;
        }
    }

    if (!strncmp(cmd, "initself=", 9))
    {
        if (!strcmp(cmd, "initself=uncommon"))
        {
            if (master->CanBeGameMaster())
            {
                // OnBotLogin(master);
                PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_UNCOMMON);
                factory.Randomize(false);
                messages.push_back("initself ok");
                return messages;
            }
            else
            {
                messages.push_back("ERROR: Only GM can use this command.");
                return messages;
            }
        }
        if (!strcmp(cmd, "initself=rare"))
        {
            if (master->CanBeGameMaster())
            {
                // OnBotLogin(master);
                PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_RARE);
                factory.Randomize(false);
                messages.push_back("initself ok");
                return messages;
            }
            else
            {
                messages.push_back("ERROR: Only GM can use this command.");
                return messages;
            }
        }
        if (!strcmp(cmd, "initself=epic"))
        {
            if (master->CanBeGameMaster())
            {
                // OnBotLogin(master);
                PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_EPIC);
                factory.Randomize(false);
                messages.push_back("initself ok");
                return messages;
            }
            else
            {
                messages.push_back("ERROR: Only GM can use this command.");
                return messages;
            }
        }
        if (!strcmp(cmd, "initself=legendary"))
        {
            if (master->CanBeGameMaster())
            {
                // OnBotLogin(master);
                PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_LEGENDARY);
                factory.Randomize(false);
                messages.push_back("initself ok");
                return messages;
            }
            else
            {
                messages.push_back("ERROR: Only GM can use this command.");
                return messages;
            }
        }

        if (!master->CanBeGameMaster())
        {
            messages.push_back("ERROR: Only GM can use this command.");
            return messages;
        }

        Optional<uint32> const gs = Acore::StringTo<uint32>(cmd + strlen("initself="));
        if (!gs)
        {
            messages.push_back("ERROR: use initself=uncommon, rare, epic, legendary or a number");
            return messages;
        }

        PlayerbotFactory factory(master, master->GetLevel(), ITEM_QUALITY_LEGENDARY, *gs);
        factory.Randomize(false);
        messages.push_back("initself ok, gs = " + std::to_string(*gs));
        return messages;
    }

    if (!strcmp(cmd, "list"))
    {
        messages.push_back(ListBots(master));
        return messages;
    }

    if (!strcmp(cmd, "reload"))
    {
        if (master->CanBeGameMaster())
        {
            sConfigMgr->Reload();
            sPlayerbotAIConfig.Initialize();
            messages.push_back("Config reloaded.");
            return messages;
        }
        else
        {
            messages.push_back("ERROR: Only GM can use this command.");
            return messages;
        }
    }

    if (!strcmp(cmd, "self"))
    {
        if (GET_PLAYERBOT_AI(master))
        {
            messages.push_back("SelfBot is now deactivated.");
            // Else the last way goes on to its end (cmangos).
            if (!master->IsInFlight())
            {
                master->StopMoving();
                master->GetMotionMaster()->Clear();
            }

            PlayerbotsMgr::instance().RemovePlayerbotAI(master);

            if (master->isTaxiCheater())
            {
                master->SetTaxiCheater(false);
            }
        }
        // The bot can give this character levels, spells and equipment for free ("maintenance", "autogear").
        else if (master->GetSession()->GetSecurity() < SEC_ADMINISTRATOR)
        {
            messages.push_back("Only an admin account can use this command.");
        }
        else
        {
            messages.push_back("SelfBot is now active.");
            PlayerbotsMgr::instance().AddPlayerbotData(master, true);
            PlayerbotAI* botAI = GET_PLAYERBOT_AI(master);
            botAI->SetMaster(master);
            botAI->ResetStrategies();
            PlayerbotRepository::instance().Load(botAI);

            if (sPlayerbotAIConfig.ApplyInstanceStrategies)
            {
                botAI->ApplyInstanceStrategies(master->GetMapId());
            }

            if (sPlayerbotAIConfig.RestrictHealerDPS)
            {
                botAI->EvaluateHealerDpsStrategy();
            }
        }

        return messages;
    }

    if (!strcmp(cmd, "lookup"))
    {
        messages.push_back(LookupBots(master));
        return messages;
    }

    if (!strcmp(cmd, "addclass"))
    {
        if (sPlayerbotAIConfig.AddClassCommand == 0 && !master->CanBeGameMaster())
        {
            messages.push_back("You do not have permission to create bot by addclass command");
            return messages;
        }
        if (!charname)
        {
            messages.push_back(
                "addclass: invalid CLASSNAME(warrior/paladin/hunter/rogue/priest/shaman/mage/warlock/druid/dk)");
            return messages;
        }
        uint8 claz;
        if (!strcmp(charname, "warrior"))
        {
            claz = 1;
        }
        else if (!strcmp(charname, "paladin"))
        {
            claz = 2;
        }
        else if (!strcmp(charname, "hunter"))
        {
            claz = 3;
        }
        else if (!strcmp(charname, "rogue"))
        {
            claz = 4;
        }
        else if (!strcmp(charname, "priest"))
        {
            claz = 5;
        }
        else if (!strcmp(charname, "shaman"))
        {
            claz = 7;
        }
        else if (!strcmp(charname, "mage"))
        {
            claz = 8;
        }
        else if (!strcmp(charname, "warlock"))
        {
            claz = 9;
        }
        else if (!strcmp(charname, "druid"))
        {
            claz = 11;
        }
        else if (!strcmp(charname, "dk"))
        {
            claz = 6;
        }
        else
        {
            messages.push_back("Error: Invalid Class. Try again.");
            return messages;
        }
        //  Added for gender choice : Parsing gender
        int8 gender = -1;  // -1 = gender will be random
        if (genderArg)
        {
            std::string g = genderArg;
            std::transform(g.begin(), g.end(), g.begin(), ::tolower);

            if (g == "male" || g == "0")
            {
                gender = GENDER_MALE;  // 0
            }
            else if (g == "female" || g == "1")
            {
                gender = GENDER_FEMALE;  // 1
            }
            else
            {
                messages.push_back("Unknown gender : " + g + " (male/female/0/1)");
                return messages;
            }
        }  // end

        if (claz == 6 && master->GetLevel() < sWorld->getIntConfig(CONFIG_START_HEROIC_PLAYER_LEVEL))
        {
            messages.push_back("Your level is too low to summon Deathknight");
            return messages;
        }
        uint8 teamId = master->GetTeamId(true);
        std::unordered_set<ObjectGuid> const& guidCache =
            sRandomPlayerbotMgr.addclassCache[RandomPlayerbotMgr::GetTeamClassIdx(teamId == TEAM_ALLIANCE, claz)];
        auto const pickFirstEligible = [&](auto const& pool) -> ObjectGuid
        {
            for (ObjectGuid const& guid : pool)
            {
                // If the user requested a specific gender, skip any character that doesn't match.
                if (gender != -1 && GetOfflinePlayerGender(guid) != gender)
                {
                    continue;
                }
                if (botLoading.find(guid) != botLoading.end())
                {
                    continue;
                }
                if (ObjectAccessor::FindConnectedPlayer(guid))
                {
                    continue;
                }
                uint32 guildId = sCharacterCache->GetCharacterGuildIdByGuid(guid);
                if (guildId && PlayerbotGuildMgr::instance().IsRealGuild(guildId))
                {
                    continue;
                }
                return guid;
            }
            return ObjectGuid::Empty;
        };

        // The cache is an unordered_set: its iteration order does not change between calls, so the first
        // eligible character is always the same one. Walk a shuffled copy when a random one is wanted,
        // and the cache itself otherwise, so the default path copies nothing.
        ObjectGuid picked = ObjectGuid::Empty;
        if (sPlayerbotAIConfig.AddClassRandomCharacter)
        {
            std::vector<ObjectGuid> candidates(guidCache.begin(), guidCache.end());
            Acore::Containers::RandomShuffle(candidates);
            picked = pickFirstEligible(candidates);
        }
        else
        {
            picked = pickFirstEligible(guidCache);
        }

        if (picked.IsEmpty())
        {
            messages.push_back("Add class failed, no available characters!");
            return messages;
        }

        AddPlayerBot(picked, master->GetSession()->GetAccountId());
        messages.push_back("Add class " + std::string(charname));
        return messages;
    }

    std::string charnameStr;

    if (!charname)
    {
        std::string name;
        bool isPlayer = sCharacterCache->GetCharacterNameByGuid(master->GetTarget(), name);
        // Player* tPlayer = ObjectAccessor::FindConnectedPlayer(master->GetTarget());
        if (isPlayer)
        {
            charnameStr = name;
        }
        else
        {
            messages.push_back("This needs a name, or select the bot. All commands: .playerbots bot");
            return messages;
        }
    }
    else
    {
        charnameStr = charname;
    }

    std::string const cmdStr = cmd;

    std::unordered_set<std::string> bots;
    if (charnameStr == "*" && master)
    {
        Group* group = master->GetGroup();
        if (!group)
        {
            messages.push_back("you must be in group");
            return messages;
        }

        Group::MemberSlotList slots = group->GetMemberSlots();
        for (Group::member_citerator i = slots.begin(); i != slots.end(); i++)
        {
            ObjectGuid member = i->guid;

            if (member == master->GetGUID())
            {
                continue;
            }

            std::string bot;
            if (sCharacterCache->GetCharacterNameByGuid(member, bot))
            {
                bots.insert(bot);
            }
        }
    }
    else if (charnameStr == "!" && master && master->GetSession()->GetSecurity() > SEC_GAMEMASTER)
    {
        for (PlayerBotMap::const_iterator i = GetPlayerBotsBegin(); i != GetPlayerBotsEnd(); ++i)
        {
            if (Player* bot = i->second)
            {
                if (bot->IsInWorld())
                {
                    bots.insert(bot->GetName());
                }
            }
        }
    }
    else
    {
        bool const isForAccount = !strcmp(cmd, "addaccount");
        for (std::string const& name : split(charnameStr, ','))
        {
            std::string bot = name;
            if (isForAccount)
            {
                // The name of an account, or of one of its characters.
                uint32 accountId = GetAccountId(name);
                if (!accountId && normalizePlayerName(bot))
                {
                    accountId =
                        sCharacterCache->GetCharacterAccountIdByGuid(sCharacterCache->GetCharacterGuidByName(bot));
                }

                if (!accountId)
                {
                    messages.push_back("Neither account nor character '" + name + "' found");
                    continue;
                }

                // Before it tells their names.
                uint32 const ownAccountId = master ? master->GetSession()->GetAccountId() : 0;
                if (master && accountId != ownAccountId && !master->CanBeGameMaster() &&
                    !(sPlayerbotAIConfig.AllowTrustedAccountBots && IsAccountLinked(accountId, ownAccountId)))
                {
                    messages.push_back("you can only add bots from your own account or linked accounts");
                    continue;
                }

                if (QueryResult result =
                        CharacterDatabase.Query("SELECT name FROM characters WHERE account = {}", accountId))
                {
                    do
                    {
                        bots.insert((*result)[0].Get<std::string>());
                    } while (result->NextRow());
                }
            }
            else if (normalizePlayerName(bot) && sCharacterCache->GetCharacterGuidByName(bot))
            {
                bots.insert(bot);
            }
            else
            {
                messages.push_back("Character '" + name + "' not found");
            }
        }
    }

    for (auto i = bots.begin(); i != bots.end(); ++i)
    {
        std::string const bot = *i;

        std::ostringstream out;
        out << cmdStr << ": " << bot << " - ";

        ObjectGuid member = sCharacterCache->GetCharacterGuidByName(bot);
        if (!member)
        {
            out << "character not found";
        }
        // "always" is also for the character that the player plays now.
        else if (master && (member != master->GetGUID() || cmdStr == "always"))
        {
            out << ProcessBotCommand(cmdStr, member, master->GetGUID(), master->CanBeGameMaster(),
                                     master->GetSession()->GetAccountId(), master->GetGuildId());
        }
        else if (!master)
        {
            out << ProcessBotCommand(cmdStr, member, ObjectGuid::Empty, true, -1, -1);
        }

        messages.push_back(out.str());
    }

    return messages;
}

std::string const PlayerbotHolder::ListBots(Player* master)
{
    std::set<std::string> bots;
    std::map<uint8, std::string> classNames;

    classNames[CLASS_DEATH_KNIGHT] = "Death Knight";
    classNames[CLASS_DRUID] = "Druid";
    classNames[CLASS_HUNTER] = "Hunter";
    classNames[CLASS_MAGE] = "Mage";
    classNames[CLASS_PALADIN] = "Paladin";
    classNames[CLASS_PRIEST] = "Priest";
    classNames[CLASS_ROGUE] = "Rogue";
    classNames[CLASS_SHAMAN] = "Shaman";
    classNames[CLASS_WARLOCK] = "Warlock";
    classNames[CLASS_WARRIOR] = "Warrior";
    classNames[CLASS_DEATH_KNIGHT] = "DeathKnight";

    std::map<std::string, std::string> online;
    std::vector<std::string> names;
    std::map<std::string, std::string> classes;

    for (PlayerBotMap::const_iterator it = GetPlayerBotsBegin(); it != GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        std::string const name = bot->GetName();
        bots.insert(name);

        names.push_back(name);
        online[name] = "+";
        classes[name] = classNames[bot->getClass()];
    }

    if (master)
    {
        QueryResult results = CharacterDatabase.Query("SELECT class, name FROM characters WHERE account = {}",
                                                      master->GetSession()->GetAccountId());
        if (results)
        {
            do
            {
                Field* fields = results->Fetch();
                uint8 cls = fields[0].Get<uint8>();
                std::string const name = fields[1].Get<std::string>();
                if (bots.find(name) == bots.end() && name != master->GetSession()->GetPlayerName())
                {
                    names.push_back(name);
                    online[name] = "-";
                    classes[name] = classNames[cls];
                }
            } while (results->NextRow());
        }
    }

    std::sort(names.begin(), names.end());

    if (Group* group = master->GetGroup())
    {
        Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
        for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
        {
            Player* member = ObjectAccessor::FindPlayer(itr->guid);
            if (member && sRandomPlayerbotMgr.IsRandomBot(member))
            {
                std::string const name = member->GetName();

                names.push_back(name);
                online[name] = "+";
                classes[name] = classNames[member->getClass()];
            }
        }
    }

    std::ostringstream out;
    bool first = true;
    out << "Bot roster: ";
    for (std::vector<std::string>::iterator i = names.begin(); i != names.end(); ++i)
    {
        if (first)
        {
            first = false;
        }
        else
        {
            out << ", ";
        }

        std::string const name = *i;
        out << online[name] << name << " " << classes[name];
    }

    return out.str();
}

std::string const PlayerbotHolder::LookupBots(Player*)
{
    std::list<std::string> messages;
    messages.push_back("Classes Available:");
    messages.push_back("|TInterface\\icons\\INV_Sword_27.png:25:25:0:-1|t Warrior");
    messages.push_back("|TInterface\\icons\\INV_Hammer_01.png:25:25:0:-1|t Paladin");
    messages.push_back("|TInterface\\icons\\INV_Weapon_Bow_07.png:25:25:0:-1|t Hunter");
    messages.push_back("|TInterface\\icons\\INV_ThrowingKnife_04.png:25:25:0:-1|t Rogue");
    messages.push_back("|TInterface\\icons\\INV_Staff_30.png:25:25:0:-1|t Priest");
    messages.push_back("|TInterface\\icons\\inv_jewelry_talisman_04.png:25:25:0:-1|t Shaman");
    messages.push_back("|TInterface\\icons\\INV_staff_30.png:25:25:0:-1|t Mage");
    messages.push_back("|TInterface\\icons\\INV_staff_30.png:25:25:0:-1|t Warlock");
    messages.push_back("|TInterface\\icons\\Ability_Druid_Maul.png:25:25:0:-1|t Druid");
    messages.push_back("DK");
    messages.push_back("(Usage: .playerbots bot addclass CLASS)");
    std::string ret_msg;
    for (std::string msg : messages)
    {
        ret_msg += msg + "\n";
    }
    return ret_msg;
}
