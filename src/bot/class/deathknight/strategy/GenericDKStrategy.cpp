/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericDKStrategy.h"
#include "DKAiObjectContext.h"
#include "Playerbots.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class GenericDKStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    GenericDKStrategyActionNodeFactory()
    {
        creators["anti-magic zone"] = &anti_magic_zone;
        creators["death grip"] = &death_grip;
    }

private:
    /// How to do "death grip": "icy touch" when it is not possible.
    static ActionNode* death_grip([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("death grip",
                              /*P*/ {},
                              /*A*/ {NextAction("icy touch")},
                              /*C*/ {});
    }

    /// How to do "anti-magic zone": "anti-magic shell" when it is not possible.
    static ActionNode* anti_magic_zone([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("anti-magic zone",
                              /*P*/ {},
                              /*A*/ {NextAction("anti-magic shell")},
                              /*C*/ {});
    }
};

GenericDKStrategy::GenericDKStrategy(PlayerbotAI* botAI) : MeleeCombatStrategy(botAI)
{
    actionNodeFactories.Add(new GenericDKStrategyActionNodeFactory());
}

void GenericDKStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    MeleeCombatStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("mind freeze", {NextAction("mind freeze", ACTION_HIGH + 1)}));
    // Mind Freeze is for melee range and has a short cooldown, so it comes first.
    triggers.push_back(new TriggerNode("strangulate", {NextAction("strangulate", ACTION_HIGH + 0.95f)}));
    triggers.push_back(new TriggerNode("strangulate on enemy healer",
                                       {NextAction("strangulate on enemy healer", ACTION_HIGH + 0.95f)}));
    // When Mind Freeze is not ready or the spell cannot be interrupted.
    triggers.push_back(new TriggerNode("anti-magic shell", {NextAction("anti-magic shell", ACTION_HIGH + 0.9f)}));
    triggers.push_back(
        new TriggerNode("mind freeze on enemy healer", {NextAction("mind freeze on enemy healer", ACTION_HIGH + 1)}));
    triggers.push_back(new TriggerNode("death grip", {NextAction("death grip", ACTION_HIGH + 3)}));
    triggers.push_back(new TriggerNode("chains of ice", {NextAction("chains of ice", ACTION_HIGH + 2.5f)}));
    triggers.push_back(new TriggerNode("horn of winter", {NextAction("horn of winter", ACTION_NORMAL + 1)}));
    triggers.push_back(new TriggerNode("fear charm sleep", {NextAction("lichborne", ACTION_EMERGENCY + 1)}));
    triggers.push_back(new TriggerNode("raise ally", {NextAction("raise ally", ACTION_HIGH + 8)}));
    triggers.push_back(new TriggerNode(
        "critical health", {NextAction("raise dead", ACTION_HIGH + 6), NextAction("death pact", ACTION_HIGH + 5)}));

    triggers.push_back(new TriggerNode(
        "low health", {NextAction("icebound fortitude", ACTION_HIGH + 5), NextAction("rune tap", ACTION_HIGH + 4)}));
    triggers.push_back(new TriggerNode(
        "medium aoe", {NextAction("death and decay", ACTION_HIGH + 9), NextAction("pestilence", ACTION_NORMAL + 4),
                       NextAction("blood boil", ACTION_NORMAL + 3)}));
    triggers.push_back(new TriggerNode("pestilence glyph", {NextAction("pestilence", ACTION_HIGH + 9)}));
    triggers.push_back(new TriggerNode("no rune", {NextAction("empower rune weapon", ACTION_HIGH + 1)}));
}
