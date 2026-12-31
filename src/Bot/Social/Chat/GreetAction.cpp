/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GreetAction.h"
#include "Event.h"
#include "Playerbots.h"

GreetAction::GreetAction(PlayerbotAI* botAI) : Action(botAI, "greet") {}

bool GreetAction::Execute(Event /*event*/)
{
    ObjectGuid guid = AI_VALUE(ObjectGuid, "new player nearby");
    if (!guid || !guid.IsPlayer())
    {
        return false;
    }

    // It has seen everybody here now, so it greets the others later or not at all.
    GuidSet& alreadySeenPlayers = AI_VALUE(GuidSet&, "already seen players");
    alreadySeenPlayers.insert(guid);
    GuidVector const nearestPlayers = AI_VALUE(GuidVector, "nearest friendly players");
    alreadySeenPlayers.insert(nearestPlayers.begin(), nearestPlayers.end());

    // cmangos greets each new player. In a town full of bots that is too much.
    if (urand(1, 100) > sPlayerbotAIConfig.GreetChance)
    {
        return false;
    }

    Player* player = dynamic_cast<Player*>(botAI->GetUnit(guid));
    if (!player)
    {
        return false;
    }

    if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, player))
    {
        bot->SetFacingToObject(player);
    }

    ObjectGuid oldSel = bot->GetTarget();
    bot->SetSelection(guid);
    // bot->HandleEmote(EMOTE_ONESHOT_WAVE);
    botAI->PlayEmote(TEXT_EMOTE_HELLO);
    bot->SetSelection(oldSel);

    return true;
}
