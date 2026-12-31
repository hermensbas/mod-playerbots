/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACCEPTINVITATIONACTION_H
#define PLAYERBOTS_ACCEPTINVITATIONACTION_H

#include "Action.h"
#include "UseMeetingStoneAction.h"

class PlayerbotAI;

/// The bot joins the group of a player who invites it.
class AcceptInvitationAction : public SummonAction
{
public:
    /// The action "accept invitation" of a bot.
    AcceptInvitationAction(PlayerbotAI* botAI) : SummonAction(botAI, "accept invitation") {}

    /// Joins, when the player is allowed to invite it, and comes to them.
    bool Execute(Event event) override;

private:
    /// Says a word to the player.
    void SayYes(Player* inviter);
};

#endif
