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

class TriggerContext : public NamedObjectContext<Trigger>
{
public:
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
        creators["almost full mana"] = &TriggerContext::AlmostFullMana;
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

        creators["light energy available"] = &TriggerContext::LightEnergyAvailable;
        creators["medium energy available"] = &TriggerContext::MediumEnergyAvailable;
        creators["high energy available"] = &TriggerContext::HighEnergyAvailable;
        creators["almost full energy available"] = &TriggerContext::AlmostFullEnergyAvailable;

        creators["loot available"] = &TriggerContext::LootAvailable;
        creators["no attackers"] = &TriggerContext::NoAttackers;
        creators["no target"] = &TriggerContext::NoTarget;
        creators["target in sight"] = &TriggerContext::TargetInSight;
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

        creators["has area debuff"] = &TriggerContext::HasAreaDebuff;
        creators["area debuff during cast"] = &TriggerContext::area_debuff_during_cast;
        creators["critical health during cast"] = &TriggerContext::critical_health_during_cast;

        creators["combat start"] = &TriggerContext::combat_start;

        creators["enemy out of melee"] = &TriggerContext::EnemyOutOfMelee;
        creators["enemy out of spell"] = &TriggerContext::EnemyOutOfSpell;
        creators["enemy too close for spell"] = &TriggerContext::enemy_too_close_for_spell;
        creators["enemy too close for shoot"] = &TriggerContext::enemy_too_close_for_shoot;
        creators["enemy too close for auto shot"] = &TriggerContext::enemy_too_close_for_auto_shot;
        creators["enemy too close for melee"] = &TriggerContext::enemy_too_close_for_melee;
        creators["enemy is close"] = &TriggerContext::enemy_is_close;
        creators["enemy within melee"] = &TriggerContext::enemy_within_melee;
        creators["enemy fifteen yards"] = &TriggerContext::enemy_fifteen_yards;
        creators["enemy player five yards"] = &TriggerContext::enemy_player_five_yards;
        creators["enemy player ten yards"] = &TriggerContext::enemy_player_ten_yards;
        creators["enemy player attacks from close"] = &TriggerContext::enemy_player_attacks_from_close;
        creators["party member to heal out of spell range"] = &TriggerContext::party_member_to_heal_out_of_spell_range;

        creators["combo points 5 available"] = &TriggerContext::ComboPoints5Available;
        creators["combo points 4 available"] = &TriggerContext::ComboPoints4Available;
        creators["combo points 3 available"] = &TriggerContext::ComboPoints3Available;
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

        creators["has attackers"] = &TriggerContext::has_attackers;
        creators["no possible targets"] = &TriggerContext::no_possible_targets;
        creators["possible adds"] = &TriggerContext::possible_adds;
        creators["pull start"] = &TriggerContext::pull_start;
        creators["pull end"] = &TriggerContext::pull_end;
        creators["return to pull position"] = &TriggerContext::return_to_pull_position;

        creators["no drink"] = &TriggerContext::no_drink;
        creators["no food"] = &TriggerContext::no_food;

        creators["behind target"] = &TriggerContext::behind_target;
        creators["not behind target"] = &TriggerContext::not_behind_target;
        creators["not facing target"] = &TriggerContext::not_facing_target;
        creators["far from master"] = &TriggerContext::far_from_master;
        creators["wander far"] = &TriggerContext::wander_far;
        creators["wander medium"] = &TriggerContext::wander_medium;
        creators["wander near"] = &TriggerContext::wander_near;
        creators["far from loot target"] = &TriggerContext::far_from_loot_target;
        creators["can loot"] = &TriggerContext::can_loot;
        creators["swimming"] = &TriggerContext::swimming;
        creators["target changed"] = &TriggerContext::target_changed;

        creators["critical aoe heal"] = &TriggerContext::critical_aoe_heal;
        creators["low aoe heal"] = &TriggerContext::low_aoe_heal;
        creators["medium aoe heal"] = &TriggerContext::medium_aoe_heal;
        creators["almost full aoe heal"] = &TriggerContext::almost_full_aoe_heal;

        creators["group heal setting"] = &TriggerContext::group_heal_occasion;
        creators["medium group heal setting"] = &TriggerContext::medium_group_heal_occasion;
        creators["invalid target"] = &TriggerContext::invalid_target;
        creators["lfg proposal active"] = &TriggerContext::lfg_proposal_active;

        creators["unknown dungeon"] = &TriggerContext::unknown_dungeon;

        creators["random bot update"] = &TriggerContext::random_bot_update_trigger;
        creators["no non bot players around"] = &TriggerContext::no_non_bot_players_around;
        creators["new player nearby"] = &TriggerContext::new_player_nearby;
        creators["no rti target"] = &TriggerContext::no_rti;

        creators["give food"] = &TriggerContext::give_food;
        creators["give water"] = &TriggerContext::give_water;

        creators["bg waiting"] = &TriggerContext::bg_waiting;
        creators["bg active"] = &TriggerContext::bg_active;
        creators["bg invite active"] = &TriggerContext::bg_invite_active;
        creators["inside bg"] = &TriggerContext::inside_bg;
        creators["player has no flag"] = &TriggerContext::player_has_no_flag;
        creators["fast form without flag"] = &TriggerContext::fast_form_without_flag;
        creators["player has flag"] = &TriggerContext::player_has_flag;
        creators["team has flag"] = &TriggerContext::team_has_flag;
        creators["enemy team has flag"] = &TriggerContext::enemy_team_has_flag;
        creators["enemy flagcarrier near"] = &TriggerContext::enemy_flagcarrier_near;
        creators["wsg flag state changed"] = &TriggerContext::wsg_flag_state_changed;
        creators["wsg support threat"] = &TriggerContext::wsg_support_threat;
        creators["wsg escort separated"] = &TriggerContext::wsg_escort_separated;
        creators["in Battleground"] = &TriggerContext::player_is_in_BATTLEGROUND;
        creators["in Battleground without flag"] = &TriggerContext::player_is_in_BATTLEGROUND_no_flag;
        creators["wants in bg"] = &TriggerContext::player_wants_in_bg;

        creators["mounted"] = &TriggerContext::mounted;

        creators["vehicle near"] = &TriggerContext::vehicle_near;
        creators["in vehicle"] = &TriggerContext::in_vehicle;

        creators["need world buff"] = &TriggerContext::need_world_buff;
        creators["falling"] = &TriggerContext::falling;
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
    static Trigger* give_food(PlayerbotAI* botAI) { return new GiveFoodTrigger(botAI); }
    static Trigger* give_water(PlayerbotAI* botAI) { return new GiveWaterTrigger(botAI); }
    static Trigger* no_rti(PlayerbotAI* botAI) { return new NoRtiTrigger(botAI); }
    static Trigger* _return(PlayerbotAI* botAI) { return new ReturnTrigger(botAI); }
    static Trigger* return_to_stay_position(PlayerbotAI* botAI) { return new ReturnToStayPositionTrigger(botAI); }
    static Trigger* sit(PlayerbotAI* botAI) { return new SitTrigger(botAI); }
    static Trigger* collision(PlayerbotAI* botAI) { return new CollisionTrigger(botAI); }
    static Trigger* can_join_group_ritual(PlayerbotAI* botAI) { return new CanJoinGroupRitualTrigger(botAI); }
    static Trigger* can_use_group_ritual(PlayerbotAI* botAI) { return new CanUseGroupRitualTrigger(botAI); }
    static Trigger* in_group_ritual(PlayerbotAI* botAI) { return new InGroupRitualTrigger(botAI); }
    static Trigger* lfg_proposal_active(PlayerbotAI* botAI) { return new LfgProposalActiveTrigger(botAI); }
    static Trigger* unknown_dungeon(PlayerbotAI* botAI) { return new UnknownDungeonTrigger(botAI); }
    static Trigger* invalid_target(PlayerbotAI* botAI) { return new InvalidTargetTrigger(botAI); }
    static Trigger* critical_aoe_heal(PlayerbotAI* botAI)
    {
        return new AoeHealTrigger(botAI, "critical aoe heal", "critical", 2);
    }
    static Trigger* low_aoe_heal(PlayerbotAI* botAI) { return new AoeHealTrigger(botAI, "low aoe heal", "low", 2); }
    static Trigger* medium_aoe_heal(PlayerbotAI* botAI) { return new MediumAoeHealTrigger(botAI); }
    static Trigger* almost_full_aoe_heal(PlayerbotAI* botAI)
    {
        return new AoeHealTrigger(botAI, "almost full aoe heal", "almost full", 2);
    }
    static Trigger* group_heal_occasion(PlayerbotAI* botAI)
    {
        return new AoeInGroupTrigger(botAI, "group heal setting", "almost full");
    }
    static Trigger* medium_group_heal_occasion(PlayerbotAI* botAI)
    {
        return new AoeInGroupTrigger(botAI, "medium group heal setting", "medium");
    }
    static Trigger* target_changed(PlayerbotAI* botAI) { return new TargetChangedTrigger(botAI); }
    static Trigger* swimming(PlayerbotAI* botAI) { return new IsSwimmingTrigger(botAI); }
    static Trigger* no_possible_targets(PlayerbotAI* botAI) { return new NoPossibleTargetsTrigger(botAI); }
    static Trigger* possible_adds(PlayerbotAI* botAI) { return new PossibleAddsTrigger(botAI); }
    static Trigger* pull_start(PlayerbotAI* botAI) { return new PullStartTrigger(botAI); }
    static Trigger* pull_end(PlayerbotAI* botAI) { return new PullEndTrigger(botAI); }
    static Trigger* return_to_pull_position(PlayerbotAI* botAI) { return new ReturnToPullPositionTrigger(botAI); }
    static Trigger* can_loot(PlayerbotAI* botAI) { return new CanLootTrigger(botAI); }
    static Trigger* far_from_loot_target(PlayerbotAI* botAI) { return new FarFromCurrentLootTrigger(botAI); }
    static Trigger* far_from_master(PlayerbotAI* botAI) { return new FarFromMasterTrigger(botAI); }
    static Trigger* wander_far(PlayerbotAI* botAI) { return new WanderFarTrigger(botAI); }
    static Trigger* wander_medium(PlayerbotAI* botAI) { return new WanderMediumTrigger(botAI); }
    static Trigger* wander_near(PlayerbotAI* botAI) { return new WanderNearTrigger(botAI); }
    static Trigger* behind_target(PlayerbotAI* botAI) { return new IsBehindTargetTrigger(botAI); }
    static Trigger* not_behind_target(PlayerbotAI* botAI) { return new IsNotBehindTargetTrigger(botAI); }
    static Trigger* not_facing_target(PlayerbotAI* botAI) { return new IsNotFacingTargetTrigger(botAI); }
    static Trigger* no_drink(PlayerbotAI* botAI) { return new NoDrinkTrigger(botAI); }
    static Trigger* no_food(PlayerbotAI* botAI) { return new NoFoodTrigger(botAI); }
    static Trigger* LightAoe(PlayerbotAI* botAI) { return new LightAoeTrigger(botAI); }
    static Trigger* MediumAoe(PlayerbotAI* botAI) { return new MediumAoeTrigger(botAI); }
    static Trigger* melee_medium_aoe(PlayerbotAI* botAI) { return new MeleeMediumAoeTrigger(botAI); }
    static Trigger* HighAoe(PlayerbotAI* botAI) { return new HighAoeTrigger(botAI); }
    static Trigger* healer_should_attack(PlayerbotAI* botAI) { return new HealerShouldAttackTrigger(botAI); }
    static Trigger* medium_aoe_and_healer_should_attack(PlayerbotAI* botAI) { return new TwoTriggers(botAI, "medium aoe", "healer should attack"); }
    static Trigger* HasAreaDebuff(PlayerbotAI* botAI) { return new HasAreaDebuffTrigger(botAI); }
    static Trigger* area_debuff_during_cast(PlayerbotAI* botAI) { return new AreaDebuffDuringCastTrigger(botAI); }
    static Trigger* critical_health_during_cast(PlayerbotAI* botAI)
    {
        return new CriticalHealthDuringCastTrigger(botAI);
    }
    static Trigger* combat_start(PlayerbotAI* botAI) { return new CombatStartTrigger(botAI); }
    static Trigger* LoseAggro(PlayerbotAI* botAI) { return new LoseAggroTrigger(botAI); }
    static Trigger* HasAggro(PlayerbotAI* botAI) { return new HasAggroTrigger(botAI); }
    static Trigger* LowHealth(PlayerbotAI* botAI) { return new LowHealthTrigger(botAI); }
    static Trigger* LowHealthWithoutHealer(PlayerbotAI* botAI) { return new LowHealthWithoutHealerTrigger(botAI); }
    static Trigger* arcane_torrent(PlayerbotAI* botAI)
    {
        return new NearInterruptSpellTrigger(botAI, "arcane torrent");
    }
    static Trigger* war_stomp(PlayerbotAI* botAI) { return new NearInterruptSpellTrigger(botAI, "war stomp"); }
    static Trigger* MediumHealth(PlayerbotAI* botAI) { return new MediumHealthTrigger(botAI); }
    static Trigger* AlmostFullHealth(PlayerbotAI* botAI) { return new AlmostFullHealthTrigger(botAI); }
    static Trigger* CriticalHealth(PlayerbotAI* botAI) { return new CriticalHealthTrigger(botAI); }
    static Trigger* TargetCriticalHealth(PlayerbotAI* botAI) { return new TargetCriticalHealthTrigger(botAI); }
    static Trigger* LowMana(PlayerbotAI* botAI) { return new LowManaTrigger(botAI); }
    static Trigger* panic(PlayerbotAI* botAI) { return new PanicTrigger(botAI); }
    static Trigger* outnumbered(PlayerbotAI* botAI) { return new OutnumberedTrigger(botAI); }
    static Trigger* MediumMana(PlayerbotAI* botAI) { return new MediumManaTrigger(botAI); }
    static Trigger* LowEnergy(PlayerbotAI* botAI) { return new LowEnergyTrigger(botAI); }
    static Trigger* HighMana(PlayerbotAI* botAI) { return new HighManaTrigger(botAI); }
    static Trigger* AlmostFullMana(PlayerbotAI* botAI) { return new AlmostFullManaTrigger(botAI); }
    static Trigger* EnoughMana(PlayerbotAI* botAI) { return new EnoughManaTrigger(botAI); }
    static Trigger* LightRageAvailable(PlayerbotAI* botAI) { return new LightRageAvailableTrigger(botAI); }
    static Trigger* MediumRageAvailable(PlayerbotAI* botAI) { return new MediumRageAvailableTrigger(botAI); }
    static Trigger* HighRageAvailable(PlayerbotAI* botAI) { return new HighRageAvailableTrigger(botAI); }
    static Trigger* LightEnergyAvailable(PlayerbotAI* botAI) { return new LightEnergyAvailableTrigger(botAI); }
    static Trigger* MediumEnergyAvailable(PlayerbotAI* botAI) { return new MediumEnergyAvailableTrigger(botAI); }
    static Trigger* HighEnergyAvailable(PlayerbotAI* botAI) { return new HighEnergyAvailableTrigger(botAI); }
    static Trigger* AlmostFullEnergyAvailable(PlayerbotAI* botAI) { return new EnergyAvailable(botAI, 90); }
    static Trigger* LootAvailable(PlayerbotAI* botAI) { return new LootAvailableTrigger(botAI); }
    static Trigger* NoAttackers(PlayerbotAI* botAI) { return new NoAttackersTrigger(botAI); }
    static Trigger* TankAssist(PlayerbotAI* botAI) { return new TankAssistTrigger(botAI); }
    static Trigger* Timer(PlayerbotAI* botAI) { return new TimerTrigger(botAI); }
    static Trigger* gather_timer(PlayerbotAI* botAI) { return new GatherTimerTrigger(botAI); }
    static Trigger* TimerBG(PlayerbotAI* botAI) { return new TimerBGTrigger(botAI); }
    static Trigger* force_rebuff_pending(PlayerbotAI* botAI) { return new ForceRebuffPendingTrigger(botAI); }
    static Trigger* NoTarget(PlayerbotAI* botAI) { return new NoTargetTrigger(botAI); }
    static Trigger* TargetInSight(PlayerbotAI* botAI) { return new TargetInSightTrigger(botAI); }
    static Trigger* not_dps_target_active(PlayerbotAI* botAI) { return new NotDpsTargetActiveTrigger(botAI); }
    static Trigger* not_dps_aoe_target_active(PlayerbotAI* botAI) { return new NotDpsAoeTargetActiveTrigger(botAI); }
    static Trigger* enemy_player_near(PlayerbotAI* botAI) { return new EnemyPlayerNear(botAI); }
    static Trigger* wsg_support_threat(PlayerbotAI* botAI) { return new WsgSupportThreat(botAI); }
    static Trigger* wsg_escort_separated(PlayerbotAI* botAI) { return new WsgEscortSeparated(botAI); }
    static Trigger* Random(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "random", 20); }
    static Trigger* seldom(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "seldom", 300); }
    static Trigger* spell_for_chosen_member(PlayerbotAI* botAI) { return new SpellForChosenMemberTrigger(botAI); }
    static Trigger* often(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "often", 5); }
    static Trigger* very_often(PlayerbotAI* botAI) { return new RandomTrigger(botAI, "often", 3); }
    static Trigger* EnemyOutOfMelee(PlayerbotAI* botAI) { return new EnemyOutOfMeleeTrigger(botAI); }
    static Trigger* EnemyOutOfSpell(PlayerbotAI* botAI) { return new EnemyOutOfSpellRangeTrigger(botAI); }
    static Trigger* enemy_too_close_for_spell(PlayerbotAI* botAI) { return new EnemyTooCloseForSpellTrigger(botAI); }
    static Trigger* enemy_too_close_for_auto_shot(PlayerbotAI* botAI)
    {
        return new EnemyTooCloseForAutoShotTrigger(botAI);
    }
    static Trigger* enemy_too_close_for_shoot(PlayerbotAI* botAI) { return new EnemyTooCloseForShootTrigger(botAI); }
    static Trigger* enemy_too_close_for_melee(PlayerbotAI* botAI) { return new EnemyTooCloseForMeleeTrigger(botAI); }
    static Trigger* enemy_is_close(PlayerbotAI* botAI) { return new EnemyIsCloseTrigger(botAI); }
    static Trigger* enemy_within_melee(PlayerbotAI* botAI) { return new EnemyWithinMeleeTrigger(botAI); }
    static Trigger* enemy_fifteen_yards(PlayerbotAI* botAI)
    {
        return new EnemyInRangeTrigger(botAI, "enemy fifteen yards", 15.0f);
    }
    static Trigger* enemy_player_five_yards(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player five yards", 5.0f);
    }
    static Trigger* enemy_player_ten_yards(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player ten yards", 10.0f);
    }
    static Trigger* enemy_player_attacks_from_close(PlayerbotAI* botAI)
    {
        return new CloseEnemyPlayerTrigger(botAI, "enemy player attacks from close", 5.0f, true);
    }
    static Trigger* party_member_to_heal_out_of_spell_range(PlayerbotAI* botAI)
    {
        return new PartyMemberToHealOutOfSpellRangeTrigger(botAI);
    }
    static Trigger* ComboPoints5Available(PlayerbotAI* botAI) { return new ComboPointsAvailableTrigger(botAI, 5); }
    static Trigger* ComboPoints4Available(PlayerbotAI* botAI) { return new ComboPointsAvailableTrigger(botAI, 4); }
    static Trigger* ComboPoints3Available(PlayerbotAI* botAI) { return new ComboPointsAvailableTrigger(botAI, 3); }
    static Trigger* target_with_combo_points_almost_dead(PlayerbotAI* botAI)
    {
        // No time for two more strikes.
        return new TargetWithComboPointsLowerHealTrigger(botAI, 3, 6.0f);
    }
    static Trigger* ComboPointsNotFull(PlayerbotAI* botAI) { return new ComboPointsNotFullTrigger(botAI); }
    static Trigger* ComboPointsNotFullAndHighEnergy(PlayerbotAI* botAI) { return new TwoTriggers(botAI, "combo points not full", "high energy available"); }
    static Trigger* BeingAttacked(PlayerbotAI* botAI) { return new BeingAttackedTrigger(botAI); }
    static Trigger* MediumThreat(PlayerbotAI* botAI) { return new MediumThreatTrigger(botAI); }
    static Trigger* low_tank_threat(PlayerbotAI* botAI) { return new LowTankThreatTrigger(botAI); }
    // static Trigger* MediumThreat(PlayerbotAI* botAI) { return new MediumThreatTrigger(botAI); }
    static Trigger* Dead(PlayerbotAI* botAI) { return new DeadTrigger(botAI); }
    static Trigger* should_spirit_healer(PlayerbotAI* botAI) { return new ShouldSpiritHealerTrigger(botAI); }
    static Trigger* corpse_near(PlayerbotAI* botAI) { return new CorpseNearTrigger(botAI); }
    static Trigger* PartyMemberDead(PlayerbotAI* botAI) { return new PartyMemberDeadTrigger(botAI); }
    static Trigger* CombatPartyMemberDead(PlayerbotAI* botAI) { return new CombatPartyMemberDeadTrigger(botAI); }
    static Trigger* PartyMemberLowHealth(PlayerbotAI* botAI) { return new PartyMemberLowHealthTrigger(botAI); }
    static Trigger* PartyMemberMediumHealth(PlayerbotAI* botAI) { return new PartyMemberMediumHealthTrigger(botAI); }
    static Trigger* PartyMemberAlmostFullHealth(PlayerbotAI* botAI)
    {
        return new PartyMemberAlmostFullHealthTrigger(botAI);
    }
    static Trigger* generic_boost(PlayerbotAI* botAI) { return new GenericBoostTrigger(botAI); }
    static Trigger* loss_of_control(PlayerbotAI* botAI) { return new LossOfControlTrigger(botAI); }
    static Trigger* grenade_interrupt(PlayerbotAI* botAI) { return new GrenadeInterruptTrigger(botAI); }
    static Trigger* long_loss_of_control(PlayerbotAI* botAI) { return new LongLossOfControlTrigger(botAI); }
    static Trigger* fear_charm_sleep(PlayerbotAI* botAI) { return new FearCharmSleepTrigger(botAI); }
    static Trigger* cannibalize(PlayerbotAI* botAI) { return new CannibalizeTrigger(botAI); }
    static Trigger* fear_sleep_sap(PlayerbotAI* botAI) { return new FearSleepSapTrigger(botAI); }
    static Trigger* poison_disease_bleed(PlayerbotAI* botAI) { return new PoisonDiseaseBleedTrigger(botAI); }
    static Trigger* movement_impaired(PlayerbotAI* botAI) { return new MovementImpairedTrigger(botAI); }
    static Trigger* PartyMemberCriticalHealth(PlayerbotAI* botAI)
    {
        return new PartyMemberCriticalHealthTrigger(botAI);
    }
    static Trigger* HealerLowMana(PlayerbotAI* botAI) { return new HealerLowManaTrigger(botAI); }
    static Trigger* protect_party_member(PlayerbotAI* botAI) { return new ProtectPartyMemberTrigger(botAI); }
    static Trigger* no_pet(PlayerbotAI* botAI) { return new NoPetTrigger(botAI); }
    static Trigger* has_pet(PlayerbotAI* botAI) { return new HasPetTrigger(botAI); }
    static Trigger* pet_attack(PlayerbotAI* botAI) { return new PetAttackTrigger(botAI); }
    static Trigger* has_attackers(PlayerbotAI* botAI) { return new HasAttackersTrigger(botAI); }
    static Trigger* random_bot_update_trigger(PlayerbotAI* botAI) { return new RandomBotUpdateTrigger(botAI); }
    static Trigger* no_non_bot_players_around(PlayerbotAI* botAI) { return new NoNonBotPlayersAroundTrigger(botAI); }
    static Trigger* new_player_nearby(PlayerbotAI* botAI) { return new NewPlayerNearbyTrigger(botAI); }
    static Trigger* bg_waiting(PlayerbotAI* botAI) { return new BgWaitingTrigger(botAI); }
    static Trigger* bg_active(PlayerbotAI* botAI) { return new BgActiveTrigger(botAI); }
    static Trigger* bg_invite_active(PlayerbotAI* botAI) { return new BgInviteActiveTrigger(botAI); }
    static Trigger* inside_bg(PlayerbotAI* botAI) { return new InsideBGTrigger(botAI); }
    static Trigger* player_has_no_flag(PlayerbotAI* botAI) { return new PlayerHasNoFlag(botAI); }
    static Trigger* fast_form_without_flag(PlayerbotAI* botAI) { return new FastFormWithoutFlag(botAI); }
    static Trigger* player_has_flag(PlayerbotAI* botAI) { return new PlayerHasFlag(botAI); }
    static Trigger* team_has_flag(PlayerbotAI* botAI) { return new TeamHasFlag(botAI); }
    static Trigger* enemy_team_has_flag(PlayerbotAI* botAI) { return new EnemyTeamHasFlag(botAI); }
    static Trigger* enemy_flagcarrier_near(PlayerbotAI* botAI) { return new EnemyFlagCarrierNear(botAI); }
    static Trigger* wsg_flag_state_changed(PlayerbotAI* botAI) { return new WsgFlagStateChanged(botAI); }
    static Trigger* player_is_in_BATTLEGROUND(PlayerbotAI* botAI) { return new PlayerIsInBattleground(botAI); }
    static Trigger* player_is_in_BATTLEGROUND_no_flag(PlayerbotAI* botAI) { return new PlayerIsInBattlegroundWithoutFlag(botAI); }
    static Trigger* mounted(PlayerbotAI* botAI) { return new IsMountedTrigger(botAI); }
    static Trigger* in_vehicle(PlayerbotAI* botAI) { return new InVehicleTrigger(botAI); }
    static Trigger* vehicle_near(PlayerbotAI* botAI) { return new VehicleNearTrigger(botAI); }
    static Trigger* need_world_buff(PlayerbotAI* botAI) { return new NeedWorldBuffTrigger(botAI); }
    static Trigger* falling(PlayerbotAI* botAI) { return new IsFallingTrigger(botAI); }
    static Trigger* falling_far(PlayerbotAI* botAI) { return new IsFallingFarTrigger(botAI); }
    static Trigger* move_stuck(PlayerbotAI* botAI) { return new MoveStuckTrigger(botAI); }
    static Trigger* move_long_stuck(PlayerbotAI* botAI) { return new MoveLongStuckTrigger(botAI); }
    static Trigger* combat_stuck(PlayerbotAI* botAI) { return new CombatStuckTrigger(botAI); }
    static Trigger* leader_is_afk(PlayerbotAI* botAI) { return new LeaderIsAfkTrigger(botAI); }
    static Trigger* combat_standoff(PlayerbotAI* botAI) { return new CombatStandoffTrigger(botAI); }
    static Trigger* movement_loop_stuck(PlayerbotAI* botAI) { return new MovementLoopStuckTrigger(botAI); }
    static Trigger* combat_long_stuck(PlayerbotAI* botAI) { return new CombatLongStuckTrigger(botAI); }
    static Trigger* player_wants_in_bg(PlayerbotAI* botAI) { return new PlayerWantsInBattlegroundTrigger(botAI); }
    static Trigger* petition_signed(PlayerbotAI* botAI) { return new PetitionTurnInTrigger(botAI); }
    static Trigger* buy_tabard(PlayerbotAI* botAI) { return new BuyTabardTrigger(botAI); }
    static Trigger* leave_large_guild(PlayerbotAI* botAI) { return new LeaveLargeGuildTrigger(botAI); }
    static Trigger* random_jump(PlayerbotAI* botAI) { return new RandomJumpTrigger(botAI); }
    static Trigger* go_grind_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_GRIND); }
    static Trigger* go_inn_or_village_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_INN_OR_VILLAGE);
    }
    static Trigger* go_city_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_CITY); }
    static Trigger* fights_for_its_work(PlayerbotAI* botAI) { return new FightsForItsWorkTrigger(botAI); }
    static Trigger* can_craft(PlayerbotAI* botAI) { return new CanCraftTrigger(botAI); }
    static Trigger* go_fish_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_FISH); }
    static Trigger* go_explore_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GO_EXPLORE); }
    static Trigger* guild_meeting_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GUILD_MEETING);
    }
    static Trigger* guild_order_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_GUILD_ORDER); }
    static Trigger* do_grind_near_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_DO_GRIND_NEAR);
    }
    static Trigger* do_wander_npc_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_DO_WANDER_NPC);
    }
    static Trigger* do_quest_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_DO_QUEST); }
    static Trigger* go_travel_flight_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_TRAVEL_FLIGHT);
    }
    static Trigger* go_outdoor_pvp_status(PlayerbotAI* botAI)
    {
        return new NewRpgStatusTrigger(botAI, RPG_GO_OUTDOOR_PVP);
    }
    static Trigger* do_gather_status(PlayerbotAI* botAI) { return new NewRpgStatusTrigger(botAI, RPG_DO_GATHER); }
    static Trigger* can_self_resurrect(PlayerbotAI* botAI) { return new SelfResurrectTrigger(botAI); }
    static Trigger* resurrect_request_pending(PlayerbotAI* botAI) { return new ResurrectPendingTrigger(botAI); }
    static Trigger* can_join_fishing(PlayerbotAI* botAI) { return new CanJoinFishingTrigger(botAI); }
    static Trigger* can_fish(PlayerbotAI* botAI) { return new CanFishTrigger(botAI); }
    static Trigger* can_open_fishing_bobber(PlayerbotAI* botAI) { return new CanOpenFishingBobberTrigger(botAI); }
    static Trigger* done_fishing(PlayerbotAI* botAI) { return new DoneFishingTrigger(botAI); }
    static Trigger* new_pet(PlayerbotAI* botAI) { return new NewPetTrigger(botAI); }
    static Trigger* wait_for_attack_safe_distance(PlayerbotAI* botAI) { return new WaitForAttackSafeDistanceTrigger(botAI); }
};

#endif
