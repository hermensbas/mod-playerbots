/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUPLEADERVALUE_H
#define PLAYERBOTS_GROUPLEADERVALUE_H

#include "Value.h"

class PlayerbotAI;
class Unit;

/// Whom the bot follows: the one it was told to, else the leader of the group.
class GroupLeaderValue : public UnitCalculatedValue
{
public:
    /// Its name is "group leader", unless a class that builds on it gives another one.
    GroupLeaderValue(PlayerbotAI* botAI, std::string const name = "group leader") : UnitCalculatedValue(botAI, name) {}

    /// nullptr when it follows nobody.
    Unit* Calculate() override;
};

#endif
