/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PALADINBUFFSTRATEGIES_H
#define PLAYERBOTS_PALADINBUFFSTRATEGIES_H

#include "Strategy.h"

class PlayerbotAI;

/// The paladin should give Blessing of Wisdom.
class PaladinBuffManaStrategy : public Strategy
{
public:
    PaladinBuffManaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bwisdom"; }
};

/// The paladin should give Blessing of Sanctuary.
class PaladinBuffHealthStrategy : public Strategy
{
public:
    PaladinBuffHealthStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bsanc"; }
};

/// The paladin should give Blessing of Might.
class PaladinBuffDpsStrategy : public Strategy
{
public:
    PaladinBuffDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bmight"; }
};

/// The paladin keeps Devotion Aura on.
class PaladinBuffArmorStrategy : public Strategy
{
public:
    PaladinBuffArmorStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "barmor"; }
};

/// The paladin keeps Retribution Aura on.
class PaladinBuffAoeStrategy : public Strategy
{
public:
    PaladinBuffAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "baoe"; }
};

/// The paladin keeps Concentration Aura on.
class PaladinBuffCastStrategy : public Strategy
{
public:
    PaladinBuffCastStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bcast"; }
};

/// The paladin keeps Crusader Aura on.
class PaladinBuffSpeedStrategy : public Strategy
{
public:
    PaladinBuffSpeedStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bspeed"; }
};

/// The paladin keeps Righteous Fury on.
class PaladinBuffThreatStrategy : public Strategy
{
public:
    PaladinBuffThreatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bthreat"; }
};

/// The paladin should give Blessing of Kings.
class PaladinBuffStatsStrategy : public Strategy
{
public:
    PaladinBuffStatsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "bkings"; }
};

/// The paladin keeps Shadow Resistance Aura on.
class PaladinShadowResistanceStrategy : public Strategy
{
public:
    PaladinShadowResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "rshadow"; }
};

/// The paladin keeps Frost Resistance Aura on.
class PaladinFrostResistanceStrategy : public Strategy
{
public:
    PaladinFrostResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "rfrost"; }
};

/// The paladin keeps Fire Resistance Aura on.
class PaladinFireResistanceStrategy : public Strategy
{
public:
    PaladinFireResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    std::string const getName() override { return "rfire"; }
};

#endif
