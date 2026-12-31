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
    CastSpellAction(PlayerbotAI* botAI, std::string const spell);

    std::string const GetTargetName() override { return "current target"; };
    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
    ActionThreatType getThreatType() override { return ActionThreatType::Single; }

    std::vector<NextAction> getPrerequisites() override;
    bool HasToComeCloser() override;

    std::string const getSpell() { return spell; }

protected:
    // Whether the target of this spell is the group member that needs a heal most. A bot walks to that one too.
    bool IsForHurtMember();
    // A buff for somebody in the group: the bot walks up to its range too.
    virtual bool IsBuffForMember() { return false; }

    std::string spell;
    float range;
};

/// A knockback scatters what the tank is holding, so a bot in a dungeon or raid leaves it out of its rotation, unless
/// noKnockbackGlyph has taken the knockback off the spell. Encounter code that needs one casts the spell itself.
class CastKnockbackSpellAction : public CastSpellAction
{
public:
    CastKnockbackSpellAction(PlayerbotAI* botAI, std::string const spell, uint32 noKnockbackGlyph)
        : CastSpellAction(botAI, spell), _noKnockbackGlyph(noKnockbackGlyph)
    {
    }

    static bool IsBlocked(Player* bot, uint32 noKnockbackGlyph);
    bool isUseful() override;

private:
    uint32 _noKnockbackGlyph;
};

/// A spell that gives an aura: not when the target has it already.
class CastAuraSpellAction : public CastSpellAction
{
public:
    CastAuraSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false, bool checkDuration = false,
                        uint32 beforeDuration = 0)
        : CastSpellAction(botAI, spell)
    {
        this->isOwner = isOwner;
        this->beforeDuration = beforeDuration;
        this->checkDuration = checkDuration;
    }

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
    CastMeleeSpellAction(PlayerbotAI* botAI, std::string const spell);
    bool isUseful() override;
};

/// A debuff on the enemy, when it lives long enough for it.
class CastDebuffSpellAction : public CastAuraSpellAction
{
public:
    CastDebuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false, float needLifeTime = 8.0f)
        : CastAuraSpellAction(botAI, spell, isOwner), needLifeTime(needLifeTime)
    {
    }
    bool isUseful() override;

private:
    float needLifeTime;
};

/// A debuff that only works near the enemy.
class CastMeleeDebuffSpellAction : public CastDebuffSpellAction
{
public:
    CastMeleeDebuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = false,
                               float needLifeTime = 8.0f);
    bool isUseful() override;
};

/// A debuff on one of the attackers that does not have it.
class CastDebuffSpellOnAttackerAction : public CastDebuffSpellAction
{
public:
    CastDebuffSpellOnAttackerAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = true,
                                    float needLifeTime = 8.0f)
        : CastDebuffSpellAction(botAI, spell, isOwner, needLifeTime)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on attacker"; }
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// A debuff on one of the attackers near the bot that does not have it.
class CastDebuffSpellOnMeleeAttackerAction : public CastDebuffSpellAction
{
public:
    CastDebuffSpellOnMeleeAttackerAction(PlayerbotAI* botAI, std::string const spell, bool isOwner = true,
                                         float needLifeTime = 8.0f)
        : CastDebuffSpellAction(botAI, spell, isOwner, needLifeTime)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on attacker"; }
    // ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
};

/// A buff on the bot itself.
class CastBuffSpellAction : public CastAuraSpellAction
{
public:
    CastBuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = false,
                        uint32 beforeDuration = 0);

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
    bool Execute(Event event) override;
};

/// A buff on the bot itself, or the version for the whole group when that is better.
class GroupBuffSpellAction : public CastBuffSpellAction
{
public:
    GroupBuffSpellAction(PlayerbotAI* botAI, std::string const spell, bool checkIsOwner = false,
                         uint32 beforeDuration = 0)
        : CastBuffSpellAction(botAI, spell, checkIsOwner, beforeDuration)
    {
    }

    bool isUseful() override;
    bool Execute(Event event) override;
};

/// A spell on the weapon in the main hand.
class CastEnchantItemMainHandAction : public CastSpellAction
{
public:
    CastEnchantItemMainHandAction(PlayerbotAI* botAI, std::string const spell);
    std::string const GetTargetName() override { return "self target"; }
    bool Execute(Event event) override;
    bool isPossible() override;
};

/// A spell on the weapon in the off hand.
class CastEnchantItemOffHandAction : public CastSpellAction
{
public:
    CastEnchantItemOffHandAction(PlayerbotAI* botAI, std::string const spell);
    std::string const GetTargetName() override { return "self target"; }
    bool Execute(Event event) override;
    bool isPossible() override;
};

/// A heal on the bot itself.
class CastHealingSpellAction : public CastAuraSpellAction
{
public:
    CastHealingSpellAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                           HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM, bool isOwner = true);

    std::string const GetTargetName() override { return "self target"; }
    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }
    // Yunfan: Mana efficiency tell the bot how to save mana. The higher the better.
    HealingManaEfficiency manaEfficiency;
    uint8 estAmount;
};

/// A heal for several members at once.
class CastAoeHealSpellAction : public CastHealingSpellAction
{
public:
    CastAoeHealSpellAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                           HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM)
        : CastHealingSpellAction(botAI, spell, estAmount, manaEfficiency)
    {
    }

    std::string const GetTargetName() override { return "party member to heal"; }
    bool isUseful() override;
};

/// Takes something bad away from the bot itself.
class CastCureSpellAction : public CastSpellAction
{
public:
    CastCureSpellAction(PlayerbotAI* botAI, std::string const spell);

    std::string const GetTargetName() override { return "self target"; }
};

/// Gives an action the name "<spell> on party".
class PartyMemberActionNameSupport
{
public:
    PartyMemberActionNameSupport(std::string const spell) { name = std::string(spell + " on party"); }

    std::string const getName() { return name; }

private:
    std::string name;
};

/// A heal on the member of the group that needs it most.
class HealPartyMemberAction : public CastHealingSpellAction, public PartyMemberActionNameSupport
{
public:
    HealPartyMemberAction(PlayerbotAI* botAI, std::string const spell, uint8 estAmount = 15.0f,
                          HealingManaEfficiency manaEfficiency = HealingManaEfficiency::MEDIUM, bool isOwner = true)
        : CastHealingSpellAction(botAI, spell, estAmount, manaEfficiency, isOwner), PartyMemberActionNameSupport(spell)
    {
    }

    std::string const GetTargetName() override { return "party member to heal"; }
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
};

/// Brings a dead member back to life.
class ResurrectPartyMemberAction : public CastSpellAction
{
public:
    ResurrectPartyMemberAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    std::string const GetTargetName() override { return "party member to resurrect"; }
    std::vector<NextAction> getPrerequisites() override
    {
        return NextAction::merge({NextAction("reach party member to resurrect")}, Action::getPrerequisites());
    }
};

/// Takes something bad away from a member of the group.
class CurePartyMemberAction : public CastSpellAction, public PartyMemberActionNameSupport
{
public:
    CurePartyMemberAction(PlayerbotAI* botAI, std::string const spell, uint32 dispelType)
        : CastSpellAction(botAI, spell), PartyMemberActionNameSupport(spell), dispelType(dispelType)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }

protected:
    uint32 dispelType;
};

/// A buff on a member of the group that does not have it.
class BuffOnPartyAction : public CastBuffSpellAction, public PartyMemberActionNameSupport
{
public:
    BuffOnPartyAction(PlayerbotAI* botAI, std::string const spell)
        : CastBuffSpellAction(botAI, spell), PartyMemberActionNameSupport(spell)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
    bool IsBuffForMember() override { return true; }
};

/// A buff on a member that does not have it, or the version for the whole group when that is better.
class GroupBuffOnPartyAction : public GroupBuffSpellAction, public PartyMemberActionNameSupport
{
public:
    GroupBuffOnPartyAction(PlayerbotAI* botAI, std::string const spell)
        : GroupBuffSpellAction(botAI, spell), PartyMemberActionNameSupport(spell)
    {
    }

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return PartyMemberActionNameSupport::getName(); }
};

/// Shoots with a bow, a gun, a crossbow or a wand.
class CastShootAction : public CastSpellAction
{
public:
    CastShootAction(PlayerbotAI* botAI);

    bool isUseful() override;
    bool isPossible() override;
    bool Execute(Event event) override;
    ActionThreatType getThreatType() override { return ActionThreatType::None; }

private:
    void UpdateWeapon();

    uint32 shootSpellId;
};

/// The bot heals itself with Lifeblood.
class CastLifeBloodAction : public CastHealingSpellAction
{
public:
    CastLifeBloodAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "lifeblood") {}
};

/// The bot heals itself with Gift of the Naaru.
class CastGiftOfTheNaaruAction : public CastHealingSpellAction
{
public:
    CastGiftOfTheNaaruAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "gift of the naaru") {}
};

/// An undead eats a dead body, to heal itself.
class CastCannibalizeAction : public CastHealingSpellAction
{
public:
    CastCannibalizeAction(PlayerbotAI* botAI) : CastHealingSpellAction(botAI, "cannibalize") {}
};

/// The bot casts Arcane Torrent on itself.
class CastArcaneTorrentAction : public CastBuffSpellAction
{
public:
    CastArcaneTorrentAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "arcane torrent") {}
};

/// The bot uses War Stomp on the enemies around it.
class CastWarStompAction : public CastMeleeSpellAction
{
public:
    CastWarStompAction(PlayerbotAI* botAI) : CastMeleeSpellAction(botAI, "war stomp") {}
};

/// Outside dungeons it ends the fight of a night elf. It holds until the bot moves or does something.
class CastShadowmeldAction : public CastBuffSpellAction
{
public:
    CastShadowmeldAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "shadowmeld") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

/// The bot casts Blood Fury on itself.
class CastBloodFuryAction : public CastBuffSpellAction
{
public:
    CastBloodFuryAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "blood fury") {}
};

/// The bot casts Berserking on itself.
class CastBerserkingAction : public CastBuffSpellAction
{
public:
    CastBerserkingAction(PlayerbotAI* botAI) : CastBuffSpellAction(botAI, "berserking") {}
};

/// A human ends a stun or a fear.
class CastEveryManForHimselfAction : public CastSpellAction
{
public:
    CastEveryManForHimselfAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "every man for himself") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isPossible() override;
};

/// An undead ends a fear, a charm or a sleep.
class CastWillOfTheForsakenAction : public CastSpellAction
{
public:
    CastWillOfTheForsakenAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "will of the forsaken") {}

    std::string const GetTargetName() override { return "self target"; }
    bool isPossible() override;
};

/// A dwarf turns to stone: no poison, disease or bleeding.
class CastStoneformAction : public CastSpellAction
{
public:
    CastStoneformAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "stoneform") {}

    std::string const GetTargetName() override { return "self target"; }
};

/// A gnome gets free when something holds it.
class CastEscapeArtistAction : public CastSpellAction
{
public:
    CastEscapeArtistAction(PlayerbotAI* botAI) : CastSpellAction(botAI, "escape artist") {}

    std::string const GetTargetName() override { return "self target"; }
};

/// The base for using a trinket.
class TrinketAction : public Action
{
public:
    TrinketAction(PlayerbotAI* botAI, std::string const name, bool breaksControl)
        : Action(botAI, name), _breaksControl(breaksControl)
    {
    }

    bool Execute(Event event) override;

private:
    bool UseTrinket(Item* trinket);

    bool const _breaksControl;
    std::unordered_map<uint64, uint32> trinketItemCooldownExpiries;
    std::unordered_map<uint32, uint32> trinketCategoryCooldownExpiries;
};

/// The bot uses its trinkets.
class UseTrinketAction : public TrinketAction
{
public:
    UseTrinketAction(PlayerbotAI* botAI) : TrinketAction(botAI, "use trinket", false) {}
};

/// The trinket that ends a stun or a fear.
class UsePvpTrinketAction : public TrinketAction
{
public:
    UsePvpTrinketAction(PlayerbotAI* botAI) : TrinketAction(botAI, "use pvp trinket", true) {}
};

/// A spell on a healer of the enemy.
class CastSpellOnEnemyHealerAction : public CastSpellAction
{
public:
    CastSpellOnEnemyHealerAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on enemy healer"; }
};

/// Slows down an enemy that should not get away.
class CastSnareSpellAction : public CastDebuffSpellAction
{
public:
    CastSnareSpellAction(PlayerbotAI* botAI, std::string const spell) : CastDebuffSpellAction(botAI, spell) {}

    bool isUseful() override;
    Value<Unit*>* GetTargetValue() override;
    std::string const getName() override { return spell + " on snare target"; }
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// Takes one enemy out of the fight for some time.
class CastCrowdControlSpellAction : public CastBuffSpellAction
{
public:
    CastCrowdControlSpellAction(PlayerbotAI* botAI, std::string const spell) : CastBuffSpellAction(botAI, spell) {}

    Value<Unit*>* GetTargetValue() override;
    bool Execute(Event event) override;
    bool isPossible() override;
    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// Protects a member of the group that is attacked.
class CastProtectSpellAction : public CastSpellAction
{
public:
    CastProtectSpellAction(PlayerbotAI* botAI, std::string const spell) : CastSpellAction(botAI, spell) {}

    std::string const GetTargetName() override;
    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// A spell of the vehicle that the bot sits in.
class CastVehicleSpellAction : public CastSpellAction
{
public:
    CastVehicleSpellAction(PlayerbotAI* botAI, std::string const& spell) : CastSpellAction(botAI, spell)
    {
        range = 120.0f;
    }

    std::string const GetTargetName() override { return "current target"; }
    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
    ActionThreatType getThreatType() override { return ActionThreatType::None; }
};

/// The vehicle of the bot uses Hurl Boulder.
class CastHurlBoulderAction : public CastVehicleSpellAction
{
public:
    CastHurlBoulderAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "hurl boulder") {}
};

/// The vehicle of the bot uses Steam Rush.
class CastSteamRushAction : public CastVehicleSpellAction
{
public:
    CastSteamRushAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "steam rush") {}
};

/// The vehicle of the bot uses Ram.
class CastRamAction : public CastVehicleSpellAction
{
public:
    CastRamAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "ram") {}
};

/// The vehicle of the bot uses Napalm.
class CastNapalmAction : public CastVehicleSpellAction
{
public:
    CastNapalmAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "napalm") {}
};

/// The vehicle of the bot uses Fire Cannon.
class CastFireCannonAction : public CastVehicleSpellAction
{
public:
    CastFireCannonAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "fire cannon") {}
};

/// The vehicle of the bot uses Steam Blast.
class CastSteamBlastAction : public CastVehicleSpellAction
{
public:
    CastSteamBlastAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "steam blast") {}
};

/// The vehicle of the bot uses Incendiary Rocket.
class CastIncendiaryRocketAction : public CastVehicleSpellAction
{
public:
    CastIncendiaryRocketAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "incendiary rocket") {}
};

/// The vehicle of the bot uses Rocket Blast.
class CastRocketBlastAction : public CastVehicleSpellAction
{
public:
    CastRocketBlastAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "rocket blast") {}
};

/// The vehicle of the bot uses Glaive Throw.
class CastGlaiveThrowAction : public CastVehicleSpellAction
{
public:
    CastGlaiveThrowAction(PlayerbotAI* botAI) : CastVehicleSpellAction(botAI, "glaive throw") {}
};

/// Gives an action the name "<spell> on main tank".
class MainTankActionNameSupport
{
public:
    MainTankActionNameSupport(std::string spell) { name = std::string(spell) + " on main tank"; }

    virtual std::string const getName() { return name; }

private:
    std::string name;
};

/// A buff on the main tank.
class BuffOnMainTankAction : public CastBuffSpellAction, public MainTankActionNameSupport
{
public:
    BuffOnMainTankAction(PlayerbotAI* botAI, std::string spell, bool checkIsOwner = false)
        : CastBuffSpellAction(botAI, spell, checkIsOwner), MainTankActionNameSupport(spell)
    {
    }

public:
    virtual Value<Unit*>* GetTargetValue();
    virtual std::string const getName() { return MainTankActionNameSupport::getName(); }
};

#endif
