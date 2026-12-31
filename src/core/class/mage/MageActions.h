/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_MAGEACTIONS_H
#define PLAYERBOTS_MAGEACTIONS_H

#include "GenericSpellActions.h"
#include "SharedDefines.h"
#include "UseItemAction.h"

class PlayerbotAI;

// Buff and Out of Combat Actions

/// Molten Armor, or another armor when the bot does not know it.
class CastMoltenArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "molten armor".
    CastMoltenArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "molten armor") {}
    /// Mage Armor.
    std::vector<NextAction> getAlternatives() override;
};

/// Mage Armor, or another armor when the bot does not know it.
class CastMageArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "mage armor".
    CastMageArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "mage armor") {}
    /// Ice Armor.
    std::vector<NextAction> getAlternatives() override;
};

/// The bot casts Ice Armor on itself.
class CastIceArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "ice armor".
    CastIceArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ice armor") {}
};

/// The bot casts Frost Armor on itself.
class CastFrostArmorAction : public CastBuffSpellAction
{
public:
    /// For the spell "frost armor".
    CastFrostArmorAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frost armor") {}
};

/// The bot casts Arcane Intellect on itself, or the version for the whole group.
class CastArcaneIntellectAction : public GroupBuffSpellAction
{
public:
    /// For the spell "arcane intellect".
    CastArcaneIntellectAction(PlayerbotAI* botAI) : GroupBuffSpellAction(botAI, "arcane intellect") {}
};

/// The bot puts Arcane Intellect on a member that does not have it, or the version for the whole group.
class CastArcaneIntellectOnPartyAction : public GroupBuffOnPartyAction
{
public:
    /// For the spell "arcane intellect".
    CastArcaneIntellectOnPartyAction(PlayerbotAI* botAI) : GroupBuffOnPartyAction(botAI, "arcane intellect") {}
};

/// Focus Magic on a member who casts spells.
class CastFocusMagicOnPartyAction : public CastSpellAction
{
public:
    /// For the spell "focus magic".
    CastFocusMagicOnPartyAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "focus magic") {}
    /// A damage dealer first, then a healer. nullptr when somebody has it already.
    Unit* GetTarget() override;
};

/// The bot calls its water elemental.
class CastSummonWaterElementalAction : public CastBuffSpellAction
{
public:
    /// For the spell "summon water elemental".
    CastSummonWaterElementalAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "summon water elemental") {}
};

// Boost Actions

/// The bot casts Combustion on itself.
class CastCombustionAction : public CastBuffSpellAction
{
public:
    /// For the spell "combustion".
    CastCombustionAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "combustion") {}
};

/// The bot casts Arcane Power on itself.
class CastArcanePowerAction : public CastBuffSpellAction
{
public:
    /// For the spell "arcane power".
    CastArcanePowerAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "arcane power") {}
};

/// The bot casts Presence of Mind on itself.
class CastPresenceOfMindAction : public CastBuffSpellAction
{
public:
    /// For the spell "presence of mind".
    CastPresenceOfMindAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "presence of mind") {}
};

/// The bot casts Icy Veins on itself.
class CastIcyVeinsAction : public CastBuffSpellAction
{
public:
    /// For the spell "icy veins".
    CastIcyVeinsAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "icy veins") {}
};

/// The bot casts Cold Snap on itself.
class CastColdSnapAction : public CastBuffSpellAction
{
public:
    /// For the spell "cold snap".
    CastColdSnapAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "cold snap") {}
};

// Defensive Actions

/// The bot casts Fire Ward on itself.
class CastFireWardAction : public CastBuffSpellAction
{
public:
    /// For the spell "fire ward".
    CastFireWardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "fire ward") {}
};

/// The bot casts Frost Ward on itself.
class CastFrostWardAction : public CastBuffSpellAction
{
public:
    /// For the spell "frost ward".
    CastFrostWardAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "frost ward") {}
};

/// The bot casts Ice Barrier on itself.
class CastIceBarrierAction : public CastBuffSpellAction
{
public:
    /// For the spell "ice barrier".
    CastIceBarrierAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ice barrier") {}
};

/// The mage becomes invisible. Not in a battleground.
class CastInvisibilityAction : public CastBuffSpellAction
{
public:
    /// For the spell "invisibility".
    CastInvisibilityAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "invisibility") {}
    /// Not in a battleground.
    bool isUseful() override;
};

/// The mage hides in ice, but not while it carries a flag.
class CastIceBlockAction : public CastBuffSpellAction
{
public:
    /// For the spell "ice block".
    CastIceBlockAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "ice block") {}
    /// Not with a flag.
    bool isUseful() override;
};

/// The bot casts Mirror Image on itself.
class CastMirrorImageAction : public CastBuffSpellAction
{
public:
    /// For the spell "mirror image".
    CastMirrorImageAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "mirror image") {}
};

/// Out of a root or a stun.
class CastBlinkAction : public CastBuffSpellAction
{
public:
    /// For the spell "blink".
    CastBlinkAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blink") {}
    /// Turns away from its enemy first, when it can.
    bool Execute(Event event) override;
};

/// The mage turns around and blinks away from its enemy.
class CastBlinkBackAction : public CastSpellAction
{
public:
    /// For the spell "blink".
    CastBlinkBackAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "blink") {}
    /// Turns around and blinks.
    bool Execute(Event event) override;
    /// Yes when the enemy is too close.
    bool isUseful() override;
};

/// The bot casts Mana Shield on itself.
class CastManaShieldAction : public CastBuffSpellAction
{
public:
    /// For the spell "mana shield".
    CastManaShieldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "mana shield") {}
};

// Utility Actions

/// The bot casts Evocation on itself.
class CastEvocationAction : public CastSpellAction
{
public:
    /// For the spell "evocation".
    CastEvocationAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "evocation") {}
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The bot makes a mana gem.
class CastConjureManaGemAction : public CastBuffSpellAction
{
public:
    /// For the spell "conjure mana gem".
    CastConjureManaGemAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "conjure mana gem") {}
};

/// The bot makes food.
class CastConjureFoodAction : public CastBuffSpellAction
{
public:
    /// For the spell "conjure food".
    CastConjureFoodAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "conjure food") {}
};

/// From level 75 on: food that also gives mana.
class CastConjureRefreshmentAction : public CastBuffSpellAction
{
public:
    /// For the spell "conjure refreshment".
    CastConjureRefreshmentAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "conjure refreshment") {}
};

/// The bot makes water.
class CastConjureWaterAction : public CastBuffSpellAction
{
public:
    /// For the spell "conjure water".
    CastConjureWaterAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "conjure water") {}
};

/// The mage uses a Mana Sapphire in a fight.
class UseManaSapphireAction : public UseItemAction
{
public:
    /// The action "mana sapphire" of a bot.
    UseManaSapphireAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana sapphire") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};
/// The mage uses a Mana Emerald in a fight.
class UseManaEmeraldAction : public UseItemAction
{
public:
    /// The action "mana emerald" of a bot.
    UseManaEmeraldAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana emerald") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};

/// The mage uses a Mana Ruby in a fight.
class UseManaRubyAction : public UseItemAction
{
public:
    /// The action "mana ruby" of a bot.
    UseManaRubyAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana ruby") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};

/// The mage uses a Mana Citrine in a fight.
class UseManaCitrineAction : public UseItemAction
{
public:
    /// The action "mana citrine" of a bot.
    UseManaCitrineAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana citrine") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};

/// The mage uses a Mana Jade in a fight.
class UseManaJadeAction : public UseItemAction
{
public:
    /// The action "mana jade" of a bot.
    UseManaJadeAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana jade") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};

/// The mage uses a Mana Agate in a fight.
class UseManaAgateAction : public UseItemAction
{
public:
    /// The action "mana agate" of a bot.
    UseManaAgateAction(PlayerbotAI* botAI) : UseItemAction(botAI, "mana agate") {}
    /// Yes in a fight, when it has one.
    bool isUseful() override;
};

// CC, Interrupt, and Dispel Actions

/// Polymorph: a sheep, or another animal that the mage knows.
class CastPolymorphAction : public CastCrowdControlSpellAction
{
public:
    /// For the spell "polymorph".
    CastPolymorphAction(PlayerbotAI* botAI) : CastCrowdControlSpellAction(botAI, "polymorph") {}

    /// Takes one of the animals that it knows, at random.
    bool Execute(Event event) override;
};

/// The bot casts Spellsteal on its enemy.
class CastSpellstealAction : public CastSpellAction
{
public:
    /// For the spell "spellsteal".
    CastSpellstealAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "spellsteal") {}
};

/// The bot casts Counterspell on its enemy.
class CastCounterspellAction : public CastSpellAction
{
public:
    /// For the spell "counterspell".
    CastCounterspellAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "counterspell") {}
};

/// The bot uses Counterspell on a healer of the enemy.
class CastCounterspellOnEnemyHealerAction : public CastSpellOnEnemyHealerAction
{
public:
    /// For the spell "counterspell".
    CastCounterspellOnEnemyHealerAction(PlayerbotAI* botAI) : CastSpellOnEnemyHealerAction(botAI, "counterspell") {}
};

/// Frost Nova, when an enemy is near and nothing holds it yet.
class CastFrostNovaAction : public CastSpellAction
{
public:
    /// For the spell "frost nova".
    CastFrostNovaAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "frost nova") {}
    /// Yes within 10 yards, when the enemy is not frozen and can be.
    bool isUseful() override;
};

/// Deep Freeze on a frozen enemy.
class CastDeepFreezeAction : public CastSpellAction
{
public:
    /// For the spell "deep freeze".
    CastDeepFreezeAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "deep freeze") {}
    /// Yes when it is ready. The core would say no as long as the enemy is not frozen.
    bool isPossible() override;
};

/// Remove Curse takes a curse away from the bot itself.
class CastRemoveCurseAction : public CastCureSpellAction
{
public:
    /// For the spell "remove curse".
    CastRemoveCurseAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "remove curse") {}
};

/// Remove Lesser Curse takes a curse away from the bot itself.
class CastRemoveLesserCurseAction : public CastCureSpellAction
{
public:
    /// For the spell "remove lesser curse".
    CastRemoveLesserCurseAction(PlayerbotAI* botAI) : CastCureSpellAction(botAI, "remove lesser curse") {}
};

/// Remove Curse takes a curse away from a member.
class CastRemoveCurseOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "remove curse" of a bot.
    CastRemoveCurseOnPartyAction(PlayerbotAI* botAI) : CurePartyMemberAction(botAI, "remove curse", DISPEL_CURSE) {}
};

/// Remove Lesser Curse takes a curse away from a member.
class CastRemoveLesserCurseOnPartyAction : public CurePartyMemberAction
{
public:
    /// The action "remove lesser curse" of a bot.
    CastRemoveLesserCurseOnPartyAction(PlayerbotAI* botAI)
        : CurePartyMemberAction(botAI, "remove lesser curse", DISPEL_CURSE)
    {
    }
};

// Damage and Debuff Actions

/// The bot casts Fireball on its enemy.
class CastFireballAction : public CastSpellAction
{
public:
    /// For the spell "fireball".
    CastFireballAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "fireball") {}
};

/// The bot casts Scorch on its enemy.
class CastScorchAction : public CastSpellAction
{
public:
    /// For the spell "scorch".
    CastScorchAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "scorch") {}
};

/// The bot casts Fire Blast on its enemy.
class CastFireBlastAction : public CastSpellAction
{
public:
    /// For the spell "fire blast".
    CastFireBlastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "fire blast") {}
};

/// The bot casts Arcane Blast on its enemy.
class CastArcaneBlastAction : public CastSpellAction
{
public:
    /// For the spell "arcane blast".
    CastArcaneBlastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane blast") {}
};

/// The bot casts Arcane Barrage on its enemy.
class CastArcaneBarrageAction : public CastSpellAction
{
public:
    /// For the spell "arcane barrage".
    CastArcaneBarrageAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane barrage") {}
};

/// The bot casts Arcane Missiles on its enemy.
class CastArcaneMissilesAction : public CastSpellAction
{
public:
    /// For the spell "arcane missiles".
    CastArcaneMissilesAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane missiles") {}
};

/// The bot casts Pyroblast on its enemy.
class CastPyroblastAction : public CastSpellAction
{
public:
    /// For the spell "pyroblast".
    CastPyroblastAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "pyroblast") {}
};

/// Living Bomb, also when the enemy dies soon.
class CastLivingBombAction : public CastDebuffSpellAction
{
public:
    /// For the spell "living bomb".
    CastLivingBombAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "living bomb", true) {}
    /// Yes when the enemy does not have it.
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// Living Bomb on an attacker without it.
class CastLivingBombOnAttackersAction : public CastDebuffSpellOnAttackerAction
{
public:
    /// For the spell "living bomb".
    CastLivingBombOnAttackersAction(PlayerbotAI* botAI) : CastDebuffSpellOnAttackerAction(botAI, "living bomb", true) {}
    /// Yes when the attacker does not have it.
    bool isUseful() override { return CastAuraSpellAction::isUseful(); }
};

/// The bot casts Frostbolt on its enemy.
class CastFrostboltAction : public CastSpellAction
{
public:
    /// For the spell "frostbolt".
    CastFrostboltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "frostbolt") {}
};

/// The bot casts Frostfire Bolt on its enemy.
class CastFrostfireBoltAction : public CastSpellAction
{
public:
    /// For the spell "frostfire bolt".
    CastFrostfireBoltAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "frostfire bolt") {}
};

/// The bot casts Ice Lance on its enemy.
class CastIceLanceAction : public CastSpellAction
{
public:
    /// For the spell "ice lance".
    CastIceLanceAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "ice lance") {}
};

/// Blizzard on several enemies.
class CastBlizzardAction : public CastSpellAction
{
public:
    /// For the spell "blizzard".
    CastBlizzardAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "blizzard") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Arcane Explosion around the mage.
class CastArcaneExplosionAction : public CastSpellAction
{
public:
    /// For the spell "arcane explosion".
    CastArcaneExplosionAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "arcane explosion") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Cone of Cold, when the enemy stands close in front of the mage.
class CastConeOfColdAction : public CastSpellAction
{
public:
    /// For the spell "cone of cold".
    CastConeOfColdAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "cone of cold") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes within 10 yards in front of the mage.
    bool isUseful() override;
};

/// Flamestrike on several enemies.
class CastFlamestrikeAction : public CastDebuffSpellAction
{
public:
    /// For the spell "flamestrike".
    CastFlamestrikeAction(PlayerbotAI* botAI) : CastDebuffSpellAction(botAI, "flamestrike", true, 0.0f) {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// Dragon's Breath, when the enemy stands close in front of the mage.
class CastDragonsBreathAction : public CastSpellAction
{
public:
    /// For the spell "dragon's breath".
    CastDragonsBreathAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "dragon's breath") {}
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes within 10 yards in front of the mage.
    bool isUseful() override;
};

inline constexpr uint32 SPELL_GLYPH_OF_BLAST_WAVE = 62126;

/// Blast Wave, when the enemy is close.
class CastBlastWaveAction : public CastKnockbackSpellAction
{
public:
    /// For the spell "blast wave".
    CastBlastWaveAction(PlayerbotAI* botAI) : CastKnockbackSpellAction(botAI, "blast wave", SPELL_GLYPH_OF_BLAST_WAVE)
    {
    }
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    /// Yes within 10 yards.
    bool isUseful() override;
};

SNARE_ACTION(CastSlowAction, "slow");

#endif
