/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDPACKETACTIONCONTEXT_H
#define PLAYERBOTS_WORLDPACKETACTIONCONTEXT_H

#include "AcceptBattlegroundInvitationAction.h"
#include "AcceptDuelAction.h"
#include "AcceptInvitationAction.h"
#include "AcceptQuestAction.h"
#include "AcceptResurrectAction.h"
#include "AreaTriggerAction.h"
#include "ArenaTeamActions.h"
#include "BattleGroundJoinAction.h"
#include "BattleGroundTactics.h"
#include "BuyFailedAction.h"
#include "CheckMountStateAction.h"
#include "EquipAction.h"
#include "GuildAcceptAction.h"
#include "GuildCreateActions.h"
#include "InventoryChangeFailureAction.h"
#include "LeaveGroupAction.h"
#include "LfgActions.h"
#include "LootAction.h"
#include "LootRollAction.h"
#include "NamedObjectContext.h"
#include "PassLeadershipToMasterAction.h"
#include "PetitionSignAction.h"
#include "PetsAction.h"
#include "QuestAction.h"
#include "QuestConfirmAcceptAction.h"
#include "ReadyCheckAction.h"
#include "ReleaseSpiritAction.h"
#include "RememberTaxiAction.h"
#include "ReviveFromCorpseAction.h"
#include "RewardAction.h"
#include "SeeSpellAction.h"
#include "TalkToQuestGiverAction.h"
#include "TellMasterAction.h"
#include "TradeStatusAction.h"
#include "TradeStatusExtendedAction.h"
#include "UseMeetingStoneAction.h"

class PlayerbotAI;

/// The names of all actions for messages of the server.
class WorldPacketActionContext : public NamedObjectContext<Action>
{
public:
    /// Fills the list of names.
    WorldPacketActionContext()
    {
        creators["accept invitation"] = &WorldPacketActionContext::accept_invitation;
        creators["give leader in dungeon"] = &WorldPacketActionContext::give_leader_in_dungeon;
        creators["buy failed"] = &WorldPacketActionContext::buy_failed;
        creators["accept summon"] = &WorldPacketActionContext::accept_summon;
        creators["tell cannot equip"] = &WorldPacketActionContext::tell_cannot_equip;
        creators["loot roll"] = &WorldPacketActionContext::loot_roll;
        creators["revive from corpse"] = &WorldPacketActionContext::revive_from_corpse;
        creators["find corpse"] = &WorldPacketActionContext::find_corpse;
        creators["auto release"] = &WorldPacketActionContext::auto_release;
        creators["accept resurrect"] = &WorldPacketActionContext::accept_resurrect;
        creators["use meeting stone"] = &WorldPacketActionContext::use_meeting_stone;
        creators["area trigger"] = &WorldPacketActionContext::area_trigger;
        creators["reach area trigger"] = &WorldPacketActionContext::reach_area_trigger;
        creators["check mount state"] = &WorldPacketActionContext::check_mount_state;
        creators["remember taxi"] = &WorldPacketActionContext::remember_taxi;
        creators["accept trade"] = &WorldPacketActionContext::accept_trade;
        creators["trade status extended"] = &WorldPacketActionContext::trade_status_extended;
        creators["store loot"] = &WorldPacketActionContext::store_loot;
        creators["self resurrect"] = &WorldPacketActionContext::self_resurrect;
        creators["pet"] = &WorldPacketActionContext::pet;
        creators["equip upgrades packet action"] = &WorldPacketActionContext::equip_upgrades_packet_action;

        // quest
        creators["talk to quest giver"] = &WorldPacketActionContext::turn_in_quest;
        creators["accept quest"] = &WorldPacketActionContext::accept_quest;
        creators["confirm quest"] = &WorldPacketActionContext::confirm_quest;
        creators["accept all quests"] = &WorldPacketActionContext::accept_all_quests;
        creators["accept quest share"] = &WorldPacketActionContext::accept_quest_share;
        creators["quest details"] = &WorldPacketActionContext::quest_details;
        creators["quest update add kill"] = &WorldPacketActionContext::quest_update_add_kill;
        creators["quest update failed"] = &WorldPacketActionContext::quest_update_failed;
        creators["quest update failed timer"] = &WorldPacketActionContext::quest_update_failed_timer;
        creators["quest update complete"] = &WorldPacketActionContext::quest_update_complete;
        creators["turn in query quest"] = &WorldPacketActionContext::turn_in_query_quest;
        creators["quest item push result"] = &WorldPacketActionContext::quest_item_push_result;

        creators["party command"] = &WorldPacketActionContext::party_command;
        creators["accept duel"] = &WorldPacketActionContext::accept_duel;
        creators["ready check"] = &WorldPacketActionContext::ready_check;
        creators["ready check finished"] = &WorldPacketActionContext::ready_check_finished;
        creators["force rebuff"] = &WorldPacketActionContext::force_rebuff;
        creators["ready reply"] = &WorldPacketActionContext::ready_reply;
        creators["uninvite"] = &WorldPacketActionContext::uninvite;
        creators["guild accept"] = &WorldPacketActionContext::guild_accept;
        creators["inventory change failure"] = &WorldPacketActionContext::inventory_change_failure;
        creators["bg status check"] = &WorldPacketActionContext::bg_status_check;
        creators["bg strategy check"] = &WorldPacketActionContext::bg_strategy_check;
        creators["bg status"] = &WorldPacketActionContext::bg_status;
        creators["bg join"] = &WorldPacketActionContext::bg_join;
        creators["bg leave"] = &WorldPacketActionContext::bg_leave;
        creators["arena tactics"] = &WorldPacketActionContext::arena_tactics;
        creators["petition sign"] = &WorldPacketActionContext::petition_sign;
        creators["lfg join"] = &WorldPacketActionContext::lfg_join;
        creators["lfg accept"] = &WorldPacketActionContext::lfg_accept;
        creators["lfg role check"] = &WorldPacketActionContext::lfg_role_check;
        creators["lfg leave"] = &WorldPacketActionContext::lfg_leave;
        creators["lfg teleport"] = &WorldPacketActionContext::lfg_teleport;
        creators["lfg boot vote"] = &WorldPacketActionContext::lfg_boot_vote;
        creators["see spell"] = &WorldPacketActionContext::see_spell;
        creators["arena team accept"] = &WorldPacketActionContext::arena_team_accept;
    }

private:
    /// Makes the action "inventory change failure".
    static Action* inventory_change_failure(PlayerbotAI* botAI) { return new InventoryChangeFailureAction(botAI); }
    /// Makes the action "guild accept".
    static Action* guild_accept(PlayerbotAI* botAI) { return new GuildAcceptAction(botAI); }
    /// Makes the action "uninvite".
    static Action* uninvite(PlayerbotAI* botAI) { return new UninviteAction(botAI); }
    /// Makes the action "ready check finished".
    static Action* ready_check_finished(PlayerbotAI* botAI) { return new FinishReadyCheckAction(botAI); }
    /// Makes the action "ready check".
    static Action* ready_check(PlayerbotAI* botAI) { return new ReadyCheckAction(botAI); }
    /// Makes the action "accept duel".
    static Action* accept_duel(PlayerbotAI* botAI) { return new AcceptDuelAction(botAI); }
    /// Makes the action "force rebuff".
    static Action* force_rebuff(PlayerbotAI* botAI) { return new ForceRebuffAction(botAI); }
    /// Makes the action "ready reply".
    static Action* ready_reply(PlayerbotAI* botAI) { return new ReadyReplyAction(botAI); }
    /// Makes the action "party command".
    static Action* party_command(PlayerbotAI* botAI) { return new PartyCommandAction(botAI); }
    /// Makes the action "store loot".
    static Action* store_loot(PlayerbotAI* botAI) { return new StoreLootAction(botAI); }
    /// Makes the action "accept trade".
    static Action* accept_trade(PlayerbotAI* botAI) { return new TradeStatusAction(botAI); }
    /// Makes the action "trade status extended".
    static Action* trade_status_extended(PlayerbotAI* botAI) { return new TradeStatusExtendedAction(botAI); }
    /// Makes the action "remember taxi".
    static Action* remember_taxi(PlayerbotAI* botAI) { return new RememberTaxiAction(botAI); }
    /// Makes the action "check mount state".
    static Action* check_mount_state(PlayerbotAI* botAI) { return new CheckMountStateAction(botAI); }
    /// Makes the action "area trigger".
    static Action* area_trigger(PlayerbotAI* botAI) { return new AreaTriggerAction(botAI); }
    /// Makes the action "reach area trigger".
    static Action* reach_area_trigger(PlayerbotAI* botAI) { return new ReachAreaTriggerAction(botAI); }
    /// Makes the action "use meeting stone".
    static Action* use_meeting_stone(PlayerbotAI* botAI) { return new UseMeetingStoneAction(botAI); }
    /// Makes the action "accept resurrect".
    static Action* accept_resurrect(PlayerbotAI* botAI) { return new AcceptResurrectAction(botAI); }
    /// Makes the action "find corpse".
    static Action* find_corpse(PlayerbotAI* botAI) { return new FindCorpseAction(botAI); }
    /// Makes the action "auto release".
    static Action* auto_release(PlayerbotAI* botAI) { return new AutoReleaseSpiritAction(botAI); }
    /// Makes the action "revive from corpse".
    static Action* revive_from_corpse(PlayerbotAI* botAI) { return new ReviveFromCorpseAction(botAI); }
    /// Makes the action "accept invitation".
    static Action* accept_invitation(PlayerbotAI* botAI) { return new AcceptInvitationAction(botAI); }
    /// Makes the action "give leader in dungeon".
    static Action* give_leader_in_dungeon(PlayerbotAI* botAI)
    {
        return new GiveLeaderAction(botAI, "I don't know this dungeon, lead the way!");
    }
    /// Makes the action "buy failed".
    static Action* buy_failed(PlayerbotAI* botAI) { return new BuyFailedAction(botAI); }
    /// Makes the action "accept summon".
    static Action* accept_summon(PlayerbotAI* botAI) { return new AcceptSummonAction(botAI); }
    /// Makes the action "tell cannot equip".
    static Action* tell_cannot_equip(PlayerbotAI* botAI) { return new InventoryChangeFailureAction(botAI); }
    /// Makes the action "self resurrect".
    static Action* self_resurrect(PlayerbotAI* botAI) { return new SelfResurrectAction(botAI); }
    /// Makes the action "pet".
    static Action* pet(PlayerbotAI* botAI) { return new PetsAction(botAI); }
    /// Makes the action "equip upgrades packet action".
    static Action* equip_upgrades_packet_action(PlayerbotAI* botAI) { return new EquipUpgradesPacketAction(botAI); }

    // quest
    /// Makes the action "quest update add kill".
    static Action* quest_update_add_kill(PlayerbotAI* botAI) { return new QuestUpdateAddKillAction(botAI); }
    /// Makes the action "quest update failed".
    static Action* quest_update_failed(PlayerbotAI* botAI) { return new QuestUpdateFailedAction(botAI); }
    /// Makes the action "quest update failed timer".
    static Action* quest_update_failed_timer(PlayerbotAI* botAI) { return new QuestUpdateFailedTimerAction(botAI); }
    /// Makes the action "quest update complete".
    static Action* quest_update_complete(PlayerbotAI* botAI) { return new QuestUpdateCompleteAction(botAI); }
    /// Makes the action "quest item push result".
    static Action* quest_item_push_result(PlayerbotAI* botAI) { return new QuestItemPushResultAction(botAI); }

    /// Makes the action "talk to quest giver".
    static Action* turn_in_quest(PlayerbotAI* botAI) { return new TalkToQuestGiverAction(botAI); }
    /// Makes the action "accept quest".
    static Action* accept_quest(PlayerbotAI* botAI) { return new AcceptQuestAction(botAI); }
    /// Makes the action "confirm quest".
    static Action* confirm_quest(PlayerbotAI* botAI) { return new ConfirmQuestAction(botAI); }
    /// Makes the action "accept all quests".
    static Action* accept_all_quests(PlayerbotAI* botAI) { return new AcceptAllQuestsAction(botAI); }
    /// Makes the action "accept quest share".
    static Action* accept_quest_share(PlayerbotAI* botAI) { return new AcceptQuestShareAction(botAI); }
    /// Makes the action "quest details".
    static Action* quest_details(PlayerbotAI* botAI) { return new QuestDetailsAction(botAI); }
    /// Makes the action "turn in query quest".
    static Action* turn_in_query_quest(PlayerbotAI* botAI) { return new TurnInQueryQuestAction(botAI); }
    // static Action* quest_confirm_accept(PlayerbotAI* botAI) { return new QuestConfirmAcceptAction(botAI); }

    /// Makes the action "loot roll".
    static Action* loot_roll(PlayerbotAI* botAI) { return new LootRollAction(botAI); }
    /// Makes the action "bg join".
    static Action* bg_join(PlayerbotAI* botAI) { return new BGJoinAction(botAI); }
    /// Makes the action "bg leave".
    static Action* bg_leave(PlayerbotAI* botAI) { return new BGLeaveAction(botAI); }
    /// Makes the action "bg status".
    static Action* bg_status(PlayerbotAI* botAI) { return new BGStatusAction(botAI); }
    /// Makes the action "bg status check".
    static Action* bg_status_check(PlayerbotAI* botAI) { return new BGStatusCheckAction(botAI); }
    /// Makes the action "bg strategy check".
    static Action* bg_strategy_check(PlayerbotAI* botAI) { return new BGStrategyCheckAction(botAI); }
    /// Makes the action "arena tactics".
    static Action* arena_tactics(PlayerbotAI* botAI) { return new ArenaTactics(botAI); }
    /// Makes the action "petition sign".
    static Action* petition_sign(PlayerbotAI* botAI) { return new PetitionSignAction(botAI); }
    /// Makes the action "lfg teleport".
    static Action* lfg_teleport(PlayerbotAI* botAI) { return new LfgTeleportAction(botAI); }
    /// Makes the action "lfg boot vote".
    static Action* lfg_boot_vote(PlayerbotAI* botAI) { return new LfgBootVoteAction(botAI); }
    /// Makes the action "lfg leave".
    static Action* lfg_leave(PlayerbotAI* botAI) { return new LfgLeaveAction(botAI); }
    /// Makes the action "lfg accept".
    static Action* lfg_accept(PlayerbotAI* botAI) { return new LfgAcceptAction(botAI); }
    /// Makes the action "lfg role check".
    static Action* lfg_role_check(PlayerbotAI* botAI) { return new LfgRoleCheckAction(botAI); }
    /// Makes the action "lfg join".
    static Action* lfg_join(PlayerbotAI* botAI) { return new LfgJoinAction(botAI); }
    /// Makes the action "see spell".
    static Action* see_spell(PlayerbotAI* botAI) { return new SeeSpellAction(botAI); }
    /// Makes the action "arena team accept".
    static Action* arena_team_accept(PlayerbotAI* botAI) { return new ArenaTeamAcceptAction(botAI); }
};

#endif
