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
    /// Nothing to clean up.
    virtual ~FindPlayerPredicate() = default;
    /// Does this member fit?
    virtual bool Check(Unit* /*unit*/) = 0;
};

/// The base for questions about a spell.
class SpellEntryPredicate
{
public:
    /// Does this spell fit?
    virtual bool Check(SpellInfo const* /*spellInfo*/) = 0;
};

/// The base for values that look for a member of the group.
class PartyMemberValue : public UnitCalculatedValue
{
public:
    /// `checkInterval`: how long an answer is good, in seconds.
    PartyMemberValue(PlayerbotAI* botAI, std::string const name = "party member", int checkInterval = 1)
        : UnitCalculatedValue(botAI, name, checkInterval)
    {
    }

    /// Does somebody in the group cast such a spell on this one now?
    bool IsTargetOfSpellCast(Player* target, SpellEntryPredicate& predicate);

protected:
    /// A member that fits: the player first, then healers, tanks and the others.
    Unit* FindPartyMember(FindPlayerPredicate& predicate);
    /// The first one in the list that fits.
    Unit* FindPartyMember(std::vector<Player*>* party, FindPlayerPredicate& predicate);
    /// Is this member near enough and in sight?
    virtual bool Check(Unit* player);
};

/// The main tank of the group.
class PartyMemberMainTankValue : public PartyMemberValue
{
public:
    /// The value "main tank member" of a bot, looked up again after 2 seconds.
    PartyMemberMainTankValue(PlayerbotAI* botAI) : PartyMemberValue(botAI, "main tank member", 2 * IN_MILLISECONDS) {}
    /// nullptr when it is too far away.
    virtual Unit* Calculate();
};

/// The member to whom a shaman walks before it sets a totem, or nullptr. In cmangos the first one that is too far away.
/// Here only when that is so for most of the group: a bot that shoots stands far from the tank.
class PartyMemberForTotemValue : public PartyMemberValue
{
public:
    static constexpr float RANGE = 20.0f;

    /// The value "party member for totem" of a bot, looked up again after 1 second.
    PartyMemberForTotemValue(PlayerbotAI* botAI)
        : PartyMemberValue(botAI, "party member for totem", 1 * IN_MILLISECONDS)
    {
    }

protected:
    /// The nearest one, when most are too far away.
    Unit* Calculate() override;
};

#endif
