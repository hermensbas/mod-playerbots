/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GlyphActions.h"

#include "DBCStores.h"
#include "Event.h"
#include "GlyphHelpers.h"
#include "ObjectMgr.h"
#include "Playerbots.h"

bool AutoSetGlyphAction::isUseful()
{
    return !bot->IsInCombat() && !bot->isMoving() && !bot->IsMounted() && !botAI->HasGameClientMaster();
}

bool AutoSetGlyphAction::Execute(Event /*event*/)
{
    for (GlyphHelpers::WantedGlyph const& glyph : GlyphHelpers::GetMissing(botAI))
    {
        if (Item* item = bot->GetItemByEntry(glyph.itemId); item && GlyphHelpers::Use(botAI, item, glyph.slot))
        {
            botAI->SetNextCheckDelay(6 * IN_MILLISECONDS);
            return true;
        }
    }

    return false;
}

bool GlyphAction::Execute(Event event)
{
    std::string const text = event.getParam();
    // From cmangos: "glyph wanted" and "glyph remove 2".
    if (text == "wanted")
    {
        return TellWanted();
    }

    if (text.starts_with("remove "))
    {
        uint32 const number = atoi(text.substr(7).c_str());
        if (!number || number > MAX_GLYPH_SLOT_INDEX || !bot->GetGlyph(number - 1))
        {
            botAI->TellError("I have no glyph in this slot. Say: glyph remove <1 to 6>");
            return false;
        }

        if (GlyphPropertiesEntry const* glyph = sGlyphPropertiesStore.LookupEntry(bot->GetGlyph(number - 1)))
        {
            bot->RemoveAurasDueToSpell(glyph->SpellId);
        }

        bot->SetGlyph(number - 1, 0, true);
        bot->SendTalentsInfoData(false);
        SET_AI_VALUE(bool, "custom_glyphs", true);
        botAI->TellMaster("The glyph is gone");
        return true;
    }

    ItemIds const itemIds = chat->parseItems(text);
    Item* item = itemIds.empty() ? nullptr : bot->GetItemByEntry(*itemIds.begin());
    uint32 const glyph = item ? GlyphHelpers::GetGlyph(item->GetTemplate()) : 0;
    if (!glyph)
    {
        botAI->TellError("I have no such glyph. Say: glyph [item], or glyph [item] <1 to 6> for a slot");
        return false;
    }

    std::size_t const end = text.rfind("|r");
    uint32 const wanted = end == std::string::npos ? 0 : atoi(text.substr(end + 2).c_str());
    uint8 const slot = wanted && wanted <= MAX_GLYPH_SLOT_INDEX ? wanted - 1 : GlyphHelpers::FindSlot(botAI, glyph);
    if (slot >= MAX_GLYPH_SLOT_INDEX || !GlyphHelpers::Use(botAI, item, slot))
    {
        botAI->TellError("I cannot use this glyph there");
        return false;
    }

    // From now on the choice of the player.
    SET_AI_VALUE(bool, "custom_glyphs", true);
    botAI->TellMaster("I use " + chat->FormatItem(item->GetTemplate()));
    return true;
}

bool GlyphAction::TellWanted()
{
    std::string names;
    for (GlyphHelpers::WantedGlyph const& glyph : GlyphHelpers::GetMissing(botAI))
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(glyph.itemId))
        {
            names += " " + chat->FormatItem(proto) + (bot->HasItemCount(glyph.itemId) ? " (in my bags)" : "");
        }
    }

    botAI->TellMaster(names.empty() ? "I need no glyph" : "I want:" + names);
    return true;
}
