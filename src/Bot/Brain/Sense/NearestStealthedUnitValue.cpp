/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NearestStealthedUnitValue.h"

#include <limits>
#include <list>

#include "AttackersValue.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Playerbots.h"

Unit* NearestStealthedUnitValue::Calculate()
{
    constexpr float RANGE = 30.0f;
    std::list<Unit*> units;
    Acore::AnyUnfriendlyUnitInObjectRangeCheck check(bot, bot, RANGE);
    Acore::UnitListSearcher<Acore::AnyUnfriendlyUnitInObjectRangeCheck> searcher(bot, units, check);
    Cell::VisitObjects(bot, searcher, RANGE);

    Unit* nearest = nullptr;
    float minDistance = std::numeric_limits<float>::max();
    for (Unit* unit : units)
    {
        if (!unit->HasStealthAura() && !unit->HasInvisibilityAura())
        {
            continue;
        }

        if (!unit->IsHostileTo(bot) || !bot->CanSeeOrDetect(unit) ||
            !AttackersValue::IsPossibleTarget(unit, bot, RANGE))
        {
            continue;
        }

        float const distance = bot->GetDistance(unit);
        if (distance < minDistance)
        {
            minDistance = distance;
            nearest = unit;
        }
    }

    return nearest;
}
