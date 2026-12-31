/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_TALKTOQUESTGIVERACTION_H
#define PLAYERBOTS_TALKTOQUESTGIVERACTION_H

#include "QuestAction.h"

class Quest;
class PlayerbotAI;
class WorldObject;

/// The bot hands in its quests, and chooses the best reward.
class TalkToQuestGiverAction : public QuestAction
{
public:
    /// Its name is "talk to quest giver", unless a class that builds on it gives another one.
    TalkToQuestGiverAction(PlayerbotAI* botAI, std::string name = "talk to quest giver") : QuestAction(botAI, name) {}

protected:
    /// Tells how far the quest is, and hands it in when it is done.
    bool ProcessQuest(Quest const* quest, Object* questGiver) override;
    /// Hands in the quest, with the best reward.
    bool TurnInQuest(Quest const* quest, Object* questGiver, std::ostringstream& out);

private:
    /// Hands in a quest without a choice between rewards.
    void RewardNoItem(Quest const* quest, Object* questGiver, std::ostringstream& out);
    /// Hands in a quest with one item to choose.
    void RewardSingleItem(Quest const* quest, Object* questGiver, std::ostringstream& out);
    /// The rewards that are of the most use for the bot. More than one when they are equally good.
    std::set<uint32> BestRewards(Quest const* quest);
    /// Hands in a quest with several items to choose from: takes the best one, or asks its player.
    void RewardMultipleItem(Quest const* quest, Object* questGiver, std::ostringstream& out);
    /// Tells its player the rewards to choose from. `forEquip`: only what the bot could wear.
    void AskToSelectReward(Quest const* quest, std::ostringstream& out, bool forEquip);
};

/// The bot hands in the quest that the player has open.
class TurnInQueryQuestAction : public TalkToQuestGiverAction
{
public:
    /// The action "turn in query quest" of a bot.
    TurnInQueryQuestAction(PlayerbotAI* botAI) : TalkToQuestGiverAction(botAI, "turn in query quest") {}
    /// Hands in the quest of the packet, when it is done.
    bool Execute(Event event) override;
};
#endif
