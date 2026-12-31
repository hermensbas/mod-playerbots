/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericShamanStrategy.h"
#include "AiFactory.h"
#include "Playerbots.h"
#include "Strategy.h"

/// For the actions of this strategy: what comes before them, and what takes their place.
class GenericShamanStrategyActionNodeFactory : public NamedObjectFactory<ActionNode>
{
public:
    /// Fills the list of names.
    GenericShamanStrategyActionNodeFactory()
    {
        creators["totem of wrath"] = &totem_of_wrath;
        creators["flametongue totem"] = &flametongue_totem;
        creators["magma totem"] = &magma_totem;
        creators["strength of earth totem"] = &strength_of_earth_totem;
        creators["cleansing totem"] = &cleansing_totem;
        creators["wrath of air totem"] = &wrath_of_air_totem;
        creators["windfury totem"] = &windfury_totem;
        creators["water shield"] = &water_shield;
        creators["cleanse spirit"] = &cleanse_spirit;
        creators["cleanse spirit poison on party"] = &cleanse_spirit_poison_on_party;
        creators["cleanse spirit disease on party"] = &cleanse_spirit_disease_on_party;
    }

private:
    /// How to do "water shield": "lightning shield" when it is not possible.
    /// Water Shield comes at level 20.
    static ActionNode* water_shield([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("water shield",
                              /*P*/ {},
                              /*A*/ {NextAction("lightning shield")},
                              /*C*/ {});
    }
    // Passthrough totems are set up so lower level shamans will still cast totems.
    // Totem of Wrath -> Flametongue Totem -> Searing Totem
    // Magma Totem -> Searing Totem
    // Strength of Earth Totem -> Stoneskin Totem
    // Cleansing Totem -> Mana Spring Totem
    // Wrath of Air Totem -> Windfury Totem -> Grounding Totem

    /// How to do "totem of wrath": "flametongue totem" when it is not possible.
    static ActionNode* totem_of_wrath([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("totem of wrath",
                              /*P*/ {},
                              /*A*/ {NextAction("flametongue totem")},
                              /*C*/ {});
    }
    /// How to do "flametongue totem": "searing totem" when it is not possible.
    static ActionNode* flametongue_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("flametongue totem",
                              /*P*/ {},
                              /*A*/ {NextAction("searing totem")},
                              /*C*/ {});
    }
    /// How to do "magma totem": "searing totem" when it is not possible.
    static ActionNode* magma_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("magma totem",
                              /*P*/ {},
                              /*A*/ {NextAction("searing totem")},
                              /*C*/ {});
    }
    /// How to do "strength of earth totem": "stoneskin totem" when it is not possible.
    static ActionNode* strength_of_earth_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("strength of earth totem",
                              /*P*/ {},
                              /*A*/ {NextAction("stoneskin totem")},
                              /*C*/ {});
    }
    /// How to do "cleansing totem": "mana spring totem" when it is not possible.
    static ActionNode* cleansing_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("cleansing totem",
                              /*P*/ {},
                              /*A*/ {NextAction("mana spring totem")},
                              /*C*/ {});
    }
    /// How to do "wrath of air totem": "windfury totem" when it is not possible.
    static ActionNode* wrath_of_air_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("wrath of air totem",
                              /*P*/ {},
                              /*A*/ {NextAction("windfury totem")},
                              /*C*/ {});
    }
    /// How to do "windfury totem": "grounding totem" when it is not possible.
    static ActionNode* windfury_totem([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("windfury totem",
                              /*P*/ {},
                              /*A*/ {NextAction("grounding totem")},
                              /*C*/ {});
    }
    /// How to do "cleanse spirit": "cure toxins" when it is not possible.
    static ActionNode* cleanse_spirit([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("cleanse spirit",
                              /*P*/ {},
                              /*A*/ {NextAction("cure toxins")},
                              /*C*/ {});
    }
    /// How to do "cleanse spirit poison on party": "cure toxins poison on party" when it is not possible.
    static ActionNode* cleanse_spirit_poison_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("cleanse spirit poison on party",
                              /*P*/ {},
                              /*A*/ {NextAction("cure toxins poison on party")},
                              /*C*/ {});
    }
    /// How to do "cleanse spirit disease on party": "cure toxins disease on party" when it is not possible.
    static ActionNode* cleanse_spirit_disease_on_party([[maybe_unused]] PlayerbotAI* botAI)
    {
        return new ActionNode("cleanse spirit disease on party",
                              /*P*/ {},
                              /*A*/ {NextAction("cure toxins disease on party")},
                              /*C*/ {});
    }
};

GenericShamanStrategy::GenericShamanStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI)
{
    actionNodeFactories.Add(new GenericShamanStrategyActionNodeFactory());
}

void GenericShamanStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    CombatStrategy::InitTriggers(triggers);

    // From cmangos: with the flag it cannot ride a mount.
    triggers.push_back(new TriggerNode("player has flag", {NextAction("ghost wolf", ACTION_EMERGENCY + 1.5f)}));
    triggers.push_back(
        new TriggerNode("fast form without flag", {NextAction("cancel ghost wolf", ACTION_EMERGENCY + 1.5f)}));

    triggers.push_back(new TriggerNode("wind shear", {
                                                         NextAction("wind shear", 23.0f),
                                                     }));
    triggers.push_back(
        new TriggerNode("wind shear on enemy healer", {
                                                          NextAction("wind shear on enemy healer", 23.0f),
                                                      }));
    triggers.push_back(new TriggerNode("purge", {
                                                    NextAction("purge", ACTION_DISPEL),
                                                }));
    triggers.push_back(new TriggerNode("new pet", {
                                                      NextAction("set pet stance", 65.0f),
                                                      NextAction("toggle pet spell", 65.0f),
                                                  }));
    triggers.push_back(new TriggerNode("has pet", {
                                                      NextAction("toggle pet spell", 60.0f),
                                                  }));
}

void ShamanCureStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("cleanse spirit poison", {
                                                                    NextAction("cleanse spirit", 24.0f),
                                                                }));
    triggers.push_back(
        new TriggerNode("party member cleanse spirit poison", {
                                                                  NextAction("cleanse spirit poison on party", 23.0f),
                                                              }));
    triggers.push_back(new TriggerNode("cleanse spirit disease", {
                                                                     NextAction("cleanse spirit", 24.0f),
                                                                 }));
    triggers.push_back(
        new TriggerNode("party member cleanse spirit disease", {
                                                                   NextAction("cleanse spirit disease on party", 23.0f),
                                                               }));
    triggers.push_back(new TriggerNode("cleanse spirit curse", {
                                                                   NextAction("cleanse spirit", 24.0f),
                                                               }));
    triggers.push_back(
        new TriggerNode("party member cleanse spirit curse", {
                                                                 NextAction("cleanse spirit curse on party", 23.0f),
                                                             }));
}

void ShamanCcStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("hex", {NextAction("hex", 30.0f)}));
}

void ShamanBoostStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("heroism", {
                                                      NextAction("heroism", 30.0f),
                                                  }));
    triggers.push_back(new TriggerNode("bloodlust", {
                                                        NextAction("bloodlust", 30.0f),
                                                    }));

    Player* bot = botAI->GetBot();
    int tab = AiFactory::GetPlayerSpecTab(bot);

    if (tab == SHAMAN_TAB_ELEMENTAL)
    {
        triggers.push_back(new TriggerNode("fire elemental totem", {
                                                                       NextAction("fire elemental totem", 23.0f),
                                                                   }));
    }
    else if (tab == SHAMAN_TAB_ENHANCEMENT)
    {
        triggers.push_back(new TriggerNode("fire elemental totem", {
                                                                       NextAction("fire elemental totem melee", 24.0f),
                                                                   }));
    }
}

void ShamanAoeStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    Player* bot = botAI->GetBot();
    int tab = AiFactory::GetPlayerSpecTab(bot);

    if (tab == SHAMAN_TAB_ELEMENTAL)
    {
        triggers.push_back(new TriggerNode("medium aoe", {
                                                             NextAction("fire nova", 23.0f),
                                                         }));
        triggers.push_back(new TriggerNode("chain lightning no cd", {
                                                                        NextAction("chain lightning", 5.6f),
                                                                    }));
    }
    else if (tab == SHAMAN_TAB_ENHANCEMENT)
    {
        triggers.push_back(new TriggerNode("medium aoe", {
                                                             NextAction("fire nova", 23.0f),
                                                         }));
        triggers.push_back(
            new TriggerNode("maelstrom weapon 5 and medium aoe", {
                                                                     NextAction("chain lightning", 22.0f),
                                                                 }));
        triggers.push_back(
            new TriggerNode("maelstrom weapon 4 and medium aoe", {
                                                                     NextAction("chain lightning", 21.0f),
                                                                 }));
        triggers.push_back(new TriggerNode("enemy within melee", {
                                                                     NextAction("fire nova", 5.1f),
                                                                 }));
    }
    // Resto AoE handled by "Healer DPS" Strategy
}
