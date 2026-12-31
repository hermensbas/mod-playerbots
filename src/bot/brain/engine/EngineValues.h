/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#ifndef PLAYERBOTS_ENGINEVALUES_H
#define PLAYERBOTS_ENGINEVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;

/// Whether the action that the qualifier names is useful now.
class ActionUsefulValue : public BoolCalculatedValue, public Qualified
{
public:
    ActionUsefulValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "action useful") {}

    bool Calculate() override;
};

#endif
