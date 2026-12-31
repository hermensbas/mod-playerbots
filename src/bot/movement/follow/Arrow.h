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
    UnitPosition(float x, float y) : x(x), y(y) {}

    float x, y;
};

/// A member of the group and its place in the arrow.
class FormationUnit
{
public:
    FormationUnit(uint32 groupIndex, bool master) : groupIndex(groupIndex), master(master), position(0, 0) {}
    FormationUnit(FormationUnit const& other) : position(other.position.x, other.position.y)
    {
        groupIndex = other.groupIndex;
        master = other.master;
    }

    void SetLocation(UnitPosition pos) { position = pos; }
    void SetLocation(float x, float y)
    {
        position.x = x;
        position.y = y;
    }
    float GetX() { return position.x; }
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
    UnitPlacer() {}

    virtual UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count) = 0;
};

/// A part of the arrow: the tanks, the melee, the ranged or the healers.
class FormationSlot
{
public:
    FormationSlot() {}
    virtual ~FormationSlot();

    void Clear();
    void AddLast(FormationUnit* unit) { units.push_back(unit); }
    void InsertAtCenter(FormationUnit* unit) { units.insert(units.begin() + (units.size() + 1) / 2, unit); }
    void PlaceUnits(UnitPlacer* placer);
    void Move(float dx, float dy);
    uint32 Size() const { return units.size(); }

private:
    WorldLocation center;
    std::vector<FormationUnit*> units;
};

/// Puts many members in several rows.
class MultiLineUnitPlacer : public UnitPlacer
{
public:
    MultiLineUnitPlacer(float orientation, float range) : UnitPlacer(), orientation(orientation), range(range) {}

    UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count) override;

private:
    float orientation;
    float range;
};

/// Puts members in one row.
class SingleLineUnitPlacer
{
public:
    SingleLineUnitPlacer(float orientation, float range) : orientation(orientation), range(range) {}

    virtual UnitPosition Place(FormationUnit* unit, uint32 index, uint32 count);

private:
    float orientation;
    float range;
};

/// The group walks as an arrow, with the tanks in front.
class ArrowFormation : public MoveAheadFormation
{
public:
    ArrowFormation(PlayerbotAI* botAI) : MoveAheadFormation(botAI, "arrow"), masterUnit(nullptr), botUnit(nullptr) {}

    WorldLocation GetLocationInternal() override;

private:
    void Build();
    void FillSlotsExceptMaster();
    void AddMasterToSlot();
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
