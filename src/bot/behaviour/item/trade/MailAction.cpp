/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MailAction.h"
#include "ChatHelper.h"
#include "CheckMailAction.h"
#include "Event.h"
#include "Mail.h"
#include "Playerbots.h"

/// Shows the letters in the mailbox.
class TellMailProcessor : public MailProcessor
{
public:
    /// The headline.
    bool Before(PlayerbotAI* botAI) override
    {
        botAI->TellMaster("=== Mailbox ===");
        tells.clear();
        return true;
    }

    /// Notes one letter: from whom, what is in it, and for how many days.
    bool Process(uint32 index, Mail* mail, PlayerbotAI* botAI) override
    {
        Player* bot = botAI->GetBot();
        time_t cur_time = time(nullptr);
        uint32 days = (cur_time - mail->deliver_time) / 3600 / 24;

        std::ostringstream out;
        out << "#" << (index + 1) << " ";
        if (!mail->money && !mail->HasItems())
        {
            out << "|cffffffff" << mail->subject;
        }

        if (mail->money)
        {
            out << "|cffffff00" << ChatHelper::formatMoney(mail->money);
            if (!mail->subject.empty())
            {
                out << " |cffa0a0a0(" << mail->subject << ")";
            }
        }

        if (mail->HasItems())
        {
            for (MailItemInfoVec::iterator i = mail->items.begin(); i != mail->items.end(); ++i)
            {
                Item* item = bot->GetMItem(i->item_guid);
                uint32 count = item ? item->GetCount() : 1;

                if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(i->item_template))
                {
                    out << ChatHelper::FormatItem(proto, count);
                    if (!mail->subject.empty())
                    {
                        out << " |cffa0a0a0(" << mail->subject << ")";
                    }
                }
            }
        }

        out << ", |cff00ff00" << days << " day(s)";
        tells.push_front(out.str());
        return true;
    }

    /// Shows them, the newest first.
    bool After(PlayerbotAI* botAI) override
    {
        for (std::list<std::string>::iterator i = tells.begin(); i != tells.end(); ++i)
        {
            botAI->TellMaster(*i);
        }

        return true;
    }

    static TellMailProcessor instance;

private:
    std::list<std::string> tells;
};

/// Takes the money and the items out of letters.
class TakeMailProcessor : public MailProcessor
{
public:
    /// Empties one letter and deletes it.
    bool Process(uint32 /*index*/, Mail* mail, PlayerbotAI* botAI) override
    {
        Player* bot = botAI->GetBot();
        // A random bot never pays for a letter, also not when a player says so.
        if (mail->COD &&
            (!botAI->GetMaster() || sPlayerbotAIConfig.IsInRandomAccountList(bot->GetSession()->GetAccountId())))
        {
            return true;
        }

        // It goes back to the player that sent it.
        if (!botAI->HasGameClientMaster() && CheckMailAction::MustReturn(mail))
        {
            return true;
        }

        if (!CheckBagSpace(bot))
        {
            botAI->TellError("Not enough bag space");
            return false;
        }

        ObjectGuid mailbox = FindMailbox(botAI);
        bool const isText = !mail->money && mail->items.empty();
        if (mail->money)
        {
            std::ostringstream out;
            out << mail->subject << ", |cffffff00" << ChatHelper::formatMoney(mail->money) << "|cff00ff00 processed";
            botAI->TellMaster(out.str());

            WorldPacket packet;
            packet << mailbox;
            packet << mail->messageID;
            bot->GetSession()->HandleMailTakeMoney(packet);
        }

        if (!mail->items.empty())
        {
            std::vector<uint32> guids;
            for (MailItemInfoVec::iterator i = mail->items.begin(); i != mail->items.end(); ++i)
            {
                if (sObjectMgr->GetItemTemplate(i->item_template))
                {
                    guids.push_back(i->item_guid);
                }
            }

            for (std::vector<uint32>::iterator i = guids.begin(); i != guids.end(); ++i)
            {
                WorldPacket packet;
                packet << mailbox;
                packet << mail->messageID;
                packet << *i;

                Item* item = bot->GetMItem(*i);
                if (!item)
                {
                    continue;
                }

                std::ostringstream out;
                out << mail->subject << ", " << ChatHelper::FormatItem(item->GetTemplate()) << "|cff00ff00 processed";

                bot->GetSession()->HandleMailTakeItem(packet);
                botAI->TellMaster(out.str());
            }
        }

        // Without space in the bags, an item can still be in the letter.
        if (!isText && !mail->money && mail->items.empty())
        {
            RemoveMail(bot, mail->messageID, mailbox);
        }

        return true;
    }

    static TakeMailProcessor instance;

private:
    /// Is there still room in the bags?
    bool CheckBagSpace(Player* bot)
    {
        uint32 totalused = 0;
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; slot++)
        {
            if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            {
                ++totalused;
            }
        }

        uint32 totalfree = 16 - totalused;
        for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        {
            if (Bag const* pBag = (Bag*)bot->GetItemByPos(INVENTORY_SLOT_BAG_0, bag))
            {
                ItemTemplate const* pBagProto = pBag->GetTemplate();
                if (pBagProto->Class == ITEM_CLASS_CONTAINER && pBagProto->SubClass == ITEM_SUBCLASS_CONTAINER)
                {
                    totalfree += pBag->GetFreeSlots();
                }
            }
        }

        return totalfree >= 2;
    }
};

/// Deletes letters.
class DeleteMailProcessor : public MailProcessor
{
public:
    /// Deletes one letter.
    bool Process(uint32 /*index*/, Mail* mail, PlayerbotAI* botAI) override
    {
        std::ostringstream out;
        out << "|cffffffff" << mail->subject << "|cffff0000 deleted";
        RemoveMail(botAI->GetBot(), mail->messageID, FindMailbox(botAI));
        botAI->TellMaster(out.str());
        return true;
    }

    static DeleteMailProcessor instance;
};

/// Shows the text of letters.
class ReadMailProcessor : public MailProcessor
{
public:
    /// Shows one letter.
    bool Process(uint32 /*index*/, Mail* mail, PlayerbotAI* botAI) override
    {
        std::ostringstream out, body;
        out << "|cffffffff" << mail->subject;
        botAI->TellMaster(out.str());

        return true;
    }

    static ReadMailProcessor instance;
};

TellMailProcessor TellMailProcessor::instance;
TakeMailProcessor TakeMailProcessor::instance;
DeleteMailProcessor DeleteMailProcessor::instance;
ReadMailProcessor ReadMailProcessor::instance;

/// The letters that the player means: one, some or all of them.
std::map<uint32, Mail*> filterList(std::vector<Mail*> src, std::string const filter)
{
    std::map<uint32, Mail*> result;

    if (src.empty())
    {
        return result;
    }
    if (filter.empty() || filter == "*")
    {
        uint32 idx = 0;
        for (std::vector<Mail*>::iterator i = src.begin(); i != src.end(); ++i)
        {
            result[idx++] = *i;
        }

        return result;
    }

    if (filter.find("-") != std::string::npos)
    {
        std::vector<std::string> ss = split(filter, '-');
        int32 from = 0;
        int32 to = static_cast<int32>(src.size()) - 1;

        if (!ss[0].empty())
        {
            from = atoi(ss[0].c_str()) - 1;
        }

        if (ss.size() > 1 && !ss[1].empty())
        {
            to = atoi(ss[1].c_str()) - 1;
        }

        if (from < 0)
        {
            from = 0;
        }

        if (from > static_cast<int32>(src.size()) - 1)
        {
            from = static_cast<int32>(src.size()) - 1;
        }

        if (to < 0)
        {
            to = 0;
        }

        if (to > static_cast<int32>(src.size()) - 1)
        {
            to = static_cast<int32>(src.size()) - 1;
        }

        for (int32 i = from; i <= to; ++i)
        {
            result[static_cast<uint32>(i)] = src[i];
        }

        return result;
    }

    std::vector<std::string> ss = split(filter, ',');
    for (std::vector<std::string>::iterator i = ss.begin(); i != ss.end(); ++i)
    {
        int32 idx = atoi(i->c_str()) - 1;

        if (idx < 0)
        {
            idx = 0;
        }

        if (idx > static_cast<int32>(src.size()) - 1)
        {
            idx = static_cast<int32>(src.size()) - 1;
        }

        result[static_cast<uint32>(idx)] = src[idx];
    }

    return result;
}

bool MailAction::Execute(Event event)
{
    // The mail of a player on another map changes here.
    if (botAI->RunActionInWorldThread(getName(), event))
    {
        return true;
    }

    // At a mailbox a bot also takes its letters without a player (cmangos "rpg get mail").
    if (!GetMaster() && event.GetSource() != "rpg action")
    {
        return false;
    }

    if (!MailProcessor::FindMailbox(botAI))
    {
        botAI->TellError("There is no mailbox nearby");
        return false;
    }

    // Bots of several maps come here at the same time.
    static std::map<std::string, MailProcessor*> const processors = {
        {"?", &TellMailProcessor::instance},
        {"take", &TakeMailProcessor::instance},
        {"delete", &DeleteMailProcessor::instance},
        {"read", &ReadMailProcessor::instance},
    };

    std::string const text = event.getParam();
    if (text.empty())
    {
        botAI->TellMaster(
            "whisper 'mail ?' to query mailbox, 'mail take/delete/read filter' to take/delete/read mails by filter");
        return false;
    }

    std::vector<std::string> ss = split(text, ' ');
    std::string const action = ss[0];
    std::string const filter = ss.size() > 1 ? ss[1] : "";

    auto const found = processors.find(action);
    if (found == processors.end())
    {
        std::ostringstream out;
        out << action << ": I don't know how to do that";
        botAI->TellMaster(out.str());
        return false;
    }

    MailProcessor* processor = found->second;
    if (!processor->Before(botAI))
    {
        return false;
    }

    std::vector<Mail*> mailList;
    time_t cur_time = time(nullptr);
    for (PlayerMails::const_iterator itr = bot->GetMails().begin(); itr != bot->GetMails().end(); ++itr)
    {
        if ((*itr)->state == MAIL_STATE_DELETED || cur_time < (*itr)->deliver_time)
        {
            continue;
        }

        Mail* mail = *itr;
        mailList.push_back(mail);
    }

    std::map<uint32, Mail*> filtered = filterList(mailList, filter);
    for (std::map<uint32, Mail*>::iterator i = filtered.begin(); i != filtered.end(); ++i)
    {
        if (!processor->Process(i->first, i->second, botAI))
        {
            break;
        }
    }

    return processor->After(botAI);
}

void MailProcessor::RemoveMail(Player* bot, uint32 id, ObjectGuid mailbox)
{
    WorldPacket packet;
    packet << mailbox;
    packet << id;
    packet << (uint32)0;  // mailTemplateId
    bot->GetSession()->HandleMailDelete(packet);
}

ObjectGuid MailProcessor::FindMailbox(PlayerbotAI* botAI)
{
    GuidVector gos = *botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest game objects");
    GameObject* nearest = nullptr;
    for (ObjectGuid const guid : gos)
    {
        if (GameObject* go = botAI->GetGameObject(guid); go && go->GetGoType() == GAMEOBJECT_TYPE_MAILBOX)
        {
            if (!nearest || botAI->GetBot()->GetDistance(go) < botAI->GetBot()->GetDistance(nearest))
            {
                nearest = go;
            }
        }
    }

    return nearest ? nearest->GetGUID() : ObjectGuid();
}
