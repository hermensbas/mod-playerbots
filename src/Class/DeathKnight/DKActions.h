/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_DKACTIONS_H
#define PLAYERBOTS_DKACTIONS_H

#include "Event.h"
#include "GenericSpellActions.h"

class PlayerbotAI;

/// The bot casts Blood Presence on itself.
class CastBloodPresenceAction : public CastBuffSpellAction
{
public:
    CastBloodPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blood presence") {}
};

/// The bot casts Frost Presence on itself.
class CastFrostPresenceAction : public CastBuffSpellAction
{
public:
    CastFrostPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frost presence") {}
};

/// The bot casts Unholy Presence on itself.
class CastUnholyPresenceAction : public CastBuffSpellAction
{
public:
    CastUnholyPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unholy presence") {}
};

/// The bot casts Deathchill on itself.
class CastDeathchillAction : public CastBuffSpellAction
{
public:
    CastDeathchillAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "deathchill") {}
};

/// The bot casts Dark Command on its enemy.
class CastDarkCommandAction : public CastSpellAction
{
public:
    CastDarkCommandAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dark command") {}
};

BEGIN_RANGED_SPELL_ACTION(CastDeathGripAction, "death grip")
END_SPELL_ACTION()

/// The base for strikes that need Unholy Presence first.
class CastUnholyMeleeSpellAction : public CastMeleeSpellAction
{
public:
    CastUnholyMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    std::vector<NextAction> getPrerequisites() override;
};

/// The base for strikes that need Frost Presence first.
class CastFrostMeleeSpellAction : public CastMeleeSpellAction
{
public:
    CastFrostMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    std::vector<NextAction> getPrerequisites() override;
};

/// The base for strikes that need Blood Presence first.
class CastBloodMeleeSpellAction : public CastMeleeSpellAction
{
public:
    CastBloodMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    std::vector<NextAction> getPrerequisites() override;
};

/// The bot uses Rune Strike against an enemy near it.
class CastRuneStrikeAction : public CastMeleeSpellAction
{
public:
    CastRuneStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "rune strike") {}
};

/// Pestilence spreads the diseases on the enemy to others near it, or renews them.
class CastPestilenceAction : public CastSpellAction
{
public:
    CastPestilenceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "pestilence") {}
    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// The bot casts Howling Blast on its enemy.
class CastHowlingBlastAction : public CastSpellAction
{
public:
    CastHowlingBlastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "howling blast") {}
};

/// The bot casts Icy Touch on its enemy.
class CastIcyTouchAction : public CastSpellAction
{
public:
    CastIcyTouchAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "icy touch") {}
};

// debuff ps

/// The bot casts Plague Strike on its enemy.
class CastPlagueStrikeAction : public CastSpellAction
{
public:
    CastPlagueStrikeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "plague strike") {}
};

// debuff
BEGIN_DEBUFF_ACTION(CastMarkOfBloodAction, "mark of blood")
END_SPELL_ACTION()

/// The bot puts Mark of Blood on somebody who attacks it, and not on its target.
class CastMarkOfBloodOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    CastMarkOfBloodOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "mark of blood", true)
    {
    }
};

/// The bot calls its gargoyle.
class CastSummonGargoyleAction : public CastSpellAction
{
public:
    CastSummonGargoyleAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "summon gargoyle") {}
};

/// Ghoul Frenzy on the pet.
class CastGhoulFrenzyAction : public CastBuffSpellAction
{
public:
    CastGhoulFrenzyAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ghoul frenzy", false, 5000) {}
    std::string const GetTargetName() override { return "pet target"; }
};

/// Corpse Explosion, when a dead body lies near the enemy.
class CastCorpseExplosionAction : public CastMeleeSpellAction
{
public:
    CastCorpseExplosionAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "corpse explosion") {}
    bool isUseful() override;
};

/// The bot casts Anti-magic Shell on itself.
class CastAntiMagicShellAction : public CastBuffSpellAction
{
public:
    CastAntiMagicShellAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "anti-magic shell") {}
};

BEGIN_MELEE_SPELL_ACTION(CastAntiMagicZoneAction, "anti-magic zone")
END_SPELL_ACTION()

/// The bot slows its target with Chains of Ice, from 20 yards: less than the range that it takes for a spell.
class CastChainsOfIceAction : public CastSpellAction
{
public:
    CastChainsOfIceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chains of ice") {}
    bool isUseful() override;
};

/// The bot casts Lichborne on itself.
class CastLichborneAction : public CastBuffSpellAction
{
public:
    CastLichborneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "lichborne") {}
};

/// The bot uses Hungering Cold on the enemies around it.
class CastHungeringColdAction : public CastMeleeSpellAction
{
public:
    CastHungeringColdAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "hungering cold") {}
};

/// The bot uses Heart Strike against an enemy near it.
class CastHeartStrikeAction : public CastMeleeSpellAction
{
public:
    CastHeartStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "heart strike") {}
};

/// The bot uses Blood Strike against an enemy near it.
class CastBloodStrikeAction : public CastMeleeSpellAction
{
public:
    CastBloodStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood strike") {}
};

/// The bot uses Frost Strike against an enemy near it.
class CastFrostStrikeAction : public CastMeleeSpellAction
{
public:
    CastFrostStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "frost strike") {}
};

/// The bot uses Obliterate against an enemy near it.
class CastObliterateAction : public CastMeleeSpellAction
{
public:
    CastObliterateAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "obliterate") {}
};

/// The bot uses Death Strike against an enemy near it.
class CastDeathStrikeAction : public CastMeleeSpellAction
{
public:
    CastDeathStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "death strike") {}
};

/// The bot uses Scourge Strike against an enemy near it.
class CastScourgeStrikeAction : public CastMeleeSpellAction
{
public:
    CastScourgeStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "scourge strike") {}
};

/// The bot casts Death Coil on its enemy.
class CastDeathCoilAction : public CastSpellAction
{
public:
    CastDeathCoilAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "death coil") {}
};

/// The bot uses Blood Boil on the enemies around it.
class CastBloodBoilAction : public CastMeleeSpellAction
{
public:
    CastBloodBoilAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood boil") {}
};

/// Death and Decay under the enemies, when it is worth three runes.
class CastDeathAndDecayAction : public CastSpellAction
{
public:
    CastDeathAndDecayAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "death and decay") {}
    bool isUseful() override;
    // It costs three runes. Alone against one enemy they are for the diseases and the strikes. Not next to an enemy
    // that somebody put to sleep.
    static bool IsWorthTheRunes(PlayerbotAI* botAI);
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// The bot uses Horn of Winter.
class CastHornOfWinterAction : public CastSpellAction
{
public:
    CastHornOfWinterAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "horn of winter") {}
};

/// The bot casts Bone Shield on itself.
class CastBoneShieldAction : public CastBuffSpellAction
{
public:
    CastBoneShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bone shield") {}
};

/// The bot casts Death Pact on itself.
class CastDeathPactAction : public CastBuffSpellAction
{
public:
    CastDeathPactAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "death pact") {}
};

/// The bot uses Dancing Rune Weapon.
class CastDancingRuneWeaponAction : public CastSpellAction
{
public:
    CastDancingRuneWeaponAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dancing rune weapon") {}
};

/// The bot casts Empower Rune Weapon on itself.
class CastEmpowerRuneWeaponAction : public CastBuffSpellAction
{
public:
    CastEmpowerRuneWeaponAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "empower rune weapon") {}
};

/// The bot casts Army of the Dead on itself.
class CastArmyOfTheDeadAction : public CastBuffSpellAction
{
public:
    CastArmyOfTheDeadAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "army of the dead") {}
};

/// Calls a ghoul, when the bot has no pet.
class CastRaiseDeadAction : public CastBuffSpellAction
{
public:
    CastRaiseDeadAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "raise dead") {}
    bool isUseful() override;
};

/// The bot casts Icebound Fortitude on itself.
class CastIceboundFortitudeAction : public CastBuffSpellAction
{
public:
    CastIceboundFortitudeAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "icebound fortitude") {}
};

/// The bot casts Unbreakable Armor on itself.
class CastUnbreakableArmorAction : public CastBuffSpellAction
{
public:
    CastUnbreakableArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unbreakable armor") {}
};

/// The bot casts Vampiric Blood on itself.
class CastVampiricBloodAction : public CastBuffSpellAction
{
public:
    CastVampiricBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "vampiric blood") {}
};

/// The bot uses Mind Freeze against an enemy near it.
class CastMindFreezeAction : public CastMeleeSpellAction
{
public:
    CastMindFreezeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "mind freeze") {}
};

/// The bot casts Strangulate on its enemy.
class CastStrangulateAction : public CastSpellAction
{
public:
    CastStrangulateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "strangulate") {}
};

/// The bot uses Strangulate on a healer of the enemy.
class CastStrangulateOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    CastStrangulateOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "strangulate") {}
};

/// The bot uses Mind Freeze on a healer of the enemy.
class CastMindFreezeOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    CastMindFreezeOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "mind freeze") {}
};

/// The bot uses Rune Tap.
class CastRuneTapAction : public CastMeleeSpellAction
{
public:
    CastRuneTapAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "rune tap") {}
};

/// The bot uses Blood Tap.
class CastBloodTapAction : public CastMeleeSpellAction
{
public:
    CastBloodTapAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood tap") {}
};

/// A player of its group who died in this fight goes on as a ghoul for 5 minutes. The dead player steers the ghoul, so
/// it is not for a bot.
class CastRaiseAllyAction : public CastSpellAction
{
public:
    CastRaiseAllyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "raise ally") {}

    Unit* GetTarget() override { return FindTarget(botAI); }
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    bool Execute(Event event) override;

    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// Hysteria on the member for whom it is worth most.
class CastHysteriaAction : public CastSpellAction
{
public:
    CastHysteriaAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hysteria") {}

    Unit* GetTarget() override { return FindTarget(botAI); }

    static Unit* FindTarget(PlayerbotAI* botAI);
};

#endif
