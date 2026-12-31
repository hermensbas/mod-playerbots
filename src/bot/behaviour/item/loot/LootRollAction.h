/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTROLLACTION_H
#define PLAYERBOTS_LOOTROLLACTION_H

#include "QueryItemUsageAction.h"

class Group;
class PlayerbotAI;
class Roll;

struct ItemTemplate;

enum RollVote : uint8;

/// The bot chooses need, greed or pass for an item.
class LootRollAction : public QueryItemUsageAction
{
public:
    /// Its name is "loot roll", unless a class that builds on it gives another one.
    LootRollAction(PlayerbotAI* botAI, std::string const name = "loot roll") : QueryItemUsageAction(botAI, name) {}

    /// Votes for each item that is open.
    bool Execute(Event event) override;

protected:
    /// What the bot wants, by what the item is good for.
    RollVote CalculateRollVote(ItemTemplate const* proto, ItemUsage usage = ITEM_USAGE_NONE);

private:
    /// From cmangos ("delayed roll"): the bots of a player roll after the player, who can also tell them what to do.
    bool MustWaitForPlayer(Group* group, Roll const* roll);
};

/// Can the class of the bot use this token?
bool CanBotUseToken(ItemTemplate const* proto, Player* bot);
/// Has the bot this item already, and may it have only one?
bool RollUniqueCheck(ItemTemplate const* proto, Player* bot);
/// Can the bot disenchant this item?
bool CanBotDisenchant(ItemTemplate const* proto, Player* bot);

/// The order "roll": the bot throws the dice, or changes its choice for an item.
class RollAction : public Action
{
public:
    /// The action "roll" of a bot.
    RollAction(PlayerbotAI* botAI) : Action(botAI, "roll") {}

    /// Reads the order and does it.
    bool Execute(Event event) override;
};

#endif
