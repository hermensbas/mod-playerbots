/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PARTYMEMBERWITHOUTITEMVALUE_H
#define PLAYERBOTS_PARTYMEMBERWITHOUTITEMVALUE_H

#include "NamedObjectContext.h"
#include "PartyMemberValue.h"

class PlayerbotAI;
class Unit;

/// A member of the group that does not have this item.
class PartyMemberWithoutItemValue : public PartyMemberValue, public Qualified
{
public:
    /// Its name is "party member without item", unless a class that builds on it gives another one.
    PartyMemberWithoutItemValue(PlayerbotAI* botAI, std::string const name = "party member without item")
        : PartyMemberValue(botAI, name)
    {
    }

protected:
    /// nullptr when everybody has it.
    Unit* Calculate() override;
    /// Which members count.
    virtual FindPlayerPredicate* CreatePredicate();
};

/// A member of the group that needs food.
class PartyMemberWithoutFoodValue : public PartyMemberWithoutItemValue
{
public:
    /// Its name is "party member without food", unless a class that builds on it gives another one.
    PartyMemberWithoutFoodValue(PlayerbotAI* botAI, std::string const name = "party member without food")
        : PartyMemberWithoutItemValue(botAI, name)
    {
    }

protected:
    /// Which members count.
    FindPlayerPredicate* CreatePredicate() override;
};

/// A member of the group that needs water.
class PartyMemberWithoutWaterValue : public PartyMemberWithoutItemValue
{
public:
    /// Its name is "party member without water", unless a class that builds on it gives another one.
    PartyMemberWithoutWaterValue(PlayerbotAI* botAI, std::string const name = "party member without water")
        : PartyMemberWithoutItemValue(botAI, name)
    {
    }

protected:
    /// Which members count.
    FindPlayerPredicate* CreatePredicate() override;
};

#endif
