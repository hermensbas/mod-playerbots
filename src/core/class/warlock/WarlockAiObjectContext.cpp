/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "WarlockAiObjectContext.h"
#include "AfflictionWarlockStrategy.h"
#include "DemonologyWarlockStrategy.h"
#include "DestructionWarlockStrategy.h"
#include "GenericTriggers.h"
#include "GenericWarlockNonCombatStrategy.h"
#include "GroupRitualActions.h"
#include "GroupRitualTriggers.h"
#include "NamedObjectContext.h"
#include "Playerbots.h"
#include "PullStrategy.h"
#include "Strategy.h"
#include "TankWarlockStrategy.h"
#include "UseItemAction.h"
#include "WarlockActions.h"
#include "WarlockTriggers.h"

/// The strategies of a warlock, by name.
class WarlockStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockStrategyFactoryInternal()
    {
        creators["nc"] = &WarlockStrategyFactoryInternal::nc;
        creators["pull"] = &WarlockStrategyFactoryInternal::pull;
        creators["boost"] = &WarlockStrategyFactoryInternal::boost;
        creators["cc"] = &WarlockStrategyFactoryInternal::cc;
        creators["pet"] = &WarlockStrategyFactoryInternal::pet;
        creators["meta melee"] = &WarlockStrategyFactoryInternal::meta_melee_aoe;
        creators["tank"] = &WarlockStrategyFactoryInternal::tank;
        creators["aoe"] = &WarlockStrategyFactoryInternal::aoe;
    }

private:
    /// Makes the strategy "nc".
    static Strategy* nc(PlayerbotAI* botAI) { return new GenericWarlockNonCombatStrategy(botAI); }
    /// Makes the strategy "pull".
    static Strategy* pull(PlayerbotAI* botAI) { return new PullStrategy(botAI, "shoot"); }
    /// Makes the strategy "boost".
    static Strategy* boost(PlayerbotAI* botAI) { return new WarlockBoostStrategy(botAI); }
    /// Makes the strategy "cc".
    static Strategy* cc(PlayerbotAI* botAI) { return new WarlockCcStrategy(botAI); }
    /// Makes the strategy "pet".
    static Strategy* pet(PlayerbotAI* botAI) { return new WarlockPetStrategy(botAI); }
    /// Makes the strategy "meta melee".
    static Strategy* meta_melee_aoe(PlayerbotAI* botAI) { return new MetaMeleeAoeStrategy(botAI); }
    /// Makes the strategy "tank".
    static Strategy* tank(PlayerbotAI* botAI) { return new TankWarlockStrategy(botAI); }
    /// Makes the strategy "aoe".
    static Strategy* aoe(PlayerbotAI* botAI) { return new AoEWarlockStrategy(botAI); }
};

/// Strategies of a warlock: only one of these at a time.
class WarlockCombatStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockCombatStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["affli"] = &WarlockCombatStrategyFactoryInternal::affliction;
        creators["demo"] = &WarlockCombatStrategyFactoryInternal::demonology;
        creators["destro"] = &WarlockCombatStrategyFactoryInternal::destruction;
    }

private:
    /// Makes the strategy "affli".
    static Strategy* affliction(PlayerbotAI* botAI) { return new AfflictionWarlockStrategy(botAI); }
    /// Makes the strategy "demo".
    static Strategy* demonology(PlayerbotAI* botAI) { return new DemonologyWarlockStrategy(botAI); }
    /// Makes the strategy "destro".
    static Strategy* destruction(PlayerbotAI* botAI) { return new DestructionWarlockStrategy(botAI); }
};

/// Strategies of a warlock: only one of these at a time.
class WarlockPetStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockPetStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["imp"] = &WarlockPetStrategyFactoryInternal::imp;
        creators["voidwalker"] = &WarlockPetStrategyFactoryInternal::voidwalker;
        creators["succubus"] = &WarlockPetStrategyFactoryInternal::succubus;
        creators["felhunter"] = &WarlockPetStrategyFactoryInternal::felhunter;
        creators["felguard"] = &WarlockPetStrategyFactoryInternal::felguard;
    }

private:
    /// Makes the strategy "imp".
    static Strategy* imp(PlayerbotAI* botAI) { return new SummonImpStrategy(botAI); }
    /// Makes the strategy "voidwalker".
    static Strategy* voidwalker(PlayerbotAI* botAI) { return new SummonVoidwalkerStrategy(botAI); }
    /// Makes the strategy "succubus".
    static Strategy* succubus(PlayerbotAI* botAI) { return new SummonSuccubusStrategy(botAI); }
    /// Makes the strategy "felhunter".
    static Strategy* felhunter(PlayerbotAI* botAI) { return new SummonFelhunterStrategy(botAI); }
    /// Makes the strategy "felguard".
    static Strategy* felguard(PlayerbotAI* botAI) { return new SummonFelguardStrategy(botAI); }
};

/// Strategies of a warlock: only one of these at a time.
class WarlockSoulstoneStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockSoulstoneStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["ss self"] = &WarlockSoulstoneStrategyFactoryInternal::soulstone_self;
        creators["ss master"] = &WarlockSoulstoneStrategyFactoryInternal::soulstone_master;
        creators["ss tank"] = &WarlockSoulstoneStrategyFactoryInternal::soulstone_tank;
        creators["ss healer"] = &WarlockSoulstoneStrategyFactoryInternal::soulstone_healer;
    }

private:
    /// Makes the strategy "ss self".
    static Strategy* soulstone_self(PlayerbotAI* botAI) { return new SoulstoneSelfStrategy(botAI); }
    /// Makes the strategy "ss master".
    static Strategy* soulstone_master(PlayerbotAI* botAI) { return new SoulstoneMasterStrategy(botAI); }
    /// Makes the strategy "ss tank".
    static Strategy* soulstone_tank(PlayerbotAI* botAI) { return new SoulstoneTankStrategy(botAI); }
    /// Makes the strategy "ss healer".
    static Strategy* soulstone_healer(PlayerbotAI* botAI) { return new SoulstoneHealerStrategy(botAI); }
};

/// Strategies of a warlock: only one of these at a time.
class WarlockCurseStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockCurseStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["curse of agony"] = &WarlockCurseStrategyFactoryInternal::curse_of_agony;
        creators["curse of elements"] = &WarlockCurseStrategyFactoryInternal::curse_of_elements;
        creators["curse of doom"] = &WarlockCurseStrategyFactoryInternal::curse_of_doom;
        creators["curse of exhaustion"] = &WarlockCurseStrategyFactoryInternal::curse_of_exhaustion;
        creators["curse of tongues"] = &WarlockCurseStrategyFactoryInternal::curse_of_tongues;
        creators["curse of weakness"] = &WarlockCurseStrategyFactoryInternal::curse_of_weakness;
    }

private:
    /// Makes the strategy "curse of agony".
    static Strategy* curse_of_agony(PlayerbotAI* botAI) { return new WarlockCurseOfAgonyStrategy(botAI); }
    /// Makes the strategy "curse of elements".
    static Strategy* curse_of_elements(PlayerbotAI* botAI) { return new WarlockCurseOfTheElementsStrategy(botAI); }
    /// Makes the strategy "curse of doom".
    static Strategy* curse_of_doom(PlayerbotAI* botAI) { return new WarlockCurseOfDoomStrategy(botAI); }
    /// Makes the strategy "curse of exhaustion".
    static Strategy* curse_of_exhaustion(PlayerbotAI* botAI) { return new WarlockCurseOfExhaustionStrategy(botAI); }
    /// Makes the strategy "curse of tongues".
    static Strategy* curse_of_tongues(PlayerbotAI* botAI) { return new WarlockCurseOfTonguesStrategy(botAI); }
    /// Makes the strategy "curse of weakness".
    static Strategy* curse_of_weakness(PlayerbotAI* botAI) { return new WarlockCurseOfWeaknessStrategy(botAI); }
};

/// Strategies of a warlock: only one of these at a time.
class WarlockWeaponStoneStrategyFactoryInternal : public NamedObjectContext<Strategy>
{
public:
    /// Fills the list of names.
    WarlockWeaponStoneStrategyFactoryInternal() : NamedObjectContext<Strategy>(false, true)
    {
        creators["firestone"] = &WarlockWeaponStoneStrategyFactoryInternal::firestone;
        creators["spellstone"] = &WarlockWeaponStoneStrategyFactoryInternal::spellstone;
    }

private:
    /// Makes the strategy "firestone".
    static Strategy* firestone(PlayerbotAI* botAI) { return new UseFirestoneStrategy(botAI); }
    /// Makes the strategy "spellstone".
    static Strategy* spellstone(PlayerbotAI* botAI) { return new UseSpellstoneStrategy(botAI); }
};

/// The triggers of a warlock, by name.
class WarlockTriggerFactoryInternal : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    WarlockTriggerFactoryInternal()
    {
        creators["shadow trance"] = &WarlockTriggerFactoryInternal::shadow_trance;
        creators["demon armor"] = &WarlockTriggerFactoryInternal::demon_armor;
        creators["soul link"] = &WarlockTriggerFactoryInternal::soul_link;
        creators["unending breath"] = &WarlockTriggerFactoryInternal::unending_breath;
        creators["unending breath on party"] = &WarlockTriggerFactoryInternal::unending_breath_on_party;
        creators["no soul shard"] = &WarlockTriggerFactoryInternal::no_soul_shard;
        creators["too many soul shards"] = &WarlockTriggerFactoryInternal::too_many_soul_shards;
        creators["no healthstone"] = &WarlockTriggerFactoryInternal::HasHealthstone;
        creators["ritual of souls"] = &WarlockTriggerFactoryInternal::ritual_of_souls;
        creators["no firestone"] = &WarlockTriggerFactoryInternal::HasFirestone;
        creators["no spellstone"] = &WarlockTriggerFactoryInternal::HasSpellstone;
        creators["no soulstone"] = &WarlockTriggerFactoryInternal::OutOfSoulstone;
        creators["firestone"] = &WarlockTriggerFactoryInternal::firestone;
        creators["spellstone"] = &WarlockTriggerFactoryInternal::spellstone;
        creators["soulstone"] = &WarlockTriggerFactoryInternal::soulstone;
        creators["banish"] = &WarlockTriggerFactoryInternal::banish;
        creators["fear"] = &WarlockTriggerFactoryInternal::fear;
        creators["fear pvp"] = &WarlockTriggerFactoryInternal::fear_pvp;
        creators["death coil on enemy player"] = &WarlockTriggerFactoryInternal::death_coil_on_enemy_player;
        creators["death coil"] = &WarlockTriggerFactoryInternal::death_coil;
        creators["shadowfury"] = &WarlockTriggerFactoryInternal::shadowfury;
        creators["other curse"] = &WarlockTriggerFactoryInternal::other_curse;
        creators["drain soul for shard"] = &WarlockTriggerFactoryInternal::drain_soul_for_shard;
        creators["death coil on enemy healer"] = &WarlockTriggerFactoryInternal::death_coil_on_enemy_healer;
        creators["shadowfury on enemy player"] = &WarlockTriggerFactoryInternal::shadowfury_on_enemy_player;
        creators["spell lock on enemy healer"] = &WarlockTriggerFactoryInternal::spell_lock_on_enemy_healer;
        creators["spell lock"] = &WarlockTriggerFactoryInternal::spell_lock;
        creators["devour magic purge"] = &WarlockTriggerFactoryInternal::devour_magic_purge;
        creators["devour magic cleanse"] = &WarlockTriggerFactoryInternal::devour_magic_cleanse;
        creators["shadow ward"] = &WarlockTriggerFactoryInternal::shadow_ward;
        creators["health funnel"] = &WarlockTriggerFactoryInternal::health_funnel;
        creators["backlash"] = &WarlockTriggerFactoryInternal::backlash;
        creators["corruption"] = &WarlockTriggerFactoryInternal::corruption;
        creators["corruption on attacker"] = &WarlockTriggerFactoryInternal::corruption_on_attacker;
        creators["immolate"] = &WarlockTriggerFactoryInternal::immolate;
        creators["immolate on attacker"] = &WarlockTriggerFactoryInternal::immolate_on_attacker;
        creators["unstable affliction"] = &WarlockTriggerFactoryInternal::unstable_affliction;
        creators["unstable affliction on attacker"] = &WarlockTriggerFactoryInternal::unstable_affliction_on_attacker;
        creators["haunt"] = &WarlockTriggerFactoryInternal::haunt;
        creators["decimation"] = &WarlockTriggerFactoryInternal::decimation;
        creators["life tap"] = &WarlockTriggerFactoryInternal::life_tap;
        creators["dark pact"] = &WarlockTriggerFactoryInternal::dark_pact;
        creators["inferno"] = &WarlockTriggerFactoryInternal::inferno;
        creators["life tap glyph buff"] = &WarlockTriggerFactoryInternal::life_tap_glyph_buff;
        creators["molten core"] = &WarlockTriggerFactoryInternal::molten_core;
        creators["metamorphosis"] = &WarlockTriggerFactoryInternal::metamorphosis;
        creators["demonic empowerment"] = &WarlockTriggerFactoryInternal::demonic_empowerment;
        creators["immolation aura active"] = &WarlockTriggerFactoryInternal::immolation_aura_active;
        creators["metamorphosis not active"] = &WarlockTriggerFactoryInternal::metamorphosis_not_active;
        creators["meta melee flee check"] = &WarlockTriggerFactoryInternal::meta_melee_flee_check;
        creators["curse of agony"] = &WarlockTriggerFactoryInternal::curse_of_agony;
        creators["curse of agony on attacker"] = &WarlockTriggerFactoryInternal::curse_of_agony_on_attacker;
        creators["curse of the elements"] = &WarlockTriggerFactoryInternal::curse_of_the_elements;
        creators["curse of doom"] = &WarlockTriggerFactoryInternal::curse_of_doom;
        creators["curse of exhaustion"] = &WarlockTriggerFactoryInternal::curse_of_exhaustion;
        creators["curse of tongues"] = &WarlockTriggerFactoryInternal::curse_of_tongues;
        creators["curse of weakness"] = &WarlockTriggerFactoryInternal::curse_of_weakness;
        creators["wrong pet"] = &WarlockTriggerFactoryInternal::wrong_pet;
        creators["rain of fire channel check"] = &WarlockTriggerFactoryInternal::rain_of_fire_channel_check;
    }

private:
    /// Makes the trigger "shadow trance".
    static Trigger* shadow_trance(PlayerbotAI* botAI) { return new ShadowTranceTrigger(botAI); }
    /// Makes the trigger "demon armor".
    static Trigger* demon_armor(PlayerbotAI* botAI) { return new DemonArmorTrigger(botAI); }
    /// Makes the trigger "soul link".
    static Trigger* soul_link(PlayerbotAI* botAI) { return new SoulLinkTrigger(botAI); }
    /// Makes the trigger "unending breath".
    static Trigger* unending_breath(PlayerbotAI* botAI) { return new UnendingBreathTrigger(botAI); }
    /// Makes the trigger "unending breath on party".
    static Trigger* unending_breath_on_party(PlayerbotAI* botAI) { return new UnendingBreathOnPartyTrigger(botAI); }
    /// Makes the trigger "no soul shard".
    static Trigger* no_soul_shard(PlayerbotAI* botAI) { return new OutOfSoulShardsTrigger(botAI); }
    /// Makes the trigger "too many soul shards".
    static Trigger* too_many_soul_shards(PlayerbotAI* botAI) { return new TooManySoulShardsTrigger(botAI); }
    /// Makes the trigger "no healthstone".
    static Trigger* HasHealthstone(PlayerbotAI* botAI) { return new HasHealthstoneTrigger(botAI); }
    /// Makes the trigger "ritual of souls".
    static Trigger* ritual_of_souls(PlayerbotAI* botAI) { return new GroupRitualTrigger(botAI, "ritual of souls"); }
    /// Makes the trigger "no firestone".
    static Trigger* HasFirestone(PlayerbotAI* botAI) { return new HasFirestoneTrigger(botAI); }
    /// Makes the trigger "no spellstone".
    static Trigger* HasSpellstone(PlayerbotAI* botAI) { return new HasSpellstoneTrigger(botAI); }
    /// Makes the trigger "no soulstone".
    static Trigger* OutOfSoulstone(PlayerbotAI* botAI) { return new OutOfSoulstoneTrigger(botAI); }
    /// Makes the trigger "firestone".
    static Trigger* firestone(PlayerbotAI* botAI) { return new FirestoneTrigger(botAI); }
    /// Makes the trigger "spellstone".
    static Trigger* spellstone(PlayerbotAI* botAI) { return new SpellstoneTrigger(botAI); }
    /// Makes the trigger "soulstone".
    static Trigger* soulstone(PlayerbotAI* botAI) { return new SoulstoneTrigger(botAI); }
    /// Makes the trigger "corruption".
    static Trigger* corruption(PlayerbotAI* botAI) { return new CorruptionTrigger(botAI); }
    /// Makes the trigger "corruption on attacker".
    static Trigger* corruption_on_attacker(PlayerbotAI* botAI) { return new CorruptionOnAttackerTrigger(botAI); }
    /// Makes the trigger "banish".
    static Trigger* banish(PlayerbotAI* botAI) { return new BanishTrigger(botAI); }
    /// Makes the trigger "fear".
    static Trigger* fear(PlayerbotAI* botAI) { return new FearTrigger(botAI); }
    /// Makes the trigger "fear pvp".
    static Trigger* fear_pvp(PlayerbotAI* botAI) { return new FearPvpTrigger(botAI); }
    /// Makes the trigger "death coil".
    static Trigger* death_coil(PlayerbotAI* botAI) { return new DeathCoilInterruptTrigger(botAI); }
    /// Makes the trigger "shadowfury".
    static Trigger* shadowfury(PlayerbotAI* botAI) { return new InterruptSpellTrigger(botAI, "shadowfury"); }
    /// Makes the trigger "other curse".
    static Trigger* other_curse(PlayerbotAI* botAI) { return new OtherCurseTrigger(botAI); }
    /// Makes the trigger "drain soul for shard".
    static Trigger* drain_soul_for_shard(PlayerbotAI* botAI) { return new DrainSoulForShardTrigger(botAI); }
    /// Makes the trigger "death coil on enemy player".
    static Trigger* death_coil_on_enemy_player(PlayerbotAI* botAI)
    {
        return new SnarePlayerTrigger(botAI, "death coil");
    }
    /// Makes the trigger "death coil on enemy healer".
    static Trigger* death_coil_on_enemy_healer(PlayerbotAI* botAI) { return new DeathCoilOnHealerTrigger(botAI); }
    /// Makes the trigger "shadowfury on enemy player".
    static Trigger* shadowfury_on_enemy_player(PlayerbotAI* botAI)
    {
        return new SnarePlayerTrigger(botAI, "shadowfury");
    }
    /// Makes the trigger "spell lock on enemy healer".
    static Trigger* spell_lock_on_enemy_healer(PlayerbotAI* botAI) { return new SpellLockOnHealerTrigger(botAI); }
    /// Makes the trigger "spell lock".
    static Trigger* spell_lock(PlayerbotAI* botAI) { return new SpellLockInterruptSpellTrigger(botAI); }
    /// Makes the trigger "devour magic purge".
    static Trigger* devour_magic_purge(PlayerbotAI* botAI) { return new DevourMagicPurgeTrigger(botAI); }
    /// Makes the trigger "devour magic cleanse".
    static Trigger* devour_magic_cleanse(PlayerbotAI* botAI) { return new DevourMagicCleanseTrigger(botAI); }
    /// Makes the trigger "health funnel".
    static Trigger* health_funnel(PlayerbotAI* botAI) { return new HealthFunnelTrigger(botAI); }
    /// Makes the trigger "shadow ward".
    static Trigger* shadow_ward(PlayerbotAI* botAI) { return new ShadowWardTrigger(botAI); }
    /// Makes the trigger "backlash".
    static Trigger* backlash(PlayerbotAI* botAI) { return new BacklashTrigger(botAI); }
    /// Makes the trigger "immolate".
    static Trigger* immolate(PlayerbotAI* botAI) { return new ImmolateTrigger(botAI); }
    /// Makes the trigger "immolate on attacker".
    static Trigger* immolate_on_attacker(PlayerbotAI* botAI) { return new ImmolateOnAttackerTrigger(botAI); }
    /// Makes the trigger "unstable affliction".
    static Trigger* unstable_affliction(PlayerbotAI* botAI) { return new UnstableAfflictionTrigger(botAI); }
    /// Makes the trigger "unstable affliction on attacker".
    static Trigger* unstable_affliction_on_attacker(PlayerbotAI* botAI)
    {
        return new UnstableAfflictionOnAttackerTrigger(botAI);
    }
    /// Makes the trigger "haunt".
    static Trigger* haunt(PlayerbotAI* botAI) { return new HauntTrigger(botAI); }
    /// Makes the trigger "decimation".
    static Trigger* decimation(PlayerbotAI* botAI) { return new DecimationTrigger(botAI); }
    /// Makes the trigger "life tap".
    static Trigger* life_tap(PlayerbotAI* botAI) { return new LifeTapTrigger(botAI); }
    /// Makes the trigger "dark pact".
    static Trigger* dark_pact(PlayerbotAI* botAI) { return new DarkPactTrigger(botAI); }
    /// Makes the trigger "inferno".
    static Trigger* inferno(PlayerbotAI* botAI) { return new InfernoTrigger(botAI); }
    /// Makes the trigger "life tap glyph buff".
    static Trigger* life_tap_glyph_buff(PlayerbotAI* botAI) { return new LifeTapGlyphBuffTrigger(botAI); }
    /// Makes the trigger "molten core".
    static Trigger* molten_core(PlayerbotAI* botAI) { return new MoltenCoreTrigger(botAI); }
    /// Makes the trigger "metamorphosis".
    static Trigger* metamorphosis(PlayerbotAI* botAI) { return new MetamorphosisTrigger(botAI); }
    /// Makes the trigger "demonic empowerment".
    static Trigger* demonic_empowerment(PlayerbotAI* botAI) { return new DemonicEmpowermentTrigger(botAI); }
    /// Makes the trigger "immolation aura active".
    static Trigger* immolation_aura_active(PlayerbotAI* botAI) { return new ImmolationAuraActiveTrigger(botAI); }
    /// Makes the trigger "metamorphosis not active".
    static Trigger* metamorphosis_not_active(PlayerbotAI* botAI) { return new MetamorphosisNotActiveTrigger(botAI); }
    /// Makes the trigger "meta melee flee check".
    static Trigger* meta_melee_flee_check(PlayerbotAI* botAI)
    {
        return new MetaMeleeEnemyTooCloseForSpellTrigger(botAI);
    }
    /// Makes the trigger "curse of agony".
    static Trigger* curse_of_agony(PlayerbotAI* botAI) { return new CurseOfAgonyTrigger(botAI); }
    /// Makes the trigger "curse of agony on attacker".
    static Trigger* curse_of_agony_on_attacker(PlayerbotAI* botAI) { return new CurseOfAgonyOnAttackerTrigger(botAI); }
    /// Makes the trigger "curse of the elements".
    static Trigger* curse_of_the_elements(PlayerbotAI* botAI) { return new CurseOfTheElementsTrigger(botAI); }
    /// Makes the trigger "curse of doom".
    static Trigger* curse_of_doom(PlayerbotAI* botAI) { return new CurseOfDoomTrigger(botAI); }
    /// Makes the trigger "curse of exhaustion".
    static Trigger* curse_of_exhaustion(PlayerbotAI* botAI) { return new CurseOfExhaustionTrigger(botAI); }
    /// Makes the trigger "curse of tongues".
    static Trigger* curse_of_tongues(PlayerbotAI* botAI) { return new CurseOfTonguesTrigger(botAI); }
    /// Makes the trigger "curse of weakness".
    static Trigger* curse_of_weakness(PlayerbotAI* botAI) { return new CurseOfWeaknessTrigger(botAI); }
    /// Makes the trigger "wrong pet".
    static Trigger* wrong_pet(PlayerbotAI* botAI) { return new WrongPetTrigger(botAI); }
    /// Makes the trigger "rain of fire channel check".
    static Trigger* rain_of_fire_channel_check(PlayerbotAI* botAI) { return new RainOfFireChannelCheckTrigger(botAI); }
};

/// The actions of a warlock, by name.
class WarlockAiObjectContextInternal : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    WarlockAiObjectContextInternal()
    {
        creators["fel armor"] = &WarlockAiObjectContextInternal::fel_armor;
        creators["demon armor"] = &WarlockAiObjectContextInternal::demon_armor;
        creators["demon skin"] = &WarlockAiObjectContextInternal::demon_skin;
        creators["soul link"] = &WarlockAiObjectContextInternal::soul_link;
        creators["unending breath"] = &WarlockAiObjectContextInternal::unending_breath;
        creators["unending breath on party"] = &WarlockAiObjectContextInternal::unending_breath_on_party;
        creators["create soul shard"] = &WarlockAiObjectContextInternal::create_soul_shard;
        creators["destroy soul shard"] = &WarlockAiObjectContextInternal::destroy_soul_shard;
        creators["create healthstone"] = &WarlockAiObjectContextInternal::create_healthstone;
        creators["ritual of souls"] = &WarlockAiObjectContextInternal::ritual_of_souls;
        creators["create firestone"] = &WarlockAiObjectContextInternal::create_firestone;
        creators["create spellstone"] = &WarlockAiObjectContextInternal::create_spellstone;
        creators["create soulstone"] = &WarlockAiObjectContextInternal::create_soulstone;
        creators["firestone"] = &WarlockAiObjectContextInternal::firestone;
        creators["spellstone"] = &WarlockAiObjectContextInternal::spellstone;
        creators["soulstone target"] = &WarlockAiObjectContextInternal::soulstone_target;
        creators["soulstone self"] = &WarlockAiObjectContextInternal::soulstone_self;
        creators["soulstone master"] = &WarlockAiObjectContextInternal::soulstone_master;
        creators["soulstone tank"] = &WarlockAiObjectContextInternal::soulstone_tank;
        creators["soulstone healer"] = &WarlockAiObjectContextInternal::soulstone_healer;
        creators["health funnel"] = &WarlockAiObjectContextInternal::health_funnel;
        creators["summon voidwalker"] = &WarlockAiObjectContextInternal::summon_voidwalker;
        creators["summon felguard"] = &WarlockAiObjectContextInternal::summon_felguard;
        creators["summon felhunter"] = &WarlockAiObjectContextInternal::summon_felhunter;
        creators["summon succubus"] = &WarlockAiObjectContextInternal::summon_succubus;
        creators["summon imp"] = &WarlockAiObjectContextInternal::summon_imp;
        creators["fel domination"] = &WarlockAiObjectContextInternal::fel_domination;
        creators["immolate"] = &WarlockAiObjectContextInternal::immolate;
        creators["immolate on attacker"] = &WarlockAiObjectContextInternal::immolate_on_attacker;
        creators["corruption"] = &WarlockAiObjectContextInternal::corruption;
        creators["corruption on attacker"] = &WarlockAiObjectContextInternal::corruption_on_attacker;
        creators["shadow bolt"] = &WarlockAiObjectContextInternal::shadow_bolt;
        creators["drain soul"] = &WarlockAiObjectContextInternal::drain_soul;
        creators["death coil"] = &WarlockAiObjectContextInternal::death_coil;
        creators["drain life"] = &WarlockAiObjectContextInternal::drain_life;
        creators["sacrifice"] = &WarlockAiObjectContextInternal::sacrifice;
        creators["howl of terror"] = &WarlockAiObjectContextInternal::howl_of_terror;
        creators["banish on cc"] = &WarlockAiObjectContextInternal::banish_on_cc;
        creators["fear on cc"] = &WarlockAiObjectContextInternal::fear_on_cc;
        creators["fear"] = &WarlockAiObjectContextInternal::fear;
        creators["death coil on snare target"] = &WarlockAiObjectContextInternal::death_coil_on_snare_target;
        creators["death coil on enemy healer"] = &WarlockAiObjectContextInternal::death_coil_on_enemy_healer;
        creators["shadowfury on snare target"] = &WarlockAiObjectContextInternal::shadowfury_on_snare_target;
        creators["spell lock on enemy healer"] = &WarlockAiObjectContextInternal::spell_lock_on_enemy_healer;
        creators["spell lock"] = &WarlockAiObjectContextInternal::spell_lock;
        creators["devour magic purge"] = &WarlockAiObjectContextInternal::devour_magic_purge;
        creators["devour magic cleanse"] = &WarlockAiObjectContextInternal::devour_magic_cleanse;
        creators["seed of corruption"] = &WarlockAiObjectContextInternal::seed_of_corruption;
        creators["seed of corruption on attacker"] = &WarlockAiObjectContextInternal::seed_of_corruption_on_attacker;
        creators["rain of fire"] = &WarlockAiObjectContextInternal::rain_of_fire;
        creators["shadowfury"] = &WarlockAiObjectContextInternal::shadowfury;
        creators["life tap"] = &WarlockAiObjectContextInternal::life_tap;
        creators["dark pact"] = &WarlockAiObjectContextInternal::dark_pact;
        creators["inferno"] = &WarlockAiObjectContextInternal::inferno;
        creators["incinerate"] = &WarlockAiObjectContextInternal::incinerate;
        creators["conflagrate"] = &WarlockAiObjectContextInternal::conflagrate;
        creators["unstable affliction"] = &WarlockAiObjectContextInternal::unstable_affliction;
        creators["unstable affliction on attacker"] = &WarlockAiObjectContextInternal::unstable_affliction_on_attacker;
        creators["haunt"] = &WarlockAiObjectContextInternal::haunt;
        creators["demonic empowerment"] = &WarlockAiObjectContextInternal::demonic_empowerment;
        creators["metamorphosis"] = &WarlockAiObjectContextInternal::metamorphosis;
        creators["soul fire"] = &WarlockAiObjectContextInternal::soul_fire;
        creators["demon charge"] = &WarlockAiObjectContextInternal::demon_charge;
        creators["shadowburn"] = &WarlockAiObjectContextInternal::shadowburn;
        creators["shadowflame"] = &WarlockAiObjectContextInternal::shadowflame;
        creators["immolation aura"] = &WarlockAiObjectContextInternal::immolation_aura;
        creators["chaos bolt"] = &WarlockAiObjectContextInternal::chaos_bolt;
        creators["soulshatter"] = &WarlockAiObjectContextInternal::soulshatter;
        creators["searing pain"] = WarlockAiObjectContextInternal::searing_pain;
        creators["shadow ward"] = &WarlockAiObjectContextInternal::shadow_ward;
        creators["curse of agony"] = &WarlockAiObjectContextInternal::curse_of_agony;
        creators["curse of agony on attacker"] = &WarlockAiObjectContextInternal::curse_of_agony_on_attacker;
        creators["curse of the elements"] = &WarlockAiObjectContextInternal::curse_of_the_elements;
        creators["curse of doom"] = &WarlockAiObjectContextInternal::curse_of_doom;
        creators["curse of exhaustion"] = &WarlockAiObjectContextInternal::curse_of_exhaustion;
        creators["curse of tongues"] = &WarlockAiObjectContextInternal::curse_of_tongues;
        creators["curse of weakness"] = &WarlockAiObjectContextInternal::curse_of_weakness;
    }

private:
    /// Makes the action "conflagrate".
    static Action* conflagrate(PlayerbotAI* botAI) { return new CastConflagrateAction(botAI); }
    /// Makes the action "incinerate".
    static Action* incinerate(PlayerbotAI* botAI) { return new CastIncinerateAction(botAI); }
    /// Makes the action "immolate".
    static Action* immolate(PlayerbotAI* botAI) { return new CastImmolateAction(botAI); }
    /// Makes the action "immolate on attacker".
    static Action* immolate_on_attacker(PlayerbotAI* botAI) { return new CastImmolateOnAttackerAction(botAI); }
    /// Makes the action "fel armor".
    static Action* fel_armor(PlayerbotAI* botAI) { return new CastFelArmorAction(botAI); }
    /// Makes the action "demon armor".
    static Action* demon_armor(PlayerbotAI* botAI) { return new CastDemonArmorAction(botAI); }
    /// Makes the action "demon skin".
    static Action* demon_skin(PlayerbotAI* botAI) { return new CastDemonSkinAction(botAI); }
    /// Makes the action "soul link".
    static Action* soul_link(PlayerbotAI* botAI) { return new CastSoulLinkAction(botAI); }
    /// Makes the action "unending breath".
    static Action* unending_breath(PlayerbotAI* botAI) { return new CastUnendingBreathAction(botAI); }
    /// Makes the action "unending breath on party".
    static Action* unending_breath_on_party(PlayerbotAI* botAI) { return new CastUnendingBreathOnPartyAction(botAI); }
    /// Makes the action "create soul shard".
    static Action* create_soul_shard(PlayerbotAI* botAI) { return new CreateSoulShardAction(botAI); }
    /// Makes the action "destroy soul shard".
    static Action* destroy_soul_shard(PlayerbotAI* botAI) { return new DestroySoulShardAction(botAI); }
    /// Makes the action "create healthstone".
    static Action* create_healthstone(PlayerbotAI* botAI) { return new CastCreateHealthstoneAction(botAI); }
    /// Makes the action "ritual of souls".
    static Action* ritual_of_souls(PlayerbotAI* botAI) { return new CastGroupRitualAction(botAI, "ritual of souls"); }
    /// Makes the action "create firestone".
    static Action* create_firestone(PlayerbotAI* botAI) { return new CastCreateFirestoneAction(botAI); }
    /// Makes the action "create spellstone".
    static Action* create_spellstone(PlayerbotAI* botAI) { return new CastCreateSpellstoneAction(botAI); }
    /// Makes the action "create soulstone".
    static Action* create_soulstone(PlayerbotAI* botAI) { return new CastCreateSoulstoneAction(botAI); }
    /// Makes the action "firestone".
    static Action* firestone(PlayerbotAI* botAI) { return new UseWeaponStoneAction(botAI, "firestone"); }
    /// Makes the action "spellstone".
    static Action* spellstone(PlayerbotAI* botAI) { return new UseWeaponStoneAction(botAI, "spellstone"); }
    /// Makes the action "soulstone target".
    static Action* soulstone_target(PlayerbotAI* botAI) { return new UseSoulstoneTargetAction(botAI); }
    /// Makes the action "soulstone self".
    static Action* soulstone_self(PlayerbotAI* botAI) { return new UseSoulstoneSelfAction(botAI); }
    /// Makes the action "soulstone master".
    static Action* soulstone_master(PlayerbotAI* botAI) { return new UseSoulstoneMasterAction(botAI); }
    /// Makes the action "soulstone tank".
    static Action* soulstone_tank(PlayerbotAI* botAI) { return new UseSoulstoneTankAction(botAI); }
    /// Makes the action "soulstone healer".
    static Action* soulstone_healer(PlayerbotAI* botAI) { return new UseSoulstoneHealerAction(botAI); }
    /// Makes the action "health funnel".
    static Action* health_funnel(PlayerbotAI* botAI) { return new CastHealthFunnelAction(botAI); }
    /// Makes the action "summon voidwalker".
    static Action* summon_voidwalker(PlayerbotAI* botAI) { return new CastSummonVoidwalkerAction(botAI); }
    /// Makes the action "summon felguard".
    static Action* summon_felguard(PlayerbotAI* botAI) { return new CastSummonFelguardAction(botAI); }
    /// Makes the action "summon felhunter".
    static Action* summon_felhunter(PlayerbotAI* botAI) { return new CastSummonFelhunterAction(botAI); }
    /// Makes the action "summon imp".
    static Action* summon_imp(PlayerbotAI* botAI) { return new CastSummonImpAction(botAI); }
    /// Makes the action "summon succubus".
    static Action* summon_succubus(PlayerbotAI* botAI) { return new CastSummonSuccubusAction(botAI); }
    /// Makes the action "fel domination".
    static Action* fel_domination(PlayerbotAI* botAI) { return new CastFelDominationAction(botAI); }
    /// Makes the action "corruption".
    static Action* corruption(PlayerbotAI* botAI) { return new CastCorruptionAction(botAI); }
    /// Makes the action "corruption on attacker".
    static Action* corruption_on_attacker(PlayerbotAI* botAI) { return new CastCorruptionOnAttackerAction(botAI); }
    /// Makes the action "shadow bolt".
    static Action* shadow_bolt(PlayerbotAI* botAI) { return new CastShadowBoltAction(botAI); }
    /// Makes the action "drain soul".
    static Action* drain_soul(PlayerbotAI* botAI) { return new CastDrainSoulAction(botAI); }
    /// Makes the action "death coil".
    static Action* death_coil(PlayerbotAI* botAI) { return new CastWarlockDeathCoilAction(botAI); }
    /// Makes the action "drain life".
    static Action* drain_life(PlayerbotAI* botAI) { return new CastDrainLifeAction(botAI); }
    /// Makes the action "sacrifice".
    static Action* sacrifice(PlayerbotAI* botAI) { return new CastSacrificeAction(botAI); }
    /// Makes the action "howl of terror".
    static Action* howl_of_terror(PlayerbotAI* botAI) { return new CastHowlOfTerrorAction(botAI); }
    /// Makes the action "banish on cc".
    static Action* banish_on_cc(PlayerbotAI* botAI) { return new CastBanishOnCcAction(botAI); }
    /// Makes the action "fear on cc".
    static Action* fear_on_cc(PlayerbotAI* botAI) { return new CastFearOnCcAction(botAI); }
    /// Makes the action "fear".
    static Action* fear(PlayerbotAI* botAI) { return new CastFearAction(botAI); }
    /// Makes the action "death coil on snare target".
    static Action* death_coil_on_snare_target(PlayerbotAI* botAI) { return new CastDeathCoilSnareAction(botAI); }
    /// Makes the action "death coil on enemy healer".
    static Action* death_coil_on_enemy_healer(PlayerbotAI* botAI) { return new CastDeathCoilOnHealerAction(botAI); }
    /// Makes the action "shadowfury on snare target".
    static Action* shadowfury_on_snare_target(PlayerbotAI* botAI) { return new CastShadowfurySnareAction(botAI); }
    /// Makes the action "spell lock on enemy healer".
    static Action* spell_lock_on_enemy_healer(PlayerbotAI* botAI) { return new CastSpellLockOnHealerAction(botAI); }
    /// Makes the action "spell lock".
    static Action* spell_lock(PlayerbotAI* botAI) { return new CastSpellLockAction(botAI); }
    /// Makes the action "devour magic purge".
    static Action* devour_magic_purge(PlayerbotAI* botAI) { return new CastDevourMagicPurgeAction(botAI); }
    /// Makes the action "devour magic cleanse".
    static Action* devour_magic_cleanse(PlayerbotAI* botAI) { return new CastDevourMagicCleanseAction(botAI); }
    /// Makes the action "seed of corruption".
    static Action* seed_of_corruption(PlayerbotAI* botAI) { return new CastSeedOfCorruptionAction(botAI); }
    /// Makes the action "seed of corruption on attacker".
    static Action* seed_of_corruption_on_attacker(PlayerbotAI* botAI)
    {
        return new CastSeedOfCorruptionOnAttackerAction(botAI);
    }
    /// Makes the action "rain of fire".
    static Action* rain_of_fire(PlayerbotAI* botAI) { return new CastRainOfFireAction(botAI); }
    /// Makes the action "shadowfury".
    static Action* shadowfury(PlayerbotAI* botAI) { return new CastShadowfuryAction(botAI); }
    /// Makes the action "life tap".
    static Action* life_tap(PlayerbotAI* botAI) { return new CastLifeTapAction(botAI); }
    /// Makes the action "dark pact".
    static Action* dark_pact(PlayerbotAI* botAI) { return new CastDarkPactAction(botAI); }
    /// Makes the action "inferno".
    static Action* inferno(PlayerbotAI* botAI) { return new CastInfernoAction(botAI); }
    /// Makes the action "unstable affliction".
    static Action* unstable_affliction(PlayerbotAI* botAI) { return new CastUnstableAfflictionAction(botAI); }
    /// Makes the action "unstable affliction on attacker".
    static Action* unstable_affliction_on_attacker(PlayerbotAI* botAI)
    {
        return new CastUnstableAfflictionOnAttackerAction(botAI);
    }
    /// Makes the action "haunt".
    static Action* haunt(PlayerbotAI* botAI) { return new CastHauntAction(botAI); }
    /// Makes the action "demonic empowerment".
    static Action* demonic_empowerment(PlayerbotAI* botAI) { return new CastDemonicEmpowermentAction(botAI); }
    /// Makes the action "metamorphosis".
    static Action* metamorphosis(PlayerbotAI* botAI) { return new CastMetamorphosisAction(botAI); }
    /// Makes the action "soul fire".
    static Action* soul_fire(PlayerbotAI* botAI) { return new CastSoulFireAction(botAI); }
    /// Makes the action "demon charge".
    static Action* demon_charge(PlayerbotAI* botAI) { return new DemonChargeAction(botAI); }
    /// Makes the action "shadowburn".
    static Action* shadowburn(PlayerbotAI* botAI) { return new CastShadowburnAction(botAI); }
    /// Makes the action "shadowflame".
    static Action* shadowflame(PlayerbotAI* botAI) { return new CastShadowflameAction(botAI); }
    /// Makes the action "immolation aura".
    static Action* immolation_aura(PlayerbotAI* botAI) { return new CastImmolationAuraAction(botAI); }
    /// Makes the action "chaos bolt".
    static Action* chaos_bolt(PlayerbotAI* botAI) { return new CastChaosBoltAction(botAI); }
    /// Makes the action "soulshatter".
    static Action* soulshatter(PlayerbotAI* botAI) { return new CastSoulshatterAction(botAI); }
    /// Makes the action "searing pain".
    static Action* searing_pain(PlayerbotAI* botAI) { return new CastSearingPainAction(botAI); }
    /// Makes the action "shadow ward".
    static Action* shadow_ward(PlayerbotAI* botAI) { return new CastShadowWardAction(botAI); }
    /// Makes the action "curse of agony".
    static Action* curse_of_agony(PlayerbotAI* botAI) { return new CastCurseOfAgonyAction(botAI); }
    /// Makes the action "curse of agony on attacker".
    static Action* curse_of_agony_on_attacker(PlayerbotAI* botAI)
    {
        return new CastCurseOfAgonyOnAttackerAction(botAI);
    }
    /// Makes the action "curse of the elements".
    static Action* curse_of_the_elements(PlayerbotAI* botAI) { return new CastCurseOfTheElementsAction(botAI); }
    /// Makes the action "curse of doom".
    static Action* curse_of_doom(PlayerbotAI* botAI) { return new CastCurseOfDoomAction(botAI); }
    /// Makes the action "curse of exhaustion".
    static Action* curse_of_exhaustion(PlayerbotAI* botAI) { return new CastCurseOfExhaustionAction(botAI); }
    /// Makes the action "curse of tongues".
    static Action* curse_of_tongues(PlayerbotAI* botAI) { return new CastCurseOfTonguesAction(botAI); }
    /// Makes the action "curse of weakness".
    static Action* curse_of_weakness(PlayerbotAI* botAI) { return new CastCurseOfWeaknessAction(botAI); }
};

SharedNamedObjectContextList<Strategy> WarlockAiObjectContext::sharedStrategyContexts;
SharedNamedObjectContextList<Action> WarlockAiObjectContext::sharedActionContexts;
SharedNamedObjectContextList<Trigger> WarlockAiObjectContext::sharedTriggerContexts;
SharedNamedObjectContextList<UntypedValue> WarlockAiObjectContext::sharedValueContexts;

WarlockAiObjectContext::WarlockAiObjectContext(PlayerbotAI* botAI)
    : AiObjectContext(botAI, sharedStrategyContexts, sharedActionContexts, sharedTriggerContexts, sharedValueContexts)
{
}

void WarlockAiObjectContext::BuildSharedContexts()
{
    BuildSharedStrategyContexts(sharedStrategyContexts);
    BuildSharedActionContexts(sharedActionContexts);
    BuildSharedTriggerContexts(sharedTriggerContexts);
    BuildSharedValueContexts(sharedValueContexts);
}

void WarlockAiObjectContext::BuildSharedStrategyContexts(SharedNamedObjectContextList<Strategy>& strategyContexts)
{
    AiObjectContext::BuildSharedStrategyContexts(strategyContexts);
    strategyContexts.Add(new WarlockStrategyFactoryInternal());
    strategyContexts.Add(new WarlockCombatStrategyFactoryInternal());
    strategyContexts.Add(new WarlockPetStrategyFactoryInternal());
    strategyContexts.Add(new WarlockSoulstoneStrategyFactoryInternal());
    strategyContexts.Add(new WarlockCurseStrategyFactoryInternal());
    strategyContexts.Add(new WarlockWeaponStoneStrategyFactoryInternal());
}

void WarlockAiObjectContext::BuildSharedActionContexts(SharedNamedObjectContextList<Action>& actionContexts)
{
    AiObjectContext::BuildSharedActionContexts(actionContexts);
    actionContexts.Add(new WarlockAiObjectContextInternal());
}

void WarlockAiObjectContext::BuildSharedTriggerContexts(SharedNamedObjectContextList<Trigger>& triggerContexts)
{
    AiObjectContext::BuildSharedTriggerContexts(triggerContexts);
    triggerContexts.Add(new WarlockTriggerFactoryInternal());
}

void WarlockAiObjectContext::BuildSharedValueContexts(SharedNamedObjectContextList<UntypedValue>& valueContexts)
{
    AiObjectContext::BuildSharedValueContexts(valueContexts);
}
