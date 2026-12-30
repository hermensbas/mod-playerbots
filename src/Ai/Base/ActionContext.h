/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_ACTIONCONTEXT_H
#define PLAYERBOTS_ACTIONCONTEXT_H

#include "AddLootAction.h"
#include "AttackAction.h"
#include "AuctionBuyAction.h"
#include "AuctionSellAction.h"
#include "AutoMaintenanceOnLevelupAction.h"
#include "BattleGroundJoinAction.h"
#include "BattleGroundTactics.h"
#include "BotStateActions.h"
#include "BuyAction.h"
#include "CancelChannelAction.h"
#include "CastCustomSpellAction.h"
#include "ChangeStrategyAction.h"
#include "ChangeTalentsAction.h"
#include "CheckMailAction.h"
#include "CheckValuesAction.h"
#include "ChooseTargetActions.h"
#include "CombatItemActions.h"
#include "CraftRandomItemAction.h"
#include "DelayAction.h"
#include "DestroyItemAction.h"
#include "DropQuestAction.h"
#include "EmoteAction.h"
#include "FetchActions.h"
#include "FishAction.h"
#include "FollowActions.h"
#include "FoodActions.h"
#include "GenericSpellActions.h"
#include "GiveItemAction.h"
#include "GlyphActions.h"
#include "GreetAction.h"
#include "GroupRitualActions.h"
#include "GuildAcceptAction.h"
#include "GuildCreateActions.h"
#include "GuildManagementActions.h"
#include "HelpOthersActions.h"
#include "ImbueAction.h"
#include "InviteToGroupAction.h"
#include "LeaveGroupAction.h"
#include "LootAction.h"
#include "LootRollAction.h"
#include "MovementActions.h"
#include "NewRpgAction.h"
#include "NewRpgDoGather.h"
#include "NewRpgDoQuest.h"
#include "NewRpgGoInnOrVillage.h"
#include "NewRpgGoCity.h"
#include "NewRpgGoExplore.h"
#include "NewRpgGoFish.h"
#include "NewRpgGuild.h"
#include "GuildOrderActions.h"
#include "NewRpgGoGrind.h"
#include "NewRpgGoOutdoorPvp.h"
#include "NewRpgGoTravelFlight.h"
#include "NewRpgDoWanderNpc.h"
#include "NewRpgDoGrindNear.h"
#include "OpenItemAction.h"
#include "OutfitAction.h"
#include "PetsAction.h"
#include "PositionAction.h"
#include "ProcessItemAction.h"
#include "PullActions.h"
#include "RandomBotUpdateAction.h"
#include "ReachTargetActions.h"
#include "ReleaseSpiritAction.h"
#include "RemoveAuraAction.h"
#include "ResetAiAction.h"
#include "ResetInstancesAction.h"
#include "RevealGatheringItemAction.h"
#include "RtiAction.h"
#include "SayAction.h"
#include "SetAvoidAreaAction.h"
#include "ShareQuestAction.h"
#include "SpellTargetsActions.h"
#include "StartDuelAction.h"
#include "StayActions.h"
#include "SuggestWhatToDoAction.h"
#include "UnstuckAction.h"
#include "UseItemAction.h"
#include "UseLightwellAction.h"
#include "UseQuestItemAction.h"
#include "VehicleActions.h"
#include "WaitForAttackAction.h"
#include "WorldBuffAction.h"
#include "XpGainAction.h"

class PlayerbotAI;

class ActionContext : public NamedObjectContext<Action>
{
public:
    ActionContext()
    {
        creators["cast on chosen member"] = &ActionContext::cast_on_chosen_member;
        creators["mark rti"] = &ActionContext::mark_rti;
        creators["set return position"] = &ActionContext::set_return_position;
        creators["move out of collision"] = &ActionContext::move_out_of_collision;
        creators["move random"] = &ActionContext::move_random;
        creators["attack"] = &ActionContext::melee;
        creators["melee"] = &ActionContext::melee;
        creators["reach spell"] = &ActionContext::ReachSpell;
        creators["reach melee"] = &ActionContext::ReachMelee;
        creators["reach party member to heal"] = &ActionContext::reach_party_member_to_heal;
        creators["reach party member to buff"] = &ActionContext::reach_party_member_to_buff;
        creators["reach party member for totem"] = &ActionContext::reach_party_member_for_totem;
        creators["reach party member to resurrect"] = &ActionContext::reach_party_member_to_resurrect;
        creators["flee"] = &ActionContext::flee;
        creators["flee with pet"] = &ActionContext::flee_with_pet;
        creators["flee from enemies"] = &ActionContext::flee_from_enemies;
        creators["avoid aoe"] = &ActionContext::avoid_aoe;
        creators["wake on combat start"] = &ActionContext::wake_on_combat_start;
        creators["combat formation move"] = &ActionContext::combat_formation_move;
        creators["tank face"] = &ActionContext::tank_face;
        creators["rear flank"] = &ActionContext::rear_flank;
        creators["disperse set"] = &ActionContext::disperse_set;
        creators["gift of the naaru"] = &ActionContext::gift_of_the_naaru;
        creators["cannibalize"] = &ActionContext::cannibalize;
        creators["shoot"] = &ActionContext::shoot;
        creators["lifeblood"] = &ActionContext::lifeblood;
        creators["arcane torrent"] = &ActionContext::arcane_torrent;
        creators["pull my target"] = &ActionContext::pull_my_target;
        creators["pull rti target"] = &ActionContext::pull_rti_target;
        creators["pull start"] = &ActionContext::pull_start;
        creators["pull action"] = &ActionContext::pull_action;
        creators["pull end"] = &ActionContext::pull_end;
        creators["return to pull position"] = &ActionContext::return_to_pull_position;
        creators["reach pull"] = &ActionContext::reach_pull;
        creators["end pull"] = &ActionContext::end_pull;
        creators["healthstone"] = &ActionContext::healthstone;
        creators["healing potion"] = &ActionContext::healing_potion;
        creators["use bandage"] = &ActionContext::use_bandage;
        creators["mana potion"] = &ActionContext::mana_potion;
        creators["use lightwell"] = &ActionContext::use_lightwell;
        creators["join group ritual"] = &ActionContext::join_group_ritual;
        creators["use group ritual"] = &ActionContext::use_group_ritual;
        creators["armor potion"] = &ActionContext::armor_potion;
        creators["free action potion"] = &ActionContext::free_action_potion;
        creators["dark rune"] = &ActionContext::dark_rune;
        creators["anti-venom"] = &ActionContext::anti_venom;
        creators["throw bomb"] = &ActionContext::throw_bomb;
        creators["throw grenade"] = &ActionContext::throw_grenade;
        creators["sapper charge"] = &ActionContext::sapper_charge;
        creators["eat"] = &ActionContext::eat;
        creators["drink"] = &ActionContext::drink;
        creators["tank assist"] = &ActionContext::tank_assist;
        creators["dps assist"] = &ActionContext::dps_assist;
        creators["dps aoe"] = &ActionContext::dps_aoe;
        creators["attack rti target"] = &ActionContext::attack_rti_target;
        creators["loot"] = &ActionContext::loot;
        creators["add loot"] = &ActionContext::add_loot;
        creators["add gathering loot"] = &ActionContext::add_gathering_loot;
        creators["add all loot"] = &ActionContext::add_all_loot;
        creators["release loot"] = &ActionContext::release_loot;
        creators["shoot"] = &ActionContext::shoot;
        creators["follow"] = &ActionContext::follow;
        creators["stop follow"] = &ActionContext::stop_follow;
        creators["move from group"] = &ActionContext::move_from_group;
        creators["runaway"] = &ActionContext::runaway;
        creators["stay"] = &ActionContext::stay;
        creators["sit"] = &ActionContext::sit;
        creators["aggressive target"] = &ActionContext::aggressive_target;
        creators["attack anything"] = &ActionContext::attack_anything;
        creators["attack least hp target"] = &ActionContext::attack_least_hp_target;
        creators["attack enemy player"] = &ActionContext::attack_enemy_player;
        creators["emote"] = &ActionContext::emote;
        creators["talk"] = &ActionContext::talk;
        creators["suggest what to do"] = &ActionContext::suggest_what_to_do;
        creators["suggest trade"] = &ActionContext::suggest_trade;
        creators["suggest dungeon"] = &ActionContext::suggest_dungeon;
        creators["return"] = &ActionContext::_return;
        creators["move to loot"] = &ActionContext::move_to_loot;
        creators["open loot"] = &ActionContext::open_loot;
        creators["guard"] = &ActionContext::guard;
        creators["return to stay position"] = &ActionContext::return_to_stay_position;
        creators["move out of enemy contact"] = &ActionContext::move_out_of_enemy_contact;
        creators["set facing"] = &ActionContext::set_facing;
        creators["set behind"] = &ActionContext::set_behind;
        creators["attack duel opponent"] = &ActionContext::attack_duel_opponent;
        creators["drop target"] = &ActionContext::drop_target;
        creators["check mail"] = &ActionContext::check_mail;
        creators["say"] = &ActionContext::say;
        creators["reveal gathering item"] = &ActionContext::reveal_gathering_item;
        creators["outfit"] = &ActionContext::outfit;
        creators["random bot update"] = &ActionContext::random_bot_update;
        creators["delay"] = &ActionContext::delay;
        creators["greet"] = &ActionContext::greet;
        creators["check values"] = &ActionContext::check_values;
        creators["set avoid area"] = &ActionContext::set_avoid_area;
        creators["ra"] = &ActionContext::ra;
        creators["apply poison"] = &ActionContext::apply_poison;
        creators["apply stone"] = &ActionContext::apply_stone;
        creators["apply oil"] = &ActionContext::apply_oil;
        creators["try emergency"] = &ActionContext::try_emergency;
        creators["give food"] = &ActionContext::give_food;
        creators["give water"] = &ActionContext::give_water;
        creators["mount"] = &ActionContext::mount;
        creators["war stomp"] = &ActionContext::war_stomp;
        creators["shadowmeld"] = &ActionContext::shadowmeld;
        creators["blood fury"] = &ActionContext::blood_fury;
        creators["berserking"] = &ActionContext::berserking;
        creators["every man for himself"] = &ActionContext::every_man_for_himself;
        creators["will of the forsaken"] = &ActionContext::will_of_the_forsaken;
        creators["stoneform"] = &ActionContext::stoneform;
        creators["escape artist"] = &ActionContext::escape_artist;
        creators["use trinket"] = &ActionContext::use_trinket;
        creators["use pvp trinket"] = &ActionContext::use_pvp_trinket;
        creators["auto talents"] = &ActionContext::auto_talents;
        creators["auto share quest"] = &ActionContext::auto_share_quest;
        creators["auto maintenance on levelup"] = &ActionContext::auto_maintenance_on_levelup;
        creators["xp gain"] = &ActionContext::xp_gain;
        creators["invite nearby"] = &ActionContext::invite_nearby;
        creators["invite guild"] = &ActionContext::invite_guild;
        creators["leave far away"] = &ActionContext::leave_far_away;
        creators["world buff"] = &ActionContext::world_buff;
        creators["hearthstone"] = &ActionContext::hearthstone;
        creators["unstuck"] = &ActionContext::unstuck;
        creators["drop standoff"] = &ActionContext::drop_standoff;
        creators["release stuck movement"] = &ActionContext::release_stuck_movement;
        creators["reset"] = &ActionContext::reset;
        creators["cast random spell"] = &ActionContext::cast_random_spell;
        creators["free bg join"] = &ActionContext::free_bg_join;
        creators["use random recipe"] = &ActionContext::use_random_recipe;
        creators["fetch object"] = &ActionContext::fetch_object;
        creators["use quest item"] = &ActionContext::use_quest_item;
        creators["auto set glyph"] = &ActionContext::auto_set_glyph;
        creators["open random item"] = &ActionContext::open_random_item;
        creators["use start quest item"] = &ActionContext::use_start_quest_item;
        creators["craft random item"] = &ActionContext::craft_random_item;
        creators["mill"] = &ActionContext::mill;
        creators["prospect"] = &ActionContext::prospect;
        creators["smart destroy item"] = &ActionContext::smart_destroy_item;
        creators["disenchant random item"] = &ActionContext::disenchant_random_item;
        creators["enchant random item"] = &ActionContext::enchant_random_item;
        creators["enchant for others"] = &ActionContext::enchant_for_others;
        creators["give useful item"] = &ActionContext::give_useful_item;
        creators["start duel"] = &ActionContext::start_duel;
        creators["reset instances"] = &ActionContext::reset_instances;
        creators["buy petition"] = &ActionContext::buy_petition;
        creators["offer petition"] = &ActionContext::offer_petition;
        creators["offer petition nearby"] = &ActionContext::offer_petition_nearby;
        creators["turn in petition"] = &ActionContext::turn_in_petition;
        creators["buy tabard"] = &ActionContext::buy_tabard;
        creators["guild manage nearby"] = &ActionContext::guild_manage_nearby;
        creators["clean quest log"] = &ActionContext::clean_quest_log;
        creators["move to fish"] = &ActionContext::move_to_fish;
        creators["fish"] = &ActionContext::fish;
        creators["use fishing bobber"] = &ActionContext::use_fishing_bobber;
        creators["put away fishing pole"] = &ActionContext::put_away_fishing_pole;
        creators["join fishing"] = &ActionContext::join_fishing;
        creators["roll"] = &ActionContext::roll_action;
        creators["cancel channel"] = &ActionContext::cancel_channel;

        // BG Tactics
        creators["bg tactics"] = &ActionContext::bg_tactics;
        creators["bg move to start"] = &ActionContext::bg_move_to_start;
        creators["bg reset objective force"] = &ActionContext::bg_reset_objective_force;
        creators["bg move to objective"] = &ActionContext::bg_move_to_objective;
        creators["bg select objective"] = &ActionContext::bg_select_objective;
        creators["bg check objective"] = &ActionContext::bg_check_objective;
        creators["bg refresh wsg objective"] = &ActionContext::bg_refresh_wsg_objective;
        creators["bg wsg route"] = &ActionContext::bg_wsg_route;
        creators["bg wsg approach"] = &ActionContext::bg_wsg_approach;
        creators["bg wsg corridor"] = &ActionContext::bg_wsg_corridor;
        creators["bg wsg direct"] = &ActionContext::bg_wsg_direct;
        creators["attack wsg support"] = &ActionContext::attack_wsg_support;
        creators["wsg regroup"] = &ActionContext::wsg_regroup;
        creators["bg attack fc"] = &ActionContext::bg_attack_fc;
        creators["bg protect fc"] = &ActionContext::bg_protect_fc;
        creators["bg use buff"] = &ActionContext::bg_use_buff;
        creators["battle standard"] = &ActionContext::battle_standard;
        creators["attack enemy flag carrier"] = &ActionContext::attack_enemy_fc;
        creators["bg check flag"] = &ActionContext::bg_check_flag;

        // Vehicles
        creators["enter vehicle"] = &ActionContext::enter_vehicle;
        creators["leave vehicle"] = &ActionContext::leave_vehicle;
        creators["hurl boulder"] = &ActionContext::hurl_boulder;
        creators["ram"] = &ActionContext::ram;
        creators["steam rush"] = &ActionContext::steam_rush;
        creators["steam blast"] = &ActionContext::steam_blast;
        creators["napalm"] = &ActionContext::napalm;
        creators["fire cannon"] = &ActionContext::fire_cannon;
        creators["incendiary rocket"] = &ActionContext::incendiary_rocket;
        creators["rocket blast"] = &ActionContext::rocket_blast;
        creators["blade salvo"] = &ActionContext::blade_salvo;
        creators["glaive throw"] = &ActionContext::glaive_throw;

        //Rpg
        creators["rpg mount anim"] = &ActionContext::rpg_mount_anim;

        creators["toggle pet spell"] = &ActionContext::toggle_pet_spell;
        creators["pet attack"] = &ActionContext::pet_attack;
        creators["set pet stance"] = &ActionContext::set_pet_stance;

        creators["new rpg status update"] = &ActionContext::new_rpg_status_update;
        creators["new rpg go grind"] = &ActionContext::new_rpg_go_grind;
        creators["new rpg go inn or village"] = &ActionContext::new_rpg_go_inn_or_village;
        creators["new rpg go city"] = &ActionContext::new_rpg_go_city;
        creators["new rpg go fish"] = &ActionContext::new_rpg_go_fish;
        creators["new rpg go explore"] = &ActionContext::new_rpg_go_explore;
        creators["new rpg guild meeting"] = &ActionContext::new_rpg_guild_meeting;
        creators["new rpg guild order"] = &ActionContext::new_rpg_guild_order;
        creators["guild craft order"] = &ActionContext::guild_craft_order;
        creators["guild share item"] = &ActionContext::guild_share_item;
        creators["guild accept quest order"] = &ActionContext::guild_accept_quest_order;
        creators["guild auction buy"] = &ActionContext::guild_auction_buy;
        creators["auction buy"] = &ActionContext::auction_buy;
        creators["auction sell"] = &ActionContext::auction_sell;
        creators["buy guild bank tab"] = &ActionContext::buy_guild_bank_tab;
        creators["new rpg do grind near"] = &ActionContext::new_rpg_do_grind_near;
        creators["new rpg do wander npc"] = &ActionContext::new_rpg_do_wander_npc;
        creators["new rpg do quest"] = &ActionContext::new_rpg_do_quest;
        creators["new rpg go travel flight"] = &ActionContext::new_rpg_go_travel_flight;
        creators["new rpg go outdoor pvp"] = &ActionContext::new_rpg_go_outdoor_pvp;
        creators["new rpg do gather"] = &ActionContext::new_rpg_do_gather;
        creators["wait for attack keep safe distance"] = &ActionContext::wait_for_attack_keep_safe_distance;
    }

private:
    static Action* cast_on_chosen_member(PlayerbotAI* botAI) { return new CastOnChosenMemberAction(botAI); }
    static Action* give_water(PlayerbotAI* botAI) { return new GiveWaterAction(botAI); }
    static Action* give_food(PlayerbotAI* botAI) { return new GiveFoodAction(botAI); }
    static Action* ra(PlayerbotAI* botAI) { return new RemoveAuraAction(botAI); }
    static Action* mark_rti(PlayerbotAI* botAI) { return new MarkRtiAction(botAI); }
    static Action* set_return_position(PlayerbotAI* botAI) { return new SetReturnPositionAction(botAI); }
    static Action* move_out_of_collision(PlayerbotAI* botAI) { return new MoveOutOfCollisionAction(botAI); }
    static Action* move_random(PlayerbotAI* botAI) { return new MoveRandomAction(botAI); }
    static Action* check_values(PlayerbotAI* botAI) { return new CheckValuesAction(botAI); }
    static Action* set_avoid_area(PlayerbotAI* botAI) { return new SetAvoidAreaAction(botAI); }
    static Action* greet(PlayerbotAI* botAI) { return new GreetAction(botAI); }
    static Action* check_mail(PlayerbotAI* botAI) { return new CheckMailAction(botAI); }
    static Action* drop_target(PlayerbotAI* botAI) { return new DropTargetAction(botAI); }
    static Action* attack_duel_opponent(PlayerbotAI* botAI) { return new AttackDuelOpponentAction(botAI); }
    static Action* guard(PlayerbotAI* botAI) { return new GuardAction(botAI); }
    static Action* return_to_stay_position(PlayerbotAI* botAI) { return new ReturnToStayPositionAction(botAI); }
    static Action* open_loot(PlayerbotAI* botAI) { return new OpenLootAction(botAI); }
    static Action* move_to_loot(PlayerbotAI* botAI) { return new MoveToLootAction(botAI); }
    static Action* _return(PlayerbotAI* botAI) { return new ReturnAction(botAI); }
    static Action* shoot(PlayerbotAI* botAI) { return new CastShootAction(botAI); }
    static Action* melee(PlayerbotAI* botAI) { return new MeleeAction(botAI); }
    static Action* ReachSpell(PlayerbotAI* botAI) { return new ReachSpellAction(botAI); }
    static Action* ReachMelee(PlayerbotAI* botAI) { return new ReachMeleeAction(botAI); }
    static Action* reach_party_member_to_heal(PlayerbotAI* botAI) { return new ReachPartyMemberToHealAction(botAI); }
    static Action* battle_standard(PlayerbotAI* botAI) { return new BattleStandardAction(botAI); }
    static Action* reach_party_member_to_buff(PlayerbotAI* botAI) { return new ReachPartyMemberToBuffAction(botAI); }
    static Action* reach_party_member_for_totem(PlayerbotAI* botAI)
    {
        return new ReachPartyMemberForTotemAction(botAI);
    }
    static Action* reach_party_member_to_resurrect(PlayerbotAI* botAI) { return new ReachPartyMemberToResurrectAction(botAI); }
    static Action* flee(PlayerbotAI* botAI) { return new FleeAction(botAI); }
    static Action* flee_with_pet(PlayerbotAI* botAI) { return new FleeWithPetAction(botAI); }
    static Action* flee_from_enemies(PlayerbotAI* botAI) { return new FleeFromEnemiesAction(botAI); }
    static Action* avoid_aoe(PlayerbotAI* botAI) { return new AvoidAoeAction(botAI); }
    static Action* wake_on_combat_start(PlayerbotAI* botAI) { return new WakeOnCombatStartAction(botAI); }
    static Action* combat_formation_move(PlayerbotAI* botAI) { return new CombatFormationMoveAction(botAI); }
    static Action* tank_face(PlayerbotAI* botAI) { return new TankFaceAction(botAI); }
    static Action* rear_flank(PlayerbotAI* botAI) { return new RearFlankAction(botAI); }
    static Action* disperse_set(PlayerbotAI* botAI) { return new DisperseSetAction(botAI); }
    static Action* gift_of_the_naaru(PlayerbotAI* botAI) { return new CastGiftOfTheNaaruAction(botAI); }
    static Action* cannibalize(PlayerbotAI* botAI) { return new CastCannibalizeAction(botAI); }
    static Action* lifeblood(PlayerbotAI* botAI) { return new CastLifeBloodAction(botAI); }
    static Action* arcane_torrent(PlayerbotAI* botAI) { return new CastArcaneTorrentAction(botAI); }
    static Action* pull_my_target(PlayerbotAI* botAI) { return new PullMyTargetAction(botAI); }
    static Action* pull_rti_target(PlayerbotAI* botAI) { return new PullRtiTargetAction(botAI); }
    static Action* pull_start(PlayerbotAI* botAI) { return new PullStartAction(botAI); }
    static Action* pull_action(PlayerbotAI* botAI) { return new PullAction(botAI); }
    static Action* pull_end(PlayerbotAI* botAI) { return new PullEndAction(botAI); }
    static Action* return_to_pull_position(PlayerbotAI* botAI) { return new ReturnToPullPositionAction(botAI); }
    static Action* reach_pull(PlayerbotAI* botAI) { return new ReachPullAction(botAI); }
    static Action* end_pull(PlayerbotAI* botAI) { return new ChangeCombatStrategyAction(botAI, "-pull"); }
    static Action* cancel_channel(PlayerbotAI* botAI) { return new CancelChannelAction(botAI); }

    static Action* emote(PlayerbotAI* botAI) { return new EmoteAction(botAI); }
    static Action* talk(PlayerbotAI* botAI) { return new TalkAction(botAI); }
    static Action* suggest_what_to_do(PlayerbotAI* botAI) { return new SuggestWhatToDoAction(botAI); }
    static Action* suggest_trade(PlayerbotAI* botAI) { return new SuggestTradeAction(botAI); }
    static Action* suggest_dungeon(PlayerbotAI* botAI) { return new SuggestDungeonAction(botAI); }
    static Action* aggressive_target(PlayerbotAI* botAI) { return new AggressiveTargetAction(botAI); }
    static Action* attack_anything(PlayerbotAI* botAI) { return new AttackAnythingAction(botAI); }
    static Action* attack_least_hp_target(PlayerbotAI* botAI) { return new AttackLeastHpTargetAction(botAI); }
    static Action* attack_enemy_player(PlayerbotAI* botAI) { return new AttackEnemyPlayerAction(botAI); }
    static Action* stay(PlayerbotAI* botAI) { return new StayAction(botAI); }
    static Action* sit(PlayerbotAI* botAI) { return new SitAction(botAI); }
    static Action* runaway(PlayerbotAI* botAI) { return new RunAwayAction(botAI); }
    static Action* follow(PlayerbotAI* botAI) { return new FollowAction(botAI); }
    static Action* stop_follow(PlayerbotAI* botAI) { return new StopFollowAction(botAI); }
    static Action* move_from_group(PlayerbotAI* botAI) { return new MoveFromGroupAction(botAI); }
    static Action* add_gathering_loot(PlayerbotAI* botAI) { return new AddGatheringLootAction(botAI); }
    static Action* add_loot(PlayerbotAI* botAI) { return new AddLootAction(botAI); }
    static Action* add_all_loot(PlayerbotAI* botAI) { return new AddAllLootAction(botAI); }
    static Action* loot(PlayerbotAI* botAI) { return new LootAction(botAI); }
    static Action* release_loot(PlayerbotAI* botAI) { return new ReleaseLootAction(botAI); }
    static Action* dps_assist(PlayerbotAI* botAI) { return new DpsAssistAction(botAI); }
    static Action* dps_aoe(PlayerbotAI* botAI) { return new DpsAoeAction(botAI); }
    static Action* attack_rti_target(PlayerbotAI* botAI) { return new AttackRtiTargetAction(botAI); }
    static Action* tank_assist(PlayerbotAI* botAI) { return new TankAssistAction(botAI); }
    static Action* drink(PlayerbotAI* botAI) { return new DrinkAction(botAI); }
    static Action* eat(PlayerbotAI* botAI) { return new EatAction(botAI); }
    static Action* mana_potion(PlayerbotAI* botAI) { return new UseManaPotion(botAI); }
    static Action* use_lightwell(PlayerbotAI* botAI) { return new UseLightwellAction(botAI); }
    static Action* join_group_ritual(PlayerbotAI* botAI) { return new JoinGroupRitualAction(botAI); }
    static Action* use_group_ritual(PlayerbotAI* botAI) { return new UseGroupRitualAction(botAI); }
    static Action* armor_potion(PlayerbotAI* botAI) { return new DrinkArmorPotionAction(botAI); }
    static Action* free_action_potion(PlayerbotAI* botAI) { return new DrinkFreeActionPotionAction(botAI); }
    static Action* dark_rune(PlayerbotAI* botAI) { return new UseDarkRuneAction(botAI); }
    static Action* anti_venom(PlayerbotAI* botAI) { return new UseAntiVenomAction(botAI); }
    static Action* throw_bomb(PlayerbotAI* botAI) { return new ThrowBombAction(botAI); }
    static Action* throw_grenade(PlayerbotAI* botAI) { return new ThrowGrenadeAction(botAI); }
    static Action* sapper_charge(PlayerbotAI* botAI) { return new UseSapperChargeAction(botAI); }
    static Action* healing_potion(PlayerbotAI* botAI) { return new UseHealingPotion(botAI); }
    static Action* use_bandage(PlayerbotAI* botAI) { return new UseBandageAction(botAI); }
    static Action* healthstone(PlayerbotAI* botAI) { return new UseHealthstoneAction(botAI); }
    static Action* move_out_of_enemy_contact(PlayerbotAI* botAI) { return new MoveOutOfEnemyContactAction(botAI); }
    static Action* set_facing(PlayerbotAI* botAI) { return new SetFacingTargetAction(botAI); }
    static Action* set_behind(PlayerbotAI* botAI) { return new SetBehindTargetAction(botAI); }
    static Action* say(PlayerbotAI* botAI) { return new SayAction(botAI); }
    static Action* reveal_gathering_item(PlayerbotAI* botAI) { return new RevealGatheringItemAction(botAI); }
    static Action* outfit(PlayerbotAI* botAI) { return new OutfitAction(botAI); }
    static Action* random_bot_update(PlayerbotAI* botAI) { return new RandomBotUpdateAction(botAI); }
    static Action* delay(PlayerbotAI* botAI) { return new DelayAction(botAI); }

    static Action* apply_poison(PlayerbotAI* botAI) { return new ImbueWithPoisonAction(botAI); }
    static Action* apply_oil(PlayerbotAI* botAI) { return new ImbueWithOilAction(botAI); }
    static Action* apply_stone(PlayerbotAI* botAI) { return new ImbueWithStoneAction(botAI); }
    static Action* try_emergency(PlayerbotAI* botAI) { return new TryEmergencyAction(botAI); }
    static Action* mount(PlayerbotAI* botAI) { return new CastSpellAction(botAI, "mount"); }
    static Action* war_stomp(PlayerbotAI* botAI) { return new CastWarStompAction(botAI); }
    static Action* shadowmeld(PlayerbotAI* botAI) { return new CastShadowmeldAction(botAI); }
    static Action* blood_fury(PlayerbotAI* botAI) { return new CastBloodFuryAction(botAI); }
    static Action* berserking(PlayerbotAI* botAI) { return new CastBerserkingAction(botAI); }
    static Action* every_man_for_himself(PlayerbotAI* botAI) { return new CastEveryManForHimselfAction(botAI); }
    static Action* will_of_the_forsaken(PlayerbotAI* botAI) { return new CastWillOfTheForsakenAction(botAI); }
    static Action* stoneform(PlayerbotAI* botAI) { return new CastStoneformAction(botAI); }
    static Action* escape_artist(PlayerbotAI* botAI) { return new CastEscapeArtistAction(botAI); }
    static Action* use_trinket(PlayerbotAI* botAI) { return new UseTrinketAction(botAI); }
    static Action* use_pvp_trinket(PlayerbotAI* botAI) { return new UsePvpTrinketAction(botAI); }
    static Action* auto_talents(PlayerbotAI* botAI) { return new AutoSetTalentsAction(botAI); }
    static Action* auto_share_quest(PlayerbotAI* botAI) { return new AutoShareQuestAction(botAI); }
    static Action* auto_maintenance_on_levelup(PlayerbotAI* botAI) { return new AutoMaintenanceOnLevelupAction(botAI); }
    static Action* xp_gain(PlayerbotAI* botAI) { return new XpGainAction(botAI); }
    static Action* invite_nearby(PlayerbotAI* botAI) { return new InviteNearbyToGroupAction(botAI); }
    static Action* invite_guild(PlayerbotAI* botAI) { return new InviteGuildToGroupAction(botAI); }
    static Action* leave_far_away(PlayerbotAI* botAI) { return new LeaveFarAwayAction(botAI); }
    static Action* world_buff(PlayerbotAI* botAI) { return new WorldBuffAction(botAI); }
    static Action* hearthstone(PlayerbotAI* botAI) { return new UseHearthStone(botAI); }
    static Action* unstuck(PlayerbotAI* botAI) { return new UnstuckAction(botAI); }
    static Action* drop_standoff(PlayerbotAI* botAI) { return new DropStandoffAction(botAI); }
    static Action* release_stuck_movement(PlayerbotAI* botAI) { return new ReleaseStuckMovementAction(botAI); }
    static Action* reset(PlayerbotAI* botAI) { return new ResetAction(botAI); }
    static Action* cast_random_spell(PlayerbotAI* botAI) { return new CastRandomSpellAction(botAI); }
    static Action* free_bg_join(PlayerbotAI* botAI) { return new FreeBGJoinAction(botAI); }

    static Action* use_random_recipe(PlayerbotAI* botAI) { return new UseRandomRecipe(botAI); }
    static Action* fetch_object(PlayerbotAI* botAI) { return new FetchObjectAction(botAI); }
    static Action* use_quest_item(PlayerbotAI* botAI) { return new UseQuestItemAction(botAI); }
    static Action* auto_set_glyph(PlayerbotAI* botAI) { return new AutoSetGlyphAction(botAI); }
    static Action* open_random_item(PlayerbotAI* botAI) { return new OpenRandomItemAction(botAI); }
    static Action* use_start_quest_item(PlayerbotAI* botAI) { return new UseStartQuestItem(botAI); }
    static Action* craft_random_item(PlayerbotAI* botAI) { return new CraftRandomItemAction(botAI); }
    static Action* smart_destroy_item(PlayerbotAI* botAI) { return new SmartDestroyItemAction(botAI); }
    static Action* disenchant_random_item(PlayerbotAI* botAI) { return new DisEnchantRandomItemAction(botAI); }
    static Action* enchant_random_item(PlayerbotAI* botAI) { return new EnchantRandomItemAction(botAI); }
    static Action* enchant_for_others(PlayerbotAI* botAI) { return new EnchantForOthersAction(botAI); }
    static Action* give_useful_item(PlayerbotAI* botAI) { return new GiveUsefulItemAction(botAI); }
    static Action* start_duel(PlayerbotAI* botAI) { return new StartDuelAction(botAI); }
    static Action* mill(PlayerbotAI* botAI) { return new MillItemAction(botAI); }
    static Action* prospect(PlayerbotAI* botAI) { return new ProspectItemAction(botAI); }
    static Action* reset_instances(PlayerbotAI* botAI) { return new ResetInstancesAction(botAI); }
    static Action* buy_petition(PlayerbotAI* botAI) { return new BuyPetitionAction(botAI); }
    static Action* offer_petition(PlayerbotAI* botAI) { return new PetitionOfferAction(botAI); }
    static Action* offer_petition_nearby(PlayerbotAI* botAI) { return new PetitionOfferNearbyAction(botAI); }
    static Action* turn_in_petition(PlayerbotAI* botAI) { return new PetitionTurnInAction(botAI); }
    static Action* buy_tabard(PlayerbotAI* botAI) { return new BuyTabardAction(botAI); }
    static Action* guild_manage_nearby(PlayerbotAI* botAI) { return new GuildManageNearbyAction(botAI); }
    static Action* clean_quest_log(PlayerbotAI* botAI) { return new CleanQuestLogAction(botAI); }
    static Action* move_to_fish(PlayerbotAI* botAI) { return new MoveToFishAction(botAI); }
    static Action* fish(PlayerbotAI* botAI) { return new FishAction(botAI); }
    static Action* use_fishing_bobber(PlayerbotAI* botAI) { return new UseFishingBobberAction(botAI); }
    static Action* put_away_fishing_pole(PlayerbotAI* botAI) { return new PutAwayFishingPoleAction(botAI); }
    static Action* join_fishing(PlayerbotAI* botAI) { return new JoinFishingAction(botAI); }
    static Action* roll_action(PlayerbotAI* botAI) { return new RollAction(botAI); }

    // BG Tactics
    static Action* bg_tactics(PlayerbotAI* botAI) { return new BGTactics(botAI); }
    static Action* bg_move_to_start(PlayerbotAI* botAI) { return new BGTactics(botAI, "move to start"); }
    static Action* bg_reset_objective_force(PlayerbotAI* botAI) { return new BGTactics(botAI, "reset objective force"); }
    static Action* bg_move_to_objective(PlayerbotAI* botAI) { return new BGTactics(botAI, "move to objective"); }
    static Action* bg_select_objective(PlayerbotAI* botAI) { return new BGTactics(botAI, "select objective"); }
    static Action* bg_check_objective(PlayerbotAI* botAI) { return new BGTactics(botAI, "check objective"); }
    static Action* bg_refresh_wsg_objective(PlayerbotAI* botAI) { return new WsgObjectiveRefreshAction(botAI); }
    static Action* bg_attack_fc(PlayerbotAI* botAI) { return new BGTactics(botAI, "attack fc"); }
    static Action* bg_protect_fc(PlayerbotAI* botAI) { return new WsgEscortFollowAction(botAI); }
    static Action* bg_wsg_route(PlayerbotAI* botAI) { return new WsgObjectiveRouteAction(botAI); }
    static Action* bg_wsg_approach(PlayerbotAI* botAI) { return new WsgObjectiveApproachAction(botAI); }
    static Action* bg_wsg_corridor(PlayerbotAI* botAI) { return new WsgObjectiveCorridorAction(botAI); }
    static Action* bg_wsg_direct(PlayerbotAI* botAI) { return new WsgObjectiveDirectAction(botAI); }
    static Action* attack_wsg_support(PlayerbotAI* botAI) { return new WsgSupportAttackAction(botAI); }
    static Action* wsg_regroup(PlayerbotAI* botAI) { return new WsgRegroupAction(botAI); }
    static Action* attack_enemy_fc(PlayerbotAI* botAI) { return new AttackEnemyFlagCarrierAction(botAI); }
    static Action* bg_use_buff(PlayerbotAI* botAI) { return new BGTactics(botAI, "use buff"); }
    static Action* bg_check_flag(PlayerbotAI* botAI) { return new BGTactics(botAI, "check flag"); }

    // Vehicles
    static Action* enter_vehicle(PlayerbotAI* botAI) { return new EnterVehicleAction(botAI); }
    static Action* leave_vehicle(PlayerbotAI* botAI) { return new LeaveVehicleAction(botAI); }
    static Action* hurl_boulder(PlayerbotAI* botAI) { return new CastHurlBoulderAction(botAI); }
    static Action* ram(PlayerbotAI* botAI) { return new CastRamAction(botAI); }
    static Action* steam_blast(PlayerbotAI* botAI) { return new CastSteamBlastAction(botAI); }
    static Action* steam_rush(PlayerbotAI* botAI) { return new CastSteamRushAction(botAI); }
    static Action* napalm(PlayerbotAI* botAI) { return new CastNapalmAction(botAI); }
    static Action* fire_cannon(PlayerbotAI* botAI) { return new CastFireCannonAction(botAI); }
    static Action* incendiary_rocket(PlayerbotAI* botAI) { return new CastIncendiaryRocketAction(botAI); }
    static Action* rocket_blast(PlayerbotAI* botAI) { return new CastRocketBlastAction(botAI); }
    static Action* glaive_throw(PlayerbotAI* botAI) { return new CastGlaiveThrowAction(botAI); }
    static Action* blade_salvo(PlayerbotAI* botAI) { return new CastBladeSalvoAction(botAI); }

    // Rpg
    static Action* rpg_mount_anim(PlayerbotAI* botAI) { return new RpgMountAnimAction(botAI); }

    static Action* toggle_pet_spell(PlayerbotAI* botAI) { return new TogglePetSpellAutoCastAction(botAI); }
    static Action* pet_attack(PlayerbotAI* botAI) { return new PetAttackAction(botAI); }
    static Action* set_pet_stance(PlayerbotAI* botAI) { return new SetPetStanceAction(botAI); }

    static Action* new_rpg_status_update(PlayerbotAI* botAI) { return new NewRpgStatusUpdateAction(botAI); }
    static Action* new_rpg_go_grind(PlayerbotAI* botAI) { return new NewRpgGoGrindAction(botAI); }
    static Action* new_rpg_go_inn_or_village(PlayerbotAI* botAI) { return new NewRpgGoInnOrVillageAction(botAI); }
    static Action* new_rpg_go_city(PlayerbotAI* botAI) { return new NewRpgGoCityAction(botAI); }
    static Action* new_rpg_go_fish(PlayerbotAI* botAI) { return new NewRpgGoFishAction(botAI); }
    static Action* new_rpg_go_explore(PlayerbotAI* botAI) { return new NewRpgGoExploreAction(botAI); }
    static Action* new_rpg_guild_meeting(PlayerbotAI* botAI) { return new NewRpgGuildMeetingAction(botAI); }
    static Action* new_rpg_guild_order(PlayerbotAI* botAI) { return new NewRpgGuildOrderAction(botAI); }
    static Action* guild_craft_order(PlayerbotAI* botAI) { return new GuildCraftOrderAction(botAI); }
    static Action* guild_share_item(PlayerbotAI* botAI) { return new GuildShareItemAction(botAI); }
    static Action* guild_accept_quest_order(PlayerbotAI* botAI) { return new GuildAcceptQuestOrderAction(botAI); }
    static Action* guild_auction_buy(PlayerbotAI* botAI) { return new GuildAuctionBuyAction(botAI); }
    static Action* auction_buy(PlayerbotAI* botAI) { return new AuctionBuyAction(botAI); }
    static Action* auction_sell(PlayerbotAI* botAI) { return new AuctionSellAction(botAI); }
    static Action* buy_guild_bank_tab(PlayerbotAI* botAI) { return new BuyGuildBankTabAction(botAI); }
    static Action* new_rpg_do_grind_near(PlayerbotAI* botAI) { return new NewRpgDoGrindNearAction(botAI); }
    static Action* new_rpg_do_wander_npc(PlayerbotAI* botAI) { return new NewRpgDoWanderNpcAction(botAI); }
    static Action* new_rpg_do_quest(PlayerbotAI* botAI) { return new NewRpgDoQuestAction(botAI); }
    static Action* new_rpg_go_travel_flight(PlayerbotAI* botAI) { return new NewRpgGoTravelFlightAction(botAI); }
    static Action* new_rpg_go_outdoor_pvp(PlayerbotAI* botAI) { return new NewRpgGoOutdoorPvpAction(botAI); }
    static Action* new_rpg_do_gather(PlayerbotAI* botAI) { return new NewRpgDoGatherAction(botAI); }
    static Action* wait_for_attack_keep_safe_distance(PlayerbotAI* botAI) { return new WaitForAttackKeepSafeDistanceAction(botAI); }
};

#endif
