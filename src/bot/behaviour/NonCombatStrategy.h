/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NONCOMBATSTRATEGY_H
#define PLAYERBOTS_NONCOMBATSTRATEGY_H

#include "PassThroughStrategy.h"

class PlayerbotAI;

/// What every bot does outside of a fight.
class NonCombatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    NonCombatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The bot steps aside when it stands inside somebody else.
class CollisionStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    CollisionStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "collision".
    std::string const getName() override { return "collision"; }
};

/// The bot may ride.
class MountStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    MountStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "mount".
    std::string const getName() override { return "mount"; }
};

/// The bot also attacks creatures that already belong to somebody else.
class AttackTaggedStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    AttackTaggedStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "attack tagged".
    std::string const getName() override { return "attack tagged"; }
};

/// The bot gets the world buffs from the settings.
class WorldBuffStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WorldBuffStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "worldbuff".
    std::string const getName() override { return "worldbuff"; }
};

/// The bot tells its player nothing and does not chat.
class SilentStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    SilentStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "silent".
    std::string const getName() override { return "silent"; }
};

/// A language model talks for the bot, see AiChat. Needs the settings Playerbots.LLM.
class AiChatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    AiChatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// What it is for: outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_NONCOMBAT; }
    /// Its name: "ai chat".
    std::string const getName() override { return "ai chat"; }
};

/// The bot fishes, alone or together with its player.
class FishStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    FishStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "fish".
    std::string const getName() override { return "fish"; }
};

#endif
