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
#include "ChooseTargetActions.h"
#include "CombatItemActions.h"
#include "CraftRandomItemAction.h"
#include "DestroyItemAction.h"
#include "DropQuestAction.h"
#include "EmoteAction.h"
#include "EquipAction.h"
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

/// The names of all actions that every class has.
class ActionContext : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    ActionContext()
    {
        creators["cast on chosen member"] = &ActionContext::cast_on_chosen_member;
        creators["mark rti"] = &ActionContext::mark_rti;
        creators["set return position"] = &ActionContext::set_return_position;
        creators["move out of collision"] = &ActionContext::move_out_of_collision;
        creators["move random"] = &ActionContext::move_random;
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
        creators["equip ammo"] = &ActionContext::equip_ammo;
        creators["tank assist"] = &ActionContext::tank_assist;
        creators["dps assist"] = &ActionContext::dps_assist;
        creators["dps aoe"] = &ActionContext::dps_aoe;
        creators["attack rti target"] = &ActionContext::attack_rti_target;
        creators["loot"] = &ActionContext::loot;
        creators["add loot"] = &ActionContext::add_loot;
        creators["add gathering loot"] = &ActionContext::add_gathering_loot;
        creators["add all loot"] = &ActionContext::add_all_loot;
        creators["follow"] = &ActionContext::follow;
        creators["stop follow"] = &ActionContext::stop_follow;
        creators["move from group"] = &ActionContext::move_from_group;
        creators["runaway"] = &ActionContext::runaway;
        creators["stay"] = &ActionContext::stay;
        creators["sit"] = &ActionContext::sit;
        creators["aggressive target"] = &ActionContext::aggressive_target;
        creators["attack anything"] = &ActionContext::attack_anything;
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
        creators["set facing"] = &ActionContext::set_facing;
        creators["set behind"] = &ActionContext::set_behind;
        creators["attack duel opponent"] = &ActionContext::attack_duel_opponent;
        creators["drop target"] = &ActionContext::drop_target;
        creators["check mail"] = &ActionContext::check_mail;
        creators["say"] = &ActionContext::say;
        creators["reveal gathering item"] = &ActionContext::reveal_gathering_item;
        creators["outfit"] = &ActionContext::outfit;
        creators["random bot update"] = &ActionContext::random_bot_update;
        creators["greet"] = &ActionContext::greet;
        creators["set avoid area"] = &ActionContext::set_avoid_area;
        creators["ra"] = &ActionContext::ra;
        creators["apply stone"] = &ActionContext::apply_stone;
        creators["apply oil"] = &ActionContext::apply_oil;
        creators["give food"] = &ActionContext::give_food;
        creators["give water"] = &ActionContext::give_water;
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
        creators["buy petition"] = &ActionContext::buy_petition;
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
        creators["bg move to start"] = &ActionContext::bg_move_to_start;
        creators["bg reset objective force"] = &ActionContext::bg_reset_objective_force;
        creators["bg move to objective"] = &ActionContext::bg_move_to_objective;
        creators["bg check objective"] = &ActionContext::bg_check_objective;
        creators["bg refresh wsg objective"] = &ActionContext::bg_refresh_wsg_objective;
        creators["bg wsg route"] = &ActionContext::bg_wsg_route;
        creators["bg wsg approach"] = &ActionContext::bg_wsg_approach;
        creators["bg wsg corridor"] = &ActionContext::bg_wsg_corridor;
        creators["bg wsg direct"] = &ActionContext::bg_wsg_direct;
        creators["attack wsg support"] = &ActionContext::attack_wsg_support;
        creators["wsg regroup"] = &ActionContext::wsg_regroup;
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
        creators["glaive throw"] = &ActionContext::glaive_throw;

        // Rpg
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
    /// Makes the action "cast on chosen member".
    static Action* cast_on_chosen_member(PlayerbotAI* botAI) { return new CastOnChosenMemberAction(botAI); }
    /// Makes the action "give water".
    static Action* give_water(PlayerbotAI* botAI) { return new GiveWaterAction(botAI); }
    /// Makes the action "give food".
    static Action* give_food(PlayerbotAI* botAI) { return new GiveFoodAction(botAI); }
    /// Makes the action "ra".
    static Action* ra(PlayerbotAI* botAI) { return new RemoveAuraAction(botAI); }
    /// Makes the action "mark rti".
    static Action* mark_rti(PlayerbotAI* botAI) { return new MarkRtiAction(botAI); }
    /// Makes the action "set return position".
    static Action* set_return_position(PlayerbotAI* botAI) { return new SetReturnPositionAction(botAI); }
    /// Makes the action "move out of collision".
    static Action* move_out_of_collision(PlayerbotAI* botAI) { return new MoveOutOfCollisionAction(botAI); }
    /// Makes the action "move random".
    static Action* move_random(PlayerbotAI* botAI) { return new MoveRandomAction(botAI); }
    /// Makes the action "set avoid area".
    static Action* set_avoid_area(PlayerbotAI* botAI) { return new SetAvoidAreaAction(botAI); }
    /// Makes the action "greet".
    static Action* greet(PlayerbotAI* botAI) { return new GreetAction(botAI); }
    /// Makes the action "check mail".
    static Action* check_mail(PlayerbotAI* botAI) { return new CheckMailAction(botAI); }
    /// Makes the action "drop target".
    static Action* drop_target(PlayerbotAI* botAI) { return new DropTargetAction(botAI); }
    /// Makes the action "attack duel opponent".
    static Action* attack_duel_opponent(PlayerbotAI* botAI) { return new AttackDuelOpponentAction(botAI); }
    /// Makes the action "guard".
    static Action* guard(PlayerbotAI* botAI) { return new GuardAction(botAI); }
    /// Makes the action "return to stay position".
    static Action* return_to_stay_position(PlayerbotAI* botAI) { return new ReturnToStayPositionAction(botAI); }
    /// Makes the action "open loot".
    static Action* open_loot(PlayerbotAI* botAI) { return new OpenLootAction(botAI); }
    /// Makes the action "move to loot".
    static Action* move_to_loot(PlayerbotAI* botAI) { return new MoveToLootAction(botAI); }
    /// Makes the action "return".
    static Action* _return(PlayerbotAI* botAI) { return new ReturnAction(botAI); }
    /// Makes the action "shoot".
    static Action* shoot(PlayerbotAI* botAI) { return new CastShootAction(botAI); }
    /// Makes the action "melee".
    static Action* melee(PlayerbotAI* botAI) { return new MeleeAction(botAI); }
    /// Makes the action "reach spell".
    static Action* ReachSpell(PlayerbotAI* botAI) { return new ReachSpellAction(botAI); }
    /// Makes the action "reach melee".
    static Action* ReachMelee(PlayerbotAI* botAI) { return new ReachMeleeAction(botAI); }
    /// Makes the action "reach party member to heal".
    static Action* reach_party_member_to_heal(PlayerbotAI* botAI) { return new ReachPartyMemberToHealAction(botAI); }
    /// Makes the action "battle standard".
    static Action* battle_standard(PlayerbotAI* botAI) { return new BattleStandardAction(botAI); }
    /// Makes the action "reach party member to buff".
    static Action* reach_party_member_to_buff(PlayerbotAI* botAI) { return new ReachPartyMemberToBuffAction(botAI); }
    /// Makes the action "reach party member for totem".
    static Action* reach_party_member_for_totem(PlayerbotAI* botAI)
    {
        return new ReachPartyMemberForTotemAction(botAI);
    }
    /// Makes the action "reach party member to resurrect".
    static Action* reach_party_member_to_resurrect(PlayerbotAI* botAI)
    {
        return new ReachPartyMemberToResurrectAction(botAI);
    }
    /// Makes the action "flee".
    static Action* flee(PlayerbotAI* botAI) { return new FleeAction(botAI); }
    /// Makes the action "flee with pet".
    static Action* flee_with_pet(PlayerbotAI* botAI) { return new FleeWithPetAction(botAI); }
    /// Makes the action "flee from enemies".
    static Action* flee_from_enemies(PlayerbotAI* botAI) { return new FleeFromEnemiesAction(botAI); }
    /// Makes the action "avoid aoe".
    static Action* avoid_aoe(PlayerbotAI* botAI) { return new AvoidAoeAction(botAI); }
    /// Makes the action "wake on combat start".
    static Action* wake_on_combat_start(PlayerbotAI* botAI) { return new WakeOnCombatStartAction(botAI); }
    /// Makes the action "combat formation move".
    static Action* combat_formation_move(PlayerbotAI* botAI) { return new CombatFormationMoveAction(botAI); }
    /// Makes the action "tank face".
    static Action* tank_face(PlayerbotAI* botAI) { return new TankFaceAction(botAI); }
    /// Makes the action "rear flank".
    static Action* rear_flank(PlayerbotAI* botAI) { return new RearFlankAction(botAI); }
    /// Makes the action "disperse set".
    static Action* disperse_set(PlayerbotAI* botAI) { return new DisperseSetAction(botAI); }
    /// Makes the action "gift of the naaru".
    static Action* gift_of_the_naaru(PlayerbotAI* botAI) { return new CastGiftOfTheNaaruAction(botAI); }
    /// Makes the action "cannibalize".
    static Action* cannibalize(PlayerbotAI* botAI) { return new CastCannibalizeAction(botAI); }
    /// Makes the action "lifeblood".
    static Action* lifeblood(PlayerbotAI* botAI) { return new CastLifeBloodAction(botAI); }
    /// Makes the action "arcane torrent".
    static Action* arcane_torrent(PlayerbotAI* botAI) { return new CastArcaneTorrentAction(botAI); }
    /// Makes the action "pull my target".
    static Action* pull_my_target(PlayerbotAI* botAI) { return new PullMyTargetAction(botAI); }
    /// Makes the action "pull rti target".
    static Action* pull_rti_target(PlayerbotAI* botAI) { return new PullRtiTargetAction(botAI); }
    /// Makes the action "pull start".
    static Action* pull_start(PlayerbotAI* botAI) { return new PullStartAction(botAI); }
    /// Makes the action "pull action".
    static Action* pull_action(PlayerbotAI* botAI) { return new PullAction(botAI); }
    /// Makes the action "pull end".
    static Action* pull_end(PlayerbotAI* botAI) { return new PullEndAction(botAI); }
    /// Makes the action "return to pull position".
    static Action* return_to_pull_position(PlayerbotAI* botAI) { return new ReturnToPullPositionAction(botAI); }
    /// Makes the action "reach pull".
    static Action* reach_pull(PlayerbotAI* botAI) { return new ReachPullAction(botAI); }
    /// Makes the action "cancel channel".
    static Action* cancel_channel(PlayerbotAI* botAI) { return new CancelChannelAction(botAI); }

    /// Makes the action "emote".
    static Action* emote(PlayerbotAI* botAI) { return new EmoteAction(botAI); }
    /// Makes the action "talk".
    static Action* talk(PlayerbotAI* botAI) { return new TalkAction(botAI); }
    /// Makes the action "suggest what to do".
    static Action* suggest_what_to_do(PlayerbotAI* botAI) { return new SuggestWhatToDoAction(botAI); }
    /// Makes the action "suggest trade".
    static Action* suggest_trade(PlayerbotAI* botAI) { return new SuggestTradeAction(botAI); }
    /// Makes the action "suggest dungeon".
    static Action* suggest_dungeon(PlayerbotAI* botAI) { return new SuggestDungeonAction(botAI); }
    /// Makes the action "aggressive target".
    static Action* aggressive_target(PlayerbotAI* botAI) { return new AggressiveTargetAction(botAI); }
    /// Makes the action "attack anything".
    static Action* attack_anything(PlayerbotAI* botAI) { return new AttackAnythingAction(botAI); }
    /// Makes the action "attack enemy player".
    static Action* attack_enemy_player(PlayerbotAI* botAI) { return new AttackEnemyPlayerAction(botAI); }
    /// Makes the action "stay".
    static Action* stay(PlayerbotAI* botAI) { return new StayAction(botAI); }
    /// Makes the action "sit".
    static Action* sit(PlayerbotAI* botAI) { return new SitAction(botAI); }
    /// Makes the action "runaway".
    static Action* runaway(PlayerbotAI* botAI) { return new RunAwayAction(botAI); }
    /// Makes the action "follow".
    static Action* follow(PlayerbotAI* botAI) { return new FollowAction(botAI); }
    /// Makes the action "stop follow".
    static Action* stop_follow(PlayerbotAI* botAI) { return new StopFollowAction(botAI); }
    /// Makes the action "move from group".
    static Action* move_from_group(PlayerbotAI* botAI) { return new MoveFromGroupAction(botAI); }
    /// Makes the action "add gathering loot".
    static Action* add_gathering_loot(PlayerbotAI* botAI) { return new AddGatheringLootAction(botAI); }
    /// Makes the action "add loot".
    static Action* add_loot(PlayerbotAI* botAI) { return new AddLootAction(botAI); }
    /// Makes the action "add all loot".
    static Action* add_all_loot(PlayerbotAI* botAI) { return new AddAllLootAction(botAI); }
    /// Makes the action "loot".
    static Action* loot(PlayerbotAI* botAI) { return new LootAction(botAI); }
    /// Makes the action "dps assist".
    static Action* dps_assist(PlayerbotAI* botAI) { return new DpsAssistAction(botAI); }
    /// Makes the action "dps aoe".
    static Action* dps_aoe(PlayerbotAI* botAI) { return new DpsAoeAction(botAI); }
    /// Makes the action "attack rti target".
    static Action* attack_rti_target(PlayerbotAI* botAI) { return new AttackRtiTargetAction(botAI); }
    /// Makes the action "tank assist".
    static Action* tank_assist(PlayerbotAI* botAI) { return new TankAssistAction(botAI); }
    /// Makes the action "drink".
    static Action* drink(PlayerbotAI* botAI) { return new DrinkAction(botAI); }
    /// Makes the action "equip ammo".
    static Action* equip_ammo(PlayerbotAI* botAI) { return new EquipAmmoAction(botAI); }
    /// Makes the action "eat".
    static Action* eat(PlayerbotAI* botAI) { return new EatAction(botAI); }
    /// Makes the action "mana potion".
    static Action* mana_potion(PlayerbotAI* botAI) { return new UseManaPotion(botAI); }
    /// Makes the action "use lightwell".
    static Action* use_lightwell(PlayerbotAI* botAI) { return new UseLightwellAction(botAI); }
    /// Makes the action "join group ritual".
    static Action* join_group_ritual(PlayerbotAI* botAI) { return new JoinGroupRitualAction(botAI); }
    /// Makes the action "use group ritual".
    static Action* use_group_ritual(PlayerbotAI* botAI) { return new UseGroupRitualAction(botAI); }
    /// Makes the action "armor potion".
    static Action* armor_potion(PlayerbotAI* botAI) { return new DrinkArmorPotionAction(botAI); }
    /// Makes the action "free action potion".
    static Action* free_action_potion(PlayerbotAI* botAI) { return new DrinkFreeActionPotionAction(botAI); }
    /// Makes the action "dark rune".
    static Action* dark_rune(PlayerbotAI* botAI) { return new UseDarkRuneAction(botAI); }
    /// Makes the action "anti-venom".
    static Action* anti_venom(PlayerbotAI* botAI) { return new UseAntiVenomAction(botAI); }
    /// Makes the action "throw bomb".
    static Action* throw_bomb(PlayerbotAI* botAI) { return new ThrowBombAction(botAI); }
    /// Makes the action "throw grenade".
    static Action* throw_grenade(PlayerbotAI* botAI) { return new ThrowGrenadeAction(botAI); }
    /// Makes the action "sapper charge".
    static Action* sapper_charge(PlayerbotAI* botAI) { return new UseSapperChargeAction(botAI); }
    /// Makes the action "healing potion".
    static Action* healing_potion(PlayerbotAI* botAI) { return new UseHealingPotion(botAI); }
    /// Makes the action "use bandage".
    static Action* use_bandage(PlayerbotAI* botAI) { return new UseBandageAction(botAI); }
    /// Makes the action "healthstone".
    static Action* healthstone(PlayerbotAI* botAI) { return new UseHealthstoneAction(botAI); }
    /// Makes the action "set facing".
    static Action* set_facing(PlayerbotAI* botAI) { return new SetFacingTargetAction(botAI); }
    /// Makes the action "set behind".
    static Action* set_behind(PlayerbotAI* botAI) { return new SetBehindTargetAction(botAI); }
    /// Makes the action "say".
    static Action* say(PlayerbotAI* botAI) { return new SayAction(botAI); }
    /// Makes the action "reveal gathering item".
    static Action* reveal_gathering_item(PlayerbotAI* botAI) { return new RevealGatheringItemAction(botAI); }
    /// Makes the action "outfit".
    static Action* outfit(PlayerbotAI* botAI) { return new OutfitAction(botAI); }
    /// Makes the action "random bot update".
    static Action* random_bot_update(PlayerbotAI* botAI) { return new RandomBotUpdateAction(botAI); }

    /// Makes the action "apply oil".
    static Action* apply_oil(PlayerbotAI* botAI) { return new ImbueWithOilAction(botAI); }
    /// Makes the action "apply stone".
    static Action* apply_stone(PlayerbotAI* botAI) { return new ImbueWithStoneAction(botAI); }
    /// Makes the action "war stomp".
    static Action* war_stomp(PlayerbotAI* botAI) { return new CastWarStompAction(botAI); }
    /// Makes the action "shadowmeld".
    static Action* shadowmeld(PlayerbotAI* botAI) { return new CastShadowmeldAction(botAI); }
    /// Makes the action "blood fury".
    static Action* blood_fury(PlayerbotAI* botAI) { return new CastBloodFuryAction(botAI); }
    /// Makes the action "berserking".
    static Action* berserking(PlayerbotAI* botAI) { return new CastBerserkingAction(botAI); }
    /// Makes the action "every man for himself".
    static Action* every_man_for_himself(PlayerbotAI* botAI) { return new CastEveryManForHimselfAction(botAI); }
    /// Makes the action "will of the forsaken".
    static Action* will_of_the_forsaken(PlayerbotAI* botAI) { return new CastWillOfTheForsakenAction(botAI); }
    /// Makes the action "stoneform".
    static Action* stoneform(PlayerbotAI* botAI) { return new CastStoneformAction(botAI); }
    /// Makes the action "escape artist".
    static Action* escape_artist(PlayerbotAI* botAI) { return new CastEscapeArtistAction(botAI); }
    /// Makes the action "use trinket".
    static Action* use_trinket(PlayerbotAI* botAI) { return new UseTrinketAction(botAI); }
    /// Makes the action "use pvp trinket".
    static Action* use_pvp_trinket(PlayerbotAI* botAI) { return new UsePvpTrinketAction(botAI); }
    /// Makes the action "auto share quest".
    static Action* auto_share_quest(PlayerbotAI* botAI) { return new AutoShareQuestAction(botAI); }
    /// Makes the action "auto maintenance on levelup".
    static Action* auto_maintenance_on_levelup(PlayerbotAI* botAI) { return new AutoMaintenanceOnLevelupAction(botAI); }
    /// Makes the action "xp gain".
    static Action* xp_gain(PlayerbotAI* botAI) { return new XpGainAction(botAI); }
    /// Makes the action "invite nearby".
    static Action* invite_nearby(PlayerbotAI* botAI) { return new InviteNearbyToGroupAction(botAI); }
    /// Makes the action "invite guild".
    static Action* invite_guild(PlayerbotAI* botAI) { return new InviteGuildToGroupAction(botAI); }
    /// Makes the action "leave far away".
    static Action* leave_far_away(PlayerbotAI* botAI) { return new LeaveFarAwayAction(botAI); }
    /// Makes the action "world buff".
    static Action* world_buff(PlayerbotAI* botAI) { return new WorldBuffAction(botAI); }
    /// Makes the action "hearthstone".
    static Action* hearthstone(PlayerbotAI* botAI) { return new UseHearthStone(botAI); }
    /// Makes the action "unstuck".
    static Action* unstuck(PlayerbotAI* botAI) { return new UnstuckAction(botAI); }
    /// Makes the action "drop standoff".
    static Action* drop_standoff(PlayerbotAI* botAI) { return new DropStandoffAction(botAI); }
    /// Makes the action "release stuck movement".
    static Action* release_stuck_movement(PlayerbotAI* botAI) { return new ReleaseStuckMovementAction(botAI); }
    /// Makes the action "reset".
    static Action* reset(PlayerbotAI* botAI) { return new ResetAction(botAI); }

    /// Makes the action "use random recipe".
    static Action* use_random_recipe(PlayerbotAI* botAI) { return new UseRandomRecipe(botAI); }
    /// Makes the action "fetch object".
    static Action* fetch_object(PlayerbotAI* botAI) { return new FetchObjectAction(botAI); }
    /// Makes the action "use quest item".
    static Action* use_quest_item(PlayerbotAI* botAI) { return new UseQuestItemAction(botAI); }
    /// Makes the action "auto set glyph".
    static Action* auto_set_glyph(PlayerbotAI* botAI) { return new AutoSetGlyphAction(botAI); }
    /// Makes the action "open random item".
    static Action* open_random_item(PlayerbotAI* botAI) { return new OpenRandomItemAction(botAI); }
    /// Makes the action "use start quest item".
    static Action* use_start_quest_item(PlayerbotAI* botAI) { return new UseStartQuestItem(botAI); }
    /// Makes the action "craft random item".
    static Action* craft_random_item(PlayerbotAI* botAI) { return new CraftRandomItemAction(botAI); }
    /// Makes the action "smart destroy item".
    static Action* smart_destroy_item(PlayerbotAI* botAI) { return new SmartDestroyItemAction(botAI); }
    /// Makes the action "disenchant random item".
    static Action* disenchant_random_item(PlayerbotAI* botAI) { return new DisEnchantRandomItemAction(botAI); }
    /// Makes the action "enchant random item".
    static Action* enchant_random_item(PlayerbotAI* botAI) { return new EnchantRandomItemAction(botAI); }
    /// Makes the action "enchant for others".
    static Action* enchant_for_others(PlayerbotAI* botAI) { return new EnchantForOthersAction(botAI); }
    /// Makes the action "give useful item".
    static Action* give_useful_item(PlayerbotAI* botAI) { return new GiveUsefulItemAction(botAI); }
    /// Makes the action "start duel".
    static Action* start_duel(PlayerbotAI* botAI) { return new StartDuelAction(botAI); }
    /// Makes the action "mill".
    static Action* mill(PlayerbotAI* botAI) { return new MillItemAction(botAI); }
    /// Makes the action "prospect".
    static Action* prospect(PlayerbotAI* botAI) { return new ProspectItemAction(botAI); }
    /// Makes the action "buy petition".
    static Action* buy_petition(PlayerbotAI* botAI) { return new BuyPetitionAction(botAI); }
    /// Makes the action "offer petition nearby".
    static Action* offer_petition_nearby(PlayerbotAI* botAI) { return new PetitionOfferNearbyAction(botAI); }
    /// Makes the action "turn in petition".
    static Action* turn_in_petition(PlayerbotAI* botAI) { return new PetitionTurnInAction(botAI); }
    /// Makes the action "buy tabard".
    static Action* buy_tabard(PlayerbotAI* botAI) { return new BuyTabardAction(botAI); }
    /// Makes the action "guild manage nearby".
    static Action* guild_manage_nearby(PlayerbotAI* botAI) { return new GuildManageNearbyAction(botAI); }
    /// Makes the action "clean quest log".
    static Action* clean_quest_log(PlayerbotAI* botAI) { return new CleanQuestLogAction(botAI); }
    /// Makes the action "move to fish".
    static Action* move_to_fish(PlayerbotAI* botAI) { return new MoveToFishAction(botAI); }
    /// Makes the action "fish".
    static Action* fish(PlayerbotAI* botAI) { return new FishAction(botAI); }
    /// Makes the action "use fishing bobber".
    static Action* use_fishing_bobber(PlayerbotAI* botAI) { return new UseFishingBobberAction(botAI); }
    /// Makes the action "put away fishing pole".
    static Action* put_away_fishing_pole(PlayerbotAI* botAI) { return new PutAwayFishingPoleAction(botAI); }
    /// Makes the action "join fishing".
    static Action* join_fishing(PlayerbotAI* botAI) { return new JoinFishingAction(botAI); }
    /// Makes the action "roll".
    static Action* roll_action(PlayerbotAI* botAI) { return new RollAction(botAI); }

    // BG Tactics
    /// Makes the action "bg move to start".
    static Action* bg_move_to_start(PlayerbotAI* botAI) { return new BGTactics(botAI, "move to start"); }
    /// Makes the action "bg reset objective force".
    static Action* bg_reset_objective_force(PlayerbotAI* botAI)
    {
        return new BGTactics(botAI, "reset objective force");
    }
    /// Makes the action "bg move to objective".
    static Action* bg_move_to_objective(PlayerbotAI* botAI) { return new BGTactics(botAI, "move to objective"); }
    /// Makes the action "bg check objective".
    static Action* bg_check_objective(PlayerbotAI* botAI) { return new BGTactics(botAI, "check objective"); }
    /// Makes the action "bg refresh wsg objective".
    static Action* bg_refresh_wsg_objective(PlayerbotAI* botAI) { return new WsgObjectiveRefreshAction(botAI); }
    /// Makes the action "bg protect fc".
    static Action* bg_protect_fc(PlayerbotAI* botAI) { return new WsgEscortFollowAction(botAI); }
    /// Makes the action "bg wsg route".
    static Action* bg_wsg_route(PlayerbotAI* botAI) { return new WsgObjectiveRouteAction(botAI); }
    /// Makes the action "bg wsg approach".
    static Action* bg_wsg_approach(PlayerbotAI* botAI) { return new WsgObjectiveApproachAction(botAI); }
    /// Makes the action "bg wsg corridor".
    static Action* bg_wsg_corridor(PlayerbotAI* botAI) { return new WsgObjectiveCorridorAction(botAI); }
    /// Makes the action "bg wsg direct".
    static Action* bg_wsg_direct(PlayerbotAI* botAI) { return new WsgObjectiveDirectAction(botAI); }
    /// Makes the action "attack wsg support".
    static Action* attack_wsg_support(PlayerbotAI* botAI) { return new WsgSupportAttackAction(botAI); }
    /// Makes the action "wsg regroup".
    static Action* wsg_regroup(PlayerbotAI* botAI) { return new WsgRegroupAction(botAI); }
    /// Makes the action "attack enemy flag carrier".
    static Action* attack_enemy_fc(PlayerbotAI* botAI) { return new AttackEnemyFlagCarrierAction(botAI); }
    /// Makes the action "bg use buff".
    static Action* bg_use_buff(PlayerbotAI* botAI) { return new BGTactics(botAI, "use buff"); }
    /// Makes the action "bg check flag".
    static Action* bg_check_flag(PlayerbotAI* botAI) { return new BGTactics(botAI, "check flag"); }

    // Vehicles
    /// Makes the action "enter vehicle".
    static Action* enter_vehicle(PlayerbotAI* botAI) { return new EnterVehicleAction(botAI); }
    /// Makes the action "leave vehicle".
    static Action* leave_vehicle(PlayerbotAI* botAI) { return new LeaveVehicleAction(botAI); }
    /// Makes the action "hurl boulder".
    static Action* hurl_boulder(PlayerbotAI* botAI) { return new CastHurlBoulderAction(botAI); }
    /// Makes the action "ram".
    static Action* ram(PlayerbotAI* botAI) { return new CastRamAction(botAI); }
    /// Makes the action "steam blast".
    static Action* steam_blast(PlayerbotAI* botAI) { return new CastSteamBlastAction(botAI); }
    /// Makes the action "steam rush".
    static Action* steam_rush(PlayerbotAI* botAI) { return new CastSteamRushAction(botAI); }
    /// Makes the action "napalm".
    static Action* napalm(PlayerbotAI* botAI) { return new CastNapalmAction(botAI); }
    /// Makes the action "fire cannon".
    static Action* fire_cannon(PlayerbotAI* botAI) { return new CastFireCannonAction(botAI); }
    /// Makes the action "incendiary rocket".
    static Action* incendiary_rocket(PlayerbotAI* botAI) { return new CastIncendiaryRocketAction(botAI); }
    /// Makes the action "rocket blast".
    static Action* rocket_blast(PlayerbotAI* botAI) { return new CastRocketBlastAction(botAI); }
    /// Makes the action "glaive throw".
    static Action* glaive_throw(PlayerbotAI* botAI) { return new CastGlaiveThrowAction(botAI); }

    // Rpg
    /// Makes the action "rpg mount anim".
    static Action* rpg_mount_anim(PlayerbotAI* botAI) { return new RpgMountAnimAction(botAI); }

    /// Makes the action "toggle pet spell".
    static Action* toggle_pet_spell(PlayerbotAI* botAI) { return new TogglePetSpellAutoCastAction(botAI); }
    /// Makes the action "pet attack".
    static Action* pet_attack(PlayerbotAI* botAI) { return new PetAttackAction(botAI); }
    /// Makes the action "set pet stance".
    static Action* set_pet_stance(PlayerbotAI* botAI) { return new SetPetStanceAction(botAI); }

    /// Makes the action "new rpg status update".
    static Action* new_rpg_status_update(PlayerbotAI* botAI) { return new NewRpgStatusUpdateAction(botAI); }
    /// Makes the action "new rpg go grind".
    static Action* new_rpg_go_grind(PlayerbotAI* botAI) { return new NewRpgGoGrindAction(botAI); }
    /// Makes the action "new rpg go inn or village".
    static Action* new_rpg_go_inn_or_village(PlayerbotAI* botAI) { return new NewRpgGoInnOrVillageAction(botAI); }
    /// Makes the action "new rpg go city".
    static Action* new_rpg_go_city(PlayerbotAI* botAI) { return new NewRpgGoCityAction(botAI); }
    /// Makes the action "new rpg go fish".
    static Action* new_rpg_go_fish(PlayerbotAI* botAI) { return new NewRpgGoFishAction(botAI); }
    /// Makes the action "new rpg go explore".
    static Action* new_rpg_go_explore(PlayerbotAI* botAI) { return new NewRpgGoExploreAction(botAI); }
    /// Makes the action "new rpg guild meeting".
    static Action* new_rpg_guild_meeting(PlayerbotAI* botAI) { return new NewRpgGuildMeetingAction(botAI); }
    /// Makes the action "new rpg guild order".
    static Action* new_rpg_guild_order(PlayerbotAI* botAI) { return new NewRpgGuildOrderAction(botAI); }
    /// Makes the action "guild craft order".
    static Action* guild_craft_order(PlayerbotAI* botAI) { return new GuildCraftOrderAction(botAI); }
    /// Makes the action "guild share item".
    static Action* guild_share_item(PlayerbotAI* botAI) { return new GuildShareItemAction(botAI); }
    /// Makes the action "guild accept quest order".
    static Action* guild_accept_quest_order(PlayerbotAI* botAI) { return new GuildAcceptQuestOrderAction(botAI); }
    /// Makes the action "guild auction buy".
    static Action* guild_auction_buy(PlayerbotAI* botAI) { return new GuildAuctionBuyAction(botAI); }
    /// Makes the action "auction buy".
    static Action* auction_buy(PlayerbotAI* botAI) { return new AuctionBuyAction(botAI); }
    /// Makes the action "auction sell".
    static Action* auction_sell(PlayerbotAI* botAI) { return new AuctionSellAction(botAI); }
    /// Makes the action "buy guild bank tab".
    static Action* buy_guild_bank_tab(PlayerbotAI* botAI) { return new BuyGuildBankTabAction(botAI); }
    /// Makes the action "new rpg do grind near".
    static Action* new_rpg_do_grind_near(PlayerbotAI* botAI) { return new NewRpgDoGrindNearAction(botAI); }
    /// Makes the action "new rpg do wander npc".
    static Action* new_rpg_do_wander_npc(PlayerbotAI* botAI) { return new NewRpgDoWanderNpcAction(botAI); }
    /// Makes the action "new rpg do quest".
    static Action* new_rpg_do_quest(PlayerbotAI* botAI) { return new NewRpgDoQuestAction(botAI); }
    /// Makes the action "new rpg go travel flight".
    static Action* new_rpg_go_travel_flight(PlayerbotAI* botAI) { return new NewRpgGoTravelFlightAction(botAI); }
    /// Makes the action "new rpg go outdoor pvp".
    static Action* new_rpg_go_outdoor_pvp(PlayerbotAI* botAI) { return new NewRpgGoOutdoorPvpAction(botAI); }
    /// Makes the action "new rpg do gather".
    static Action* new_rpg_do_gather(PlayerbotAI* botAI) { return new NewRpgDoGatherAction(botAI); }
    /// Makes the action "wait for attack keep safe distance".
    static Action* wait_for_attack_keep_safe_distance(PlayerbotAI* botAI)
    {
        return new WaitForAttackKeepSafeDistanceAction(botAI);
    }
};

#endif
