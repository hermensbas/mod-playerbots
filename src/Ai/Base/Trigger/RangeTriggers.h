/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RANGETRIGGERS_H
#define PLAYERBOTS_RANGETRIGGERS_H

#include "PlayerbotAIConfig.h"
#include "Trigger.h"

class PlayerbotAI;

// Frozen, rooted, stunned or confused.
bool CannotFollow(Unit* target);

// The target of the bot or one of its attackers.
bool IsEnemyWithin(PlayerbotAI* botAI, float distance);

class EnemyTooCloseForSpellTrigger : public Trigger
{
public:
    EnemyTooCloseForSpellTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for spell") {}

    bool IsActive() override;
};

class EnemyTooCloseForShootTrigger : public Trigger
{
public:
    EnemyTooCloseForShootTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for shoot") {}

    bool IsActive() override;
};

class EnemyTooCloseForAutoShotTrigger : public Trigger
{
public:
    EnemyTooCloseForAutoShotTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for auto shot") {}

    bool IsActive() override;
};

class EnemyTooCloseForMeleeTrigger : public Trigger
{
public:
    EnemyTooCloseForMeleeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for melee", 5) {}

    bool IsActive() override;
};

class EnemyIsCloseTrigger : public Trigger
{
public:
    EnemyIsCloseTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy is close") {}

    bool IsActive() override;
};

class EnemyInRangeTrigger : public Trigger
{
public:
    EnemyInRangeTrigger(PlayerbotAI* botAI, std::string const name, float distance)
        : Trigger(botAI, name), distance(distance)
    {
    }

    bool IsActive() override;

private:
    float distance;
};

// An enemy player that can still move is this close: one that attacks the bot, or also the one that the bot fights.
class CloseEnemyPlayerTrigger : public Trigger
{
public:
    CloseEnemyPlayerTrigger(PlayerbotAI* botAI, std::string const name, float distance, bool onlyAttackers = false)
        : Trigger(botAI, name), distance(distance), onlyAttackers(onlyAttackers)
    {
    }

    bool IsActive() override;

private:
    float distance;
    bool onlyAttackers;
};

class EnemyWithinMeleeTrigger : public Trigger
{
public:
    EnemyWithinMeleeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy within melee") {}

    bool IsActive() override;
};

class OutOfRangeTrigger : public Trigger
{
public:
    OutOfRangeTrigger(PlayerbotAI* botAI, std::string const name, float distance)
        : Trigger(botAI, name), distance(distance)
    {
    }

    bool IsActive() override;
    std::string const GetTargetName() override { return "current target"; }

protected:
    float distance;
};

class EnemyOutOfMeleeTrigger : public OutOfRangeTrigger
{
public:
    EnemyOutOfMeleeTrigger(PlayerbotAI* botAI)
        : OutOfRangeTrigger(botAI, "enemy out of melee range", sPlayerbotAIConfig.MeleeDistance)
    {
    }

    bool IsActive() override;
};

class EnemyOutOfSpellRangeTrigger : public OutOfRangeTrigger
{
public:
    EnemyOutOfSpellRangeTrigger(PlayerbotAI* botAI);

    // Only in raids. Elsewhere a bot walks up to the range of the spell that it wants to cast.
    bool IsActive() override;
};

class PartyMemberToHealOutOfSpellRangeTrigger : public OutOfRangeTrigger
{
public:
    PartyMemberToHealOutOfSpellRangeTrigger(PlayerbotAI* botAI);

    bool IsActive() override;
    std::string const GetTargetName() override { return "party member to heal"; }
};

// From cmangos: how far the bot is from its place next to the one that it follows ("wander").
class WanderFarTrigger : public Trigger
{
public:
    WanderFarTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander far") {}

    bool IsActive() override;
};

class WanderMediumTrigger : public Trigger
{
public:
    WanderMediumTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander medium") {}

    bool IsActive() override;
};

class WanderNearTrigger : public Trigger
{
public:
    WanderNearTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander near") {}

    bool IsActive() override;
};

class FarFromMasterTrigger : public Trigger
{
public:
    FarFromMasterTrigger(PlayerbotAI* botAI, std::string const name = "far from master", float distance = 12.0f,
                         int32 checkInterval = 50)
        : Trigger(botAI, name, checkInterval), distance(distance)
    {
    }

    bool IsActive() override;

private:
    float distance;
};

class OutOfReactRangeTrigger : public FarFromMasterTrigger
{
public:
    OutOfReactRangeTrigger(PlayerbotAI* botAI) : FarFromMasterTrigger(botAI, "out of react range", 50.0f, 5) {}
};

class TooCloseToCreatureTrigger : public Trigger
{
public:
    TooCloseToCreatureTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too close to creature trigger") {}

    bool TooCloseToCreature(uint32 creatureId, float range, bool alive = true);
};

class TooCloseToPlayerWithDebuffTrigger : public Trigger
{
public:
    TooCloseToPlayerWithDebuffTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too cloose to player with debuff trigger") {}

    bool TooCloseToPlayerWithDebuff(uint32 spellId, float range);
};

class TooFarFromPlayerWithAuraTrigger : public Trigger
{
public:
    TooFarFromPlayerWithAuraTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too far from player with aura trigger") {}

    bool TooFarFromPlayerWithAura(uint32 spellId, float range, bool selfInclude = false);
};

#endif
