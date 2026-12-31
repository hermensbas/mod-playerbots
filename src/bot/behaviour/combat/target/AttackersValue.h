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
    /// The value "attackers" of a bot, looked up again after 1 second.
    AttackersValue(PlayerbotAI* botAI) : ObjectGuidListCalculatedValue(botAI, "attackers", 1 * IN_MILLISECONDS) {}

    /// Empty for a paused bot.
    GuidVector Calculate();
    /// May the bot fight this one: an enemy, alive, near, and not of somebody else?
    static bool IsPossibleTarget(Unit* attacker, Player* bot, float range = sPlayerbotAIConfig.SightDistance);
    /// The same, and does the bot see it?
    static bool IsValidTarget(Unit* attacker, Player* bot);
    /// Something is between the bot and its target. Trees and other small models do not count, as for a spell. Always
    /// false in raids: their scripts send bots behind an object to hide.
    static bool IsOutOfSight(Unit* target, Player* bot);
    /// Does a spell keep this one out of the fight?
    static bool IsCrowdControlled(Unit const* unit);
    /// Does the bot fight for itself, and not in the group of a player?
    static bool IsOwnFight(PlayerbotAI* botAI);
    /// Tame Beast, and the rods for the quests of a hunter.
    static bool IsTamingSpell(SpellInfo const* spellInfo);

private:
    /// Adds all that fight against the group.
    void AddAttackersOf(Group* group, std::unordered_set<Unit*>& targets);
    /// Adds all that fight against this player, their pets and helpers.
    void AddAttackersOf(Player* player, std::unordered_set<Unit*>& targets);
    /// Takes away those that are no danger or not allowed.
    void RemoveNonThreating(std::unordered_set<Unit*>& targets);
    /// Is this one alive, an enemy, and not held by a spell?
    bool hasRealThreat(Unit* attacker);
    /// Does the bot run past this one, because it is too strong and the way is long?
    bool RunsPast(Unit* attacker);
};

/// Whether more enemies near the bot could join the fight.
class PossibleAddsValue : public BoolCalculatedValue
{
public:
    /// Its name is "possible adds", unless a class that builds on it gives another one.
    PossibleAddsValue(PlayerbotAI* botAI, std::string const name = "possible adds") : BoolCalculatedValue(botAI, name)
    {
    }

    /// Yes when another enemy stands near one that already fights.
    bool Calculate() override;
};

/// The enemies that the bot should kill first, for example by order of a player.
class PrioritizedTargetsValue : public ManualSetValue<GuidVector>
{
public:
    /// Its name is "prioritized targets", unless a class that builds on it gives another one.
    PrioritizedTargetsValue(PlayerbotAI* botAI, std::string const name = "prioritized targets")
        : ManualSetValue(botAI, GuidVector(), name)
    {
    }
};

#endif
