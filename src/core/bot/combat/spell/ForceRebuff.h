/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */
#ifndef PLAYERBOTS_FORCEREBUFF_H
#define PLAYERBOTS_FORCEREBUFF_H

#include "Define.h"
#include "Strategy.h"
#include <string>
#include <vector>

class Player;
class PlayerbotAI;
class SpellInfo;

/// Remembers that a player asked for new buffs, until all are done.
class ForceRebuffState
{
public:
    /// `owner`: the bot.
    explicit ForceRebuffState(Player* owner = nullptr) : bot(owner) {}

    /// It cannot be copied.
    ForceRebuffState(ForceRebuffState const&) = delete;
    /// It cannot be assigned.
    ForceRebuffState& operator=(ForceRebuffState const&) = delete;

    /// Starts: all buffs again. `reply`: answer the ready check afterwards.
    void Begin(bool reply);
    /// All buffs are there.
    void End() { pending = false; }
    /// Is the bot still busy with it? Not longer than some time.
    bool IsPending() const;
    /// Does the player wait for an answer to the ready check?
    bool ShouldReplyToReadyCheck() const { return replyToReadyCheck; }

    /// Remembers that there was a buff to cast in this turn.
    void NoteBuffWork();
    /// Remembers that a buff is in the queue in this turn.
    void NoteBuffProposed();
    /// A new turn: nothing is known yet.
    void RollBuffPendingCycle()
    {
        buffPendingThisCycle = false;
        buffProposedThisCycle = false;
    }
    /// Was there a buff to cast in this turn?
    bool IsBuffPendingThisCycle() const { return buffPendingThisCycle; }
    /// Is a buff in the queue in this turn?
    bool IsBuffProposedThisCycle() const { return buffProposedThisCycle; }

    /// Remembers the last spell, for the global cooldown.
    void NoteCast(SpellInfo const* spellInfo) { lastGcdSpell = spellInfo; }
    /// Does the global cooldown of the last spell still run?
    bool IsOnGlobalCooldown() const;

    /// Is the time of this buff short enough to cast it again? During new buffs each one that is not full.
    bool BuffBelowRefreshTarget(int32 remaining, int32 maxDuration, uint32 baseBeforeDuration) const;

private:
    Player* bot;
    bool pending = false;
    bool replyToReadyCheck = false;
    bool buffPendingThisCycle = false;
    bool buffProposedThisCycle = false;
    SpellInfo const* lastGcdSpell = nullptr;
    uint32 beginMs = 0;
};

/// The bot renews its buffs on request, and says when it is ready.
class ForceRebuffStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    ForceRebuffStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Its name: "force rebuff".
    std::string const getName() override { return "force rebuff"; }
    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
};

#endif
