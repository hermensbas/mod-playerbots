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
    EmoteActionBase(PlayerbotAI* botAI, std::string const name);

    static uint32 GetNumberOfEmoteVariants(TextEmotes emote, uint8 race, uint8 gender);
    // The voice of a text emote: 0 is the first one.
    static uint32 GetRandomEmoteVariant(TextEmotes emote, Player* player);

protected:
    bool Emote(Unit* target, uint32 type, bool textEmote = false);
    bool ReceiveEmote(Player* source, uint32 emote, bool verbal = false);
    Unit* GetTarget();
    void InitEmotes();
    static std::map<std::string, uint32> emotes;
    static std::map<std::string, uint32> textEmotes;
};

/// The bot shows an emote, or answers one.
class EmoteAction : public EmoteActionBase, public Qualified
{
public:
    EmoteAction(PlayerbotAI* botAI);

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot stands with somebody, as if they talk.
class TalkAction : public EmoteActionBase
{
public:
    TalkAction(PlayerbotAI* botAI) : EmoteActionBase(botAI, "talk") {}

    bool Execute(Event event) override;
    static uint32 GetRandomEmote(Unit* unit, bool textEmote = false);
};

/// The special animation of the mount, for a rider that stands.
class RpgMountAnimAction : public Action
{
public:
    RpgMountAnimAction(PlayerbotAI* botAI) : Action(botAI, "rpg mount anim") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
