/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "Strategy.h"
#include "Playerbots.h"

/// What to do in place of a common action that is not possible.
class ActionNodeFactoryInternal : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    ActionNodeFactoryInternal()
    {
        creators["melee"] = &melee;
        creators["healthstone"] = &healthstone;
        creators["be near"] = &follow_master_random;
        creators["attack anything"] = &attack_anything;
        creators["move random"] = &move_random;
        creators["move to loot"] = &move_to_loot;
        creators["eat"] = &eat;
        creators["drink"] = &drink;
        creators["mana potion"] = &mana_potion;
        creators["healing potion"] = &healing_potion;
    }

private:
    /// How to do "melee": nothing before it, and nothing in its place.
    static ActionNode* melee([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("melee",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "healthstone": "healing potion" when it is not possible.
    static ActionNode* healthstone([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("healthstone",
                              /*P*/ {},
                              /*A*/ {NextAction("healing potion")},
                              /*C*/ {});
    }

    /// How to do "be near": "follow" when it is not possible.
    static ActionNode* follow_master_random([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("be near",
                              /*P*/ {},
                              /*A*/ {NextAction("follow")},
                              /*C*/ {});
    }

    /// How to do "attack anything": nothing before it, and nothing in its place.
    static ActionNode* attack_anything([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("attack anything",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "move random": nothing before it, and nothing in its place.
    static ActionNode* move_random([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("move random",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "move to loot": nothing before it, and nothing in its place.
    static ActionNode* move_to_loot([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("move to loot",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "eat": nothing before it, and nothing in its place.
    static ActionNode* eat([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("eat",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "drink": nothing before it, and nothing in its place.
    static ActionNode* drink([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("drink",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "mana potion": nothing before it, and nothing in its place.
    static ActionNode* mana_potion([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("mana potion",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }

    /// How to do "healing potion": "eat" when it is not possible.
    static ActionNode* healing_potion([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("healing potion",
                              /*P*/ {},
                              /*A*/ {NextAction("eat")},
                              /*C*/ {});
    }
};

Strategy::Strategy(PlayerbotAI* botAI) : PlayerbotAIAware(botAI)
{
    actionNodeFactories.Add(new ActionNodeFactoryInternal());
}

ActionNode* Strategy::GetAction(std::string const name)
{
    return actionNodeFactories.GetContextObject(name, botAI);
}
