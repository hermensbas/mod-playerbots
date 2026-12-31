/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWPLAYERNEARBYVALUE_H
#define PLAYERBOTS_NEWPLAYERNEARBYVALUE_H

#include "ObjectGuid.h"
#include "Value.h"

class PlayerbotAI;

/// A player near the bot that it has not seen before.
class NewPlayerNearbyValue : public CalculatedValue<ObjectGuid>
{
public:
    /// The value "new player nearby" of a bot.
    NewPlayerNearbyValue(PlayerbotAI* botAI) : CalculatedValue<ObjectGuid>(botAI, "new player nearby") {}

    /// The first player whom the bot has not greeted yet.
    ObjectGuid Calculate() override;
};

/// The players that the bot has seen before.
class AlreadySeenPlayersValue : public ManualSetValue<GuidSet&>
{
public:
    /// The value "already seen players" of a bot.
    AlreadySeenPlayersValue(PlayerbotAI* botAI) : ManualSetValue<GuidSet&>(botAI, data, "already seen players") {}

    GuidSet data;
};

#endif
