/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CheckMailAction.h"

#include <algorithm>
#include <iterator>
#include <vector>

#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Event.h"
#include "GameTime.h"
#include "Mail.h"
#include "MailMgr.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "RandomPlayerbotMgr.h"

// Not in cmangos: that sends back only the first item, deletes the rest with the letter and needs the sender online.
bool CheckMailAction::Execute(Event event)
{
    // The mail of a player on another map changes here.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    std::vector<Mail*> letters;
    std::ranges::copy_if(bot->GetMails(), std::back_inserter(letters), MustReturn);
    for (Mail* letter : letters)
    {
        ReturnToSender(letter);
    }

    return !letters.empty();
}

bool CheckMailAction::isUseful()
{
    // The bot of a player keeps what it gets. "mail take" is the order to take it.
    return !bot->InBattleground() && std::ranges::any_of(bot->GetMails(), MustReturn) &&
           sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster();
}

bool CheckMailAction::MustReturn(Mail const* mail)
{
    // The sender of a letter from an auction house or a creature is not the guid of a character.
    if (mail->state == MAIL_STATE_DELETED || !mail->IsSentByPlayer() || (!mail->HasItems() && !mail->money))
    {
        return false;
    }

    // The bot sold something by mail and this is the payment, or its own letter came back.
    if (mail->IsCODPayment() || mail->IsReturnedMail())
    {
        return false;
    }

    if (mail->deliver_time > GameTime::GetGameTime().count())
    {
        return false;
    }

    uint32 const accountId =
        sCharacterCache->GetCharacterAccountIdByGuid(ObjectGuid::Create<HighGuid::Player>(mail->sender));
    return accountId && !sPlayerbotAIConfig.IsInRandomAccountList(accountId);
}

// The same as WorldSession::HandleMailReturnToSender, which only works at a mailbox.
void CheckMailAction::ReturnToSender(Mail* mail)
{
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_MAIL_BY_ID);
    stmt->SetData(0, mail->messageID);
    trans->Append(stmt);

    stmt = CharacterDatabase.GetPreparedStatement(CHAR_DEL_MAIL_ITEM_BY_ID);
    stmt->SetData(0, mail->messageID);
    trans->Append(stmt);

    bot->RemoveMail(mail->messageID);

    MailDraft draft(mail->subject, mail->body);
    for (MailItemInfo const& info : mail->items)
    {
        if (Item* item = bot->GetMItem(info.item_guid))
        {
            draft.AddItem(item);
        }

        bot->RemoveMItem(info.item_guid);
    }

    draft.AddMoney(mail->money)
        .SendReturnToSender(bot->GetSession()->GetAccountId(), mail->receiver, mail->sender, trans);
    CharacterDatabase.CommitTransaction(trans);

    delete mail;
    sMailMgr->OnMailDeleted(bot->GetGUID().GetCounter());
}
