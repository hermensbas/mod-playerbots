/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   ike3 <ike@email.org> - original author
 *   Sebastiaan Keek (mostlikely4r) <sebastiaan.keek@gmail.com>
 *   David Parra Ausina (Flekz) <davidparraausina@gmail.com>
 */

#ifndef PLAYERBOTS_PULLSTRATEGY_H
#define PLAYERBOTS_PULLSTRATEGY_H

#include "Strategy.h"
#include <optional>

class Action;
class Multiplier;
class Unit;

class PlayerbotAI;

/// The bot brings one enemy to the group: it remembers whom, and how far the pull is.
class PullStrategy : public Strategy
{
public:
    /// `action`: with what it pulls. `preAction`: what it does just before, or empty.
    PullStrategy(PlayerbotAI* botAI, std::string const action, std::string const preAction = "");

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Adds its multipliers.
    void InitMultipliers(std::vector<Multiplier*>& multipliers) override;
    /// Its name: "pull".
    std::string const getName() override { return "pull"; }
    /// What it does when nothing else is needed: "pull action".
    std::vector<NextAction> getDefaultActions() override;
    /// What it is for: fights, outside of fights.
    uint32 GetType() const override { return STRATEGY_TYPE_COMBAT | STRATEGY_TYPE_NONCOMBAT; }

    /// The strategy of this bot that is busy with a pull, else the one for fights. nullptr when it has none.
    static PullStrategy* Get(PlayerbotAI* botAI);
    /// After how many seconds a pull has failed.
    static uint8 GetMaxPullTime() { return 15; }

    /// When the pull began, 0 = there is none.
    time_t GetPullStartTime() const { return pullStartTime; }
    /// Waits a pull for its beginning?
    bool IsPullPendingToStart() const { return pendingToStart; }
    /// Is a pull going on?
    bool HasPullStarted() const { return pullStartTime > 0; }

    /// Can the bot pull this one: is it there, and is there ammunition?
    bool CanDoPullAction(Unit* target);
    /// Whom it pulls, or nullptr.
    Unit* GetTarget() const;
    /// Is there somebody to pull?
    bool HasTarget() const;

    /// With what it pulls.
    virtual std::string GetPullActionName() const;
    /// With what it would pull this one.
    std::string GetPullActionNameFor(Unit* target);
    /// The spell for it. With a throwing weapon "throw" in place of "shoot".
    std::string GetSpellName() const;
    /// From how far it can pull.
    float GetRange() const;
    /// What it does just before the pull.
    virtual std::string GetPreActionName() const;

    /// Begins a pull of this one. `resetTime`: count the time from now on.
    void RequestPull(Unit* target, bool resetTime = true);
    /// The pull has begun.
    void OnPullStarted();
    /// The shot is out: the time counts from now on.
    void OnPullShot();
    /// Forgets the pull.
    void OnPullEnded();

    /// How its pet was set before the pull.
    std::optional<ReactStates> GetPetReactState() const { return petReactState; }
    /// Remembers how its pet was set before the pull.
    void SetPetReactState(ReactStates reactState) { petReactState = petReactState.value_or(reactState); }

private:
    /// Remembers whom to pull.
    void SetTarget(Unit* target);

private:
    std::string const action;
    std::string const preAction;
    bool pendingToStart = false;
    time_t pullStartTime = 0;
    std::optional<ReactStates> petReactState;
};

/// While the bot pulls, only the pull is important.
class PullMultiplier : public Multiplier
{
public:
    /// The multiplier "pull" of a bot.
    PullMultiplier(PlayerbotAI* botAI);

    /// 0 for all that is not part of the pull or most important.
    float GetValue(Action* action) override;
};

/// The bot steps back when more enemies could join the fight.
class PossibleAddsStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PossibleAddsStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "adds".
    std::string const getName() override { return "adds"; }
};

/// After a pull the bot goes back to where it stood.
class PullBackStrategy : public Strategy
{
public:
    /// The strategy of a bot.
    PullBackStrategy(PlayerbotAI* botAI) : Strategy(botAI) {}

    /// Adds its triggers, each with the actions that it asks for.
    void InitTriggers(std::vector<TriggerNode*>& triggers) override;
    /// Its name: "pull back".
    std::string const getName() override { return "pull back"; }
};

#endif
