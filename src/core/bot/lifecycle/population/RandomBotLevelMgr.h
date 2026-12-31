/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported with permission from Dustin HendricksonBased from the mod-player-bot-level-brackets
 * module with contributors jimm0thy (friend-list exclusion), Jered Little (arena-team exclusion).
 */

#ifndef PLAYERBOTS_RANDOMBOTLEVELMGR_H
#define PLAYERBOTS_RANDOMBOTLEVELMGR_H

#include "ObjectGuid.h"
#include "PlayerbotAIConfig.h"
#include "SharedDefines.h"
#include <vector>

class Player;

/// Periodic redistribution of random bots across per-faction level brackets. Config lives in PlayerbotAIConfig;
/// this class holds the runtime working state (working bracket copies, pending-reset queue, timers).
class RandomBotLevelMgr
{
public:
    /// The only one, for the whole server.
    static RandomBotLevelMgr& instance()
    {
        static RandomBotLevelMgr instance;

        return instance;
    }

    /// Takes the brackets over from the settings.
    void LoadConfig();
    /// Writes the brackets to the log.
    void LogStartupSummary() const;
    /// Moves some bots into other brackets, when it is time. `diff`: milliseconds since the last update.
    void Update(uint32 diff);
    /// A level in the bracket where most bots are missing, or 0 when the brackets are off.
    uint8 GetLevelForNewBot(Player* bot);
    /// Forgets a bot that should get another level.
    void OnPlayerLogout(Player* player);

private:
    /// Begins empty.
    RandomBotLevelMgr() = default;
    /// Nothing to clean up.
    ~RandomBotLevelMgr() = default;

    /// It cannot be copied.
    RandomBotLevelMgr(RandomBotLevelMgr const&) = delete;
    /// It cannot be assigned.
    RandomBotLevelMgr& operator=(RandomBotLevelMgr const&) = delete;

    /// It cannot be moved.
    RandomBotLevelMgr(RandomBotLevelMgr&&) = delete;
    /// It cannot be moved.
    RandomBotLevelMgr& operator=(RandomBotLevelMgr&&) = delete;

    /// Resolved back to the live _allianceRanges/_hordeRanges vector at process time, since those
    /// vectors can be resized on a config reload.
    struct PendingResetEntry
    {
        ObjectGuid botGuid;
        int fromRange;  // -1: in none of the ranges
        int targetRange;
        TeamId team;
    };

    /// Does this bot count: not in a guild of a player, no friend of a player, and so on?
    bool CountsForBrackets(Player* player) const;
    /// The brackets of this side.
    std::vector<LevelBracketConfig>& GetFactionRanges(TeamId team);
    /// Makes the brackets fit to the lowest and highest level, and 100% together.
    void ClampAndBalanceBrackets();
    /// Gives each bracket its part in %, by these weights.
    void ApplyBracketWeights(std::vector<LevelBracketConfig>& ranges, std::vector<float> const& weights);
    /// The number of the bracket with this level, or -1.
    int GetLevelRangeIndex(uint8 level, TeamId team);
    /// Gives the bot a new level in this bracket, and a place for it.
    void AdjustBotToRange(Player* bot, int targetRangeIndex, TeamId team);
    /// Reads who is a friend of somebody.
    void LoadSocialFriendList();
    /// The bracket of this player. A bot without one waits for a new level: -1.
    int GetOrFlagPlayerBracket(Player* player);
    /// Counts all bots, and moves those that are too many somewhere else.
    void RunLevelBracketsDistribution();
    /// Moves bots of one side from full brackets to empty ones.
    void ProcessFactionDistribution(TeamId team, uint32 totalBots, std::vector<int>& actualCounts,
                                    std::vector<std::vector<Player*>>& botsByRange);
    /// Moves bots of one bracket until it has no more than it should.
    void RedistributeSurplusBots(std::vector<Player*>& sourceBots, int fromRange, TeamId team,
                                 std::vector<int>& actualCounts, std::vector<int> const& desiredCounts,
                                 std::vector<int> const& targetRanges);
    /// Gives the next waiting bot its new level, when it is not busy.
    /// @return false when nobody waits
    bool ProcessPendingLevelReset();

    // Working copies, since dynamic distribution and the clamp/rebalance pass
    // mutate percentages at runtime and must never write back into PlayerbotAIConfig.
    std::vector<LevelBracketConfig> _allianceRanges;
    std::vector<LevelBracketConfig> _hordeRanges;
    uint8 _numRanges = 9;
    uint8 _randomBotMinLevel = 1;
    uint8 _randomBotMaxLevel = 80;
    std::vector<PendingResetEntry> _pendingLevelResets;
    std::vector<uint32> _socialFriendsList;

    uint32 _bracketsTimer = 0;  // distribution adjustments
    uint32 _flaggedTimer = 0;   // pending reset checks
    uint32 _resetsLeft = 0;     // how many bots can still get another level in this check
};

/// Registers the random bot level brackets world/player scripts.
void AddSC_randombot_level_mgr();

#endif  // PLAYERBOTS_RANDOMBOTLEVELMGR_H
