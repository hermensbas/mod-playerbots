/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SellAction.h"

#include <algorithm>

#include "ChatHelper.h"
#include "Event.h"
#include "ItemPackets.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "Playerbots.h"

/// Sells each item.
class SellItemsVisitor : public IterateItemsVisitor
{
public:
    /// `action`: sells for it.
    SellItemsVisitor(SellAction* action) : IterateItemsVisitor(), action(action) {}

    /// Sells the item.
    bool Visit(Item* item) override
    {
        action->Sell(item);
        return true;
    }

protected:
    SellAction* action;
};

/// Sells items up to this quality.
class SellQualityItemsVisitor : public SellItemsVisitor
{
public:
    /// `maxQuality`: nothing better than this. `allClasses`: also what is no gear.
    SellQualityItemsVisitor(SellAction* action, uint32 maxQuality, bool allClasses)
        : SellItemsVisitor(action), maxQuality(maxQuality), allClasses(allClasses)
    {
    }

    /// Sells the item when it is not too good and nobody wants to keep it.
    bool Visit(Item* item) override
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (proto->Quality > maxQuality || action->IsKept(proto->ItemId))
        {
            return true;
        }

        if (IsProfessionTool(proto))
        {
            return true;
        }

        if (!allClasses && proto->Quality > ITEM_QUALITY_POOR && !IsEquipment(proto))
        {
            return true;
        }

        return SellItemsVisitor::Visit(item);
    }

private:
    /// Is it armor or a weapon?
    static bool IsEquipment(ItemTemplate const* proto)
    {
        return proto->Class == ITEM_CLASS_ARMOR || proto->Class == ITEM_CLASS_WEAPON;
    }

    /// Is it a tool, such as a pick or a fishing pole?
    static bool IsProfessionTool(ItemTemplate const* proto)
    {
        if (proto->Class != ITEM_CLASS_WEAPON)
        {
            return false;
        }

        if (proto->SubClass == ITEM_SUBCLASS_WEAPON_MISC || proto->SubClass == ITEM_SUBCLASS_WEAPON_FISHING_POLE)
        {
            return true;
        }

        return proto->TotemCategory != 0;
    }

    uint32 maxQuality;
    bool allClasses;
};

/// Sells what the bot has no use for.
class SellVendorItemsVisitor : public SellItemsVisitor
{
public:
    /// `isForAuctionToo`: also what the bot could sell in the auction house.
    SellVendorItemsVisitor(SellAction* action, AiObjectContext* con, bool isForAuctionToo)
        : SellItemsVisitor(action), context(con), isForAuctionToo(isForAuctionToo)
    {
    }

    AiObjectContext* context;
    bool isForAuctionToo;

    /// Sells the item when the bot has no use for it.
    bool Visit(Item* item) override
    {
        ItemUsage usage = context->GetValue<ItemUsage>("item usage", item->GetEntry())->Get();
        if (usage != ITEM_USAGE_VENDOR && (usage != ITEM_USAGE_AH || !isForAuctionToo) &&
            (usage != ITEM_USAGE_BANK || !context->GetValue<bool>("bank full")->Get()))
        {
            return true;
        }

        return SellItemsVisitor::Visit(item);
    }
};

bool SellAction::IsKept(uint32 itemId)
{
    ItemOrders const& orders = AI_VALUE(ItemOrders&, "item orders");
    auto const order = orders.find(itemId);
    return order != orders.end() && order->second != ItemOrder::Greed;
}

bool SellAction::Execute(Event event)
{
    if (std::ranges::none_of(AI_VALUE(GuidVector, "nearest npcs"), [this](ObjectGuid guid)
                             { return bot->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_VENDOR); }))
    {
        botAI->TellError("There are no vendors nearby");
        return false;
    }

    std::string const text = event.getParam();
    if (text.empty() || text == "gray" || text == "*")
    {
        SellQualityItemsVisitor visitor(this, ITEM_QUALITY_POOR, false);
        IterateItems(&visitor);
        botAI->ConsolidateItems();  // re-stack what the partial sells fragmented
        return true;
    }

    // As in cmangos without what the bot can bring to an auction house. Only with full bags some of that goes too.
    if (text == "vendor" || text == "vendor only")
    {
        constexpr uint8 FULL_BAGS = 80;
        bool const isForAuctionToo = text == "vendor" && AI_VALUE(uint8, "bag space") > FULL_BAGS && !urand(0, 10);
        SellVendorItemsVisitor visitor(this, context, isForAuctionToo);
        IterateItems(&visitor);
        botAI->ConsolidateItems();  // re-stack what the partial sells fragmented
        return true;
    }

    std::string quality = text;
    bool allClasses = false;

    size_t const split = quality.rfind(' ');
    if (split != std::string::npos && quality.substr(split + 1) == "all")
    {
        quality.erase(split);
        allClasses = true;
    }

    uint32 const maxQuality = ChatHelper::parseItemQuality(quality);
    if (maxQuality != MAX_ITEM_QUALITY)
    {
        SellQualityItemsVisitor visitor(this, maxQuality, allClasses);
        IterateItems(&visitor);
        botAI->ConsolidateItems();  // re-stack what the partial sells fragmented
        return true;
    }

    std::vector<Item*> const items = parseItems(text, ITERATE_ITEMS_IN_BAGS);
    if (items.empty())
    {
        botAI->TellError("I have no such item. Usage: s gray/*/vendor/<quality> [all]/[item link]");
        return false;
    }

    for (Item* item : items)
    {
        Sell(item, true);
    }

    return true;
}

void SellAction::Sell(FindItemVisitor* visitor)
{
    IterateItems(visitor);
    std::vector<Item*> items = visitor->GetResult();
    for (Item* item : items)
    {
        Sell(item);
    }
}

uint32 SellAction::GetQuestItemRequirement(uint32 itemId)
{
    uint32 maxRequirement = 0;

    for (auto const& questPair : botAI->GetCurrentQuestsRequiringItemId(itemId))
    {
        Quest const* quest = questPair.first;
        if (!quest)
        {
            continue;
        }

        for (uint8 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; i++)
        {
            if (quest->RequiredItemId[i] == itemId)
            {
                maxRequirement = std::max(maxRequirement, quest->RequiredItemCount[i]);
            }
        }
    }

    return maxRequirement;
}

void SellAction::Sell(Item* item, bool force)
{
    if (!item)
    {
        return;
    }

    std::ostringstream out;
    uint32 itemId = item->GetEntry();
    ItemTemplate const* proto = item->GetTemplate();

    uint32 keepRequirement = force ? 0 : GetQuestItemRequirement(itemId);

    if (!force && (proto->Class == ITEM_CLASS_TRADE_GOODS || proto->Class == ITEM_CLASS_MISC ||
                   proto->Class == ITEM_CLASS_REAGENT))
    {
        // Needed class reagents (spells in the bot's book consume them): keep exactly 2 full
        // stacks, so the sell stop point is consistent regardless of bag stack order.
        bool lowBagSpace = context->GetValue<uint8>("bag space")->Get() > 50;
        if (ItemUsageValue(botAI).IsItemNeededForUsefullSpell(proto, lowBagSpace))
        {
            keepRequirement = std::max(keepRequirement, 2u * proto->GetMaxStackSize());
        }
    }

    uint32 countToSell = item->GetCount();

    if (keepRequirement > 0)
    {
        QueryItemCountVisitor countVisitor(itemId);
        IterateItems(&countVisitor, ITERATE_ITEMS_IN_BAGS);
        uint32 totalCount = countVisitor.GetCount();

        if (totalCount <= keepRequirement)
        {
            return;
        }

        // Sell only the excess, keeping the required amount in the stack.
        uint32 excessCount = totalCount - keepRequirement;
        if (item->GetCount() > excessCount)
        {
            countToSell = excessCount;
        }
    }

    GuidVector vendors = botAI->GetAiObjectContext()->GetValue<GuidVector>("nearest npcs")->Get();

    for (ObjectGuid const vendorguid : vendors)
    {
        Creature* pCreature = bot->GetNPCIfCanInteractWith(vendorguid, UNIT_NPC_FLAG_VENDOR);
        if (!pCreature)
        {
            continue;
        }

        ObjectGuid itemguid = item->GetGUID();

        uint32 botMoney = bot->GetMoney();

        WorldPacket p(CMSG_SELL_ITEM);
        p << vendorguid << itemguid << countToSell;

        WorldPackets::Item::SellItem nicePacket(std::move(p));
        nicePacket.Read();
        bot->GetSession()->HandleSellItemOpcode(nicePacket);

        if (botAI->HasCheat(BotCheatMask::gold))
        {
            bot->SetMoney(botMoney);
        }

        out << "Selling " << chat->FormatItem(proto);
        if (keepRequirement > 0)
        {
            out << " (keeping " << keepRequirement << ")";
        }
        botAI->TellMaster(out);

        bot->PlayDistanceSound(120);
        break;
    }
}
