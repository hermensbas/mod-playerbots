/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "ProcessItemAction.h"

#include "BotEventCounter.h"
#include "Event.h"
#include "GuildOrderValues.h"
#include "Item.h"
#include "ItemUsageValue.h"
#include "ItemVisitors.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

MillItemAction::MillItemAction(PlayerbotAI* botAI)
    : ProcessItemAction(botAI, "mill", SPELL_EFFECT_MILLING, SKILL_INSCRIPTION, ITEM_FLAG_IS_MILLABLE)
{
}

ProspectItemAction::ProspectItemAction(PlayerbotAI* botAI)
    : ProcessItemAction(botAI, "prospect", SPELL_EFFECT_PROSPECTING, SKILL_JEWELCRAFTING, ITEM_FLAG_IS_PROSPECTABLE)
{
}

uint32 ProcessItemAction::FindSpell() const
{
    if (!botAI->HasSkill(_skill))
    {
        return 0;
    }

    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
            spellInfo && spellInfo->HasEffect(_effect) && bot->HasSpell(spellId))
        {
            return spellId;
        }
    }

    return 0;
}

Item* ProcessItemAction::FindItem(std::string const& text, std::string& reason)
{
    constexpr uint32 NEEDED_COUNT = 5;
    bool const isOrder = !text.empty() || botAI->HasGameClientMaster();
    CollectItemsVisitor visitor;
    IterateItems(&visitor);
    std::vector<Item*> const items = text.empty() ? visitor.items : parseItems(text, ITERATE_ITEMS_IN_BAGS);
    Item* best = nullptr;
    reason = "I have nothing to " + getName() + ".";
    for (Item* item : items)
    {
        ItemTemplate const* proto = item->GetTemplate();
        if (!proto->HasFlag(ItemFlags(_itemFlag)))
        {
            continue;
        }

        if (proto->RequiredSkillRank > bot->GetSkillValue(_skill))
        {
            reason = "My skill is too low to " + getName() + " " + chat->FormatItem(proto) + ".";
        }
        else if (item->GetCount() < NEEDED_COUNT)
        {
            reason = "I need a stack of at least 5 " + chat->FormatItem(proto) + " to " + getName() + ".";
        }
        else if (!isOrder && (GuildOrderHelpers::IsKept(botAI, proto->ItemId) ||
                              AI_VALUE2(ItemUsage, "item usage", proto->ItemId) == ITEM_USAGE_QUEST))
        {
            continue;
        }
        else if (!best || item->GetCount() > best->GetCount())
        {
            best = item;
        }
    }

    return best;
}

bool ProcessItemAction::Execute(Event event)
{
    bool const isOrder = event.getOwner() != nullptr;
    auto const refuse = [this, isOrder](std::string const& reason)
    {
        if (isOrder)
        {
            botAI->TellMaster(reason);
        }

        return false;
    };

    // By itself only a random bot, and when it has nothing else to do: the goods of other bots are for their player.
    if (!isOrder &&
        (!sRandomPlayerbotMgr.IsRandomBot(bot) || botAI->HasGameClientMaster() || bot->IsMounted() || bot->isMoving()))
    {
        return false;
    }

    if (bot->IsInCombat())
    {
        return refuse("I cannot " + getName() + " in a fight.");
    }

    uint32 const spellId = FindSpell();
    std::string reason = "I do not know how to " + getName() + ".";
    Item* item = spellId ? FindItem(event.getParam(), reason) : nullptr;
    if (!item)
    {
        return refuse(reason);
    }

    std::string const name = chat->FormatItem(item->GetTemplate());
    if (bot->IsNonMeleeSpellCast(false) || bot->IsInFlight() || bot->IsFlying())
    {
        return refuse("I cannot " + getName() + " " + name + " right now.");
    }

    if (bot->isMoving())
    {
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }

    if (bot->IsMounted())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }

    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    botAI->RemoveShapeshift();
    if (!botAI->CastSpell(spellId, bot, item))
    {
        return refuse("I failed to " + getName() + " " + name + ".");
    }

    sBotEventCounter.Add(bot, BotEvent::ITEM_CRAFTED);
    if (isOrder)
    {
        botAI->TellMaster("I " + getName() + " " + name);
    }

    return true;
}
