/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "UnstuckAction.h"
#include "Event.h"
#include "Log.h"
#include "Player.h"
#include "Playerbots.h"

bool UnstuckAction::Execute(Event event)
{
    std::string const source = event.GetSource();
    bool const longStuck = source == "move long stuck" || source == "combat long stuck";

    std::string method = "reset";
    if (longStuck)
        method = bot->IsAlive() && AI_VALUE2(bool, "action useful", "hearthstone") ? "hearthstone" : "repop";

    LOG_DEBUG("playerbots", "[Unstuck] {} ({}): {} at ({:.0f},{:.0f},{:.0f}) map {}", bot->GetName(), source, method,
              bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());

    return botAI->DoSpecificAction(method, event, true);
}
