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
    PullRequestAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    bool Execute(Event event) override;

protected:
    virtual Unit* GetPullTarget(Event event) = 0;
};

/// The order to pull the target of the player.
class PullMyTargetAction : public PullRequestAction
{
public:
    PullMyTargetAction(PlayerbotAI* botAI) : PullRequestAction(botAI, "pull my target") {}

private:
    Unit* GetPullTarget(Event event) override;
};

/// The order to pull the target with the icon.
class PullRtiTargetAction : public PullRequestAction
{
public:
    PullRtiTargetAction(PlayerbotAI* botAI) : PullRequestAction(botAI, "pull rti target") {}

private:
    Unit* GetPullTarget(Event event) override;
};

/// Gets the bot ready to pull.
class PullStartAction : public Action
{
public:
    PullStartAction(PlayerbotAI* botAI, std::string const name = "pull start") : Action(botAI, name) {}

    bool Execute(Event event) override;
};

/// Pulls the enemy with a shot, a spell or a throw.
class PullAction : public CastSpellAction
{
public:
    PullAction(PlayerbotAI* botAI, std::string const name = "pull action");

    bool Execute(Event event) override;
    bool isPossible() override;
    std::vector<NextAction> getPrerequisites() override;
    Unit* GetTarget() override;

private:
    void InitPullAction();
};

/// Ends the pull.
class PullEndAction : public Action
{
public:
    PullEndAction(PlayerbotAI* botAI, std::string const name = "pull end") : Action(botAI, name) {}

    bool Execute(Event event) override;
};

/// The bot walks near enough to pull.
class ReachPullAction : public ReachTargetAction
{
public:
    ReachPullAction(PlayerbotAI* botAI) : ReachTargetAction(botAI, "reach pull", botAI->GetRange("spell")) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    Unit* GetTarget() override;
};

/// After the pull the bot goes back to where it stood.
class ReturnToPullPositionAction : public MovementAction
{
public:
    ReturnToPullPositionAction(PlayerbotAI* botAI) : MovementAction(botAI, "return to pull position") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
