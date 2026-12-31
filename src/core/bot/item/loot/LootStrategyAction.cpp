/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LootStrategyAction.h"
#include "ChatHelper.h"
#include "Event.h"
#include "LootAction.h"
#include "LootObjectStack.h"
#include "LootStrategyValue.h"
#include "PlayerbotRepository.h"
#include "Playerbots.h"

void LootStrategyAction::TellSkipped()
{
    std::string text;
    for (uint32 const itemId : AI_VALUE(std::set<uint32>&, "skip loot list"))
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
        {
            text += chat->FormatItem(proto);
        }
    }

    for (uint32 const entry : AI_VALUE(std::set<uint32>&, "skip object list"))
    {
        if (GameObjectTemplate const* object = sObjectMgr->GetGameObjectTemplate(entry))
        {
            text += (text.empty() ? "" : ", ") + object->name;
        }
    }

    if (!text.empty())
    {
        botAI->TellMaster("I never take: " + text);
    }
}

// "!" adds to the lists, "-!" takes away.
void LootStrategyAction::Skip(std::string const& text)
{
    bool const isToAdd = text.starts_with('!');
    auto const change = [isToAdd](std::set<uint32>& list, uint32 id)
    {
        if (isToAdd)
        {
            list.insert(id);
        }
        else
        {
            list.erase(id);
        }
    };
    for (uint32 const itemId : chat->parseItems(text))
    {
        change(AI_VALUE(std::set<uint32>&, "skip loot list"), itemId);
        if (isToAdd)
        {
            AI_VALUE(std::set<uint32>&, "always loot list").erase(itemId);
        }
    }

    for (ObjectGuid const& guid : chat->parseGameobjects(text))
    {
        if (GameObject const* object = botAI->GetGameObject(guid))
        {
            change(AI_VALUE(std::set<uint32>&, "skip object list"), object->GetEntry());
        }
    }

    AI_VALUE(LootObjectStack*, "available loot")->Clear();
    PlayerbotRepository::instance().Save(botAI);
    TellSkipped();
}

bool LootStrategyAction::Execute(Event event)
{
    std::string const strategy = event.getParam();

    std::set<uint32>& alwaysLootItems = AI_VALUE(std::set<uint32>&, "always loot list");
    Value<LootStrategy*>* lootStrategy = context->GetValue<LootStrategy*>("loot strategy");

    if (strategy == "?")
    {
        {
            std::ostringstream out;
            out << "Loot strategy: ";
            out << lootStrategy->Get()->GetName();
            botAI->TellMaster(out);
        }

        {
            std::ostringstream out;
            out << "Always loot items: ";

            for (uint32 itemId : alwaysLootItems)
            {
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
                if (!proto)
                {
                    continue;
                }

                out << chat->FormatItem(proto);
            }

            botAI->TellMaster(out);
        }

        TellSkipped();
    }
    else if (strategy == "clear")
    {
        alwaysLootItems.clear();
        AI_VALUE(std::set<uint32>&, "skip loot list").clear();
        AI_VALUE(std::set<uint32>&, "skip object list").clear();
        PlayerbotRepository::instance().Save(botAI);
        botAI->TellMaster("My loot lists are empty");
    }
    else if (strategy.starts_with('!') || strategy.starts_with("-!"))
    {
        Skip(strategy);
    }
    else
    {
        ItemIds items = chat->parseItems(strategy);

        if (items.size() == 0)
        {
            LootStrategy* changed = LootStrategyValue::Change(lootStrategy->Get(), strategy);
            lootStrategy->Set(changed ? changed : LootStrategyValue::instance(strategy));
            PlayerbotRepository::instance().Save(botAI);

            std::ostringstream out;
            out << "Loot strategy set to " << lootStrategy->Get()->GetName();
            botAI->TellMaster(out);
            return true;
        }

        bool remove = strategy.size() > 1 && strategy.substr(0, 1) == "-";
        bool query = strategy.size() > 1 && strategy.substr(0, 1) == "?";
        for (uint32 itemid : items)
        {
            if (query)
            {
                if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemid))
                {
                    std::ostringstream out;
                    out << (StoreLootAction::IsLootAllowed(itemid, botAI) ? "|cFF000000Will loot "
                                                                          : "|c00FF0000Won't loot ")
                        << ChatHelper::FormatItem(proto);
                    botAI->TellMaster(out.str());
                }
            }
            else if (remove)
            {
                std::set<uint32>::iterator j = alwaysLootItems.find(itemid);
                if (j != alwaysLootItems.end())
                {
                    alwaysLootItems.erase(j);
                }

                AI_VALUE(std::set<uint32>&, "skip loot list").erase(itemid);
                botAI->TellMaster("Item(s) removed from always loot list");
            }
            else
            {
                alwaysLootItems.insert(itemid);
                // "Never" is asked first, so it must go.
                AI_VALUE(std::set<uint32>&, "skip loot list").erase(itemid);
                botAI->TellMaster("Item(s) added to always loot list");
            }
        }

        if (!query)
        {
            PlayerbotRepository::instance().Save(botAI);
        }
    }

    return true;
}
