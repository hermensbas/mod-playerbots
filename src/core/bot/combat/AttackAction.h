/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ATTACKACTION_H
#define PLAYERBOTS_ATTACKACTION_H

#include "MovementActions.h"

class PlayerbotAI;

/// The base for starting a fight with somebody.
class AttackAction : public MovementAction
{
public:
    AttackAction(PlayerbotAI* botAI, std::string const name) : MovementAction(botAI, name) {}

    bool Execute(Event event) override;

    // In Stealth or Prowl: the first hit has to be an opening strike.
    static bool IsHidden(PlayerbotAI* botAI);
    // cmangos: each hit on this enemy costs the bot 10% of its health, for example by strong thorns.
    static bool HurtsToHit(Player* bot, Unit* target);

protected:
    bool Attack(Unit* target, bool with_pet = true);
};

/// The order "attack": the bot fights the target of the player.
class AttackMyTargetAction : public AttackAction
{
public:
    AttackMyTargetAction(PlayerbotAI* botAI, std::string const name = "attack my target") : AttackAction(botAI, name) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    // Not when the bot fights this enemy already: the player says it to the whole group.
    bool ShouldReactionInterruptCast() const override;
};

/// The bot fights its opponent in a duel.
class AttackDuelOpponentAction : public AttackAction
{
public:
    AttackDuelOpponentAction(PlayerbotAI* botAI, std::string const name = "attack duel opponent")
        : AttackAction(botAI, name)
    {
    }

public:
    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot strikes its enemy with its weapon.
class MeleeAction : public AttackAction
{
public:
    MeleeAction(PlayerbotAI* botAI) : AttackAction(botAI, "melee") {}

    std::string const GetTargetName() override { return "current target"; }
    bool isUseful() override;
};

#endif
