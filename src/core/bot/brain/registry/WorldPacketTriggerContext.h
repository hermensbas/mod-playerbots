/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_WORLDPACKETTRIGGERCONTEXT_H
#define PLAYERBOTS_WORLDPACKETTRIGGERCONTEXT_H

#include "NamedObjectContext.h"
#include "RangeTriggers.h"
#include "WithinAreaTrigger.h"
#include "WorldPacketTrigger.h"

/// The names of all messages of the server that a bot listens to.
class WorldPacketTriggerContext : public NamedObjectContext<Trigger>
{
public:
    /// Fills the list of names.
    WorldPacketTriggerContext()
    {
        creators["gossip hello"] = &WorldPacketTriggerContext::gossip_hello;
        creators["group invite"] = &WorldPacketTriggerContext::group_invite;
        creators["group set leader"] = &WorldPacketTriggerContext::group_set_leader;
        creators["buy failed"] = &WorldPacketTriggerContext::buy_failed;
        creators["summon request"] = &WorldPacketTriggerContext::summon_request;
        creators["cannot equip"] = &WorldPacketTriggerContext::cannot_equip;
        creators["use game object"] = &WorldPacketTriggerContext::use_game_object;
        creators["loot roll"] = &WorldPacketTriggerContext::loot_roll;
        creators["resurrect request"] = &WorldPacketTriggerContext::resurrect_request;
        creators["area trigger"] = &WorldPacketTriggerContext::area_trigger;
        creators["within area trigger"] = &WorldPacketTriggerContext::within_area_trigger;
        creators["check mount state"] = &WorldPacketTriggerContext::check_mount_state;
        creators["activate taxi"] = &WorldPacketTriggerContext::taxi;
        creators["trade status"] = &WorldPacketTriggerContext::trade_status;
        creators["trade status extended"] = &WorldPacketTriggerContext::trade_status_extended;
        creators["loot response"] = &WorldPacketTriggerContext::loot_response;

        // quest
        creators["complete quest"] = &WorldPacketTriggerContext::complete_quest;
        creators["accept quest"] = &WorldPacketTriggerContext::accept_quest;
        creators["confirm quest"] = &WorldPacketTriggerContext::quest_confirm_accept;
        creators["quest share"] = &WorldPacketTriggerContext::quest_share;
        creators["quest details"] = &WorldPacketTriggerContext::quest_details;
        creators["quest update add kill"] = &WorldPacketTriggerContext::quest_update_add_kill;
        creators["quest update failed"] = &WorldPacketTriggerContext::quest_update_failed;
        creators["quest update failed timer"] = &WorldPacketTriggerContext::quest_update_failed_timer;
        creators["quest update complete"] = &WorldPacketTriggerContext::quest_update_complete;
        creators["questgiver quest details"] = &WorldPacketTriggerContext::questgiver_quest_details;

        creators["item push result"] = &WorldPacketTriggerContext::item_push_result;
        creators["loot roll won"] = &WorldPacketTriggerContext::loot_roll_won;
        creators["party command"] = &WorldPacketTriggerContext::party_command;
        creators["taxi done"] = &WorldPacketTriggerContext::taxi_done;
        creators["duel requested"] = &WorldPacketTriggerContext::duel_requested;
        creators["ready check"] = &WorldPacketTriggerContext::ready_check;
        creators["ready check finished"] = &WorldPacketTriggerContext::ready_check_finished;
        creators["uninvite"] = &WorldPacketTriggerContext::uninvite;
        creators["uninvite guid"] = &WorldPacketTriggerContext::uninvite_guid;
        creators["lfg proposal"] = &WorldPacketTriggerContext::lfg_proposal;
        creators["lfg role check"] = &WorldPacketTriggerContext::lfg_role_check;
        creators["guild invite"] = &WorldPacketTriggerContext::guild_invite;
        creators["petition offer"] = &WorldPacketTriggerContext::petition_offer;
        creators["lfg teleport"] = &WorldPacketTriggerContext::lfg_teleport;
        creators["lfg boot vote"] = &WorldPacketTriggerContext::lfg_boot_vote;
        creators["inventory change failure"] = &WorldPacketTriggerContext::inventory_change_failure;
        creators["bg status"] = &WorldPacketTriggerContext::bg_status;
        creators["levelup"] = &WorldPacketTriggerContext::levelup;
        creators["xpgain"] = &WorldPacketTriggerContext::xpgain;
        creators["see spell"] = &WorldPacketTriggerContext::seespell;
        creators["release spirit"] = &WorldPacketTriggerContext::release_spirit;
        creators["revive from corpse"] = &WorldPacketTriggerContext::revive_from_corpse;
        creators["receive emote"] = &WorldPacketTriggerContext::receive_emote;
        creators["receive text emote"] = &WorldPacketTriggerContext::receive_text_emote;
        creators["arena team invite"] = &WorldPacketTriggerContext::arena_team_invite;
        creators["group list"] = &WorldPacketTriggerContext::group_list;
    }

private:
    /// Makes the trigger "inventory change failure".
    static Trigger* inventory_change_failure(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "inventory change failure");
    }
    /// Makes the trigger "guild invite".
    static Trigger* guild_invite(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "guild invite"); }
    /// Makes the trigger "lfg teleport".
    static Trigger* lfg_teleport(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "lfg teleport"); }
    /// Makes the trigger "lfg boot vote".
    static Trigger* lfg_boot_vote(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "lfg boot vote"); }
    /// Makes the trigger "lfg proposal".
    static Trigger* lfg_proposal(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "lfg proposal"); }
    /// Makes the trigger "lfg role check".
    static Trigger* lfg_role_check(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "lfg role check"); }
    /// Makes the trigger "uninvite".
    static Trigger* uninvite(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "uninvite"); }
    /// Makes the trigger "uninvite guid".
    static Trigger* uninvite_guid(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "uninvite guid"); }
    /// Makes the trigger "ready check finished".
    static Trigger* ready_check_finished(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "ready check finished");
    }
    /// Makes the trigger "ready check".
    static Trigger* ready_check(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "ready check"); }
    /// Makes the trigger "duel requested".
    static Trigger* duel_requested(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "duel requested"); }
    /// Makes the trigger "taxi done".
    static Trigger* taxi_done(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "taxi done"); }
    /// Makes the trigger "party command".
    static Trigger* party_command(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "party command"); }
    /// Makes the trigger "item push result".
    static Trigger* item_push_result(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "item push result"); }
    /// Makes the trigger "loot roll won".
    static Trigger* loot_roll_won(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "loot roll won"); }

    // quest
    /// Makes the trigger "quest update add kill".
    static Trigger* quest_update_add_kill(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "quest update add kill");
    }
    /// Makes the trigger "quest update failed".
    static Trigger* quest_update_failed(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "quest update failed");
    }
    /// Makes the trigger "quest update failed timer".
    static Trigger* quest_update_failed_timer(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "quest update failed timer");
    }
    /// Makes the trigger "quest update complete".
    static Trigger* quest_update_complete(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "quest update complete");
    }
    /// Makes the trigger "complete quest".
    static Trigger* complete_quest(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "complete quest"); }
    /// Makes the trigger "accept quest".
    static Trigger* accept_quest(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "accept quest"); }
    /// Makes the trigger "confirm quest".
    static Trigger* quest_confirm_accept(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "confirm quest"); }
    /// Makes the trigger "quest share".
    static Trigger* quest_share(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "quest share"); }
    /// Makes the trigger "quest details".
    static Trigger* quest_details(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "quest details"); }
    /// Makes the trigger "questgiver quest details".
    static Trigger* questgiver_quest_details(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "questgiver quest details");
    }

    /// Makes the trigger "loot response".
    static Trigger* loot_response(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "loot response"); }
    /// Makes the trigger "trade status".
    static Trigger* trade_status(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "trade status"); }
    /// Makes the trigger "trade status extended".
    static Trigger* trade_status_extended(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "trade status extended");
    }
    /// Makes the trigger "cannot equip".
    static Trigger* cannot_equip(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "cannot equip"); }
    /// Makes the trigger "check mount state".
    static Trigger* check_mount_state(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "check mount state"); }
    /// Makes the trigger "area trigger".
    static Trigger* area_trigger(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "area trigger"); }
    /// Makes the trigger "within area trigger".
    static Trigger* within_area_trigger(PlayerbotAI* botAI) { return new WithinAreaTrigger(botAI); }
    /// Makes the trigger "resurrect request".
    static Trigger* resurrect_request(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "resurrect request"); }
    /// Makes the trigger "gossip hello".
    static Trigger* gossip_hello(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "gossip hello"); }
    /// Makes the trigger "group invite".
    static Trigger* group_invite(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "group invite"); }
    /// Makes the trigger "group set leader".
    static Trigger* group_set_leader(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "group set leader"); }
    /// Makes the trigger "buy failed".
    static Trigger* buy_failed(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "buy failed"); }
    /// Makes the trigger "summon request".
    static Trigger* summon_request(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "summon request"); }
    /// Makes the trigger "use game object".
    static Trigger* use_game_object(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "use game object"); }
    /// Makes the trigger "loot roll".
    static Trigger* loot_roll(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "loot roll"); }
    /// Makes the trigger "activate taxi".
    static Trigger* taxi(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "activate taxi"); }
    /// Makes the trigger "bg status".
    static Trigger* bg_status(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "bg status"); }
    /// Makes the trigger "levelup".
    static Trigger* levelup(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "levelup"); }
    /// Makes the trigger "xpgain".
    static Trigger* xpgain(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "xpgain"); }
    /// Makes the trigger "petition offer".
    static Trigger* petition_offer(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "petition offer"); }
    /// Makes the trigger "see spell".
    static Trigger* seespell(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "see spell"); }
    /// Makes the trigger "release spirit".
    static Trigger* release_spirit(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "release spirit"); }
    /// Makes the trigger "revive from corpse".
    static Trigger* revive_from_corpse(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "revive from corpse");
    }
    /// Makes the trigger "receive emote".
    static Trigger* receive_emote(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "receive emote"); }
    /// Makes the trigger "receive text emote".
    static Trigger* receive_text_emote(PlayerbotAI* botAI)
    {
        return new WorldPacketTrigger(botAI, "receive text emote");
    }
    /// Makes the trigger "arena team invite".
    static Trigger* arena_team_invite(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "arena team invite"); }
    /// Makes the trigger "group list".
    static Trigger* group_list(PlayerbotAI* botAI) { return new WorldPacketTrigger(botAI, "group list"); }
};

#endif
