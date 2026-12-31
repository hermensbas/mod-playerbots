/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ROGUEACTIONS_H
#define PLAYERBOTS_ROGUEACTIONS_H

#include "GenericSpellActions.h"
#include "UseItemAction.h"

class PlayerbotAI;

/// The bot casts Evasion on itself.
class CastEvasionAction : public CastBuffSpellAction
{
public:
    CastEvasionAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "evasion") {}
};

/// The bot casts Cloak of Shadows on itself.
class CastCloakOfShadowsAction : public CastBuffSpellAction
{
public:
    CastCloakOfShadowsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cloak of shadows") {}
};

/// The bot casts Hunger for Blood on its enemy.
class CastHungerForBloodAction : public CastBuffSpellAction
{
public:
    CastHungerForBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "hunger for blood") {}

    std::string const GetTargetName() override { return "current target"; }
};

/// The bot casts Sprint on itself.
class CastSprintAction : public CastBuffSpellAction
{
public:
    CastSprintAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "sprint") {}

    std::string const GetTargetName() override { return "self target"; }
};

/// The rogue hides. Not in a fight, and not with a flag.
class CastStealthAction : public CastBuffSpellAction
{
public:
    CastStealthAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "stealth") {}

    bool isUseful() override;
    bool isPossible() override;
    std::string const GetTargetName() override { return "self target"; }
};

/// The rogue stops hiding.
class UnstealthAction : public Action
{
public:
    UnstealthAction(PlayerbotAI* botAI) : Action(botAI, "unstealth") {}

    bool Execute(Event event) override;
};

/// Changes between the strategies of a hidden rogue and one that everybody sees.
class CheckStealthAction : public Action
{
public:
    CheckStealthAction(PlayerbotAI* botAI) : Action(botAI, "check stealth") {}

    bool Execute(Event event) override;
    bool isPossible() override { return true; }
};

/// The bot casts Kick on its enemy.
class CastKickAction : public CastSpellAction
{
public:
    CastKickAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "kick") {}
};

/// Feint lowers the threat. Only in a group, and not against players.
class CastFeintAction : public CastMeleeSpellAction
{
public:
    CastFeintAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "feint") {}
    bool isUseful() override;
};

/// The bot casts Cold Blood on itself.
class CastColdBloodAction : public CastBuffSpellAction
{
public:
    CastColdBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cold blood") {}
};

/// The bot uses Dismantle against an enemy near it.
class CastDismantleAction : public CastMeleeSpellAction
{
public:
    CastDismantleAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "dismantle") {}
};

/// The bot uses Distract.
class CastDistractAction : public CastSpellAction
{
public:
    CastDistractAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "distract") {}
};

/// The rogue vanishes, and alone it forgets its enemy. Not with a flag.
class CastVanishAction : public CastBuffSpellAction
{
public:
    CastVanishAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "vanish") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

/// The bot puts Blind on its enemy.
class CastBlindAction : public CastDebuffSpellAction
{
public:
    CastBlindAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "blind") {}
};

/// The bot casts Blade Flurry on itself.
class CastBladeFlurryAction : public CastBuffSpellAction
{
public:
    CastBladeFlurryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blade flurry") {}
};

/// The bot casts Adrenaline Rush on itself.
class CastAdrenalineRushAction : public CastBuffSpellAction
{
public:
    CastAdrenalineRushAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "adrenaline rush") {}
};

/// The bot casts Shadow Dance on itself.
class CastShadowDanceAction : public CastBuffSpellAction
{
public:
    CastShadowDanceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadow dance") {}
};

/// The bot casts Preparation on itself.
class CastPreparationAction : public CastBuffSpellAction
{
public:
    CastPreparationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "preparation") {}
};

/// The bot casts Shadowstep on its enemy.
class CastShadowstepAction : public CastSpellAction
{
public:
    CastShadowstepAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowstep") {}
};

/// The bot uses Premeditation.
class CastPremeditationAction : public CastSpellAction
{
public:
    CastPremeditationAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "premeditation") {}
};

/// The bot uses Killing Spree against an enemy near it.
class CastKillingSpreeAction : public CastMeleeSpellAction
{
public:
    CastKillingSpreeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "killing spree") {}
};

/// The bot uses Kick on a healer of the enemy.
class CastKickOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    CastKickOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "kick") {}
};

/// Envenom, with the talent Master Poisoner.
class CastEnvenomAction : public CastMeleeSpellAction
{
public:
    CastEnvenomAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "envenom") {}

    bool isUseful() override;
    bool isPossible() override;
};

/// Tricks of the Trade gives threat to the main tank.
class CastTricksOfTheTradeOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastTricksOfTheTradeOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "tricks of the trade", true)
    {
    }

    bool isUseful() override;
};

/// The rogue puts its best poison on the weapon in the main hand.
class UseBestMainHandPoisonAction : public UseItemAction
{
public:
    UseBestMainHandPoisonAction(PlayerbotAI* botAI) : UseItemAction(botAI, "best main hand poison") {}

    bool Execute(Event event) override;
    bool isPossible() override { return true; }
};

/// The rogue puts its best poison on the weapon in the off hand.
class UseBestOffHandPoisonAction : public UseItemAction
{
public:
    UseBestOffHandPoisonAction(PlayerbotAI* botAI) : UseItemAction(botAI, "best off hand poison") {}

    static bool WantsCrippling(PlayerbotAI* botAI);
    static uint32 GetCripplingEnchant();
    bool Execute(Event event) override;
    bool isPossible() override { return true; }
};

/// Fan of Knives on several enemies.
class FanOfKnivesAction : public CastMeleeSpellAction
{
public:
    FanOfKnivesAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "fan of knives") {}

    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

#endif
