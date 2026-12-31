/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICWARRIORSTRATEGY_H
#define PLAYERBOTS_GENERICWARRIORSTRATEGY_H

#include "Action.h"
#include "CombatStrategy.h"

class PlayerbotAI;

/// Which stance each ability of a warrior needs first.
class WarriorStanceRequirementActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    WarriorStanceRequirementActionNodeFactory()
    {
        // battle only
        creators["charge"] = &charge;
        creators["mocking blow"] = &mocking_blow;
        creators["overpower"] = &overpower;
        creators["retaliation"] = &retaliation;
        creators["shattering throw"] = &shattering_throw;

        // temp
        creators["mortal strike"] = &mortal_strike;

        // berserker only
        creators["berserker rage"] = &berserker_rage;
        creators["recklessness"] = &recklessness;
        creators["whirlwind"] = &whirlwind;
        creators["pummel"] = &pummel;
        creators["intercept"] = &intercept;

        // defensive only
        creators["taunt"] = &taunt;
        creators["revenge"] = &revenge;
        creators["shield block"] = &shield_block;
        creators["disarm"] = &disarm;
        creators["shield wall"] = &shield_wall;
    }

private:
    /// How to do "charge": first "battle stance".
    static ActionNode* charge([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("charge",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "mocking blow": first "battle stance".
    static ActionNode* mocking_blow([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("mocking blow",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "overpower": first "battle stance".
    static ActionNode* overpower([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("overpower",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "berserker rage": first "berserker stance".
    static ActionNode* berserker_rage([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("berserker rage",
                              /*P*/ {NextAction("berserker stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "recklessness": first "berserker stance".
    static ActionNode* recklessness([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("recklessness",
                              /*P*/ {NextAction("berserker stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "whirlwind": first "berserker stance".
    static ActionNode* whirlwind([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("whirlwind",
                              /*P*/ {NextAction("berserker stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "pummel": first "berserker stance".
    static ActionNode* pummel([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("pummel",
                              /*P*/ {NextAction("berserker stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "intercept": first "berserker stance".
    static ActionNode* intercept([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("intercept",
                              /*P*/ {NextAction("berserker stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "taunt": first "defensive stance".
    static ActionNode* taunt([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("taunt",
                              /*P*/ {NextAction("defensive stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "revenge": first "defensive stance".
    static ActionNode* revenge([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("revenge",
                              /*P*/ {NextAction("defensive stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "shield block": first "defensive stance".
    static ActionNode* shield_block([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("shield block",
                              /*P*/ {NextAction("defensive stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "disarm": first "defensive stance".
    static ActionNode* disarm([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("disarm",
                              /*P*/ {NextAction("defensive stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "shield wall": first "defensive stance".
    static ActionNode* shield_wall([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("shield wall",
                              /*P*/ {NextAction("defensive stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "mortal strike": first "battle stance".
    static ActionNode* mortal_strike([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("mortal strike",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "retaliation": first "battle stance".
    static ActionNode* retaliation([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("retaliation",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "shattering throw": first "battle stance".
    static ActionNode* shattering_throw([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("shattering throw",
                              /*P*/ {NextAction("battle stance")},
                              /*A*/ {},
                              /*C*/ {});
    }
};

/// What all warriors do in a fight.
class GenericWarriorStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericWarriorStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "warrior".
    std::string const getName() override { return "warrior"; }
};

/// A warrior against several enemies.
class WarriorAoeStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    WarriorAoeStrategy(PlayerbotAI* botAI);

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
};

#endif
