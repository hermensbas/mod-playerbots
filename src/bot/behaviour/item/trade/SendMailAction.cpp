/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SendMailAction.h"
#include "CharacterCache.h"
#include "ChatHelper.h"
#include "DatabaseEnv.h"
#include "Event.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "Mail.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "RBAC.h"
#include "World.h"
#include "WorldConfig.h"

bool SendMailAction::Execute(Event event)
{
    constexpr uint16 MAX_MAILS = 100;
    // The mail of a player on another map changes here.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    uint32 account = bot->GetSession()->GetAccountId();
    bool randomBot = sPlayerbotAIConfig.IsInRandomAccountList(account);

    GuidVector gos = *context->GetValue<GuidVector>("nearest game objects");
    bool mailboxFound = false;
    for (ObjectGuid const guid : gos)
    {
        if (GameObject* go = botAI->GetGameObject(guid))
        {
            if (go->GetGoType() == GAMEOBJECT_TYPE_MAILBOX)
            {
                mailboxFound = true;
                break;
            }
        }
    }

    std::string const text = event.getParam();

    Player* receiver = GetMaster();
    Player* tellTo = receiver;

    // Without its player the character of a player gives nothing away.
    if (!receiver && !randomBot)
    {
        return false;
    }

    if (!receiver)
    {
        receiver = event.getOwner();
    }

    if (!receiver || receiver == bot)
    {
        return false;
    }

    if (!tellTo)
    {
        tellTo = receiver;
    }

    // As in cmangos: "sendmail [item] <name>". Not only somebody online, and only for the player of the bot.
    ObjectGuid receiverGuid = receiver->GetGUID();
    std::string receiverName = text.substr(text.find_last_of(' ') + 1);
    if (!randomBot && event.getOwner() == GetMaster() && normalizePlayerName(receiverName))
    {
        if (ObjectGuid const guid = sCharacterCache->GetCharacterGuidByName(receiverName);
            guid && guid != bot->GetGUID())
        {
            receiverGuid = guid;
            receiver = ObjectAccessor::FindConnectedPlayer(guid);
        }
    }

    if (!sCharacterCache->GetCharacterNameByGuid(receiverGuid, receiverName))
    {
        return false;
    }

    // As in WorldSession::HandleSendMail: not to the other side, not to a full mailbox, and items take their time.
    CharacterCacheEntry const* receiverData = sCharacterCache->GetCharacterCacheByGuid(receiverGuid);
    bool const isOtherAccount = !receiverData || receiverData->AccountId != account;
    if (!randomBot && (!receiverData || receiverData->MailCount > MAX_MAILS ||
                       (isOtherAccount && Player::TeamIdForRace(receiverData->Race) != bot->GetTeamId() &&
                        !bot->GetSession()->HasPermission(rbac::RBAC_PERM_TWO_SIDE_INTERACTION_MAIL))))
    {
        botAI->TellError("I cannot send mail to " + receiverName);
        return false;
    }

    uint32 const delay = isOtherAccount && !randomBot ? sWorld->getIntConfig(CONFIG_MAIL_DELIVERY_DELAY) : 0;
    MailReceiver const mailReceiver(receiver, receiverGuid.GetCounter());

    // 0 = no trade, 2 = random bots only buy
    uint32 const trading = sPlayerbotAIConfig.EnableRandomBotTrading;
    if (!sPlayerbotAIConfig.BotSendMailEnabled || (randomBot && (trading == 0 || trading == 2)))
    {
        bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_disabled", "I cannot send mail", {}),
                     LANG_UNIVERSAL, tellTo);
        return false;
    }

    if (!mailboxFound && !randomBot)
    {
        bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_no_mailbox_nearby",
                                                                      "There is no mailbox nearby", {}),
                     LANG_UNIVERSAL, tellTo);
        return false;
    }

    ItemIds ids = chat->parseItems(text);
    if (ids.size() > 1)
    {
        bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_one_item_only",
                                                                      "You can not request more than one item", {}),
                     LANG_UNIVERSAL, tellTo);
        return false;
    }

    if (ids.empty())
    {
        uint32 money = chat->parseMoney(text);
        if (!money)
        {
            return false;
        }

        if (randomBot)
        {
            bot->Whisper(PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_cannot_send_money",
                                                                          "I cannot send money", {}),
                         LANG_UNIVERSAL, tellTo);
            return false;
        }

        if (bot->GetMoney() < money)
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_not_enough_money",
                                                                              "I don't have enough money", {}));
            return false;
        }

        std::ostringstream body;
        body << "Hello, " << receiverName << ",\n";
        body << "\n";
        body << "Here is the money you asked for";
        body << "\n";
        body << "Thanks,\n";
        body << bot->GetName() << "\n";

        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

        MailDraft draft("Money you asked for", body.str());
        draft.AddMoney(money);
        bot->SetMoney(bot->GetMoney() - money);
        draft.SendMailTo(trans, mailReceiver, MailSender(bot));

        CharacterDatabase.CommitTransaction(trans);

        std::ostringstream out;
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "send_mail_sending_to", "Sending mail to %receiver", {{"%receiver", receiverName}}));
        return true;
    }

    std::ostringstream body;
    body << "Hello, " << receiverName << ",\n";
    body << "\n";
    body << "Here are the item(s) you asked for";
    body << "\n";
    body << "Thanks,\n";
    body << bot->GetName() << "\n";

    MailDraft draft("Item(s) you asked for", body.str());
    for (ItemIds::iterator i = ids.begin(); i != ids.end(); i++)
    {
        FindItemByIdVisitor visitor(*i);
        IterateItems(&visitor, ITERATE_ITEMS_IN_BAGS);
        // Its bank is for its player too.
        if (!randomBot && visitor.GetResult().empty())
        {
            IterateItems(&visitor, ITERATE_ITEMS_IN_BANK);
        }

        std::vector<Item*> items = visitor.GetResult();
        for (Item* item : items)
        {
            if (item->IsSoulBound() || item->IsConjuredConsumable())
            {
                std::ostringstream out;
                out << PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "send_mail_cannot_send_item", "Cannot send %item",
                    {{"%item", ChatHelper::FormatItem(item->GetTemplate())}});
                bot->Whisper(out.str(), LANG_UNIVERSAL, tellTo);
                continue;
            }

            ItemTemplate const* proto = item->GetTemplate();
            if (!proto)
            {
                continue;
            }

            if (randomBot)
            {
                uint32 const price = proto->SellPrice ? item->GetCount() * ItemUsageValue::GetSellPrice(bot, proto) : 0;
                if (!price)
                {
                    std::ostringstream out;
                    out << PlayerbotTextMgr::instance().GetBotTextOrDefault(
                        "send_mail_item_not_for_sale", "%item: it is not for sale",
                        {{"%item", ChatHelper::FormatItem(item->GetTemplate())}});
                    bot->Whisper(out.str(), LANG_UNIVERSAL, tellTo);
                    return false;
                }

                draft.AddCOD(price);
            }

            CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();

            bot->MoveItemFromInventory(item->GetBagSlot(), item->GetSlot(), true);
            item->DeleteFromInventoryDB(trans);
            item->SetOwnerGUID(receiverGuid);
            item->SaveToDB(trans);
            draft.AddItem(item);
            draft.SendMailTo(trans, mailReceiver, MailSender(bot), MAIL_CHECK_MASK_NONE, delay);

            CharacterDatabase.CommitTransaction(trans);

            std::ostringstream out;
            out << PlayerbotTextMgr::instance().GetBotTextOrDefault("send_mail_sent_to", "Sent mail to %receiver",
                                                                    {{"%receiver", receiverName}});
            bot->Whisper(out.str(), LANG_UNIVERSAL, tellTo);
            return true;
        }
    }

    return false;
}
