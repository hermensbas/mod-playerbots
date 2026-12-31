/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "OpenItemAction.h"
#include "AiObjectContext.h"
#include "ItemTemplate.h"
#include "LootObjectStack.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "WorldPacket.h"

bool OpenItemAction::Execute(Event /*event*/)
{
    if (Item* item = botAI->FindOpenableItem())
    {
        uint8 bag = item->GetBagSlot();  // Retrieves the bag slot (0 for main inventory)
        uint8 slot = item->GetSlot();    // Retrieves the actual slot inside the bag

        OpenItem(item, bag, slot);
        return true;
    }

    if (Item* item = botAI->FindOpenJunkItem())
    {
        return UseItemAuto(item);
    }

    return false;
}

bool OpenRandomItemAction::isUseful()
{
    // The box becomes its loot target, so not while it still loots something else.
    return !bot->IsInCombat() && !bot->IsMounted() && !bot->isMoving() && !bot->InBattleground() &&
           !botAI->HasGameClientMaster() && AI_VALUE(LootObject, "loot target").IsEmpty();
}

void OpenItemAction::OpenItem(Item* item, uint8 bag, uint8 slot)
{
    ObjectGuid const itemGuid = item->GetGUID();
    std::ostringstream out;
    out << "Opened item: " << item->GetTemplate()->Name1;

    // The core keeps what is in all opened items of the server in one table, without a lock.
    WorldPacket* packet = new WorldPacket(CMSG_OPEN_ITEM, 2);
    *packet << bag << slot;
    bot->GetSession()->QueuePacket(packet);

    // Store the item GUID as the loot target
    LootObject lootObject;
    lootObject.guid = itemGuid;
    botAI->GetAiObjectContext()->GetValue<LootObject>("loot target")->Set(lootObject);

    botAI->TellMaster(out.str());
}
