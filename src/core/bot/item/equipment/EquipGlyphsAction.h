/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EQUIPGLYPHSACTION_H
#define PLAYERBOTS_EQUIPGLYPHSACTION_H

#include "Action.h"

// 1 = major, 2 = minor dans GlyphProperties.dbc
enum class GlyphKind : uint32
{
    MAJOR = 1,
    MINOR = 2
};

/// The order "glyph equip": the bot gets these glyphs.
class EquipGlyphsAction : public Action
{
public:
    /// The action "glyph equip" of a bot.
    EquipGlyphsAction(PlayerbotAI* botAI) : Action(botAI, "glyph equip") {}
    /// Reads the numbers of the glyphs and puts them in.
    bool Execute(Event event) override;

    /// A glyph: its row in GlyphProperties.dbc, and its item.
    struct GlyphInfo
    {
        GlyphPropertiesEntry const* prop;  ///< entrée GlyphProperties.dbc
        ItemTemplate const* proto;         ///< template de l’objet glyphe
    };

private:
    /// Construit la cache {itemId -> GlyphInfo}
    static void BuildGlyphCache();
    /// What this glyph is: large or small, and for which spell. nullptr when it is none.
    static GlyphInfo const* GetGlyphInfo(uint32 itemId);

    /// Parse & valide la liste d’items glyphes
    bool CollectGlyphs(std::vector<uint32> const& itemIds, std::vector<GlyphInfo const*>& out) const;
};

#endif
