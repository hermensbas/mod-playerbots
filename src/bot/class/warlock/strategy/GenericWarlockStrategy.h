/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICWARLOCKSTRATEGY_H
#define PLAYERBOTS_GENERICWARLOCKSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all warlocks do in a fight.
class GenericWarlockStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    GenericWarlockStrategy(PlayerbotAI* botAI);

    /// Its name: "warlock".
    std::string const getName() override { return "warlock"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// What it does when nothing else is needed.
    std::vector<NextAction> getDefaultActions() override;
    /// It fights from a distance and makes damage.
    uint32 GetType() const override { return CombatStrategy::GetType() | STRATEGY_TYPE_RANGED | STRATEGY_TYPE_DPS; }
};

/// A warlock against several enemies.
class AoEWarlockStrategy : public CombatStrategy
{
public:
    /// The strategy of a bot.
    AoEWarlockStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    /// Its name: "aoe".
    std::string const getName() override { return "aoe"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A warlock calls an infernal in hard fights.
class WarlockBoostStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// Its name: "boost".
    std::string const getName() override { return "boost"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// Empty: only its name is used.
class WarlockPetStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockPetStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "pet".
    std::string const getName() override { return "pet"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A warlock takes enemies out of the fight.
class WarlockCcStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    /// Its name: "cc".
    std::string const getName() override { return "cc"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Agony.
class WarlockCurseOfAgonyStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfAgonyStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of agony".
    std::string const getName() override { return "curse of agony"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of the Elements.
class WarlockCurseOfTheElementsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfTheElementsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of elements".
    std::string const getName() override { return "curse of elements"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Doom.
class WarlockCurseOfDoomStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfDoomStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of doom".
    std::string const getName() override { return "curse of doom"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Exhaustion.
class WarlockCurseOfExhaustionStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfExhaustionStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of exhaustion".
    std::string const getName() override { return "curse of exhaustion"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Tongues.
class WarlockCurseOfTonguesStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfTonguesStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of tongues".
    std::string const getName() override { return "curse of tongues"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Weakness.
class WarlockCurseOfWeaknessStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    WarlockCurseOfWeaknessStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "curse of weakness".
    std::string const getName() override { return "curse of weakness"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
