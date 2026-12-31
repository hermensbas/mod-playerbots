/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHOOSETARGETACTIONS_H
#define PLAYERBOTS_CHOOSETARGETACTIONS_H

#include "AttackAction.h"

class PlayerbotAI;

/// The bot fights the best enemy for spells on an area.
class DpsAoeAction : public AttackAction
{
public:
    /// The action "dps aoe" of a bot.
    DpsAoeAction(PlayerbotAI* botAI) : AttackAction(botAI, "dps aoe") {}

    /// Its target is the value "dps aoe target".
    std::string const GetTargetName() override { return "dps aoe target"; }
};

/// A damage dealer fights the best enemy.
class DpsAssistAction : public AttackAction
{
public:
    /// The action "dps assist" of a bot.
    DpsAssistAction(PlayerbotAI* botAI) : AttackAction(botAI, "dps assist") {}

    /// Its target is the value "dps target".
    std::string const GetTargetName() override { return "dps target"; }
    /// Yes when there is a good target. Not while the bot carries a flag.
    bool isUseful() override;
};

/// A tank fights the enemy that needs a tank most.
class TankAssistAction : public AttackAction
{
public:
    /// The action "tank assist" of a bot.
    TankAssistAction(PlayerbotAI* botAI) : AttackAction(botAI, "tank assist") {}

    /// Its target is the value "tank target".
    std::string const GetTargetName() override { return "tank target"; }
};

/// An aggressive bot fights an enemy near it.
class AggressiveTargetAction : public AttackAction
{
public:
    /// The action "aggressive target" of a bot.
    AggressiveTargetAction(PlayerbotAI* botAI) : AttackAction(botAI, "aggressive target") {}

    /// Its target is the value "aggressive target".
    std::string const GetTargetName() override { return "aggressive target"; }
    /// Yes outside of a fight.
    bool isUseful() override;
};

/// The bot looks for a creature to fight, and attacks or pulls it.
class AttackAnythingAction : public AttackAction
{
public:
    /// The action "attack anything" of a bot.
    AttackAnythingAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack anything") {}

    /// Its target is the value "grind target".
    std::string const GetTargetName() override { return "grind target"; }
    /// Attacks it, or lets the strategy "pull" do it.
    bool Execute(Event event) override;
    /// Yes when the bot is healthy and there is a creature that it can beat.
    bool isUseful() override;
    /// Yes when there is a target.
    bool isPossible() override;
};

/// The bot fights the enemy with the least health.
class AttackLeastHpTargetAction : public AttackAction
{
public:
    /// The action "attack least hp target" of a bot.
    AttackLeastHpTargetAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack least hp target") {}

    /// Its target is the value "least hp target".
    std::string const GetTargetName() override { return "least hp target"; }
};

/// The bot fights a player of the other side.
class AttackEnemyPlayerAction : public AttackAction
{
public:
    /// The action "attack enemy player" of a bot.
    AttackEnemyPlayerAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack enemy player") {}

    /// Its target is the value "enemy player target".
    std::string const GetTargetName() override { return "enemy player target"; }
    /// Yes where fights between players are allowed. With a flag only against somebody very near.
    bool isUseful() override;
};

/// The bot fights the enemy with its icon.
class AttackRtiTargetAction : public AttackAction
{
public:
    /// The action "attack rti target" of a bot.
    AttackRtiTargetAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack rti target") {}

    /// Its target is the value "rti target".
    std::string const GetTargetName() override { return "rti target"; }
    /// Attacks it.
    bool Execute(Event event) override;
    /// Not for a healer.
    bool isUseful() override;
};

/// The bot fights the enemy with the flag.
class AttackEnemyFlagCarrierAction : public AttackAction
{
public:
    /// The action "attack enemy flag carrier" of a bot.
    AttackEnemyFlagCarrierAction(PlayerbotAI* botAI) : AttackAction(botAI, "attack enemy flag carrier") {}

    /// Its target is the value "enemy flag carrier".
    std::string const GetTargetName() override { return "enemy flag carrier"; }
    /// Yes when the enemy with the flag is near enough.
    bool isUseful() override;
};

/// The bot forgets its enemy, for example because it is dead.
class DropTargetAction : public Action
{
public:
    /// The action "drop target" of a bot.
    DropTargetAction(PlayerbotAI* botAI) : Action(botAI, "drop target") {}

    /// Forgets it, and ends the attack of the bot and its pet.
    bool Execute(Event event) override;
};

/// The order "target me": the bot selects the player who says it.
class TargetRequesterAction : public Action
{
public:
    /// The action "target me" of a bot.
    TargetRequesterAction(PlayerbotAI* botAI) : Action(botAI, "target me") {}

    /// Selects the player.
    bool Execute(Event event) override;
};

#endif
