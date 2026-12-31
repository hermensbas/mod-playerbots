/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BalanceDruidStrategy.h"
#include "FeralDruidStrategy.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class BalanceDruidStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    BalanceDruidStrategyActionNodeFactory()
    {
        creators["faerie fire"] = &faerie_fire;
        creators["entangling roots"] = &entangling_roots;
        creators["entangling roots on cc"] = &entangling_roots_on_cc;
        creators["hibernate on cc"] = &hibernate_on_cc;
        creators["wrath"] = &wrath;
        creators["starfall"] = &starfall;
        creators["insect swarm"] = &insect_swarm;
        creators["moonfire"] = &moonfire;
        creators["starfire"] = &starfire;
        creators["moonkin form"] = &moonkin_form;
        creators["typhoon"] = &typhoon;
        creators["hurricane"] = &hurricane;
        creators["force of nature"] = &force_of_nature;
        creators["cyclone on cc"] = &cyclone_on_cc;
    }

private:
    /// How to do "faerie fire": first "moonkin form".
    static ActionNode* faerie_fire([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("faerie fire",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "entangling roots": first "moonkin form".
    static ActionNode* entangling_roots([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("entangling roots",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "entangling roots on cc": first "moonkin form".
    static ActionNode* entangling_roots_on_cc([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("entangling roots on cc",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "hibernate on cc": first "moonkin form".
    static ActionNode* hibernate_on_cc([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("hibernate on cc",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "wrath": first "moonkin form".
    static ActionNode* wrath([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("wrath",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "starfall": first "moonkin form".
    static ActionNode* starfall([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("starfall",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "insect swarm": first "moonkin form".
    static ActionNode* insect_swarm([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("insect swarm",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "moonfire": first "moonkin form".
    static ActionNode* moonfire([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("moonfire",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "starfire": first "moonkin form".
    static ActionNode* starfire([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("starfire",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "moonkin form": first "caster form".
    static ActionNode* moonkin_form([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("moonkin form",
                              /*P*/ {NextAction("caster form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "typhoon": first "moonkin form".
    static ActionNode* typhoon([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("typhoon",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "hurricane": first "moonkin form".
    static ActionNode* hurricane([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("hurricane",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "force of nature": first "moonkin form".
    static ActionNode* force_of_nature([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("force of nature",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "cyclone on cc": first "moonkin form".
    static ActionNode* cyclone_on_cc([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("cyclone on cc",
                              /*P*/ {NextAction("moonkin form")},
                              /*A*/ {},
                              /*C*/ {});
    }
};

BalanceDruidStrategy::BalanceDruidStrategy(PlayerbotAI* botAI) : GenericDruidStrategy(botAI)
{
    actionNodeFactories.Add(new BalanceDruidStrategyActionNodeFactory());
    actionNodeFactories.Add(new ShapeshiftDruidStrategyActionNodeFactory());
}

std::vector<NextAction> BalanceDruidStrategy::getDefaultActions()
{
    return {
        NextAction("starfire", 5.4f),
        NextAction("wrath", 5.3f),
    };
}

void BalanceDruidStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    GenericDruidStrategy::InitTriggers(triggers);

    // Debuffs and DoTs
    triggers.push_back(new TriggerNode("faerie fire", {NextAction("faerie fire", 29.5f)}));
    triggers.push_back(new TriggerNode("insect swarm", {NextAction("insect swarm", 18.0f)}));
    triggers.push_back(new TriggerNode("moonfire", {NextAction("moonfire", 17.5f)}));

    // Eclipse procs
    triggers.push_back(new TriggerNode("eclipse (solar)", {NextAction("wrath", 20.0f)}));
    triggers.push_back(new TriggerNode("eclipse (lunar)", {NextAction("starfire", 20.0f)}));

    // Utility/Defensive
    triggers.push_back(new TriggerNode("medium mana", {NextAction("innervate", 29.0f)}));
    triggers.push_back(new TriggerNode("enemy too close for spell", {NextAction("flee", 39.0f)}));
    // cmangos BalanceDruidCcStrategy
    triggers.push_back(new TriggerNode("entangling roots kite", {NextAction("entangling roots", ACTION_INTERRUPT)}));
    triggers.push_back(new TriggerNode("cyclone on player", {NextAction("cyclone on player", ACTION_HIGH + 2)}));
}
