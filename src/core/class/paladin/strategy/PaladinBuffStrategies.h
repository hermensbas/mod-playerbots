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
    /// The strategy of a bot.
    PaladinBuffManaStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bwisdom".
    std::string const getName() override { return "bwisdom"; }
};

/// The paladin should give Blessing of Sanctuary.
class PaladinBuffHealthStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffHealthStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bsanc".
    std::string const getName() override { return "bsanc"; }
};

/// The paladin should give Blessing of Might.
class PaladinBuffDpsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffDpsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bmight".
    std::string const getName() override { return "bmight"; }
};

/// The paladin keeps Devotion Aura on.
class PaladinBuffArmorStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffArmorStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "barmor".
    std::string const getName() override { return "barmor"; }
};

/// The paladin keeps Retribution Aura on.
class PaladinBuffAoeStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffAoeStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "baoe".
    std::string const getName() override { return "baoe"; }
};

/// The paladin keeps Concentration Aura on.
class PaladinBuffCastStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffCastStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bcast".
    std::string const getName() override { return "bcast"; }
};

/// The paladin keeps Crusader Aura on.
class PaladinBuffSpeedStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffSpeedStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bspeed".
    std::string const getName() override { return "bspeed"; }
};

/// The paladin keeps Righteous Fury on.
class PaladinBuffThreatStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffThreatStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bthreat".
    std::string const getName() override { return "bthreat"; }
};

/// The paladin should give Blessing of Kings.
class PaladinBuffStatsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinBuffStatsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "bkings".
    std::string const getName() override { return "bkings"; }
};

/// The paladin keeps Shadow Resistance Aura on.
class PaladinShadowResistanceStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinShadowResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "rshadow".
    std::string const getName() override { return "rshadow"; }
};

/// The paladin keeps Frost Resistance Aura on.
class PaladinFrostResistanceStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinFrostResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "rfrost".
    std::string const getName() override { return "rfrost"; }
};

/// The paladin keeps Fire Resistance Aura on.
class PaladinFireResistanceStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PaladinFireResistanceStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "rfire".
    std::string const getName() override { return "rfire"; }
};

#endif
