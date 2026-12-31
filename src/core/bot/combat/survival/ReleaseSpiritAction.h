/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_RELEASESPIRITACTION_H
#define PLAYERBOTS_RELEASESPIRITACTION_H

#include "Action.h"
#include "ReviveFromCorpseAction.h"

class PlayerbotAI;

/// The order "release": a dead bot becomes a ghost.
class ReleaseSpiritAction : public Action
{
public:
    /// Its name is "release", unless a class that builds on it gives another one.
    ReleaseSpiritAction(PlayerbotAI* botAI, std::string const& name = "release") : Action(botAI, name) {}

    /// Releases, and tells it.
    bool Execute(Event event) override;
    /// Repairs all for a bot with a player, so that it is ready again.
    void RepairForPlayer();
    /// Writes a line to the log.
    void LogRelease(std::string const& releaseType) const;
};

/// A dead bot becomes a ghost by itself, also in a battleground.
class AutoReleaseSpiritAction : public ReleaseSpiritAction
{
public:
    /// Its name is "auto release", unless a class that builds on it gives another one.
    AutoReleaseSpiritAction(PlayerbotAI* botAI, std::string const& name = "auto release")
        : ReleaseSpiritAction(botAI, name)
    {
    }

    /// Releases, and waits in a battleground for the spirit healer.
    bool Execute(Event event) override;
    /// Yes when it is dead and should not wait for a helper.
    bool isUseful() override;

private:
    /// Goes to the spirit healer, and speaks to them.
    void HandleBattlegroundSpiritHealer();
    /// Should it release now: without a group, or when its leader is away?
    bool ShouldAutoRelease() const;
    /// Are the seconds over that a dead bot waits in a battleground, so that no shot follows its ghost?
    bool ShouldDelayBattlegroundRelease() const;

    time_t m_bgGossipTime = 0;
};

/// Gives up on the place where the bot is: it revives and starts again at the start position of its race
/// and class, as in cmangos. A graveyard can be on the same plateau or island as the bot.
class RepopAction : public Action
{
public:
    /// The action "repop" of a bot.
    RepopAction(PlayerbotAI* botAI) : Action(botAI, "repop") {}

    /// Brings it to life at its start position.
    bool Execute(Event event) override;
    /// Not in a battleground or with a player.
    bool isUseful() override;
};

// SelfResurrectAction action registration

/// A dead bot uses its soulstone or Reincarnation.
class SelfResurrectAction : public Action
{
public:
    /// The action "self resurrect" of a bot.
    SelfResurrectAction(PlayerbotAI* botAI) : Action(botAI, "self resurrect") {}
    /// Uses it.
    virtual bool Execute(Event event) override;
    /// Yes when it is dead and has one.
    bool isUseful() override;
};

#endif
