/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ULDVALUECONTEXT_H
#define PLAYERBOTS_ULDVALUECONTEXT_H

#include "NamedObjectContext.h"
#include "Value.h"

// The number of the boss that these hold for, see UlduarHoldMultiplier. 0 = none.
class RaidUlduarValueContext : public NamedObjectContext<UntypedValue>
{
public:
    RaidUlduarValueContext()
    {
        creators["ulduar no follow"] = &RaidUlduarValueContext::no_follow;
        creators["ulduar no tank face"] = &RaidUlduarValueContext::no_tank_face;
    }

private:
    static UntypedValue* no_follow(PlayerbotAI* botAI)
    {
        return new ManualSetValue<uint32>(botAI, 0, "ulduar no follow");
    }
    static UntypedValue* no_tank_face(PlayerbotAI* botAI)
    {
        return new ManualSetValue<uint32>(botAI, 0, "ulduar no tank face");
    }
};

#endif
