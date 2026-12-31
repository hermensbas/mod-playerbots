/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOCKPICKTARGETVALUE_H
#define PLAYERBOTS_LOCKPICKTARGETVALUE_H

#include "ObjectGuid.h"
#include "Value.h"

class PlayerbotAI;

/// "lockpick": the locked door or chest that the rogue goes to, and since when.
struct LockpickTarget
{
    ObjectGuid object;
    // Another map can have an object with the same GUID.
    uint32 mapId{0};
    uint32 instanceId{0};
    uint32 since{0};
};

/// The lock that the bot should pick.
class LockpickTargetValue : public ManualSetValue<LockpickTarget>
{
public:
    /// The value of a bot.
    LockpickTargetValue(PlayerbotAI* botAI) : ManualSetValue<LockpickTarget>(botAI, {}, "lockpick target") {}
};

#endif
