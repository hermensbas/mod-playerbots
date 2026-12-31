/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AssassinationRogueStrategy.h"
#include "Playerbots.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class AssassinationRogueStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    AssassinationRogueStrategyActionNodeFactory()
    {
        creators["mutilate"] = &mutilate;
        creators["envenom"] = &envenom;
        creators["backstab"] = &backstab;
    }

private:
    /// How to do "mutilate": "backstab" when it is not possible.
    static ActionNode* mutilate([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("mutilate",
                              /*P*/ {},
                              /*A*/ {NextAction("backstab")},
                              /*C*/ {});
    }
    /// How to do "envenom": "eviscerate" when it is not possible.
    static ActionNode* envenom([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("envenom",
                              /*P*/ {},
                              /*A*/ {NextAction("eviscerate")},
                              /*C*/ {});
    }
    /// How to do "backstab": "sinister strike" when it is not possible.
    static ActionNode* backstab([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("backstab",
                              /*P*/ {},
                              /*A*/ {NextAction("sinister strike")},
                              /*C*/ {});
    }
};

AssassinationRogueStrategy::AssassinationRogueStrategy(PlayerbotAI* botAI) : GenericRogueStrategy(botAI)
{
    actionNodeFactories.Add(new AssassinationRogueStrategyActionNodeFactory());
}

std::vector<NextAction> AssassinationRogueStrategy::getDefaultActions()
{
    return {NextAction("melee", ACTION_DEFAULT)};
}

void AssassinationRogueStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    GenericRogueStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode(
        "high energy available", {
                                     NextAction("garrote", ACTION_HIGH + 7), NextAction("ambush", ACTION_HIGH + 6),
                                     NextAction("cheap shot", ACTION_HIGH + 5.9f)  // from the front
                                 }));

    triggers.push_back(new TriggerNode("hunger for blood", {
                                                               NextAction("hunger for blood", ACTION_HIGH + 6),
                                                           }));

    triggers.push_back(new TriggerNode("slice and dice", {
                                                             NextAction("slice and dice", ACTION_HIGH + 5),
                                                         }));

    triggers.push_back(new TriggerNode("rupture for hunger", {NextAction("rupture", ACTION_HIGH + 4)}));

    triggers.push_back(new TriggerNode("combo points 4 available", {NextAction("cold blood", ACTION_HIGH + 6),
                                                                    NextAction("envenom", ACTION_HIGH + 5)}));

    triggers.push_back(
        new TriggerNode("target with combo points almost dead", {NextAction("envenom", ACTION_HIGH + 4)}));

    triggers.push_back(new TriggerNode("expose armor", {
                                                           NextAction("expose armor", ACTION_HIGH + 3),
                                                       }));

    triggers.push_back(new TriggerNode("high energy available", {NextAction("mutilate", ACTION_NORMAL + 3)}));
}
