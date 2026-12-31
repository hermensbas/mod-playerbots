/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICPALADINSTRATEGY_H
#define PLAYERBOTS_GENERICPALADINSTRATEGY_H

#include "CombatStrategy.h"

class PlayerbotAI;

/// What all paladins do in a fight.
class GenericPaladinStrategy : public CombatStrategy
{
public:
    GenericPaladinStrategy(PlayerbotAI* botAI);

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "paladin"; }
};

/// A paladin takes poison, diseases and magic away.
class PaladinCureStrategy : public Strategy
{
public:
    PaladinCureStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "cure"; }
};

/// Empty: a paladin has no strong spells here.
class PaladinBoostStrategy : public Strategy
{
public:
    PaladinBoostStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "boost"; }
};

/// A paladin scares undead and demons away.
class PaladinCcStrategy : public Strategy
{
public:
    PaladinCcStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "cc"; }
};

/// A healing paladin also fights when nobody needs it.
class PaladinHealerDpsStrategy : public Strategy
{
public:
    PaladinHealerDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "healer dps"; }
};

#endif
