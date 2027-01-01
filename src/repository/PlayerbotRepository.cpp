/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PlayerbotRepository.h"
#include "PlayerbotsDatabase.h"
#include "AiObjectContext.h"

#include <algorithm>
#include <cctype>

bool PlayerbotRepository::LoadRows(PlayerbotAI* botAI, std::string const& prefix)
{
    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_DB_STORE);
    stmt->SetData(0, botAI->GetBot()->GetGUID().GetCounter());
    PreparedQueryResult result = PlayerbotsDatabase.Query(stmt);
    if (!result)
    {
        return false;
    }

    bool isFound = false;
    std::vector<std::string> values;
    do
    {
        Field* fields = result->Fetch();
        std::string key = fields[0].Get<std::string>();
        std::string const value = fields[1].Get<std::string>();
        if (prefix.empty() ? key.find(':') != std::string::npos : !key.starts_with(prefix))
        {
            continue;
        }

        isFound = true;
        key.erase(0, prefix.size());
        if (key == "value")
        {
            values.push_back(value);
        }
        else if (botAI->GetBot()->InBattleground())
        {
            continue;  // there a bot has strategies of its own
        }
        else if (key == "co")
        {
            botAI->ClearStrategies(BOT_STATE_COMBAT);
            botAI->ChangeStrategy("+chat", BOT_STATE_COMBAT);
            botAI->ChangeStrategy(value, BOT_STATE_COMBAT);
        }
        else if (key == "nc")
        {
            botAI->ClearStrategies(BOT_STATE_NON_COMBAT);
            botAI->ChangeStrategy("+chat", BOT_STATE_NON_COMBAT);
            botAI->ChangeStrategy(value, BOT_STATE_NON_COMBAT);
        }
        else if (key == "dead")
        {
            botAI->ChangeStrategy(value, BOT_STATE_DEAD);
        }
    } while (result->NextRow());

    if (!isFound)
    {
        return false;
    }

    botAI->GetAiObjectContext()->GetUntypedValue("outfit list");
    botAI->GetAiObjectContext()->Load(values);
    return true;
}

void PlayerbotRepository::SaveRows(PlayerbotsDatabaseTransaction trans, PlayerbotAI* botAI, std::string const& prefix,
                                   bool withStrategies)
{
    ObjectGuid::LowType const guid = botAI->GetBot()->GetGUID().GetCounter();
    for (std::string const& value : botAI->GetAiObjectContext()->Save())
    {
        SaveValue(trans, guid, prefix + "value", value);
    }

    if (!withStrategies)
    {
        return;
    }

    SaveValue(trans, guid, prefix + "co", FormatStrategies("co", botAI->GetStrategies(BOT_STATE_COMBAT)));
    SaveValue(trans, guid, prefix + "nc", FormatStrategies("nc", botAI->GetStrategies(BOT_STATE_NON_COMBAT)));
    SaveValue(trans, guid, prefix + "dead", FormatStrategies("dead", botAI->GetStrategies(BOT_STATE_DEAD)));
}

void PlayerbotRepository::Load(PlayerbotAI* botAI)
{
    botAI->hasStoredSettings = LoadRows(botAI, "");
}

void PlayerbotRepository::Save(PlayerbotAI* botAI)
{
    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();

    // In a battleground a bot has other strategies. Those of before stay in the database, or the bot would have the
    // strategies of the battleground in the world too.
    bool const hasOwnStrategies = !botAI->GetBot()->InBattleground();
    if (hasOwnStrategies)
    {
        PlayerbotsDatabasePreparedStatement* deleteStatement =
            PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_DB_STORE);
        deleteStatement->SetData(0, botAI->GetBot()->GetGUID().GetCounter());
        trans->Append(deleteStatement);
    }
    else
    {
        trans->Append("DELETE FROM `playerbots_db_store` WHERE `guid` = {} AND `key` = 'value'",
                      botAI->GetBot()->GetGUID().GetCounter());
    }

    SaveRows(trans, botAI, "", hasOwnStrategies);
    PlayerbotsDatabase.DirectCommitTransaction(trans);
    botAI->hasStoredSettings = true;
}

bool PlayerbotRepository::IsPresetName(std::string const& name)
{
    // The key has room for 32 letters. The name goes into a search as it is.
    constexpr std::size_t MAX_LENGTH = 20;
    return !name.empty() && name.size() <= MAX_LENGTH &&
           std::ranges::all_of(name, [](unsigned char letter) { return std::isalnum(letter) && letter < 128; });
}

void PlayerbotRepository::SavePreset(PlayerbotAI* botAI, std::string const& name)
{
    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();
    // As in Save: not the strategies of a battleground.
    bool const hasOwnStrategies = !botAI->GetBot()->InBattleground();
    trans->Append("DELETE FROM `playerbots_db_store` WHERE `guid` = {} AND `key` LIKE '{}:{}'",
                  botAI->GetBot()->GetGUID().GetCounter(), name, hasOwnStrategies ? "%" : "value");
    SaveRows(trans, botAI, name + ":", hasOwnStrategies);
    PlayerbotsDatabase.DirectCommitTransaction(trans);
}

bool PlayerbotRepository::LoadPreset(PlayerbotAI* botAI, std::string const& name)
{
    return LoadRows(botAI, name + ":");
}

std::vector<std::string> PlayerbotRepository::GetPresets(PlayerbotAI* botAI)
{
    std::vector<std::string> names;
    if (QueryResult result = PlayerbotsDatabase.Query(
            "SELECT DISTINCT SUBSTRING_INDEX(`key`, ':', 1) FROM `playerbots_db_store` WHERE `guid` = {} "
            "AND `key` LIKE '%:%'",
            botAI->GetBot()->GetGUID().GetCounter()))
    {
        do
        {
            names.push_back(result->Fetch()->Get<std::string>());
        } while (result->NextRow());
    }

    return names;
}

std::string const PlayerbotRepository::FormatStrategies(std::string const /*type*/, std::vector<std::string> strategies)
{
    std::ostringstream out;
    for (std::vector<std::string>::iterator i = strategies.begin(); i != strategies.end(); ++i)
    {
        out << "+" << (*i).c_str() << ",";
    }

    std::string const res = out.str();
    return res.substr(0, res.size() - 1);
}

void PlayerbotRepository::DeleteStrategies(PlayerbotAI* botAI)
{
    PlayerbotsDatabase.DirectExecute("DELETE FROM `playerbots_db_store` WHERE `guid` = {} AND `key` IN ('co', 'nc')",
                                     botAI->GetBot()->GetGUID().GetCounter());
}

void PlayerbotRepository::DeleteLists(ObjectGuid::LowType guid)
{
    PlayerbotsDatabase.Execute(
        "DELETE FROM playerbots_db_store WHERE guid = {} AND `key` = 'value' AND "
        "SUBSTRING_INDEX(`value`, '>', 1) IN ('item orders', 'always loot list', "
        "'skip loot list', 'skip object list')",
        guid);
}

void PlayerbotRepository::DeleteOrders(PlayerbotAI* botAI)
{
    PlayerbotsDatabase.Execute("DELETE FROM `playerbots_db_store` WHERE `guid` = {} AND `key` NOT LIKE '%:%'",
                               botAI->GetBot()->GetGUID().GetCounter());
    botAI->hasStoredSettings = false;
}

void PlayerbotRepository::Delete(ObjectGuid::LowType guid)
{
    PlayerbotsDatabase.Execute("DELETE FROM playerbots_db_store WHERE guid = {}", guid);
    // 0 is no character: these are for everybody.
    if (guid)
    {
        PlayerbotsDatabase.Execute("DELETE FROM playerbots_custom_strategy WHERE owner = {}", guid);
    }
}

void PlayerbotRepository::Reset(PlayerbotAI* botAI)
{
    // The map waits for the write, and a new leader resets all bots of a group in the same moment. Most bots have
    // nothing stored.
    if (!botAI->hasStoredSettings)
    {
        return;
    }

    botAI->hasStoredSettings = false;
    ObjectGuid::LowType guid = botAI->GetBot()->GetGUID().GetCounter();

    PlayerbotsDatabaseTransaction trans = PlayerbotsDatabase.BeginTransaction();

    PlayerbotsDatabasePreparedStatement* deleteStatement =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_DEL_DB_STORE);
    deleteStatement->SetData(0, guid);
    trans->Append(deleteStatement);

    // Only the outfit command changes outfits, so a reset keeps them.
    if (UntypedValue* outfits = botAI->GetAiObjectContext()->GetUntypedValue("outfit list"))
    {
        std::string const data = outfits->Save();
        if (!data.empty())
        {
            SaveValue(trans, guid, "value", "outfit list>" + data);
            botAI->hasStoredSettings = true;
        }
    }

    PlayerbotsDatabase.DirectCommitTransaction(trans);
}

void PlayerbotRepository::SaveValue(PlayerbotsDatabaseTransaction trans, uint32 guid, std::string const key,
                                    std::string const value)
{
    PlayerbotsDatabasePreparedStatement* stmt = PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_INS_DB_STORE);
    stmt->SetData(0, guid);
    stmt->SetData(1, key);
    stmt->SetData(2, value);
    trans->Append(stmt);
}
