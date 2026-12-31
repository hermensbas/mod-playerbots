/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "FrostDKStrategy.h"
#include "Playerbots.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class FrostDKStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    FrostDKStrategyActionNodeFactory()
    {
        creators["icy touch"] = &icy_touch;
        creators["obliterate"] = &obliterate;
        creators["howling blast"] = &howling_blast;
        creators["frost strike"] = &frost_strike;
        creators["rune strike"] = &rune_strike;
        creators["unbreakable armor"] = &unbreakable_armor;
    }

private:
    /// How to do "icy touch": first "blood presence".
    static ActionNode* icy_touch([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("icy touch",
                              /*P*/ {NextAction("blood presence")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "obliterate": first "blood presence".
    static ActionNode* obliterate([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("obliterate",
                              /*P*/ {NextAction("blood presence")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "rune strike": first "blood presence", "melee" when it is not possible.
    static ActionNode* rune_strike([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("rune strike",
                              /*P*/ {NextAction("blood presence")},
                              /*A*/ {NextAction("melee")},
                              /*C*/ {});
    }

    /// How to do "frost strike": first "blood presence".
    static ActionNode* frost_strike([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("frost strike",
                              /*P*/ {NextAction("blood presence")},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "howling blast": first "blood presence".
    static ActionNode* howling_blast([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("howling blast",
                              /*P*/ {NextAction("blood presence")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "unbreakable armor": first "blood tap".
    static ActionNode* unbreakable_armor([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("unbreakable armor",
                              /*P*/ {NextAction("blood tap")},
                              /*A*/ {},
                              /*C*/ {});
    }
};

FrostDKStrategy::FrostDKStrategy(PlayerbotAI* botAI) : GenericDKStrategy(botAI)
{
    actionNodeFactories.Add(new FrostDKStrategyActionNodeFactory());
}

std::vector<NextAction> FrostDKStrategy::getDefaultActions()
{
    return {NextAction("obliterate", ACTION_DEFAULT + 0.7f), NextAction("frost strike", ACTION_DEFAULT + 0.4f),
            NextAction("horn of winter", ACTION_DEFAULT + 0.1f), NextAction("melee", ACTION_DEFAULT)};
}

void FrostDKStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    GenericDKStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("hungering cold", {NextAction("hungering cold", ACTION_HIGH + 6)}));
    // The next Obliterate is a critical hit.
    triggers.push_back(new TriggerNode("deathchill", {NextAction("deathchill", ACTION_DEFAULT + 0.8f)}));

    triggers.push_back(new TriggerNode("unbreakable armor", {NextAction("unbreakable armor", ACTION_DEFAULT + 0.6f)}));

    triggers.push_back(new TriggerNode("freezing fog", {NextAction("howling blast", ACTION_DEFAULT + 0.5f)}));

    triggers.push_back(new TriggerNode("high blood rune", {NextAction("blood strike", ACTION_DEFAULT + 0.2f)}));

    triggers.push_back(new TriggerNode("army of the dead", {NextAction("army of the dead", ACTION_HIGH + 6)}));

    triggers.push_back(new TriggerNode("icy touch", {NextAction("icy touch", ACTION_HIGH + 2)}));
    triggers.push_back(new TriggerNode("plague strike", {NextAction("plague strike", ACTION_HIGH + 2)}));
}

void FrostDKAoeStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("medium aoe", {NextAction("howling blast", ACTION_HIGH + 4)}));
}
