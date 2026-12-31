/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STRATEGY_H
#define PLAYERBOTS_STRATEGY_H

#include "Action.h"
#include "Multiplier.h"
#include "NamedObjectContext.h"
#include "ObjectGuid.h"
#include "PlayerbotAIAware.h"
#include "Trigger.h"

enum class TargetValueExclusionType : uint8
{
    TankTarget,
    DpsTarget,     // also "dps aoe target"
    DebuffTarget,  // "attacker without aura", "melee attacker without aura"
    Aoe,
};

enum StrategyType : uint32
{
    STRATEGY_TYPE_GENERIC = 0,
    STRATEGY_TYPE_COMBAT = 1,
    STRATEGY_TYPE_NONCOMBAT = 2,
    STRATEGY_TYPE_TANK = 4,
    STRATEGY_TYPE_DPS = 8,
    STRATEGY_TYPE_HEAL = 16,
    STRATEGY_TYPE_RANGED = 32,
    STRATEGY_TYPE_MELEE = 64,
    STRATEGY_TYPE_REACTION = 128
};

// enum ActionPriority
// {
//     ACTION_IDLE = 0,
//     ACTION_DEFAULT = 5,
//     ACTION_NORMAL = 10,
//     ACTION_HIGH = 20,
//     ACTION_MOVE = 30,
//     ACTION_INTERRUPT = 40,
//     ACTION_DISPEL = 50,
//     ACTION_RAID = 60,
//     ACTION_LIGHT_HEAL = 10,
//     ACTION_MEDIUM_HEAL = 20,
//     ACTION_CRITICAL_HEAL = 30,
//     ACTION_EMERGENCY = 90
// };

static constexpr float ACTION_IDLE = 0.0f;
static constexpr float ACTION_BG = 1.0f;
// The small things that a free bot does now and then: invite somebody, open a box, mill herbs. The RPG actions (4.5 at
// most) take nearly every turn, so below them these would hardly ever run. In cmangos both are about 1.
static constexpr float ACTION_BESIDE_RPG = 4.6f;
static constexpr float ACTION_DEFAULT = 5.0f;
static constexpr float ACTION_NORMAL = 10.0f;
static constexpr float ACTION_HIGH = 20.0f;
static constexpr float ACTION_MOVE = 30.0f;
static constexpr float ACTION_INTERRUPT = 40.0f;
static constexpr float ACTION_DISPEL = 50.0f;
static constexpr float ACTION_RAID = 60.0f;
static constexpr float ACTION_LIGHT_HEAL = 10.0f;
static constexpr float ACTION_MEDIUM_HEAL = 20.0f;
static constexpr float ACTION_CRITICAL_HEAL = 30.0f;
static constexpr float ACTION_EMERGENCY = 90.0f;
static constexpr float ACTION_PASSTHROUGH = 100.0f;

/// A set of behaviour that is on or off: which triggers lead to which actions.
class Strategy : public PlayerbotAIAware
{
public:
    /// The strategy of a bot.
    Strategy(PlayerbotAI* botAI);
    /// Nothing to clean up.
    virtual ~Strategy() {}

    /// What it does when nothing else is needed.
    virtual std::vector<NextAction> getDefaultActions() { return {}; }
    /// Adds its triggers, each with the actions that it asks for.
    virtual void InitTriggers([[maybe_unused]] std::vector<TriggerNode*>& triggers) {}
    /// Adds its multipliers.
    virtual void InitMultipliers([[maybe_unused]] std::vector<Multiplier*>& multipliers) {}
    /// Adds its triggers for the engine that reacts at once.
    virtual void InitReactionTriggers([[maybe_unused]] std::vector<TriggerNode*>& triggers) {}
    /// Adds the multipliers for urgent things.
    virtual void InitReactionMultipliers([[maybe_unused]] std::vector<Multiplier*>& multipliers) {}
    /// Ignoring type results in all four types of exclusions being applied. However, exclusions can
    /// also be filtered by adding checks where they are used in the strategies (role, class, etc.).
    virtual void AppendTargetExclusions([[maybe_unused]] GuidSet& exclusions,
                                        [[maybe_unused]] TargetValueExclusionType type)
    {
    }
    /// Does this strategy keep targets that the bot must leave alone?
    virtual bool HasTargetExclusions() const { return false; }
    /// The name for the orders "co" and "nc".
    virtual std::string const getName() = 0;
    /// What it is for: everything.
    virtual uint32 GetType() const { return STRATEGY_TYPE_GENERIC; }
    /// How to do this action, or nullptr when the strategy does not say it.
    virtual ActionNode* GetAction(std::string const name);
    /// Nothing to do. Only for classes that build on it.
    void Update() {}
    /// Nothing to do. Only for classes that build on it.
    void Reset() {}

public:
    NamedObjectFactoryList<ActionNode> actionNodeFactories;
};

#endif
