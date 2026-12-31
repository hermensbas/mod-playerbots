/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CustomStrategy.h"
#include "Optional.h"
#include "PlayerbotsDatabase.h"
#include "Playerbots.h"

/// Players write these lines in chat. From cmangos: a wrong part is skipped.
Optional<NextAction> toNextAction(std::string const action)
{
    std::vector<std::string> tokens = split(action, '!');

    if (tokens.size() == 2 && !tokens[0].empty())
    {
        return NextAction(tokens[0], atof(tokens[1].c_str()));
    }

    if (tokens.size() == 1 && !tokens[0].empty())
    {
        return NextAction(tokens[0], ACTION_NORMAL);
    }

    LOG_ERROR("playerbots", "Invalid action '{}'", action);
    return std::nullopt;
}

/// Reads "action!importance,action!importance".
std::vector<NextAction> toNextActionArray(const std::string actions)
{
    const std::vector<std::string> tokens = split(actions, ',');
    std::vector<NextAction> res = {};

    for (std::string const& token : tokens)
    {
        if (Optional<NextAction> const action = toNextAction(token))
        {
            res.push_back(*action);
        }
    }

    return res;
}

/// Reads "trigger>action!importance". nullptr when it is wrong.
TriggerNode* toTriggerNode(std::string const actionLine)
{
    std::vector<std::string> tokens = split(actionLine, '>');
    if (tokens.size() == 2)
    {
        return new TriggerNode(tokens[0], toNextActionArray(tokens[1]));
    }

    LOG_ERROR("playerbots", "Invalid action line {}", actionLine.c_str());
    return nullptr;
}

CustomStrategy::CustomStrategy(PlayerbotAI* botAI) : Strategy(botAI), Qualified() {}

void CustomStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    if (actionLines.empty())
    {
        LoadActionLines((uint32)botAI->GetBot()->GetGUID().GetCounter());
        if (actionLines.empty())
        {
            LoadActionLines(0);
        }
    }

    for (std::vector<std::string>::iterator i = actionLines.begin(); i != actionLines.end(); ++i)
    {
        if (TriggerNode* tn = toTriggerNode(*i))
        {
            triggers.push_back(tn);
        }
    }
}

void CustomStrategy::LoadActionLines(uint32 owner)
{
    PlayerbotsDatabasePreparedStatement* stmt =
        PlayerbotsDatabase.GetPreparedStatement(PLAYERBOTS_SEL_CUSTOM_STRATEGY_BY_OWNER_AND_NAME);
    stmt->SetData(0, owner);
    stmt->SetData(1, qualifier);
    PreparedQueryResult result = PlayerbotsDatabase.Query(stmt);
    if (result)
    {
        do
        {
            Field* fields = result->Fetch();
            std::string const action = fields[1].Get<std::string>();
            actionLines.push_back(action);
        } while (result->NextRow());
    }
}

void CustomStrategy::Reset()
{
    actionLines.clear();
}
