/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DRUIDACTIONS_H
#define PLAYERBOTS_DRUIDACTIONS_H

#include "GenericSpellActions.h"
#include "SharedDefines.h"
#include "Value.h"

class PlayerbotAI;
class Unit;

/// The bot puts Faerie Fire on its enemy.
class CastFaerieFireAction : public CastDebuffSpellAction
{
public:
    /// For the spell "faerie fire".
    CastFaerieFireAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "faerie fire") {}
};

/// The bot casts Faerie Fire (Feral) on its enemy.
class CastFaerieFireFeralAction : public CastSpellAction
{
public:
    /// For the spell "faerie fire (feral)".
    CastFaerieFireFeralAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "faerie fire (feral)") {}
};

/// The bot heals itself with Regrowth.
class CastRegrowthAction : public CastHealingSpellAction
{
public:
    /// For the spell "regrowth".
    CastRegrowthAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "regrowth") {}
};

/// The bot heals itself with Healing Touch.
class CastHealingTouchAction : public CastHealingSpellAction
{
public:
    /// For the spell "healing touch".
    CastHealingTouchAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "healing touch") {}
};

/// The bot heals the member that needs it most with Rejuvenation.
class CastRejuvenationOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "rejuvenation".
    CastRejuvenationOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "rejuvenation", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Regrowth.
class CastRegrowthOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "regrowth".
    CastRegrowthOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "regrowth", 35.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Healing Touch.
class CastHealingTouchOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "healing touch".
    CastHealingTouchOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "healing touch", 50.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// Revive brings a dead member back to life, outside of a fight.
class CastReviveAction : public ResurrectPartyMemberAction
{
public:
    /// The action "revive" of a bot.
    CastReviveAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "revive") {}

    /// Before it: "caster form".
    std::vector<NextAction> getPrerequisites() override;
};

/// Rebirth brings a dead member back to life in the middle of a fight.
class CastRebirthAction : public ResurrectPartyMemberAction
{
public:
    /// The action "rebirth" of a bot.
    CastRebirthAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "rebirth") {}

    /// Before it: "caster form".
    std::vector<NextAction> getPrerequisites() override;
    /// Yes when the member is near enough, and the player chose nobody.
    bool isUseful() override;
};

/// The bot casts Mark of the Wild on itself, or the version for the whole group.
class CastMarkOfTheWildAction : public GroupBuffSpellAction
{
public:
    /// For the spell "mark of the wild".
    CastMarkOfTheWildAction(PlayerbotAI* botAI) : GroupBuffSpellAction(botAI, "mark of the wild") {}
};

/// The bot puts Mark of the Wild on a member that does not have it, or the version for the whole group.
class CastMarkOfTheWildOnPartyAction : public GroupBuffOnPartyAction
{
public:
    /// For the spell "mark of the wild".
    CastMarkOfTheWildOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "mark of the wild") {}
};

/// The bot casts Survival Instincts on itself.
class CastSurvivalInstinctsAction : public CastBuffSpellAction
{
public:
    /// For the spell "survival instincts".
    CastSurvivalInstinctsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "survival instincts") {}
};

/// The bot casts Frenzied Regeneration on itself.
class CastFrenziedRegenerationAction : public CastBuffSpellAction
{
public:
    /// For the spell "frenzied regeneration".
    CastFrenziedRegenerationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frenzied regeneration") {}
};

/// The bot casts Thorns on itself.
class CastThornsAction : public CastBuffSpellAction
{
public:
    /// For the spell "thorns".
    CastThornsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "thorns") {}

    /// Casts it.
    bool Execute(Event event) override;
};

/// Thorns on the main tank.
class CastThornsOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "thorns".
    CastThornsOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "thorns", false) {}

    /// Casts it.
    bool Execute(Event event) override;
};

/// Lifebloom on the main tank: up to three times, and then renewed.
class CastLifebloomOnMainTankAction : public BuffOnMainTankAction
{
public:
    /// For the spell "lifebloom".
    CastLifebloomOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "lifebloom", true) {}

    /// Yes with fewer than three, or when it ends soon.
    bool isUseful() override;
};

/// Wrath, but not while a lunar eclipse makes Starfire better.
class CastWrathAction : public CastSpellAction
{
public:
    /// For the spell "wrath".
    CastWrathAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wrath") {}
    /// Not during a lunar eclipse.
    bool isUseful() override;
};

/// Starfall, but not when it would wake up somebody who sleeps.
class CastStarfallAction : public CastSpellAction
{
public:
    /// For the spell "starfall".
    CastStarfallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "starfall") {}

    /// Not when somebody who should not fight stands near.
    bool isUseful() override;
};

/// Hurricane on several enemies.
class CastHurricaneAction : public CastSpellAction
{
public:
    /// For the spell "hurricane".
    CastHurricaneAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hurricane") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

inline constexpr uint32 SPELL_GLYPH_OF_TYPHOON = 62135;

/// Typhoon, when the enemy stands close in front of the bot.
class CastTyphoonAction : public CastKnockbackSpellAction
{
public:
    /// For the spell "typhoon".
    CastTyphoonAction(PlayerbotAI* botAI) : CastKnockbackSpellAction(botAI, "typhoon", SPELL_GLYPH_OF_TYPHOON) {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes when the enemy is within 15 yards in front of the bot.
    bool isUseful() override;
};

/// The bot puts Moonfire on its enemy.
class CastMoonfireAction : public CastDebuffSpellAction
{
public:
    /// For the spell "moonfire".
    CastMoonfireAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "moonfire", true) {}
};

/// The bot puts Insect Swarm on its enemy.
class CastInsectSwarmAction : public CastDebuffSpellAction
{
public:
    /// For the spell "insect swarm".
    CastInsectSwarmAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "insect swarm", true) {}
};

/// Starfire, but not while a solar eclipse makes Wrath better.
class CastStarfireAction : public CastSpellAction
{
public:
    /// For the spell "starfire".
    CastStarfireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "starfire") {}
    /// Not during a solar eclipse.
    bool isUseful() override;
};

/// The bot casts Entangling Roots on its enemy.
class CastEntanglingRootsAction : public CastSpellAction
{
public:
    /// For the spell "entangling roots".
    CastEntanglingRootsAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "entangling roots") {}
};

/// Entangling Roots on the enemy with the icon for it.
class CastEntanglingRootsCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "entangling roots".
    CastEntanglingRootsCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "entangling roots") {}
    /// Its target is the value "rti cc target".
    Value<Unit*>* GetTargetValue() override;
};

/// Hibernate on the enemy with the icon for it.
class CastHibernateCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "hibernate".
    CastHibernateCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "hibernate") {}
    /// Its target is the value "rti cc target".
    Value<Unit*>* GetTargetValue() override;
};

/// The bot takes an enemy out of the fight with Cyclone.
class CastCyclonePlayerAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "cyclone".
    CastCyclonePlayerAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "cyclone") {}
};

/// Cyclone on the enemy with the icon for it.
class CastCycloneCcAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "cyclone".
    CastCycloneCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "cyclone") {}
    /// Its target is the value "rti cc target".
    Value<Unit*>* GetTargetValue() override;
};

/// The bot casts Nature's Grasp on itself.
class CastNaturesGraspAction : public CastBuffSpellAction
{
public:
    /// For the spell "nature's grasp".
    CastNaturesGraspAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's grasp") {}
};

/// Cure Poison takes a poison away from a member.
class CastCurePoisonOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "cure poison" of a bot.
    CastCurePoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "cure poison", DISPEL_POISON) {}
};

/// Abolish Poison takes a poison away from a member.
class CastAbolishPoisonOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "abolish poison" of a bot.
    CastAbolishPoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "abolish poison", DISPEL_POISON)
    {
    }

    /// Cure Poison.
    std::vector<NextAction> getAlternatives() override;
};

/// The bot casts Barkskin on itself.
class CastBarkskinAction : public CastBuffSpellAction
{
public:
    /// For the spell "barkskin".
    CastBarkskinAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "barkskin") {}
};

/// Innervate on the bot itself, when the player chose nobody.
class CastInnervateAction : public CastSpellAction
{
public:
    /// For the spell "innervate".
    CastInnervateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "innervate") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Not when the player chose somebody.
    bool isUseful() override;
};

/// Innervate on a healer with little mana.
class CastInnervateOnHealerAction : public CastSpellAction
{
public:
    /// For the spell "innervate".
    CastInnervateOnHealerAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "innervate") {}

    /// Its target is the value "healer low mana".
    std::string const GetTargetName() override { return "healer low mana"; }
    /// Yes when it is ready, and the player chose nobody.
    bool isPossible() override;
    /// Before it: "caster form".
    std::vector<NextAction> getPrerequisites() override;
};

/// The bot heals several members with Tranquility.
class CastTranquilityAction : public CastAoeHealSpellAction
{
public:
    /// For the spell "tranquility".
    CastTranquilityAction(PlayerbotAI* botAI)
        : CastAoeHealSpellAction(botAI, "tranquility", 15.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot casts Nature's Swiftness on itself.
class CastNaturesSwiftnessAction : public CastBuffSpellAction
{
public:
    /// For the spell "nature's swiftness".
    CastNaturesSwiftnessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's swiftness") {}
};

/// The bot heals the member that needs it most with Wild Growth.
class CastWildGrowthOnPartyAction : public HealPartyMemberAction
{
public:
    /// For the spell "wild growth".
    CastWildGrowthOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "wild growth", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Swiftmend.
class CastPartySwiftmendAction : public HealPartyMemberAction
{
public:
    /// For the spell "swiftmend".
    CastPartySwiftmendAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "swiftmend", 15.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot heals the member that needs it most with Nourish.
class CastPartyNourishAction : public HealPartyMemberAction
{
public:
    /// For the spell "nourish".
    CastPartyNourishAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "nourish", 25.0f, HealingManaEfficiency::LOW)
    {
    }
};

/// Remove Curse takes a curse away from a member.
class CastDruidRemoveCurseOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "remove curse" of a bot.
    CastDruidRemoveCurseOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "remove curse", DISPEL_CURSE)
    {
    }
};

/// The bot puts Insect Swarm on an attacker that does not have it.
class CastInsectSwarmOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "insect swarm".
    CastInsectSwarmOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "insect swarm", true, 0.0f)
    {
    }
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot puts Moonfire on an attacker that does not have it.
class CastMoonfireOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "moonfire".
    CastMoonfireOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "moonfire", true, 0.0f) {}
    /// Yes when the attacker does not have it, also when it dies soon.
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot casts Enrage on itself.
class CastEnrageAction : public CastBuffSpellAction
{
public:
    /// For the spell "enrage".
    CastEnrageAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "enrage") {}
};

/// The bot uses Force of Nature.
class CastForceOfNatureAction : public CastSpellAction
{
public:
    /// For the spell "force of nature".
    CastForceOfNatureAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "force of nature") {}
};

inline constexpr uint32 BLANKET_TARGET_CACHE_MS = 200;

/// The next member of the raid for a heal over time, also when nobody is hurt yet.
class BlanketHotTargetValue : public CalculatedValue<ObjectGuid>, public Qualified
{
public:
    /// The value "blanket hot target" of a bot.
    BlanketHotTargetValue(PlayerbotAI* botAI)
        : CalculatedValue<ObjectGuid>(botAI, "blanket hot target", BLANKET_TARGET_CACHE_MS)
    {
    }

protected:
    /// Tanks come first, then those who fight near the enemy.
    ObjectGuid Calculate() override;
};

/// The base for heals over time on the whole raid.
class CastBlanketHotAction : public CastHealingSpellAction
{
public:
    /// `spell`: the heal, such as Rejuvenation.
    CastBlanketHotAction(PlayerbotAI* botAI, std::string const& spell) : CastHealingSpellAction(botAI, spell) {}

    /// The next member.
    Unit* GetTarget() override;
    /// Yes when there is a member without it.
    bool isUseful() override;
};

/// Rejuvenation on one member of the raid after the other.
class CastRejuvenationBlanketAction : public CastBlanketHotAction
{
public:
    /// For the spell "rejuvenation".
    CastRejuvenationBlanketAction(PlayerbotAI* botAI) : CastBlanketHotAction(botAI, "rejuvenation") {}
    /// Its name: "rejuvenation blanket".
    std::string const getName() override { return "rejuvenation blanket"; }
};

/// Wild Growth on a member of the raid who does not have it.
class CastWildGrowthBlanketAction : public CastBlanketHotAction
{
public:
    /// For the spell "wild growth".
    CastWildGrowthBlanketAction(PlayerbotAI* botAI) : CastBlanketHotAction(botAI, "wild growth") {}
    /// Its name: "wild growth blanket".
    std::string const getName() override { return "wild growth blanket"; }
};

/// When the last solar eclipse began.
class EclipseSolarProcTimeValue : public ManualSetValue<time_t>
{
public:
    /// The value of a bot.
    EclipseSolarProcTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0) {}
};

/// When the last lunar eclipse began.
class EclipseLunarProcTimeValue : public ManualSetValue<time_t>
{
public:
    /// The value of a bot.
    EclipseLunarProcTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0) {}
};

#endif
