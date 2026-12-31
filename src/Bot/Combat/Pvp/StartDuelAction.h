/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STARTDUELACTION_H
#define PLAYERBOTS_STARTDUELACTION_H

#include "Action.h"
#include "ObjectGuid.h"

class PlayerbotAI;

/// From cmangos (RpgDuelAction): challenges somebody nearby, a bot or a player.
class StartDuelAction : public Action
{
public:
    StartDuelAction(PlayerbotAI* botAI) : Action(botAI, "start duel") {}

    bool isUseful() override;
    bool Execute(Event event) override;

    // Whether the bot can start duels at this place now.
    static bool CanChallenge(PlayerbotAI* botAI);
    // Somebody that it can challenge, at any distance.
    static bool IsOpponent(PlayerbotAI* botAI, Player* player);
    // Those in sight that stand still and that the bot can challenge. Nobody for a bot that does not start duels.
    static GuidVector FindOpponents(PlayerbotAI* botAI, GuidSet const& visited = {});

private:
    bool IsEnemyNear();
    static bool IsDuelArea(Player const* player);
    bool IsOpponentNear(Player* player);
};

#endif
