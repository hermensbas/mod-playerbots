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
    GenericWarlockStrategy(PlayerbotAI* botAI);

    std::string const getName() override { return "warlock"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::vector<NextAction> getDefaultActions() override;
    uint32 GetType() const override { return CombatStrategy::GetType() | STRATEGY_TYPE_RANGED | STRATEGY_TYPE_DPS; }
};

/// A warlock against several enemies.
class AoEWarlockStrategy : public CombatStrategy
{
public:
    AoEWarlockStrategy(PlayerbotAI* botAI) : CombatStrategy(botAI) {}

    std::string const getName() override { return "aoe"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A warlock calls an infernal in hard fights.
class WarlockBoostStrategy : public Strategy
{
public:
    WarlockBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    std::string const getName() override { return "boost"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// Empty: only its name is used.
class WarlockPetStrategy : public Strategy
{
public:
    WarlockPetStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "pet"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// A warlock takes enemies out of the fight.
class WarlockCcStrategy : public Strategy
{
public:
    WarlockCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {};

    std::string const getName() override { return "cc"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Agony.
class WarlockCurseOfAgonyStrategy : public Strategy
{
public:
    WarlockCurseOfAgonyStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of agony"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of the Elements.
class WarlockCurseOfTheElementsStrategy : public Strategy
{
public:
    WarlockCurseOfTheElementsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of elements"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Doom.
class WarlockCurseOfDoomStrategy : public Strategy
{
public:
    WarlockCurseOfDoomStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of doom"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Exhaustion.
class WarlockCurseOfExhaustionStrategy : public Strategy
{
public:
    WarlockCurseOfExhaustionStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of exhaustion"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Tongues.
class WarlockCurseOfTonguesStrategy : public Strategy
{
public:
    WarlockCurseOfTonguesStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of tongues"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

/// The warlock uses Curse of Weakness.
class WarlockCurseOfWeaknessStrategy : public Strategy
{
public:
    WarlockCurseOfWeaknessStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    std::string const getName() override { return "curse of weakness"; }
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
};

#endif
