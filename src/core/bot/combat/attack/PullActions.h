/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   David Parra Ausina (davidonete/Flekz) <davidparraausina@gmail.com> - original author
 *   Sebastiaan Keek (mostlikely4r) <sebastiaan.keek@gmail.com>
 *   Cyberium <cyberium@users.noreply.github.com>
 */

#ifndef PLAYERBOTS_PULLACTIONS_H
#define PLAYERBOTS_PULLACTIONS_H

#include "GenericSpellActions.h"
#include "ReachTargetActions.h"

/// The base for orders to pull an enemy: checks it, and gives it to the strategy.
class PullRequestAction : public Action
{
public:
    /// The action with this name.
    PullRequestAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    /// Looks whether the pull is possible, and gives the enemy to the strategy.
    bool Execute(Event event) override;

protected:
    /// Whom to pull, or nullptr.
    virtual Unit* GetPullTarget(Event event) = 0;
};

/// The order to pull the target of the player.
class PullMyTargetAction : public PullRequestAction
{
public:
    /// The action "pull my target" of a bot.
    PullMyTargetAction(PlayerbotAI* botAI) : PullRequestAction(botAI, "pull my target") {}

private:
    /// The target of the one who gave the order.
    Unit* GetPullTarget(Event event) override;
};

/// The order to pull the target with the icon.
class PullRtiTargetAction : public PullRequestAction
{
public:
    /// The action "pull rti target" of a bot.
    PullRtiTargetAction(PlayerbotAI* botAI) : PullRequestAction(botAI, "pull rti target") {}

private:
    /// The enemy with the icon of the bot, else one with the icon of its group.
    Unit* GetPullTarget(Event event) override;
};

/// Gets the bot ready to pull.
class PullStartAction : public Action
{
public:
    /// Its name is "pull start", unless a class that builds on it gives another one.
    PullStartAction(PlayerbotAI* botAI, std::string const name = "pull start") : Action(botAI, name) {}

    /// Does what comes before the pull, such as a stealth, and lets the pet wait.
    bool Execute(Event event) override;
};

/// Pulls the enemy with a shot, a spell or a throw.
class PullAction : public CastSpellAction
{
public:
    /// Its name is "pull action", unless a class that builds on it gives another one.
    PullAction(PlayerbotAI* botAI, std::string const name = "pull action");

    /// Shoots or casts at the enemy.
    bool Execute(Event event) override;
    /// Yes when the enemy is there and the bot has something to pull with.
    bool isPossible() override;
    /// First goes near enough.
    std::vector<NextAction> getPrerequisites() override;
    /// Whom to pull.
    Unit* GetTarget() override;

private:
    /// Takes the spell and the range from the strategy.
    void InitPullAction();
};

/// Ends the pull.
class PullEndAction : public Action
{
public:
    /// Its name is "pull end", unless a class that builds on it gives another one.
    PullEndAction(PlayerbotAI* botAI, std::string const name = "pull end") : Action(botAI, name) {}

    /// Forgets the enemy of the pull, and lets the pet fight again.
    bool Execute(Event event) override;
};

/// The bot walks near enough to pull.
class ReachPullAction : public ReachTargetAction
{
public:
    /// The action "reach pull" of a bot.
    ReachPullAction(PlayerbotAI* botAI) : ReachTargetAction(botAI, "reach pull", botAI->GetRange("spell")) {}

    /// Walks to the distance of the pull.
    bool Execute(Event event) override;
    /// Yes when it is too far away. Not with the strategy "stay".
    bool isUseful() override;
    /// Whom to pull.
    Unit* GetTarget() override;
};

/// After the pull the bot goes back to where it stood.
class ReturnToPullPositionAction : public MovementAction
{
public:
    /// The action "return to pull position" of a bot.
    ReturnToPullPositionAction(PlayerbotAI* botAI) : MovementAction(botAI, "return to pull position") {}

    /// Walks back.
    bool Execute(Event event) override;
    /// Yes when the enemy fights, and the bot is away from its place.
    bool isUseful() override;
};

#endif
