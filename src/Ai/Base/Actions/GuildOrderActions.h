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
    GuildCraftOrderAction(PlayerbotAI* botAI) : CraftRandomItemAction(botAI, "guild craft order") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

/// Gives an item of the share list to a bot of the guild next to it.
class GuildShareItemAction : public Action
{
public:
    GuildShareItemAction(PlayerbotAI* botAI) : Action(botAI, "guild share item") {}

    bool isUseful() override;
    bool Execute(Event event) override;

    // Between two bots. As a trade in the core: the item changes its owner, and both players are saved together.
    static bool Give(Player* giver, Player* receiver, Item* item, uint32 count);
};

/// Takes the quest that gives an item of the share list, also one that the bot does not do for itself.
class GuildAcceptQuestOrderAction : public NewRpgBaseAction
{
public:
    GuildAcceptQuestOrderAction(PlayerbotAI* botAI) : NewRpgBaseAction(botAI, "guild accept quest order") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

/// Buys items of the share list, and the materials for them, from the auctioneer next to the bot.
class GuildAuctionBuyAction : public AuctioneerAction
{
public:
    GuildAuctionBuyAction(PlayerbotAI* botAI) : AuctioneerAction(botAI, "guild auction buy") {}

    bool isUseful() override;
    bool Execute(Event event) override;

private:
    void Buy();
    std::unordered_map<uint32, uint32> GetNeededItems(GuildPlan const& plan);
    uint32 CountInMail(uint32 itemId);

    uint32 _lastSearch{0};
};

/// The leader of a guild of bots buys the first tab of the guild bank.
class BuyGuildBankTabAction : public Action
{
public:
    BuyGuildBankTabAction(PlayerbotAI* botAI) : Action(botAI, "buy guild bank tab") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

#endif
