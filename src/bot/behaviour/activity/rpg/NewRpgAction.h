/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_NEWRPGACTION_H
#define PLAYERBOTS_NEWRPGACTION_H

#include "BudgetValues.h"
#include "Duration.h"
#include "MovementActions.h"
#include "NewRpgBaseAction.h"
#include "NewRpgInfo.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "PlayerbotAI.h"
#include "QuestDef.h"
#include "Trainer.h"
#include "TravelMgr.h"
#include <string>
#include <set>

class Player;
struct GuildOrder;

/// The order "rpg status": shows or changes what the bot does by itself.
class TellRpgStatusAction : public NewRpgBaseAction
{
public:
    /// The action "rpg status" of a bot.
    TellRpgStatusAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "rpg status") {}

    /// Shows the status, or changes it to the one that the player named.
    bool Execute(Event event) override;

private:
    static constexpr char const* RPG_STATUS_CHANGED_KEY = "rpg_status_changed";
    static constexpr char const* RPG_STATUS_CHANGED_DEFAULT = "rpg status -> %status";

    /// Tells the player which status it has now, and remembers that it is an order.
    void WhisperStatusChange(Player* owner, std::string const& statusName);
};

/// `rpg only doQuest`: from now on the bot chooses nothing else. `rpg only off` ends it.
class RpgOnlyAction : public Action
{
public:
    /// The action "rpg only" of a bot.
    RpgOnlyAction(PlayerbotAI* botAI) : Action(botAI, "rpg only") {}

    /// Remembers the only activity that the bot may choose, or forgets it.
    bool Execute(Event event) override;
};

/// The order "rpg do quest": the bot does this quest by itself.
class StartRpgDoQuestAction : public Action
{
public:
    /// The action "start rpg do quest" of a bot.
    StartRpgDoQuestAction(PlayerbotAI* botAI) : Action(botAI, "start rpg do quest") {}

    /// Begins with the quest that the player named.
    bool Execute(Event event) override;
};

/// `doquest [quest] [quest]`: only these quests, also those that the bot does not have yet. `doquest ?` names them, and
/// `doquest` ends it.
class OnlyQuestsAction : public Action
{
public:
    /// The action "doquest" of a bot.
    OnlyQuestsAction(PlayerbotAI* botAI) : Action(botAI, "doquest") {}

    /// Remembers, tells or forgets the quests that the player wants.
    bool Execute(Event event) override;

private:
    /// Tells the player a text, and the quests below it.
    void TellQuests(Player* owner, std::string const& text, std::set<uint32> const& quests);
};

/// The bot chooses what it does next, and when it stops with it.
class NewRpgStatusUpdateAction : public NewRpgBaseAction
{
public:
    /// The action "new rpg status update" of a bot.
    NewRpgStatusUpdateAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "new rpg status update") {}
    /// Looks whether the activity is over. If so, the next errand or activity comes.
    bool Execute(Event event) override;

protected:
    /// Whether a wandering bot can hand in a finished quest. Looks at the quest log every handInCheckInterval.
    bool CanHandInQuest();

    /// What the leader of the guild wants, see NewRpgGuild.cpp.
    bool GoToGuildMeeting();
    /// Has the guild no meeting any more, or one at another place?
    bool IsGuildMeetingOver();
    /// From cmangos: the work for the guild comes before everything but a meeting, and breaks off what the bot does.
    bool PutGuildFirst();
    /// Goes to the place of an order of its guild. False when there is none, or another errand is more urgent.
    bool GoForGuildOrder(GuildOrder const& order);
    /// Goes to a vendor of reagents, when it needs some and can pay them.
    bool GoToReagentVendor();
    /// To a place with one of the creatures or objects, on this map if there is one.
    bool GoToGuildPlace(std::vector<uint32> const& entries, bool isCreature, bool isPrey);

    /// Whether the bot travelled to a quest giver and nobody near it has a quest for it (any more).
    bool IsDoneAtQuestGiver();

    /// The next one of the quests that the player named. Without a way to go on it tells the player.
    void GoOnWithListedQuests();
    /// From cmangos: a random bot in the group of a player also does its own work, within "wandermax" of the player.
    bool WorkNearPlayer();

    /// Whether the bot has something to do in a village or a city first. Then it is on its way.
    bool GoOnErrand();
    /// Goes to a vendor, to sell or to repair.
    bool GoToVendor();
    /// To an auctioneer or a banker. `isUrgent`: also when it is far away and the bot has a quest to do.
    bool GoToCity(NewRpgInfo::Errand errand, TravelMgr::CityPlaceType type, bool isUrgent);
    /// Goes to a trainer of this kind, when it can pay all that it wants to learn.
    bool GoToTrainer(NewRpgInfo::Errand errand, Trainer::Type type, NeedMoneyFor purse);
    /// Goes to a mailbox. With a quest to do only to one that is near.
    bool GoToMailbox();
    /// Goes to its bank, to bring or to fetch something.
    bool GoToBank();
    /// Goes to somebody who sells mounts, when it is old enough and has none.
    bool GoToMountVendor();
    /// To the place where some bots fight each other now. Only on a PvP realm.
    bool GoToWorldPvp();
    /// Not all the time: what it wants to do can be impossible.
    bool IsTimeFor(NewRpgInfo::Errand errand, int32 chance = 100);
    /// Has the bot a quest that it can go on with?
    bool HasQuestToDo();
    /// Now and then to somebody in sight to duel with, also between its quests.
    bool GoForDuel();

    /// Whether the bot was long enough at this activity (RpgStatusMinMinutes and RpgStatusMaxMinutes).
    bool IsTimeOver(NewRpgStatus status);
    /// For a minute no creature that fits, nearby or at the place of GO_GRIND.
    bool HasNothingToGrind();
    /// The next quest, herb or fishing spot, until the time of the activity is over. False when there is none.
    bool GoOnWithActivity();

    /// Leave the quest or the quest giver of this status alone for some time.
    void BlockDestination();

    // static NewRpgStatusTransitionProb transitionMat;
    // Between two walks to the NPCs around a player, in seconds.
    const uint32 visitPauseMin = 20;
    const uint32 visitPauseSpread = 40;
    const int32 statusGuildOrderDuration = 10 * MINUTE * IN_MILLISECONDS;
    // The walk to the flight master can include a wait for a ship at a dock (up to 10 minutes).
    const int32 statusGoTravelFlightDuration = 30 * MINUTE * IN_MILLISECONDS;
    // GO_GRIND and GO_INN_OR_VILLAGE end on arrival. This is only the backstop, like the expiry of a cmangos
    // travel target.
    const int32 statusGoTravelDuration = 30 * MINUTE * IN_MILLISECONDS;
    // The interval of the "has nearby quest taker" trigger of cmangos.
    const uint32 handInCheckInterval = 30 * IN_MILLISECONDS;
    // A bot at a quest giver looks for quests at least this long.
    const uint32 questGiverVisitTime = 20 * IN_MILLISECONDS;

private:
    uint32 _lastHandInCheck{0};
    uint32 _lastWorkLook{0};
    uint32 _lastDuelLook{0};
    uint32 _duelPause{0};
};

#endif
