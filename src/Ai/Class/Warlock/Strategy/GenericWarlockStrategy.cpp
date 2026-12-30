/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GenericWarlockStrategy.h"

GenericWarlockStrategy::GenericWarlockStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI)
{
    // No custom ActionNodeFactory needed
}

std::vector<NextAction> GenericWarlockStrategy::getDefaultActions()
{
    return {};
}

void GenericWarlockStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    CombatStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("health funnel", { NextAction("health funnel", ACTION_HIGH + 9) }));
    triggers.push_back(
        new TriggerNode(
            "low mana",
            {
                NextAction("life tap", 95.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "medium threat",
            {
                NextAction("soulshatter", 55.0f)
            }
        )
    );
    // From cmangos
    triggers.push_back(new TriggerNode("low mana", { NextAction("dark pact", ACTION_HIGH + 2) }));
    // Before Life Tap (5.1), which takes health.
    triggers.push_back(new TriggerNode("dark pact", { NextAction("dark pact", 5.15f) }));
    triggers.push_back(
        new TriggerNode(
            "spell lock",
            {
                NextAction("spell lock", 40.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "shadow ward",
            {
                NextAction("shadow ward", 39.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "no soul shard",
            {
                NextAction("create soul shard", 60.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "drain soul for shard",
            {
                NextAction("drain soul", ACTION_HIGH + 8.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "too many soul shards",
            {
                NextAction("destroy soul shard", 60.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "devour magic purge",
            {
                NextAction("devour magic purge", 50.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "devour magic cleanse",
            {
                NextAction("devour magic cleanse", 50.0f)
            }
        )
    );
}

// ===== AoE Strategy, 3+ enemies =====

void AoEWarlockStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "medium aoe",
            {
                NextAction("immolation aura", 26.0f),
                NextAction("shadowfury", 23.0f),
                NextAction("shadowflame", 22.5f),
                NextAction("seed of corruption on attacker", 22.0f),
                NextAction("seed of corruption", 21.5f),
                NextAction("rain of fire", 21.0f)
            }
        )
    );

    triggers.push_back(
        new TriggerNode("rain of fire channel check",
            {
                NextAction("cancel channel", 21.5f)
            }
        )
    );
}

void WarlockBoostStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(new TriggerNode("inferno", { NextAction("inferno", ACTION_HIGH) }));
}

void WarlockPetStrategy::InitTriggers(std::vector<TriggerNode*>& /*triggers*/)
{
    // Placeholder for future pet triggers
}

void WarlockCcStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    // As in cmangos: to stop a spell.
    triggers.push_back(new TriggerNode("death coil", { NextAction("death coil", ACTION_INTERRUPT + 2) }));
    triggers.push_back(new TriggerNode("shadowfury", { NextAction("shadowfury", ACTION_INTERRUPT) }));
    triggers.push_back(
        new TriggerNode(
            "banish",
            {
                NextAction("banish on cc", 33.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "fear",
            {
                NextAction("fear on cc", 32.0f)
            }
        )
    );
    // From cmangos, here only against players: a creature that runs away brings others back.
    triggers.push_back(
        new TriggerNode(
            "enemy player ten yards",
            {
                NextAction("howl of terror", ACTION_INTERRUPT)
            }
        )
    );
    // cmangos WarlockCcStrategy and WarlockCcPvpStrategy
    triggers.push_back(
        new TriggerNode("spell lock on enemy healer", { NextAction("spell lock on enemy healer", ACTION_INTERRUPT + 7) }));
    triggers.push_back(
        new TriggerNode("death coil on enemy healer", { NextAction("death coil on enemy healer", ACTION_INTERRUPT + 4) }));
    triggers.push_back(
        new TriggerNode("death coil on enemy player", { NextAction("death coil on snare target", ACTION_INTERRUPT + 3) }));
    triggers.push_back(new TriggerNode("fear pvp", { NextAction("fear", ACTION_INTERRUPT + 1) }));
    triggers.push_back(
        new TriggerNode("shadowfury on enemy player", { NextAction("shadowfury on snare target", ACTION_INTERRUPT) }));
}

// Combat strategy for using Curse of Agony
// Enabled by default for the Affliction spec
// To enable, type "co +curse of agony"
// To disable, type "co -curse of agony"
void WarlockCurseOfAgonyStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of agony on attacker",
            {
                NextAction("curse of agony on attacker", 18.5f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "curse of agony",
            {
                NextAction("curse of agony", 17.0f)
            }
        )
    );
}

// Combat strategy for using Curse of the Elements
// Enabled by default for the Destruction spec
// To enable, type "co +curse of elements"
// To disable, type "co -curse of elements"
void WarlockCurseOfTheElementsStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of the elements",
            {
                NextAction("curse of the elements", 29.0f)
            }
        )
    );
    triggers.push_back(new TriggerNode("other curse", { NextAction("curse of agony", 28.5f) }));
}

// Combat strategy for using Curse of Doom
// Disabled by default
// To enable, type "co +curse of doom"
// To disable, type "co -curse of doom"
void WarlockCurseOfDoomStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of doom",
            {
                NextAction("curse of doom", 29.0f)
            }
        )
    );
}

// Combat strategy for using Curse of Exhaustion
// Disabled by default
// To enable, type "co +curse of exhaustion"
// To disable, type "co -curse of exhaustion"
void WarlockCurseOfExhaustionStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of exhaustion",
            {
                NextAction("curse of exhaustion", 29.0f)
            }
        )
    );
}

// Combat strategy for using Curse of Tongues
// Disabled by default
// To enable, type "co +curse of tongues"
// To disable, type "co -curse of tongues"
void WarlockCurseOfTonguesStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of tongues",
            {
                NextAction("curse of tongues", 29.0f)
            }
        )
    );
}

// Combat strategy for using Curse of Weakness
// Disabled by default
// To enable, type "co +curse of weakness"
// To disable, type "co -curse of weakness"
void WarlockCurseOfWeaknessStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "curse of weakness",
            {
                NextAction("curse of weakness", 29.0f)
            }
        )
    );
}
