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
    CastFaerieFireAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "faerie fire") {}
};

/// The bot casts Faerie Fire (Feral) on its enemy.
class CastFaerieFireFeralAction : public CastSpellAction
{
public:
    CastFaerieFireFeralAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "faerie fire (feral)") {}
};

/// The bot heals itself with Regrowth.
class CastRegrowthAction : public CastHealingSpellAction
{
public:
    CastRegrowthAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "regrowth") {}
};

/// The bot heals itself with Healing Touch.
class CastHealingTouchAction : public CastHealingSpellAction
{
public:
    CastHealingTouchAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "healing touch") {}
};

/// The bot heals the member that needs it most with Rejuvenation.
class CastRejuvenationOnPartyAction : public HealPartyMemberAction
{
public:
    CastRejuvenationOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "rejuvenation", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Regrowth.
class CastRegrowthOnPartyAction : public HealPartyMemberAction
{
public:
    CastRegrowthOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "regrowth", 35.0f, HealingManaEfficiency::HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Healing Touch.
class CastHealingTouchOnPartyAction : public HealPartyMemberAction
{
public:
    CastHealingTouchOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "healing touch", 50.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// Revive brings a dead member back to life, outside of a fight.
class CastReviveAction : public ResurrectPartyMemberAction
{
public:
    CastReviveAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "revive") {}

    std::vector<NextAction> getPrerequisites() override;
};

/// Rebirth brings a dead member back to life in the middle of a fight.
class CastRebirthAction : public ResurrectPartyMemberAction
{
public:
    CastRebirthAction(PlayerbotAI* botAI) : ResurrectPartyMemberAction(botAI, "rebirth") {}

    std::vector<NextAction> getPrerequisites() override;
    bool isUseful() override;
};

/// The bot casts Mark of the Wild on itself, or the version for the whole group.
class CastMarkOfTheWildAction : public GroupBuffSpellAction
{
public:
    CastMarkOfTheWildAction(PlayerbotAI* botAI) : GroupBuffSpellAction(botAI, "mark of the wild") {}
};

/// The bot puts Mark of the Wild on a member that does not have it, or the version for the whole group.
class CastMarkOfTheWildOnPartyAction : public GroupBuffOnPartyAction
{
public:
    CastMarkOfTheWildOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "mark of the wild") {}
};

/// The bot casts Survival Instincts on itself.
class CastSurvivalInstinctsAction : public CastBuffSpellAction
{
public:
    CastSurvivalInstinctsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "survival instincts") {}
};

/// The bot casts Frenzied Regeneration on itself.
class CastFrenziedRegenerationAction : public CastBuffSpellAction
{
public:
    CastFrenziedRegenerationAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frenzied regeneration") {}
};

/// The bot casts Thorns on itself.
class CastThornsAction : public CastBuffSpellAction
{
public:
    CastThornsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "thorns") {}

    bool Execute(Event event) override;
};

/// Thorns on the main tank.
class CastThornsOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastThornsOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "thorns", false) {}

    bool Execute(Event event) override;
};

/// Lifebloom on the main tank: up to three times, and then renewed.
class CastLifebloomOnMainTankAction : public BuffOnMainTankAction
{
public:
    CastLifebloomOnMainTankAction(PlayerbotAI* botAI) : BuffOnMainTankAction(botAI, "lifebloom", true) {}

    bool isUseful() override;
};

/// Wrath, but not while a lunar eclipse makes Starfire better.
class CastWrathAction : public CastSpellAction
{
public:
    CastWrathAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "wrath") {}
    bool isUseful() override;
};

/// Starfall, but not when it would wake up somebody who sleeps.
class CastStarfallAction : public CastSpellAction
{
public:
    CastStarfallAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "starfall") {}

    bool isUseful() override;
};

/// Hurricane on several enemies.
class CastHurricaneAction : public CastSpellAction
{
public:
    CastHurricaneAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hurricane") {}
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

inline constexpr uint32 SPELL_GLYPH_OF_TYPHOON = 62135;

/// Typhoon, when the enemy stands close in front of the bot.
class CastTyphoonAction : public CastKnockbackSpellAction
{
public:
    CastTyphoonAction(PlayerbotAI* botAI) : CastKnockbackSpellAction(botAI, "typhoon", SPELL_GLYPH_OF_TYPHOON) {}
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    bool isUseful() override;
};

/// The bot puts Moonfire on its enemy.
class CastMoonfireAction : public CastDebuffSpellAction
{
public:
    CastMoonfireAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "moonfire", true) {}
};

/// The bot puts Insect Swarm on its enemy.
class CastInsectSwarmAction : public CastDebuffSpellAction
{
public:
    CastInsectSwarmAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "insect swarm", true) {}
};

/// Starfire, but not while a solar eclipse makes Wrath better.
class CastStarfireAction : public CastSpellAction
{
public:
    CastStarfireAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "starfire") {}
    bool isUseful() override;
};

/// The bot casts Entangling Roots on its enemy.
class CastEntanglingRootsAction : public CastSpellAction
{
public:
    CastEntanglingRootsAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "entangling roots") {}
};

/// Entangling Roots on the enemy with the icon for it.
class CastEntanglingRootsCcAction : public CastCrowdControlSpellAction
{
public:
    CastEntanglingRootsCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "entangling roots") {}
    Value<Unit*>* GetTargetValue() override;
};

/// Hibernate on the enemy with the icon for it.
class CastHibernateCcAction : public CastCrowdControlSpellAction
{
public:
    CastHibernateCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "hibernate") {}
    Value<Unit*>* GetTargetValue() override;
};

/// The bot takes an enemy out of the fight with Cyclone.
class CastCyclonePlayerAction : public CastCrowdControlSpellAction
{
public:
    CastCyclonePlayerAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "cyclone") {}
};

/// Cyclone on the enemy with the icon for it.
class CastCycloneCcAction : public CastCrowdControlSpellAction
{
public:
    CastCycloneCcAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "cyclone") {}
    Value<Unit*>* GetTargetValue() override;
};

/// The bot casts Nature's Grasp on itself.
class CastNaturesGraspAction : public CastBuffSpellAction
{
public:
    CastNaturesGraspAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's grasp") {}
};

/// Cure Poison takes a poison away from a member.
class CastCurePoisonOnPartyAction : public CurePartyMemberAction
{
public:
    CastCurePoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "cure poison", DISPEL_POISON) {}
};

/// Abolish Poison takes a poison away from a member.
class CastAbolishPoisonOnPartyAction : public CurePartyMemberAction
{
public:
    CastAbolishPoisonOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "abolish poison", DISPEL_POISON)
    {
    }

    std::vector<NextAction> getAlternatives() override;
};

/// The bot casts Barkskin on itself.
class CastBarkskinAction : public CastBuffSpellAction
{
public:
    CastBarkskinAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "barkskin") {}
};

/// Innervate on the bot itself, when the player chose nobody.
class CastInnervateAction : public CastSpellAction
{
public:
    CastInnervateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "innervate") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
};

/// Innervate on a healer with little mana.
class CastInnervateOnHealerAction : public CastSpellAction
{
public:
    CastInnervateOnHealerAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "innervate") {}

    std::string const GetTargetName() override { return "healer low mana"; }
    bool isPossible() override;
    std::vector<NextAction> getPrerequisites() override;
};

/// The bot heals several members with Tranquility.
class CastTranquilityAction : public CastAoeHealSpellAction
{
public:
    CastTranquilityAction(PlayerbotAI* botAI)
        : CastAoeHealSpellAction(botAI, "tranquility", 15.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot casts Nature's Swiftness on itself.
class CastNaturesSwiftnessAction : public CastBuffSpellAction
{
public:
    CastNaturesSwiftnessAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "nature's swiftness") {}
};

/// The bot heals the member that needs it most with Wild Growth.
class CastWildGrowthOnPartyAction : public HealPartyMemberAction
{
public:
    CastWildGrowthOnPartyAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "wild growth", 15.0f, HealingManaEfficiency::VERY_HIGH)
    {
    }
};

/// The bot heals the member that needs it most with Swiftmend.
class CastPartySwiftmendAction : public HealPartyMemberAction
{
public:
    CastPartySwiftmendAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "swiftmend", 15.0f, HealingManaEfficiency::MEDIUM)
    {
    }
};

/// The bot heals the member that needs it most with Nourish.
class CastPartyNourishAction : public HealPartyMemberAction
{
public:
    CastPartyNourishAction(PlayerbotAI* botAI)
        : HealPartyMemberAction(botAI, "nourish", 25.0f, HealingManaEfficiency::LOW)
    {
    }
};

/// Remove Curse takes a curse away from a member.
class CastDruidRemoveCurseOnPartyAction : public CurePartyMemberAction
{
public:
    CastDruidRemoveCurseOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "remove curse", DISPEL_CURSE)
    {
    }
};

/// The bot puts Insect Swarm on an attacker that does not have it.
class CastInsectSwarmOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastInsectSwarmOnAttackerAction(PlayerbotAI* botAI)
        : CastDebuffSpellOnAttackerAction(botAI, "insect swarm", true, 0.0f)
    {
    }
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot puts Moonfire on an attacker that does not have it.
class CastMoonfireOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastMoonfireOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "moonfire", true, 0.0f) {}
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot casts Enrage on itself.
class CastEnrageAction : public CastBuffSpellAction
{
public:
    CastEnrageAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "enrage") {}
};

/// The bot uses Force of Nature.
class CastForceOfNatureAction : public CastSpellAction
{
public:
    CastForceOfNatureAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "force of nature") {}
};

inline constexpr uint32 BLANKET_TARGET_CACHE_MS = 200;

/// The next member of the raid for a heal over time, also when nobody is hurt yet.
class BlanketHotTargetValue : public CalculatedValue<ObjectGuid>, public Qualified
{
public:
    BlanketHotTargetValue(PlayerbotAI* botAI)
        : CalculatedValue<ObjectGuid>(botAI, "blanket hot target", BLANKET_TARGET_CACHE_MS)
    {
    }

protected:
    ObjectGuid Calculate() override;
};

/// The base for heals over time on the whole raid.
class CastBlanketHotAction : public CastHealingSpellAction
{
public:
    CastBlanketHotAction(PlayerbotAI* botAI, std::string const& spell) : CastHealingSpellAction(botAI, spell) {}

    Unit* GetTarget() override;
    bool isUseful() override;
};

/// Rejuvenation on one member of the raid after the other.
class CastRejuvenationBlanketAction : public CastBlanketHotAction
{
public:
    CastRejuvenationBlanketAction(PlayerbotAI* botAI) : CastBlanketHotAction(botAI, "rejuvenation") {}
    std::string const getName() override { return "rejuvenation blanket"; }
};

/// Wild Growth on a member of the raid who does not have it.
class CastWildGrowthBlanketAction : public CastBlanketHotAction
{
public:
    CastWildGrowthBlanketAction(PlayerbotAI* botAI) : CastBlanketHotAction(botAI, "wild growth") {}
    std::string const getName() override { return "wild growth blanket"; }
};

/// When the last solar eclipse began.
class EclipseSolarProcTimeValue : public ManualSetValue<time_t>
{
public:
    EclipseSolarProcTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0) {}
};

/// When the last lunar eclipse began.
class EclipseLunarProcTimeValue : public ManualSetValue<time_t>
{
public:
    EclipseLunarProcTimeValue(PlayerbotAI* botAI) : ManualSetValue<time_t>(botAI, 0) {}
};

#endif
