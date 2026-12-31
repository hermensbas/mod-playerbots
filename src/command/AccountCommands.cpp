/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AccountMgr.h"
#include "Chat.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "PlayerbotCommandHelp.h"
#include "PlayerbotCommands.h"
#include "PlayerbotMgr.h"
#include "Playerbots.h"
#include "PlayerbotsDatabase.h"
#include "SharedDefines.h"
#include "WorldSession.h"
#include <cstring>
#include <iomanip>
#include <openssl/sha.h>
#include <string>
#include <unordered_map>

using namespace Acore::ChatCommands;

namespace
{
// With the key of an account a player gets its characters. So nobody may try keys until one fits.
constexpr std::size_t MIN_KEY_LENGTH = 8;
constexpr uint32 MAX_WRONG_KEYS = 5;
constexpr Minutes WRONG_KEYS_PAUSE = 10min;

/// How often an account gave a wrong security key, and when it did so last.
struct WrongKeys
{
    uint32 count = 0;
    Seconds last = 0s;
};

// By the account that tries.
std::unordered_map<uint32, WrongKeys> wrongKeys;

/// Did this account try too many wrong keys a short while ago? Then it has to wait.
bool IsPausedForWrongKeys(uint32 accountId)
{
    auto const itr = wrongKeys.find(accountId);
    if (itr == wrongKeys.end())
    {
        return false;
    }

    if (GameTime::GetGameTime() - itr->second.last < WRONG_KEYS_PAUSE)
    {
        return itr->second.count >= MAX_WRONG_KEYS;
    }

    wrongKeys.erase(itr);
    return false;
}

/// Counts a wrong key of this account, and when it was.
void CountWrongKey(uint32 accountId)
{
    WrongKeys& wrong = wrongKeys[accountId];
    ++wrong.count;
    wrong.last = GameTime::GetGameTime();
}

/// Shows the help of `.playerbots account`.
bool HandleAccountHelpCommand(ChatHandler* handler, char const* /*args*/)
{
    PlayerbotCommandHelp::Send(handler, "account", "use another account of yours", PlayerbotCommandHelp::ACCOUNT);
    return true;
}

/// `.playerbots account setKey <key>`: the key with which another account can link to this one.
bool HandleSetSecurityKeyCommand(ChatHandler* handler, char const* args)
{
    if (!args || !*args)
    {
        handler->PSendSysMessage("Usage: .playerbots account setKey <securityKey>");
        return false;
    }

    Player* player = handler->GetSession()->GetPlayer();
    std::string key = args;

    PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
    if (mgr)
    {
        mgr->HandleSetSecurityKeyCommand(player, key);
        return true;
    }
    else
    {
        handler->PSendSysMessage("PlayerbotMgr instance not found.");
        return false;
    }
}

/// `.playerbots account link <account> <key>`: the characters of that account become possible bots of the player.
bool HandleLinkAccountCommand(ChatHandler* handler, char const* args)
{
    if (!args || !*args)
    {
        return false;
    }

    char* accountName = strtok((char*)args, " ");
    char* key = strtok(nullptr, " ");

    if (!accountName || !key)
    {
        handler->PSendSysMessage("Usage: .playerbots account link <accountName> <securityKey>");
        return false;
    }

    Player* player = handler->GetSession()->GetPlayer();

    PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
    if (mgr)
    {
        mgr->HandleLinkAccountCommand(player, accountName, key);
        return true;
    }
    else
    {
        handler->PSendSysMessage("PlayerbotMgr instance not found.");
        return false;
    }
}

/// `.playerbots account linkedAccounts`: shows which accounts are linked to that of the player.
bool HandleViewLinkedAccountsCommand(ChatHandler* handler, char const* /*args*/)
{
    Player* player = handler->GetSession()->GetPlayer();

    PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
    if (mgr)
    {
        mgr->HandleViewLinkedAccountsCommand(player);
        return true;
    }
    else
    {
        handler->PSendSysMessage("PlayerbotMgr instance not found.");
        return false;
    }
}

/// `.playerbots account unlink <account>`: ends the link with that account.
bool HandleUnlinkAccountCommand(ChatHandler* handler, char const* args)
{
    if (!args || !*args)
    {
        return false;
    }

    char* accountName = strtok((char*)args, " ");
    if (!accountName)
    {
        handler->PSendSysMessage("Usage: .playerbots account unlink <accountName>");
        return false;
    }

    Player* player = handler->GetSession()->GetPlayer();

    PlayerbotMgr* mgr = PlayerbotsMgr::instance().GetPlayerbotMgr(player);
    if (mgr)
    {
        mgr->HandleUnlinkAccountCommand(player, accountName);
        return true;
    }
    else
    {
        handler->PSendSysMessage("PlayerbotMgr instance not found.");
        return false;
    }
}
}  // namespace

ChatCommandTable const& PlayerbotCommands::GetAccountTable()
{
    static ChatCommandTable const table = {
        {"", HandleAccountHelpCommand, SEC_PLAYER, Console::No},
        {"setKey", HandleSetSecurityKeyCommand, SEC_PLAYER, Console::No},
        {"link", HandleLinkAccountCommand, SEC_PLAYER, Console::No},
        {"linkedAccounts", HandleViewLinkedAccountsCommand, SEC_PLAYER, Console::No},
        {"unlink", HandleUnlinkAccountCommand, SEC_PLAYER, Console::No},
    };

    return table;
}

void PlayerbotMgr::HandleSetSecurityKeyCommand(Player* player, std::string const& key)
{
    // "link" takes one word.
    if (key.find(' ') != std::string::npos)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("The key must be one word.");
        return;
    }

    if (key.size() < MIN_KEY_LENGTH)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("The key needs at least {} characters.", MIN_KEY_LENGTH);
        return;
    }

    uint32 accountId = player->GetSession()->GetAccountId();

    // Hash the security key using SHA-256
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)key.c_str(), key.size(), hash);

    // Convert the hash to a hexadecimal string
    std::ostringstream hashedKey;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
    {
        hashedKey << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }

    // Store the hashed key in the database
    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_REP_ACCOUNT_KEY);
    stmt->SetData(0, accountId);
    stmt->SetData(1, hashedKey.str());
    PlayerbotsDatabase.Execute(stmt);

    ChatHandler(player->GetSession()).PSendSysMessage("Security key set successfully.");
}

void PlayerbotMgr::HandleLinkAccountCommand(Player* player, std::string const& accountName, std::string const& key)
{
    uint32 const accountId = player->GetSession()->GetAccountId();
    if (IsPausedForWrongKeys(accountId))
    {
        ChatHandler(player->GetSession())
            .PSendSysMessage("Too many wrong keys. Try it again in {} minutes.", WRONG_KEYS_PAUSE.count());
        return;
    }

    uint32 const linkedAccountId = AccountMgr::GetId(accountName);
    if (!linkedAccountId)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("Account not found.");
        return;
    }

    PlayerbotsDatabasePreparedStatement* keyStmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_ACCOUNT_KEY);
    keyStmt->SetData(0, linkedAccountId);
    PreparedQueryResult keyResult = PlayerbotsDatabase.Query(keyStmt);
    if (!keyResult)
    {
        CountWrongKey(accountId);
        ChatHandler(player->GetSession()).PSendSysMessage("Invalid security key.");
        return;
    }

    // Hash the provided key
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)key.c_str(), key.size(), hash);

    // Convert the hash to a hexadecimal string
    std::ostringstream hashedKey;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
    {
        hashedKey << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
    }

    // Compare the hashed key with the stored hashed key
    std::string storedKey = keyResult->Fetch()->Get<std::string>();
    if (hashedKey.str() != storedKey)
    {
        CountWrongKey(accountId);
        ChatHandler(player->GetSession()).PSendSysMessage("Invalid security key.");
        return;
    }

    wrongKeys.erase(accountId);

    PlayerbotsDatabasePreparedStatement* linkStmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_ACCOUNT_LINK);
    linkStmt->SetData(0, accountId);
    linkStmt->SetData(1, linkedAccountId);
    PlayerbotsDatabase.Execute(linkStmt);

    linkStmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_ACCOUNT_LINK);
    linkStmt->SetData(0, linkedAccountId);
    linkStmt->SetData(1, accountId);
    PlayerbotsDatabase.Execute(linkStmt);

    ChatHandler(player->GetSession()).PSendSysMessage("Account linked successfully.");
}

void PlayerbotMgr::HandleViewLinkedAccountsCommand(Player* player)
{
    uint32 accountId = player->GetSession()->GetAccountId();
    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_ACCOUNT_LINKS_BY_ACCOUNT);
    stmt->SetData(0, accountId);
    PreparedQueryResult result = PlayerbotsDatabase.Query(stmt);

    if (!result)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("No linked accounts.");
        return;
    }

    ChatHandler(player->GetSession()).PSendSysMessage("Linked accounts:");
    do
    {
        Field* fields = result->Fetch();
        uint32 linkedAccountId = fields[0].Get<uint32>();

        QueryResult accountResult = LoginDatabase.Query("SELECT username FROM account WHERE id = {}", linkedAccountId);
        if (accountResult)
        {
            Field* accountFields = accountResult->Fetch();
            std::string username = accountFields[0].Get<std::string>();
            ChatHandler(player->GetSession()).PSendSysMessage("- {}", username.c_str());
        }
        else
        {
            ChatHandler(player->GetSession()).PSendSysMessage("- Unknown account");
        }
    } while (result->NextRow());
}

void PlayerbotMgr::HandleUnlinkAccountCommand(Player* player, std::string const& accountName)
{
    uint32 const linkedAccountId = AccountMgr::GetId(accountName);
    if (!linkedAccountId)
    {
        ChatHandler(player->GetSession()).PSendSysMessage("Account not found.");
        return;
    }

    uint32 accountId = player->GetSession()->GetAccountId();

    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_ACCOUNT_LINK);
    stmt->SetData(0, accountId);
    stmt->SetData(1, linkedAccountId);
    stmt->SetData(2, linkedAccountId);
    stmt->SetData(3, accountId);
    PlayerbotsDatabase.Execute(stmt);

    ChatHandler(player->GetSession()).PSendSysMessage("Account unlinked successfully.");
}
