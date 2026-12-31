/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGQUESTGIVERVALUE_H
#define PLAYERBOTS_NEWRPGQUESTGIVERVALUE_H

#include "Value.h"

class PlayerbotAI;

/// Somebody near the bot who has a quest for it, or takes one.
class NewRpgQuestGiverValue : public ObjectGuidCalculatedValue
{
public:
    /// The search looks at all NPCs and objects around the bot and builds quest menus. Reset it after a talk, or when
    /// the bot gives up on a quest giver.
    NewRpgQuestGiverValue(PlayerbotAI* botAI) : ObjectGuidCalculatedValue(botAI, "new rpg quest giver", 4000) {}

    /// The nearest one that the bot can reach.
    ObjectGuid Calculate() override;
};

#endif
