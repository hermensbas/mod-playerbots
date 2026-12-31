/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUEAIOBJECTCONTEXT_H
#define PLAYERBOTS_ROGUEAIOBJECTCONTEXT_H

#include "AiObjectContext.h"
#include "Strategy.h"

class PlayerbotAI;

/// All strategies, triggers, actions and values that only a rogue has.
class RogueAiObjectContext : public AiObjectContext
{
public:
    /// For one bot.
    RogueAiObjectContext(PlayerbotAI* botAI);

    /// Makes the lists of names that all bots of this class share.
    static void BuildSharedContexts();
    /// Adds the strategies of this class to the list of names.
    static void BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts);
    /// Adds the actions of this class to the list of names.
    static void BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts);
    /// Adds the triggers of this class to the list of names.
    static void BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts);
    /// Adds the values of this class to the list of names.
    static void BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts);

    static SharedNamedObjectContextList<Strategy> sharedStrategyContexts;
    static SharedNamedObjectContextList<Action> sharedActionContexts;
    static SharedNamedObjectContextList<Trigger> sharedTriggerContexts;
    static SharedNamedObjectContextList<UntypedValue> sharedValueContexts;
};

#endif
