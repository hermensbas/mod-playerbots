/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTSECURITY_H
#define PLAYERBOTS_PLAYERBOTSECURITY_H

#include "Common.h"
#include "ObjectGuid.h"
#include <map>

class Player;

enum PlayerbotSecurityLevel : uint32
{
    PLAYERBOT_SECURITY_DENY_ALL = 0,
    PLAYERBOT_SECURITY_TALK = 1,
    PLAYERBOT_SECURITY_INVITE = 2,
    PLAYERBOT_SECURITY_ALLOW_ALL = 3
};

enum DenyReason
{
    PLAYERBOT_DENY_NONE,
    PLAYERBOT_DENY_LOW_LEVEL,
    PLAYERBOT_DENY_GEARSCORE,
    PLAYERBOT_DENY_NOT_YOURS,
    PLAYERBOT_DENY_IS_BOT,
    PLAYERBOT_DENY_OPPOSING,
    PLAYERBOT_DENY_DEAD,
    PLAYERBOT_DENY_FAR,
    PLAYERBOT_DENY_INVITE,
    PLAYERBOT_DENY_FULL_GROUP,
    PLAYERBOT_DENY_NOT_LEADER,
    PLAYERBOT_DENY_IS_LEADER,
    PLAYERBOT_DENY_BG,
    PLAYERBOT_DENY_LFG
};

/// Says what a player may order this bot to do.
class PlayerbotSecurity
{
public:
    /// Finds out to whose account the bot belongs.
    PlayerbotSecurity(Player* const bot);

    /// What this player may do. `reason`: gets why it is not more. `ignoreGroup`: do not look at their groups.
    PlayerbotSecurityLevel LevelFor(Player* from, DenyReason* reason = nullptr, bool ignoreGroup = false);
    /// May this player do that? `silent`: do not tell them why not.
    bool CheckLevelFor(PlayerbotSecurityLevel level, bool silent, Player* from, bool ignoreGroup = false);

private:
    Player* const bot;
    uint32 account;
    std::map<ObjectGuid, std::map<std::string, time_t> > whispers;
};

#endif
