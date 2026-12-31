/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CHATACTIONCONTEXT_H
#define PLAYERBOTS_CHATACTIONCONTEXT_H

#include "AddLootAction.h"
#include "AttackAction.h"
#include "AuctionCommandAction.h"
#include "AuctionShortcutAction.h"
#include "BankAction.h"
#include "BuffAction.h"
#include "BuyAction.h"
#include "BuyBackAction.h"
#include "CastCustomSpellAction.h"
#include "ChangeChatAction.h"
#include "ChangeStrategyAction.h"
#include "ChangeTalentsAction.h"
#include "ChatShortcutActions.h"
#include "CheatAction.h"
#include "ChooseTargetActions.h"
#include "CustomStrategyEditAction.h"
#include "DebugAction.h"
#include "DestroyItemAction.h"
#include "DropQuestAction.h"
#include "EquipAction.h"
#include "EquipGlyphsAction.h"
#include "FetchActions.h"
#include "FlagAction.h"
#include "Formations.h"
#include "GlyphActions.h"
#include "GoAction.h"
#include "GossipHelloAction.h"
#include "GuildBankAction.h"
#include "GuildManagementActions.h"
#include "HelpAction.h"
#include "InviteToGroupAction.h"
#include "JumpAction.h"
#include "KeepItemAction.h"
#include "LeaveGroupAction.h"
#include "ListQuestsActions.h"
#include "ListSpellsAction.h"
#include "LockpickAction.h"
#include "LogLevelAction.h"
#include "LootRollAction.h"
#include "LootStrategyAction.h"
#include "MailAction.h"
#include "NamedObjectContext.h"
#include "NewRpgAction.h"
#include "OpenItemAction.h"
#include "OrderActions.h"
#include "PassLeadershipToMasterAction.h"
#include "PetsAction.h"
#include "PositionAction.h"
#include "PullActions.h"
#include "QueryItemUsageAction.h"
#include "QueryQuestAction.h"
#include "QuestRewardAction.h"
#include "RangeAction.h"
#include "ReleaseSpiritAction.h"
#include "RepairAllAction.h"
#include "ResetAiAction.h"
#include "ReviveFromCorpseAction.h"
#include "RewardAction.h"
#include "RtiAction.h"
#include "RtscAction.h"
#include "SaveAiAction.h"
#include "SayAction.h"
#include "SellAction.h"
#include "SendMailAction.h"
#include "SetCraftAction.h"
#include "SetFocusHealTargetsAction.h"
#include "SetHomeAction.h"
#include "ShareQuestAction.h"
#include "SkillAction.h"
#include "SkipSpellsListAction.h"
#include "SpellTargetsActions.h"
#include "StatsAction.h"
#include "TameAction.h"
#include "TaxiAction.h"
#include "TeleportAction.h"
#include "TellCastFailedAction.h"
#include "TellEmblemsAction.h"
#include "TellGlyphsAction.h"
#include "TellItemCountAction.h"
#include "TellLosAction.h"
#include "TellPvpStatsAction.h"
#include "TellReputationAction.h"
#include "TellTargetAction.h"
#include "TradeAction.h"
#include "TrainerAction.h"
#include "UnequipAction.h"
#include "UnlockItemAction.h"
#include "UnlockTradedItemAction.h"
#include "UseItemAction.h"
#include "UseMeetingStoneAction.h"
#include "WaitAction.h"
#include "WaitForAttackAction.h"
#include "WhereAction.h"
#include "WhoAction.h"
#include "WipeAction.h"
#include "WtsAction.h"

/// The names of all actions for orders in the chat.
class ChatActionContext : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    ChatActionContext()
    {
        creators["quest reward"] = &ChatActionContext::quest_reward_command;
        creators["list ai"] = &ChatActionContext::list_ai_command;
        creators["load ai"] = &ChatActionContext::load_ai_command;
        creators["save ai"] = &ChatActionContext::save_ai_command;
        creators["buff target"] = &ChatActionContext::buff_target_command;
        creators["revive target"] = &ChatActionContext::revive_target_command;
        creators["boost target"] = &ChatActionContext::boost_target_command;
        creators["get"] = &ChatActionContext::get_command;
        creators["find"] = &ChatActionContext::find_command;
        creators["survey"] = &ChatActionContext::survey_command;
        creators["order"] = &ChatActionContext::order_command;
        creators["follow target"] = &ChatActionContext::follow_target_command;
        creators["glyph"] = &ChatActionContext::glyph_command;
        creators["wait"] = &ChatActionContext::wait_command;
        creators["skill"] = &ChatActionContext::skill_command;
        creators["where"] = &ChatActionContext::where_command;
        creators["ah"] = &ChatActionContext::ah_command;
        creators["auction"] = &ChatActionContext::auction_command;
        creators["bb"] = &ChatActionContext::bb_command;
        creators["keep"] = &ChatActionContext::keep_command;
        creators["open items"] = &ChatActionContext::open_items;
        creators["unlock items"] = &ChatActionContext::unlock_items;
        creators["lockpick"] = &ChatActionContext::lockpick;
        creators["unlock traded item"] = &ChatActionContext::unlock_traded_item;
        creators["range"] = &ChatActionContext::range;
        creators["stats"] = &ChatActionContext::stats;
        creators["quests"] = &ChatActionContext::quests;
        creators["leave"] = &ChatActionContext::leave;
        creators["reputation"] = &ChatActionContext::reputation;
        creators["tell pvp stats"] = &ChatActionContext::tell_pvp_stats;
        creators["log"] = &ChatActionContext::log;
        creators["los"] = &ChatActionContext::los;
        creators["rpg status"] = &ChatActionContext::rpg_status;
        creators["rpg do quest"] = &ChatActionContext::rpg_do_quest;
        creators["rpg only"] = &ChatActionContext::rpg_only;
        creators["doquest"] = &ChatActionContext::doquest;
        creators["aura"] = &ChatActionContext::aura;
        creators["drop"] = &ChatActionContext::drop;
        creators["clean quest log"] = &ChatActionContext::clean_quest_log;
        creators["share"] = &ChatActionContext::share;
        creators["query quest"] = &ChatActionContext::query_quest;
        creators["query item usage"] = &ChatActionContext::query_item_usage;
        creators["ll"] = &ChatActionContext::ll;
        creators["ss"] = &ChatActionContext::ss;
        creators["add all loot"] = &ChatActionContext::add_all_loot;
        creators["release"] = &ChatActionContext::release;
        creators["repop"] = &ChatActionContext::repop;
        creators["teleport"] = &ChatActionContext::teleport;
        creators["taxi"] = &ChatActionContext::taxi;
        creators["repair"] = &ChatActionContext::repair;
        creators["emblems"] = &ChatActionContext::emblems;
        creators["use"] = &ChatActionContext::use;
        creators["item count"] = &ChatActionContext::item_count;
        creators["equip"] = &ChatActionContext::equip;
        creators["unequip"] = &ChatActionContext::unequip;
        creators["sell"] = &ChatActionContext::sell;
        creators["buy"] = &ChatActionContext::buy;
        creators["reward"] = &ChatActionContext::reward;
        creators["trade"] = &ChatActionContext::trade;
        creators["talents"] = &ChatActionContext::talents;
        creators["spells"] = &ChatActionContext::spells;
        creators["co"] = &ChatActionContext::co;
        creators["nc"] = &ChatActionContext::nc;
        creators["de"] = &ChatActionContext::dead;
        creators["trainer"] = &ChatActionContext::trainer;
        creators["maintenance"] = &ChatActionContext::maintenance;
        creators["remove glyph"] = &ChatActionContext::remove_glyph;
        creators["autogear"] = &ChatActionContext::autogear;
        creators["autogear bis"] = &ChatActionContext::autogear_bis;
        creators["equip upgrade"] = &ChatActionContext::equip_upgrade;
        creators["attack my target"] = &ChatActionContext::attack_my_target;
        creators["pull my target"] = &ChatActionContext::pull_my_target;
        creators["pull rti target"] = &ChatActionContext::pull_rti_target;
        creators["chat"] = &ChatActionContext::chat;
        creators["home"] = &ChatActionContext::home;
        creators["destroy"] = &ChatActionContext::destroy;
        creators["reset botAI"] = &ChatActionContext::reset_ai;
        creators["reset ai soft"] = &ChatActionContext::reset_ai_soft;
        creators["buff"] = &ChatActionContext::buff;
        creators["help"] = &ChatActionContext::help;
        creators["gb"] = &ChatActionContext::gb;
        creators["bank"] = &ChatActionContext::bank;
        creators["follow chat shortcut"] = &ChatActionContext::follow_chat_shortcut;
        creators["stay chat shortcut"] = &ChatActionContext::stay_chat_shortcut;
        creators["guard chat shortcut"] = &ChatActionContext::guard_chat_shortcut;
        creators["wander chat shortcut"] = &ChatActionContext::wander_chat_shortcut;
        creators["free chat shortcut"] = &ChatActionContext::free_chat_shortcut;
        creators["flee chat shortcut"] = &ChatActionContext::flee_chat_shortcut;
        creators["runaway chat shortcut"] = &ChatActionContext::runaway_chat_shortcut;
        creators["move from group chat shortcut"] = &ChatActionContext::move_from_group_chat_shortcut;
        creators["grind chat shortcut"] = &ChatActionContext::grind_chat_shortcut;
        creators["tank attack chat shortcut"] = &ChatActionContext::tank_attack_chat_shortcut;
        creators["gossip hello"] = &ChatActionContext::gossip_hello;
        creators["cast custom spell"] = &ChatActionContext::cast_custom_spell;
        creators["cast custom nc spell"] = &ChatActionContext::cast_custom_nc_spell;
        creators["invite"] = &ChatActionContext::invite;
        creators["spell"] = &ChatActionContext::spell;
        creators["rti"] = &ChatActionContext::rti;
        creators["spirit healer"] = &ChatActionContext::spirit_healer;
        creators["position"] = &ChatActionContext::position;
        creators["tell target"] = &ChatActionContext::tell_target;
        creators["target me"] = &ChatActionContext::target_requester;
        creators["summon"] = &ChatActionContext::summon;
        creators["who"] = &ChatActionContext::who;
        creators["max dps chat shortcut"] = &ChatActionContext::max_dps_chat_shortcut;
        creators["tell attackers"] = &ChatActionContext::tell_attackers;
        creators["formation"] = &ChatActionContext::formation;
        creators["sendmail"] = &ChatActionContext::sendmail;
        creators["mail"] = &ChatActionContext::mail;
        creators["go"] = &ChatActionContext::go;
        creators["debug"] = &ChatActionContext::debug;
        creators["cdebug"] = &ChatActionContext::debug;
        creators["cs"] = &ChatActionContext::cs;
        creators["wts"] = &ChatActionContext::wts;
        creators["craft"] = &ChatActionContext::craft;
        creators["flag"] = &ChatActionContext::flag;
        creators["jump"] = &ChatActionContext::jump;
        creators["give leader"] = &ChatActionContext::give_leader;
        creators["cheat"] = &ChatActionContext::cheat;
        creators["ginvite"] = &ChatActionContext::ginvite;
        creators["guild promote"] = &ChatActionContext::guild_promote;
        creators["guild demote"] = &ChatActionContext::guild_demote;
        creators["guild remove"] = &ChatActionContext::guild_remove;
        creators["guild leave"] = &ChatActionContext::guild_leave;
        creators["guild join"] = &ChatActionContext::guild_join;
        creators["guild leader"] = &ChatActionContext::guild_leader;
        creators["rtsc"] = &ChatActionContext::rtsc;
        creators["tell estimated dps"] = &ChatActionContext::tell_estimated_dps;
        creators["join"] = &ChatActionContext::join;
        creators["lfg"] = &ChatActionContext::lfg;
        creators["calc"] = &ChatActionContext::calc;
        creators["wipe"] = &ChatActionContext::wipe;
        creators["tame"] = &ChatActionContext::tame;
        creators["glyphs"] = &ChatActionContext::glyphs;            // Added for custom Glyphs
        creators["glyph equip"] = &ChatActionContext::glyph_equip;  // Added for custom Glyphs
        creators["pet"] = &ChatActionContext::pet;
        creators["pet attack"] = &ChatActionContext::pet_attack;
        creators["roll"] = &ChatActionContext::roll_action;
        creators["wait for attack time"] = &ChatActionContext::wait_for_attack_time;
        creators["focus heal targets"] = &ChatActionContext::focus_heal_targets;
        creators["speak"] = &ChatActionContext::speak;
    }

private:
    /// Makes the action "open items".
    static Action* open_items(PlayerbotAI* botAI) { return new OpenItemAction(botAI); }
    /// Makes the action "unlock items".
    static Action* unlock_items(PlayerbotAI* botAI) { return new UnlockItemAction(botAI); }
    /// Makes the action "lockpick".
    static Action* lockpick(PlayerbotAI* botAI) { return new LockpickAction(botAI); }
    /// Makes the action "unlock traded item".
    static Action* unlock_traded_item(PlayerbotAI* botAI) { return new UnlockTradedItemAction(botAI); }
    /// Makes the action "range".
    static Action* range(PlayerbotAI* botAI) { return new RangeAction(botAI); }
    /// Makes the action "flag".
    static Action* flag(PlayerbotAI* botAI) { return new FlagAction(botAI); }
    /// Makes the action "jump".
    static Action* jump(PlayerbotAI* botAI) { return new JumpAction(botAI); }
    /// Makes the action "craft".
    static Action* craft(PlayerbotAI* botAI) { return new SetCraftAction(botAI); }
    /// Makes the action "wts".
    static Action* wts(PlayerbotAI* botAI) { return new WtsAction(botAI); }
    /// Makes the action "cs".
    static Action* cs(PlayerbotAI* botAI) { return new CustomStrategyEditAction(botAI); }
    /// Makes the action "debug" and "cdebug".
    static Action* debug(PlayerbotAI* botAI) { return new DebugAction(botAI); }
    /// Makes the action "mail".
    static Action* mail(PlayerbotAI* botAI) { return new MailAction(botAI); }
    /// Makes the action "go".
    static Action* go(PlayerbotAI* botAI) { return new GoAction(botAI); }
    /// Makes the action "sendmail".
    static Action* sendmail(PlayerbotAI* botAI) { return new SendMailAction(botAI); }
    /// Makes the action "formation".
    static Action* formation(PlayerbotAI* botAI) { return new SetFormationAction(botAI); }
    /// Makes the action "tell attackers".
    static Action* tell_attackers(PlayerbotAI* botAI) { return new TellAttackersAction(botAI); }
    /// Makes the action "max dps chat shortcut".
    static Action* max_dps_chat_shortcut(PlayerbotAI* botAI) { return new MaxDpsChatShortcutAction(botAI); }
    /// Makes the action "who".
    static Action* who(PlayerbotAI* botAI) { return new WhoAction(botAI); }
    /// Makes the action "summon".
    static Action* summon(PlayerbotAI* botAI) { return new SummonAction(botAI); }
    /// Makes the action "tell target".
    static Action* tell_target(PlayerbotAI* botAI) { return new TellTargetAction(botAI); }
    /// Makes the action "target me".
    static Action* target_requester(PlayerbotAI* botAI) { return new TargetRequesterAction(botAI); }
    /// Makes the action "position".
    static Action* position(PlayerbotAI* botAI) { return new PositionAction(botAI); }
    /// Makes the action "spirit healer".
    static Action* spirit_healer(PlayerbotAI* botAI) { return new SpiritHealerAction(botAI); }
    /// Makes the action "rti".
    static Action* rti(PlayerbotAI* botAI) { return new RtiAction(botAI); }
    /// Makes the action "invite".
    static Action* invite(PlayerbotAI* botAI) { return new InviteToGroupAction(botAI); }
    /// Makes the action "lfg".
    static Action* lfg(PlayerbotAI* botAI) { return new LfgAction(botAI); }
    /// Makes the action "spell".
    static Action* spell(PlayerbotAI* botAI) { return new TellSpellAction(botAI); }
    /// Makes the action "cast custom spell".
    static Action* cast_custom_spell(PlayerbotAI* botAI) { return new CastCustomSpellAction(botAI); }
    /// Makes the action "cast custom nc spell".
    static Action* cast_custom_nc_spell(PlayerbotAI* botAI) { return new CastCustomNcSpellAction(botAI); }
    /// Makes the action "tank attack chat shortcut".
    static Action* tank_attack_chat_shortcut(PlayerbotAI* botAI) { return new TankAttackChatShortcutAction(botAI); }
    /// Makes the action "grind chat shortcut".
    static Action* grind_chat_shortcut(PlayerbotAI* botAI) { return new GrindChatShortcutAction(botAI); }
    /// Makes the action "flee chat shortcut".
    static Action* flee_chat_shortcut(PlayerbotAI* botAI) { return new FleeChatShortcutAction(botAI); }
    /// Makes the action "runaway chat shortcut".
    static Action* runaway_chat_shortcut(PlayerbotAI* botAI) { return new GoawayChatShortcutAction(botAI); }
    /// Makes the action "stay chat shortcut".
    static Action* stay_chat_shortcut(PlayerbotAI* botAI) { return new StayChatShortcutAction(botAI); }
    /// Makes the action "guard chat shortcut".
    static Action* guard_chat_shortcut(PlayerbotAI* botAI) { return new GuardChatShortcutAction(botAI); }
    /// Makes the action "wander chat shortcut".
    static Action* wander_chat_shortcut(PlayerbotAI* botAI) { return new WanderChatShortcutAction(botAI); }
    /// Makes the action "free chat shortcut".
    static Action* free_chat_shortcut(PlayerbotAI* botAI) { return new FreeChatShortcutAction(botAI); }
    /// Makes the action "follow chat shortcut".
    static Action* follow_chat_shortcut(PlayerbotAI* botAI) { return new FollowChatShortcutAction(botAI); }
    /// Makes the action "move from group chat shortcut".
    static Action* move_from_group_chat_shortcut(PlayerbotAI* botAI)
    {
        return new MoveFromGroupChatShortcutAction(botAI);
    }
    /// Makes the action "gb".
    static Action* gb(PlayerbotAI* botAI) { return new GuildBankAction(botAI); }
    /// Makes the action "bank".
    static Action* bank(PlayerbotAI* botAI) { return new BankAction(botAI); }
    /// Makes the action "help".
    static Action* help(PlayerbotAI* botAI) { return new HelpAction(botAI); }
    /// Makes the action "buff".
    static Action* buff(PlayerbotAI* botAI) { return new BuffAction(botAI); }
    /// Makes the action "destroy".
    static Action* destroy(PlayerbotAI* botAI) { return new DestroyItemAction(botAI); }
    /// Makes the action "home".
    static Action* home(PlayerbotAI* botAI) { return new SetHomeAction(botAI); }
    /// Makes the action "chat".
    static Action* chat(PlayerbotAI* botAI) { return new ChangeChatAction(botAI); }
    /// Makes the action "attack my target".
    static Action* attack_my_target(PlayerbotAI* botAI) { return new AttackMyTargetAction(botAI); }
    /// Makes the action "pull my target".
    static Action* pull_my_target(PlayerbotAI* botAI) { return new PullMyTargetAction(botAI); }
    /// Makes the action "pull rti target".
    static Action* pull_rti_target(PlayerbotAI* botAI) { return new PullRtiTargetAction(botAI); }
    /// Makes the action "trainer".
    static Action* trainer(PlayerbotAI* botAI) { return new TrainerAction(botAI); }
    /// Makes the action "maintenance".
    static Action* maintenance(PlayerbotAI* botAI) { return new MaintenanceAction(botAI); }
    /// Makes the action "remove glyph".
    static Action* remove_glyph(PlayerbotAI* botAI) { return new RemoveGlyphAction(botAI); }
    /// Makes the action "autogear".
    static Action* autogear(PlayerbotAI* botAI) { return new AutoGearAction(botAI); }
    /// Makes the action "autogear bis".
    static Action* autogear_bis(PlayerbotAI* botAI) { return new BisGearAction(botAI); }
    /// Makes the action "equip upgrade".
    static Action* equip_upgrade(PlayerbotAI* botAI) { return new EquipUpgradeAction(botAI); }
    /// Makes the action "co".
    static Action* co(PlayerbotAI* botAI) { return new ChangeCombatStrategyAction(botAI); }
    /// Makes the action "nc".
    static Action* nc(PlayerbotAI* botAI) { return new ChangeNonCombatStrategyAction(botAI); }
    /// Makes the action "de".
    static Action* dead(PlayerbotAI* botAI) { return new ChangeDeadStrategyAction(botAI); }
    /// Makes the action "spells".
    static Action* spells(PlayerbotAI* botAI) { return new ListSpellsAction(botAI); }
    /// Makes the action "talents".
    static Action* talents(PlayerbotAI* botAI) { return new ChangeTalentsAction(botAI); }

    /// Makes the action "equip".
    static Action* equip(PlayerbotAI* botAI) { return new EquipAction(botAI); }
    /// Makes the action "unequip".
    static Action* unequip(PlayerbotAI* botAI) { return new UnequipAction(botAI); }
    /// Makes the action "sell".
    static Action* sell(PlayerbotAI* botAI) { return new SellAction(botAI); }
    /// Makes the action "buy".
    static Action* buy(PlayerbotAI* botAI) { return new BuyAction(botAI); }
    /// Makes the action "reward".
    static Action* reward(PlayerbotAI* botAI) { return new RewardAction(botAI); }
    /// Makes the action "trade".
    static Action* trade(PlayerbotAI* botAI) { return new TradeAction(botAI); }

    /// Makes the action "item count".
    static Action* item_count(PlayerbotAI* botAI) { return new TellItemCountAction(botAI); }
    /// Makes the action "use".
    static Action* use(PlayerbotAI* botAI) { return new UseItemAction(botAI); }
    /// Makes the action "repair".
    static Action* repair(PlayerbotAI* botAI) { return new RepairAllAction(botAI); }
    /// Makes the action "emblems".
    static Action* emblems(PlayerbotAI* botAI) { return new TellEmblemsAction(botAI); }
    /// Makes the action "taxi".
    static Action* taxi(PlayerbotAI* botAI) { return new TaxiAction(botAI); }
    /// Makes the action "teleport".
    static Action* teleport(PlayerbotAI* botAI) { return new TeleportAction(botAI); }
    /// Makes the action "release".
    static Action* release(PlayerbotAI* botAI) { return new ReleaseSpiritAction(botAI); }
    /// Makes the action "repop".
    static Action* repop(PlayerbotAI* botAI) { return new RepopAction(botAI); }
    /// Makes the action "query item usage".
    static Action* query_item_usage(PlayerbotAI* botAI) { return new QueryItemUsageAction(botAI); }
    /// Makes the action "query quest".
    static Action* query_quest(PlayerbotAI* botAI) { return new QueryQuestAction(botAI); }
    /// Makes the action "drop".
    static Action* drop(PlayerbotAI* botAI) { return new DropQuestAction(botAI); }
    /// Makes the action "clean quest log".
    static Action* clean_quest_log(PlayerbotAI* botAI) { return new CleanQuestLogAction(botAI); }
    /// Makes the action "share".
    static Action* share(PlayerbotAI* botAI) { return new ShareQuestAction(botAI); }
    /// Makes the action "stats".
    static Action* stats(PlayerbotAI* botAI) { return new StatsAction(botAI); }
    /// Makes the action "quests".
    static Action* quests(PlayerbotAI* botAI) { return new ListQuestsAction(botAI); }
    /// Makes the action "leave".
    static Action* leave(PlayerbotAI* botAI) { return new LeaveGroupAction(botAI); }
    /// Makes the action "reputation".
    static Action* reputation(PlayerbotAI* botAI) { return new TellReputationAction(botAI); }
    /// Makes the action "tell pvp stats".
    static Action* tell_pvp_stats(PlayerbotAI* botAI) { return new TellPvpStatsAction(botAI); }
    /// Makes the action "log".
    static Action* log(PlayerbotAI* botAI) { return new LogLevelAction(botAI); }
    /// Makes the action "los".
    static Action* los(PlayerbotAI* botAI) { return new TellLosAction(botAI); }
    /// Makes the action "rpg status".
    static Action* rpg_status(PlayerbotAI* botAI) { return new TellRpgStatusAction(botAI); }
    /// Makes the action "doquest".
    static Action* doquest(PlayerbotAI* botAI) { return new OnlyQuestsAction(botAI); }
    /// Makes the action "rpg do quest".
    static Action* rpg_do_quest(PlayerbotAI* botAI) { return new StartRpgDoQuestAction(botAI); }
    /// Makes the action "rpg only".
    static Action* rpg_only(PlayerbotAI* botAI) { return new RpgOnlyAction(botAI); }
    /// Makes the action "aura".
    static Action* aura(PlayerbotAI* botAI) { return new TellAuraAction(botAI); }
    /// Makes the action "ll".
    static Action* ll(PlayerbotAI* botAI) { return new LootStrategyAction(botAI); }
    /// Makes the action "ss".
    static Action* ss(PlayerbotAI* botAI) { return new SkipSpellsListAction(botAI); }
    /// Makes the action "add all loot".
    static Action* add_all_loot(PlayerbotAI* botAI) { return new AddAllLootAction(botAI); }
    /// Makes the action "reset botAI".
    static Action* reset_ai(PlayerbotAI* botAI) { return new ResetAiAction(botAI); }
    /// Makes the action "reset ai soft".
    static Action* reset_ai_soft(PlayerbotAI* botAI) { return new ResetAiAction(botAI, /*isFull*/ false); }
    /// Makes the action "gossip hello".
    static Action* gossip_hello(PlayerbotAI* botAI) { return new GossipHelloAction(botAI); }
    /// Makes the action "give leader".
    static Action* give_leader(PlayerbotAI* botAI) { return new GiveLeaderAction(botAI); }
    /// Makes the action "cheat".
    static Action* cheat(PlayerbotAI* botAI) { return new CheatAction(botAI); }
    /// Makes the action "ginvite".
    static Action* ginvite(PlayerbotAI* botAI) { return new GuildInviteAction(botAI); }
    /// Makes the action "guild promote".
    static Action* guild_promote(PlayerbotAI* botAI) { return new GuildPromoteAction(botAI); }
    /// Makes the action "guild demote".
    static Action* guild_demote(PlayerbotAI* botAI) { return new GuildDemoteAction(botAI); }
    /// Makes the action "guild remove".
    static Action* guild_remove(PlayerbotAI* botAI) { return new GuildRemoveAction(botAI); }
    /// Makes the action "guild leave".
    static Action* guild_leave(PlayerbotAI* botAI) { return new GuildLeaveAction(botAI); }
    /// Makes the action "guild join".
    static Action* guild_join(PlayerbotAI* botAI) { return new GuildJoinAction(botAI); }
    /// Makes the action "guild leader".
    static Action* guild_leader(PlayerbotAI* botAI) { return new GuildLeaderAction(botAI); }
    /// Makes the action "rtsc".
    static Action* rtsc(PlayerbotAI* botAI) { return new RTSCAction(botAI); }
    /// Makes the action "tell estimated dps".
    static Action* tell_estimated_dps(PlayerbotAI* botAI) { return new TellEstimatedDpsAction(botAI); }
    /// Makes the action "join".
    static Action* join(PlayerbotAI* botAI) { return new JoinGroupAction(botAI); }
    /// Makes the action "calc".
    static Action* calc(PlayerbotAI* botAI) { return new TellCalculateItemAction(botAI); }
    /// Makes the action "wipe".
    static Action* wipe(PlayerbotAI* botAI) { return new WipeAction(botAI); }
    /// Makes the action "tame".
    static Action* tame(PlayerbotAI* botAI) { return new TameAction(botAI); }
    /// Makes the action "glyphs".
    static Action* glyphs(PlayerbotAI* botAI) { return new TellGlyphsAction(botAI); }  // Added for custom Glyphs
    /// Makes the action "glyph equip".
    static Action* glyph_equip(PlayerbotAI* botAI) { return new EquipGlyphsAction(botAI); }  // Added for custom Glyphs
    /// Makes the action "pet".
    static Action* pet(PlayerbotAI* botAI) { return new PetsAction(botAI); }
    /// Makes the action "pet attack".
    static Action* pet_attack(PlayerbotAI* botAI) { return new PetsAction(botAI, "attack"); }
    /// Makes the action "roll".
    static Action* roll_action(PlayerbotAI* botAI) { return new RollAction(botAI); }
    /// Makes the action "wait for attack time".
    static Action* wait_for_attack_time(PlayerbotAI* botAI) { return new SetWaitForAttackTimeAction(botAI); }
    /// Makes the action "focus heal targets".
    static Action* focus_heal_targets(PlayerbotAI* botAI) { return new SetFocusHealTargetsAction(botAI); }
    /// Makes the action "speak".
    static Action* speak(PlayerbotAI* botAI) { return new SpeakAction(botAI); }
    /// Makes the action "keep".
    static Action* keep_command(PlayerbotAI* botAI) { return new KeepItemAction(botAI); }
    /// Makes the action "bb".
    static Action* bb_command(PlayerbotAI* botAI) { return new BuyBackAction(botAI); }
    /// Makes the action "auction".
    static Action* auction_command(PlayerbotAI* botAI) { return new AuctionCommandAction(botAI); }
    /// Makes the action "ah".
    static Action* ah_command(PlayerbotAI* botAI) { return new AuctionShortcutAction(botAI); }
    /// Makes the action "where".
    static Action* where_command(PlayerbotAI* botAI) { return new WhereAction(botAI); }
    /// Makes the action "skill".
    static Action* skill_command(PlayerbotAI* botAI) { return new SkillAction(botAI); }
    /// Makes the action "wait".
    static Action* wait_command(PlayerbotAI* botAI) { return new WaitAction(botAI); }
    /// Makes the action "glyph".
    static Action* glyph_command(PlayerbotAI* botAI) { return new GlyphAction(botAI); }
    /// Makes the action "follow target".
    static Action* follow_target_command(PlayerbotAI* botAI) { return new FollowTargetAction(botAI); }
    /// Makes the action "order".
    static Action* order_command(PlayerbotAI* botAI) { return new CombatOrderAction(botAI); }
    /// Makes the action "survey".
    static Action* survey_command(PlayerbotAI* botAI) { return new SurveyAction(botAI); }
    /// Makes the action "find".
    static Action* find_command(PlayerbotAI* botAI) { return new FindObjectAction(botAI); }
    /// Makes the action "get".
    static Action* get_command(PlayerbotAI* botAI) { return new GetObjectAction(botAI); }
    /// Makes the action "boost target".
    static Action* boost_target_command(PlayerbotAI* botAI) { return new SetSpellTargetsAction(botAI, "boost target"); }
    /// Makes the action "revive target".
    static Action* revive_target_command(PlayerbotAI* botAI)
    {
        return new SetSpellTargetsAction(botAI, "revive target");
    }
    /// Makes the action "buff target".
    static Action* buff_target_command(PlayerbotAI* botAI) { return new SetSpellTargetsAction(botAI, "buff target"); }
    /// Makes the action "save ai".
    static Action* save_ai_command(PlayerbotAI* botAI) { return new SaveAiAction(botAI, "save ai"); }
    /// Makes the action "load ai".
    static Action* load_ai_command(PlayerbotAI* botAI) { return new SaveAiAction(botAI, "load ai"); }
    /// Makes the action "list ai".
    static Action* list_ai_command(PlayerbotAI* botAI) { return new SaveAiAction(botAI, "list ai"); }
    /// Makes the action "quest reward".
    static Action* quest_reward_command(PlayerbotAI* botAI) { return new QuestRewardAction(botAI); }
};

#endif
