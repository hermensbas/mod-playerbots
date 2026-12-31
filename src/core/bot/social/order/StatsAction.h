/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_STATSACTION_H
#define PLAYERBOTS_STATSACTION_H

#include "Action.h"

class PlayerbotAI;

/// The order "stats": shows money, bags, repair costs and experience.
class StatsAction : public Action
{
public:
    /// The action "stats" of a bot.
    StatsAction(PlayerbotAI* botAI) : Action(botAI, "stats") {}

    /// Shows them in one line.
    bool Execute(Event event) override;

private:
    /// Adds how much room there is in the bags.
    void ListBagSlots(std::ostringstream& out);
    /// Adds the experience, in %.
    void ListXP(std::ostringstream& out);
    /// Adds the state of the gear and what the repair costs.
    void ListRepairCost(std::ostringstream& out);
    /// Adds the money.
    void ListGold(std::ostringstream& out);
    /// What the repair of the item at this place costs.
    uint32 EstRepair(uint16 pos);
    /// The state of the item at this place, in %.
    double RepairPercent(uint16 pos);
};

#endif
