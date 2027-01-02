/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LootValues.h"
#include "LootStore.h"
#include "Playerbots.h"

LootTemplateAccess const* GetLootTemplate(ObjectGuid guid, LootType type)
{
    LootTemplate const* lTemplate = nullptr;

    if (guid.IsCreature())
    {
        CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(guid.GetEntry());

        if (info)
        {
            if (type == LOOT_CORPSE)
            {
                lTemplate = LootTemplates_Creature.GetLootFor(info->lootid);
            }
            else if (type == LOOT_PICKPOCKETING && info->pickpocketLootId)
            {
                lTemplate = LootTemplates_Pickpocketing.GetLootFor(info->pickpocketLootId);
            }
            else if (type == LOOT_SKINNING && info->SkinLootId)
            {
                lTemplate = LootTemplates_Skinning.GetLootFor(info->SkinLootId);
            }
        }
    }
    else if (guid.IsGameObject())
    {
        GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(guid.GetEntry());
        if (info && info->GetLootId() != 0)
        {
            if (type == LOOT_CORPSE)
            {
                lTemplate = LootTemplates_Gameobject.GetLootFor(info->GetLootId());
            }
            else if (type == LOOT_FISHINGHOLE)
            {
                lTemplate = LootTemplates_Fishing.GetLootFor(info->GetLootId());
            }
        }
    }
    else if (guid.IsItem())
    {
        // The guid of an item has no entry in the core. For a loot list the entry is the number of the guid.
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(guid.GetCounter());

        if (proto)
        {
            if (type == LOOT_CORPSE)
            {
                lTemplate = LootTemplates_Item.GetLootFor(proto->ItemId);
            }
            else if (type == LOOT_DISENCHANTING && proto->DisenchantID)
            {
                lTemplate = LootTemplates_Disenchant.GetLootFor(proto->DisenchantID);
            }
            if (type == LOOT_MILLING)
            {
                lTemplate = LootTemplates_Milling.GetLootFor(proto->ItemId);
            }
            if (type == LOOT_PROSPECTING)
            {
                lTemplate = LootTemplates_Prospecting.GetLootFor(proto->ItemId);
            }
        }
    }

    LootTemplateAccess const* lTemplateA = reinterpret_cast<LootTemplateAccess const*>(lTemplate);

    return lTemplateA;
}
