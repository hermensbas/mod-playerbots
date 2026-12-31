/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOSSAURAACTIONS_H
#define PLAYERBOTS_BOSSAURAACTIONS_H

#include "Action.h"
#include <string>

class PlayerbotAI;

/// A paladin puts Fire Resistance Aura on for this boss.
class BossFireResistanceAction : public Action
{
public:
    /// `bossName`: only for this one.
    BossFireResistanceAction(PlayerbotAI* botAI, std::string const bossName)
        : Action(botAI, bossName + " fire resistance action"), bossName(bossName)
    {
    }
    /// Switches the strategy on, and casts it.
    bool Execute(Event event) override;
    /// Yes when its trigger says so.
    bool isUseful() override;

private:
    std::string bossName;
};

/// A paladin puts Frost Resistance Aura on for this boss.
class BossFrostResistanceAction : public Action
{
public:
    /// `bossName`: only for this one.
    BossFrostResistanceAction(PlayerbotAI* botAI, std::string const bossName)
        : Action(botAI, bossName + " frost resistance action"), bossName(bossName)
    {
    }
    /// Switches the strategy on, and casts it.
    bool Execute(Event event) override;
    /// Yes when its trigger says so.
    bool isUseful() override;

private:
    std::string bossName;
};

/// A hunter puts Aspect of the Wild on for this boss.
class BossNatureResistanceAction : public Action
{
public:
    /// `bossName`: only for this one.
    BossNatureResistanceAction(PlayerbotAI* botAI, std::string const bossName)
        : Action(botAI, bossName + " nature resistance action"), bossName(bossName)
    {
    }
    /// Switches the strategy on, and casts it.
    bool Execute(Event event) override;
    /// Yes when its trigger says so.
    bool isUseful() override;

private:
    std::string bossName;
};

/// A paladin puts Shadow Resistance Aura on for this boss.
class BossShadowResistanceAction : public Action
{
public:
    /// `bossName`: only for this one.
    BossShadowResistanceAction(PlayerbotAI* botAI, std::string const bossName)
        : Action(botAI, bossName + " shadow resistance action"), bossName(bossName)
    {
    }
    /// Switches the strategy on, and casts it.
    bool Execute(Event event) override;
    /// Yes when its trigger says so.
    bool isUseful() override;

private:
    std::string bossName;
};

#endif
