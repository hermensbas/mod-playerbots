/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ATTACKERCOUNTVALUES_H
#define PLAYERBOTS_ATTACKERCOUNTVALUES_H

#include "NamedObjectContext.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// How many enemies near the bot fight against the group.
class AttackerCountValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "attackers count", unless a class that builds on it gives another one.
    AttackerCountValue(PlayerbotAI* botAI, std::string const name = "attackers count")
        : Uint8CalculatedValue(botAI, name)
    {
    }

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Counts the attackers in sight.
    uint8 Calculate() override;
};

/// How many enemies attack the bot itself.
class MyAttackerCountValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "my attackers count", unless a class that builds on it gives another one.
    MyAttackerCountValue(PlayerbotAI* botAI, std::string const name = "my attackers count")
        : Uint8CalculatedValue(botAI, name)
    {
    }

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Counts those that attack it now.
    uint8 Calculate() override;
};

/// Whether the enemy attacks the bot, or a tank that should have it.
class HasAggroValue : public BoolCalculatedValue, public Qualified
{
public:
    /// Its name is "has aggro", unless a class that builds on it gives another one.
    HasAggroValue(PlayerbotAI* botAI, std::string const name = "has aggro") : BoolCalculatedValue(botAI, name) {}

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// Yes also when there is no enemy.
    bool Calculate() override;
};

/// How strong the group is against its enemies, in percent.
class BalancePercentValue : public Uint8CalculatedValue, public Qualified
{
public:
    /// Its name is "balance percentage", unless a class that builds on it gives another one.
    BalancePercentValue(PlayerbotAI* botAI, std::string const name = "balance percentage")
        : Uint8CalculatedValue(botAI, name)
    {
    }

    /// The unit that the parameter names.
    Unit* GetTarget();
    /// 100 = both the same, 200 = two times as strong or more. Elites and bosses count more.
    uint8 Calculate() override;
};

#endif
