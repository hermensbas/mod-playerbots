/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAILACTION_H
#define PLAYERBOTS_MAILACTION_H

#include "InventoryAction.h"

class ObjectGuid;
class PlayerbotAI;

struct Mail;

/// The base for what the bot does with each letter.
class MailProcessor
{
public:
    /// Comes before the first letter.
    virtual bool Before([[maybe_unused]] PlayerbotAI* botAI) { return true; }
    /// Does something with one letter.
    /// @return false to stop
    virtual bool Process(uint32 index, Mail* mail, PlayerbotAI* botAI) = 0;
    /// Comes after the last letter.
    virtual bool After([[maybe_unused]] PlayerbotAI* botAI) { return true; }

    /// The nearest mailbox, or an empty GUID.
    static ObjectGuid FindMailbox(PlayerbotAI* botAI);

protected:
    /// Deletes a letter.
    void RemoveMail(Player* bot, uint32 id, ObjectGuid mailbox);
};

/// The order "mail": the bot reads, empties or deletes its letters.
class MailAction : public InventoryAction
{
public:
    /// The action "mail" of a bot.
    MailAction(PlayerbotAI* botAI) : InventoryAction(botAI, "mail") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;
};

#endif
