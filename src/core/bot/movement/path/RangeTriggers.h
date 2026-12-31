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

/// Frozen, rooted, stunned or confused.
bool CannotFollow(Unit* target);

/// The target of the bot or one of its attackers.
bool IsEnemyWithin(PlayerbotAI* botAI, float distance);

/// The enemy is too near for a spell, and the bot can win some distance.
class EnemyTooCloseForSpellTrigger : public Trigger
{
public:
    /// The trigger "enemy too close for spell" of a bot.
    EnemyTooCloseForSpellTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for spell") {}

    /// Yes when it is near, cannot follow fast enough, and nobody needs a heal.
    bool IsActive() override;
};

/// The enemy is too near for a bow or a gun.
class EnemyTooCloseForAutoShotTrigger : public Trigger
{
public:
    /// The trigger "enemy too close for auto shot" of a bot.
    EnemyTooCloseForAutoShotTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy too close for auto shot") {}

    /// Yes when it is near, and the hunter can get away from it.
    bool IsActive() override;
};

/// The enemy is very near.
class EnemyIsCloseTrigger : public Trigger
{
public:
    /// The trigger "enemy is close" of a bot.
    EnemyIsCloseTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy is close") {}

    /// Yes when it is.
    bool IsActive() override;
};

/// The enemy is not farther away than this.
class EnemyInRangeTrigger : public Trigger
{
public:
    /// `distance`: how near.
    EnemyInRangeTrigger(PlayerbotAI* botAI, std::string const name, float distance)
        : Trigger(botAI, name), distance(distance)
    {
    }

    /// Yes when it is near enough.
    bool IsActive() override;

private:
    float distance;
};

/// An enemy player that can still move is this close: one that attacks the bot, or also the one that the bot fights.
class CloseEnemyPlayerTrigger : public Trigger
{
public:
    /// `distance`: how near. `onlyAttackers`: only one that attacks the bot.
    CloseEnemyPlayerTrigger(PlayerbotAI* botAI, std::string const name, float distance, bool onlyAttackers = false)
        : Trigger(botAI, name), distance(distance), onlyAttackers(onlyAttackers)
    {
    }

    /// Yes when there is one.
    bool IsActive() override;

private:
    float distance;
    bool onlyAttackers;
};

/// The enemy is near enough to strike it.
class EnemyWithinMeleeTrigger : public Trigger
{
public:
    /// The trigger "enemy within melee" of a bot.
    EnemyWithinMeleeTrigger(PlayerbotAI* botAI) : Trigger(botAI, "enemy within melee") {}

    /// Yes when it is.
    bool IsActive() override;
};

/// Somebody is farther away than this, or the bot cannot see it.
class OutOfRangeTrigger : public Trigger
{
public:
    /// `distance`: how far.
    OutOfRangeTrigger(PlayerbotAI* botAI, std::string const name, float distance)
        : Trigger(botAI, name), distance(distance)
    {
    }

    /// Yes when it is.
    bool IsActive() override;
    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }

protected:
    float distance;
};

/// The enemy is too far away to strike it.
class EnemyOutOfMeleeTrigger : public OutOfRangeTrigger
{
public:
    /// The trigger "enemy out of melee range" of a bot.
    EnemyOutOfMeleeTrigger(PlayerbotAI* botAI)
        : OutOfRangeTrigger(botAI, "enemy out of melee range", sPlayerbotAIConfig.MeleeDistance)
    {
    }

    /// Yes when it is.
    bool IsActive() override;
};

/// In a raid: the enemy is too far away for a spell.
class EnemyOutOfSpellRangeTrigger : public OutOfRangeTrigger
{
public:
    /// The trigger "enemy out of spell range" of a bot.
    EnemyOutOfSpellRangeTrigger(PlayerbotAI* botAI);

    /// Only in raids. Elsewhere a bot walks up to the range of the spell that it wants to cast.
    bool IsActive() override;
};

/// In a raid: the member that needs a heal is too far away.
class PartyMemberToHealOutOfSpellRangeTrigger : public OutOfRangeTrigger
{
public:
    /// The trigger "party member to heal out of spell range" of a bot.
    PartyMemberToHealOutOfSpellRangeTrigger(PlayerbotAI* botAI);

    /// Yes when the member is too far away or out of sight.
    bool IsActive() override;
    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override { return "party member to heal"; }
};

/// From cmangos: how far the bot is from its place next to the one that it follows ("wander").
class WanderFarTrigger : public Trigger
{
public:
    /// The trigger "wander far" of a bot.
    WanderFarTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander far") {}

    /// Yes above "wandermax".
    bool IsActive() override;
};

/// The bot is a little too far from its leader.
class WanderMediumTrigger : public Trigger
{
public:
    /// The trigger "wander medium" of a bot.
    WanderMediumTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander medium") {}

    /// Yes between "wandermin" and "wandermax".
    bool IsActive() override;
};

/// The bot is near enough to its leader.
class WanderNearTrigger : public Trigger
{
public:
    /// The trigger "wander near" of a bot.
    WanderNearTrigger(PlayerbotAI* botAI) : Trigger(botAI, "wander near") {}

    /// Yes below "wandermin".
    bool IsActive() override;
};

/// The bot is too near to a kind of creature.
class TooCloseToCreatureTrigger : public Trigger
{
public:
    /// The trigger "too close to creature trigger" of a bot.
    TooCloseToCreatureTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too close to creature trigger") {}

    /// Is such a creature within the range?
    bool TooCloseToCreature(uint32 creatureId, float range, bool alive = true);
};

/// The bot is too near to a member with a certain debuff.
class TooCloseToPlayerWithDebuffTrigger : public Trigger
{
public:
    /// The trigger "too cloose to player with debuff trigger" of a bot.
    TooCloseToPlayerWithDebuffTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too cloose to player with debuff trigger")
    {
    }

    /// Is a member with this debuff within the range?
    bool TooCloseToPlayerWithDebuff(uint32 spellId, float range);
};

/// The bot is too far from a member with a certain aura.
class TooFarFromPlayerWithAuraTrigger : public Trigger
{
public:
    /// The trigger "too far from player with aura trigger" of a bot.
    TooFarFromPlayerWithAuraTrigger(PlayerbotAI* botAI) : Trigger(botAI, "too far from player with aura trigger") {}

    /// Is a member with this aura further away than the range?
    bool TooFarFromPlayerWithAura(uint32 spellId, float range, bool selfInclude = false);
};

#endif
