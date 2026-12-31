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
    PartyMemberToHeal(PlayerbotAI* botAI, std::string const name = "party member to heal")
        : PartyMemberValue(botAI, name, ONCE_PER_TURN)
    {
    }

protected:
    Unit* Calculate() override;
    bool Check(Unit* player) override;
    virtual bool IsLastResort(Unit* unit);
    virtual float GetSearchDistance() const;

private:
    uint32 GetPlaceAmongHealers() const;
    Unit* FindWounded(std::vector<std::pair<float, Unit*>>& wounded, uint32 place);
};

/// The member that needs a heal most and can get the shield of a priest.
class PartyMemberToShield : public PartyMemberToHeal
{
public:
    PartyMemberToShield(PlayerbotAI* botAI) : PartyMemberToHeal(botAI, "party member to shield") {}

protected:
    bool Check(Unit* player) override;
    bool IsLastResort(Unit* unit) override;
    float GetSearchDistance() const override;
};

/// A member with little health that an enemy attacks.
class PartyMemberToProtect : public PartyMemberValue
{
public:
    PartyMemberToProtect(PlayerbotAI* botAI, std::string const name = "party member to protect", bool withTank = false)
        : PartyMemberValue(botAI, name), withTank(withTank)
    {
    }

protected:
    Unit* Calculate() override;

private:
    bool withTank;
};

/// For a spell that does not take the enemies away from a tank.
class PartyMemberOrTankToProtect : public PartyMemberToProtect
{
public:
    PartyMemberOrTankToProtect(PlayerbotAI* botAI)
        : PartyMemberToProtect(botAI, "party member or tank to protect", true)
    {
    }
};

/// The healer with the least mana.
class HealerLowMana : public PartyMemberValue
{
public:
    HealerLowMana(PlayerbotAI* botAI) : PartyMemberValue(botAI, "healer low mana") {}

protected:
    Unit* Calculate() override;
};

#endif
