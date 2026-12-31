/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RACIALSSTRATEGY_H
#define PLAYERBOTS_RACIALSSTRATEGY_H

#include "Strategy.h"

class PlayerbotAI;

/// The bot uses the abilities of its race, and its trinkets.
class RacialsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    RacialsStrategy(PlayerbotAI* botAI);

    /// Its name: "racials".
    std::string const getName() override { return "racials"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
