/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACCEPTBATTLEGROUNDINVITATIONACTION_H
#define PLAYERBOTS_ACCEPTBATTLEGROUNDINVITATIONACTION_H

#include "Action.h"

class PlayerbotAI;

/// The bot goes into the battleground that invites it.
class AcceptBgInvitationAction : public Action
{
public:
    /// The action "accept bg invitation" of a bot.
    AcceptBgInvitationAction(PlayerbotAI* botAI) : Action(botAI, "accept bg invitation") {}

    /// Accepts the invitation, and takes the strategies for the battleground.
    bool Execute(Event event) override;
};

#endif
