/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ATTACKERSVALUE_H
#define PLAYERBOTS_ATTACKERSVALUE_H

#include "PlayerbotAIConfig.h"
#include "Value.h"

class Group;
class Player;
class PlayerbotAI;
class SpellInfo;
class Unit;

/// All enemies that fight against the bot or its group.
class AttackersValue : public ObjectGuidListCalculatedValue
{
public:
    AttackersValue(PlayerbotAI* botAI) : ObjectGuidListCalculatedValue(botAI, "attackers", 1 * IN_MILLISECONDS) {}

    GuidVector Calculate();
    static bool IsPossibleTarget(Unit* attacker, Player* bot, float range = sPlayerbotAIConfig.SightDistance);
    static bool IsValidTarget(Unit* attacker, Player* bot);
    // Something is between the bot and its target. Trees and other small models do not count, as for a spell. Always
    // false in raids: their scripts send bots behind an object to hide.
    static bool IsOutOfSight(Unit* target, Player* bot);
    static bool IsCrowdControlled(Unit const* unit);
    static bool IsOwnFight(PlayerbotAI* botAI);
    // Tame Beast, and the rods for the quests of a hunter.
    static bool IsTamingSpell(SpellInfo const* spellInfo);

private:
    void AddAttackersOf(Group* group, std::unordered_set<Unit*>& targets);
    void AddAttackersOf(Player* player, std::unordered_set<Unit*>& targets);
    void RemoveNonThreating(std::unordered_set<Unit*>& targets);
    bool hasRealThreat(Unit* attacker);
    bool RunsPast(Unit* attacker);
};

/// Whether more enemies near the bot could join the fight.
class PossibleAddsValue : public BoolCalculatedValue
{
public:
    PossibleAddsValue(PlayerbotAI* botAI, std::string const name = "possible adds") : BoolCalculatedValue(botAI, name)
    {
    }

    bool Calculate() override;
};

/// The enemies that the bot should kill first, for example by order of a player.
class PrioritizedTargetsValue : public ManualSetValue<GuidVector>
{
public:
    PrioritizedTargetsValue(PlayerbotAI* botAI, std::string const name = "prioritized targets")
        : ManualSetValue(botAI, GuidVector(), name)
    {
    }
};

#endif
