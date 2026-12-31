/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UseQuestItemAction.h"

#include "NewRpgHelpers.h"
#include "Playerbots.h"

bool UseQuestItemAction::isUseful()
{
    // As in cmangos also a free bot, on the way to something else.
    // It does not ask each time, but it goes on with the one that it walks to.
    bool const isFree = botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT) && !NewRpgHelpers::HasOrder(botAI) &&
                        (_object || _target || !urand(0, 2));
    return (NewRpgHelpers::IsLed(botAI) || isFree) && !bot->IsInCombat() && !bot->IsMounted() &&
           !bot->InBattleground();
}

bool UseQuestItemAction::Execute(Event /*event*/)
{
    // It does not run away from the one that it follows.
    constexpr float RANGE = 20.0f;
    return TryUseQuestItem(_object, _target, RANGE);
}
