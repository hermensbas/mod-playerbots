/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERVALUE_H
#define PLAYERBOTS_PARTYMEMBERVALUE_H

#include "Player.h"
#include "Value.h"

class PlayerbotAI;

/// The base for questions about a member of the group.
class FindPlayerPredicate
{
public:
    virtual ~FindPlayerPredicate() = default;
    virtual bool Check(Unit* /*unit*/) = 0;
};

/// The base for questions about a spell.
class SpellEntryPredicate
{
public:
    virtual bool Check(SpellInfo const* /*spellInfo*/) = 0;
};

/// The base for values that look for a member of the group.
class PartyMemberValue : public UnitCalculatedValue
{
public:
    PartyMemberValue(PlayerbotAI* botAI, std::string const name = "party member", int checkInterval = 1)
        : UnitCalculatedValue(botAI, name, checkInterval)
    {
    }

    bool IsTargetOfSpellCast(Player* target, SpellEntryPredicate& predicate);

protected:
    Unit* FindPartyMember(FindPlayerPredicate& predicate);
    Unit* FindPartyMember(std::vector<Player*>* party, FindPlayerPredicate& predicate);
    virtual bool Check(Unit* player);
};

/// The main tank of the group.
class PartyMemberMainTankValue : public PartyMemberValue
{
public:
    PartyMemberMainTankValue(PlayerbotAI* botAI) : PartyMemberValue(botAI, "main tank member", 2 * IN_MILLISECONDS) {}
    virtual Unit* Calculate();
};

/// The member to whom a shaman walks before it sets a totem, or nullptr. In cmangos the first one that is too far away.
/// Here only when that is so for most of the group: a bot that shoots stands far from the tank.
class PartyMemberForTotemValue : public PartyMemberValue
{
public:
    static constexpr float RANGE = 20.0f;

    PartyMemberForTotemValue(PlayerbotAI* botAI)
        : PartyMemberValue(botAI, "party member for totem", 1 * IN_MILLISECONDS)
    {
    }

protected:
    Unit* Calculate() override;
};

#endif
