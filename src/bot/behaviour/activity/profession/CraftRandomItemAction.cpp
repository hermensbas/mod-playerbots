/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CraftRandomItemAction.h"

#include <algorithm>

#include "BotEventCounter.h"
#include "CraftValue.h"
#include "Event.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

bool CraftRandomItemAction::Execute(Event /*event*/)
{
    uint32 const spellId = AI_VALUE(uint32, "spell to craft");
    SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId) : nullptr;
    if (!spellInfo)
    {
        return false;
    }

    // The need changes with each item that it makes. Without a need it only wants to look busy. What it makes from
    // nothing and does not use itself is gone at once (PlayerbotsPlayerScript::OnPlayerCreateItem), or it would be
    // money from nothing. It keeps the skill that it gets for it.
    bool const isNeeded = AI_VALUE2(bool, "should craft spell", spellId);
    uint32 const itemId = spellInfo->Effects[EFFECT_0].ItemType;
    bool const isForShow =
        !HasReagentsForValue::CountCasts(bot, spellInfo) && !SpellToCraftValue::IsForItself(botAI, itemId);
    botAI->rpgInfo.itemForShow = isForShow ? itemId : 0;
    if ((!isNeeded && !SpellToCraftValue::IsFreeCrafter(botAI)) || !Craft(spellId, /*canBeFree*/ true))
    {
        return false;
    }

    // It is still on its way to the forge when it moves.
    if (!bot->isMoving())
    {
        botAI->rpgInfo.StartCrafting();
        sBotEventCounter.Add(bot, BotEvent::ITEM_CRAFTED);
    }

    return true;
}

bool CraftRandomItemAction::Craft(uint32 spellId, bool canBeFree)
{
    _isAtWork = false;
    if (!canBeFree)
    {
        botAI->rpgInfo.itemForShow = 0;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo ||
        !SpellToCraftValue::IsPossible(botAI, spellId, canBeFree && SpellToCraftValue::IsFreeCrafter(botAI)))
    {
        return false;
    }

    if (spellInfo->RequiresSpellFocus)
    {
        GameObject* focus = SpellToCraftValue::FindFocus(botAI, spellInfo->RequiresSpellFocus);
        if (!focus)
        {
            return false;
        }

        // The core counts half of the range of the object (GameObjectFocusCheck).
        float const range = std::max(focus->GetGOInfo()->spellFocus.dist * 0.4f, 2.0f);
        if (!bot->IsWithinDistInMap(focus, range))
        {
            return MoveNear(focus, range * 0.8f);
        }
    }

    if (bot->IsMounted())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }

    if (bot->isMoving())
    {
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }

    _isAtWork = SpellToCraftValue::Cast(botAI, spellInfo);
    LOG_DEBUG("playerbots", "[Craft] {} (level {}) makes {} ({}): {}", bot->GetName(), bot->GetLevel(),
              spellInfo->SpellName[0], spellId, _isAtWork);
    return _isAtWork;
}
