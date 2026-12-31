/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_SUGGESTWHATTODOACTION_H
#define PLAYERBOTS_SUGGESTWHATTODOACTION_H

#include "InventoryAction.h"

class PlayerbotAI;

/// A world bot says in a channel what it would like to do.
class SuggestWhatToDoAction : public InventoryAction
{
public:
    /// Its name is "suggest what to do", unless a class that builds on it gives another one.
    SuggestWhatToDoAction(PlayerbotAI* botAI, std::string const name = "suggest what to do");

    /// Chooses one of the things to say.
    bool Execute(Event event) override;
    /// Yes for a bot of the world without a group, not too often.
    bool isUseful() override;

protected:
    using Suggestion = std::function<void()>;
    std::vector<Suggestion> suggestions;
    /// Looks for others for a quest.
    void specificQuest();
    /// Looks for others to earn a reputation.
    void grindReputation();
    /// Looks for others to collect materials.
    void grindMaterials();
    /// Says anything.
    void something();
    /// Says a rude joke with a link in it.
    void toxicLinks();
    /// Says something rude.
    void somethingToxic();
    /// Says the old joke about Thunderfury.
    void thunderfury();

    /// The quests in its log that are not done.
    std::vector<uint32> GetIncompletedQuests();
};

/// A world bot offers goods in a channel.
class SuggestTradeAction : public SuggestWhatToDoAction
{
public:
    /// The action "suggest trade" of a bot.
    SuggestTradeAction(PlayerbotAI* botAI);
    /// Chooses something in its bags, and offers it.
    bool Execute(Event event) override;
    /// Yes for a bot of the world without a group.
    bool isUseful() override;
};

/// A world bot looks for a group for a dungeon of its level.
class SuggestDungeonAction : public SuggestWhatToDoAction
{
public:
    /// The action "suggest dungeon" of a bot.
    SuggestDungeonAction(PlayerbotAI* botAI);

    /// Chooses a dungeon, and says it.
    bool Execute(Event event) override;
};

#endif
