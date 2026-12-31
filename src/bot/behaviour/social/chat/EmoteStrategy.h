/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EMOTESTRATEGY_H
#define PLAYERBOTS_EMOTESTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot shows emotes, talks and greets.
class EmoteStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    EmoteStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "emote".
    std::string const getName() override { return "emote"; }
};

/// From cmangos ("custom::say"): a player beside them hears a fight. With RandomBotTalk, not in a battleground.
class CallForHelpStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    CallForHelpStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "call for help".
    std::string const getName() override { return "call for help"; }
};

#endif
