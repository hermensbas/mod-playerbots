/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "MaintenanceStrategy.h"
#include "Playerbots.h"

namespace
{
// Above the RPG actions (4.5 at most) and below loot. In cmangos it is below all of them (0.7 and 0.9), but
// here an RPG action takes every tick, also when the bot does not move.
constexpr float UNSTUCK_RELEVANCE = 4.6f;
}  // namespace

std::vector<NextAction> MaintenanceStrategy::getDefaultActions() { return {}; }

void MaintenanceStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    triggers.push_back(
        new TriggerNode(
            "seldom",
            {
                NextAction("clean quest log", 6.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("use random recipe", ACTION_BESIDE_RPG)
            }
        )
    );
    triggers.push_back(new TriggerNode("random", { NextAction("open random item", ACTION_BESIDE_RPG) }));
    triggers.push_back(new TriggerNode("random", { NextAction("auto set glyph", ACTION_BESIDE_RPG) }));
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("disenchant random item", ACTION_BESIDE_RPG)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("enchant random item", ACTION_BESIDE_RPG)
            }
        )
    );
    triggers.push_back(new TriggerNode("random", { NextAction("mill", ACTION_BESIDE_RPG),
                                                   NextAction("prospect", ACTION_BESIDE_RPG) }));
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("smart destroy item", ACTION_BESIDE_RPG)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "move stuck",
            {
                NextAction("unstuck", UNSTUCK_RELEVANCE)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "move long stuck",
            {
                NextAction("unstuck", UNSTUCK_RELEVANCE + 0.1f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "movement loop stuck",
            {
                NextAction("release stuck movement", ACTION_EMERGENCY + 1.0f)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("use start quest item", ACTION_BESIDE_RPG)
            }
        )
    );
    triggers.push_back(
        new TriggerNode(
            "random",
            {
                NextAction("auto share quest", ACTION_BESIDE_RPG)
            }
        )
    );
}
