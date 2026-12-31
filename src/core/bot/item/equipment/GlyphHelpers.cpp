/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GlyphHelpers.h"

#include <algorithm>
#include <array>

#include "DBCStores.h"
#include "PlayerbotFactory.h"
#include "Playerbots.h"
#include "SpellMgr.h"

namespace
{
/// Major, minor, major, minor and so on, with the level that opens it (Spell::EffectApplyGlyph).
struct GlyphSlot
{
    uint8 index;
    uint8 level;
};
constexpr std::array<GlyphSlot, MAX_GLYPH_SLOT_INDEX> SLOTS = {{{0, 15}, {1, 15}, {3, 30}, {2, 50}, {4, 70}, {5, 80}}};

/// Is this glyph of the right size for this slot?
bool FitsIn(Player* bot, uint32 glyph, uint8 slot)
{
    GlyphSlotEntry const* slotEntry = sGlyphSlotStore.LookupEntry(bot->GetGlyphSlot(slot));
    GlyphPropertiesEntry const* glyphEntry = sGlyphPropertiesStore.LookupEntry(glyph);
    return slotEntry && glyphEntry && slotEntry->TypeFlags == glyphEntry->TypeFlags;
}
}  // namespace

uint32 GlyphHelpers::GetGlyph(ItemTemplate const* proto)
{
    if (proto->Class != ITEM_CLASS_GLYPH)
    {
        return 0;
    }

    for (_Spell const& itemSpell : proto->Spells)
    {
        if (SpellInfo const* spellInfo = itemSpell.SpellId > 0 ? sSpellMgr->GetSpellInfo(itemSpell.SpellId) : nullptr)
        {
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                if (effect.Effect == SPELL_EFFECT_APPLY_GLYPH)
                {
                    return uint32(effect.MiscValue);
                }
            }
        }
    }

    return 0;
}

std::vector<GlyphHelpers::WantedGlyph> GlyphHelpers::GetMissing(PlayerbotAI* botAI)
{
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    if (botAI->HasCheat(BotCheatMask::glyph) || AI_VALUE(bool, "custom_glyphs") ||
        (sPlayerbotAIConfig.LimitTalentsExpansion && bot->GetLevel() <= 70))
    {
        return {};
    }

    std::vector<uint32> const& wanted =
        sPlayerbotAIConfig.ParsedSpecGlyph[bot->getClass()][PlayerbotFactory::GetGlyphTab(bot)];
    std::array<uint32, MAX_GLYPH_SLOT_INDEX> glyphs{};
    for (std::size_t i = 0; i < std::min<std::size_t>(wanted.size(), SLOTS.size()); ++i)
    {
        if (ItemTemplate const* proto = wanted[i] ? sObjectMgr->GetItemTemplate(wanted[i]) : nullptr;
            proto && proto->RequiredLevel <= bot->GetLevel())
        {
            glyphs[i] = GetGlyph(proto);
        }
    }

    // What it has already stays where it is.
    std::array<bool, MAX_GLYPH_SLOT_INDEX> isTaken{};
    for (uint8 slot = 0; slot < MAX_GLYPH_SLOT_INDEX; ++slot)
    {
        isTaken[slot] = bot->GetGlyph(slot) && std::ranges::find(glyphs, bot->GetGlyph(slot)) != glyphs.end();
    }

    std::vector<WantedGlyph> missing;
    for (std::size_t i = 0; i < glyphs.size(); ++i)
    {
        bool const hasIt =
            std::ranges::any_of(SLOTS, [&](GlyphSlot const& slot) { return bot->GetGlyph(slot.index) == glyphs[i]; });
        if (!glyphs[i] || hasIt)
        {
            continue;
        }

        for (GlyphSlot const& slot : SLOTS)
        {
            if (slot.level <= bot->GetLevel() && !isTaken[slot.index] && FitsIn(bot, glyphs[i], slot.index))
            {
                isTaken[slot.index] = true;
                missing.push_back({wanted[i], slot.index});
                break;
            }
        }
    }

    return missing;
}

uint8 GlyphHelpers::FindSlot(PlayerbotAI* botAI, uint32 glyph)
{
    Player* bot = botAI->GetBot();
    uint8 found = MAX_GLYPH_SLOT_INDEX;
    for (GlyphSlot const& slot : SLOTS)
    {
        if (slot.level > bot->GetLevel() || !FitsIn(bot, glyph, slot.index))
        {
            continue;
        }

        if (!bot->GetGlyph(slot.index))
        {
            return slot.index;
        }

        if (found == MAX_GLYPH_SLOT_INDEX)
        {
            found = slot.index;
        }
    }

    return found;
}

bool GlyphHelpers::Use(PlayerbotAI* botAI, Item* item, uint8 slot)
{
    Player* bot = botAI->GetBot();
    uint32 const spellId = item->GetTemplate()->Spells[0].SpellId;
    if (bot->IsMounted() || bot->IsInCombat() || bot->isMoving() || bot->CanUseItem(item) != EQUIP_ERR_OK ||
        !FitsIn(bot, GetGlyph(item->GetTemplate()), slot))
    {
        return false;
    }

    // The core refuses an item in the form of an animal.
    botAI->RemoveShapeshift();
    LOG_DEBUG("playerbots", "[Glyph] {} (level {}) puts {} in slot {}", bot->GetName(), bot->GetLevel(),
              item->GetTemplate()->Name1, slot);
    WorldPacket packet(CMSG_USE_ITEM);
    packet << item->GetBagSlot() << item->GetSlot() << uint8(1) << spellId << item->GetGUID() << uint32(slot)
           << uint8(0) << uint32(TARGET_FLAG_NONE);
    bot->GetSession()->HandleUseItemOpcode(packet);
    return true;
}
