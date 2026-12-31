/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ABOBJECTIVEVALUE_H
#define PLAYERBOTS_ABOBJECTIVEVALUE_H

#include "Value.h"
#include <optional>

/// The base in Arathi Basin that the bot chose, and when.
struct AbObjective
{
    std::optional<uint32> node;
    uint32 chosenAt = 0;
};

/// Which base in Arathi Basin the bot goes to.
class AbObjectiveValue : public ManualSetValue<AbObjective>
{
public:
    /// The value of a bot.
    AbObjectiveValue(PlayerbotAI* botAI) : ManualSetValue<AbObjective>(botAI, {}, "ab objective") {}
};

#endif
