/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MaintenanceValues.h"

#include <algorithm>
#include <limits>

#include "AhBot.h"
#include "BankAction.h"
#include "BudgetValues.h"
#include "GameTime.h"
#include "GuildOrderMgr.h"
#include "ItemUsageValue.h"
#include "Mail.h"
#include "Playerbots.h"

bool CanMoveAroundValue::Calculate()
{
    if (bot->IsInCombat())
    {
        return false;
    }

    if (bot->GetTradeData())
    {
        return false;
    }

    if (botAI->HasStrategy("stay", BOT_STATE_NON_COMBAT))
    {
        return false;
    }

    if (!AI_VALUE(bool, "group ready"))
    {
        return false;
    }

    return true;
}

bool ShouldRepairValue::Calculate()
{
    return AI_VALUE(uint8, "durability") < 30 || AI_VALUE(uint8, "lowest durability") < 10;
}

bool CanRepairValue::Calculate()
{
    return AI_VALUE(uint8, "durability") < 100 &&
           AI_VALUE(uint32, "min repair cost") < AI_VALUE2(uint32, "free money for", (uint32)NeedMoneyFor::repair);
}

bool ShouldSellValue::Calculate()
{
    return AI_VALUE(uint8, "bag space") > 80;
}

bool BankFullValue::Calculate()
{
    constexpr uint8 FULL_BANK = 80;
    return AI_VALUE(uint8, "bank space") > FULL_BANK;
}

bool CanSellValue::Calculate()
{
    // What does not fit in the bank goes to a vendor. In cmangos it stays in the bags until those are full too.
    return AI_VALUE2(uint32, "item count", "usage " + std::to_string(ITEM_USAGE_VENDOR)) > 0 ||
           (AI_VALUE(bool, "bank full") &&
            AI_VALUE2(uint32, "item count", "usage " + std::to_string(ITEM_USAGE_BANK)) > 0);
}

bool ShouldAHSellValue::Calculate()
{
    if (AI_VALUE(bool, "should sell"))
    {
        return true;
    }

    // Before it gets damaged: something that is expensive to repair. In a city that is easy.
    uint32 const maxPart = bot->HasRestFlag(REST_FLAG_IN_CITY) ? 1 : 10;
    uint32 const money = bot->GetMoney();
    for (ItemUsage const usage : {ITEM_USAGE_AH, ITEM_USAGE_BROKEN_AH})
    {
        for (Item const* item : AI_VALUE2(std::vector<Item*>, "inventory items", "usage " + std::to_string(usage)))
        {
            if (item->GetUInt32Value(ITEM_FIELD_DURABILITY) &&
                RepairCostValue::GetRepairCost(item, /*isFullCost*/ true) > uint64(money) * maxPart / 100)
            {
                return true;
            }
        }
    }

    return false;
}

bool CanAHSellValue::Calculate()
{
    std::string const usage = "usage " + std::to_string(ITEM_USAGE_AH);
    if (AI_VALUE2(uint32, "item count", usage) <= 1)
    {
        return false;
    }

    uint32 lowest = std::numeric_limits<uint32>::max();
    for (Item const* item : AI_VALUE2(std::vector<Item*>, "inventory items", usage))
    {
        lowest = std::min(lowest, AhBot::GetDeposit(bot, item->GetTemplate(), item->GetCount()));
    }

    return AI_VALUE2(uint32, "free money for", uint32(NeedMoneyFor::ah)) > lowest;
}

bool ShouldBankDepositValue::Calculate()
{
    return !AI_VALUE(bool, "bank full") && AI_VALUE2(uint32, "item count", "usage " + std::to_string(ITEM_USAGE_BANK));
}

bool ShouldBankWithdrawValue::Calculate()
{
    constexpr uint8 FULL_BAGS = 80;
    return AI_VALUE(uint8, "bag space") <= FULL_BAGS && BankAction(botAI).HasSomethingToTake();
}

bool CanGetMailValue::Calculate()
{
    if (AI_VALUE(bool, "should sell"))
    {
        return false;
    }

    // Not in cmangos: what the bot must pay for stays in the mailbox (MailAction), and so does the second one of an
    // item that it can have only once.
    auto const canStore = [this](MailItemInfo const& info)
    {
        ItemPosCountVec dest;
        return bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, info.item_template, 1) == EQUIP_ERR_OK;
    };
    auto const canTake = [now = GameTime::GetGameTime().count(), &canStore](Mail const* mail)
    {
        return mail->state != MAIL_STATE_DELETED && mail->deliver_time <= now && !mail->COD &&
               (mail->money || std::ranges::any_of(mail->items, canStore));
    };
    return std::ranges::any_of(bot->GetMails(), canTake);
}

bool ShouldGetMailValue::Calculate()
{
    constexpr time_t MAX_TIME_OF_ITEMS = 4 * HOUR;
    // What a bot buys for its guild it fetches at once.
    GuildPlanPtr const plan = sGuildOrderMgr.GetWorkPlan(bot);
    bool const isForGuild = plan && !plan->shareList.empty();
    time_t const now = GameTime::GetGameTime().count();
    bool const needsMoney = AI_VALUE(bool, "should get money");
    for (Mail const* mail : bot->GetMails())
    {
        if (mail->state == MAIL_STATE_DELETED || mail->deliver_time > now || mail->COD)
        {
            continue;
        }

        // Something came just now, and more can follow.
        time_t const waiting = now - mail->deliver_time;
        if (!isForGuild && waiting < HOUR)
        {
            return false;
        }

        if (isForGuild && mail->HasItems() && mail->stationery == MAIL_STATIONERY_AUCTION && waiting > MINUTE)
        {
            return true;
        }

        if ((mail->HasItems() && waiting > MAX_TIME_OF_ITEMS) || (mail->money && needsMoney))
        {
            return true;
        }
    }

    return false;
}

bool CanTrainValue::Calculate()
{
    return AI_VALUE2(uint32, "free money for", (uint32)NeedMoneyFor::spells) > 0;
}

bool CanFightEqualValue::Calculate()
{
    constexpr uint32 SPELL_RESURRECTION_SICKNESS = 15007;
    return AI_VALUE(uint8, "durability") > 20 && !bot->HasAura(SPELL_RESURRECTION_SICKNESS);
}

bool CanFightEliteValue::Calculate()
{
    return bot->GetGroup() && AI_VALUE2(bool, "group and", "can fight equal") &&
           AI_VALUE2(bool, "group and", "following party") && !AI_VALUE2(bool, "group or", "should sell,can sell");
}

bool CanFightBossValue::Calculate()
{
    return bot->GetGroup() && bot->GetGroup()->GetMembersCount() > 3 &&
           AI_VALUE2(bool, "group and", "can fight equal") && AI_VALUE2(bool, "group and", "following party") &&
           !AI_VALUE2(bool, "group or", "should sell,can sell");
}
