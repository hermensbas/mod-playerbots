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
    GroupMembersValue(PlayerbotAI* botAI) : ObjectGuidListCalculatedValue(botAI, "group members", 2 * IN_MILLISECONDS)
    {
    }

    GuidVector Calculate() override;
};

/// Whether the bot follows its group, or leads it.
class IsFollowingPartyValue : public BoolCalculatedValue
{
public:
    IsFollowingPartyValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "following party") {}

    bool Calculate() override;
};

/// Whether all of these values are true.
class BoolANDValue : public BoolCalculatedValue, public Qualified
{
public:
    BoolANDValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "bool and") {}

    bool Calculate() override;
};

/// Whether these values are true for all bots of the group.
class GroupBoolANDValue : public BoolCalculatedValue, public Qualified
{
public:
    GroupBoolANDValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group bool and") {}

    bool Calculate() override;
};

/// Whether these values are true for one bot of the group.
class GroupBoolORValue : public BoolCalculatedValue, public Qualified
{
public:
    GroupBoolORValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group bool or") {}

    bool Calculate() override;
};

/// Whether the group can go on: nobody is dead, weak or far away.
class GroupReadyValue : public BoolCalculatedValue, public Qualified
{
public:
    GroupReadyValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "group ready", 4 * IN_MILLISECONDS) {}

    bool Calculate() override;
};

#endif
