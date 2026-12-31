/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ARROW_H
#define PLAYERBOTS_ARROW_H

#include "Formations.h"
#include "TravelMgr.h"

class Player;
class PlayerbotAI;

/// A place in the arrow, seen from its middle.
class UnitPosition
{
public:
    /// `x`: to the front. `y`: to the side.
    UnitPosition(float x, float y) : x(x), y(y) {}

    float x, y;
};

/// A member of the group and its place in the arrow.
class FormationUnit
{
public:
    /// `master`: is it the player whom the others follow?
    FormationUnit(uint32 groupIndex, bool master) : groupIndex(groupIndex), master(master), position(0, 0) {}
    /// A copy.
    FormationUnit(FormationUnit const& other) : position(other.position.x, other.position.y)
    {
        groupIndex = other.groupIndex;
        master = other.master;
    }

    /// Sets its place.
    void SetLocation(UnitPosition pos) { position = pos; }
    /// Sets its place.
    void SetLocation(float x, float y)
    {
        position.x = x;
        position.y = y;
    }
    /// How far to the front.
    float GetX() { return position.x; }
    /// How far to the side.
    float GetY() { return position.y; }

private:
    uint32 groupIndex;
    bool master;
    UnitPosition position;
};

/// Gives each member of a row its place.
class UnitPlacer
{
public:
    /// Nothing to set.
    UnitPlacer() {}

    /// The place of the member with this number.
    virtual UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count) = 0;
};

/// A part of the arrow: the tanks, the melee, the ranged or the healers.
class FormationSlot
{
public:
    /// Nobody in it yet.
    FormationSlot() {}
    /// Frees the members.
    virtual ~FormationSlot();

    /// Takes all members out.
    void Clear();
    /// Adds a member at the end.
    void AddLast(FormationUnit* unit) { units.push_back(unit); }
    /// Adds a member in the middle.
    void InsertAtCenter(FormationUnit* unit) { units.insert(units.begin() + (units.size() + 1) / 2, unit); }
    /// Gives each member its place.
    void PlaceUnits(UnitPlacer* placer);
    /// Moves all members by this much.
    void Move(float dx, float dy);
    /// How many members it has.
    uint32 Size() const { return units.size(); }

private:
    WorldLocation center;
    std::vector<FormationUnit*> units;
};

/// Puts many members in several rows.
class MultiLineUnitPlacer : public UnitPlacer
{
public:
    /// `orientation`: where the group looks. `range`: the distance between two of them.
    MultiLineUnitPlacer(float orientation, float range) : UnitPlacer(), orientation(orientation), range(range) {}

    /// Six in one row.
    UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count) override;

private:
    float orientation;
    float range;
};

/// Puts members in one row.
class SingleLineUnitPlacer
{
public:
    /// `orientation`: where the group looks. `range`: the distance between two of them.
    SingleLineUnitPlacer(float orientation, float range) : orientation(orientation), range(range) {}

    /// The members stand next to each other, with the middle at 0.
    virtual UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count);

private:
    float orientation;
    float range;
};

/// The group walks as an arrow, with the tanks in front.
class ArrowFormation : public MoveAheadFormation
{
public:
    /// The formation "arrow" of a bot.
    ArrowFormation(PlayerbotAI* botAI) : MoveAheadFormation(botAI, "arrow"), masterUnit(nullptr), botUnit(nullptr) {}

    /// The place of the bot in the arrow.
    WorldLocation GetLocationInternal() override;

private:
    /// Puts the group together again, as it is now.
    void Build();
    /// Puts everybody but the player in their part.
    void FillSlotsExceptMaster();
    /// Puts the player in the middle of their part.
    void AddMasterToSlot();
    /// The part for this member.
    FormationSlot* FindSlot(Player* member);

private:
    FormationSlot tanks;
    FormationSlot melee;
    FormationSlot ranged;
    FormationSlot healers;
    FormationUnit* masterUnit;
    FormationUnit* botUnit;
};

#endif
