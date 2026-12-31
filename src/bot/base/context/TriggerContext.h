/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TRIGGERCONTEXT_H
#define PLAYERBOTS_TRIGGERCONTEXT_H

#include "BotStateTriggers.h"
#include "CureTriggers.h"
#include "FishingTriggers.h"
#include "GenericTriggers.h"
#include "GroupRitualTriggers.h"
#include "GuildTriggers.h"
#include "HealthTriggers.h"
#include "LfgTriggers.h"
#include "LootTriggers.h"
#include "NamedObjectContext.h"
#include "NewRpgStrategy.h"
#include "NewRpgTriggers.h"
#include "PullTriggers.h"
#include "PvpTriggers.h"
#include "RangeTriggers.h"
#include "JumpTriggers.h"
#include "RtiTriggers.h"
#include "StuckTriggers.h"
#include "WaitForAttackTriggers.h"

class PlayerbotAI;

/// The names of all triggers that every class has.
class TriggerContext : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    TriggerContext()
    {
        creators["return"] = &TriggerContext::_return;
        creators["sit"] = &TriggerContext::sit;
        creators["return to stay position"] = &TriggerContext::return_to_stay_position;
        creators["collision"] = &TriggerContext::collision;
        creators["can join group ritual"] = &TriggerContext::can_join_group_ritual;
        creators["can use group ritual"] = &TriggerContext::can_use_group_ritual;
        creators["in group ritual"] = &TriggerContext::in_group_ritual;

        creators["timer"] = &TriggerContext::Timer;
        creators["gather timer"] = &TriggerContext::gather_timer;
        creators["timer bg"] = &TriggerContext::TimerBG;
        creators["random"] = &TriggerContext::Random;
        creators["seldom"] = &TriggerContext::seldom;
        creators["often"] = &TriggerContext::often;
        creators["spell for chosen member"] = &TriggerContext::spell_for_chosen_member;
        creators["very often"] = &TriggerContext::very_often;

        creators["force rebuff pending"] = &TriggerContext::force_rebuff_pending;

        creators["target critical health"] = &TriggerContext::TargetCriticalHealth;

        creators["critical health"] = &TriggerContext::CriticalHealth;
        creators["low health"] = &TriggerContext::LowHealth;
        creators["low health without healer"] = &TriggerContext::LowHealthWithoutHealer;
        creators["arcane torrent"] = &TriggerContext::arcane_torrent;
        creators["war stomp"] = &TriggerContext::war_stomp;
        creators["medium health"] = &TriggerContext::MediumHealth;
        creators["almost full health"] = &TriggerContext::AlmostFullHealth;

        creators["low mana"] = &TriggerContext::LowMana;
        creators["medium mana"] = &TriggerContext::MediumMana;
        creators["low energy"] = &TriggerContext::LowEnergy;
        creators["high mana"] = &TriggerContext::HighMana;
        creators["enough mana"] = &TriggerContext::EnoughMana;
        creators["panic"] = &TriggerContext::panic;
        creators["outnumbered"] = &TriggerContext::outnumbered;

        creators["party member critical health"] = &TriggerContext::PartyMemberCriticalHealth;
        creators["party member low health"] = &TriggerContext::PartyMemberLowHealth;
        creators["party member medium health"] = &TriggerContext::PartyMemberMediumHealth;
        creators["party member almost full health"] = &TriggerContext::PartyMemberAlmostFullHealth;
        creators["healer low mana"] = &TriggerContext::HealerLowMana;

        creators["generic boost"] = &TriggerContext::generic_boost;
        creators["loss of control"] = &TriggerContext::loss_of_control;
        creators["grenade interrupt"] = &TriggerContext::grenade_interrupt;
        creators["long loss of control"] = &TriggerContext::long_loss_of_control;
        creators["fear charm sleep"] = &TriggerContext::fear_charm_sleep;
        creators["cannibalize"] = &TriggerContext::cannibalize;
        creators["fear sleep sap"] = &TriggerContext::fear_sleep_sap;
        creators["poison disease bleed"] = &TriggerContext::poison_disease_bleed;
        creators["movement impaired"] = &TriggerContext::movement_impaired;

        creators["protect party member"] = &TriggerContext::protect_party_member;

        creators["light rage available"] = &TriggerContext::LightRageAvailable;
        creators["medium rage available"] = &TriggerContext::MediumRageAvailable;
        creators["high rage available"] = &TriggerContext::HighRageAvailable;

        creators["medium energy available"] = &TriggerContext::MediumEnergyAvailable;
        creators["high energy available"] = &TriggerContext::HighEnergyAvailable;
        creators["almost full energy available"] = &TriggerContext::AlmostFullEnergyAvailable;

        creators["loot available"] = &TriggerContext::LootAvailable;
        creators["no attackers"] = &TriggerContext::NoAttackers;
        creators["no target"] = &TriggerContext::NoTarget;
        creators["not dps target active"] = &TriggerContext::not_dps_target_active;
        creators["not dps aoe target active"] = &TriggerContext::not_dps_aoe_target_active;
        creators["enemy player near"] = &TriggerContext::enemy_player_near;

        creators["tank assist"] = &TriggerContext::TankAssist;
        creators["lose aggro"] = &TriggerContext::LoseAggro;
        creators["has aggro"] = &TriggerContext::HasAggro;

        creators["light aoe"] = &TriggerContext::LightAoe;
        creators["medium aoe"] = &TriggerContext::MediumAoe;
        creators["melee medium aoe"] = &TriggerContext::melee_medium_aoe;
        creators["high aoe"] = &TriggerContext::HighAoe;

        creators["healer should attack"] = &TriggerContext::healer_should_attack;
        creators["medium aoe and healer should attack"] = &TriggerContext::medium_aoe_and_healer_should_attack;

        creators["area debuff during cast"] = &TriggerContext::area_debuff_during_cast;
        creators["critical health during cast"] = &TriggerContext::critical_health_during_cast;

        creators["combat start"] = &TriggerContext::combat_start;

        creators["enemy out of melee"] = &TriggerContext::EnemyOutOfMelee;
        creators["enemy out of spell"] = &TriggerContext::EnemyOutOfSpell;
        creators["enemy too close for spell"] = &TriggerContext::enemy_too_close_for_spell;
        creators["enemy too close for auto shot"] = &TriggerContext::enemy_too_close_for_auto_shot;
        creators["enemy is close"] = &TriggerContext::enemy_is_close;
        creators["enemy within melee"] = &TriggerContext::enemy_within_melee;
        creators["enemy fifteen yards"] = &TriggerContext::enemy_fifteen_yards;
        creators["enemy player five yards"] = &TriggerContext::enemy_player_five_yards;
        creators["enemy player ten yards"] = &TriggerContext::enemy_player_ten_yards;
        creators["enemy player attacks from close"] = &TriggerContext::enemy_player_attacks_from_close;
        creators["party member to heal out of spell range"] = &TriggerContext::party_member_to_heal_out_of_spell_range;

        creators["combo points 5 available"] = &TriggerContext::ComboPoints5Available;
        creators["combo points 4 available"] = &TriggerContext::ComboPoints4Available;
        creators["target with combo points almost dead"] = &TriggerContext::target_with_combo_points_almost_dead;
        creators["combo points not full"] = &TriggerContext::ComboPointsNotFull;
        creators["combo points not full and high energy"] = &TriggerContext::ComboPointsNotFullAndHighEnergy;

        creators["being attacked"] = &TriggerContext::BeingAttacked;
        creators["medium threat"] = &TriggerContext::MediumThreat;
        creators["low tank threat"] = &TriggerContext::low_tank_threat;

        creators["dead"] = &TriggerContext::Dead;
        creators["should spirit healer"] = &TriggerContext::should_spirit_healer;
        creators["corpse near"] = &TriggerContext::corpse_near;
        creators["party member dead"] = &TriggerContext::PartyMemberDead;
        creators["combat party member dead"] = &TriggerContext::CombatPartyMemberDead;
        creators["no pet"] = &TriggerContext::no_pet;
        creators["has pet"] = &TriggerContext::has_pet;
        creators["pet attack"] = &TriggerContext::pet_attack;

        creators["no possible targets"] = &TriggerContext::no_possible_targets;
        creators["possible adds"] = &TriggerContext::possible_adds;
        creators["pull start"] = &TriggerContext::pull_start;
        creators["pull end"] = &TriggerContext::pull_end;
        creators["return to pull position"] = &TriggerContext::return_to_pull_position;

        creators["no drink"] = &TriggerContext::no_drink;
        creators["no food"] = &TriggerContext::no_food;
        creators["weapon without ammo"] = &TriggerContext::weapon_without_ammo;

        creators["behind target"] = &TriggerContext::behind_target;
        creators["not behind target"] = &TriggerContext::not_behind_target;
        creators["not facing target"] = &TriggerContext::not_facing_target;
        creators["wander far"] = &TriggerContext::wander_far;
        creators["wander medium"] = &TriggerContext::wander_medium;
        creators["wander near"] = &TriggerContext::wander_near;
        creators["far from loot target"] = &TriggerContext::far_from_loot_target;
        creators["can loot"] = &TriggerContext::can_loot;
        creators["target changed"] = &TriggerContext::target_changed;

        creators["critical aoe heal"] = &TriggerContext::critical_aoe_heal;
        creators["medium aoe heal"] = &TriggerContext::medium_aoe_heal;

        creators["group heal setting"] = &TriggerContext::group_heal_occasion;
        creators["medium group heal setting"] = &TriggerContext::medium_group_heal_occasion;
        creators["invalid target"] = &TriggerContext::invalid_target;
        creators["lfg proposal active"] = &TriggerContext::lfg_proposal_active;

        creators["unknown dungeon"] = &TriggerContext::unknown_dungeon;

        creators["random bot update"] = &TriggerContext::random_bot_update_trigger;
        creators["new player nearby"] = &TriggerContext::new_player_nearby;
        creators["no rti target"] = &TriggerContext::no_rti;

        creators["give food"] = &TriggerContext::give_food;
        creators["give water"] = &TriggerContext::give_water;

        creators["bg waiting"] = &TriggerContext::bg_waiting;
        creators["bg active"] = &TriggerContext::bg_active;
        creators["bg invite active"] = &TriggerContext::bg_invite_active;
        creators["fast form without flag"] = &TriggerContext::fast_form_without_flag;
        creators["player has flag"] = &TriggerContext::player_has_flag;
        creators["enemy flagcarrier near"] = &TriggerContext::enemy_flagcarrier_near;
        creators["wsg flag state changed"] = &TriggerContext::wsg_flag_state_changed;
        creators["wsg support threat"] = &TriggerContext::wsg_support_threat;
        creators["wsg escort separated"] = &TriggerContext::wsg_escort_separated;

        creators["mounted"] = &TriggerContext::mounted;

        creators["in vehicle"] = &TriggerContext::in_vehicle;

        creators["need world buff"] = &TriggerContext::need_world_buff;
        creators["falling far"] = &TriggerContext::falling_far;
        creators["move stuck"] = &TriggerContext::move_stuck;
        creators["move long stuck"] = &TriggerContext::move_long_stuck;
        creators["combat stuck"] = &TriggerContext::combat_stuck;
        creators["leader is afk"] = &TriggerContext::leader_is_afk;
        creators["combat standoff"] = &TriggerContext::combat_standoff;
        creators["movement loop stuck"] = &TriggerContext::movement_loop_stuck;
        creators["combat long stuck"] = &TriggerContext::combat_long_stuck;

        creators["petition signed"] = &TriggerContext::petition_signed;
        creators["buy tabard"] = &TriggerContext::buy_tabard;
        creators["leave large guild"] = &TriggerContext::leave_large_guild;

        creators["random jump"] = &TriggerContext::random_jump;
        creators["go grind status"] = &TriggerContext::go_grind_status;
        creators["go inn or village status"] = &TriggerContext::go_inn_or_village_status;
        creators["go city status"] = &TriggerContext::go_city_status;
        creators["can craft"] = &TriggerContext::can_craft;
        creators["fights for its work"] = &TriggerContext::fights_for_its_work;
        creators["go fish status"] = &TriggerContext::go_fish_status;
        creators["go explore status"] = &TriggerContext::go_explore_status;
        creators["guild meeting status"] = &TriggerContext::guild_meeting_status;
        creators["guild order status"] = &TriggerContext::guild_order_status;
        creators["do grind near status"] = &TriggerContext::do_grind_near_status;
        creators["do wander npc status"] = &TriggerContext::do_wander_npc_status;
        creators["do quest status"] = &TriggerContext::do_quest_status;
        creators["go travel flight status"] = &TriggerContext::go_travel_flight_status;
        creators["go outdoor pvp status"] = &TriggerContext::go_outdoor_pvp_status;
        creators["do gather status"] = &TriggerContext::do_gather_status;
        creators["can self resurrect"] = &TriggerContext::can_self_resurrect;
        creators["resurrect request pending"] = &TriggerContext::resurrect_request_pending;
        creators["can join fishing"] = &TriggerContext::can_join_fishing;
        creators["can fish"] = &TriggerContext::can_fish;
        creators["can open fishing bobber"] = &TriggerContext::can_open_fishing_bobber;
        creators["done fishing"] = &TriggerContext::done_fishing;
        creators["new pet"] = &TriggerContext::new_pet;
        creators["wait for attack safe distance"] = &TriggerContext::wait_for_attack_safe_distance;
    }

private:
    /// Makes the trigger "give food".
    static Trigger* give_food(PlayerbotAI* botAI) { return new GiveFoodTrigger(botAI); }
    /// Makes the trigger "give water".
    static Trigger* give_water(PlayerbotAI* botAI) { return new GiveWaterTrigger(botAI); }
    /// Makes the trigger "no rti target".
    static Trigger* no_rti(PlayerbotAI* botAI) { return new NoRtiTrigger(botAI); }
    /// Makes the trigger "return".
    static Trigger* _return(PlayerbotAI* botAI) { return new ReturnTrigger(botAI); }
    /// Makes the trigger "return to stay position".
    static Trigger* return_to_stay_position(PlayerbotAI* botAI) { return new ReturnToStayPositionTrigger(botAI); }
    /// Makes the trigger "sit".
    static Trigger* sit(PlayerbotAI* botAI) { return new SitTrigger(botAI); }
    /// Makes the trigger "collision".
    static Trigger* collision(PlayerbotAI* botAI) { return new CollisionTrigger(botAI); }
    /// Makes the trigger "can join group ritual".
    static Trigger* can_join_group_ritual(PlayerbotAI* botAI) { return new CanJoinGroupRitualTrigger(botAI); }
    /// Makes the trigger "can use group ritual".
    static Trigger* can_use_group_ritual(PlayerbotAI* botAI) { return new CanUseGroupRitualTrigger(botAI); }
    /// Makes the trigger "in group ritual".
    static Trigger* in_group_ritual(PlayerbotAI* botAI) { return new InGroupRitualTrigger(botAI); }
    /// Makes the trigger "lfg proposal active".
    static Trigger* lfg_proposal_active(PlayerbotAI* botAI) { return new LfgProposalActiveTrigger(botAI); }
    /// Makes the trigger "unknown dungeon".
    static Trigger* unknown_dungeon(PlayerbotAI* botAI) { return new UnknownDungeonTrigger(botAI); }
    /// Makes the trigger "invalid target".
    static Trigger* invalid_target(PlayerbotAI* botAI) { return new InvalidTargetTrigger(botAI); }
    /// Makes the trigger "critical aoe heal".
    static Trigger* critical_aoe_heal(PlayerbotAI* botAI)
    {
        return new AoeHealTrigger(botAI, "critical aoe heal", "critical", 2);
    }
    /// Makes the trigger "medium aoe heal".
    static Trigger* medium_aoe_heal(PlayerbotAI* botAI) { return new MediumAoeHealTrigger(botAI); }
    /// Makes the trigger "group heal setting".
    static Trigger* group_heal_occasion(PlayerbotAI* botAI)
    {
        return new AoeInGroupTrigger(botAI, "group heal setting", "almost full");
    }
    /// Makes the trigger "medium group heal setting".
    static Trigger* medium_group_heal_occasion(PlayerbotAI* botAI)
    {
        return new AoeInGroupTrigger(botAI, "medium group heal setting", "medium");
    }
    /// Makes the trigger "target changed".
    static Trigger* target_changed(PlayerbotAI* botAI) { return new TargetChangedTrigger(botAI); }
    /// Makes the trigger "no possible targets".
    static Trigger* no_possible_targets(PlayerbotAI* botAI) { return new NoPossibleTargetsTrigger(botAI); }
    /// Makes the trigger "possible adds".
    static Trigger* possible_adds(PlayerbotAI* botAI) { return new PossibleAddsTrigger(botAI); }
    /// Makes the trigger "pull start".
    static Trigger* pull_start(PlayerbotAI* botAI) { return new PullStartTrigger(botAI); }
    /// Makes the trigger "pull end".
    static Trigger* pull_end(PlayerbotAI* botAI) { return new PullEndTrigger(botAI); }
    /// Makes the trigger "return to pull position".
    static Trigger* return_to_pull_position(PlayerbotAI* botAI) { return new ReturnToPullPositionTrigger(botAI); }
    /// Makes the trigger "can loot".
    static Trigger* can_loot(PlayerbotAI* botAI) { return new CanLootTrigger(botAI); }
    /// Makes the trigger "far from loot target".
    static Trigger* far_from_loot_target(PlayerbotAI* botAI) { return new FarFromCurrentLootTrigger(botAI); }
    /// Makes the trigger "wander far".
    static Trigger* wander_far(PlayerbotAI* botAI) { return new WanderFarTrigger(botAI); }
    /// Makes the trigger "wander medium".
    static Trigger* wander_medium(PlayerbotAI* botAI) { return new WanderMediumTrigger(botAI); }
    /// Makes the trigger "wander near".
    static Trigger* wander_near(PlayerbotAI* botAI) { return new WanderNearTrigger(botAI); }
    /// Makes the trigger "behind target".
    static Trigger* behind_target(PlayerbotAI* botAI) { return new IsBehindTargetTrigger(botAI); }
    /// Makes the trigger "not behind target".
    static Trigger* not_behind_target(PlayerbotAI* botAI) { return new IsNotBehindTargetTrigger(botAI); }
    /// Makes the trigger "not facing target".
    static Trigger* not_facing_target(PlayerbotAI* botAI) { return new IsNotFacingTargetTrigger(botAI); }
    /// Makes the trigger "no drink".
    static Trigger* no_drink(PlayerbotAI* botAI) { return new NoDrinkTrigger(botAI); }
    /// Makes the trigger "no food".
    static Trigger* no_food(PlayerbotAI* botAI) { return new NoFoodTrigger(botAI); }
    /// Makes the trigger "weapon without ammo".
    static Trigger* weapon_without_ammo(PlayerbotAI* botAI) { return new WeaponWithoutAmmoTrigger(botAI); }
    /// Makes the trigger "light aoe".
    static Trigger* LightAoe(PlayerbotAI* botAI) { return new LightAoeTrigger(botAI); }
    /// Makes the trigger "medium aoe".
    static Trigger* MediumAoe(PlayerbotAI* botAI) { return new MediumAoeTrigger(botAI); }
    /// Makes the trigger "melee medium aoe".
    static Trigger* melee_medium_aoe(PlayerbotAI* botAI) { return new MeleeMediumAoeTrigger(botAI); }
    /// Makes the trigger "high aoe".
    static Trigger* HighAoe(PlayerbotAI* botAI) { return new HighAoeTrigger(botAI); }
    /// Makes the trigger "healer should attack".
    static Trigger* healer_should_attack(PlayerbotAI* botAI) { return new HealerShouldAttackTrigger(botAI); }
    /// Makes the trigger "medium aoe and healer should attack".
    static Trigger* medium_aoe_and_healer_should_attack(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "medium aoe", "healer should attack");
    }
    /// Makes the trigger "area debuff during cast".
    static Trigger* area_debuff_during_cast(PlayerbotAI* botAI) { return new AreaDebuffDuringCastTrigger(botAI); }
    /// Makes the trigger "critical health during cast".
    static Trigger* critical_health_during_cast(PlayerbotAI* botAI)
    {
        return new CriticalHealthDuringCastTrigger(botAI);
    }
    /// Makes the trigger "combat start".
    static Trigger* combat_start(PlayerbotAI* botAI) { return new CombatStartTrigger(botAI); }
    /// Makes the trigger "lose aggro".
    static Trigger* LoseAggro(PlayerbotAI* botAI) { return new LoseAggroTrigger(botAI); }
    /// Makes the trigger "has aggro".
    static Trigger* HasAggro(PlayerbotAI* botAI) { return new HasAggroTrigger(botAI); }
    /// Makes the trigger "low health".
    static Trigger* LowHealth(PlayerbotAI* botAI) { return new LowHealthTrigger(botAI); }
    /// Makes the trigger "low health without healer".
    static Trigger* LowHealthWithoutHealer(PlayerbotAI* botAI) { return new LowHealthWithoutHealerTrigger(botAI); }
    /// Makes the trigger "arcane torrent".
    static Trigger* arcane_torrent(PlayerbotAI* botAI)
    {
        return new NearInterruptSpellTrigger(botAI, "arcane torrent");
    }
    /// Makes the trigger "war stomp".
    static Trigger* war_stomp(PlayerbotAI* botAI) { return new NearInterruptSpellTrigger(botAI, "war stomp"); }
    /// Makes the trigger "medium health".
    static Trigger* MediumHealth(PlayerbotAI* botAI) { return new MediumHealthTrigger(botAI); }
    /// Makes the trigger "almost full health".
    static Trigger* AlmostFullHealth(PlayerbotAI* botAI) { return new AlmostFullHealthTrigger(botAI); }
    /// Makes the trigger "critical health".
    static Trigger* CriticalHealth(PlayerbotAI* botAI) { return new CriticalHealthTrigger(botAI); }
    /// Makes the trigger "target critical health".
    static Trigger* TargetCriticalHealth(PlayerbotAI* botAI) { return new TargetCriticalHealthTrigger(botAI); }
    /// Makes the trigger "low mana".
    static Trigger* LowMana(PlayerbotAI* botAI) { return new LowManaTrigger(botAI); }
    /// Makes the trigger "panic".
    static Trigger* panic(PlayerbotAI* botAI) { return new PanicTrigger(botAI); }
    /// Makes the trigger "outnumbered".
    static Trigger* outnumbered(PlayerbotAI* botAI) { return new OutnumberedTrigger(botAI); }
    /// Makes the trigger "medium mana".
    static Trigger* MediumMana(PlayerbotAI* botAI) { return new MediumManaTrigger(botAI); }
    /// Makes the trigger "low energy".
    static Trigger* LowEnergy(PlayerbotAI* botAI) { return new LowEnergyTrigger(botAI); }
    /// Makes the trigger "high mana".
    static Trigger* HighMana(PlayerbotAI* botAI) { return new HighManaTrigger(botAI); }
    /// Makes the trigger "enough mana".
    static Trigger* EnoughMana(PlayerbotAI* botAI) { return new EnoughManaTrigger(botAI); }
    /// Makes the trigger "light rage available".
    static Trigger* LightRageAvailable(PlayerbotAI* botAI) { return new LightRageAvailableTrigger(botAI); }
    /// Makes the trigger "medium rage available".
    static Trigger* MediumRageAvailable(PlayerbotAI* botAI) { return new MediumRageAvailableTrigger(botAI); }
    /// Makes the trigger "high rage available".
    static Trigger* HighRageAvailable(PlayerbotAI* botAI) { return new HighRageAvailableTrigger(botAI); }
    /// Makes the trigger "medium energy available".
    static Trigger* MediumEnergyAvailable(PlayerbotAI* botAI) { return new MediumEnergyAvailableTrigger(botAI); }
    /// Makes the trigger "high energy available".
    static Trigger* HighEnergyAvailable(PlayerbotAI* botAI) { return new HighEnergyAvailableTrigger(botAI); }
    /// Makes the trigger "almost full energy available".
    static Trigger* AlmostFullEnergyAvailable(PlayerbotAI* botAI) { return new EnergyAvailable(botAI, 90); }
    /// Makes the trigger "loot available".
    static Trigger* LootAvailable(PlayerbotAI* botAI) { return new LootAvailableTrigger(botAI); }
    /// Makes the trigger "no attackers".
    static Trigger* NoAttackers(PlayerbotAI* botAI) { return new NoAttackersTrigger(botAI); }
    /// Makes the trigger "tank assist".
    static Trigger* TankAssist(PlayerbotAI* botAI) { return new TankAssistTrigger(botAI); }
    /// Makes the trigger "timer".
    static Trigger* Timer(PlayerbotAI* botAI) { return new TimerTrigger(botAI); }
    /// Makes the trigger "gather timer".
    static Trigger* gather_timer(PlayerbotAI* botAI) { return new GatherTimerTrigger(botAI); }
    /// Makes the trigger "timer bg".
    static Trigger* TimerBG(PlayerbotAI* botAI) { return new TimerBGTrigger(botAI); }
    /// Makes the trigger "force rebuff pending".
    static Trigger* force_rebuff_pending(PlayerbotAI* botAI) { return new ForceRebuffPendingTrigger(botAI); }
    /// Makes the trigger "no target".
    static Trigger* NoTarget(PlayerbotAI* botAI) { return new NoTargetTrigger(botAI); }
    /// Makes the trigger "not dps target active".
    static Trigger* not_dps_target_active(PlayerbotAI* botAI) { return new NotDpsTargetActiveTrigger(botAI); }
    /// Makes the trigger "not dps aoe target active".
    static Trigger* not_dps_aoe_target_active(PlayerbotAI* botAI) { return new NotDpsAoeTargetActiveTrigger(botAI); }
    /// Makes the trigger "enemy player near".
    static Trigger* enemy_player_near(PlayerbotAI* botAI) { return new EnemyPlayerNear(botAI); }
    /// Makes the trigger "wsg support threat".
    static Trigger* wsg_support_threat(PlayerbotAI* botAI) { return new WsgSupportThreat(botAI); }
    /// Makes the trigger "wsg escort separated".
    static Trigger* wsg_escort_separated(PlayerbotAI* botAI) { return new WsgEscortSeparated(botAI); }
    /// Makes the trigger "random".
    static Trigger* Random(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "random", 20); }
    /// Makes the trigger "seldom".
    static Trigger* seldom(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "seldom", 300); }
    /// Makes the trigger "spell for chosen member".
    static Trigger* spell_for_chosen_member(PlayerbotAI* botAI) { return new SpellForChosenMemberTrigger(botAI); }
    /// Makes the trigger "often".
    static Trigger* often(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "often", 5); }
    /// Makes the trigger "very often".
    static Trigger* very_often(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "often", 3); }
    /// Makes the trigger "enemy out of melee".
    static Trigger* EnemyOutOfMelee(PlayerbotAI* botAI) { return new EnemyOutOfMeleeTrigger(botAI); }
    /// Makes the trigger "enemy out of spell".
    static Trigger* EnemyOutOfSpell(PlayerbotAI* botAI) { return new EnemyOutOfSpellRangeTrigger(botAI); }
    /// Makes the trigger "enemy too close for spell".
    static Trigger* enemy_too_close_for_spell(PlayerbotAI* botAI) { return new EnemyTooCloseForSpellTrigger(botAI); }
    /// Makes the trigger "enemy too close for auto shot".
    static Trigger* enemy_too_close_for_auto_shot(PlayerbotAI* botAI)
    {
        return new EnemyTooCloseForAutoShotTrigger(botAI);
    }
    /// Makes the trigger "enemy is close".
    static Trigger* enemy_is_close(PlayerbotAI* botAI) { return new EnemyIsCloseTrigger(botAI); }
    /// Makes the trigger "enemy within melee".
    static Trigger* enemy_within_melee(PlayerbotAI* botAI) { return new EnemyWithinMeleeTrigger(botAI); }
    /// Makes the trigger "enemy fifteen yards".
    static Trigger* enemy_fifteen_yards(PlayerbotAI* botAI)
    {
        return new EnemyInRangeTrigger(botAI, "enemy fifteen yards", 15.0f);
    }
    /// Makes the trigger "enemy player five yards".
    static Trigger* enemy_player_five_yards(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player five yards", 5.0f);
    }
    /// Makes the trigger "enemy player ten yards".
    static Trigger* enemy_player_ten_yards(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player ten yards", 10.0f);
    }
    /// Makes the trigger "enemy player attacks from close".
    static Trigger* enemy_player_attacks_from_close(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player attacks from close", 5.0f, true);
    }
    /// Makes the trigger "party member to heal out of spell range".
    static Trigger* party_member_to_heal_out_of_spell_range(PlayerbotAI* botAI)
    {
        return new PartyMemberToHealOutOfSpellRangeTrigger(botAI);
    }
    /// Makes the trigger "combo points 5 available".
    static Trigger* ComboPoints5Available(PlayerbotAI* botAI) { return new ComboPointsAvailableTrigger(botAI, 5); }
    /// Makes the trigger "combo points 4 available".
    static Trigger* ComboPoints4Available(PlayerbotAI* botAI) { return new ComboPointsAvailableTrigger(botAI, 4); }
    /// Makes the trigger "target with combo points almost dead".
    static Trigger* target_with_combo_points_almost_dead(PlayerbotAI* botAI)
    {
        // No time for two more strikes.
        return new TargetWithComboPointsLowerHealTrigger(botAI, 3, 6.0f);
    }
    /// Makes the trigger "combo points not full".
    static Trigger* ComboPointsNotFull(PlayerbotAI* botAI) { return new ComboPointsNotFullTrigger(botAI); }
    /// Makes the trigger "combo points not full and high energy".
    static Trigger* ComboPointsNotFullAndHighEnergy(PlayerbotAI* botAI)
    {
        return new TwoTriggers(botAI, "combo points not full", "high energy available");
    }
    /// Makes the trigger "being attacked".
    static Trigger* BeingAttacked(PlayerbotAI* botAI) { return new BeingAttackedTrigger(botAI); }
    /// Makes the trigger "medium threat".
    static Trigger* MediumThreat(PlayerbotAI* botAI) { return new MediumThreatTrigger(botAI); }
    /// Makes the trigger "low tank threat".
    static Trigger* low_tank_threat(PlayerbotAI* botAI) { return new LowTankThreatTrigger(botAI); }
    // static Trigger* MediumThreat(PlayerbotAI* botAI) { return new MediumThreatTrigger(botAI); }
    /// Makes the trigger "dead".
    static Trigger* Dead(PlayerbotAI* botAI) { return new DeadTrigger(botAI); }
    /// Makes the trigger "should spirit healer".
    static Trigger* should_spirit_healer(PlayerbotAI* botAI) { return new ShouldSpiritHealerTrigger(botAI); }
    /// Makes the trigger "corpse near".
    static Trigger* corpse_near(PlayerbotAI* botAI) { return new CorpseNearTrigger(botAI); }
    /// Makes the trigger "party member dead".
    static Trigger* PartyMemberDead(PlayerbotAI* botAI) { return new PartyMemberDeadTrigger(botAI); }
    /// Makes the trigger "combat party member dead".
    static Trigger* CombatPartyMemberDead(PlayerbotAI* botAI) { return new CombatPartyMemberDeadTrigger(botAI); }
    /// Makes the trigger "party member low health".
    static Trigger* PartyMemberLowHealth(PlayerbotAI* botAI) { return new PartyMemberLowHealthTrigger(botAI); }
    /// Makes the trigger "party member medium health".
    static Trigger* PartyMemberMediumHealth(PlayerbotAI* botAI) { return new PartyMemberMediumHealthTrigger(botAI); }
    /// Makes the trigger "party member almost full health".
    static Trigger* PartyMemberAlmostFullHealth(PlayerbotAI* botAI)
    {
        return new PartyMemberAlmostFullHealthTrigger(botAI);
    }
    /// Makes the trigger "generic boost".
    static Trigger* generic_boost(PlayerbotAI* botAI) { return new GenericBoostTrigger(botAI); }
    /// Makes the trigger "loss of control".
    static Trigger* loss_of_control(PlayerbotAI* botAI) { return new LossOfControlTrigger(botAI); }
    /// Makes the trigger "grenade interrupt".
    static Trigger* grenade_interrupt(PlayerbotAI* botAI) { return new GrenadeInterruptTrigger(botAI); }
    /// Makes the trigger "long loss of control".
    static Trigger* long_loss_of_control(PlayerbotAI* botAI) { return new LongLossOfControlTrigger(botAI); }
    /// Makes the trigger "fear charm sleep".
    static Trigger* fear_charm_sleep(PlayerbotAI* botAI) { return new FearCharmSleepTrigger(botAI); }
    /// Makes the trigger "cannibalize".
    static Trigger* cannibalize(PlayerbotAI* botAI) { return new CannibalizeTrigger(botAI); }
    /// Makes the trigger "fear sleep sap".
    static Trigger* fear_sleep_sap(PlayerbotAI* botAI) { return new FearSleepSapTrigger(botAI); }
    /// Makes the trigger "poison disease bleed".
    static Trigger* poison_disease_bleed(PlayerbotAI* botAI) { return new PoisonDiseaseBleedTrigger(botAI); }
    /// Makes the trigger "movement impaired".
    static Trigger* movement_impaired(PlayerbotAI* botAI) { return new MovementImpairedTrigger(botAI); }
    /// Makes the trigger "party member critical health".
    static Trigger* PartyMemberCriticalHealth(PlayerbotAI* botAI)
    {
        return new PartyMemberCriticalHealthTrigger(botAI);
    }
    /// Makes the trigger "healer low mana".
    static Trigger* HealerLowMana(PlayerbotAI* botAI) { return new HealerLowManaTrigger(botAI); }
    /// Makes the trigger "protect party member".
    static Trigger* protect_party_member(PlayerbotAI* botAI) { return new ProtectPartyMemberTrigger(botAI); }
    /// Makes the trigger "no pet".
    static Trigger* no_pet(PlayerbotAI* botAI) { return new NoPetTrigger(botAI); }
    /// Makes the trigger "has pet".
    static Trigger* has_pet(PlayerbotAI* botAI) { return new HasPetTrigger(botAI); }
    /// Makes the trigger "pet attack".
    static Trigger* pet_attack(PlayerbotAI* botAI) { return new PetAttackTrigger(botAI); }
    /// Makes the trigger "random bot update".
    static Trigger* random_bot_update_trigger(PlayerbotAI* botAI) { return new RandomBotUpdateTrigger(botAI); }
    /// Makes the trigger "new player nearby".
    static Trigger* new_player_nearby(PlayerbotAI* botAI) { return new NewPlayerNearbyTrigger(botAI); }
    /// Makes the trigger "bg waiting".
    static Trigger* bg_waiting(PlayerbotAI* botAI) { return new BgWaitingTrigger(botAI); }
    /// Makes the trigger "bg active".
    static Trigger* bg_active(PlayerbotAI* botAI) { return new BgActiveTrigger(botAI); }
    /// Makes the trigger "bg invite active".
    static Trigger* bg_invite_active(PlayerbotAI* botAI) { return new BgInviteActiveTrigger(botAI); }
    /// Makes the trigger "fast form without flag".
    static Trigger* fast_form_without_flag(PlayerbotAI* botAI) { return new FastFormWithoutFlag(botAI); }
    /// Makes the trigger "player has flag".
    static Trigger* player_has_flag(PlayerbotAI* botAI) { return new PlayerHasFlag(botAI); }
    /// Makes the trigger "enemy flagcarrier near".
    static Trigger* enemy_flagcarrier_near(PlayerbotAI* botAI) { return new EnemyFlagCarrierNear(botAI); }
    /// Makes the trigger "wsg flag state changed".
    static Trigger* wsg_flag_state_changed(PlayerbotAI* botAI) { return new WsgFlagStateChanged(botAI); }
    /// Makes the trigger "mounted".
    static Trigger* mounted(PlayerbotAI* botAI) { return new IsMountedTrigger(botAI); }
    /// Makes the trigger "in vehicle".
    static Trigger* in_vehicle(PlayerbotAI* botAI) { return new InVehicleTrigger(botAI); }
    /// Makes the trigger "need world buff".
    static Trigger* need_world_buff(PlayerbotAI* botAI) { return new NeedWorldBuffTrigger(botAI); }
    /// Makes the trigger "falling far".
    static Trigger* falling_far(PlayerbotAI* botAI) { return new IsFallingFarTrigger(botAI); }
    /// Makes the trigger "move stuck".
    static Trigger* move_stuck(PlayerbotAI* botAI) { return new MoveStuckTrigger(botAI); }
    /// Makes the trigger "move long stuck".
    static Trigger* move_long_stuck(PlayerbotAI* botAI) { return new MoveLongStuckTrigger(botAI); }
    /// Makes the trigger "combat stuck".
    static Trigger* combat_stuck(PlayerbotAI* botAI) { return new CombatStuckTrigger(botAI); }
    /// Makes the trigger "leader is afk".
    static Trigger* leader_is_afk(PlayerbotAI* botAI) { return new LeaderIsAfkTrigger(botAI); }
    /// Makes the trigger "combat standoff".
    static Trigger* combat_standoff(PlayerbotAI* botAI) { return new CombatStandoffTrigger(botAI); }
    /// Makes the trigger "movement loop stuck".
    static Trigger* movement_loop_stuck(PlayerbotAI* botAI) { return new MovementLoopStuckTrigger(botAI); }
    /// Makes the trigger "combat long stuck".
    static Trigger* combat_long_stuck(PlayerbotAI* botAI) { return new CombatLongStuckTrigger(botAI); }
    /// Makes the trigger "petition signed".
    static Trigger* petition_signed(PlayerbotAI* botAI) { return new PetitionTurnInTrigger(botAI); }
    /// Makes the trigger "buy tabard".
    static Trigger* buy_tabard(PlayerbotAI* botAI) { return new BuyTabardTrigger(botAI); }
    /// Makes the trigger "leave large guild".
    static Trigger* leave_large_guild(PlayerbotAI* botAI) { return new LeaveLargeGuildTrigger(botAI); }
    /// Makes the trigger "random jump".
    static Trigger* random_jump(PlayerbotAI* botAI) { return new RandomJumpTrigger(botAI); }
    /// Makes the trigger "go grind status".
    static Trigger* go_grind_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_GRIND); }
    /// Makes the trigger "go inn or village status".
    static Trigger* go_inn_or_village_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_INN_OR_VILLAGE);
    }
    /// Makes the trigger "go city status".
    static Trigger* go_city_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_CITY); }
    /// Makes the trigger "fights for its work".
    static Trigger* fights_for_its_work(PlayerbotAI* botAI) { return new FightsForItsWorkTrigger(botAI); }
    /// Makes the trigger "can craft".
    static Trigger* can_craft(PlayerbotAI* botAI) { return new CanCraftTrigger(botAI); }
    /// Makes the trigger "go fish status".
    static Trigger* go_fish_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_FISH); }
    /// Makes the trigger "go explore status".
    static Trigger* go_explore_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_EXPLORE); }
    /// Makes the trigger "guild meeting status".
    static Trigger* guild_meeting_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GUILD_MEETING);
    }
    /// Makes the trigger "guild order status".
    static Trigger* guild_order_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GUILD_ORDER); }
    /// Makes the trigger "do grind near status".
    static Trigger* do_grind_near_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_DO_GRIND_NEAR);
    }
    /// Makes the trigger "do wander npc status".
    static Trigger* do_wander_npc_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_DO_WANDER_NPC);
    }
    /// Makes the trigger "do quest status".
    static Trigger* do_quest_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_DO_QUEST); }
    /// Makes the trigger "go travel flight status".
    static Trigger* go_travel_flight_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_TRAVEL_FLIGHT);
    }
    /// Makes the trigger "go outdoor pvp status".
    static Trigger* go_outdoor_pvp_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_OUTDOOR_PVP);
    }
    /// Makes the trigger "do gather status".
    static Trigger* do_gather_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_DO_GATHER); }
    /// Makes the trigger "can self resurrect".
    static Trigger* can_self_resurrect(PlayerbotAI* botAI) { return new SelfResurrectTrigger(botAI); }
    /// Makes the trigger "resurrect request pending".
    static Trigger* resurrect_request_pending(PlayerbotAI* botAI) { return new ResurrectPendingTrigger(botAI); }
    /// Makes the trigger "can join fishing".
    static Trigger* can_join_fishing(PlayerbotAI* botAI) { return new CanJoinFishingTrigger(botAI); }
    /// Makes the trigger "can fish".
    static Trigger* can_fish(PlayerbotAI* botAI) { return new CanFishTrigger(botAI); }
    /// Makes the trigger "can open fishing bobber".
    static Trigger* can_open_fishing_bobber(PlayerbotAI* botAI) { return new CanOpenFishingBobberTrigger(botAI); }
    /// Makes the trigger "done fishing".
    static Trigger* done_fishing(PlayerbotAI* botAI) { return new DoneFishingTrigger(botAI); }
    /// Makes the trigger "new pet".
    static Trigger* new_pet(PlayerbotAI* botAI) { return new NewPetTrigger(botAI); }
    /// Makes the trigger "wait for attack safe distance".
    static Trigger* wait_for_attack_safe_distance(PlayerbotAI* botAI)
    {
        return new WaitForAttackSafeDistanceTrigger(botAI);
    }
};

#endif
