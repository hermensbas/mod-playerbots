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
    LootRollAction(PlayerbotAI* botAI, std::string const name = "loot roll") : QueryItemUsageAction(botAI, name) {}

    bool Execute(Event event) override;

protected:
    RollVote CalculateRollVote(ItemTemplate const* proto, ItemUsage usage = ITEM_USAGE_NONE);

private:
    // From cmangos ("delayed roll"): the bots of a player roll after the player, who can also tell them what to do.
    bool MustWaitForPlayer(Group* group, Roll const* roll);
};

bool CanBotUseToken(ItemTemplate const* proto, Player* bot);
bool RollUniqueCheck(ItemTemplate const* proto, Player* bot);
bool CanBotDisenchant(ItemTemplate const* proto, Player* bot);

/// The order "roll": the bot throws the dice, or changes its choice for an item.
class RollAction : public Action
{
public:
    RollAction(PlayerbotAI* botAI) : Action(botAI, "roll") {}

    bool Execute(Event event) override;
};

#endif
