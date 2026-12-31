/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHECKMAILACTION_H
#define PLAYERBOTS_CHECKMAILACTION_H

#include "Action.h"

class PlayerbotAI;

struct Mail;

/// A bot that has no player sends back what a player mails to it.
class CheckMailAction : public Action
{
public:
    /// The action "check mail" of a bot.
    CheckMailAction(PlayerbotAI* botAI) : Action(botAI, "check mail") {}

    /// Sends the letters back.
    bool Execute(Event event) override;
    /// Yes for a bot without a player that has such a letter.
    bool isUseful() override;

    /// Is this a letter of a player with money or items in it?
    static bool MustReturn(Mail const* mail);

private:
    /// Sends the letter back, with all that is in it.
    void ReturnToSender(Mail* mail);
};

#endif
