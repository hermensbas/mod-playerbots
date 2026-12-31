/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_READYCHECKACTION_H
#define PLAYERBOTS_READYCHECKACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The bot answers a ready check, and says what it lacks.
class ReadyCheckAction : public InventoryAction
{
public:
    /// Its name is "ready check", unless a class that builds on it gives another one.
    ReadyCheckAction(PlayerbotAI* botAI, std::string const name = "ready check") : InventoryAction(botAI, name) {}

    /// Tells it, and answers. Not the check that the bot began itself.
    bool Execute(Event event) override;

protected:
    /// Tells what is missing, and answers.
    bool ReadyCheck();
    /// Tells what the bot has and what is missing.
    void ReportReadinessToMaster();
};

/// At the end of a ready check the bot says what it lacks.
class FinishReadyCheckAction : public ReadyCheckAction
{
public:
    /// The action "finish ready check" of a bot.
    FinishReadyCheckAction(PlayerbotAI* botAI) : ReadyCheckAction(botAI, "finish ready check") {}

    /// Tells it and answers.
    bool Execute(Event event) override;
};

/// The bot renews all its buffs.
class ForceRebuffAction : public Action
{
public:
    /// The action "force rebuff" of a bot.
    ForceRebuffAction(PlayerbotAI* botAI) : Action(botAI, "force rebuff") {}

    /// Begins with it.
    bool Execute(Event event) override;
};

/// The bot says that it is ready, after it has renewed its buffs.
class ReadyReplyAction : public Action
{
public:
    /// The action "ready reply" of a bot.
    ReadyReplyAction(PlayerbotAI* botAI) : Action(botAI, "ready reply") {}

    /// Yes when all buffs are there and nothing is being cast.
    bool isUseful() override;
    /// Answers when somebody waits for it.
    bool Execute(Event event) override;
};

#endif
