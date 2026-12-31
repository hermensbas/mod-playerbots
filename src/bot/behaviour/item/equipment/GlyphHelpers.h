/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GLYPHHELPERS_H
#define PLAYERBOTS_GLYPHHELPERS_H

#include <vector>

#include "Define.h"

class Item;
class PlayerbotAI;

struct ItemTemplate;

/// Glyphs as real items (GlyphValues and AutoSetGlyphAction of cmangos).
namespace GlyphHelpers
{
/// A glyph, and the place for it.
struct WantedGlyph
{
    uint32 itemId;
    uint8 slot;
};

/// The glyphs of its build that the bot does not have yet, for a slot that is free or has a glyph that it does not
/// want. The most important one first. Nothing with the cheat, or when the player chose the glyphs.
std::vector<WantedGlyph> GetMissing(PlayerbotAI* botAI);
/// The number of the glyph in the item (GlyphProperties.dbc), or 0.
uint32 GetGlyph(ItemTemplate const* proto);
/// A slot for this kind of glyph: a free one, or else the first. MAX_GLYPH_SLOT_INDEX when there is none.
uint8 FindSlot(PlayerbotAI* botAI, uint32 glyph);
/// As the client does it. The item is gone after the cast.
bool Use(PlayerbotAI* botAI, Item* item, uint8 slot);
}  // namespace GlyphHelpers

#endif
