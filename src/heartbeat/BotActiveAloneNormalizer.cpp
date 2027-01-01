/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */
#include "BotActiveAloneNormalizer.h"
#include "BotActivity.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "Timer.h"
#include <algorithm>

BotActiveAloneNormalizer& BotActiveAloneNormalizer::instance()
{
    static BotActiveAloneNormalizer instance;
    return instance;
}

float BotActiveAloneNormalizer::GetWantedPercent()
{
    return static_cast<float>(std::min<uint32>(100, sPlayerbotAIConfig.BotActiveAlone));
}

float BotActiveAloneNormalizer::GetTurnPart() const
{
    float const wanted = GetWantedPercent();
    return wanted > 0.0f ? _turnPercent / wanted : 0.0f;
}

float BotActiveAloneNormalizer::GetActivePercent(PlayerBotMap const& bots)
{
    uint32 count = 0;
    uint32 active = 0;
    for (auto const& [guid, bot] : bots)
    {
        PlayerbotAI const* botAI = bot && bot->IsInWorld() ? GET_PLAYERBOT_AI(bot) : nullptr;
        if (botAI && !botAI->IsNeededByPlayer())
        {
            ++count;
            active += botAI->IsActivityAllowedCached() ? 1 : 0;
        }
    }

    return count ? 100.0f * static_cast<float>(active) / static_cast<float>(count) : 0.0f;
}

void BotActiveAloneNormalizer::Update(PlayerBotMap const& bots)
{
    constexpr uint32 INTERVAL = IN_MILLISECONDS;
    // After a long stop of the server not all at once.
    constexpr float MAX_SECONDS = 5.0f;
    // A new number of turns shows in the count after about a minute: a turn that began goes on, and a fight too. So
    // only small steps, or the number would swing up and down.
    constexpr float STEP = 0.003f;
    // The world never stands still: a bot chooses something new only in its turn.
    constexpr float MIN_PART = 0.2f;

    float const wanted = GetWantedPercent();
    uint32 const now = getMSTime();
    if (!_lastUpdate)
    {
        _lastUpdate = now;
        _turnPercent = wanted;
        return;
    }

    uint32 const passed = getMSTimeDiff(_lastUpdate, now);
    if (passed < INTERVAL)
    {
        return;
    }

    _lastUpdate = now;
    float const seconds = std::min(static_cast<float>(passed) / IN_MILLISECONDS, MAX_SECONDS);
    _turnClock += static_cast<double>(_turnPercent) * seconds;
    // With 100 nobody waits for a turn. When the server is slow, SmartScale decides, and the count says nothing.
    if (wanted >= 100.0f)
    {
        _turnPercent = wanted;
    }
    else if (!BotActivity::IsServerSlow())
    {
        _turnPercent += (wanted - GetActivePercent(bots)) * STEP * seconds;
    }

    _turnPercent = std::clamp(_turnPercent, wanted * MIN_PART, wanted);
}
