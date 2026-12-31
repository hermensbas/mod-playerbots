/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BATTLEGROUNDJOINACTION_H
#define PLAYERBOTS_BATTLEGROUNDJOINACTION_H

#include "Action.h"
#include "DBCEnums.h"

class PlayerbotAI;

struct CreatureData;

enum ArenaType : uint8;
enum BattlegroundQueueTypeId : uint8;
enum BattlegroundBracketId : uint8;

/// A bot of the world joins the queue for a battleground or an arena.
class BGJoinAction : public Action
{
public:
    /// Its name is "bg join", unless a class that builds on it gives another one.
    BGJoinAction(PlayerbotAI* botAI, std::string const name = "bg join") : Action(botAI, name) {}

    /// Yes when the settings allow it and there is a queue that needs the bot.
    bool isUseful() override;
    /// May the bot join this queue: level, group, and not in it yet?
    bool canJoinBg(BattlegroundQueueTypeId queueTypeId, BattlegroundBracketId bracketId);
    /// Does this queue still need a bot?
    virtual bool shouldJoinBg(BattlegroundQueueTypeId queueTypeId, BattlegroundBracketId bracketId);
    /// Chooses a queue, and joins it.
    bool Execute(Event event) override;
    /// Brings the arena team together in a group.
    /// @return false when somebody cannot come
    virtual bool gatherArenaTeam(ArenaType type);

protected:
    /// Joins this queue, alone or with its group.
    bool JoinQueue(uint32 type);
    std::vector<uint32> bgList;
    std::vector<uint32> ratedList;
};

/// The order "bg free": out of the battleground, or out of the queue.
class BGLeaveAction : public Action
{
public:
    /// Its name is "bg leave", unless a class that builds on it gives another one.
    BGLeaveAction(PlayerbotAI* botAI, std::string const name = "bg leave") : Action(botAI, name) {}

    /// Leaves, and forgets the battleground.
    bool Execute(Event event) override;
};

/// The bot reacts to news about its queue or battleground.
class BGStatusAction : public Action
{
public:
    /// The action "bg status" of a bot.
    BGStatusAction(PlayerbotAI* botAI) : Action(botAI, "bg status") {}

    /// Reads the news: wait, go in, or it is over.
    bool Execute(Event event) override;
    /// Yes while it waits in a queue.
    bool isUseful() override;
    /// Leaves the battleground.
    static bool LeaveBG(PlayerbotAI* botAI);

private:
    /// Leaves the battleground.
    static void LeaveBG(Player* bot);
};

/// The bot asks the server how its queue is.
class BGStatusCheckAction : public Action
{
public:
    /// Its name is "bg status check", unless a class that builds on it gives another one.
    BGStatusCheckAction(PlayerbotAI* botAI, std::string const name = "bg status check") : Action(botAI, name) {}

    /// Asks the server.
    bool Execute(Event event) override;
    /// Yes while it waits in a queue.
    bool isUseful() override;
};

/// Switches the strategies for a battleground on inside, and off outside.
class BGStrategyCheckAction : public Action
{
public:
    /// Its name is "bg strategy check", unless a class that builds on it gives another one.
    BGStrategyCheckAction(PlayerbotAI* botAI, std::string const name = "bg strategy check") : Action(botAI, name) {}

    /// Switches them when the bot came in or out.
    bool Execute(Event event) override;
};
#endif
