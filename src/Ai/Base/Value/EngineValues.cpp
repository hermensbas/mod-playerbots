/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "EngineValues.h"
#include "Action.h"
#include "AiObjectContext.h"

bool ActionUsefulValue::Calculate()
{
    Action* action = context->GetAction(getQualifier());
    return action && action->isUseful();
}
