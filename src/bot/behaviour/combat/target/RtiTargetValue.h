/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTITARGETVALUE_H
#define PLAYERBOTS_RTITARGETVALUE_H

#include "TargetValue.h"

class PlayerbotAI;
class Unit;

/// The enemy with the icon of the bot.
class RtiTargetValue : public TargetValue
{
public:
    /// `type`: which icon counts: "rti" or "rti cc".
    RtiTargetValue(PlayerbotAI* botAI, std::string const type = "rti", std::string const name = "rti target")
        : TargetValue(botAI, name), type(type)
    {
    }

    /// The number of the icon with this name, or -1.
    static int32 GetRtiIndex(std::string const rti);
    /// The enemy with the icon of `rti cc`, moon by default: only for crowd control.
    static ObjectGuid GetCcIcon(PlayerbotAI* botAI);
    /// nullptr when nobody has the icon, or the bot cannot fight it.
    Unit* Calculate() override;
    static const int8 starIndex = 0;
    static const int8 circleIndex = 1;
    static const int8 diamondIndex = 2;
    static const int8 triangleIndex = 3;
    static const int8 moonIndex = 4;
    static const int8 squareIndex = 5;
    static const int8 crossIndex = 6;
    static const int8 skullIndex = 7;

private:
    std::string const type;
};

/// The enemy with the icon for "take it out of the fight".
class RtiCcTargetValue : public RtiTargetValue
{
public:
    /// Its name is "rti cc target", unless a class that builds on it gives another one.
    RtiCcTargetValue(PlayerbotAI* botAI, std::string const name = "rti cc target")
        : RtiTargetValue(botAI, "rti cc", name)
    {
    }
};

#endif
