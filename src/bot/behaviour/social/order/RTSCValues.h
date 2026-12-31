/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RTSCVALUES_H
#define PLAYERBOTS_RTSCVALUES_H

#include "NamedObjectContext.h"
#include "TravelMgr.h"
#include "Value.h"

class PlayerbotAI;

/// Where the player cast the spell for "rtsc".
class SeeSpellLocationValue : public LogCalculatedValue<WorldPosition>
{
public:
    /// Its name is "see spell location", unless a class that builds on it gives another one.
    SeeSpellLocationValue(PlayerbotAI* botAI, std::string const name = "see spell location")
        : LogCalculatedValue(botAI, name) {};

    /// Is it the same place?
    bool EqualToLast(WorldPosition value) override;
    /// The place as somebody set it.
    WorldPosition Calculate() override;
};

/// Whether the player has chosen this bot for "rtsc".
class RTSCSelectedValue : public ManualSetValue<bool>
{
public:
    /// `defaultvalue`: chosen as long as nobody says it.
    RTSCSelectedValue(PlayerbotAI* botAI, bool defaultvalue = false, std::string const name = "RTSC selected")
        : ManualSetValue(botAI, defaultvalue, name) {};
};

/// What the next spell for "rtsc" does.
class RTSCNextSpellActionValue : public ManualSetValue<std::string>
{
public:
    /// `defaultvalue`: what it does as long as nobody says it.
    RTSCNextSpellActionValue(PlayerbotAI* botAI, std::string const defaultvalue = "",
                             std::string const name = "RTSC next spell action")
        : ManualSetValue(botAI, defaultvalue, name) {};
};

/// A place that the player saved with "rtsc".
class RTSCSavedLocationValue : public ManualSetValue<WorldPosition>, public Qualified
{
public:
    /// Unset is map 0 at 0,0,0, which WorldPosition reads as false. WorldPosition() is on
    /// MAPID_INVALID, which it reads as set.
    RTSCSavedLocationValue(PlayerbotAI* botAI, WorldPosition defaultvalue = WorldPosition(0, 0.0f, 0.0f),
                           std::string const name = "RTSC saved location")
        : ManualSetValue(botAI, defaultvalue, name) {};

    /// The place as text.
    std::string const Save() override;
    /// Reads the place.
    bool Load(std::string const text) override;
};

#endif
