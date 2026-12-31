/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICPRIESTSTRATEGYACTIONNODEFACTORY_H
#define PLAYERBOTS_GENERICPRIESTSTRATEGYACTIONNODEFACTORY_H

#include "Action.h"
#include "NamedObjectContext.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class GenericPriestStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    GenericPriestStrategyActionNodeFactory()
    {
        creators["inner fire"] = &inner_fire;
        creators["holy nova"] = &holy_nova;
        creators["power word: fortitude on party"] = &power_word_fortitude_on_party;
        creators["divine spirit on party"] = &divine_spirit_on_party;
        creators["power word: shield"] = &power_word_shield;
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
        creators["psychic scream"] = &psychic_scream;
    }

private:
    /// How to do "inner fire": nothing before it, and nothing in its place.
    static ActionNode* inner_fire([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("inner fire",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "holy nova": first "remove shadowform".
    static ActionNode* holy_nova([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("holy nova",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "power word: fortitude on party": nothing before it, and nothing in its place.
    static ActionNode* power_word_fortitude_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("power word: fortitude on party",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "divine spirit on party": nothing before it, and nothing in its place.
    static ActionNode* divine_spirit_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("divine spirit on party",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "power word: shield": "renew" when it is not possible.
    static ActionNode* power_word_shield([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("power word: shield",
                              /*P*/ {},
                              // /*A*/ { NextAction("renew", 50.0f) },
                              /*A*/ {},
                              /*C*/ {});
    }
    /// How to do "power word: shield on party": nothing before it, and nothing in its place.
    static ActionNode* power_word_shield_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("power word: shield on party",
                              /*P*/ {},
                              /*A*/ {},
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
    /// How to do "greater heal on party": first "remove shadowform", "heal on party" when it is not possible.
    static ActionNode* greater_heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("greater heal on party",
                              /*P*/ {NextAction("remove shadowform")},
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
    /// How to do "flash heal": first "remove shadowform", "greater heal" when it is not possible.
    static ActionNode* flash_heal([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("flash heal",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {NextAction("greater heal")},
                              /*C*/ {});
    }
    /// How to do "flash heal on party": first "remove shadowform", "greater heal on party" when it is not possible.
    static ActionNode* flash_heal_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("flash heal on party",
                              /*P*/ {NextAction("remove shadowform")},
                              /*A*/ {NextAction("greater heal on party")},
                              /*C*/ {});
    }
    /// How to do "psychic scream": "fade" when it is not possible.
    static ActionNode* psychic_scream([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("psychic scream",
                              /*P*/ {},
                              /*A*/ {NextAction("fade")},
                              /*C*/ {});
    }
};

/// For the actions of this strategy: what comes before them, and what takes their place.
class CurePriestStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    CurePriestStrategyActionNodeFactory()
    {
        creators["abolish disease"] = &abolish_disease;
        creators["abolish disease on party"] = &abolish_disease_on_party;
    }

private:
    /// How to do "abolish disease": "cure disease" when it is not possible.
    static ActionNode* abolish_disease([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("abolish disease",
                              /*P*/ {},
                              /*A*/ {NextAction("cure disease")},
                              /*C*/ {});
    }

    /// How to do "abolish disease on party": "cure disease on party" when it is not possible.
    static ActionNode* abolish_disease_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("abolish disease on party",
                              /*P*/ {},
                              /*A*/ {NextAction("cure disease on party")},
                              /*C*/ {});
    }
};

#endif
