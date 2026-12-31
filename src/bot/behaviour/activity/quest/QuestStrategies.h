/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUESTSTRATEGIES_H
#define PLAYERBOTS_QUESTSTRATEGIES_H

#include "PassThroughStrategy.h"

class PlayerbotAI;

/// What all strategies for quests have: shared quests and messages about them.
class QuestStrategy : public PassThroughStrategy
{
public:
    /// The strategy of a bot.
    QuestStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot talks to those who give quests, together with the player.
class DefaultQuestStrategy : public QuestStrategy
{
public:
    /// The strategy of a bot.
    DefaultQuestStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "quest".
    std::string const getName() override { return "quest"; }
};

/// The same, and the bot takes all quests.
class AcceptAllQuestsStrategy : public QuestStrategy
{
public:
    /// The strategy of a bot.
    AcceptAllQuestsStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "accept all quests".
    std::string const getName() override { return "accept all quests"; }
};

#endif
