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
    /// The action "auto set glyph" of a bot.
    AutoSetGlyphAction(PlayerbotAI* botAI) : Action(botAI, "auto set glyph") {}

    /// Yes outside of a fight, when it stands still and has no player.
    bool isUseful() override;
    /// Puts in the first one that it has.
    bool Execute(Event event) override;
};

/// "glyph [item]" and "glyph [item] <1 to 6>": the bot needs the item.
class GlyphAction : public Action
{
public:
    /// The action "glyph" of a bot.
    GlyphAction(PlayerbotAI* botAI) : Action(botAI, "glyph") {}

    /// Reads the order: uses a glyph, takes one out, or tells what it wants.
    bool Execute(Event event) override;

private:
    /// Tells which glyphs the bot does not have yet.
    bool TellWanted();
};

#endif
