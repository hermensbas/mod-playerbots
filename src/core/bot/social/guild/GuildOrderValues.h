/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_GUILDORDERVALUES_H
#define PLAYERBOTS_GUILDORDERVALUES_H

#include "GuildOrderMgr.h"
#include "Value.h"

class PlayerbotAI;

/// What the bot does for its guild: the order in its officer note, or else something for the share list. nullptr:
/// nothing.
class GuildOrderValue : public CalculatedValue<GuildOrderPtr>
{
public:
    /// The value "guild order" of a bot, looked up again after 60 seconds.
    GuildOrderValue(PlayerbotAI* botAI) : CalculatedValue<GuildOrderPtr>(botAI, "guild order", 60) {}

    /// First its own order, then something to make, a quest, or materials.
    GuildOrderPtr Calculate() override;

private:
    /// Something on the list that the bot can make now.
    GuildOrderPtr FindCraftOrder(GuildPlan const& plan);
    /// A quest that gives something from the list.
    GuildOrderPtr FindQuestOrder(GuildPlan const& plan);
    /// Materials for the list that the bot can gather.
    GuildOrderPtr FindFarmOrder(GuildPlan const& plan);
    /// How many of a material the bot still has to get, by a drop, a vein or an auction.
    std::unordered_map<uint32, uint32> GetNeededGoods(GuildPlan const& plan);
    /// From 0, the best, to 3. MAX_PRIORITY for what the bot cannot farm.
    uint32 GetFarmPriority(uint32 itemId);
};

/// The materials from a vendor that the bot has none of, for what it can make for the share list.
class MissingReagentsValue : public CalculatedValue<std::vector<uint32>>
{
public:
    /// The value "missing reagents" of a bot, looked up again after 0.12 seconds.
    MissingReagentsValue(PlayerbotAI* botAI) : CalculatedValue<std::vector<uint32>>(botAI, "missing reagents", 120) {}

    /// First those for its order, else all.
    std::vector<uint32> Calculate() override;
};

/// A member who needs something that the bot can share.
struct GuildShareTarget
{
    ObjectGuid receiver;
    uint32 itemId{0};
    uint32 amount{0};
};

/// A bot of the guild next to this one that needs something from its bags.
class GuildShareTargetValue : public CalculatedValue<GuildShareTarget>
{
public:
    /// The value "guild share target" of a bot, looked up again after 5 seconds.
    GuildShareTargetValue(PlayerbotAI* botAI) : CalculatedValue<GuildShareTarget>(botAI, "guild share target", 5) {}

    /// Whom, which item and how many. Empty when nobody needs anything.
    GuildShareTarget Calculate() override;
};

namespace GuildOrderHelpers
{
/// How many of an item of the share list the guild needs more than the bot has.
uint32 GetNeededFromBot(Player* bot, GuildPlan const& plan, uint32 itemId);
/// Whether the bot itself should have more of this item.
bool NeedsForItself(Player* bot, uint32 itemId);
/// Whether the bot keeps this item for its guild, so that it does not sell it.
bool IsKept(PlayerbotAI* botAI, uint32 itemId);
/// The spell of a profession of the bot that makes the item, or 0.
uint32 FindCraftSpell(PlayerbotAI* botAI, uint32 itemId);
/// Whether the bot pays for the work with its own money. Not in cmangos: only while an admin leads the guild and is
/// online. Else a player can get their gold: by selling at the auction house what the share list asks for.
bool CanSpendMoney(Player* bot);
/// Whether the bot has as many as the order asks for.
bool IsDone(Player* bot, GuildOrder const& order);
}  // namespace GuildOrderHelpers

#endif
