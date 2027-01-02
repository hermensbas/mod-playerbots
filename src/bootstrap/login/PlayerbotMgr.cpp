/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotMgr.h"
#include "AccountMgr.h"
#include "BotMovementFlags.h"
#include "BroadcastHelper.h"
#include "ChannelMgr.h"
#include "CharacterCache.h"
#include "Common.h"
#include "Config.h"
#include "Containers.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Define.h"
#include "Group.h"
#include "GroupMgr.h"
#include "GuildMgr.h"
#include "LFGMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "PlayerbotGuildMgr.h"
#include "PlayerbotRepository.h"
#include "PlayerbotSecurity.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PlayerbotsDatabase.h"
#include "PlayerMovementMgr.h"
#include "RandomPlayerbotMgr.h"
#include "SharedDefines.h"
#include "UseItemAction.h"
#include "UseMeetingStoneAction.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include "World.h"
#include "WorldThread.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <exception>
#include <iomanip>
#include <memory>
#include <openssl/sha.h>
#include <shared_mutex>
#include <string>
#include <vector>
#include <unordered_set>

namespace
{
constexpr uint32 DEATH_KNIGHT_START_MAP = 609;
}  // namespace

std::unordered_map<ObjectGuid, PendingBotLogin> PlayerbotHolder::botLoading;

PlayerbotHolder::PlayerbotHolder() {}
/// The data of a character that logs in as a bot, and the account of its player.
class PlayerbotLoginQueryHolder : public LoginQueryHolder
{
private:
    uint32 masterAccountId;

public:
    /// `masterAccount`: the account of the player who wants the bot, 0 = nobody.
    PlayerbotLoginQueryHolder(uint32 masterAccount, uint32 accountId, ObjectGuid guid)
        : LoginQueryHolder(accountId, guid), masterAccountId(masterAccount)
    {
    }

    /// The account of the player who wants the bot, 0 = nobody.
    uint32 GetMasterAccountId() const { return masterAccountId; }
};

/// The core lets nobody of the other side into a group, and such a bot takes no order.
static bool IsOfOtherSide(Player* player, ObjectGuid character)
{
    TeamId const team = TeamId(sCharacterCache->GetCharacterTeamByGuid(character));
    return team != player->GetTeamId(true) && !player->CanBeGameMaster() &&
           !sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP);
}

void PlayerbotHolder::AddPlayerBot(ObjectGuid playerGuid, uint32 masterAccountId)
{
    if (botLoading.find(playerGuid) != botLoading.end())
    {
        return;
    }

    // The character is there already, as a bot or with its player. In a teleport to another map it is not in the world.
    if (ObjectAccessor::FindConnectedPlayer(playerGuid))
    {
        return;
    }

    uint32 accountId = sCharacterCache->GetCharacterAccountIdByGuid(playerGuid);
    if (!accountId)
    {
        return;
    }

    // A player logs in with it now. That took it away from the bot, and the data still comes from the database.
    if (WorldSession* session = sWorldSessionMgr->FindSession(accountId); session && session->PlayerLoading())
    {
        return;
    }

    WorldSession* masterSession = masterAccountId ? sWorldSessionMgr->FindSession(masterAccountId) : nullptr;
    Player* masterPlayer = masterSession ? masterSession->GetPlayer() : nullptr;

    bool isRndbot = !masterAccountId;
    bool sameAccount = sPlayerbotAIConfig.AllowAccountBots && accountId == masterAccountId;
    Guild* guild = masterPlayer ? sGuildMgr->GetGuildById(masterPlayer->GetGuildId()) : nullptr;
    bool sameGuild = sPlayerbotAIConfig.AllowGuildBots && guild && guild->GetMember(playerGuid);
    bool addClassBot = sRandomPlayerbotMgr.IsAddclassBot(playerGuid.GetCounter());
    bool linkedAccount =
        !isRndbot && sPlayerbotAIConfig.AllowTrustedAccountBots && IsAccountLinked(accountId, masterAccountId);

    bool allowed = true;
    std::ostringstream out;
    std::string botName;
    sCharacterCache->GetCharacterNameByGuid(playerGuid, botName);
    if (!isRndbot && !sameAccount && !sameGuild && !addClassBot && !linkedAccount)
    {
        allowed = false;
        out << "Failure: You are not allowed to control bot " << botName.c_str();
    }
    if (masterAccountId && masterPlayer)
    {
        PlayerbotMgr* mgr = GET_PLAYERBOT_MGR(masterPlayer);
        if (!mgr)
        {
            LOG_DEBUG("playerbots", "PlayerbotMgr not found for master player with GUID: {}",
                      masterPlayer->GetGUID().GetRawValue());
            return;
        }
        if (IsOfOtherSide(masterPlayer, playerGuid))
        {
            allowed = false;
            out << "Failure: " << botName << " belongs to the other side";
        }
        uint32 const loadingForMaster = std::ranges::count_if(
            botLoading, [masterAccountId](auto const& bot) { return bot.second.masterAccountId == masterAccountId; });
        uint32 count = mgr->GetPlayerbotsCount() + loadingForMaster;
        if (count >= uint32(PlayerbotAIConfig::Instance().MaxAddedBots))
        {
            allowed = false;
            out << "Failure: You have added too many bots (more than " << sPlayerbotAIConfig.MaxAddedBots << ")";
        }
    }
    if (!allowed)
    {
        if (masterSession)
        {
            ChatHandler ch(masterSession);
            ch.SendSysMessage(out.str());
        }
        return;
    }
    std::shared_ptr<PlayerbotLoginQueryHolder> holder =
        std::make_shared<PlayerbotLoginQueryHolder>(masterAccountId, accountId, playerGuid);
    if (!holder->Initialize())
    {
        return;
    }

    WorldSession* botSession =
        new WorldSession(accountId, "", 0x0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, time_t(0),
                         sWorld->GetDefaultDbcLocale(), 0, false, false, 0);

    botLoading.emplace(playerGuid, PendingBotLogin{masterAccountId, botSession, false});

    botSession->AddQueryHolderCallback(CharacterDatabase.DelayQueryHolder(holder))
        .AfterComplete(
            [botSession](SQLQueryHolderBase const& queryHolder)
            {
                PlayerbotLoginQueryHolder const& holder = static_cast<PlayerbotLoginQueryHolder const&>(queryHolder);
                uint32 masterAccountId = holder.GetMasterAccountId();

                if (!masterAccountId)
                {
                    RandomPlayerbotMgr::instance().HandlePlayerBotLoginCallback(holder, botSession);
                    return;
                }

                // The player can be gone by now. Then nobody needs the bot.
                WorldSession* masterSession = sWorldSessionMgr->FindSession(masterAccountId);
                Player* master = masterSession ? masterSession->GetPlayer() : nullptr;
                if (PlayerbotHolder* mgr = master ? PlayerbotsMgr::instance().GetPlayerbotMgr(master) : nullptr)
                {
                    mgr->HandlePlayerBotLoginCallback(holder, botSession);
                }
                else
                {
                    AbandonPendingLogin(holder.GetGuid());
                }
            });
}

void PlayerbotHolder::AbandonPendingLogin(ObjectGuid guid)
{
    auto itr = botLoading.find(guid);
    if (itr != botLoading.end())
    {
        itr->second.failed = true;
    }
}

void PlayerbotHolder::UpdatePendingLogins()
{
    if (botLoading.empty())
    {
        return;
    }

    // Callbacks erase or flag their own entry, so iterate over a snapshot of the keys
    std::vector<ObjectGuid> guids;
    guids.reserve(botLoading.size());
    for (auto const& [guid, pending] : botLoading)
    {
        guids.push_back(guid);
    }

    for (ObjectGuid const& guid : guids)
    {
        auto itr = botLoading.find(guid);
        if (itr == botLoading.end())
        {
            continue;
        }

        WorldSession* session = itr->second.session;
        if (!itr->second.failed)
        {
            session->ProcessQueryCallbacks();  // may complete the login (entry erased) or flag it failed
        }

        itr = botLoading.find(guid);
        if (itr == botLoading.end() || !itr->second.failed)
        {
            continue;
        }

        if (!itr->second.masterAccountId)
        {
            sRandomPlayerbotMgr.OnPlayerLoginError(guid.GetCounter());
        }

        // Safe here: the processor has returned, nothing of the session is on the stack
        session->LogoutPlayer(true);
        delete session;
        botLoading.erase(itr);
    }
}

void PlayerbotHolder::MakeWayForPlayer(ObjectGuid guid)
{
    // The bot is still loading.
    AbandonPendingLogin(guid);

    // Also when it is not in the world, because it is in a teleport.
    Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
    PlayerbotAI* botAI = bot ? GET_PLAYERBOT_AI(bot) : nullptr;
    if (!botAI || IsSelfBot(bot))
    {
        return;
    }

    // A random bot can have a player as its master too.
    PlayerbotHolder* holder = &sRandomPlayerbotMgr;
    if (!holder->GetPlayerBot(guid) && botAI->GetMaster())
    {
        holder = GET_PLAYERBOT_MGR(botAI->GetMaster());
    }

    if (holder)
    {
        holder->LogoutPlayerBot(guid);
    }
}

void PlayerbotHolder::ClearPendingLogins()
{
    for (auto const& [guid, pending] : botLoading)
    {
        pending.session->LogoutPlayer(true);
        delete pending.session;
    }
    botLoading.clear();
}

bool PlayerbotHolder::IsAccountLinked(uint32 accountId, uint32 linkedAccountId)
{
    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_ACCOUNT_LINK);
    stmt->SetData(0, accountId);
    stmt->SetData(1, linkedAccountId);
    return PlayerbotsDatabase.Query(stmt) != nullptr;
}

void PlayerbotHolder::HandlePlayerBotLoginCallback(PlayerbotLoginQueryHolder const& holder, WorldSession* botSession)
{
    uint32 botAccountId = holder.GetAccountId();

    // Its player can have been faster.
    if (ObjectAccessor::FindConnectedPlayer(holder.GetGuid()))
    {
        AbandonPendingLogin(holder.GetGuid());
        return;
    }

    botSession->HandlePlayerLoginFromDB(holder);  // will delete lqh

    Player* bot = botSession->GetPlayer();
    if (!bot)
    {
        // Debug log
        LOG_DEBUG("mod-playerbots", "Bot player could not be loaded for account ID: {}", botAccountId);
        // This runs inside botSession's own callback processor, so the teardown is deferred to UpdatePendingLogins()
        AbandonPendingLogin(holder.GetGuid());
        return;
    }

    uint32 masterAccountId = holder.GetMasterAccountId();
    WorldSession* masterSession = masterAccountId ? sWorldSessionMgr->FindSession(masterAccountId) : nullptr;

    // Check if masterSession->GetPlayer() is valid
    Player* masterPlayer = masterSession ? masterSession->GetPlayer() : nullptr;
    if (masterSession && !masterPlayer)
    {
        LOG_DEBUG("mod-playerbots", "Master session found but no player is associated for master account ID: {}",
                  masterAccountId);
    }

    sRandomPlayerbotMgr.OnPlayerLogin(bot);

    // Not at once: the session of the bot is still busy with the callback that we are in.
    WorldThread::Add([guid = bot->GetGUID(), masterAccountId]() { FinishBotLogin(guid, masterAccountId); });

    PlayerbotHolder::botLoading.erase(holder.GetGuid());
}

void PlayerbotHolder::FinishBotLogin(ObjectGuid guid, uint32 masterAccountId)
{
    Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
    if (!bot)
    {
        return;
    }

    if (!masterAccountId)
    {
        sRandomPlayerbotMgr.OnBotLogin(bot);
        return;
    }

    WorldSession* masterSession = sWorldSessionMgr->FindSession(masterAccountId);
    Player* master = masterSession ? masterSession->GetPlayer() : nullptr;
    if (PlayerbotMgr* mgr = master ? GET_PLAYERBOT_MGR(master) : nullptr)
    {
        mgr->OnBotLogin(bot);
    }
}

void PlayerbotHolder::UpdateSessions()
{
    for (PlayerBotMap::const_iterator itr = GetPlayerBotsBegin(); itr != GetPlayerBotsEnd(); ++itr)
    {
        Player* const bot = itr->second;
        // Nothing else drives a headless session's async query, transaction and holder callbacks
        bot->GetSession()->ProcessQueryCallbacks();
        if (bot->GetMovementMgr().IsBeingTeleported())
        {
            PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
            if (botAI)
            {
                botAI->HandleTeleportAck();
            }
        }
        else if (bot->IsInWorld())
        {
            HandleBotPackets(bot->GetSession());
        }
    }
}

void PlayerbotHolder::HandleBotPackets(WorldSession* session)
{
    // A packet can take the bot out of the world, for example into a battleground. The next ones wait until it is back.
    while (session->GetPlayer()->IsInWorld())
    {
        std::unique_ptr<WorldPacket> const packet = session->NextQueuedPacket();
        if (!packet)
        {
            break;
        }

        OpcodeClient opcode = static_cast<OpcodeClient>(packet->GetOpcode());
        ClientOpcodeHandler const* opHandle = opcodeTable[opcode];
        if (!opHandle)
        {
            LOG_ERROR("playerbots", "Unhandled opcode {} queued for bot session {}. Packet dropped.",
                      static_cast<uint32>(opcode), session->GetAccountId());
            continue;
        }

        // As the core does for the packets of players.
        try
        {
            opHandle->Call(session, *packet);
        }
        catch (std::exception const& error)
        {
            LOG_ERROR("playerbots", "Bot session {} sent a faulty {}: {}", session->GetAccountId(), opHandle->Name,
                      error.what());
        }
    }
}

void PlayerbotHolder::LogoutAllBots()
{
    /*
    while (true)
    {
        PlayerBotMap::const_iterator itr = GetPlayerBotsBegin();
        if (itr == GetPlayerBotsEnd())
            break;

        Player* bot= itr->second;
        if (!IsSelfBot(bot))
            LogoutPlayerBot(bot->GetGUID());
    }
    */

    PlayerBotMap bots = playerBots;
    for (auto& itr : bots)
    {
        Player* bot = itr.second;
        if (!bot)
        {
            continue;
        }

        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (!botAI || IsSelfBot(bot))
        {
            continue;
        }

        LogoutPlayerBot(bot->GetGUID());
    }
}

void PlayerbotHolder::LogoutPlayerBot(ObjectGuid guid)
{
    if (Player* bot = GetPlayerBot(guid))
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (!botAI)
        {
            return;
        }

        // Its strategies, for the next time in the group.
        if (bot->GetGroup() && !bot->InBattleground() && !bot->InBattlegroundQueue() &&
            IsRealPlayer(botAI->GetMaster()))
        {
            PlayerbotRepository::instance().Save(botAI);
        }

        LOG_DEBUG("playerbots", "Bot {} logging out", bot->GetName().c_str());

        // Remove taxi cheat flag on alts.
        if (!sRandomPlayerbotMgr.IsRandomBot(bot) && bot->isTaxiCheater())
        {
            bot->SetTaxiCheater(false);
        }

        bot->SaveToDB(false, false);

        WorldSession* botWorldSessionPtr = bot->GetSession();
        [[maybe_unused]] WorldSession* masterWorldSessionPtr =
            nullptr;  // Remove [[maybe_unused]] tag if timed logout implemented.

        if (botWorldSessionPtr->IsLoggingOut())
        {
            return;
        }

        Player* master = botAI->GetMaster();
        if (master)
        {
            masterWorldSessionPtr = master->GetSession();
        }

        // TODO: Review whether or not to implement timed logout.
        // Unused block. Useful only for timed logout.
        /*
                // check for instant logout
                bool logout = botWorldSessionPtr->ShouldLogOut(time(nullptr));

                if (masterWorldSessionPtr && masterWorldSessionPtr->ShouldLogOut(time(nullptr)))
                    logout = true;

                if (masterWorldSessionPtr && !masterWorldSessionPtr->GetPlayer())
                    logout = true;

                if (bot->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_RESTING) || bot->HasUnitState(UNIT_STATE_IN_FLIGHT) ||
                    botWorldSessionPtr->GetSecurity() >= (AccountTypes)sWorld->getIntConfig(CONFIG_INSTANT_LOGOUT))
                    logout = true;

                if (master &&
                    (master->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_RESTING) || master->HasUnitState(UNIT_STATE_IN_FLIGHT)
           || (masterWorldSessionPtr && masterWorldSessionPtr->GetSecurity() >=
           (AccountTypes)sWorld->getIntConfig(CONFIG_INSTANT_LOGOUT)))) logout = true;
        */
        // Instant logout (the only option right now)
        {
            std::string message = PlayerbotTextMgr::instance().GetBotTextOrDefault("goodbye", "Goodbye!", {});
            botAI->TellMaster(message);
            RemoveFromPlayerbotsMap(bot);
            botWorldSessionPtr->LogoutPlayer(true);  // this will delete the bot Player object and PlayerbotAI object
            delete botWorldSessionPtr;               // finally delete the bot's WorldSession
        }
    }
}

void PlayerbotHolder::DisablePlayerBot(ObjectGuid guid)
{
    if (Player* bot = GetPlayerBot(guid))
    {
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (!botAI)
        {
            return;
        }
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("goodbye", "Goodbye!", {}));

        // A bot in transfer can be without a map, and resetting its movement needs one.
        if (bot->IsInWorld() && !bot->GetMovementMgr().IsBeingTeleported())
        {
            bot->StopMoving();
            bot->GetMotionMaster()->Clear();
        }

        Group* group = bot->GetGroup();
        if (group && !bot->InBattleground() && !bot->InBattlegroundQueue() && IsRealPlayer(botAI->GetMaster()))
        {
            PlayerbotRepository::instance().Save(botAI);
        }

        LOG_DEBUG("playerbots", "Bot {} logged out", bot->GetName().c_str());

        bot->SaveToDB(false, false);

        RemoveFromPlayerbotsMap(bot);

        PlayerbotsMgr::instance().RemovePlayerbotAI(bot);
    }
}

void PlayerbotHolder::RemoveFromPlayerbotsMap(Player* bot)
{
    auto const itr = playerBots.find(bot->GetGUID());
    if (itr != playerBots.end() && itr->second == bot)
    {
        playerBots.erase(itr);
    }
}

Player* PlayerbotHolder::GetPlayerBot(ObjectGuid playerGuid) const
{
    PlayerBotMap::const_iterator it = playerBots.find(playerGuid);
    return (it == playerBots.end()) ? 0 : it->second;
}

Player* PlayerbotHolder::GetPlayerBot(ObjectGuid::LowType lowGuid) const
{
    ObjectGuid playerGuid = ObjectGuid::Create<HighGuid::Player>(lowGuid);
    PlayerBotMap::const_iterator it = playerBots.find(playerGuid);
    return (it == playerBots.end()) ? 0 : it->second;
}

void PlayerbotHolder::OnBotLogin(Player* const bot)
{
    // Prevent duplicate login
    if (playerBots.find(bot->GetGUID()) != playerBots.end())
    {
        return;
    }

    PlayerbotsMgr::instance().AddPlayerbotData(bot, true);
    playerBots[bot->GetGUID()] = bot;

    OnBotLoginInternal(bot);

    // Many death knights of the random accounts have points left (see OnPlayerCalculateTalentsPoints).
    if (bot->GetFreeTalentPoints() && sPlayerbotAIConfig.AutoPickTalents &&
        sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId()))
    {
        PlayerbotFactory factory(bot, bot->GetLevel());
        factory.InitTalentsTree(true, true, true);
    }

    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        // Log a warning here to indicate that the botAI is null
        LOG_DEBUG("mod-playerbots", "PlayerbotAI is null for bot with GUID: {}", bot->GetGUID().GetRawValue());
        return;
    }

    BotMovementFlags::PutOnGround(bot);

    Player* master = botAI->GetMaster();

    Group* group = bot->GetGroup();
    if (group)
    {
        bool groupValid = false;
        Group::MemberSlotList const& slots = group->GetMemberSlots();
        for (Group::MemberSlotList::const_iterator i = slots.begin(); i != slots.end(); ++i)
        {
            ObjectGuid member = i->guid;
            if (master)
            {
                if (master->GetGUID() == member)
                {
                    groupValid = true;
                    break;
                }
            }

            // As in cmangos a random bot stays in the group of a player who is away, for example after a restart of the
            // server. For altbots there is a setting.
            if (sPlayerbotAIConfig.KeepAltsInGroup || sRandomPlayerbotMgr.IsFreeAlt(bot) ||
                sRandomPlayerbotMgr.IsRandomBot(bot))
            {
                uint32 account = sCharacterCache->GetCharacterAccountIdByGuid(member);
                if (!sPlayerbotAIConfig.IsInRandomAccountList(account))
                {
                    groupValid = true;
                    break;
                }
            }
        }

        if (!groupValid)
        {
            botAI->LeaveOrDisbandGroup();
        }
    }

    group = bot->GetGroup();
    bool const isRandomBot = sRandomPlayerbotMgr.IsRandomBot(bot);
    // When the player came online before the bot. The other way around it is RandomPlayerbotMgr::OnPlayerLogin.
    if (group && isRandomBot && !master)
    {
        master = botAI->FindNewMaster();
        botAI->SetMaster(master);
    }

    if (group)
    {
        botAI->ResetStrategies();
    }
    else
    {
        botAI->ResetStrategies(!sRandomPlayerbotMgr.IsRandomBot(bot));
    }
    // What its player changed. For a random bot that counts in the group of this player: it gets it back when the
    // player is there (RandomPlayerbotMgr::OnPlayerLogin), and forgets it without the group.
    if (isRandomBot && !group)
    {
        PlayerbotRepository::instance().DeleteOrders(botAI);
    }
    else if (!sRandomPlayerbotMgr.IsFreeAlt(bot) && (!isRandomBot || botAI->HasGameClientMaster()))
    {
        PlayerbotRepository::instance().Load(botAI);
    }

    // The loaded strategies were saved at the bot's last strategy change and can include another
    // instance's strategy, so apply the current map's again.
    if (sPlayerbotAIConfig.ApplyInstanceStrategies)
    {
        botAI->ApplyInstanceStrategies(bot->GetMapId());
    }

    if (master && !master->HasUnitState(UNIT_STATE_IN_FLIGHT))
    {
        bot->GetMotionMaster()->MovementExpired();
        bot->CleanupAfterTaxiFlight();
    }

    // check activity
    botAI->AllowActivity(ALL_ACTIVITY, true);

    // set delay on login
    botAI->SetNextCheckDelay(urand(2000, 4000));

    botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault("hello", "Hello!", {}), PLAYERBOT_SECURITY_TALK);

    if (master && !group)
    {
        AddToGroupOf(master, bot);
    }

    // if (master)
    // {
    //     // bot->TeleportTo(master);
    // }
    uint32 accountId = bot->GetSession()->GetAccountId();
    bool isRandomAccount = sPlayerbotAIConfig.IsInRandomAccountList(accountId);

    if (isRandomAccount && sPlayerbotAIConfig.RandomBotFixedLevel)
    {
        bot->SetPlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    }
    else if (isRandomAccount && !sPlayerbotAIConfig.RandomBotFixedLevel)
    {
        bot->RemovePlayerFlag(PLAYER_FLAGS_NO_XP_GAIN);
    }

    // As in cmangos. A random bot never had one, so the hearthstone could not free it or shorten a trip. A death
    // knight in its start zone has the Scourgestone.
    bool const startsAsDeathKnight = bot->getClass() == CLASS_DEATH_KNIGHT && bot->GetMapId() == DEATH_KNIGHT_START_MAP;
    if (!bot->HasItemCount(ITEM_HEARTHSTONE) && !bot->HasItemCount(ITEM_SCOURGESTONE))
    {
        // In any bag. cmangos uses StoreNewItemInBestSlots, which looks only in the backpack, and that is often full.
        uint32 const stone = startsAsDeathKnight ? ITEM_SCOURGESTONE : ITEM_HEARTHSTONE;
        ItemPosCountVec dest;
        if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, stone, 1) == EQUIP_ERR_OK)
        {
            bot->StoreNewItem(dest, stone, true);
        }
    }

    bot->SaveToDB(false, false);
    bool addClassBot = sRandomPlayerbotMgr.IsAddClassAccount(accountId);
    if (addClassBot && master && abs((int)master->GetLevel() - (int)bot->GetLevel()) > 3)
    {
        // PlayerbotFactory factory(bot, master->GetLevel());
        // factory.Randomize(false);
        uint32 mixedGearScore =
            PlayerbotAI::GetMixedGearScore(master, true, false, 12) * sPlayerbotAIConfig.AutoInitEquipLevelLimitRatio;
        // work around: distinguish from 0 if no gear
        if (mixedGearScore == 0)
        {
            mixedGearScore = 1;
        }
        PlayerbotFactory factory(bot, master->GetLevel(), ITEM_QUALITY_LEGENDARY, mixedGearScore);
        factory.Randomize(false);
    }
    else if (addClassBot)
    {
        // Older ones have no professions that fit them.
        PlayerbotFactory factory(bot, bot->GetLevel());
        if (factory.InitTradeSkills())
        {
            factory.InitInventorySkill();
            factory.InitAvailableSpells();
        }
    }

    // bots join World chat if not solo oriented
    if (bot->GetLevel() >= 10 && sRandomPlayerbotMgr.IsRandomBot(bot) && GET_PLAYERBOT_AI(bot) &&
        GET_PLAYERBOT_AI(bot)->GetGrouperType() != GrouperType::SOLO)
    {
        // TODO make action/config
        // Make the bot join the world channel for chat
        WorldPacket pkt(CMSG_JOIN_CHANNEL);
        pkt << uint32(0) << uint8(0) << uint8(0);
        pkt << std::string("World");
        pkt << "";  // Pass
        bot->GetSession()->HandleJoinChannel(pkt);
    }

    // join standard channels
    uint8 locale = BroadcastHelper::GetLocale();
    AreaTableEntry const* current_zone = GET_PLAYERBOT_AI(bot)->GetCurrentZone();
    ChannelMgr* cMgr = ChannelMgr::forTeam(bot->GetTeamId());
    std::string current_zone_name = current_zone ? PlayerbotAI::GetLocalizedAreaName(current_zone) : "";

    if (current_zone && cMgr)
    {
        for (uint32 i = 0; i < sChatChannelsStore.GetNumRows(); ++i)
        {
            ChatChannelsEntry const* channel = sChatChannelsStore.LookupEntry(i);
            if (!channel)
            {
                continue;
            }

            Channel* new_channel = nullptr;
            switch (channel->ChannelID)
            {
                case ChatChannelId::GENERAL:
                case ChatChannelId::LOCAL_DEFENSE:
                {
                    char new_channel_name_buf[100];
                    snprintf(new_channel_name_buf, 100, channel->pattern[locale], current_zone_name.c_str());
                    new_channel = cMgr->GetJoinChannel(new_channel_name_buf, channel->ChannelID);
                    break;
                }
                case ChatChannelId::TRADE:
                case ChatChannelId::GUILD_RECRUITMENT:
                {
                    char new_channel_name_buf[100];
                    // 3459 is ID for a zone named "City" (only exists for the sake of using its name)
                    // Currently in magons TBC, if you switch zones, then you join "Trade - <zone>" and
                    // "GuildRecruitment - <zone>" which is a core bug, should be "Trade - City" and "GuildRecruitment -
                    // City" in both 1.12 and TBC but if you (actual player) logout in a city and log back in - you join
                    // "City" versions
                    constexpr uint32 AREA_ID_CITY = 3459;
                    std::string const cityName =
                        PlayerbotAI::GetLocalizedAreaName(sAreaTableStore.LookupEntry(AREA_ID_CITY));
                    snprintf(new_channel_name_buf, 100, channel->pattern[locale], cityName.c_str());
                    new_channel = cMgr->GetJoinChannel(new_channel_name_buf, channel->ChannelID);
                    break;
                }
                case ChatChannelId::LOOKING_FOR_GROUP:
                case ChatChannelId::WORLD_DEFENSE:
                {
                    new_channel = cMgr->GetJoinChannel(channel->pattern[locale], channel->ChannelID);
                    break;
                }
                default:
                    break;
            }

            if (new_channel)
            {
                new_channel->JoinChannel(bot, "");
            }
        }
    }
}

void PlayerbotHolder::AddToGroupOf(Player* master, Player* bot)
{
    Group* group = master->GetGroup();
    if (!group)
    {
        group = new Group;
        if (!group->Create(master))
        {
            delete group;
            return;
        }

        sGroupMgr->AddGroup(group);
    }

    // The bot is not in the battleground of the player.
    if (group->isBGGroup() || group->isBFGroup())
    {
        return;
    }

    // As in the core: in the group of somebody else only an assistant brings others in, and nobody else makes a raid.
    Player* leader = ObjectAccessor::FindConnectedPlayer(group->GetLeaderGUID());
    bool const isLedByBot = leader && GET_PLAYERBOT_AI(leader) && !IsSelfBot(leader);
    bool const isLeader = leader == master || isLedByBot;
    if (!isLeader && !group->IsAssistant(master->GetGUID()))
    {
        ChatHandler(master->GetSession())
            .PSendSysMessage("{} is here. Only the leader of your group can invite them", bot->GetName());
        return;
    }

    // A party takes 5 players, and only a raid more. A group of the dungeon finder stays what it is.
    if (!group->isRaidGroup() && group->GetMembersCount() >= MAXGROUPSIZE)
    {
        if (group->isLFGGroup() || !isLeader)
        {
            return;
        }

        group->ConvertToRaid();
    }

    if (!group->AddMember(bot))
    {
        LOG_ERROR("playerbots", "Bot {} could not join the group of {}", bot->GetName(), master->GetName());
        return;
    }

    if (sPlayerbotAIConfig.SummonWhenGroup && bot->GetDistance(master) > sPlayerbotAIConfig.SightDistance)
    {
        SummonAction(GET_PLAYERBOT_AI(bot), "group summon").Teleport(master, bot, true);
    }
}

uint32 PlayerbotHolder::GetAccountId(std::string const name)
{
    return AccountMgr::GetId(name);
}

uint32 PlayerbotHolder::GetAccountId(ObjectGuid guid)
{
    if (!guid.IsPlayer())
    {
        return 0;
    }

    // prevent DB access for online player
    if (Player* player = ObjectAccessor::FindConnectedPlayer(guid))
    {
        return player->GetSession()->GetAccountId();
    }

    ObjectGuid::LowType lowguid = guid.GetCounter();

    if (QueryResult result = CharacterDatabase.Query("SELECT account FROM characters WHERE guid = {}", lowguid))
    {
        uint32 acc = (*result)[0].Get<uint32>();
        return acc;
    }

    return 0;
}

PlayerbotMgr::PlayerbotMgr(Player* const master) : PlayerbotHolder(), master(master), lastErrorTell(0)
{
    UpdateRoles();
}

void PlayerbotMgr::UpdateAIInternal(uint32 elapsed, bool /*minimal*/)
{
    constexpr uint32 ROLES_INTERVAL = 1 * IN_MILLISECONDS;
    SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);
    CheckTellErrors(elapsed);
    if (GetMSTimeDiffToNow(rolesTime) >= ROLES_INTERVAL)
    {
        UpdateRoles();
        if (sPlayerbotAIConfig.SyncAltLevelToMaster)
        {
            SyncLevels();
        }
    }
}

// From cmangos: the own bots in the group of the player get one level after the other, until they have its level.
void PlayerbotMgr::SyncLevels()
{
    Group const* group = master->GetGroup();
    if (!group || !group->IsLeader(master->GetGUID()))
    {
        return;
    }

    for (auto const& [guid, bot] : playerBots)
    {
        PlayerbotAI* botAI = bot ? GET_PLAYERBOT_AI(bot) : nullptr;
        if (!botAI || IsSelfBot(bot) || !group->IsMember(guid) || sRandomPlayerbotMgr.IsRandomBot(bot))
        {
            continue;
        }

        botAI->RunInWorldThread(
            [masterLevel = master->GetLevel()](Player* bot)
            {
                if (bot->IsAlive() && !bot->IsInCombat() && bot->GetLevel() < masterLevel)
                {
                    bot->GiveLevel(bot->GetLevel() + 1);
                }
            });
    }
}

/// Does this player tank now, by its form, stance or aura?
static bool IsTankingNow(Player const* player)
{
    constexpr uint32 SPELL_RIGHTEOUS_FURY = 25780;
    ShapeshiftForm const form = player->GetShapeshiftForm();
    return form == FORM_BEAR || form == FORM_DIREBEAR || form == FORM_DEFENSIVESTANCE ||
           player->HasAura(SPELL_RIGHTEOUS_FURY);
}

void PlayerbotMgr::UpdateRoles()
{
    rolesTime = getMSTime();
    roles = PlayerbotAI::GetRolesByBuild(master);
    // From cmangos: a player who tanks is a tank, whatever the talents say. Not a healer that hides in bear form for a
    // moment, and not in raids: their scripts count the tanks.
    Map const* map = master->FindMap();
    if (!(roles & STRATEGY_TYPE_HEAL) && map && !map->IsRaid() && IsTankingNow(master))
    {
        roles = (roles & ~uint32(STRATEGY_TYPE_DPS)) | STRATEGY_TYPE_TANK;
    }
}

void PlayerbotMgr::HandleCommand(uint32 type, std::string const text)
{
    Player* master = GetMaster();
    if (!master)
    {
        return;
    }

    if (sPlayerbotAIConfig.HasSeveralCommands(text))
    {
        std::vector<std::string> commands;
        split(commands, text, sPlayerbotAIConfig.CommandSeparator.c_str());
        for (std::vector<std::string>::iterator i = commands.begin(); i != commands.end(); ++i)
        {
            HandleCommand(type, *i);
        }

        return;
    }

    // Not the random bots that follow the player: they hear it from RandomPlayerbotMgr, and would do it twice.
    for (PlayerBotMap::const_iterator it = GetPlayerBotsBegin(); it != GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
        if (botAI)
        {
            botAI->HandleCommand(type, text, master);
        }
    }
}

// Calls `function` for the AI of each bot of this player: the own bots, and the random bots that follow the player.
template <class Function>
void PlayerbotMgr::ForEachBotAI(Function function)
{
    for (auto const& [guid, bot] : playerBots)
    {
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot))
        {
            function(botAI);
        }
    }

    for (auto it = sRandomPlayerbotMgr.GetPlayerBotsBegin(); it != sRandomPlayerbotMgr.GetPlayerBotsEnd(); ++it)
    {
        if (PlayerbotAI* botAI = GET_PLAYERBOT_AI(it->second); botAI && botAI->GetMaster() == GetMaster())
        {
            function(botAI);
        }
    }
}

void PlayerbotMgr::HandleMasterIncomingPacket(WorldPacket const& packet)
{
    if (PlayerbotAI::MASTER_INCOMING_PACKETS.contains(packet.GetOpcode()))
    {
        ForEachBotAI([&packet](PlayerbotAI* botAI) { botAI->HandleMasterIncomingPacket(packet); });
    }

    // The bots go when the player really logs out (OnPlayerBeforeLogout). Not at the request: the core refuses it in a
    // fight, in a duel or in the air, and the player can still cancel it.
}

void PlayerbotMgr::HandleMasterOutgoingPacket(WorldPacket const& packet)
{
    if (PlayerbotAI::MASTER_OUTGOING_PACKETS.contains(packet.GetOpcode()))
    {
        ForEachBotAI([&packet](PlayerbotAI* botAI) { botAI->HandleMasterOutgoingPacket(packet); });
    }
}

void PlayerbotMgr::SaveToDB()
{
    for (PlayerBotMap::const_iterator it = GetPlayerBotsBegin(); it != GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        bot->SaveToDB(false, false);
    }

    for (PlayerBotMap::const_iterator it = sRandomPlayerbotMgr.GetPlayerBotsBegin();
         it != sRandomPlayerbotMgr.GetPlayerBotsEnd(); ++it)
    {
        Player* const bot = it->second;
        if (GET_PLAYERBOT_AI(bot) && GET_PLAYERBOT_AI(bot)->GetMaster() == GetMaster())
        {
            bot->SaveToDB(false, false);
        }
    }
}

void PlayerbotMgr::OnBotLoginInternal(Player* const bot)
{
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    if (!botAI)
    {
        return;
    }
    botAI->SetMaster(master);
    botAI->ResetStrategies();

    LOG_INFO("playerbots", "Bot {} logged in", bot->GetName().c_str());
}

void PlayerbotMgr::OnPlayerLogin(Player* player)
{
    if (!player)
    {
        return;
    }

    WorldSession* session = player->GetSession();
    if (!session)
    {
        LOG_WARN("playerbots", "Unable to register locale priority for player {} because the session is missing",
                 player->GetName());
        return;
    }

    // DB locale (source of bot text translation)
    LocaleConstant const databaseLocale = session->GetSessionDbLocaleIndex();

    // For bot texts (DB-driven), prefer the database locale with a safe fallback.
    LocaleConstant usedLocale = databaseLocale;
    if (usedLocale >= TOTAL_LOCALES)
    {
        usedLocale = LOCALE_enUS;  // fallback
    }

    // set locale priority for bot texts
    PlayerbotTextMgr::instance().AddLocalePriority(usedLocale);

    if (!sPlayerbotAIConfig.BotAutologin)
    {
        return;
    }

    uint32 accountId = session->GetAccountId();
    QueryResult results = CharacterDatabase.Query("SELECT name FROM characters WHERE account = {}", accountId);
    if (results)
    {
        std::ostringstream out;
        out << "add ";
        bool first = true;
        do
        {
            Field* fields = results->Fetch();

            if (first)
            {
                first = false;
            }
            else
            {
                out << ",";
            }

            out << fields[0].Get<std::string>();
        } while (results->NextRow());

        HandlePlayerbotCommand(out.str().c_str(), player);
    }
}

void PlayerbotMgr::TellError(std::string const botName, std::string const text)
{
    std::lock_guard<std::mutex> const guard(errorsLock);
    errors[text].insert(botName);
}

void PlayerbotMgr::CheckTellErrors(uint32 /*elapsed*/)
{
    time_t now = time(nullptr);
    if ((now - lastErrorTell) < sPlayerbotAIConfig.ErrorDelay / 1000)
    {
        return;
    }

    lastErrorTell = now;

    PlayerBotErrorMap newErrors;
    {
        std::lock_guard<std::mutex> const guard(errorsLock);
        newErrors.swap(errors);
    }

    for (auto const& [text, names] : newErrors)
    {
        std::ostringstream out;
        bool first = true;
        for (std::string const& name : names)
        {
            if (!first)
            {
                out << ", ";
            }
            else
            {
                first = false;
            }

            out << name;
        }

        out << "|cfff00000: " << text;

        ChatHandler(master->GetSession()).SendSysMessage(out.str());
    }
}

namespace
{
// The places in Player::CustomSlots.
enum CustomSlot : uint8
{
    SLOT_BOT_AI,
    SLOT_BOT_MGR,
};
}  // namespace

void PlayerbotsMgr::AddPlayerbotData(Player* player, bool isBotAI)
{
    if (!player)
    {
        return;
    }

    if (isBotAI)
    {
        player->CustomSlots[SLOT_BOT_AI] = std::make_unique<PlayerbotAI>(player);

        // Bots ask for their state in the dungeon finder in their map threads, and the core makes an entry for everyone
        // that it does not know yet. Two threads that do so together damage the list. So the entry is made here, in the
        // world thread. The core does it too, but only while its dungeon finder is on.
        sLFGMgr->GetState(player->GetGUID());
    }
    else
    {
        // First in its place: the login can add bots, and they look for the manager.
        PlayerbotMgr* playerbotMgr = new PlayerbotMgr(player);
        player->CustomSlots[SLOT_BOT_MGR].reset(playerbotMgr);
        playerbotMgr->OnPlayerLogin(player);
    }
}

void PlayerbotsMgr::RemovePlayerbotAI(Player* player)
{
    player->CustomSlots[SLOT_BOT_AI].reset();
}

void PlayerbotsMgr::OnDestructPlayer(Player* player)
{
    // No list may keep a pointer to it. A logout has done that already, but not every one goes through
    // LogoutPlayerBot: the core does it by itself when an account is deleted.
    sRandomPlayerbotMgr.ForgetPlayer(player);
    PlayerbotAI* botAI = GetPlayerbotAI(player);
    if (PlayerbotMgr* mgr = botAI ? GetPlayerbotMgr(botAI->GetMaster()) : nullptr)
    {
        mgr->RemoveFromPlayerbotsMap(player);
    }

    player->CustomSlots[SLOT_BOT_AI].reset();
    player->CustomSlots[SLOT_BOT_MGR].reset();
}

std::vector<ObjectGuid> PlayerbotsMgr::GetPlayersWithAI()
{
    std::vector<ObjectGuid> guids;
    std::shared_lock<std::shared_mutex> const lock(*HashMapHolder<Player>::GetLock());
    for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
    {
        if (player->CustomSlots[SLOT_BOT_AI])
        {
            guids.push_back(guid);
        }
    }

    return guids;
}

void PlayerbotsMgr::ClearExpiredValues()
{
    if (_botsToClean.empty())
    {
        _botsToClean = GetPlayersWithAI();
    }

    if (_botsToClean.empty())
    {
        return;
    }

    Player* bot = ObjectAccessor::FindConnectedPlayer(_botsToClean.back());
    _botsToClean.pop_back();
    if (PlayerbotAI* botAI = GetPlayerbotAI(bot))
    {
        botAI->GetAiObjectContext()->ClearExpiredValues();
    }
}

void PlayerbotsMgr::ForgetMaster(Player* player)
{
    for (ObjectGuid const& guid : GetPlayersWithAI())
    {
        Player* bot = ObjectAccessor::FindConnectedPlayer(guid);
        PlayerbotAI* botAI = GetPlayerbotAI(bot);
        if (!botAI || botAI->GetMaster() != player || bot == player)
        {
            continue;
        }

        botAI->LoseMaster();
        if (!bot->InBattleground())
        {
            botAI->ResetStrategies();
        }
    }
}

PlayerbotAI* PlayerbotsMgr::GetPlayerbotAI(Player* player)
{
    if (!sPlayerbotAIConfig.Enabled || !player)
    {
        return nullptr;
    }

    return static_cast<PlayerbotAI*>(player->CustomSlots[SLOT_BOT_AI].get());
}

PlayerbotMgr* PlayerbotsMgr::GetPlayerbotMgr(Player* player)
{
    if (!sPlayerbotAIConfig.Enabled || !player)
    {
        return nullptr;
    }

    return static_cast<PlayerbotMgr*>(player->CustomSlots[SLOT_BOT_MGR].get());
}
