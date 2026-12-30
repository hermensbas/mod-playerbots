/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WaitAction.h"

#include "Event.h"
#include "Playerbots.h"

bool WaitAction::Execute(Event event)
{
    constexpr double MAX_SECONDS = 20.0;
    double const seconds = atof(event.getParam().c_str());
    if (seconds <= 0.0 || seconds > MAX_SECONDS)
    {
        botAI->TellError("Say: wait <1 to 20 seconds>");
        return false;
    }

    botAI->TellMaster(Acore::StringFormat("I wait {:g} seconds", seconds));
    botAI->Wait(uint32(seconds * IN_MILLISECONDS));
    return true;
}
