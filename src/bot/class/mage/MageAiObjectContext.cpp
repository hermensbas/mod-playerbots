/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MageAiObjectContext.h"
#include "ArcaneMageStrategy.h"
#include "FireMageStrategy.h"
#include "FrostFireMageStrategy.h"
#include "FrostMageStrategy.h"
#include "GenericMageNonCombatStrategy.h"
#include "GroupRitualActions.h"
#include "GroupRitualTriggers.h"
#include "MageActions.h"
#include "MageTriggers.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "PullStrategy.h"

/// The strategies of a mage, by name.
class MageStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    MageStrategyFactoryInternal()
    {
        creators["nc"] = &MageStrategyFactoryInternal::nc;
        creators["pull"] = &MageStrategyFactoryInternal::pull;
        creators["aoe"] = &MageStrategyFactoryInternal::aoe;
        creators["cure"] = &MageStrategyFactoryInternal::cure;
        creators["buff"] = &MageStrategyFactoryInternal::buff;
        creators["boost"] = &MageStrategyFactoryInternal::boost;
        creators["cc"] = &MageStrategyFactoryInternal::cc;
        creators["firestarter"] = &MageStrategyFactoryInternal::firestarter;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericMageNonCombatStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new PullStrategy(botAI, "shoot"); }
    /// Makes the strategy "aoe".
    static Strategy* aoe(PlayerbotAI* botAI) { return new MageAoeStrategy(botAI); }
    /// Makes the strategy "cure".
    static Strategy* cure(PlayerbotAI* botAI) { return new MageCureStrategy(botAI); }
    /// Makes the strategy "buff".
    static Strategy* buff(PlayerbotAI* botAI) { return new MageBuffStrategy(botAI); }
    /// Makes the strategy "boost".
    static Strategy* boost(PlayerbotAI* botAI) { return new MageBoostStrategy(botAI); }
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new MageCcStrategy(botAI); }
    /// Makes the strategy "firestarter".
    static Strategy* firestarter(PlayerbotAI* botAI) { return new FirestarterStrategy(botAI); }
};

/// Strategies of a mage: only one of these at a time.
class MageCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    MageCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["frost"] = &MageCombatStrategyFactoryInternal::frost;
        creators["fire"] = &MageCombatStrategyFactoryInternal::fire;
        creators["frostfire"] = &MageCombatStrategyFactoryInternal::frostfire;
        creators["arcane"] = &MageCombatStrategyFactoryInternal::arcane;
    }

private:
    /// Makes the strategy "frost".
    static Strategy* frost(PlayerbotAI* botAI) { return new FrostMageStrategy(botAI); }
    /// Makes the strategy "fire".
    static Strategy* fire(PlayerbotAI* botAI) { return new FireMageStrategy(botAI); }
    /// Makes the strategy "frostfire".
    static Strategy* frostfire(PlayerbotAI* botAI) { return new FrostFireMageStrategy(botAI); }
    /// Makes the strategy "arcane".
    static Strategy* arcane(PlayerbotAI* botAI) { return new ArcaneMageStrategy(botAI); }
};

/// Strategies of a mage: only one of these at a time.
class MageBuffStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    MageBuffStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["bmana"] = &MageBuffStrategyFactoryInternal::bmana;
        creators["bdps"] = &MageBuffStrategyFactoryInternal::bdps;
    }

private:
    /// Makes the strategy "bmana".
    static Strategy* bmana(PlayerbotAI* botAI) { return new MageBuffManaStrategy(botAI); }
    /// Makes the strategy "bdps".
    static Strategy* bdps(PlayerbotAI* botAI) { return new MageBuffDpsStrategy(botAI); }
};

/// The triggers of a mage, by name.
class MageTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    MageTriggerFactoryInternal()
    {
        creators["combustion"] = &MageTriggerFactoryInternal::combustion;
        creators["fingers of frost"] = &MageTriggerFactoryInternal::fingers_of_frost;
        creators["brain freeze"] = &MageTriggerFactoryInternal::brain_freeze;
        creators["icy veins"] = &MageTriggerFactoryInternal::icy_veins;
        creators["cold snap"] = &MageTriggerFactoryInternal::cold_snap;
        creators["arcane intellect"] = &MageTriggerFactoryInternal::arcane_intellect;
        creators["arcane intellect on party"] = &MageTriggerFactoryInternal::arcane_intellect_on_party;
        creators["mage armor"] = &MageTriggerFactoryInternal::mage_armor;
        creators["molten armor"] = &MageTriggerFactoryInternal::molten_armor;
        creators["remove curse"] = &MageTriggerFactoryInternal::remove_curse;
        creators["remove curse on party"] = &MageTriggerFactoryInternal::remove_curse_on_party;
        creators["counterspell"] = &MageTriggerFactoryInternal::counterspell;
        creators["polymorph"] = &MageTriggerFactoryInternal::polymorph;
        creators["spellsteal"] = &MageTriggerFactoryInternal::spellsteal;
        creators["hot streak"] = &MageTriggerFactoryInternal::hot_streak;
        creators["living bomb"] = &MageTriggerFactoryInternal::living_bomb;
        creators["living bomb on attackers"] = &MageTriggerFactoryInternal::living_bomb_on_attackers;
        creators["missile barrage"] = &MageTriggerFactoryInternal::missile_barrage;
        creators["counterspell on enemy healer"] = &MageTriggerFactoryInternal::counterspell_enemy_healer;
        creators["arcane power"] = &MageTriggerFactoryInternal::arcane_power;
        creators["presence of mind"] = &MageTriggerFactoryInternal::presence_of_mind;
        creators["fire ward"] = &MageTriggerFactoryInternal::fire_ward;
        creators["blink"] = &MageTriggerFactoryInternal::blink;
        creators["frost ward"] = &MageTriggerFactoryInternal::frost_ward;
        creators["arcane blast stack"] = &MageTriggerFactoryInternal::arcane_blast_stack;
        creators["mirror image"] = &MageTriggerFactoryInternal::mirror_image;
        creators["frost nova on target"] = &MageTriggerFactoryInternal::frost_nova_on_target;
        creators["frostbite on target"] = &MageTriggerFactoryInternal::frostbite_on_target;
        creators["no focus magic"] = &MageTriggerFactoryInternal::no_focus_magic;
        creators["slow on enemy player"] = &MageTriggerFactoryInternal::slow_on_enemy_player;
        creators["firestarter"] = &MageTriggerFactoryInternal::firestarter;
        creators["improved scorch"] = &MageTriggerFactoryInternal::improved_scorch;
        creators["flamestrike nearby"] = &MageTriggerFactoryInternal::flamestrike_nearby;
        creators["flamestrike active and medium aoe"] = &MageTriggerFactoryInternal::flamestrike_blizzard;
        creators["arcane blast 4 stacks and missile barrage"] =
            &MageTriggerFactoryInternal::arcane_blast_4_stacks_and_missile_barrage;
        creators["icy veins on cd"] = &MageTriggerFactoryInternal::icy_veins_on_cd;
        creators["deep freeze on cd"] = &MageTriggerFactoryInternal::deep_freeze_on_cd;
        creators["no mana gem"] = &MageTriggerFactoryInternal::NoManaGem;
        creators["ritual of refreshment"] = &MageTriggerFactoryInternal::ritual_of_refreshment;
        creators["blizzard channel check"] = &MageTriggerFactoryInternal::blizzard_channel_check;
        creators["blast wave off cd"] = &MageTriggerFactoryInternal::blast_wave_off_cd;
        creators["blast wave off cd and medium aoe"] = &MageTriggerFactoryInternal::blast_wave_off_cd_and_medium_aoe;
        creators["no firestarter strategy"] = &MageTriggerFactoryInternal::no_firestarter_strategy;
        creators["enemy is close and no firestarter strategy"] =
            &MageTriggerFactoryInternal::enemy_is_close_and_no_firestarter_strategy;
        creators["enemy too close for spell and no firestarter strategy"] =
            &MageTriggerFactoryInternal::enemy_too_close_for_spell_and_no_firestarter_strategy;
    }

private:
    /// Makes the trigger "presence of mind".
    static Trigger* presence_of_mind(PlayerbotAI* botAI) { return new PresenceOfMindTrigger(botAI); }
    /// Makes the trigger "frost ward".
    static Trigger* frost_ward(PlayerbotAI* botAI) { return new FrostWardTrigger(botAI); }
    /// Makes the trigger "fire ward".
    static Trigger* fire_ward(PlayerbotAI* botAI) { return new FireWardTrigger(botAI); }
    /// Makes the trigger "blink".
    static Trigger* blink(PlayerbotAI* botAI) { return new BlinkTrigger(botAI); }
    /// Makes the trigger "arcane power".
    static Trigger* arcane_power(PlayerbotAI* botAI) { return new ArcanePowerTrigger(botAI); }
    /// Makes the trigger "hot streak".
    static Trigger* hot_streak(PlayerbotAI* botAI) { return new HotStreakTrigger(botAI); }
    /// Makes the trigger "combustion".
    static Trigger* combustion(PlayerbotAI* botAI) { return new CombustionTrigger(botAI); }
    /// Makes the trigger "fingers of frost".
    static Trigger* fingers_of_frost(PlayerbotAI* botAI) { return new FingersOfFrostTrigger(botAI); }
    /// Makes the trigger "brain freeze".
    static Trigger* brain_freeze(PlayerbotAI* botAI) { return new BrainFreezeTrigger(botAI); }
    /// Makes the trigger "icy veins".
    static Trigger* icy_veins(PlayerbotAI* botAI) { return new IcyVeinsTrigger(botAI); }
    /// Makes the trigger "cold snap".
    static Trigger* cold_snap(PlayerbotAI* botAI) { return new ColdSnapTrigger(botAI); }
    /// Makes the trigger "arcane intellect".
    static Trigger* arcane_intellect(PlayerbotAI* botAI) { return new ArcaneIntellectTrigger(botAI); }
    /// Makes the trigger "arcane intellect on party".
    static Trigger* arcane_intellect_on_party(PlayerbotAI* botAI) { return new ArcaneIntellectOnPartyTrigger(botAI); }
    /// Makes the trigger "mage armor".
    static Trigger* mage_armor(PlayerbotAI* botAI) { return new MageArmorTrigger(botAI); }
    /// Makes the trigger "molten armor".
    static Trigger* molten_armor(PlayerbotAI* botAI) { return new MoltenArmorTrigger(botAI); }
    /// Makes the trigger "remove curse".
    static Trigger* remove_curse(PlayerbotAI* botAI) { return new RemoveCurseTrigger(botAI); }
    /// Makes the trigger "remove curse on party".
    static Trigger* remove_curse_on_party(PlayerbotAI* botAI) { return new PartyMemberRemoveCurseTrigger(botAI); }
    /// Makes the trigger "counterspell".
    static Trigger* counterspell(PlayerbotAI* botAI) { return new CounterspellInterruptSpellTrigger(botAI); }
    /// Makes the trigger "polymorph".
    static Trigger* polymorph(PlayerbotAI* botAI) { return new PolymorphTrigger(botAI); }
    /// Makes the trigger "spellsteal".
    static Trigger* spellsteal(PlayerbotAI* botAI) { return new SpellstealTrigger(botAI); }
    /// Makes the trigger "living bomb".
    static Trigger* living_bomb(PlayerbotAI* botAI) { return new LivingBombTrigger(botAI); }
    /// Makes the trigger "living bomb on attackers".
    static Trigger* living_bomb_on_attackers(PlayerbotAI* botAI) { return new LivingBombOnAttackersTrigger(botAI); }
    /// Makes the trigger "missile barrage".
    static Trigger* missile_barrage(PlayerbotAI* botAI) { return new MissileBarrageTrigger(botAI); }
    /// Makes the trigger "counterspell on enemy healer".
    static Trigger* counterspell_enemy_healer(PlayerbotAI* botAI) { return new CounterspellEnemyHealerTrigger(botAI); }
    /// Makes the trigger "arcane blast stack".
    static Trigger* arcane_blast_stack(PlayerbotAI* botAI) { return new ArcaneBlastStackTrigger(botAI); }
    /// Makes the trigger "mirror image".
    static Trigger* mirror_image(PlayerbotAI* botAI) { return new MirrorImageTrigger(botAI); }
    /// Makes the trigger "frost nova on target".
    static Trigger* frost_nova_on_target(PlayerbotAI* botAI) { return new FrostNovaOnTargetTrigger(botAI); }
    /// Makes the trigger "frostbite on target".
    static Trigger* frostbite_on_target(PlayerbotAI* botAI) { return new FrostbiteOnTargetTrigger(botAI); }
    /// Makes the trigger "no focus magic".
    static Trigger* no_focus_magic(PlayerbotAI* botAI) { return new NoFocusMagicTrigger(botAI); }
    /// Makes the trigger "slow on enemy player".
    static Trigger* slow_on_enemy_player(PlayerbotAI* botAI) { return new SnarePlayerTrigger(botAI, "slow"); }
    /// Makes the trigger "improved scorch".
    static Trigger* improved_scorch(PlayerbotAI* botAI) { return new ImprovedScorchTrigger(botAI); }
    /// Makes the trigger "firestarter".
    static Trigger* firestarter(PlayerbotAI* botAI) { return new FirestarterTrigger(botAI); }
    /// Makes the trigger "flamestrike nearby".
    static Trigger* flamestrike_nearby(PlayerbotAI* botAI) { return new FlamestrikeNearbyTrigger(botAI); }
    /// Makes the trigger "flamestrike active and medium aoe".
    static Trigger* flamestrike_blizzard(PlayerbotAI* botAI) { return new FlamestrikeBlizzardTrigger(botAI); }
    /// Makes the trigger "arcane blast 4 stacks and missile barrage".
    static Trigger* arcane_blast_4_stacks_and_missile_barrage(PlayerbotAI* botAI)
    {
        return new ArcaneBlast4StacksAndMissileBarrageTrigger(botAI);
    }
    /// Makes the trigger "icy veins on cd".
    static Trigger* icy_veins_on_cd(PlayerbotAI* botAI) { return new IcyVeinsCooldownTrigger(botAI); }
    /// Makes the trigger "deep freeze on cd".
    static Trigger* deep_freeze_on_cd(PlayerbotAI* botAI) { return new DeepFreezeCooldownTrigger(botAI); }
    /// Makes the trigger "no mana gem".
    static Trigger* NoManaGem(PlayerbotAI* botAI) { return new NoManaGemTrigger(botAI); }
    /// Makes the trigger "ritual of refreshment".
    static Trigger* ritual_of_refreshment(PlayerbotAI* botAI)
    {
        return new GroupRitualTrigger(botAI, "ritual of refreshment");
    }
    /// Makes the trigger "blizzard channel check".
    static Trigger* blizzard_channel_check(PlayerbotAI* botAI) { return new BlizzardChannelCheckTrigger(botAI); }
    /// Makes the trigger "blast wave off cd".
    static Trigger* blast_wave_off_cd(PlayerbotAI* botAI) { return new BlastWaveOffCdTrigger(botAI); }
    /// Makes the trigger "blast wave off cd and medium aoe".
    static Trigger* blast_wave_off_cd_and_medium_aoe(PlayerbotAI* botAI)
    {
        return new BlastWaveOffCdTriggerAndMediumAoeTrigger(botAI);
    }
    /// Makes the trigger "no firestarter strategy".
    static Trigger* no_firestarter_strategy(PlayerbotAI* botAI) { return new NoFirestarterStrategyTrigger(botAI); }
    /// Makes the trigger "enemy is close and no firestarter strategy".
    static Trigger* enemy_is_close_and_no_firestarter_strategy(PlayerbotAI* botAI)
    {
        return new EnemyIsCloseAndNoFirestarterStrategyTrigger(botAI);
    }
    /// Makes the trigger "enemy too close for spell and no firestarter strategy".
    static Trigger* enemy_too_close_for_spell_and_no_firestarter_strategy(PlayerbotAI* botAI)
    {
        return new EnemyTooCloseForSpellAndNoFirestarterStrategyTrigger(botAI);
    }
};

/// The actions of a mage, by name.
class MageAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    MageAiObjectContextInternal()
    {
        creators["arcane power"] = &MageAiObjectContextInternal::arcane_power;
        creators["presence of mind"] = &MageAiObjectContextInternal::presence_of_mind;
        creators["frostbolt"] = &MageAiObjectContextInternal::frostbolt;
        creators["frostfire bolt"] = &MageAiObjectContextInternal::frostfire_bolt;
        creators["ice lance"] = &MageAiObjectContextInternal::ice_lance;
        creators["deep freeze"] = &MageAiObjectContextInternal::deep_freeze;
        creators["blizzard"] = &MageAiObjectContextInternal::blizzard;
        creators["cone of cold"] = &MageAiObjectContextInternal::cone_of_cold;
        creators["frost nova"] = &MageAiObjectContextInternal::frost_nova;
        creators["arcane intellect"] = &MageAiObjectContextInternal::arcane_intellect;
        creators["arcane intellect on party"] = &MageAiObjectContextInternal::arcane_intellect_on_party;
        creators["conjure water"] = &MageAiObjectContextInternal::conjure_water;
        creators["conjure food"] = &MageAiObjectContextInternal::conjure_food;
        creators["conjure refreshment"] = &MageAiObjectContextInternal::conjure_refreshment;
        creators["ritual of refreshment"] = &MageAiObjectContextInternal::ritual_of_refreshment;
        creators["arcane explosion"] = &MageAiObjectContextInternal::arcane_explosion;
        creators["conjure mana gem"] = &MageAiObjectContextInternal::conjure_mana_gem;
        creators["molten armor"] = &MageAiObjectContextInternal::molten_armor;
        creators["mage armor"] = &MageAiObjectContextInternal::mage_armor;
        creators["ice armor"] = &MageAiObjectContextInternal::ice_armor;
        creators["frost armor"] = &MageAiObjectContextInternal::frost_armor;
        creators["fireball"] = &MageAiObjectContextInternal::fireball;
        creators["pyroblast"] = &MageAiObjectContextInternal::pyroblast;
        creators["flamestrike"] = &MageAiObjectContextInternal::flamestrike;
        creators["fire blast"] = &MageAiObjectContextInternal::fire_blast;
        creators["scorch"] = &MageAiObjectContextInternal::scorch;
        creators["counterspell"] = &MageAiObjectContextInternal::counterspell;
        creators["remove curse"] = &MageAiObjectContextInternal::remove_curse;
        creators["remove curse on party"] = &MageAiObjectContextInternal::remove_curse_on_party;
        creators["remove lesser curse"] = &MageAiObjectContextInternal::remove_lesser_curse;
        creators["remove lesser curse on party"] = &MageAiObjectContextInternal::remove_lesser_curse_on_party;
        creators["icy veins"] = &MageAiObjectContextInternal::icy_veins;
        creators["cold snap"] = &MageAiObjectContextInternal::cold_snap;
        creators["ice barrier"] = &MageAiObjectContextInternal::ice_barrier;
        creators["summon water elemental"] = &MageAiObjectContextInternal::summon_water_elemental;
        creators["combustion"] = &MageAiObjectContextInternal::combustion;
        creators["ice block"] = &MageAiObjectContextInternal::ice_block;
        creators["polymorph"] = &MageAiObjectContextInternal::polymorph;
        creators["spellsteal"] = &MageAiObjectContextInternal::spellsteal;
        creators["living bomb"] = &MageAiObjectContextInternal::living_bomb;
        creators["living bomb on attackers"] = &MageAiObjectContextInternal::living_bomb_on_attackers;
        creators["dragon's breath"] = &MageAiObjectContextInternal::dragons_breath;
        creators["blast wave"] = &MageAiObjectContextInternal::blast_wave;
        creators["invisibility"] = &MageAiObjectContextInternal::invisibility;
        creators["evocation"] = &MageAiObjectContextInternal::evocation;
        creators["arcane blast"] = &MageAiObjectContextInternal::arcane_blast;
        creators["arcane barrage"] = &MageAiObjectContextInternal::arcane_barrage;
        creators["arcane missiles"] = &MageAiObjectContextInternal::arcane_missiles;
        creators["counterspell on enemy healer"] = &MageAiObjectContextInternal::counterspell_on_enemy_healer;
        creators["fire ward"] = &MageAiObjectContextInternal::fire_ward;
        creators["frost ward"] = &MageAiObjectContextInternal::frost_ward;
        creators["mirror image"] = &MageAiObjectContextInternal::mirror_image;
        creators["focus magic on party"] = &MageAiObjectContextInternal::focus_magic_on_party;
        creators["slow on snare target"] = &MageAiObjectContextInternal::slow_on_snare_target;
        creators["blink"] = &MageAiObjectContextInternal::blink;
        creators["blink back"] = &MageAiObjectContextInternal::blink_back;
        creators["use mana sapphire"] = &MageAiObjectContextInternal::use_mana_sapphire;
        creators["use mana emerald"] = &MageAiObjectContextInternal::use_mana_emerald;
        creators["use mana ruby"] = &MageAiObjectContextInternal::use_mana_ruby;
        creators["use mana citrine"] = &MageAiObjectContextInternal::use_mana_citrine;
        creators["use mana jade"] = &MageAiObjectContextInternal::use_mana_jade;
        creators["use mana agate"] = &MageAiObjectContextInternal::use_mana_agate;
        creators["mana shield"] = &MageAiObjectContextInternal::mana_shield;
    }

private:
    /// Makes the action "presence of mind".
    static Action* presence_of_mind(PlayerbotAI* botAI) { return new CastPresenceOfMindAction(botAI); }
    /// Makes the action "frost ward".
    static Action* frost_ward(PlayerbotAI* botAI) { return new CastFrostWardAction(botAI); }
    /// Makes the action "fire ward".
    static Action* fire_ward(PlayerbotAI* botAI) { return new CastFireWardAction(botAI); }
    /// Makes the action "arcane power".
    static Action* arcane_power(PlayerbotAI* botAI) { return new CastArcanePowerAction(botAI); }
    /// Makes the action "arcane missiles".
    static Action* arcane_missiles(PlayerbotAI* botAI) { return new CastArcaneMissilesAction(botAI); }
    /// Makes the action "arcane barrage".
    static Action* arcane_barrage(PlayerbotAI* botAI) { return new CastArcaneBarrageAction(botAI); }
    /// Makes the action "arcane blast".
    static Action* arcane_blast(PlayerbotAI* botAI) { return new CastArcaneBlastAction(botAI); }
    /// Makes the action "frostbolt".
    static Action* frostbolt(PlayerbotAI* botAI) { return new CastFrostboltAction(botAI); }
    /// Makes the action "frostfire bolt".
    static Action* frostfire_bolt(PlayerbotAI* botAI) { return new CastFrostfireBoltAction(botAI); }
    /// Makes the action "ice lance".
    static Action* ice_lance(PlayerbotAI* botAI) { return new CastIceLanceAction(botAI); }
    /// Makes the action "deep freeze".
    static Action* deep_freeze(PlayerbotAI* botAI) { return new CastDeepFreezeAction(botAI); }
    /// Makes the action "blizzard".
    static Action* blizzard(PlayerbotAI* botAI) { return new CastBlizzardAction(botAI); }
    /// Makes the action "cone of cold".
    static Action* cone_of_cold(PlayerbotAI* botAI) { return new CastConeOfColdAction(botAI); }
    /// Makes the action "frost nova".
    static Action* frost_nova(PlayerbotAI* botAI) { return new CastFrostNovaAction(botAI); }
    /// Makes the action "arcane intellect".
    static Action* arcane_intellect(PlayerbotAI* botAI) { return new CastArcaneIntellectAction(botAI); }
    /// Makes the action "arcane intellect on party".
    static Action* arcane_intellect_on_party(PlayerbotAI* botAI) { return new CastArcaneIntellectOnPartyAction(botAI); }
    /// Makes the action "conjure water".
    static Action* conjure_water(PlayerbotAI* botAI) { return new CastConjureWaterAction(botAI); }
    /// Makes the action "conjure food".
    static Action* conjure_food(PlayerbotAI* botAI) { return new CastConjureFoodAction(botAI); }
    /// Makes the action "conjure refreshment".
    static Action* conjure_refreshment(PlayerbotAI* botAI) { return new CastConjureRefreshmentAction(botAI); }
    /// Makes the action "ritual of refreshment".
    static Action* ritual_of_refreshment(PlayerbotAI* botAI)
    {
        return new CastGroupRitualAction(botAI, "ritual of refreshment");
    }
    /// Makes the action "arcane explosion".
    static Action* arcane_explosion(PlayerbotAI* botAI) { return new CastArcaneExplosionAction(botAI); }
    /// Makes the action "conjure mana gem".
    static Action* conjure_mana_gem(PlayerbotAI* botAI) { return new CastConjureManaGemAction(botAI); }
    /// Makes the action "molten armor".
    static Action* molten_armor(PlayerbotAI* botAI) { return new CastMoltenArmorAction(botAI); }
    /// Makes the action "mage armor".
    static Action* mage_armor(PlayerbotAI* botAI) { return new CastMageArmorAction(botAI); }
    /// Makes the action "ice armor".
    static Action* ice_armor(PlayerbotAI* botAI) { return new CastIceArmorAction(botAI); }
    /// Makes the action "frost armor".
    static Action* frost_armor(PlayerbotAI* botAI) { return new CastFrostArmorAction(botAI); }
    /// Makes the action "fireball".
    static Action* fireball(PlayerbotAI* botAI) { return new CastFireballAction(botAI); }
    /// Makes the action "pyroblast".
    static Action* pyroblast(PlayerbotAI* botAI) { return new CastPyroblastAction(botAI); }
    /// Makes the action "flamestrike".
    static Action* flamestrike(PlayerbotAI* botAI) { return new CastFlamestrikeAction(botAI); }
    /// Makes the action "fire blast".
    static Action* fire_blast(PlayerbotAI* botAI) { return new CastFireBlastAction(botAI); }
    /// Makes the action "scorch".
    static Action* scorch(PlayerbotAI* botAI) { return new CastScorchAction(botAI); }
    /// Makes the action "counterspell".
    static Action* counterspell(PlayerbotAI* botAI) { return new CastCounterspellAction(botAI); }
    /// Makes the action "remove curse".
    static Action* remove_curse(PlayerbotAI* botAI) { return new CastRemoveCurseAction(botAI); }
    /// Makes the action "remove curse on party".
    static Action* remove_curse_on_party(PlayerbotAI* botAI) { return new CastRemoveCurseOnPartyAction(botAI); }
    /// Makes the action "remove lesser curse".
    static Action* remove_lesser_curse(PlayerbotAI* botAI) { return new CastRemoveLesserCurseAction(botAI); }
    /// Makes the action "remove lesser curse on party".
    static Action* remove_lesser_curse_on_party(PlayerbotAI* botAI)
    {
        return new CastRemoveLesserCurseOnPartyAction(botAI);
    }
    /// Makes the action "icy veins".
    static Action* icy_veins(PlayerbotAI* botAI) { return new CastIcyVeinsAction(botAI); }
    /// Makes the action "cold snap".
    static Action* cold_snap(PlayerbotAI* botAI) { return new CastColdSnapAction(botAI); }
    /// Makes the action "ice barrier".
    static Action* ice_barrier(PlayerbotAI* botAI) { return new CastIceBarrierAction(botAI); }
    /// Makes the action "summon water elemental".
    static Action* summon_water_elemental(PlayerbotAI* botAI) { return new CastSummonWaterElementalAction(botAI); }
    /// Makes the action "combustion".
    static Action* combustion(PlayerbotAI* botAI) { return new CastCombustionAction(botAI); }
    /// Makes the action "ice block".
    static Action* ice_block(PlayerbotAI* botAI) { return new CastIceBlockAction(botAI); }
    /// Makes the action "polymorph".
    static Action* polymorph(PlayerbotAI* botAI) { return new CastPolymorphAction(botAI); }
    /// Makes the action "spellsteal".
    static Action* spellsteal(PlayerbotAI* botAI) { return new CastSpellstealAction(botAI); }
    /// Makes the action "living bomb".
    static Action* living_bomb(PlayerbotAI* botAI) { return new CastLivingBombAction(botAI); }
    /// Makes the action "living bomb on attackers".
    static Action* living_bomb_on_attackers(PlayerbotAI* botAI) { return new CastLivingBombOnAttackersAction(botAI); }
    /// Makes the action "dragon's breath".
    static Action* dragons_breath(PlayerbotAI* botAI) { return new CastDragonsBreathAction(botAI); }
    /// Makes the action "blast wave".
    static Action* blast_wave(PlayerbotAI* botAI) { return new CastBlastWaveAction(botAI); }
    /// Makes the action "invisibility".
    static Action* invisibility(PlayerbotAI* botAI) { return new CastInvisibilityAction(botAI); }
    /// Makes the action "evocation".
    static Action* evocation(PlayerbotAI* botAI) { return new CastEvocationAction(botAI); }
    /// Makes the action "counterspell on enemy healer".
    static Action* counterspell_on_enemy_healer(PlayerbotAI* botAI)
    {
        return new CastCounterspellOnEnemyHealerAction(botAI);
    }
    /// Makes the action "mirror image".
    static Action* mirror_image(PlayerbotAI* botAI) { return new CastMirrorImageAction(botAI); }
    /// Makes the action "focus magic on party".
    static Action* focus_magic_on_party(PlayerbotAI* botAI) { return new CastFocusMagicOnPartyAction(botAI); }
    /// Makes the action "slow on snare target".
    static Action* slow_on_snare_target(PlayerbotAI* botAI) { return new CastSlowAction(botAI); }
    /// Makes the action "blink".
    static Action* blink(PlayerbotAI* botAI) { return new CastBlinkAction(botAI); }
    /// Makes the action "blink back".
    static Action* blink_back(PlayerbotAI* botAI) { return new CastBlinkBackAction(botAI); }
    /// Makes the action "use mana sapphire".
    static Action* use_mana_sapphire(PlayerbotAI* botAI) { return new UseManaSapphireAction(botAI); }
    /// Makes the action "use mana emerald".
    static Action* use_mana_emerald(PlayerbotAI* botAI) { return new UseManaEmeraldAction(botAI); }
    /// Makes the action "use mana ruby".
    static Action* use_mana_ruby(PlayerbotAI* botAI) { return new UseManaRubyAction(botAI); }
    /// Makes the action "use mana citrine".
    static Action* use_mana_citrine(PlayerbotAI* botAI) { return new UseManaCitrineAction(botAI); }
    /// Makes the action "use mana jade".
    static Action* use_mana_jade(PlayerbotAI* botAI) { return new UseManaJadeAction(botAI); }
    /// Makes the action "use mana agate".
    static Action* use_mana_agate(PlayerbotAI* botAI) { return new UseManaAgateAction(botAI); }
    /// Makes the action "mana shield".
    static Action* mana_shield(PlayerbotAI* botAI) { return new CastManaShieldAction(botAI); }
};

SharedNamedObjectContextList<Strategy> MageAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> MageAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> MageAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> MageAiObjectContext::sharedValueContexts;

MageAiObjectContext::MageAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void MageAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void MageAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new MageStrategyFactoryInternal());
    strategyContexts.Add(new MageCombatStrategyFactoryInternal());
    strategyContexts.Add(new MageBuffStrategyFactoryInternal());
}

void MageAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new MageAiObjectContextInternal());
}

void MageAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new MageTriggerFactoryInternal());
}

void MageAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
