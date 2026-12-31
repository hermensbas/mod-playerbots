/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GROUPVALUES_H
#define PLAYERBOTS_GROUPVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// All members of the group. Without a group only the bot.
class GroupMembersValue : public ObjectGuidListCalculatedValue
{
public:
    /// The value "group members" of a bot, looked up again after 2 seconds.
    GroupMembersValue(PlayerbotAI* botAI) : ObjectGuidListCalculatedValue(botAI, "group members", 2 * IN_MILLISECONDS)
    {
    }

    /// Those that are online.
    GuidVector Calculate() override;
};

/// Whether the bot follows its group, or leads it.
class IsFollowingPartyValue : public BoolCalculatedValue
{
public:
    /// The value "following party" of a bot.
    IsFollowingPartyValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "following party") {}

    /// Yes when it follows or leads.
    bool Calculate() override;
};

/// Whether all of these values are true.
class BoolANDValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "bool and" of a bot.
    BoolANDValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "bool and") {}

    /// The parameter is a list of names with commas between them.
    bool Calculate() override;
};

/// Whether these values are true for all bots of the group.
class GroupBoolANDValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "group bool and" of a bot.
    GroupBoolANDValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group bool and") {}

    /// The parameter is a list of names with commas between them.
    bool Calculate() override;
};

/// Whether these values are true for one bot of the group.
class GroupBoolORValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "group bool or" of a bot.
    GroupBoolORValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group bool or") {}

    /// The parameter is a list of names with commas between them.
    bool Calculate() override;
};

/// Whether the group can go on: nobody is dead, weak or far away.
class GroupReadyValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "group ready" of a bot, looked up again after 4 seconds.
    GroupReadyValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group ready", 4 * IN_MILLISECONDS) {}

    /// Looks at each member. In a dungeon all must be near.
    bool Calculate() override;
};

#endif
