/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UsePotionsStrategy.h"

/// Without a healthstone the bot drinks a potion.
class UsePotionsStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    UsePotionsStrategyActionNodeFactory() { creators["healthstone"] = &healthstone; }

private:
    /// How to do "healthstone": "healing potion" when it is not possible.
    static ActionNode* healthstone(PlayerbotAI* /*botAI*/)
    {
        return new ActionNode("healthstone",
                              /*P*/ {},
                              /*A*/ {NextAction("healing potion")},
                              /*C*/ {});
    }
};

UsePotionsStrategy::UsePotionsStrategy(PlayerbotAI* botAI) : Strategy(botAI)
{
    actionNodeFactories.Add(new UsePotionsStrategyActionNodeFactory());
}

void UsePotionsStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    Strategy::InitTriggers(triggers);

    // Before the other emergency actions: it takes no time and no global cooldown. In cmangos the potions belong to the
    // reactions, which do not wait for the other actions either.
    triggers.push_back(new TriggerNode("critical health", {NextAction("healthstone", ACTION_EMERGENCY + 3)}));
    triggers.push_back(new TriggerNode("low health", {NextAction("use bandage", ACTION_EMERGENCY - 1)}));
    triggers.push_back(new TriggerNode("medium mana", {NextAction("mana potion", ACTION_EMERGENCY)}));
    triggers.push_back(new TriggerNode("low mana", {NextAction("dark rune", ACTION_HIGH)}));
    triggers.push_back(new TriggerNode("poison disease bleed", {NextAction("anti-venom", ACTION_DISPEL)}));
    triggers.push_back(new TriggerNode("often", {NextAction("armor potion", ACTION_EMERGENCY - 2)}));
}

void ExplosivesStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    // Before the attacks of the class: they take no global cooldown.
    triggers.push_back(new TriggerNode(
        "medium aoe", {NextAction("sapper charge", ACTION_HIGH + 10), NextAction("throw bomb", ACTION_HIGH + 9)}));
    triggers.push_back(new TriggerNode("grenade interrupt", {NextAction("throw grenade", ACTION_INTERRUPT - 1)}));
}
