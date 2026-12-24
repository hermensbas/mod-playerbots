/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "StuckValues.h"
#include "AiObjectContext.h"
#include "PositionValue.h"
#include "Player.h"
#include "Playerbots.h"
#include <algorithm>
#include <cmath>
#include <ctime>

namespace
{
constexpr size_t MAX_COUNTED_ATTACKERS = 10;
}  // namespace

uint32 TimeSinceLastChangeValue::Calculate()
{
    UntypedValue* value = context->GetUntypedValue(getQualifier());
    return value ? value->LastChangeDelay() : 0;
}

uint32 DistanceMovedSinceValue::Calculate()
{
    auto* positions = dynamic_cast<LogCalculatedValue<WorldPosition>*>(context->GetUntypedValue("current position"));
    if (!positions)
        return 0;

    time_t const minTimePassed = std::stoi(getQualifier());
    bool hasEnoughData = false;
    float maxSqDistance = 0.0f;

    for (auto& [position, time] : positions->ValueLog())
    {
        if (std::time(nullptr) - time > minTimePassed)
            hasEnoughData = true;

        maxSqDistance = std::max(maxSqDistance, position.sqDistance(WorldPosition(bot)));
    }

    return hasEnoughData ? uint32(std::sqrt(maxSqDistance)) : 0;
}

uint32 CombatHealthAgeValue::Calculate()
{
    std::vector<uint32> health{bot->GetHealth()};
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "attackers"))
    {
        if (health.size() > MAX_COUNTED_ATTACKERS)
            break;

        if (Unit const* attacker = botAI->GetUnit(guid); attacker && attacker->IsAlive())
            health.push_back(attacker->GetHealth());
    }

    if (health.size() == 1)
    {
        _lastHealth.clear();
        return HOUR;
    }

    time_t const now = std::time(nullptr);
    if (health != _lastHealth)
    {
        _lastHealth = std::move(health);
        _lastChange = now;
    }

    return now - _lastChange;
}
