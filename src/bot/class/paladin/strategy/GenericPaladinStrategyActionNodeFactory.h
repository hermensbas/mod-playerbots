/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICPALADINSTRATEGYACTIONNODEFACTORY_H
#define PLAYERBOTS_GENERICPALADINSTRATEGYACTIONNODEFACTORY_H

#include "Action.h"
#include "NamedObjectContext.h"

class PlayerbotAI;

/// For the actions of this strategy: what comes before them, and what takes their place.
class GenericPaladinStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    GenericPaladinStrategyActionNodeFactory()
    {
        creators["cleanse poison"] = &cleanse_poison;
        creators["cleanse disease"] = &cleanse_disease;
        creators["cleanse poison on party"] = &cleanse_poison_on_party;
        creators["cleanse disease on party"] = &cleanse_disease_on_party;
        creators["seal of corruption"] = &seal_of_corruption;
        creators["seal of vengeance"] = &seal_of_vengeance;
        creators["seal of command"] = &seal_of_command;
        creators["seal of wisdom"] = &seal_of_wisdom;
        creators["hand of reckoning"] = &hand_of_reckoning;
        creators["judgement of wisdom"] = &judgement_of_wisdom;
        creators["divine shield"] = &divine_shield;
        creators["flash of light"] = &flash_of_light;
        creators["flash of light on party"] = &flash_of_light_on_party;
        creators["retribution aura"] = &retribution_aura;
        creators["concentration aura"] = &concentration_aura;
        creators["taunt spell"] = &hand_of_reckoning;
        creators["righteous defense"] = &righteous_defense;
        creators["avenger's shield"] = &avengers_shield;
        creators["divine sacrifice"] = &divine_sacrifice;
    }

private:
    /// How to do "retribution aura": "devotion aura" when it is not possible.
    static ActionNode* retribution_aura(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("retribution aura",
                              /*P*/ {},
                              /*A*/ {NextAction("devotion aura")},
                              /*C*/ {});
    }
    /// How to do "concentration aura": "devotion aura" when it is not possible.
    /// Before level 22
    static ActionNode* concentration_aura(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("concentration aura",
                              /*P*/ {},
                              /*A*/ {NextAction("devotion aura")},
                              /*C*/ {});
    }
    /// How to do "cleanse poison": "purify poison" when it is not possible.
    static ActionNode* cleanse_poison(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("cleanse poison",
                              /*P*/ {},
                              /*A*/ {NextAction("purify poison")},
                              /*C*/ {});
    }
    /// How to do "cleanse disease": "purify disease" when it is not possible.
    static ActionNode* cleanse_disease(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("cleanse disease",
                              /*P*/ {},
                              /*A*/ {NextAction("purify disease")},
                              /*C*/ {});
    }
    /// How to do "cleanse poison on party": "purify poison on party" when it is not possible.
    static ActionNode* cleanse_poison_on_party(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("cleanse poison on party",
                              /*P*/ {},
                              /*A*/ {NextAction("purify poison on party")},
                              /*C*/ {});
    }
    /// How to do "cleanse disease on party": "purify disease on party" when it is not possible.
    static ActionNode* cleanse_disease_on_party(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("cleanse disease on party",
                              /*P*/ {},
                              /*A*/ {NextAction("purify disease on party")},
                              /*C*/ {});
    }
    /// How to do "seal of corruption": "seal of vengeance" when it is not possible.
    static ActionNode* seal_of_corruption(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("seal of corruption",
                              /*P*/ {},
                              /*A*/ {NextAction("seal of vengeance")},
                              /*C*/ {});
    }
    /// How to do "seal of vengeance": "seal of command" when it is not possible.
    static ActionNode* seal_of_vengeance(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("seal of vengeance",
                              /*P*/ {},
                              /*A*/ {NextAction("seal of command")},
                              /*C*/ {});
    }
    /// How to do "seal of command": "seal of righteousness" when it is not possible.
    static ActionNode* seal_of_command(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("seal of command",
                              /*P*/ {},
                              /*A*/ {NextAction("seal of righteousness")},
                              /*C*/ {});
    }
    /// How to do "seal of wisdom": "seal of corruption" when it is not possible.
    static ActionNode* seal_of_wisdom(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("seal of wisdom",
                              /*P*/ {},
                              /*A*/ {NextAction("seal of corruption")},
                              /*C*/ {});
    }
    /// How to do "hand of reckoning": "righteous defense" when it is not possible.
    static ActionNode* hand_of_reckoning(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("hand of reckoning",
                              /*P*/ {},
                              /*A*/ {NextAction("righteous defense")},
                              /*C*/ {});
    }
    /// How to do "righteous defense": "avenger's shield" when it is not possible.
    static ActionNode* righteous_defense(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("righteous defense",
                              /*P*/ {},
                              /*A*/ {NextAction("avenger's shield")},
                              /*C*/ {});
    }
    /// How to do "avenger's shield": "judgement of wisdom" when it is not possible.
    static ActionNode* avengers_shield(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("avenger's shield",
                              /*P*/ {},
                              /*A*/ {NextAction("judgement of wisdom")},
                              /*C*/ {});
    }
    /// How to do "divine sacrifice": "cancel divine sacrifice" after it.
    static ActionNode* divine_sacrifice(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("divine sacrifice",
                              /*P*/ {},
                              /*A*/ {},
                              /*C*/ {NextAction("cancel divine sacrifice")});
    }
    /// How to do "judgement of wisdom": "judgement of light" when it is not possible.
    static ActionNode* judgement_of_wisdom(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("judgement of wisdom",
                              /*P*/ {},
                              /*A*/ {NextAction("judgement of light")},
                              /*C*/ {});
    }
    /// How to do "divine shield": "divine protection" when it is not possible.
    static ActionNode* divine_shield(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("divine shield",
                              /*P*/ {},
                              /*A*/ {NextAction("divine protection")},
                              /*C*/ {});
    }
    /// How to do "flash of light": "holy light" when it is not possible.
    static ActionNode* flash_of_light(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("flash of light",
                              /*P*/ {},
                              /*A*/ {NextAction("holy light")},
                              /*C*/ {});
    }
    /// How to do "flash of light on party": "holy light on party" when it is not possible.
    static ActionNode* flash_of_light_on_party(PlayerbotAI* /* botAI */)
    {
        return new ActionNode("flash of light on party",
                              /*P*/ {},
                              /*A*/ {NextAction("holy light on party")},
                              /*C*/ {});
    }
};

#endif
