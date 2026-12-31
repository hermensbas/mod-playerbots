/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_EMOTEACTION_H
#define PLAYERBOTS_EMOTEACTION_H

#include "Action.h"
#include "NamedObjectContext.h"
#include <map>

class Player;
class PlayerbotAI;
class Unit;

#include "SharedDefines.h"

/// The base for actions with emotes.
class EmoteActionBase : public Action
{
public:
    /// The action with this name.
    EmoteActionBase(PlayerbotAI* botAI, std::string const name);

    /// How many different sounds or texts this emote has for a race.
    static uint32 GetNumberOfEmoteVariants(TextEmotes emote, uint8 race, uint8 gender);
    /// The voice of a text emote: 0 is the first one.
    static uint32 GetRandomEmoteVariant(TextEmotes emote, Player* player);

protected:
    /// Does an emote, turned to this one. `textEmote`: with a line in the chat.
    bool Emote(Unit* target, uint32 type, bool textEmote = false);
    /// Answers the emote of a player.
    bool ReceiveEmote(Player* source, uint32 emote, bool verbal = false);
    /// A friendly player near it, or nullptr.
    Unit* GetTarget();
    /// Notes the names of all emotes.
    void InitEmotes();
    static std::map<std::string, uint32> emotes;
    static std::map<std::string, uint32> textEmotes;
};

/// The bot shows an emote, or answers one.
class EmoteAction : public EmoteActionBase, public Qualified
{
public:
    /// The action "emote" of a bot.
    EmoteAction(PlayerbotAI* botAI);

    /// Reads the order, or the packet with the emote of somebody, and does one.
    bool Execute(Event event) override;
    /// Not too often.
    bool isUseful() override;
};

/// The bot stands with somebody, as if they talk.
class TalkAction : public EmoteActionBase
{
public:
    /// The action "talk" of a bot.
    TalkAction(PlayerbotAI* botAI) : EmoteActionBase(botAI, "talk") {}

    /// Turns to somebody and does an emote.
    bool Execute(Event event) override;
    /// A random emote that fits: a guard gets a salute, for example.
    static uint32 GetRandomEmote(Unit* unit, bool textEmote = false);
};

/// The special animation of the mount, for a rider that stands.
class RpgMountAnimAction : public Action
{
public:
    /// The action "rpg mount anim" of a bot.
    RpgMountAnimAction(PlayerbotAI* botAI) : Action(botAI, "rpg mount anim") {}

    /// Shows it.
    bool Execute(Event event) override;
    /// Yes when it sits on a mount and stands still.
    bool isUseful() override;
};

#endif
