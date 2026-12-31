/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "UseLightwellAction.h"

#include <limits>
#include <list>
#include <vector>

#include "Event.h"
#include "Playerbots.h"

namespace
{
// One for each rank of the spell.
std::vector<uint32> const LIGHTWELLS = {31883, 31893, 31894, 31895, 31896, 31897};
// Farther away the way costs more than the heal gives.
constexpr float MAX_WAY = 20.0f;
}  // namespace

Creature* UseLightwellAction::Find(Player* bot, float range)
{
    std::list<Creature*> lightwells;
    bot->GetCreatureListWithEntryInGrid(lightwells, LIGHTWELLS, range);

    Creature* nearest = nullptr;
    float minDistance = std::numeric_limits<float>::max();
    for (Creature* lightwell : lightwells)
    {
        Player* priest = ObjectAccessor::GetPlayer(*bot, lightwell->GetOwnerGUID());
        if (!lightwell->IsAlive() || !priest || (priest != bot && !priest->IsInSameRaidWith(bot)))
        {
            continue;
        }

        float const distance = bot->GetDistance(lightwell);
        if (distance < minDistance)
        {
            minDistance = distance;
            nearest = lightwell;
        }
    }

    return nearest;
}

bool UseLightwellAction::isUseful()
{
    // An enemy that hits the bot follows it, and its next hit can end the heal.
    return MovementAction::isUseful() && (bot->GetGroup() || bot->IsClass(CLASS_PRIEST)) &&
           bot->GetHealthPct() < sPlayerbotAIConfig.MediumHealth && !AI_VALUE(uint8, "my attacker count") &&
           !botAI->HasAura("lightwell renew", bot) && Find(bot, MAX_WAY);
}

bool UseLightwellAction::Execute(Event /*event*/)
{
    Creature* lightwell = Find(bot, MAX_WAY);
    if (!lightwell)
    {
        return false;
    }

    if (!bot->IsWithinDistInMap(lightwell, INTERACTION_DISTANCE))
    {
        return MoveNear(lightwell, INTERACTION_DISTANCE - 1.0f, MovementPriority::MOVEMENT_COMBAT);
    }

    bool const isClicked = lightwell->HandleSpellClick(bot);
    LOG_DEBUG("playerbots", "[Lightwell] {} (level {}, health {:.0f}%) clicks it: {}", bot->GetName(), bot->GetLevel(),
              bot->GetHealthPct(), isClicked);
    return isClicked;
}
