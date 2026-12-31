/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDORDERACTIONS_H
#define PLAYERBOTS_GUILDORDERACTIONS_H

#include "AuctionBuyAction.h"
#include "CraftRandomItemAction.h"
#include "InventoryAction.h"
#include "NewRpgBaseAction.h"

class PlayerbotAI;
struct GuildPlan;

/// Makes one item of a "Craft" order for the guild.
class GuildCraftOrderAction : public CraftRandomItemAction
{
public:
    /// The action "guild craft order" of a bot.
    GuildCraftOrderAction(PlayerbotAI* botAI) : CraftRandomItemAction(botAI, "guild craft order") {}

    /// Yes when there is such an order, and the bot stands still and has time.
    bool isUseful() override;
    /// Makes one.
    bool Execute(Event event) override;
};

/// Gives an item of the share list to a bot of the guild next to it.
class GuildShareItemAction : public Action
{
public:
    /// The action "guild share item" of a bot.
    GuildShareItemAction(PlayerbotAI* botAI) : Action(botAI, "guild share item") {}

    /// Yes when there is somebody who needs something.
    bool isUseful() override;
    /// Gives it, and both tell their players.
    bool Execute(Event event) override;

    /// Between two bots. As a trade in the core: the item changes its owner, and both players are saved together.
    static bool Give(Player* giver, Player* receiver, Item* item, uint32 count);
};

/// Takes the quest that gives an item of the share list, also one that the bot does not do for itself.
class GuildAcceptQuestOrderAction : public NewRpgBaseAction
{
public:
    /// The action "guild accept quest order" of a bot.
    GuildAcceptQuestOrderAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "guild accept quest order") {}

    /// Yes when there is such an order, and the bot does not have the quest yet.
    bool isUseful() override;
    /// Goes to the quest giver and takes the quest.
    bool Execute(Event event) override;
};

/// Buys items of the share list, and the materials for them, from the auctioneer next to the bot.
class GuildAuctionBuyAction : public AuctioneerAction
{
public:
    /// The action "guild auction buy" of a bot.
    GuildAuctionBuyAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "guild auction buy") {}

    /// Yes next to an auctioneer, with money and room in the bags.
    bool isUseful() override;
    /// Looks for it in the world thread.
    bool Execute(Event event) override;

private:
    /// Buys the cheapest one of what the bot needs.
    void Buy();
    /// What the bot needs, and how many of each.
    std::unordered_map<uint32, uint32> GetNeededItems(GuildPlan const& plan);
    /// How many of this item lie in its mailbox.
    uint32 CountInMail(uint32 itemId);

    uint32 _lastSearch{0};
};

/// The leader of a guild of bots buys the first tab of the guild bank.
class BuyGuildBankTabAction : public Action
{
public:
    /// The action "buy guild bank tab" of a bot.
    BuyGuildBankTabAction(PlayerbotAI* botAI) : Action(botAI, "buy guild bank tab") {}

    /// Yes for a leader with enough money, when the guild has no tab yet.
    bool isUseful() override;
    /// Buys it.
    bool Execute(Event event) override;
};

#endif
