/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_QUESTACTION_H
#define PLAYERBOTS_QUESTACTION_H

#include "Action.h"
#include "Object.h"
#include "QuestDef.h"

class ObjectGuid;
class Quest;
class Player;
class PlayerbotAI;
class WorldObject;
class Object;

/// The base for actions with all quests of a creature or object.
class QuestAction : public Action
{
public:
    /// The action with this name.
    QuestAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}
    /// Goes through the quests of the target of its player, and of what is near.
    bool Execute(Event event) override;
    /// Shared quest-accept path (guards, packet, sync fallback, broadcast); also used for quest-starting items
    bool AcceptQuest(Quest const* quest, ObjectGuid questGiver);
    // Level band below the bot's level at which a quest counts as grey (shared with QuestValues).
    static constexpr int32 GREY_QUEST_LEVEL_BAND = 10;
    /// Whether the bot can and should accept this quest: core eligibility (level/race/class/rep/chain/...)
    /// plus the module's "no grey quests" level band (same as QuestValues.cpp). Null-safe.
    /// Used for quest-starting items (selection, use and item valuation) only; the NPC/GO quest-giver
    /// path and player-driven sharing keep the core's CanTakeQuest + dialog-status behaviour.
    static bool CanAcceptQuest(Player* bot, Quest const* quest);
    /// Whether an item that starts this quest is worth its place in the bags: the bot can take the quest now, or later
    /// with a higher level or after another quest.
    static bool IsStartItemWorthKeeping(Player* bot, Quest const* quest);

protected:
    /// Makes a quest complete for this player: it adds the items and counts the creatures.
    bool CompleteQuest(Player* player, uint32 entry);
    /// What to do with one quest.
    /// @return true when it did something
    virtual bool ProcessQuest(Quest const* quest, Object* questGiver) = 0;
    /// Goes through all quests of this creature or object.
    bool ProcessQuests(ObjectGuid questGiver);
    /// Goes through all quests of this creature or object.
    bool ProcessQuests(WorldObject* questGiver);
};

/// The bot tells that it has done all for a quest.
class QuestUpdateCompleteAction : public Action
{
public:
    /// The action "quest update complete" of a bot.
    QuestUpdateCompleteAction(PlayerbotAI* botAI) : Action(botAI, "quest update complete") {}
    /// Tells its player that the quest is done.
    bool Execute(Event event) override;
};

/// The bot tells how many it has killed for a quest.
class QuestUpdateAddKillAction : public Action
{
public:
    /// The action "quest update add kill" of a bot.
    QuestUpdateAddKillAction(PlayerbotAI* botAI) : Action(botAI, "quest update add kill") {}
    /// Tells its player how many it has killed.
    bool Execute(Event event) override;
};

/// A quest failed. The bot does nothing.
class QuestUpdateFailedAction : public Action
{
public:
    /// The action "quest update failed" of a bot.
    QuestUpdateFailedAction(PlayerbotAI* botAI) : Action(botAI, "quest update failed") {}
    /// Does nothing.
    bool Execute(Event event) override;
};

/// The bot tells that it had no more time for a quest.
class QuestUpdateFailedTimerAction : public Action
{
public:
    /// The action "quest update failed timer" of a bot.
    QuestUpdateFailedTimerAction(PlayerbotAI* botAI) : Action(botAI, "quest update failed timer") {}
    /// Tells it, and gives up the quest when a player is its leader.
    bool Execute(Event event) override;
};

/// The bot tells how many items it has got for a quest.
class QuestItemPushResultAction : public Action
{
public:
    /// The action "quest item push result" of a bot.
    QuestItemPushResultAction(PlayerbotAI* botAI) : Action(botAI, "quest item push result") {}
    /// Tells its player how many items it has now.
    bool Execute(Event event) override;
};

#endif
