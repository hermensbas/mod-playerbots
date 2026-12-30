/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DISTANCEVALUE_H
#define PLAYERBOTS_DISTANCEVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

class DistanceValue : public FloatCalculatedValue, public Qualified
{
public:
    DistanceValue(PlayerbotAI* botAI, std::string const name = "distance") : FloatCalculatedValue(botAI, name) {}

    float Calculate() override;
};

// From the bot to its place next to the one that it follows. 0 when it follows nobody.
class FollowDistanceValue : public FloatCalculatedValue
{
public:
    FollowDistanceValue(PlayerbotAI* botAI) : FloatCalculatedValue(botAI, "follow distance", CHECK_INTERVAL) {}

    float Calculate() override;

private:
    // To find the place costs a search for a way.
    static constexpr int32 CHECK_INTERVAL = 500;
};

class InsideTargetValue : public BoolCalculatedValue, public Qualified
{
public:
    InsideTargetValue(PlayerbotAI* botAI, std::string const name = "inside target") : BoolCalculatedValue(botAI, name)
    {
    }

    bool Calculate() override;
};

#endif
