/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PRIESTNONCOMBATSTRATEGYACTIONNODEFACTORY_H
#define PLAYERBOTS_PRIESTNONCOMBATSTRATEGYACTIONNODEFACTORY_H

#include "Action.h"
#include "NamedObjectContext.h"

class PlayerbotAI;

/// For the actions of this strategy: what comes before them, and what takes their place.
class PriestNonCombatStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    PriestNonCombatStrategyActionNodeFactory()
    {
        creators["holy nova"] = &holy_nova;
        creators["power word: shield"] = &power_word_shield;
        creators["power word: shield on party"] = &power_word_shield_on_party;
        creators["renew"] = &renew;
        creators["renew on party"] = &renew_on_party;
        creators["greater heal"] = &greater_heal;
        creators["greater heal on party"] = &greater_heal_on_party;
        creators["heal"] = &heal;
        creators["heal on party"] = &heal_on_party;
        creators["lesser heal"] = &lesser_heal;
        creators["lesser heal on party"] = &lesser_heal_on_party;
        creators["flash heal"] = &flash_heal;
        creators["flash heal on party"] = &flash_heal_on_party;
        creators["circle of healing on party"] = &circle_of_healing;
    }

private:
    /// How to do "holy nova": first "remove shadowform".
    static ActionNode* holy_nova([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("holy nova",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "power word: shield": "renew" when it is not possible.
    static ActionNode* power_word_shield([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("power word: shield",
                              /*P*/ {},
                              /*A*/ {NextAction("renew", 50.0f)},
                              /*C*/ {});
    }
    /// How to do "power word: shield on party": "renew on party" when it is not possible.
    static ActionNode* power_word_shield_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("power word: shield on party",
                              /*P*/ {},
                              /*A*/ {NextAction("renew on party", 50.0f)},
                              /*C*/ {});
    }
    /// How to do "renew": first "remove shadowform".
    static ActionNode* renew([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("renew",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "renew on party": first "remove shadowform".
    static ActionNode* renew_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("renew on party",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "greater heal": first "remove shadowform", "heal" when it is not possible.
    static ActionNode* greater_heal([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("greater heal",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {NextAction("heal")},
                              /*C*/ {});
    }
    /// How to do "greater heal on party": "heal on party" when it is not possible.
    static ActionNode* greater_heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("greater heal on party",
                              /*P*/ {},
                              /*A*/ {NextAction("heal on party")},
                              /*C*/ {});
    }
    /// How to do "heal": first "remove shadowform", "lesser heal" when it is not possible.
    static ActionNode* heal([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("heal",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {NextAction("lesser heal")},
                              /*C*/ {});
    }
    /// How to do "heal on party": first "remove shadowform", "lesser heal on party" when it is not possible.
    static ActionNode* heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("heal on party",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {NextAction("lesser heal on party")},
                              /*C*/ {});
    }
    /// How to do "lesser heal": first "remove shadowform".
    static ActionNode* lesser_heal([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("lesser heal",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "lesser heal on party": first "remove shadowform".
    static ActionNode* lesser_heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("lesser heal on party",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "flash heal": first "remove shadowform".
    static ActionNode* flash_heal([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("flash heal",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "flash heal on party": first "remove shadowform".
    static ActionNode* flash_heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("flash heal on party",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "circle of healing on party": first "remove shadowform", "flash heal on party" when it is not
    /// possible.
    static ActionNode* circle_of_healing([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("circle of healing on party",
                              /*P*/ {NextAction("remove shadowform")},
                              // /*A*/ { NextAction("flash heal on party") },
                              /*A*/ {},
                              /*C*/ {});
    }
};

#endif
