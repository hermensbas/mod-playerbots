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
    /// For the spell "evasion".
    CastEvasionAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "evasion") {}
};

/// The bot casts Cloak of Shadows on itself.
class CastCloakOfShadowsAction : public CastBuffSpellAction
{
public:
    /// For the spell "cloak of shadows".
    CastCloakOfShadowsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cloak of shadows") {}
};

/// The bot casts Hunger for Blood on its enemy.
class CastHungerForBloodAction : public CastBuffSpellAction
{
public:
    /// For the spell "hunger for blood".
    CastHungerForBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "hunger for blood") {}

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
};

/// The bot casts Sprint on itself.
class CastSprintAction : public CastBuffSpellAction
{
public:
    /// For the spell "sprint".
    CastSprintAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "sprint") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The rogue hides. Not in a fight, and not with a flag.
class CastStealthAction : public CastBuffSpellAction
{
public:
    /// For the spell "stealth".
    CastStealthAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "stealth") {}

    /// Not when its enemy is too far away.
    bool isUseful() override;
    /// Yes outside of a fight and without a flag.
    bool isPossible() override;
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The rogue stops hiding.
class UnstealthAction : public Action
{
public:
    /// The action "unstealth" of a bot.
    UnstealthAction(PlayerbotAI* botAI) : Action(botAI, "unstealth") {}

    /// Ends it.
    bool Execute(Event event) override;
};

/// Changes between the strategies of a hidden rogue and one that everybody sees.
class CheckStealthAction : public Action
{
public:
    /// The action "check stealth" of a bot.
    CheckStealthAction(PlayerbotAI* botAI) : Action(botAI, "check stealth") {}

    /// Switches the strategies.
    bool Execute(Event event) override;
    /// Always.
    bool isPossible() override { return true; }
};

/// The bot casts Kick on its enemy.
class CastKickAction : public CastSpellAction
{
public:
    /// For the spell "kick".
    CastKickAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "kick") {}
};

/// Feint lowers the threat. Only in a group, and not against players.
class CastFeintAction : public CastMeleeSpellAction
{
public:
    /// For the spell "feint".
    CastFeintAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "feint") {}
    /// Yes in a group, when the enemy is no player.
    bool isUseful() override;
};

/// The bot casts Cold Blood on itself.
class CastColdBloodAction : public CastBuffSpellAction
{
public:
    /// For the spell "cold blood".
    CastColdBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cold blood") {}
};

/// The bot uses Dismantle against an enemy near it.
class CastDismantleAction : public CastMeleeSpellAction
{
public:
    /// For the spell "dismantle".
    CastDismantleAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "dismantle") {}
};

/// The bot uses Distract.
class CastDistractAction : public CastSpellAction
{
public:
    /// For the spell "distract".
    CastDistractAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "distract") {}
};

/// The rogue vanishes, and alone it forgets its enemy. Not with a flag.
class CastVanishAction : public CastBuffSpellAction
{
public:
    /// For the spell "vanish".
    CastVanishAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "vanish") {}

    /// Vanishes, and forgets the enemy when it fights alone.
    bool Execute(Event event) override;
    /// Yes without a flag.
    bool isUseful() override;
};

/// The bot puts Blind on its enemy.
class CastBlindAction : public CastDebuffSpellAction
{
public:
    /// For the spell "blind".
    CastBlindAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "blind") {}
};

/// The bot casts Blade Flurry on itself.
class CastBladeFlurryAction : public CastBuffSpellAction
{
public:
    /// For the spell "blade flurry".
    CastBladeFlurryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blade flurry") {}
};

/// The bot casts Adrenaline Rush on itself.
class CastAdrenalineRushAction : public CastBuffSpellAction
{
public:
    /// For the spell "adrenaline rush".
    CastAdrenalineRushAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "adrenaline rush") {}
};

/// The bot casts Shadow Dance on itself.
class CastShadowDanceAction : public CastBuffSpellAction
{
public:
    /// For the spell "shadow dance".
    CastShadowDanceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadow dance") {}
};

/// The bot casts Preparation on itself.
class CastPreparationAction : public CastBuffSpellAction
{
public:
    /// For the spell "preparation".
    CastPreparationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "preparation") {}
};

/// The bot casts Shadowstep on its enemy.
class CastShadowstepAction : public CastSpellAction
{
public:
    /// For the spell "shadowstep".
    CastShadowstepAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "shadowstep") {}
};

/// The bot uses Premeditation.
class CastPremeditationAction : public CastSpellAction
{
public:
    /// For the spell "premeditation".
    CastPremeditationAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "premeditation") {}
};

/// The bot uses Killing Spree against an enemy near it.
class CastKillingSpreeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "killing spree".
    CastKillingSpreeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "killing spree") {}
};

/// The bot uses Kick on a healer of the enemy.
class CastKickOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "kick".
    CastKickOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "kick") {}
};

/// Envenom, with the talent Master Poisoner.
class CastEnvenomAction : public CastMeleeSpellAction
{
public:
    /// For the spell "envenom".
    CastEnvenomAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "envenom") {}

    /// Yes from 35 energy on.
    bool isUseful() override;
    /// Yes with the talent.
    bool isPossible() override;
};

/// Tricks of the Trade gives threat to the main tank.
class CastTricksOfTheTradeOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "tricks of the trade".
    CastTricksOfTheTradeOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "tricks of the trade", true)
    {
    }

    /// Yes when the tank is within 20 yards.
    bool isUseful() override;
};

/// The rogue puts its best poison on the weapon in the main hand.
class UseBestMainHandPoisonAction : public UseItemAction
{
public:
    /// The action "best main hand poison" of a bot.
    UseBestMainHandPoisonAction(PlayerbotAI* botAI) : UseItemAction(botAI, "best main hand poison") {}

    /// Deadly Poison on the faster weapon, Instant Poison on the slower one.
    bool Execute(Event event) override;
    /// Always.
    bool isPossible() override { return true; }
};

/// The rogue puts its best poison on the weapon in the off hand.
class UseBestOffHandPoisonAction : public UseItemAction
{
public:
    /// The action "best off hand poison" of a bot.
    UseBestOffHandPoisonAction(PlayerbotAI* botAI) : UseItemAction(botAI, "best off hand poison") {}

    /// Should this rogue slow its enemies down: in a battleground, when it has the poison?
    static bool WantsCrippling(PlayerbotAI* botAI);
    /// The enchantment that Crippling Poison puts on a weapon.
    static uint32 GetCripplingEnchant();
    /// Crippling Poison in a battleground, else the one that fits to the weapon.
    bool Execute(Event event) override;
    /// Always.
    bool isPossible() override { return true; }
};

/// Fan of Knives on several enemies.
class FanOfKnivesAction : public CastMeleeSpellAction
{
public:
    /// For the spell "fan of knives".
    FanOfKnivesAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "fan of knives") {}

    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

#endif
