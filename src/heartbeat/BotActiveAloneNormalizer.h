/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */
#ifndef PLAYERBOTS_BOTACTIVEALONENORMALIZER_H
#define PLAYERBOTS_BOTACTIVEALONENORMALIZER_H

#include "PlayerbotMgr.h"

/// Makes sure that BotActiveAlone = 10 means: 10 of 100 bots are active. And 30 stays around 30, and does not become 50
/// because of a chain of triggers. Not in cmangos.
///
/// The chain: a bot that has its turn begins a fight, a flight or a queue, and stays active until that is over, also
/// after its turn. Meanwhile the next ones get their turn too. And a paused bot woke up when a creature attacked it.
/// With 10 in the settings, 27 of 100 were active. Creatures leave a paused bot alone now (BotActivity::UpdatePeace),
/// but the rest of the chain is still there.
///
/// How: once in a second it counts all active bots, whatever the reason is. Too many: it gives fewer turns. Too few: it
/// gives more again, but never more than BotActiveAlone. In small steps, so it needs up to ten minutes after a start.
/// Bots that a player needs come on top, and are not counted.
///
/// The other helper is SmartScale (BotActivity::GetServerActivity). The Normalizer keeps the number that the owner
/// chose, all the time, and does not know how busy the server is. SmartScale protects the server when it gets slow for
/// a while, and does not know how many bots are active. While SmartScale works, the Normalizer waits.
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
