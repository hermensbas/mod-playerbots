/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CollisionValue.h"
#include "CellImpl.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Playerbots.h"

bool CollisionValue::Calculate()
{
    Unit* target = AI_VALUE(Unit*, qualifier);
    if (!target)
    {
        return false;
    }

    std::list<Unit*> targets;
    float range = sPlayerbotAIConfig.ContactDistance;
    Acore::AnyUnitInObjectRangeCheck u_check(bot, range);
    Acore::UnitListSearcher<Acore::AnyUnitInObjectRangeCheck> searcher(bot, targets, u_check);
    Cell::VisitObjects(bot, searcher, range);

    for (Unit* target : targets)
    {
        if (bot == target || !bot->CanSeeOrDetect(target))
        {
            continue;
        }

        // As in cmangos: the bodies touch. The combat reach is much wider.
        if (bot->GetExactDist2d(target) < bot->GetBoundaryRadius() + target->GetBoundaryRadius())
        {
            return true;
        }
    }

    return false;
}
