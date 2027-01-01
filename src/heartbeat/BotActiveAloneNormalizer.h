/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */
#ifndef PLAYERBOTS_BOTACTIVEALONENORMALIZER_H
#define PLAYERBOTS_BOTACTIVEALONENORMALIZER_H

#include "PlayerbotMgr.h"

/// Makes sure that BotActiveAlone = 10 means: 10 of 100 bots are active. A bot that fights, flies or waits in a queue
/// is active without having its turn, so with 10 it was 27 of 100. This counts all active bots and gives fewer turns to
/// the others, until the sum is right. The bots that a player needs come on top. Not in cmangos.
class BotActiveAloneNormalizer
{
public:
    /// The only one.
    static BotActiveAloneNormalizer& instance();

    /// Counts the bots and changes the number of turns a little, once in a second. On the world thread: no map runs
    /// then.
    void Update(PlayerBotMap const& bots);

    /// How many percent of the bots have their turn now.
    [[nodiscard]] float GetTurnPercent() const { return _turnPercent; }
    /// The same as a part of what is in the settings: 1 = all of it.
    [[nodiscard]] float GetTurnPart() const;
    /// The clock of the turns, in percent times seconds. It goes slower when there are fewer turns, so each turn takes
    /// as long as before. It only goes on: with the time times the percent, all bots would change places at once.
    [[nodiscard]] double GetTurnClock() const { return _turnClock; }

private:
    /// BotActiveAlone, 100 at most.
    static float GetWantedPercent();
    /// How many percent of the bots are active, without those that a player needs.
    static float GetActivePercent(PlayerBotMap const& bots);

    float _turnPercent = 0.0f;
    double _turnClock = 0.0;
    uint32 _lastUpdate = 0;
};

#define sBotActiveAloneNormalizer BotActiveAloneNormalizer::instance()

#endif
