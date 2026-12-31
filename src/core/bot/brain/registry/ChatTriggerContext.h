/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATTRIGGERCONTEXT_H
#define PLAYERBOTS_CHATTRIGGERCONTEXT_H

#include "ChatCommandTrigger.h"
#include "NamedObjectContext.h"

class PlayerbotAI;

/// The words of all orders in the chat.
class ChatTriggerContext : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    ChatTriggerContext()
    {
        creators["keep"] = &ChatTriggerContext::keep_command;
        creators["bb"] = &ChatTriggerContext::bb_command;
        creators["auction"] = &ChatTriggerContext::auction_command;
        creators["ah"] = &ChatTriggerContext::ah_command;
        creators["where"] = &ChatTriggerContext::where_command;
        creators["skill"] = &ChatTriggerContext::skill_command;
        creators["wait"] = &ChatTriggerContext::wait_command;
        creators["glyph"] = &ChatTriggerContext::glyph_command;
        creators["follow target"] = &ChatTriggerContext::follow_target_command;
        creators["order"] = &ChatTriggerContext::order_command;
        creators["survey"] = &ChatTriggerContext::survey_command;
        creators["find"] = &ChatTriggerContext::find_command;
        creators["get"] = &ChatTriggerContext::get_command;
        creators["boost target"] = &ChatTriggerContext::boost_target_command;
        creators["revive target"] = &ChatTriggerContext::revive_target_command;
        creators["buff target"] = &ChatTriggerContext::buff_target_command;
        creators["save ai"] = &ChatTriggerContext::save_ai_command;
        creators["load ai"] = &ChatTriggerContext::load_ai_command;
        creators["list ai"] = &ChatTriggerContext::list_ai_command;
        creators["quest reward"] = &ChatTriggerContext::quest_reward_command;
        creators["open items"] = &ChatTriggerContext::open_items;
        creators["mill"] = &ChatTriggerContext::mill;
        creators["prospect"] = &ChatTriggerContext::prospect;
        creators["unlock items"] = &ChatTriggerContext::unlock_items;
        creators["lockpick"] = &ChatTriggerContext::lockpick;
        creators["unlock traded item"] = &ChatTriggerContext::unlock_traded_item;
        creators["quests"] = &ChatTriggerContext::quests;
        creators["stats"] = &ChatTriggerContext::stats;
        creators["leave"] = &ChatTriggerContext::leave;
        creators["rep"] = &ChatTriggerContext::reputation;
        creators["reputation"] = &ChatTriggerContext::reputation;
        creators["pvp stats"] = &ChatTriggerContext::pvp_stats;
        creators["log"] = &ChatTriggerContext::log;
        creators["los"] = &ChatTriggerContext::los;
        creators["rpg status"] = &ChatTriggerContext::rpg_status;
        creators["rpg do quest"] = &ChatTriggerContext::rpg_do_quest;
        creators["rpg only"] = &ChatTriggerContext::rpg_only;
        creators["doquest"] = &ChatTriggerContext::doquest;
        creators["aura"] = &ChatTriggerContext::aura;
        creators["drop"] = &ChatTriggerContext::drop;
        creators["share"] = &ChatTriggerContext::share;
        creators["q"] = &ChatTriggerContext::q;
        creators["ll"] = &ChatTriggerContext::ll;
        creators["ss"] = &ChatTriggerContext::ss;
        creators["add all loot"] = &ChatTriggerContext::loot_all;
        creators["release"] = &ChatTriggerContext::release;
        creators["teleport"] = &ChatTriggerContext::teleport;
        creators["taxi"] = &ChatTriggerContext::taxi;
        creators["repair"] = &ChatTriggerContext::repair;
        creators["emblems"] = &ChatTriggerContext::emblems;
        creators["u"] = &ChatTriggerContext::use;
        creators["c"] = &ChatTriggerContext::item_count;
        creators["items"] = &ChatTriggerContext::item_count;
        creators["inv"] = &ChatTriggerContext::item_count;
        creators["e"] = &ChatTriggerContext::equip;
        creators["equip"] = &ChatTriggerContext::equip;
        creators["ue"] = &ChatTriggerContext::uneqip;
        creators["s"] = &ChatTriggerContext::sell;
        creators["b"] = &ChatTriggerContext::buy;
        creators["r"] = &ChatTriggerContext::reward;
        creators["t"] = &ChatTriggerContext::trade;
        creators["nt"] = &ChatTriggerContext::nontrade;
        creators["talents"] = &ChatTriggerContext::talents;
        creators["spells"] = &ChatTriggerContext::spells;
        creators["co"] = &ChatTriggerContext::co;
        creators["nc"] = &ChatTriggerContext::nc;
        creators["de"] = &ChatTriggerContext::dead;
        creators["trainer"] = &ChatTriggerContext::trainer;
        creators["maintenance"] = &ChatTriggerContext::maintenance;
        creators["remove glyph"] = &ChatTriggerContext::remove_glyph;
        creators["autogear"] = &ChatTriggerContext::autogear;
        creators["autogear bis"] = &ChatTriggerContext::autogear_bis;
        creators["equip upgrade"] = &ChatTriggerContext::equip_upgrade;
        creators["attack"] = &ChatTriggerContext::attack;
        creators["bg free"] = &ChatTriggerContext::bg_free;
        creators["free"] = &ChatTriggerContext::free_order;
        creators["place totems"] = &ChatTriggerContext::place_totems;
        creators["loot"] = &ChatTriggerContext::loot;
        creators["attack rti"] = &ChatTriggerContext::attack_rti;
        creators["pull"] = &ChatTriggerContext::pull;
        creators["pull back"] = &ChatTriggerContext::pull_back;
        creators["pull rti"] = &ChatTriggerContext::pull_rti;
        creators["chat"] = &ChatTriggerContext::chat;
        creators["accept"] = &ChatTriggerContext::accept;
        creators["home"] = &ChatTriggerContext::home;
        creators["reset botAI"] = &ChatTriggerContext::reset_ai;
        creators["destroy"] = &ChatTriggerContext::destroy;
        creators["emote"] = &ChatTriggerContext::emote;
        creators["buff"] = &ChatTriggerContext::buff;
        creators["help"] = &ChatTriggerContext::help;
        creators["gb"] = &ChatTriggerContext::gb;
        creators["bank"] = &ChatTriggerContext::bank;
        creators["follow"] = &ChatTriggerContext::follow;
        creators["move from group"] = &ChatTriggerContext::move_from_group;
        creators["stay"] = &ChatTriggerContext::stay;
        creators["guard"] = &ChatTriggerContext::guard;
        creators["wander"] = &ChatTriggerContext::wander;
        creators["jump"] = &ChatTriggerContext::jump;
        creators["flee"] = &ChatTriggerContext::flee;
        creators["grind"] = &ChatTriggerContext::grind;
        creators["tank attack"] = &ChatTriggerContext::tank_attack;
        creators["talk"] = &ChatTriggerContext::talk;
        creators["enter vehicle"] = &ChatTriggerContext::enter_vehicle;
        creators["leave vehicle"] = &ChatTriggerContext::leave_vehicle;
        creators["cast"] = &ChatTriggerContext::cast;
        creators["castnc"] = &ChatTriggerContext::castnc;
        creators["invite"] = &ChatTriggerContext::invite;
        creators["join"] = &ChatTriggerContext::join;
        creators["lfg"] = &ChatTriggerContext::lfg;
        creators["spell"] = &ChatTriggerContext::spell;
        creators["rti"] = &ChatTriggerContext::rti;
        creators["revive"] = &ChatTriggerContext::revive;
        creators["runaway"] = &ChatTriggerContext::runaway;
        creators["warning"] = &ChatTriggerContext::warning;
        creators["position"] = &ChatTriggerContext::position;
        creators["summon"] = &ChatTriggerContext::summon;
        creators["who"] = &ChatTriggerContext::who;
        creators["max dps"] = &ChatTriggerContext::max_dps;
        creators["attackers"] = &ChatTriggerContext::attackers;
        creators["target"] = &ChatTriggerContext::target;
        creators["target me"] = &ChatTriggerContext::target_me;
        creators["formation"] = &ChatTriggerContext::formation;
        creators["cancel tree form"] = &ChatTriggerContext::cancel_tree_form;
        creators["cancel travel form"] = &ChatTriggerContext::cancel_travel_form;
        creators["cancel bear form"] = &ChatTriggerContext::cancel_bear_form;
        creators["cancel dire bear form"] = &ChatTriggerContext::cancel_dire_bear_form;
        creators["cancel cat form"] = &ChatTriggerContext::cancel_cat_form;
        creators["cancel moonkin form"] = &ChatTriggerContext::cancel_moonkin_form;
        creators["cancel aquatic form"] = &ChatTriggerContext::cancel_aquatic_form;
        creators["sendmail"] = &ChatTriggerContext::sendmail;
        creators["mail"] = &ChatTriggerContext::mail;
        creators["outfit"] = &ChatTriggerContext::outfit;
        creators["go"] = &ChatTriggerContext::go;
        creators["ready"] = &ChatTriggerContext::ready_check;
        creators["rebuff"] = &ChatTriggerContext::rebuff;
        creators["debug"] = &ChatTriggerContext::debug;
        creators["cdebug"] = &ChatTriggerContext::cdebug;
        creators["cs"] = &ChatTriggerContext::cs;
        creators["wts"] = &ChatTriggerContext::wts;
        creators["craft"] = &ChatTriggerContext::craft;
        creators["runeforge"] = &ChatTriggerContext::runeforge;
        creators["flag"] = &ChatTriggerContext::flag;
        creators["range"] = &ChatTriggerContext::range;
        creators["ra"] = &ChatTriggerContext::ra;
        creators["give leader"] = &ChatTriggerContext::give_leader;
        creators["cheat"] = &ChatTriggerContext::cheat;
        creators["ginvite"] = &ChatTriggerContext::ginvite;
        creators["guild promote"] = &ChatTriggerContext::guild_promote;
        creators["guild demote"] = &ChatTriggerContext::guild_demote;
        creators["guild remove"] = &ChatTriggerContext::guild_remove;
        creators["guild leave"] = &ChatTriggerContext::guild_leave;
        creators["guild join"] = &ChatTriggerContext::guild_join;
        creators["guild leader"] = &ChatTriggerContext::guild_leader;
        creators["rtsc"] = &ChatTriggerContext::rtsc;
        creators["drink"] = &ChatTriggerContext::drink;
        creators["eat"] = &ChatTriggerContext::eat;
        creators["dps"] = &ChatTriggerContext::dps;
        creators["disperse"] = &ChatTriggerContext::disperse;
        creators["calc"] = &ChatTriggerContext::calc;
        creators["qi"] = &ChatTriggerContext::qi;
        creators["wipe"] = &ChatTriggerContext::wipe;
        creators["tame"] = &ChatTriggerContext::tame;
        creators["glyphs"] = &ChatTriggerContext::glyphs;            // Added for custom Glyphs
        creators["glyph equip"] = &ChatTriggerContext::glyph_equip;  // Added for custom Glyphs
        creators["pet"] = &ChatTriggerContext::pet;
        creators["pet attack"] = &ChatTriggerContext::pet_attack;
        creators["roll"] = &ChatTriggerContext::roll_action;
        creators["wait for attack time"] = &ChatTriggerContext::wait_for_attack_time;
        creators["focus heal"] = &ChatTriggerContext::focus_heal;
        creators["speak"] = &ChatTriggerContext::speak;
    }

private:
    /// Makes the trigger "open items".
    static Trigger* open_items(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "open items"); }
    /// Makes the trigger "mill".
    static Trigger* mill(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "mill"); }
    /// Makes the trigger "prospect".
    static Trigger* prospect(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "prospect"); }
    /// Makes the trigger "unlock items".
    static Trigger* unlock_items(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "unlock items"); }
    /// Makes the trigger "lockpick".
    static Trigger* lockpick(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "lockpick"); }
    /// Makes the trigger "unlock traded item".
    static Trigger* unlock_traded_item(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "unlock traded item");
    }
    /// Makes the trigger "ra".
    static Trigger* ra(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ra"); }
    /// Makes the trigger "range".
    static Trigger* range(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "range"); }
    /// Makes the trigger "flag".
    static Trigger* flag(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "flag"); }
    /// Makes the trigger "craft".
    static Trigger* craft(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "craft"); }
    /// Makes the trigger "runeforge".
    static Trigger* runeforge(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "runeforge"); }
    /// Makes the trigger "wts".
    static Trigger* wts(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "wts"); }
    /// Makes the trigger "cs".
    static Trigger* cs(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cs"); }
    /// Makes the trigger "debug".
    static Trigger* debug(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "debug"); }
    /// Makes the trigger "cdebug".
    static Trigger* cdebug(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cdebug"); }
    /// Makes the trigger "go".
    static Trigger* go(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "go"); }
    /// Makes the trigger "outfit".
    static Trigger* outfit(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "outfit"); }
    /// Makes the trigger "mail".
    static Trigger* mail(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "mail"); }
    /// Makes the trigger "sendmail".
    static Trigger* sendmail(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "sendmail"); }
    /// Makes the trigger "formation".
    static Trigger* formation(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "formation"); }
    /// Makes the trigger "cancel tree form".
    static Trigger* cancel_tree_form(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cancel tree form"); }
    /// Makes the trigger "cancel travel form".
    static Trigger* cancel_travel_form(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "cancel travel form");
    }
    /// Makes the trigger "cancel bear form".
    static Trigger* cancel_bear_form(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cancel bear form"); }
    /// Makes the trigger "cancel dire bear form".
    static Trigger* cancel_dire_bear_form(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "cancel dire bear form");
    }
    /// Makes the trigger "cancel cat form".
    static Trigger* cancel_cat_form(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cancel cat form"); }
    /// Makes the trigger "cancel moonkin form".
    static Trigger* cancel_moonkin_form(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "cancel moonkin form");
    }
    /// Makes the trigger "cancel aquatic form".
    static Trigger* cancel_aquatic_form(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "cancel aquatic form");
    }
    /// Makes the trigger "attackers".
    static Trigger* attackers(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "attackers"); }
    /// Makes the trigger "target".
    static Trigger* target(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "target"); }
    /// Makes the trigger "target me".
    static Trigger* target_me(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "target me"); }
    /// Makes the trigger "max dps".
    static Trigger* max_dps(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "max dps"); }
    /// Makes the trigger "who".
    static Trigger* who(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "who"); }
    /// Makes the trigger "summon".
    static Trigger* summon(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "summon"); }
    /// Makes the trigger "position".
    static Trigger* position(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "position"); }
    /// Makes the trigger "runaway".
    static Trigger* runaway(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "runaway"); }
    /// Makes the trigger "warning".
    static Trigger* warning(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "warning"); }
    /// Makes the trigger "revive".
    static Trigger* revive(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "revive"); }
    /// Makes the trigger "rti".
    static Trigger* rti(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rti"); }
    /// Makes the trigger "invite".
    static Trigger* invite(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "invite"); }
    /// Makes the trigger "join".
    static Trigger* join(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "join"); }
    /// Makes the trigger "lfg".
    static Trigger* lfg(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "lfg"); }
    /// Makes the trigger "cast".
    static Trigger* cast(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cast"); }
    /// Makes the trigger "castnc".
    static Trigger* castnc(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "castnc"); }
    /// Makes the trigger "talk".
    static Trigger* talk(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "talk"); }
    /// Makes the trigger "enter vehicle".
    static Trigger* enter_vehicle(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "enter vehicle"); }
    /// Makes the trigger "leave vehicle".
    static Trigger* leave_vehicle(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "leave vehicle"); }
    /// Makes the trigger "flee".
    static Trigger* flee(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "flee"); }
    /// Makes the trigger "grind".
    static Trigger* grind(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "grind"); }
    /// Makes the trigger "tank attack".
    static Trigger* tank_attack(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "tank attack"); }
    /// Makes the trigger "stay".
    static Trigger* stay(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "stay"); }
    /// Makes the trigger "guard".
    static Trigger* guard(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guard"); }
    /// Makes the trigger "wander".
    static Trigger* wander(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "wander"); }
    /// Makes the trigger "jump".
    static Trigger* jump(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "jump"); }
    /// Makes the trigger "follow".
    static Trigger* follow(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "follow"); }
    /// Makes the trigger "move from group".
    static Trigger* move_from_group(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "move from group"); }
    /// Makes the trigger "gb".
    static Trigger* gb(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "gb"); }
    /// Makes the trigger "bank".
    static Trigger* bank(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "bank"); }
    /// Makes the trigger "help".
    static Trigger* help(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "help"); }
    /// Makes the trigger "buff".
    static Trigger* buff(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "buff"); }
    /// Makes the trigger "emote".
    static Trigger* emote(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "emote"); }
    /// Makes the trigger "destroy".
    static Trigger* destroy(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "destroy"); }
    /// Makes the trigger "home".
    static Trigger* home(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "home"); }
    /// Makes the trigger "accept".
    static Trigger* accept(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "accept"); }
    /// Makes the trigger "chat".
    static Trigger* chat(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "chat"); }
    /// Makes the trigger "attack".
    static Trigger* attack(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "attack"); }
    /// Makes the trigger "bg free".
    static Trigger* bg_free(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "bg free"); }
    /// Makes the trigger "free".
    static Trigger* free_order(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "free"); }
    /// Makes the trigger "place totems".
    static Trigger* place_totems(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "place totems"); }
    /// Makes the trigger "loot".
    static Trigger* loot(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "loot"); }
    /// Makes the trigger "attack rti".
    static Trigger* attack_rti(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "attack rti"); }
    /// Makes the trigger "pull".
    static Trigger* pull(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pull"); }
    /// Makes the trigger "pull back".
    static Trigger* pull_back(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pull back"); }
    /// Makes the trigger "pull rti".
    static Trigger* pull_rti(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pull rti"); }
    /// Makes the trigger "trainer".
    static Trigger* trainer(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "trainer"); }
    /// Makes the trigger "maintenance".
    static Trigger* maintenance(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "maintenance"); }
    /// Makes the trigger "remove glyph".
    static Trigger* remove_glyph(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "remove glyph"); }
    /// Makes the trigger "autogear".
    static Trigger* autogear(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "autogear"); }
    /// Makes the trigger "autogear bis".
    static Trigger* autogear_bis(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "autogear bis"); }
    /// Makes the trigger "equip upgrade".
    static Trigger* equip_upgrade(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "equip upgrade"); }
    /// Makes the trigger "co".
    static Trigger* co(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "co"); }
    /// Makes the trigger "nc".
    static Trigger* nc(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "nc"); }
    /// Makes the trigger "de".
    static Trigger* dead(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "de"); }
    /// Makes the trigger "spells".
    static Trigger* spells(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "spells"); }
    /// Makes the trigger "talents".
    static Trigger* talents(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "talents"); }
    /// Makes the trigger "e" and "equip".
    static Trigger* equip(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "e"); }
    /// Makes the trigger "ue".
    static Trigger* uneqip(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ue"); }
    /// Makes the trigger "s".
    static Trigger* sell(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "s"); }
    /// Makes the trigger "b".
    static Trigger* buy(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "b"); }
    /// Makes the trigger "r".
    static Trigger* reward(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "r"); }
    /// Makes the trigger "t".
    static Trigger* trade(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "t"); }
    /// Makes the trigger "nt".
    static Trigger* nontrade(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "nt"); }
    /// Makes the trigger "c", "items" and "inv".
    static Trigger* item_count(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "c"); }
    /// Makes the trigger "u".
    static Trigger* use(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "use"); }
    /// Makes the trigger "repair".
    static Trigger* repair(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "repair"); }
    /// Makes the trigger "emblems".
    static Trigger* emblems(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "emblems"); }
    /// Makes the trigger "taxi".
    static Trigger* taxi(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "taxi"); }
    /// Makes the trigger "teleport".
    static Trigger* teleport(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "teleport"); }
    /// Makes the trigger "q".
    static Trigger* q(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "q"); }
    /// Makes the trigger "ll".
    static Trigger* ll(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ll"); }
    /// Makes the trigger "ss".
    static Trigger* ss(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ss"); }
    /// Makes the trigger "drop".
    static Trigger* drop(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "drop"); }
    /// Makes the trigger "share".
    static Trigger* share(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "share"); }
    /// Makes the trigger "quests".
    static Trigger* quests(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "quests"); }
    /// Makes the trigger "stats".
    static Trigger* stats(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "stats"); }
    /// Makes the trigger "leave".
    static Trigger* leave(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "leave"); }
    /// Makes the trigger "rep" and "reputation".
    static Trigger* reputation(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "reputation"); }
    /// Makes the trigger "pvp stats".
    static Trigger* pvp_stats(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pvp stats"); }
    /// Makes the trigger "log".
    static Trigger* log(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "log"); }
    /// Makes the trigger "los".
    static Trigger* los(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "los"); }
    /// Makes the trigger "rpg status".
    static Trigger* rpg_status(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rpg status"); }
    /// Makes the trigger "doquest".
    static Trigger* doquest(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "doquest"); }
    /// Makes the trigger "rpg do quest".
    static Trigger* rpg_do_quest(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rpg do quest"); }
    /// Makes the trigger "rpg only".
    static Trigger* rpg_only(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rpg only"); }
    /// Makes the trigger "aura".
    static Trigger* aura(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "aura"); }
    /// Makes the trigger "add all loot".
    static Trigger* loot_all(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "add all loot"); }
    /// Makes the trigger "release".
    static Trigger* release(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "release"); }
    /// Makes the trigger "reset botAI".
    static Trigger* reset_ai(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "reset botAI"); }
    /// Makes the trigger "spell".
    static Trigger* spell(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "spell"); }
    /// Makes the trigger "ready".
    static Trigger* ready_check(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ready check"); }
    /// Makes the trigger "rebuff".
    static Trigger* rebuff(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rebuff"); }
    /// Makes the trigger "give leader".
    static Trigger* give_leader(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "give leader"); }
    /// Makes the trigger "cheat".
    static Trigger* cheat(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "cheat"); }
    /// Makes the trigger "ginvite".
    static Trigger* ginvite(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ginvite"); }
    /// Makes the trigger "guild promote".
    static Trigger* guild_promote(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild promote"); }
    /// Makes the trigger "guild demote".
    static Trigger* guild_demote(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild demote"); }
    /// Makes the trigger "guild remove".
    static Trigger* guild_remove(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild remove"); }
    /// Makes the trigger "guild leave".
    static Trigger* guild_leave(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild leave"); }
    /// Makes the trigger "guild join".
    static Trigger* guild_join(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild join"); }
    /// Makes the trigger "guild leader".
    static Trigger* guild_leader(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "guild leader"); }
    /// Makes the trigger "rtsc".
    static Trigger* rtsc(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "rtsc"); }
    /// Makes the trigger "drink".
    static Trigger* drink(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "drink"); }
    /// Makes the trigger "eat".
    static Trigger* eat(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "eat"); }
    /// Makes the trigger "dps".
    static Trigger* dps(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "dps"); }
    /// Makes the trigger "disperse".
    static Trigger* disperse(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "disperse"); }
    /// Makes the trigger "calc".
    static Trigger* calc(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "calc"); }
    /// Makes the trigger "qi".
    static Trigger* qi(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "qi"); }
    /// Makes the trigger "wipe".
    static Trigger* wipe(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "wipe"); }
    /// Makes the trigger "tame".
    static Trigger* tame(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "tame"); }
    /// Makes the trigger "glyphs".
    static Trigger* glyphs(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "glyphs");
    }  // Added for custom Glyphs
    /// Makes the trigger "glyph equip".
    static Trigger* glyph_equip(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "glyph equip");
    }  // Added for custom Glyphs
    /// Makes the trigger "pet".
    static Trigger* pet(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pet"); }
    /// Makes the trigger "pet attack".
    static Trigger* pet_attack(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "pet attack"); }
    /// Makes the trigger "roll".
    static Trigger* roll_action(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "roll"); }
    /// Makes the trigger "wait for attack time".
    static Trigger* wait_for_attack_time(PlayerbotAI* botAI)
    {
        return new ChatCommandTrigger(botAI, "wait for attack time");
    }
    /// Makes the trigger "focus heal".
    static Trigger* focus_heal(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "focus heal"); }
    /// Makes the trigger "speak".
    static Trigger* speak(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "speak"); }
    /// Makes the trigger "keep".
    static Trigger* keep_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "keep"); }
    /// Makes the trigger "bb".
    static Trigger* bb_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "bb"); }
    /// Makes the trigger "auction".
    static Trigger* auction_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "auction"); }
    /// Makes the trigger "ah".
    static Trigger* ah_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "ah"); }
    /// Makes the trigger "where".
    static Trigger* where_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "where"); }
    /// Makes the trigger "skill".
    static Trigger* skill_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "skill"); }
    /// Makes the trigger "wait".
    static Trigger* wait_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "wait"); }
    /// Makes the trigger "glyph".
    static Trigger* glyph_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "glyph"); }
    /// Makes the trigger "follow target".
    static Trigger* follow_target_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "follow target"); }
    /// Makes the trigger "order".
    static Trigger* order_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "order"); }
    /// Makes the trigger "survey".
    static Trigger* survey_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "survey"); }
    /// Makes the trigger "find".
    static Trigger* find_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "find"); }
    /// Makes the trigger "get".
    static Trigger* get_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "get"); }
    /// Makes the trigger "boost target".
    static Trigger* boost_target_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "boost target"); }
    /// Makes the trigger "revive target".
    static Trigger* revive_target_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "revive target"); }
    /// Makes the trigger "buff target".
    static Trigger* buff_target_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "buff target"); }
    /// Makes the trigger "save ai".
    static Trigger* save_ai_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "save ai"); }
    /// Makes the trigger "load ai".
    static Trigger* load_ai_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "load ai"); }
    /// Makes the trigger "list ai".
    static Trigger* list_ai_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "list ai"); }
    /// Makes the trigger "quest reward".
    static Trigger* quest_reward_command(PlayerbotAI* botAI) { return new ChatCommandTrigger(botAI, "quest reward"); }
};

#endif
