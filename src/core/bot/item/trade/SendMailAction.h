/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SENDMAILACTION_H
#define PLAYERBOTS_SENDMAILACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// The order "sendmail": the bot sends an item or money by mail.
class SendMailAction : public InventoryAction
{
public:
    /// The action "sendmail" of a bot.
    SendMailAction(PlayerbotAI* botAI) : InventoryAction(botAI, "sendmail") {}

    /// Reads what and how much, and sends it to the player.
    bool Execute(Event event) override;
};

#endif
