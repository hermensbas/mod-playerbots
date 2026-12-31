/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "BearDruidStrategy.h"
#include "Playerbots.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class BearDruidStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    BearDruidStrategyActionNodeFactory()
    {
        creators["feral charge - bear"] = &feral_charge_bear;
        creators["dire bear form"] = &dire_bear_form;
        creators["maul"] = &maul;
        creators["bash"] = &bash;
        creators["swipe (bear)"] = &swipe_bear;
        creators["lacerate"] = &lacerate;
        creators["taunt spell"] = &growl;  // Empty ActionNode needed to register as taunt spell
    }

private:
    /// How to do "feral charge - bear": "reach melee" when it is not possible.
    static ActionNode* feral_charge_bear([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("feral charge - bear",
                              /*P*/ {},
                              /*A*/ {NextAction("reach melee")},
                              /*C*/ {});
    }

    /// How to do "dire bear form": first "caster form", "bear form" when it is not possible.
    static ActionNode* dire_bear_form([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("dire bear form",
                              /*P*/ {NextAction("caster form")},
                              /*A*/ {NextAction("bear form")},
                              /*C*/ {});
    }

    /// How to do "maul": "melee" when it is not possible.
    static ActionNode* maul([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("maul",
                              /*P*/ {},
                              /*A*/ {NextAction("melee")},
                              /*C*/ {});
    }

    /// How to do "bash": "melee" when it is not possible.
    static ActionNode* bash([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("bash",
                              /*P*/ {},
                              /*A*/ {NextAction("melee")},
                              /*C*/ {});
    }

    /// How to do "swipe (bear)": "melee" when it is not possible.
    static ActionNode* swipe_bear([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("swipe (bear)",
                              /*P*/ {},
                              /*A*/ {NextAction("melee")},
                              /*C*/ {});
    }

    /// How to do "lacerate": "maul" when it is not possible.
    static ActionNode* lacerate([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("lacerate",
                              /*P*/ {},
                              /*A*/ {NextAction("maul")},
                              /*C*/ {});
    }

    /// How to do "growl": nothing before it, and nothing in its place.
    static ActionNode* growl([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("growl",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }
};

BearDruidStrategy::BearDruidStrategy(PlayerbotAI* botAI) : FeralDruidStrategy(botAI)
{
    actionNodeFactories.Add(new BearDruidStrategyActionNodeFactory());
}

std::vector<NextAction> BearDruidStrategy::getDefaultActions()
{
    return {NextAction("maul", 5.2f), NextAction("enrage", 5.1f), NextAction("melee", 5.0f)};
}

void BearDruidStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    FeralDruidStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("bear form", {NextAction("dire bear form", 28.0f)}));
    triggers.push_back(new TriggerNode("medium health", {NextAction("frenzied regeneration", 27.0f)}));
    triggers.push_back(new TriggerNode("mangle (bear)", {NextAction("mangle (bear)", 17.5f)}));
    triggers.push_back(new TriggerNode("faerie fire (feral)", {NextAction("faerie fire (feral)", 17.0f)}));
    triggers.push_back(new TriggerNode("lacerate", {NextAction("lacerate", 16.0f)}));
    triggers.push_back(new TriggerNode("demoralizing roar", {NextAction("demoralizing roar", 15.5f)}));
    triggers.push_back(new TriggerNode("high aoe", {NextAction("challenging roar", 26.5f)}));
    // In cmangos before everything else.
    triggers.push_back(new TriggerNode(
        "lose aggro", {NextAction("growl", ACTION_DISPEL + 5), NextAction("faerie fire (feral)", 25.5f)}));
    triggers.push_back(new TriggerNode("berserk active", {NextAction("mangle (bear)", 25.0f)}));
    triggers.push_back(
        new TriggerNode("medium aoe", {NextAction("demoralizing roar", 24.5f), NextAction("swipe (bear)", 24.0f)}));
    triggers.push_back(new TriggerNode("light aoe", {NextAction("swipe (bear)", 24.0f)}));
    triggers.push_back(new TriggerNode("bash", {NextAction("bash", 42.0f)}));
    triggers.push_back(new TriggerNode("bash on enemy healer", {NextAction("bash on enemy healer", 41.0f)}));
}
