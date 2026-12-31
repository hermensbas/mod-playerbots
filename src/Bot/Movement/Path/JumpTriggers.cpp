/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "JumpTriggers.h"
#include "Playerbots.h"

bool RandomJumpTrigger::IsActive()
{
    // A bot that stands moves this far at most: with each jump in place a little.
    constexpr float MAX_WAY_STANDING = 0.5f;

    // A bot that stood still for less than the time between two checks goes on in a moment. A jump would then go in the
    // direction of its old way.
    WorldPosition const last = _lastPosition;
    _lastPosition = WorldPosition(bot);
    if (!bot->isMoving() && bot->GetExactDist2d(&last) > MAX_WAY_STANDING)
    {
        return false;
    }

    // Its relevance is 100, so a paused bot comes here too. cmangos asks for a player near the bot instead: then the
    // load depends on where the players are.
    return frand(0.0f, 1.0f) < sPlayerbotAIConfig.JumpRandomChance && botAI->AllowActivity();
}
