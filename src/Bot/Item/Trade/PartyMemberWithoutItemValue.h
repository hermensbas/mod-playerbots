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
    PartyMemberWithoutItemValue(PlayerbotAI* botAI, std::string const name = "party member without item")
        : PartyMemberValue(botAI, name)
    {
    }

protected:
    Unit* Calculate() override;
    virtual FindPlayerPredicate* CreatePredicate();
};

/// A member of the group that needs food.
class PartyMemberWithoutFoodValue : public PartyMemberWithoutItemValue
{
public:
    PartyMemberWithoutFoodValue(PlayerbotAI* botAI, std::string const name = "party member without food")
        : PartyMemberWithoutItemValue(botAI, name)
    {
    }

protected:
    FindPlayerPredicate* CreatePredicate() override;
};

/// A member of the group that needs water.
class PartyMemberWithoutWaterValue : public PartyMemberWithoutItemValue
{
public:
    PartyMemberWithoutWaterValue(PlayerbotAI* botAI, std::string const name = "party member without water")
        : PartyMemberWithoutItemValue(botAI, name)
    {
    }

protected:
    FindPlayerPredicate* CreatePredicate() override;
};

#endif
