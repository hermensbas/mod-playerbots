/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GLYPHACTIONS_H
#define PLAYERBOTS_GLYPHACTIONS_H

#include "Action.h"

class PlayerbotAI;

/// Puts the glyphs in the bags of the bot into its slots (AutoSetGlyphAction of cmangos).
class AutoSetGlyphAction : public Action
{
public:
    AutoSetGlyphAction(PlayerbotAI* botAI) : Action(botAI, "auto set glyph") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

/// "glyph [item]" and "glyph [item] <1 to 6>": the bot needs the item.
class GlyphAction : public Action
{
public:
    GlyphAction(PlayerbotAI* botAI) : Action(botAI, "glyph") {}

    bool Execute(Event event) override;

private:
    bool TellWanted();
};

#endif
