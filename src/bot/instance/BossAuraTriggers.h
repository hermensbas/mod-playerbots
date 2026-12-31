/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOSSAURATRIGGERS_H
#define PLAYERBOTS_BOSSAURATRIGGERS_H

#include "GenericTriggers.h"

class PlayerbotAI;

enum BossAuraIDs
{
    SPELL_SHADOW_RESISTANCE_AURA_RANK_1 = 19876,
    SPELL_FROST_RESISTANCE_AURA_RANK_1 = 19888,
    SPELL_FIRE_RESISTANCE_AURA_RANK_1 = 19891,
    SPELL_SHADOW_RESISTANCE_AURA_RANK_2 = 19895,
    SPELL_SHADOW_RESISTANCE_AURA_RANK_3 = 19896,
    SPELL_FROST_RESISTANCE_AURA_RANK_2 = 19897,
    SPELL_FROST_RESISTANCE_AURA_RANK_3 = 19898,
    SPELL_FIRE_RESISTANCE_AURA_RANK_2 = 19899,
    SPELL_FIRE_RESISTANCE_AURA_RANK_3 = 19900,
    SPELL_ASPECT_OF_THE_WILD_RANK_1 = 20043,
    SPELL_ASPECT_OF_THE_WILD_RANK_2 = 20190,
    SPELL_ASPECT_OF_THE_WILD_RANK_3 = 27045,
    SPELL_SHADOW_RESISTANCE_AURA_RANK_4 = 27151,
    SPELL_FROST_RESISTANCE_AURA_RANK_4 = 27152,
    SPELL_FIRE_RESISTANCE_AURA_RANK_4 = 27153,
    SPELL_SHADOW_RESISTANCE_AURA_RANK_5 = 48943,
    SPELL_FROST_RESISTANCE_AURA_RANK_5 = 48945,
    SPELL_FIRE_RESISTANCE_AURA_RANK_5 = 48947,
    SPELL_ASPECT_OF_THE_WILD_RANK_4 = 49071
};

/// The raid fights this boss, and its first paladin has no Fire Resistance Aura on.
class BossFireResistanceTrigger : public Trigger
{
public:
    /// `bossName`: only for this one.
    BossFireResistanceTrigger(PlayerbotAI* botAI, std::string const bossName)
        : Trigger(botAI, bossName + " fire resistance trigger"), bossName(bossName)
    {
    }
    /// Yes for the first living paladin of the group.
    bool IsActive() override;

private:
    std::string bossName;
};

/// The raid fights this boss, and its first paladin has no Frost Resistance Aura on.
class BossFrostResistanceTrigger : public Trigger
{
public:
    /// `bossName`: only for this one.
    BossFrostResistanceTrigger(PlayerbotAI* botAI, std::string const bossName)
        : Trigger(botAI, bossName + " frost resistance trigger"), bossName(bossName)
    {
    }
    /// Yes for the first living paladin of the group.
    bool IsActive() override;

private:
    std::string bossName;
};

/// The raid fights this boss, and its first hunter has no Aspect of the Wild on.
class BossNatureResistanceTrigger : public Trigger
{
public:
    /// `bossName`: only for this one.
    BossNatureResistanceTrigger(PlayerbotAI* botAI, std::string const bossName)
        : Trigger(botAI, " nature resistance trigger"), bossName(bossName)
    {
    }
    /// Yes for the first living hunter of the group.
    bool IsActive() override;

private:
    std::string bossName;
};

/// The raid fights this boss, and its first paladin has no Shadow Resistance Aura on.
class BossShadowResistanceTrigger : public Trigger
{
public:
    /// `bossName`: only for this one.
    BossShadowResistanceTrigger(PlayerbotAI* botAI, std::string const bossName)
        : Trigger(botAI, " shadow resistance trigger"), bossName(bossName)
    {
    }
    /// Yes for the first living paladin of the group.
    bool IsActive() override;

private:
    std::string bossName;
};

#endif
