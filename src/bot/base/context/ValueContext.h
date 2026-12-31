/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_VALUECONTEXT_H
#define PLAYERBOTS_VALUECONTEXT_H

#include "AbObjectiveValue.h"
#include "ActiveSpellValue.h"
#include "AggressiveTargetValue.h"
#include "AlwaysLootListValue.h"
#include "AoeHealValues.h"
#include "AoeValues.h"
#include "AttackerCountValues.h"
#include "AttackerWithoutAuraTargetValue.h"
#include "AttackersValue.h"
#include "AvailableLootValue.h"
#include "BotsToHelpValue.h"
#include "BudgetValues.h"
#include "CcTargetValue.h"
#include "ChatValue.h"
#include "CollisionValue.h"
#include "CombatOrderValue.h"
#include "CraftValue.h"
#include "FetchOrderValue.h"
#include "GuildOrderValues.h"
#include "CurrentCcTargetValue.h"
#include "CurrentTargetValue.h"
#include "DeadValues.h"
#include "DistanceValue.h"
#include "DpsTargetValue.h"
#include "DuelTargetValue.h"
#include "EnemyHealerTargetValue.h"
#include "EnemyPlayerValue.h"
#include "EngineValues.h"
#include "EstimatedLifetimeValue.h"
#include "FishValues.h"
#include "Formations.h"
#include "GrindTargetValue.h"
#include "GroupLeaderValue.h"
#include "GroupValues.h"
#include "GuildValues.h"
#include "HasAvailableLootValue.h"
#include "HasTotemValue.h"
#include "InvalidTargetValue.h"
#include "IsBehindValue.h"
#include "IsFacingValue.h"
#include "IsMovingValue.h"
#include "ItemCountValue.h"
#include "ItemForSpellValue.h"
#include "ItemOrdersValue.h"
#include "ItemUsageValue.h"
#include "LastMovementValue.h"
#include "LastSaidValue.h"
#include "LastSpellCastTimeValue.h"
#include "LastSpellCastValue.h"
#include "LeastHpTargetValue.h"
#include "LfgValues.h"
#include "LineTargetValue.h"
#include "LockpickTargetValue.h"
#include "LogLevelValue.h"
#include "LootStrategyValue.h"
#include "MaintenanceValues.h"
#include "NearestCorpsesValue.h"
#include "NearestFriendlyPlayersValue.h"
#include "NearestGameObjects.h"
#include "NearestLootValue.h"
#include "NearestNonBotPlayersValue.h"
#include "NearestNpcsValue.h"
#include "NearestStealthedUnitValue.h"
#include "NewPlayerNearbyValue.h"
#include "NewRpgQuestGiverValue.h"
#include "OutfitListValue.h"
#include "PartyMemberSnaredTargetValue.h"
#include "PartyMemberToDispel.h"
#include "PartyMemberToHeal.h"
#include "PartyMemberToResurrect.h"
#include "PartyMemberValue.h"
#include "PartyMemberWithoutAuraValue.h"
#include "PartyMemberWithoutItemValue.h"
#include "PetOrderValues.h"
#include "PetTargetValue.h"
#include "PositionValue.h"
#include "PossibleRpgTargetsValue.h"
#include "PossibleTargetsValue.h"
#include "PvpValues.h"
#include "QuestRewardAction.h"
#include "QuestValues.h"
#include "RTSCValues.h"
#include "RandomBotUpdateValue.h"
#include "RangeValues.h"
#include "RtiTargetValue.h"
#include "RtiValue.h"
#include "SelfTargetValue.h"
#include "SkipSpellsListValue.h"
#include "SnareTargetValue.h"
#include "SpellCastUsefulValue.h"
#include "SpellIdValue.h"
#include "SpellTargetsValue.h"
#include "StatsValues.h"
#include "StuckValues.h"
#include "TankTargetValue.h"
#include "TargetValue.h"
#include "ThreatValues.h"
#include "Value.h"
#include "WaitForAttackTimeValue.h"
#include "WsgRouteState.h"

class PlayerbotAI;

/// The names of all values that every class has.
class ValueContext : public NamedObjectContext<UntypedValue>
{
public:
    /// Fills the list of names.
    ValueContext()
    {
        creators["active spell"] = &ValueContext::active_spell;
        creators["craft"] = &ValueContext::craft;
        creators["has reagents for"] = &ValueContext::has_reagents_for;
        creators["craft spells"] = &ValueContext::craft_spells;
        creators["should craft spell"] = &ValueContext::should_craft_spell;
        creators["spell to craft"] = &ValueContext::spell_to_craft;
        creators["guild order"] = &ValueContext::guild_order;
        creators["missing reagents"] = &ValueContext::missing_reagents;
        creators["guild share target"] = &ValueContext::guild_share_target;
        creators["action useful"] = &ValueContext::action_useful;
        creators["time since last change"] = &ValueContext::time_since_last_change;
        creators["distance moved since"] = &ValueContext::distance_moved_since;
        creators["combat health age"] = &ValueContext::combat_health_age;
        creators["movement loop age"] = &ValueContext::movement_loop_age;
        creators["collision"] = &ValueContext::collision;
        creators["skip spells list"] = &ValueContext::skip_spells_list_value;
        creators["nearest game objects"] = &ValueContext::nearest_game_objects;
        creators["nearest game objects no los"] = &ValueContext::nearest_game_objects_no_los;
        creators["closest game objects"] = &ValueContext::closest_game_objects;
        creators["nearest npcs"] = &ValueContext::nearest_npcs;
        creators["nearest hostile npcs"] = &ValueContext::nearest_hostile_npcs;
        creators["nearest vehicles"] = &ValueContext::nearest_vehicles;
        creators["nearest vehicles far"] = &ValueContext::nearest_vehicles_far;
        creators["nearest friendly players"] = &ValueContext::nearest_friendly_players;
        creators["bots to help"] = &ValueContext::bots_to_help;
        creators["players to buff"] = &ValueContext::players_to_buff;
        creators["closest friendly players"] = &ValueContext::closest_friendly_players;
        creators["nearest enemy players"] = &ValueContext::nearest_enemy_players;
        creators["nearest stealthed unit"] = &ValueContext::nearest_stealthed_unit;
        creators["possible targets"] = &ValueContext::possible_targets;
        creators["possible targets no los"] = &ValueContext::possible_targets_no_los;
        creators["possible triggers"] = &ValueContext::possible_triggers;
        creators["possible adds"] = &ValueContext::possible_adds;
        creators["prioritized targets"] = &ValueContext::prioritized_targets;
        creators["all targets"] = &ValueContext::all_targets;
        creators["possible new rpg targets"] = &ValueContext::possible_new_rpg_targets;
        creators["possible new rpg game objects"] = &ValueContext::possible_new_rpg_game_objects;
        creators["new rpg quest giver"] = &ValueContext::new_rpg_quest_giver;
        creators["nearest corpses"] = &ValueContext::nearest_corpses;
        creators["log level"] = &ValueContext::log_level;
        creators["party member without aura"] = &ValueContext::party_member_without_aura;
        creators["attacker without aura"] = &ValueContext::attacker_without_aura;
        creators["melee attacker without aura"] = &ValueContext::melee_attacker_without_aura;
        creators["party member to heal"] = &ValueContext::party_member_to_heal;
        creators["party member for totem"] = &ValueContext::party_member_for_totem;
        creators["party member to shield"] = &ValueContext::party_member_to_shield;
        creators["healer low mana"] = &ValueContext::healer_low_mana;
        creators["party member to resurrect"] = &ValueContext::party_member_to_resurrect;
        creators["current target"] = &ValueContext::current_target;
        creators["self target"] = &ValueContext::self_target;
        creators["group leader"] = &ValueContext::group_leader;
        creators["line target"] = &ValueContext::line_target;
        creators["tank target"] = &ValueContext::tank_target;
        creators["dps target"] = &ValueContext::dps_target;
        creators["dps aoe target"] = &ValueContext::dps_aoe_target;
        creators["least hp target"] = &ValueContext::least_hp_target;
        creators["enemy player target"] = &ValueContext::enemy_player_target;
        creators["cc target"] = &ValueContext::cc_target;
        creators["current cc target"] = &ValueContext::current_cc_target;
        creators["pet target"] = &ValueContext::pet_target;
        creators["old target"] = &ValueContext::old_target;
        creators["grind target"] = &ValueContext::grind_target;
        creators["aggressive target"] = &ValueContext::aggressive_target;
        creators["rti target"] = &ValueContext::rti_target;
        creators["rti cc target"] = &ValueContext::rti_cc_target;
        creators["duel target"] = &ValueContext::duel_target;
        creators["party member to dispel"] = &ValueContext::party_member_to_dispel;
        creators["party member to protect"] = &ValueContext::party_member_to_protect;
        creators["party member or tank to protect"] = &ValueContext::party_member_or_tank_to_protect;
        creators["party member snared target"] = &ValueContext::party_member_snared_target;
        creators["health"] = &ValueContext::health;
        creators["rage"] = &ValueContext::rage;
        creators["energy"] = &ValueContext::energy;
        creators["mana"] = &ValueContext::mana;
        creators["combo"] = &ValueContext::combo;
        creators["dead"] = &ValueContext::dead;
        creators["pet dead"] = &ValueContext::pet_dead;
        creators["pet happy"] = &ValueContext::pet_happy;
        creators["has mana"] = &ValueContext::has_mana;
        creators["attacker count"] = &ValueContext::attacker_count;
        creators["my attacker count"] = &ValueContext::my_attacker_count;
        creators["has aggro"] = &ValueContext::has_aggro;
        creators["mounted"] = &ValueContext::mounted;
        creators["custom_glyphs"] = &ValueContext::custom_glyphs;  // Added for custom glyphs

        creators["can loot"] = &ValueContext::can_loot;
        creators["loot target"] = &ValueContext::loot_target;
        creators["available loot"] = &ValueContext::available_loot;
        creators["has available loot"] = &ValueContext::has_available_loot;
        creators["nearest loot"] = &ValueContext::nearest_loot;
        creators["always loot list"] = &ValueContext::always_loot_list;
        creators["item orders"] = &ValueContext::item_orders;
        creators["skip loot list"] = &ValueContext::skip_loot_list;
        creators["skip object list"] = &ValueContext::skip_object_list;
        creators["fetch order"] = &ValueContext::fetch_order;
        creators["lockpick target"] = &ValueContext::lockpick_target;
        creators["combat order"] = &ValueContext::combat_order;
        creators["quest reward"] = &ValueContext::quest_reward;
        creators["pet autocast"] = &ValueContext::pet_autocast;
        creators["pet dismissed"] = &ValueContext::pet_dismissed;
        creators["boost target"] = &ValueContext::boost_target;
        creators["revive target"] = &ValueContext::revive_target;
        creators["buff target"] = &ValueContext::buff_target;
        creators["follow target"] = &ValueContext::follow_target;
        creators["loot strategy"] = &ValueContext::loot_strategy;
        creators["last movement"] = &ValueContext::last_movement;
        creators["stay time"] = &ValueContext::stay_time;
        creators["last taxi"] = &ValueContext::last_movement;
        creators["last area trigger"] = &ValueContext::last_movement;
        creators["distance"] = &ValueContext::distance;
        creators["follow distance"] = &ValueContext::follow_distance;
        creators["moving"] = &ValueContext::moving;
        creators["swimming"] = &ValueContext::swimming;
        creators["behind"] = &ValueContext::behind;
        creators["facing"] = &ValueContext::facing;

        creators["item count"] = &ValueContext::item_count;
        creators["inventory items"] = &ValueContext::inventory_item;

        creators["spell id"] = &ValueContext::spell_id;
        creators["vehicle spell id"] = &ValueContext::vehicle_spell_id;
        creators["item for spell"] = &ValueContext::item_for_spell;
        creators["missing buff reagent notice"] = &ValueContext::missing_buff_reagent_notice;
        creators["spell cast useful"] = &ValueContext::spell_cast_useful;
        creators["last spell cast"] = &ValueContext::last_spell_cast;
        creators["last spell cast time"] = &ValueContext::last_spell_cast_time;
        creators["chat"] = &ValueContext::chat;
        creators["has totem"] = &ValueContext::has_totem;

        creators["aoe heal"] = &ValueContext::aoe_heal;

        creators["rti cc"] = &ValueContext::rti_cc;
        creators["rti"] = &ValueContext::rti;
        creators["position"] = &ValueContext::position;
        creators["pos"] = &ValueContext::pos;
        creators["current position"] = &ValueContext::current_position;
        creators["threat"] = &ValueContext::threat;

        creators["balance"] = &ValueContext::balance;
        creators["attackers"] = &ValueContext::attackers;
        creators["invalid target"] = &ValueContext::invalid_target;
        creators["combat"] = &ValueContext::combat;
        creators["lfg proposal"] = &ValueContext::lfg_proposal;
        creators["bag space"] = &ValueContext::bag_space;
        creators["bank space"] = &ValueContext::bank_space;
        creators["durability"] = &ValueContext::durability;
        creators["lowest durability"] = &ValueContext::lowest_durability;
        creators["max repair cost"] = &ValueContext::max_repair_cost;
        creators["min repair cost"] = &ValueContext::min_repair_cost;
        creators["repair cost"] = &ValueContext::repair_cost;
        creators["train cost"] = &ValueContext::train_cost;
        creators["enemy healer target"] = &ValueContext::enemy_healer_target;
        creators["snare target"] = &ValueContext::snare_target;
        creators["formation"] = &ValueContext::formation;
        creators["item usage"] = &ValueContext::item_usage;
        creators["item upgrade"] = &ValueContext::item_upgrade;
        creators["speed"] = &ValueContext::speed;
        creators["last said"] = &ValueContext::last_said;
        creators["last emote"] = &ValueContext::last_emote;

        creators["aoe count"] = &ValueContext::aoe_count;
        creators["aoe position"] = &ValueContext::aoe_position;
        creators["outfit list"] = &ValueContext::outfit_list_value;

        creators["random bot update"] = &ValueContext::random_bot_update_value;
        creators["nearest non bot players"] = &ValueContext::nearest_non_bot_players;
        creators["new player nearby"] = &ValueContext::new_player_nearby;
        creators["already seen players"] = &ValueContext::already_seen_players;
        creators["talk target"] = &ValueContext::talk_target;
        creators["pull target"] = &ValueContext::pull_target;
        creators["pull strategy target"] = &ValueContext::pull_strategy_target;
        creators["focus heal targets"] = &ValueContext::focus_heal_targets;
        creators["group"] = &ValueContext::group;
        creators["range"] = &ValueContext::range;
        creators["party member without item"] = &ValueContext::party_member_without_item;
        creators["party member without food"] = &ValueContext::party_member_without_food;
        creators["party member without water"] = &ValueContext::party_member_without_water;
        creators["death count"] = &ValueContext::death_count;
        creators["should spirit healer"] = &ValueContext::should_spirit_healer;
        creators["manual bool"] = &ValueContext::manual_bool;

        creators["bg type"] = &ValueContext::bg_type;
        creators["arena type"] = &ValueContext::arena_type;
        creators["bg role"] = &ValueContext::bg_role;
        creators["wsg team assignment"] = &ValueContext::wsg_team_assignment;
        creators["wsg support target"] = &ValueContext::wsg_support_target;
        creators["wsg follow carrier"] = &ValueContext::wsg_follow_carrier;
        creators["wsg route"] = &ValueContext::wsg_route;
        creators["ab objective"] = &ValueContext::ab_objective;
        creators["enemy flag carrier"] = &ValueContext::enemy_fc;
        creators["team flag carrier"] = &ValueContext::team_fc;

        creators["home bind"] = &ValueContext::home_bind;
        creators["last long move"] = &ValueContext::last_long_move;

        creators["free quest log slots"] = &ValueContext::free_quest_log_slots;

        creators["money needed for"] = &ValueContext::money_needed_for;
        creators["total money needed for"] = &ValueContext::total_money_needed_for;
        creators["free money for"] = &ValueContext::free_money_for;
        creators["should get money"] = &ValueContext::should_get_money;

        creators["can move around"] = &ValueContext::can_move_around;
        creators["should repair"] = &ValueContext::should_repair;
        creators["can repair"] = &ValueContext::can_repair;
        creators["should sell"] = &ValueContext::should_sell;
        creators["can sell"] = &ValueContext::can_sell;
        creators["bank full"] = &ValueContext::bank_full;
        creators["should ah sell"] = &ValueContext::should_ah_sell;
        creators["can ah sell"] = &ValueContext::can_ah_sell;
        creators["should bank deposit"] = &ValueContext::should_bank_deposit;
        creators["should bank withdraw"] = &ValueContext::should_bank_withdraw;
        creators["should get mail"] = &ValueContext::should_get_mail;
        creators["has all money for"] = &ValueContext::has_all_money_for;
        creators["can get mail"] = &ValueContext::can_get_mail;
        creators["can train"] = &ValueContext::can_train;
        creators["can fight equal"] = &ValueContext::can_fight_equal;
        creators["can fight elite"] = &ValueContext::can_fight_elite;
        creators["can fight boss"] = &ValueContext::can_fight_boss;

        creators["group members"] = &ValueContext::group_members;
        creators["following party"] = &ValueContext::following_party;

        creators["and"] = &ValueContext::and_value;
        creators["group and"] = &ValueContext::group_and;
        creators["group or"] = &ValueContext::group_or;
        creators["group ready"] = &ValueContext::group_ready;

        creators["petition signs"] = &ValueContext::petition_signs;

        creators["experience"] = &ValueContext::experience;
        creators["progress"] = &ValueContext::progress;

        creators["see spell location"] = &ValueContext::see_spell_location;
        creators["RTSC selected"] = &ValueContext::RTSC_selected;
        creators["RTSC next spell action"] = &ValueContext::RTSC_next_spell_action;
        creators["RTSC saved location"] = &ValueContext::RTSC_saved_location;

        creators["has area debuff"] = &ValueContext::has_area_debuff;

        creators["main tank"] = &ValueContext::main_tank;
        creators["find target"] = &ValueContext::find_target;
        creators["boss target"] = &ValueContext::boss_target;
        creators["nearest triggers"] = &ValueContext::nearest_triggers;
        creators["neglect threat"] = &ValueContext::neglect_threat;
        creators["estimated group dps"] = &ValueContext::expected_group_dps;
        creators["area debuff"] = &ValueContext::area_debuff;
        creators["hazards"] = &ValueContext::hazards;
        creators["ring cast"] = &ValueContext::ring_cast;
        creators["nearest trap with damage"] = &ValueContext::nearest_trap_with_damange;
        creators["disperse distance"] = &ValueContext::disperse_distance;
        creators["recently flee info"] = &ValueContext::recently_flee_info;

        creators["can join fishing"] = &ValueContext::can_join_fishing;
        creators["can fish"] = &ValueContext::can_fish;
        creators["can open fishing bobber"] = &ValueContext::can_open_fishing_bobber;
        creators["done fishing"] = &ValueContext::done_fishing;
        creators["fish spot"] = &ValueContext::fish_spot;
        creators["fish spot with player"] = &ValueContext::fish_spot_with_player;
        creators["fish spot failed"] = &ValueContext::fish_spot_failed;
        creators["fishing weapons"] = &ValueContext::fishing_weapons;
        creators["wait for attack time"] = &ValueContext::wait_for_attack_time;
        creators["combat start time"] = &ValueContext::combat_start_time;
    }

private:
    /// Makes the value "party member without water".
    static UntypedValue* party_member_without_water(PlayerbotAI* botAI)
    {
        return new PartyMemberWithoutWaterValue(botAI);
    }
    /// Makes the value "party member without food".
    static UntypedValue* party_member_without_food(PlayerbotAI* botAI)
    {
        return new PartyMemberWithoutFoodValue(botAI);
    }
    /// Makes the value "party member without item".
    static UntypedValue* party_member_without_item(PlayerbotAI* botAI)
    {
        return new PartyMemberWithoutItemValue(botAI);
    }
    /// Makes the value "range".
    static UntypedValue* range(PlayerbotAI* botAI) { return new RangeValue(botAI); }
    /// Makes the value "active spell".
    static UntypedValue* active_spell(PlayerbotAI* botAI) { return new ActiveSpellValue(botAI); }
    /// Makes the value "group".
    static UntypedValue* group(PlayerbotAI* botAI) { return new IsInGroupValue(botAI); }
    /// Makes the value "craft".
    static UntypedValue* craft(PlayerbotAI* botAI) { return new CraftValue(botAI); }
    /// Makes the value "has reagents for".
    static UntypedValue* has_reagents_for(PlayerbotAI* botAI) { return new HasReagentsForValue(botAI); }
    /// Makes the value "craft spells".
    static UntypedValue* craft_spells(PlayerbotAI* botAI) { return new CraftSpellsValue(botAI); }
    /// Makes the value "should craft spell".
    static UntypedValue* should_craft_spell(PlayerbotAI* botAI) { return new ShouldCraftSpellValue(botAI); }
    /// Makes the value "spell to craft".
    static UntypedValue* spell_to_craft(PlayerbotAI* botAI) { return new SpellToCraftValue(botAI); }
    /// Makes the value "guild order".
    static UntypedValue* guild_order(PlayerbotAI* botAI) { return new GuildOrderValue(botAI); }
    /// Makes the value "missing reagents".
    static UntypedValue* missing_reagents(PlayerbotAI* botAI) { return new MissingReagentsValue(botAI); }
    /// Makes the value "guild share target".
    static UntypedValue* guild_share_target(PlayerbotAI* botAI) { return new GuildShareTargetValue(botAI); }
    /// Makes the value "action useful".
    static UntypedValue* action_useful(PlayerbotAI* botAI) { return new ActionUsefulValue(botAI); }
    /// Makes the value "time since last change".
    static UntypedValue* time_since_last_change(PlayerbotAI* botAI) { return new TimeSinceLastChangeValue(botAI); }
    /// Makes the value "distance moved since".
    static UntypedValue* distance_moved_since(PlayerbotAI* botAI) { return new DistanceMovedSinceValue(botAI); }
    /// Makes the value "combat health age".
    static UntypedValue* combat_health_age(PlayerbotAI* botAI) { return new CombatHealthAgeValue(botAI); }
    /// Makes the value "movement loop age".
    static UntypedValue* movement_loop_age(PlayerbotAI* botAI) { return new MovementLoopAgeValue(botAI); }
    /// Makes the value "collision".
    static UntypedValue* collision(PlayerbotAI* botAI) { return new CollisionValue(botAI); }
    /// Makes the value "already seen players".
    static UntypedValue* already_seen_players(PlayerbotAI* botAI) { return new AlreadySeenPlayersValue(botAI); }
    /// Makes the value "new player nearby".
    static UntypedValue* new_player_nearby(PlayerbotAI* botAI) { return new NewPlayerNearbyValue(botAI); }
    /// Makes the value "item usage".
    static UntypedValue* item_usage(PlayerbotAI* botAI) { return new ItemUsageValue(botAI); }
    /// Makes the value "item upgrade".
    static UntypedValue* item_upgrade(PlayerbotAI* botAI) { return new ItemUpgradeValue(botAI); }
    /// Makes the value "formation".
    static UntypedValue* formation(PlayerbotAI* botAI) { return new FormationValue(botAI); }
    /// Makes the value "invalid target".
    static UntypedValue* invalid_target(PlayerbotAI* botAI) { return new InvalidTargetValue(botAI); }
    /// Makes the value "balance".
    static UntypedValue* balance(PlayerbotAI* botAI) { return new BalancePercentValue(botAI); }
    /// Makes the value "attackers".
    static UntypedValue* attackers(PlayerbotAI* botAI) { return new AttackersValue(botAI); }

    /// Makes the value "position".
    static UntypedValue* position(PlayerbotAI* botAI) { return new PositionValue(botAI); }
    /// Makes the value "pos".
    static UntypedValue* pos(PlayerbotAI* botAI) { return new SinglePositionValue(botAI); }
    /// Makes the value "current position".
    static UntypedValue* current_position(PlayerbotAI* botAI) { return new CurrentPositionValue(botAI); }
    /// Makes the value "rti".
    static UntypedValue* rti(PlayerbotAI* botAI) { return new RtiValue(botAI); }
    /// Makes the value "rti cc".
    static UntypedValue* rti_cc(PlayerbotAI* botAI) { return new RtiCcValue(botAI); }

    /// Makes the value "aoe heal".
    static UntypedValue* aoe_heal(PlayerbotAI* botAI) { return new AoeHealValue(botAI); }

    /// Makes the value "chat".
    static UntypedValue* chat(PlayerbotAI* botAI) { return new ChatValue(botAI); }
    /// Makes the value "last spell cast".
    static UntypedValue* last_spell_cast(PlayerbotAI* botAI) { return new LastSpellCastValue(botAI); }
    /// Makes the value "last spell cast time".
    static UntypedValue* last_spell_cast_time(PlayerbotAI* botAI) { return new LastSpellCastTimeValue(botAI); }
    /// Makes the value "spell cast useful".
    static UntypedValue* spell_cast_useful(PlayerbotAI* botAI) { return new SpellCastUsefulValue(botAI); }
    /// Makes the value "item for spell".
    static UntypedValue* item_for_spell(PlayerbotAI* botAI) { return new ItemForSpellValue(botAI); }
    /// Makes the value "missing buff reagent notice".
    static UntypedValue* missing_buff_reagent_notice(PlayerbotAI* botAI)
    {
        return new MissingBuffReagentNoticeValue(botAI);
    }
    /// Makes the value "spell id".
    static UntypedValue* spell_id(PlayerbotAI* botAI) { return new SpellIdValue(botAI); }
    /// Makes the value "vehicle spell id".
    static UntypedValue* vehicle_spell_id(PlayerbotAI* botAI) { return new VehicleSpellIdValue(botAI); }
    /// Makes the value "inventory items".
    static UntypedValue* inventory_item(PlayerbotAI* botAI) { return new InventoryItemValue(botAI); }
    /// Makes the value "item count".
    static UntypedValue* item_count(PlayerbotAI* botAI) { return new ItemCountValue(botAI); }
    /// Makes the value "behind".
    static UntypedValue* behind(PlayerbotAI* botAI) { return new IsBehindValue(botAI); }
    /// Makes the value "facing".
    static UntypedValue* facing(PlayerbotAI* botAI) { return new IsFacingValue(botAI); }
    /// Makes the value "moving".
    static UntypedValue* moving(PlayerbotAI* botAI) { return new IsMovingValue(botAI); }
    /// Makes the value "swimming".
    static UntypedValue* swimming(PlayerbotAI* botAI) { return new IsSwimmingValue(botAI); }
    /// Makes the value "distance".
    static UntypedValue* distance(PlayerbotAI* botAI) { return new DistanceValue(botAI); }
    /// Makes the value "follow distance".
    static UntypedValue* follow_distance(PlayerbotAI* botAI) { return new FollowDistanceValue(botAI); }
    /// Makes the value "last movement", "last taxi" and "last area trigger".
    static UntypedValue* last_movement(PlayerbotAI* botAI) { return new LastMovementValue(botAI); }
    /// Makes the value "stay time".
    static UntypedValue* stay_time(PlayerbotAI* botAI) { return new StayTimeValue(botAI); }

    /// Makes the value "can loot".
    static UntypedValue* can_loot(PlayerbotAI* botAI) { return new CanLootValue(botAI); }
    /// Makes the value "available loot".
    static UntypedValue* available_loot(PlayerbotAI* botAI) { return new AvailableLootValue(botAI); }
    /// Makes the value "loot target".
    static UntypedValue* loot_target(PlayerbotAI* botAI) { return new LootTargetValue(botAI); }
    /// Makes the value "has available loot".
    static UntypedValue* has_available_loot(PlayerbotAI* botAI) { return new HasAvailableLootValue(botAI); }
    /// Makes the value "nearest loot".
    static UntypedValue* nearest_loot(PlayerbotAI* botAI) { return new NearestLootValue(botAI); }
    /// Makes the value "always loot list".
    static UntypedValue* always_loot_list(PlayerbotAI* botAI) { return new AlwaysLootListValue(botAI); }
    /// Makes the value "item orders".
    static UntypedValue* item_orders(PlayerbotAI* botAI) { return new ItemOrdersValue(botAI); }
    /// Makes the value "skip loot list".
    static UntypedValue* skip_loot_list(PlayerbotAI* botAI) { return new SkipLootListValue(botAI); }
    /// Makes the value "skip object list".
    static UntypedValue* skip_object_list(PlayerbotAI* botAI) { return new SkipObjectListValue(botAI); }
    /// Makes the value "fetch order".
    static UntypedValue* fetch_order(PlayerbotAI* botAI) { return new FetchOrderValue(botAI); }
    /// Makes the value "lockpick target".
    static UntypedValue* lockpick_target(PlayerbotAI* botAI) { return new LockpickTargetValue(botAI); }
    /// Makes the value "combat order".
    static UntypedValue* combat_order(PlayerbotAI* botAI) { return new CombatOrderValue(botAI); }
    /// Makes the value "quest reward".
    static UntypedValue* quest_reward(PlayerbotAI* botAI) { return new QuestRewardValue(botAI); }
    /// Makes the value "pet autocast".
    static UntypedValue* pet_autocast(PlayerbotAI* botAI) { return new PetAutocastValue(botAI); }
    /// Makes the value "pet dismissed".
    static UntypedValue* pet_dismissed(PlayerbotAI* botAI) { return new PetDismissedValue(botAI); }
    /// Makes the value "boost target".
    static UntypedValue* boost_target(PlayerbotAI* botAI) { return new SpellTargetsValue(botAI, "boost target"); }
    /// Makes the value "revive target".
    static UntypedValue* revive_target(PlayerbotAI* botAI) { return new SpellTargetsValue(botAI, "revive target"); }
    /// Makes the value "buff target".
    static UntypedValue* buff_target(PlayerbotAI* botAI) { return new SpellTargetsValue(botAI, "buff target"); }
    /// Makes the value "follow target".
    static UntypedValue* follow_target(PlayerbotAI* botAI) { return new FollowTargetValue(botAI); }
    /// Makes the value "loot strategy".
    static UntypedValue* loot_strategy(PlayerbotAI* botAI) { return new LootStrategyValue(botAI); }

    /// Makes the value "attacker count".
    static UntypedValue* attacker_count(PlayerbotAI* botAI) { return new AttackerCountValue(botAI); }
    /// Makes the value "my attacker count".
    static UntypedValue* my_attacker_count(PlayerbotAI* botAI) { return new MyAttackerCountValue(botAI); }
    /// Makes the value "has aggro".
    static UntypedValue* has_aggro(PlayerbotAI* botAI) { return new HasAggroValue(botAI); }
    /// Makes the value "mounted".
    static UntypedValue* mounted(PlayerbotAI* botAI) { return new IsMountedValue(botAI); }
    /// Makes the value "health".
    static UntypedValue* health(PlayerbotAI* botAI) { return new HealthValue(botAI); }
    /// Makes the value "rage".
    static UntypedValue* rage(PlayerbotAI* botAI) { return new RageValue(botAI); }
    /// Makes the value "energy".
    static UntypedValue* energy(PlayerbotAI* botAI) { return new EnergyValue(botAI); }
    /// Makes the value "mana".
    static UntypedValue* mana(PlayerbotAI* botAI) { return new ManaValue(botAI); }
    /// Makes the value "combo".
    static UntypedValue* combo(PlayerbotAI* botAI) { return new ComboPointsValue(botAI); }
    /// Makes the value "dead".
    static UntypedValue* dead(PlayerbotAI* botAI) { return new IsDeadValue(botAI); }
    /// Makes the value "pet happy".
    static UntypedValue* pet_happy(PlayerbotAI* botAI) { return new PetIsHappyValue(botAI); }
    /// Makes the value "pet dead".
    static UntypedValue* pet_dead(PlayerbotAI* botAI) { return new PetIsDeadValue(botAI); }
    /// Makes the value "has mana".
    static UntypedValue* has_mana(PlayerbotAI* botAI) { return new HasManaValue(botAI); }
    /// Makes the value "nearest game objects".
    static UntypedValue* nearest_game_objects(PlayerbotAI* botAI) { return new NearestGameObjects(botAI); }
    /// Makes the value "nearest game objects no los".
    static UntypedValue* nearest_game_objects_no_los(PlayerbotAI* botAI)
    {
        return new NearestGameObjects(botAI, sPlayerbotAIConfig.SightDistance, true);
    }
    /// Makes the value "closest game objects".
    static UntypedValue* closest_game_objects(PlayerbotAI* botAI)
    {
        return new NearestGameObjects(botAI, INTERACTION_DISTANCE);
    }
    /// Makes the value "log level".
    static UntypedValue* log_level(PlayerbotAI* botAI) { return new LogLevelValue(botAI); }
    /// Makes the value "nearest npcs".
    static UntypedValue* nearest_npcs(PlayerbotAI* botAI) { return new NearestNpcsValue(botAI); }
    /// Makes the value "nearest hostile npcs".
    static UntypedValue* nearest_hostile_npcs(PlayerbotAI* botAI) { return new NearestHostileNpcsValue(botAI); }
    /// Makes the value "nearest vehicles".
    static UntypedValue* nearest_vehicles(PlayerbotAI* botAI) { return new NearestVehiclesValue(botAI); }
    /// Makes the value "nearest vehicles far".
    static UntypedValue* nearest_vehicles_far(PlayerbotAI* botAI) { return new NearestVehiclesValue(botAI, 200.0f); }
    /// Makes the value "nearest friendly players".
    static UntypedValue* nearest_friendly_players(PlayerbotAI* botAI) { return new NearestFriendlyPlayersValue(botAI); }
    /// Makes the value "bots to help".
    static UntypedValue* bots_to_help(PlayerbotAI* botAI) { return new BotsToHelpValue(botAI); }
    /// Makes the value "players to buff".
    static UntypedValue* players_to_buff(PlayerbotAI* botAI) { return new PlayersToBuffValue(botAI); }
    /// Makes the value "closest friendly players".
    static UntypedValue* closest_friendly_players(PlayerbotAI* botAI)
    {
        return new NearestFriendlyPlayersValue(botAI, INTERACTION_DISTANCE);
    }
    /// Makes the value "nearest enemy players".
    static UntypedValue* nearest_enemy_players(PlayerbotAI* botAI) { return new NearestEnemyPlayersValue(botAI); }
    /// Makes the value "nearest stealthed unit".
    static UntypedValue* nearest_stealthed_unit(PlayerbotAI* botAI) { return new NearestStealthedUnitValue(botAI); }
    /// Makes the value "nearest corpses".
    static UntypedValue* nearest_corpses(PlayerbotAI* botAI) { return new NearestCorpsesValue(botAI); }
    /// Makes the value "possible new rpg targets".
    static UntypedValue* possible_new_rpg_targets(PlayerbotAI* botAI) { return new PossibleNewRpgTargetsValue(botAI); }
    /// Makes the value "possible new rpg game objects".
    static UntypedValue* possible_new_rpg_game_objects(PlayerbotAI* botAI)
    {
        return new PossibleNewRpgGameObjectsValue(botAI);
    }
    /// Makes the value "new rpg quest giver".
    static UntypedValue* new_rpg_quest_giver(PlayerbotAI* botAI) { return new NewRpgQuestGiverValue(botAI); }
    /// Makes the value "possible targets".
    static UntypedValue* possible_targets(PlayerbotAI* botAI) { return new PossibleTargetsValue(botAI); }
    /// Makes the value "possible triggers".
    static UntypedValue* possible_triggers(PlayerbotAI* botAI) { return new PossibleTriggersValue(botAI); }
    /// Makes the value "possible targets no los".
    static UntypedValue* possible_targets_no_los(PlayerbotAI* botAI)
    {
        return new PossibleTargetsValue(botAI, "possible targets", sPlayerbotAIConfig.SightDistance, true);
    }
    /// Makes the value "possible adds".
    static UntypedValue* possible_adds(PlayerbotAI* botAI) { return new PossibleAddsValue(botAI); }
    /// Makes the value "prioritized targets".
    static UntypedValue* prioritized_targets(PlayerbotAI* botAI) { return new PrioritizedTargetsValue(botAI); }
    /// Makes the value "all targets".
    static UntypedValue* all_targets(PlayerbotAI* botAI) { return new AllTargetsValue(botAI); }
    /// Makes the value "party member without aura".
    static UntypedValue* party_member_without_aura(PlayerbotAI* botAI)
    {
        return new PartyMemberWithoutAuraValue(botAI);
    }
    /// Makes the value "attacker without aura".
    static UntypedValue* attacker_without_aura(PlayerbotAI* botAI) { return new AttackerWithoutAuraTargetValue(botAI); }
    /// Makes the value "melee attacker without aura".
    static UntypedValue* melee_attacker_without_aura(PlayerbotAI* botAI)
    {
        return new MeleeAttackerWithoutAuraTargetValue(botAI);
    }
    /// Makes the value "party member to heal".
    static UntypedValue* party_member_to_heal(PlayerbotAI* botAI) { return new PartyMemberToHeal(botAI); }
    /// Makes the value "party member for totem".
    static UntypedValue* party_member_for_totem(PlayerbotAI* botAI) { return new PartyMemberForTotemValue(botAI); }
    /// Makes the value "party member to shield".
    static UntypedValue* party_member_to_shield(PlayerbotAI* botAI) { return new PartyMemberToShield(botAI); }
    /// Makes the value "healer low mana".
    static UntypedValue* healer_low_mana(PlayerbotAI* botAI) { return new HealerLowMana(botAI); }
    /// Makes the value "party member to resurrect".
    static UntypedValue* party_member_to_resurrect(PlayerbotAI* botAI) { return new PartyMemberToResurrect(botAI); }
    /// Makes the value "party member to dispel".
    static UntypedValue* party_member_to_dispel(PlayerbotAI* botAI) { return new PartyMemberToDispel(botAI); }
    /// Makes the value "party member to protect".
    static UntypedValue* party_member_to_protect(PlayerbotAI* botAI) { return new PartyMemberToProtect(botAI); }
    /// Makes the value "party member or tank to protect".
    static UntypedValue* party_member_or_tank_to_protect(PlayerbotAI* botAI)
    {
        return new PartyMemberOrTankToProtect(botAI);
    }
    /// Makes the value "party member snared target".
    static UntypedValue* party_member_snared_target(PlayerbotAI* botAI)
    {
        return new PartyMemberSnaredTargetValue(botAI);
    }
    /// Makes the value "current target".
    static UntypedValue* current_target(PlayerbotAI* botAI) { return new CurrentTargetValue(botAI); }
    /// Makes the value "old target".
    static UntypedValue* old_target(PlayerbotAI* botAI) { return new CurrentTargetValue(botAI); }
    /// Makes the value "self target".
    static UntypedValue* self_target(PlayerbotAI* botAI) { return new SelfTargetValue(botAI); }
    /// Makes the value "group leader".
    static UntypedValue* group_leader(PlayerbotAI* botAI) { return new GroupLeaderValue(botAI); }
    /// Makes the value "line target".
    static UntypedValue* line_target(PlayerbotAI* botAI) { return new LineTargetValue(botAI); }
    /// Makes the value "tank target".
    static UntypedValue* tank_target(PlayerbotAI* botAI) { return new TankTargetValue(botAI); }
    /// Makes the value "dps target".
    static UntypedValue* dps_target(PlayerbotAI* botAI) { return new DpsTargetValue(botAI); }
    /// Makes the value "dps aoe target".
    static UntypedValue* dps_aoe_target(PlayerbotAI* botAI) { return new DpsAoeTargetValue(botAI); }
    /// Makes the value "least hp target".
    static UntypedValue* least_hp_target(PlayerbotAI* botAI) { return new LeastHpTargetValue(botAI); }
    /// Makes the value "enemy player target".
    static UntypedValue* enemy_player_target(PlayerbotAI* botAI) { return new EnemyPlayerValue(botAI); }
    /// Makes the value "cc target".
    static UntypedValue* cc_target(PlayerbotAI* botAI) { return new CcTargetValue(botAI); }
    /// Makes the value "current cc target".
    static UntypedValue* current_cc_target(PlayerbotAI* botAI) { return new CurrentCcTargetValue(botAI); }
    /// Makes the value "pet target".
    static UntypedValue* pet_target(PlayerbotAI* botAI) { return new PetTargetValue(botAI); }
    /// Makes the value "grind target".
    static UntypedValue* grind_target(PlayerbotAI* botAI) { return new GrindTargetValue(botAI); }
    /// Makes the value "aggressive target".
    static UntypedValue* aggressive_target(PlayerbotAI* botAI) { return new AggressiveTargetValue(botAI); }
    /// Makes the value "rti target".
    static UntypedValue* rti_target(PlayerbotAI* botAI) { return new RtiTargetValue(botAI); }
    /// Makes the value "rti cc target".
    static UntypedValue* rti_cc_target(PlayerbotAI* botAI) { return new RtiCcTargetValue(botAI); }
    /// Makes the value "duel target".
    static UntypedValue* duel_target(PlayerbotAI* botAI) { return new DuelTargetValue(botAI); }
    /// Makes the value "has totem".
    static UntypedValue* has_totem(PlayerbotAI* botAI) { return new HasTotemValue(botAI); }
    /// Makes the value "threat".
    static UntypedValue* threat(PlayerbotAI* botAI) { return new ThreatValue(botAI); }
    /// Makes the value "combat".
    static UntypedValue* combat(PlayerbotAI* botAI) { return new IsInCombatValue(botAI); }
    /// Makes the value "lfg proposal".
    static UntypedValue* lfg_proposal(PlayerbotAI* botAI) { return new LfgProposalValue(botAI); }
    /// Makes the value "bag space".
    static UntypedValue* bag_space(PlayerbotAI* botAI) { return new BagSpaceValue(botAI); }
    /// Makes the value "bank space".
    static UntypedValue* bank_space(PlayerbotAI* botAI) { return new BankSpaceValue(botAI); }
    /// Makes the value "durability".
    static UntypedValue* durability(PlayerbotAI* botAI) { return new DurabilityValue(botAI); }
    /// Makes the value "lowest durability".
    static UntypedValue* lowest_durability(PlayerbotAI* botAI) { return new LowestDurabilityValue(botAI); }
    /// Makes the value "max repair cost".
    static UntypedValue* max_repair_cost(PlayerbotAI* botAI) { return new MaxGearRepairCostValue(botAI); }
    /// Makes the value "min repair cost".
    static UntypedValue* min_repair_cost(PlayerbotAI* botAI) { return new MinRepairCostValue(botAI); }
    /// Makes the value "repair cost".
    static UntypedValue* repair_cost(PlayerbotAI* botAI) { return new RepairCostValue(botAI); }
    /// Makes the value "train cost".
    static UntypedValue* train_cost(PlayerbotAI* botAI) { return new TrainCostValue(botAI); }
    /// Makes the value "enemy healer target".
    static UntypedValue* enemy_healer_target(PlayerbotAI* botAI) { return new EnemyHealerTargetValue(botAI); }
    /// Makes the value "snare target".
    static UntypedValue* snare_target(PlayerbotAI* botAI) { return new SnareTargetValue(botAI); }
    /// Makes the value "speed".
    static UntypedValue* speed(PlayerbotAI* botAI) { return new SpeedValue(botAI); }
    /// Makes the value "last said".
    static UntypedValue* last_said(PlayerbotAI* botAI) { return new LastSaidValue(botAI); }
    /// Makes the value "last emote".
    static UntypedValue* last_emote(PlayerbotAI* botAI) { return new LastEmoteValue(botAI); }
    /// Makes the value "aoe count".
    static UntypedValue* aoe_count(PlayerbotAI* botAI) { return new AoeCountValue(botAI); }
    /// Makes the value "aoe position".
    static UntypedValue* aoe_position(PlayerbotAI* botAI) { return new AoePositionValue(botAI); }
    /// Makes the value "outfit list".
    static UntypedValue* outfit_list_value(PlayerbotAI* botAI) { return new OutfitListValue(botAI); }
    /// Makes the value "random bot update".
    static UntypedValue* random_bot_update_value(PlayerbotAI* botAI) { return new RandomBotUpdateValue(botAI); }
    /// Makes the value "nearest non bot players".
    static UntypedValue* nearest_non_bot_players(PlayerbotAI* botAI) { return new NearestNonBotPlayersValue(botAI); }
    /// Makes the value "skip spells list".
    static UntypedValue* skip_spells_list_value(PlayerbotAI* botAI) { return new SkipSpellsListValue(botAI); }
    /// Makes the value "talk target".
    static UntypedValue* talk_target(PlayerbotAI* botAI) { return new TalkTargetValue(botAI); }
    /// Makes the value "pull target".
    static UntypedValue* pull_target(PlayerbotAI* botAI) { return new PullTargetValue(botAI); }
    /// Makes the value "pull strategy target".
    static UntypedValue* pull_strategy_target(PlayerbotAI* botAI) { return new PullStrategyTargetValue(botAI); }
    /// Makes the value "focus heal targets".
    static UntypedValue* focus_heal_targets(PlayerbotAI* botAI) { return new FocusHealTargetValue(botAI); }

    /// Makes the value "bg role".
    static UntypedValue* bg_role(PlayerbotAI* botAI) { return new BgRoleValue(botAI); }
    /// Makes the value "wsg route".
    static UntypedValue* wsg_route(PlayerbotAI* botAI) { return new WsgRouteStateValue(botAI); }
    /// Makes the value "ab objective".
    static UntypedValue* ab_objective(PlayerbotAI* botAI) { return new AbObjectiveValue(botAI); }
    /// Makes the value "wsg team assignment".
    static UntypedValue* wsg_team_assignment(PlayerbotAI* botAI) { return new WsgTeamAssignmentValue(botAI); }
    /// Makes the value "wsg support target".
    static UntypedValue* wsg_support_target(PlayerbotAI* botAI) { return new WsgSupportTargetValue(botAI); }
    /// Makes the value "wsg follow carrier".
    static UntypedValue* wsg_follow_carrier(PlayerbotAI* botAI)
    {
        return new ManualSetValue<ObjectGuid>(botAI, ObjectGuid::Empty, "wsg follow carrier");
    }
    /// Makes the value "arena type".
    static UntypedValue* arena_type(PlayerbotAI* botAI) { return new ArenaTypeValue(botAI); }
    /// Makes the value "bg type".
    static UntypedValue* bg_type(PlayerbotAI* botAI) { return new BgTypeValue(botAI); }
    /// Makes the value "team flag carrier".
    static UntypedValue* team_fc(PlayerbotAI* botAI) { return new FlagCarrierValue(botAI, true, true); }
    /// Makes the value "enemy flag carrier".
    static UntypedValue* enemy_fc(PlayerbotAI* botAI) { return new FlagCarrierValue(botAI, false, true); }

    /// Makes the value "last long move".
    static UntypedValue* last_long_move(PlayerbotAI* botAI) { return new LastLongMoveValue(botAI); }
    /// Makes the value "home bind".
    static UntypedValue* home_bind(PlayerbotAI* botAI) { return new HomeBindValue(botAI); }

    /// Makes the value "free quest log slots".
    static UntypedValue* free_quest_log_slots(PlayerbotAI* botAI) { return new FreeQuestLogSlotValue(botAI); }

    /// Makes the value "money needed for".
    static UntypedValue* money_needed_for(PlayerbotAI* botAI) { return new MoneyNeededForValue(botAI); }
    /// Makes the value "total money needed for".
    static UntypedValue* total_money_needed_for(PlayerbotAI* botAI) { return new TotalMoneyNeededForValue(botAI); }
    /// Makes the value "free money for".
    static UntypedValue* free_money_for(PlayerbotAI* botAI) { return new FreeMoneyForValue(botAI); }
    /// Makes the value "should get money".
    static UntypedValue* should_get_money(PlayerbotAI* botAI) { return new ShouldGetMoneyValue(botAI); }

    /// Makes the value "can move around".
    static UntypedValue* can_move_around(PlayerbotAI* botAI) { return new CanMoveAroundValue(botAI); }
    /// Makes the value "should repair".
    static UntypedValue* should_repair(PlayerbotAI* botAI) { return new ShouldRepairValue(botAI); }
    /// Makes the value "can repair".
    static UntypedValue* can_repair(PlayerbotAI* botAI) { return new CanRepairValue(botAI); }
    /// Makes the value "should sell".
    static UntypedValue* should_sell(PlayerbotAI* botAI) { return new ShouldSellValue(botAI); }
    /// Makes the value "can sell".
    static UntypedValue* can_sell(PlayerbotAI* botAI) { return new CanSellValue(botAI); }
    /// Makes the value "bank full".
    static UntypedValue* bank_full(PlayerbotAI* botAI) { return new BankFullValue(botAI); }
    /// Makes the value "should ah sell".
    static UntypedValue* should_ah_sell(PlayerbotAI* botAI) { return new ShouldAHSellValue(botAI); }
    /// Makes the value "can ah sell".
    static UntypedValue* can_ah_sell(PlayerbotAI* botAI) { return new CanAHSellValue(botAI); }
    /// Makes the value "should bank deposit".
    static UntypedValue* should_bank_deposit(PlayerbotAI* botAI) { return new ShouldBankDepositValue(botAI); }
    /// Makes the value "should bank withdraw".
    static UntypedValue* should_bank_withdraw(PlayerbotAI* botAI) { return new ShouldBankWithdrawValue(botAI); }
    /// Makes the value "should get mail".
    static UntypedValue* should_get_mail(PlayerbotAI* botAI) { return new ShouldGetMailValue(botAI); }
    /// Makes the value "has all money for".
    static UntypedValue* has_all_money_for(PlayerbotAI* botAI) { return new HasAllMoneyForValue(botAI); }
    /// Makes the value "can get mail".
    static UntypedValue* can_get_mail(PlayerbotAI* botAI) { return new CanGetMailValue(botAI); }
    /// Makes the value "can train".
    static UntypedValue* can_train(PlayerbotAI* botAI) { return new CanTrainValue(botAI); }
    /// Makes the value "can fight equal".
    static UntypedValue* can_fight_equal(PlayerbotAI* botAI) { return new CanFightEqualValue(botAI); }
    /// Makes the value "can fight elite".
    static UntypedValue* can_fight_elite(PlayerbotAI* botAI) { return new CanFightEliteValue(botAI); }
    /// Makes the value "can fight boss".
    static UntypedValue* can_fight_boss(PlayerbotAI* botAI) { return new CanFightBossValue(botAI); }

    /// Makes the value "death count".
    static UntypedValue* death_count(PlayerbotAI* botAI) { return new DeathCountValue(botAI); }
    /// Makes the value "should spirit healer".
    static UntypedValue* should_spirit_healer(PlayerbotAI* botAI) { return new ShouldSpiritHealerValue(botAI); }
    /// Makes the value "manual bool".
    static UntypedValue* manual_bool(PlayerbotAI* botAI) { return new BoolManualSetValue(botAI); }

    /// Makes the value "group members".
    static UntypedValue* group_members(PlayerbotAI* botAI) { return new GroupMembersValue(botAI); }
    /// Makes the value "following party".
    static UntypedValue* following_party(PlayerbotAI* botAI) { return new IsFollowingPartyValue(botAI); }
    /// Makes the value "and".
    static UntypedValue* and_value(PlayerbotAI* botAI) { return new BoolANDValue(botAI); }
    /// Makes the value "group and".
    static UntypedValue* group_and(PlayerbotAI* botAI) { return new GroupBoolANDValue(botAI); }
    /// Makes the value "group or".
    static UntypedValue* group_or(PlayerbotAI* botAI) { return new GroupBoolORValue(botAI); }
    /// Makes the value "group ready".
    static UntypedValue* group_ready(PlayerbotAI* botAI) { return new GroupReadyValue(botAI); }

    /// Makes the value "petition signs".
    static UntypedValue* petition_signs(PlayerbotAI* botAI) { return new PetitionSignsValue(botAI); }

    /// Makes the value "experience".
    static UntypedValue* experience(PlayerbotAI* botAI) { return new ExperienceValue(botAI); }
    /// Makes the value "progress".
    static UntypedValue* progress(PlayerbotAI* botAI) { return new ProgressValue(botAI); }

    /// Makes the value "see spell location".
    static UntypedValue* see_spell_location(PlayerbotAI* botAI) { return new SeeSpellLocationValue(botAI); }
    /// Makes the value "RTSC selected".
    static UntypedValue* RTSC_selected(PlayerbotAI* botAI) { return new RTSCSelectedValue(botAI); }
    /// Makes the value "RTSC next spell action".
    static UntypedValue* RTSC_next_spell_action(PlayerbotAI* botAI) { return new RTSCNextSpellActionValue(botAI); }
    /// Makes the value "RTSC saved location".
    static UntypedValue* RTSC_saved_location(PlayerbotAI* botAI) { return new RTSCSavedLocationValue(botAI); }

    /// Makes the value "has area debuff".
    static UntypedValue* has_area_debuff(PlayerbotAI* botAI) { return new HasAreaDebuffValue(botAI); }

    /// Makes the value "main tank".
    static UntypedValue* main_tank(PlayerbotAI* botAI) { return new PartyMemberMainTankValue(botAI); }
    /// Makes the value "find target".
    static UntypedValue* find_target(PlayerbotAI* botAI) { return new FindTargetValue(botAI); }
    /// Makes the value "boss target".
    static UntypedValue* boss_target(PlayerbotAI* botAI) { return new BossTargetValue(botAI); }
    /// Makes the value "nearest triggers".
    static UntypedValue* nearest_triggers(PlayerbotAI* botAI) { return new NearestTriggersValue(botAI); }
    /// Makes the value "neglect threat".
    static UntypedValue* neglect_threat(PlayerbotAI* botAI) { return new NeglectThreatResetValue(botAI); }
    /// Makes the value "estimated group dps".
    static UntypedValue* expected_group_dps(PlayerbotAI* botAI) { return new EstimatedGroupDpsValue(botAI); }
    /// Makes the value "area debuff".
    static UntypedValue* area_debuff(PlayerbotAI* botAI) { return new AreaDebuffValue(botAI); }
    /// Makes the value "ring cast".
    static UntypedValue* ring_cast(PlayerbotAI* botAI) { return new RingCastValue(botAI); }
    /// Makes the value "hazards".
    static UntypedValue* hazards(PlayerbotAI* botAI) { return new HazardsValue(botAI); }
    /// Makes the value "nearest trap with damage".
    static UntypedValue* nearest_trap_with_damange(PlayerbotAI* botAI) { return new NearestTrapWithDamageValue(botAI); }
    /// Makes the value "disperse distance".
    static UntypedValue* disperse_distance(PlayerbotAI* botAI) { return new DisperseDistanceValue(botAI); }
    /// Makes the value "recently flee info".
    static UntypedValue* recently_flee_info(PlayerbotAI* botAI) { return new RecentlyFleeInfo(botAI); }
    /// Makes the value "can join fishing".
    static UntypedValue* can_join_fishing(PlayerbotAI* botAI) { return new CanJoinFishingValue(botAI); }
    /// Makes the value "can fish".
    static UntypedValue* can_fish(PlayerbotAI* botAI) { return new CanFishValue(botAI); }
    /// Makes the value "can open fishing bobber".
    static UntypedValue* can_open_fishing_bobber(PlayerbotAI* botAI) { return new CanOpenFishingBobberValue(botAI); }
    /// Makes the value "done fishing".
    static UntypedValue* done_fishing(PlayerbotAI* botAI) { return new DoneFishingValue(botAI); }
    /// Makes the value "fish spot".
    static UntypedValue* fish_spot(PlayerbotAI* botAI) { return new FishSpotValue(botAI); }
    /// Makes the value "fish spot with player".
    static UntypedValue* fish_spot_with_player(PlayerbotAI* botAI) { return new FishSpotWithPlayerValue(botAI); }
    /// Makes the value "fish spot failed".
    static UntypedValue* fish_spot_failed(PlayerbotAI* botAI) { return new FishSpotFailedValue(botAI); }
    /// Makes the value "fishing weapons".
    static UntypedValue* fishing_weapons(PlayerbotAI* botAI) { return new FishingWeaponsValue(botAI); }
    /// Makes the value "custom_glyphs".
    static UntypedValue* custom_glyphs(PlayerbotAI* botAI)
    {
        return new ManualSetValue<bool>(botAI, false, "custom_glyphs");
    }
    /// Makes the value "wait for attack time".
    static UntypedValue* wait_for_attack_time(PlayerbotAI* botAI) { return new WaitForAttackTimeValue(botAI); }
    /// Makes the value "combat start time".
    static UntypedValue* combat_start_time(PlayerbotAI* botAI) { return new CombatStartTimeValue(botAI); }
};

#endif
