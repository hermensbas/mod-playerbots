/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GENERICSPELLACTIONS_H
#define PLAYERBOTS_GENERICSPELLACTIONS_H

#include "Action.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "UseItemAction.h"
#include "Value.h"

class PlayerbotAI;
class Unit;
class WorldObject;

/// The base for casting a spell on the enemy.
class CastSpellAction : public Action
{
public:
    /// For the spell with this name.
    CastSpellAction(PlayerbotAI* botAI, std::string const spell);

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; };
    /// Casts the spell. For food and water it takes the highest rank.
    bool Execute(Event event) override;
    /// Yes when the target is on this map and the spell would do something.
    bool isUseful() override;
    /// Yes when the core would allow the cast.
    bool isPossible() override;
    /// It makes threat for its target.
    ActionThreatType getThreatType() override { return ActionThreatType::Single; }

    /// First comes nearer, when the target is too far away for the spell.
    std::vector<NextAction> getPrerequisites() override;
    /// Is the target too far away, and everything else ready for the cast?
    bool HasToComeCloser() override;

    /// The name of the spell.
    std::string const getSpell() { return spell; }

protected:
    /// Whether the target of this spell is the group member that needs a heal most. A bot walks to that one too.
    bool IsForHurtMember();
    /// A buff for somebody in the group: the bot walks up to its range too.
    virtual bool IsBuffForMember() { return false; }

    std::string spell;
    float range;
};

/// A knockback scatters what the tank is holding, so a bot in a dungeon or raid leaves it out of its rotation, unless
/// noKnockbackGlyph has taken the knockback off the spell. Encounter code that needs one casts the spell itself.
class CastKnockbackSpellAction : public CastSpellAction
{
public:
    /// `noKnockbackGlyph`: the glyph without which the bot does not use it in a dungeon.
    CastKnockbackSpellAction(PlayerbotAI* botAI, std::string const spell, uint32 noKnockbackGlyph)
        : CastSpellAction(botAI, spell), _noKnockbackGlyph(noKnockbackGlyph)
    {
    }

    /// Is the spell forbidden here: in a dungeon and without the glyph?
    static bool IsBlocked(Player* bot, uint32 noKnockbackGlyph);
    /// Not in a dungeon without the glyph.
    bool isUseful() override;

private:
    uint32 _noKnockbackGlyph;
};

/// A spell that gives an aura: not when the target has it already.
class CastAuraSpellAction : public CastSpellAction
{
public:
    /// `isOwner`: only an aura of the bot counts. `beforeDuration`: renew it this long before it ends, in milliseconds.
    CastAuraSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false, bool checkDuration = false,
                        uint32 beforeDuration = 0)
        : CastSpellAction(botAI, spell)
    {
        this->isOwner = isOwner;
        this->beforeDuration = beforeDuration;
        this->checkDuration = checkDuration;
    }

    /// Yes when the target does not have it, or not for long.
    bool isUseful() override;

protected:
    bool isOwner;
    bool checkDuration;
    uint32 beforeDuration;
};

/// A spell that only works near the enemy.
class CastMeleeSpellAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastMeleeSpellAction(PlayerbotAI* botAI, std::string const spell);
    /// Yes when the target is near, and it does not hurt to strike it.
    bool isUseful() override;
};

/// A debuff on the enemy, when it lives long enough for it.
class CastDebuffSpellAction : public CastAuraSpellAction
{
public:
    /// `needLifeTime`: how many seconds the enemy must still live.
    CastDebuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false, float needLifeTime = 8.0f)
        : CastAuraSpellAction(botAI, spell, isOwner), needLifeTime(needLifeTime)
    {
    }
    /// Yes when the target does not have it and lives long enough.
    bool isUseful() override;

private:
    float needLifeTime;
};

/// A debuff that only works near the enemy.
class CastMeleeDebuffSpellAction : public CastDebuffSpellAction
{
public:
    /// `needLifeTime`: how many seconds the enemy must still live.
    CastMeleeDebuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false,
                               float needLifeTime = 8.0f);
    /// Yes when the target is near, does not have it, and lives long enough.
    bool isUseful() override;
};

/// A debuff on one of the attackers that does not have it.
class CastDebuffSpellOnAttackerAction : public CastDebuffSpellAction
{
public:
    /// `needLifeTime`: how many seconds the enemy must still live.
    CastDebuffSpellOnAttackerAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = true,
                                    float needLifeTime = 8.0f)
        : CastDebuffSpellAction(botAI, spell, isOwner, needLifeTime)
    {
    }

    /// Its target is the value "attacker without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on attacker".
    std::string const getName() override { return spell + " on attacker"; }
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// A debuff on one of the attackers near the bot that does not have it.
class CastDebuffSpellOnMeleeAttackerAction : public CastDebuffSpellAction
{
public:
    /// `needLifeTime`: how many seconds the enemy must still live.
    CastDebuffSpellOnMeleeAttackerAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = true,
                                         float needLifeTime = 8.0f)
        : CastDebuffSpellAction(botAI, spell, isOwner, needLifeTime)
    {
    }

    /// Its target is the value "melee attacker without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on attacker".
    std::string const getName() override { return spell + " on attacker"; }
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// A buff on the bot itself.
class CastBuffSpellAction : public CastAuraSpellAction
{
public:
    /// `beforeDuration`: renew it this long before it ends, in milliseconds.
    CastBuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = false,
                        uint32 beforeDuration = 0);

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the buff is gone, or ends soon.
    bool isUseful() override;
    /// Casts the buff.
    bool Execute(Event event) override;
};

/// A buff on the bot itself, or the version for the whole group when that is better.
class GroupBuffSpellAction : public CastBuffSpellAction
{
public:
    /// `beforeDuration`: renew it this long before it ends, in milliseconds.
    GroupBuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = false,
                         uint32 beforeDuration = 0)
        : CastBuffSpellAction(botAI, spell, checkIsOwner, beforeDuration)
    {
    }

    /// Yes when the buff is gone, or ends soon. The version for the group counts too.
    bool isUseful() override;
    /// Casts the better version, and tells when the reagent for the group is missing.
    bool Execute(Event event) override;
};

/// A spell on the weapon in the main hand.
class CastEnchantItemMainHandAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastEnchantItemMainHandAction(PlayerbotAI* botAI, std::string const spell);
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Casts it on the weapon.
    bool Execute(Event event) override;
    /// Yes with a real weapon that has nothing on it yet.
    bool isPossible() override;
};

/// A spell on the weapon in the off hand.
class CastEnchantItemOffHandAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastEnchantItemOffHandAction(PlayerbotAI* botAI, std::string const spell);
    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Casts it on the weapon.
    bool Execute(Event event) override;
    /// Yes with a real weapon that has nothing on it yet.
    bool isPossible() override;
};

/// A heal on the bot itself.
class CastHealingSpellAction : public CastAuraSpellAction
{
public:
    /// `estAmount`: about how much of the health it heals, in %. `manaEfficiency`: how good it is for its mana.
    CastHealingSpellAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                           HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM, bool isOwner = true);

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when the aura of the heal is not there yet.
    bool isUseful() override;
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    // Yunfan: Mana efficiency tell the bot how to save mana. The higher the better.
    HealingManaEfficiency manaEfficiency;
    uint8 estAmount;
};

/// A heal for several members at once.
class CastAoeHealSpellAction : public CastHealingSpellAction
{
public:
    /// `estAmount`: about how much of the health it heals, in %. `manaEfficiency`: how good it is for its mana.
    CastAoeHealSpellAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                           HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM)
        : CastHealingSpellAction(botAI, spell, estAmount, manaEfficiency)
    {
    }

    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override { return "party member to heal"; }
    /// Also when the target has an aura of this spell.
    bool isUseful() override;
};

/// Takes something bad away from the bot itself.
class CastCureSpellAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastCureSpellAction(PlayerbotAI* botAI, std::string const spell);

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// Gives an action the name "<spell> on party".
class PartyMemberActionNameSupport
{
public:
    /// For the spell with this name.
    PartyMemberActionNameSupport(std::string const spell) { name = std::string(spell + " on party"); }

    /// The name of the spell and " on party".
    std::string const getName() { return name; }

private:
    std::string name;
};

/// A heal on the member of the group that needs it most.
class HealPartyMemberAction : public CastHealingSpellAction, public PartyMemberActionNameSupport
{
public:
    /// `estAmount`: about how much of the health it heals, in %. `manaEfficiency`: how good it is for its mana.
    HealPartyMemberAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                          HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM, bool isOwner = true)
        : CastHealingSpellAction(botAI, spell, estAmount, manaEfficiency, isOwner), PartyMemberActionNameSupport(spell)
    {
    }

    /// Its target is the value "party member to heal".
    std::string const GetTargetName() override { return "party member to heal"; }
    /// The name of the spell and " on party".
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
};

/// Brings a dead member back to life.
class ResurrectPartyMemberAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    ResurrectPartyMemberAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    /// Its target is the value "party member to resurrect".
    std::string const GetTargetName() override { return "party member to resurrect"; }
    /// Before it: "reach party member to resurrect".
    std::vector<NextAction> getPrerequisites() override
    {
        return NextAction::merge({NextAction("reach party member to resurrect")}, Action::getPrerequisites());
    }
};

/// Takes something bad away from a member of the group.
class CurePartyMemberAction : public CastSpellAction, public PartyMemberActionNameSupport
{
public:
    /// `dispelType`: what it takes away: magic, a curse, a poison or a disease.
    CurePartyMemberAction(PlayerbotAI* botAI, std::string const spell, uint32 dispelType)
        : CastSpellAction(botAI, spell), PartyMemberActionNameSupport(spell), dispelType(dispelType)
    {
    }

    /// The member that has it.
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on party".
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }

protected:
    uint32 dispelType;
};

/// A buff on a member of the group that does not have it.
class BuffOnPartyAction : public CastBuffSpellAction, public PartyMemberActionNameSupport
{
public:
    /// For the spell with this name.
    BuffOnPartyAction(PlayerbotAI* botAI, std::string const spell)
        : CastBuffSpellAction(botAI, spell), PartyMemberActionNameSupport(spell)
    {
    }

    /// Its target is the value "party member without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on party".
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
    /// Yes: it is for a member of the group.
    bool IsBuffForMember() override { return true; }
};

/// A buff on a member that does not have it, or the version for the whole group when that is better.
class GroupBuffOnPartyAction : public GroupBuffSpellAction, public PartyMemberActionNameSupport
{
public:
    /// For the spell with this name.
    GroupBuffOnPartyAction(PlayerbotAI* botAI, std::string const spell)
        : GroupBuffSpellAction(botAI, spell), PartyMemberActionNameSupport(spell)
    {
    }

    /// Its target is the value "party member without aura".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on party".
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
};

/// Shoots with a bow, a gun, a crossbow or a wand.
class CastShootAction : public CastSpellAction
{
public:
    /// For the spell "shoot".
    CastShootAction(PlayerbotAI* botAI);

    /// Looks at the weapon first.
    bool isUseful() override;
    /// Yes when the bot can shoot or throw at the target now.
    bool isPossible() override;
    /// Shoots or throws.
    bool Execute(Event event) override;
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }

private:
    /// Finds the spell for the weapon that it wears: shoot, throw or wand.
    void UpdateWeapon();

    uint32 shootSpellId;
};

/// The bot heals itself with Lifeblood.
class CastLifeBloodAction : public CastHealingSpellAction
{
public:
    /// For the spell "lifeblood".
    CastLifeBloodAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "lifeblood") {}
};

/// The bot heals itself with Gift of the Naaru.
class CastGiftOfTheNaaruAction : public CastHealingSpellAction
{
public:
    /// For the spell "gift of the naaru".
    CastGiftOfTheNaaruAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "gift of the naaru") {}
};

/// An undead eats a dead body, to heal itself.
class CastCannibalizeAction : public CastHealingSpellAction
{
public:
    /// For the spell "cannibalize".
    CastCannibalizeAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "cannibalize") {}
};

/// The bot casts Arcane Torrent on itself.
class CastArcaneTorrentAction : public CastBuffSpellAction
{
public:
    /// For the spell "arcane torrent".
    CastArcaneTorrentAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "arcane torrent") {}
};

/// The bot uses War Stomp on the enemies around it.
class CastWarStompAction : public CastMeleeSpellAction
{
public:
    /// For the spell "war stomp".
    CastWarStompAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "war stomp") {}
};

/// Outside dungeons it ends the fight of a night elf. It holds until the bot moves or does something.
class CastShadowmeldAction : public CastBuffSpellAction
{
public:
    /// For the spell "shadowmeld".
    CastShadowmeldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadowmeld") {}

    /// Yes when it is nearly dead, alone, outside, and nothing would find it at once.
    bool isUseful() override;
    /// Stands still and hides, and ends the fight.
    bool Execute(Event event) override;
};

/// The bot casts Blood Fury on itself.
class CastBloodFuryAction : public CastBuffSpellAction
{
public:
    /// For the spell "blood fury".
    CastBloodFuryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blood fury") {}
};

/// The bot casts Berserking on itself.
class CastBerserkingAction : public CastBuffSpellAction
{
public:
    /// For the spell "berserking".
    CastBerserkingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "berserking") {}
};

/// A human ends a stun or a fear.
class CastEveryManForHimselfAction : public CastSpellAction
{
public:
    /// For the spell "every man for himself".
    CastEveryManForHimselfAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "every man for himself") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when it is ready. The normal check would refuse it for a stunned bot.
    bool isPossible() override;
};

/// An undead ends a fear, a charm or a sleep.
class CastWillOfTheForsakenAction : public CastSpellAction
{
public:
    /// For the spell "will of the forsaken".
    CastWillOfTheForsakenAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "will of the forsaken") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
    /// Yes when it is ready. The normal check would refuse it for a bot that is afraid.
    bool isPossible() override;
};

/// A dwarf turns to stone: no poison, disease or bleeding.
class CastStoneformAction : public CastSpellAction
{
public:
    /// For the spell "stoneform".
    CastStoneformAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "stoneform") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// A gnome gets free when something holds it.
class CastEscapeArtistAction : public CastSpellAction
{
public:
    /// For the spell "escape artist".
    CastEscapeArtistAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "escape artist") {}

    /// Its target is the value "self target".
    std::string const GetTargetName() override { return "self target"; }
};

/// The base for using a trinket.
class TrinketAction : public Action
{
public:
    /// `breaksControl`: only the one that ends a stun or a fear, or only all others.
    TrinketAction(PlayerbotAI* botAI, std::string const name, bool breaksControl)
        : Action(botAI, name), _breaksControl(breaksControl)
    {
    }

    /// Uses the first of its two trinkets that is ready and fits.
    bool Execute(Event event) override;

private:
    /// Uses this trinket, when it fits the moment: for a tank, for mana, or for damage.
    bool UseTrinket(Item* trinket);

    bool const _breaksControl;
    std::unordered_map<uint64, uint32> trinketItemCooldownExpiries;
    std::unordered_map<uint32, uint32> trinketCategoryCooldownExpiries;
};

/// The bot uses its trinkets.
class UseTrinketAction : public TrinketAction
{
public:
    /// The action "use trinket" of a bot.
    UseTrinketAction(PlayerbotAI* botAI) : TrinketAction(botAI, "use trinket", false) {}
};

/// The trinket that ends a stun or a fear.
class UsePvpTrinketAction : public TrinketAction
{
public:
    /// The action "use pvp trinket" of a bot.
    UsePvpTrinketAction(PlayerbotAI* botAI) : TrinketAction(botAI, "use pvp trinket", true) {}
};

/// A spell on a healer of the enemy.
class CastSpellOnEnemyHealerAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastSpellOnEnemyHealerAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    /// Its target is the value "enemy healer target".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on enemy healer".
    std::string const getName() override { return spell + " on enemy healer"; }
};

/// Slows down an enemy that should not get away.
class CastSnareSpellAction : public CastDebuffSpellAction
{
public:
    /// For the spell with this name.
    CastSnareSpellAction(PlayerbotAI* botAI, std::string const spell) : CastDebuffSpellAction(botAI, spell) {}

    /// Yes when the enemy is not slow yet. A creature must also live long enough.
    bool isUseful() override;
    /// Its target is the value "snare target".
    Value<Unit*>* GetTargetValue() override;
    /// The name of the spell and " on snare target".
    std::string const getName() override { return spell + " on snare target"; }
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// Takes one enemy out of the fight for some time.
class CastCrowdControlSpellAction : public CastBuffSpellAction
{
public:
    /// For the spell with this name.
    CastCrowdControlSpellAction(PlayerbotAI* botAI, std::string const spell) : CastBuffSpellAction(botAI, spell) {}

    /// Its target is the value "cc target".
    Value<Unit*>* GetTargetValue() override;
    /// Casts it.
    bool Execute(Event event) override;
    /// Yes when the core would allow the cast.
    bool isPossible() override;
    /// Always: the target is already chosen for it.
    bool isUseful() override;
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// Protects a member of the group that is attacked.
class CastProtectSpellAction : public CastSpellAction
{
public:
    /// For the spell with this name.
    CastProtectSpellAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    /// Its target is the value "party member to protect".
    std::string const GetTargetName() override;
    /// Yes when there is somebody who does not have it yet.
    bool isUseful() override;
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// A spell of the vehicle that the bot sits in.
class CastVehicleSpellAction : public CastSpellAction
{
public:
    /// `spell`: the name of the spell of the vehicle.
    CastVehicleSpellAction(PlayerbotAI* botAI, std::string const& spell) : CastSpellAction(botAI, spell)
    {
        range = 120.0f;
    }

    /// Its target is the value "current target".
    std::string const GetTargetName() override { return "current target"; }
    /// Lets the vehicle cast it.
    bool Execute(Event event) override;
    /// Yes in a vehicle in which the bot can cast.
    bool isUseful() override;
    /// Yes when the vehicle can cast it now.
    bool isPossible() override;
    /// It makes no threat.
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// The vehicle of the bot uses Hurl Boulder.
class CastHurlBoulderAction : public CastVehicleSpellAction
{
public:
    /// For the spell "hurl boulder".
    CastHurlBoulderAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "hurl boulder") {}
};

/// The vehicle of the bot uses Steam Rush.
class CastSteamRushAction : public CastVehicleSpellAction
{
public:
    /// For the spell "steam rush".
    CastSteamRushAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "steam rush") {}
};

/// The vehicle of the bot uses Ram.
class CastRamAction : public CastVehicleSpellAction
{
public:
    /// For the spell "ram".
    CastRamAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "ram") {}
};

/// The vehicle of the bot uses Napalm.
class CastNapalmAction : public CastVehicleSpellAction
{
public:
    /// For the spell "napalm".
    CastNapalmAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "napalm") {}
};

/// The vehicle of the bot uses Fire Cannon.
class CastFireCannonAction : public CastVehicleSpellAction
{
public:
    /// For the spell "fire cannon".
    CastFireCannonAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "fire cannon") {}
};

/// The vehicle of the bot uses Steam Blast.
class CastSteamBlastAction : public CastVehicleSpellAction
{
public:
    /// For the spell "steam blast".
    CastSteamBlastAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "steam blast") {}
};

/// The vehicle of the bot uses Incendiary Rocket.
class CastIncendiaryRocketAction : public CastVehicleSpellAction
{
public:
    /// For the spell "incendiary rocket".
    CastIncendiaryRocketAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "incendiary rocket") {}
};

/// The vehicle of the bot uses Rocket Blast.
class CastRocketBlastAction : public CastVehicleSpellAction
{
public:
    /// For the spell "rocket blast".
    CastRocketBlastAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "rocket blast") {}
};

/// The vehicle of the bot uses Glaive Throw.
class CastGlaiveThrowAction : public CastVehicleSpellAction
{
public:
    /// For the spell "glaive throw".
    CastGlaiveThrowAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "glaive throw") {}
};

/// Gives an action the name "<spell> on main tank".
class MainTankActionNameSupport
{
public:
    /// For the spell with this name.
    MainTankActionNameSupport(std::string spell) { name = std::string(spell) + " on main tank"; }

    /// The name of the spell and " on main tank".
    virtual std::string const getName() { return name; }

private:
    std::string name;
};

/// A buff on the main tank.
class BuffOnMainTankAction : public CastBuffSpellAction, public MainTankActionNameSupport
{
public:
    /// `checkIsOwner`: only a buff of the bot counts.
    BuffOnMainTankAction(PlayerbotAI* botAI, std::string spell, bool checkIsOwner = false)
        : CastBuffSpellAction(botAI, spell, checkIsOwner), MainTankActionNameSupport(spell)
    {
    }

public:
    /// The main tank.
    virtual Value<Unit*>* GetTargetValue();
    /// The name of the spell and " on main tank".
    virtual std::string const getName() { return MainTankActionNameSupport::getName(); }
};

#endif
