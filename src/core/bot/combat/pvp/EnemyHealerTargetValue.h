/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ENEMYHEALERTARGETVALUE_H
#define PLAYERBOTS_ENEMYHEALERTARGETVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// An enemy that casts a heal which the bot can interrupt.
class EnemyHealerTargetValue : public UnitCalculatedValue, public Qualified
{
public:
    /// The value "enemy healer target" of a bot.
    EnemyHealerTargetValue(PlayerbotAI* botAI) : UnitCalculatedValue(botAI, "enemy healer target") {}

protected:
    /// An attacker with such a cast, or nullptr.
    Unit* Calculate() override;
};

#endif
