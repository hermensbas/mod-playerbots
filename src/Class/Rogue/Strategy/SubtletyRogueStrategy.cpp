/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "SubtletyRogueStrategy.h"
#include "Playerbots.h"

SubtletyRogueStrategy::SubtletyRogueStrategy(PlayerbotAI* botAI) : GenericRogueStrategy(botAI) {}

std::vector<NextAction> SubtletyRogueStrategy::getDefaultActions()
{
    return { NextAction("melee", ACTION_DEFAULT) };
}

// From cmangos, with Shadow Dance and Cheap Shot against players. The builds have no Puncturing Wounds, so Hemorrhage
// for 35 energy brings more than Backstab for 60.
void SubtletyRogueStrategy::InitTriggers(std::vector<TriggerNode*>& triggers)
{
    GenericRogueStrategy::InitTriggers(triggers);

    triggers.push_back(new TriggerNode("enemy out of melee", { NextAction("shadowstep", ACTION_HIGH + 4) }));

    // Out of stealth, or in Shadow Dance.
    triggers.push_back(new TriggerNode("premeditation", { NextAction("premeditation", ACTION_HIGH + 9) }));
    triggers.push_back(new TriggerNode("cheap shot on player", { NextAction("cheap shot", ACTION_HIGH + 8) }));
    triggers.push_back(new TriggerNode("high energy available", { NextAction("ambush", ACTION_HIGH + 7),
                                                                 NextAction("cheap shot", ACTION_HIGH + 6) }));

    triggers.push_back(new TriggerNode("slice and dice", { NextAction("slice and dice", ACTION_HIGH + 5) }));
    triggers.push_back(new TriggerNode("expose armor", { NextAction("expose armor", ACTION_HIGH + 3) }));
    triggers.push_back(
        new TriggerNode("target with combo points almost dead", { NextAction("eviscerate", ACTION_HIGH + 2) }));
    triggers.push_back(new TriggerNode("combo points 5 available", { NextAction("rupture", ACTION_HIGH + 1),
                                                                     NextAction("eviscerate", ACTION_HIGH) }));

    triggers.push_back(new TriggerNode("not behind target", { NextAction("ghostly strike", ACTION_NORMAL + 4) }));
    triggers.push_back(
        new TriggerNode("medium energy available", { NextAction("hemorrhage", ACTION_NORMAL + 3) }));
}
