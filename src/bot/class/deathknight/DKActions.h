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
    /// For the spell "blood presence".
    CastBloodPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blood presence") {}
};

/// The bot casts Frost Presence on itself.
class CastFrostPresenceAction : public CastBuffSpellAction
{
public:
    /// For the spell "frost presence".
    CastFrostPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frost presence") {}
};

/// The bot casts Unholy Presence on itself.
class CastUnholyPresenceAction : public CastBuffSpellAction
{
public:
    /// For the spell "unholy presence".
    CastUnholyPresenceAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unholy presence") {}
};

/// The bot casts Deathchill on itself.
class CastDeathchillAction : public CastBuffSpellAction
{
public:
    /// For the spell "deathchill".
    CastDeathchillAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "deathchill") {}
};

/// The bot casts Dark Command on its enemy.
class CastDarkCommandAction : public CastSpellAction
{
public:
    /// For the spell "dark command".
    CastDarkCommandAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dark command") {}
};

BEGIN_RANGED_SPELL_ACTION(CastDeathGripAction, "death grip")
END_SPELL_ACTION()

/// The base for strikes that need Unholy Presence first.
class CastUnholyMeleeSpellAction : public CastMeleeSpellAction
{
public:
    /// For the spell with this name.
    CastUnholyMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    /// Before it: "unholy presence".
    std::vector<NextAction> getPrerequisites() override;
};

/// The base for strikes that need Frost Presence first.
class CastFrostMeleeSpellAction : public CastMeleeSpellAction
{
public:
    /// For the spell with this name.
    CastFrostMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    /// Before it: "frost presence".
    std::vector<NextAction> getPrerequisites() override;
};

/// The base for strikes that need Blood Presence first.
class CastBloodMeleeSpellAction : public CastMeleeSpellAction
{
public:
    /// For the spell with this name.
    CastBloodMeleeSpellAction(PlayerbotAI* botAI, std::string const spell) : CastMeleeSpellAction(botAI, spell) {}

    /// Before it: "blood presence".
    std::vector<NextAction> getPrerequisites() override;
};

/// The bot uses Rune Strike against an enemy near it.
class CastRuneStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "rune strike".
    CastRuneStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "rune strike") {}
};

/// Pestilence spreads the diseases on the enemy to others near it, or renews them.
class CastPestilenceAction : public CastSpellAction
{
public:
    /// For the spell "pestilence".
    CastPestilenceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "pestilence") {}
    /// Yes when another enemy near does not have the diseases, or they end soon.
    bool isUseful() override;
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// The bot casts Howling Blast on its enemy.
class CastHowlingBlastAction : public CastSpellAction
{
public:
    /// For the spell "howling blast".
    CastHowlingBlastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "howling blast") {}
};

/// The bot casts Icy Touch on its enemy.
class CastIcyTouchAction : public CastSpellAction
{
public:
    /// For the spell "icy touch".
    CastIcyTouchAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "icy touch") {}
};

// debuff ps

/// The bot casts Plague Strike on its enemy.
class CastPlagueStrikeAction : public CastSpellAction
{
public:
    /// For the spell "plague strike".
    CastPlagueStrikeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "plague strike") {}
};

// debuff
BEGIN_DEBUFF_ACTION(CastMarkOfBloodAction, "mark of blood")
END_SPELL_ACTION()

/// The bot puts Mark of Blood on somebody who attacks it, and not on its target.
class CastMarkOfBloodOnAttackerAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "mark of blood".
    CastMarkOfBloodOnAttackerAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "mark of blood", true)
    {
    }
};

/// The bot calls its gargoyle.
class CastSummonGargoyleAction : public CastSpellAction
{
public:
    /// For the spell "summon gargoyle".
    CastSummonGargoyleAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "summon gargoyle") {}
};

/// Ghoul Frenzy on the pet.
class CastGhoulFrenzyAction : public CastBuffSpellAction
{
public:
    /// For the spell "ghoul frenzy".
    CastGhoulFrenzyAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ghoul frenzy", false, 5000) {}
    /// Its target is the value "pet target".
    std::string const GetTargetName() override { return "pet target"; }
};

/// Corpse Explosion, when a dead body lies near the enemy.
class CastCorpseExplosionAction : public CastMeleeSpellAction
{
public:
    /// For the spell "corpse explosion".
    CastCorpseExplosionAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "corpse explosion") {}
    /// Yes when there is a body that can explode.
    bool isUseful() override;
};

/// The bot casts Anti-magic Shell on itself.
class CastAntiMagicShellAction : public CastBuffSpellAction
{
public:
    /// For the spell "anti-magic shell".
    CastAntiMagicShellAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "anti-magic shell") {}
};

BEGIN_MELEE_SPELL_ACTION(CastAntiMagicZoneAction, "anti-magic zone")
END_SPELL_ACTION()

/// The bot slows its target with Chains of Ice, from 20 yards: less than the range that it takes for a spell.
class CastChainsOfIceAction : public CastSpellAction
{
public:
    /// For the spell "chains of ice".
    CastChainsOfIceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "chains of ice") {}
    /// Yes within 20 yards.
    bool isUseful() override;
};

/// The bot casts Lichborne on itself.
class CastLichborneAction : public CastBuffSpellAction
{
public:
    /// For the spell "lichborne".
    CastLichborneAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "lichborne") {}
};

/// The bot uses Hungering Cold on the enemies around it.
class CastHungeringColdAction : public CastMeleeSpellAction
{
public:
    /// For the spell "hungering cold".
    CastHungeringColdAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "hungering cold") {}
};

/// The bot uses Heart Strike against an enemy near it.
class CastHeartStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "heart strike".
    CastHeartStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "heart strike") {}
};

/// The bot uses Blood Strike against an enemy near it.
class CastBloodStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "blood strike".
    CastBloodStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood strike") {}
};

/// The bot uses Frost Strike against an enemy near it.
class CastFrostStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "frost strike".
    CastFrostStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "frost strike") {}
};

/// The bot uses Obliterate against an enemy near it.
class CastObliterateAction : public CastMeleeSpellAction
{
public:
    /// For the spell "obliterate".
    CastObliterateAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "obliterate") {}
};

/// The bot uses Death Strike against an enemy near it.
class CastDeathStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "death strike".
    CastDeathStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "death strike") {}
};

/// The bot uses Scourge Strike against an enemy near it.
class CastScourgeStrikeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "scourge strike".
    CastScourgeStrikeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "scourge strike") {}
};

/// The bot casts Death Coil on its enemy.
class CastDeathCoilAction : public CastSpellAction
{
public:
    /// For the spell "death coil".
    CastDeathCoilAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "death coil") {}
};

/// The bot uses Blood Boil on the enemies around it.
class CastBloodBoilAction : public CastMeleeSpellAction
{
public:
    /// For the spell "blood boil".
    CastBloodBoilAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood boil") {}
};

/// Death and Decay under the enemies, when it is worth three runes.
class CastDeathAndDecayAction : public CastSpellAction
{
public:
    /// For the spell "death and decay".
    CastDeathAndDecayAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "death and decay") {}
    /// Yes with enough enemies.
    bool isUseful() override;
    /// It costs three runes. Alone against one enemy they are for the diseases and the strikes. Not next to an enemy
    /// that somebody put to sleep.
    static bool IsWorthTheRunes(PlayerbotAI* botAI);
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// The bot uses Horn of Winter.
class CastHornOfWinterAction : public CastSpellAction
{
public:
    /// For the spell "horn of winter".
    CastHornOfWinterAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "horn of winter") {}
};

/// The bot casts Bone Shield on itself.
class CastBoneShieldAction : public CastBuffSpellAction
{
public:
    /// For the spell "bone shield".
    CastBoneShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "bone shield") {}
};

/// The bot casts Death Pact on itself.
class CastDeathPactAction : public CastBuffSpellAction
{
public:
    /// For the spell "death pact".
    CastDeathPactAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "death pact") {}
};

/// The bot uses Dancing Rune Weapon.
class CastDancingRuneWeaponAction : public CastSpellAction
{
public:
    /// For the spell "dancing rune weapon".
    CastDancingRuneWeaponAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dancing rune weapon") {}
};

/// The bot casts Empower Rune Weapon on itself.
class CastEmpowerRuneWeaponAction : public CastBuffSpellAction
{
public:
    /// For the spell "empower rune weapon".
    CastEmpowerRuneWeaponAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "empower rune weapon") {}
};

/// The bot casts Army of the Dead on itself.
class CastArmyOfTheDeadAction : public CastBuffSpellAction
{
public:
    /// For the spell "army of the dead".
    CastArmyOfTheDeadAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "army of the dead") {}
};

/// Calls a ghoul, when the bot has no pet.
class CastRaiseDeadAction : public CastBuffSpellAction
{
public:
    /// For the spell "raise dead".
    CastRaiseDeadAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "raise dead") {}
    /// Yes without a pet.
    bool isUseful() override;
};

/// The bot casts Icebound Fortitude on itself.
class CastIceboundFortitudeAction : public CastBuffSpellAction
{
public:
    /// For the spell "icebound fortitude".
    CastIceboundFortitudeAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "icebound fortitude") {}
};

/// The bot casts Unbreakable Armor on itself.
class CastUnbreakableArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "unbreakable armor".
    CastUnbreakableArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "unbreakable armor") {}
};

/// The bot casts Vampiric Blood on itself.
class CastVampiricBloodAction : public CastBuffSpellAction
{
public:
    /// For the spell "vampiric blood".
    CastVampiricBloodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "vampiric blood") {}
};

/// The bot uses Mind Freeze against an enemy near it.
class CastMindFreezeAction : public CastMeleeSpellAction
{
public:
    /// For the spell "mind freeze".
    CastMindFreezeAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "mind freeze") {}
};

/// The bot casts Strangulate on its enemy.
class CastStrangulateAction : public CastSpellAction
{
public:
    /// For the spell "strangulate".
    CastStrangulateAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "strangulate") {}
};

/// The bot uses Strangulate on a healer of the enemy.
class CastStrangulateOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "strangulate".
    CastStrangulateOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "strangulate") {}
};

/// The bot uses Mind Freeze on a healer of the enemy.
class CastMindFreezeOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "mind freeze".
    CastMindFreezeOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "mind freeze") {}
};

/// The bot uses Rune Tap.
class CastRuneTapAction : public CastMeleeSpellAction
{
public:
    /// For the spell "rune tap".
    CastRuneTapAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "rune tap") {}
};

/// The bot uses Blood Tap.
class CastBloodTapAction : public CastMeleeSpellAction
{
public:
    /// For the spell "blood tap".
    CastBloodTapAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "blood tap") {}
};

/// A player of its group who died in this fight goes on as a ghoul for 5 minutes. The dead player steers the ghoul, so
/// it is not for a bot.
class CastRaiseAllyAction : public CastSpellAction
{
public:
    /// For the spell "raise ally".
    CastRaiseAllyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "raise ally") {}

    /// The dead player.
    Unit* GetTarget() override { return FindTarget(botAI); }
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
    /// Raises them.
    bool Execute(Event event) override;

    /// A dead player near the bot, or nullptr. No bots, and nobody who is a ghoul already.
    static Unit* FindTarget(PlayerbotAI* botAI);
};

/// Hysteria on the member for whom it is worth most.
class CastHysteriaAction : public CastSpellAction
{
public:
    /// For the spell "hysteria".
    CastHysteriaAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "hysteria") {}

    /// The member for it.
    Unit* GetTarget() override { return FindTarget(botAI); }

    /// The damage dealer with the most use for it, or nullptr. Not one who has little health.
    static Unit* FindTarget(PlayerbotAI* botAI);
};

#endif
