/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERTOHEAL_H
#define PLAYERBOTS_PARTYMEMBERTOHEAL_H

#include "PartyMemberValue.h"
#include <utility>
#include <vector>

class Pet;
class PlayerbotAI;
class Unit;

/// The member of the group that needs a heal most. Two healers heal two members.
class PartyMemberToHeal : public PartyMemberValue
{
public:
    /// Its name is "party member to heal", unless a class that builds on it gives another one.
    PartyMemberToHeal(PlayerbotAI* botAI, std::string const name = "party member to heal")
        : PartyMemberValue(botAI, name, ONCE_PER_TURN)
    {
    }

protected:
    /// Counts who loses health, who gets a heal already, and tanks a bit more.
    Unit* Calculate() override;
    /// Is this member near enough, in sight, and not charmed?
    bool Check(Unit* player) override;
    /// Does a heal on this one do nothing now?
    virtual bool IsLastResort(Unit* unit);
    /// How far away a member may be: more in a raid, less in a battleground.
    virtual float GetSearchDistance() const;

private:
    /// The number of this healer in the group, so that each one takes another member.
    uint32 GetPlaceAmongHealers() const;
    /// The one with this number, beginning with the most hurt. `wounded`: how much each of them needs it.
    Unit* FindWounded(std::vector<std::pair<float, Unit*>>& wounded, uint32 place);
};

/// The member that needs a heal most and can get the shield of a priest.
class PartyMemberToShield : public PartyMemberToHeal
{
public:
    /// The one "party member to shield" of a bot.
    PartyMemberToShield(PlayerbotAI* botAI) : PartyMemberToHeal(botAI, "party member to shield") {}

protected:
    /// Also: has it no shield yet, and may it get one?
    bool Check(Unit* player) override;
    /// Never: a shield always helps.
    bool IsLastResort(Unit* unit) override;
    /// How far away a member may be.
    float GetSearchDistance() const override;
};

/// A member with little health that an enemy attacks.
class PartyMemberToProtect : public PartyMemberValue
{
public:
    /// `withTank`: tanks count too.
    PartyMemberToProtect(PlayerbotAI* botAI, std::string const name = "party member to protect", bool withTank = false)
        : PartyMemberValue(botAI, name), withTank(withTank)
    {
    }

protected:
    /// The one with the least health, or nullptr.
    Unit* Calculate() override;

private:
    bool withTank;
};

/// For a spell that does not take the enemies away from a tank.
class PartyMemberOrTankToProtect : public PartyMemberToProtect
{
public:
    /// The one "party member or tank to protect" of a bot.
    PartyMemberOrTankToProtect(PlayerbotAI* botAI)
        : PartyMemberToProtect(botAI, "party member or tank to protect", true)
    {
    }
};

/// The healer with the least mana.
class HealerLowMana : public PartyMemberValue
{
public:
    /// The value "healer low mana" of a bot.
    HealerLowMana(PlayerbotAI* botAI) : PartyMemberValue(botAI, "healer low mana") {}

protected:
    /// nullptr when no healer needs mana.
    Unit* Calculate() override;
};

#endif
