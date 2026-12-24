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

class ReleaseSpiritAction : public Action
{
public:
    ReleaseSpiritAction(PlayerbotAI* botAI, std::string const& name = "release")
        : Action(botAI, name) {}

    bool Execute(Event event) override;
    void LogRelease(std::string const& releaseType) const;

protected:
    void IncrementDeathCount() const;
};

class AutoReleaseSpiritAction : public ReleaseSpiritAction
{
public:
    AutoReleaseSpiritAction(PlayerbotAI* botAI, std::string const& name = "auto release")
        : ReleaseSpiritAction(botAI, name) {}

    bool Execute(Event event) override;
    bool isUseful() override;

private:
    bool HandleBattlegroundSpiritHealer();
    bool ShouldAutoRelease() const;
    bool ShouldDelayBattlegroundRelease() const;

    time_t m_bgGossipTime = 0;
};

// Gives up on the place where the bot is: it revives and starts again at the start position of its race
// and class, as in cmangos. A graveyard can be on the same plateau or island as the bot.
class RepopAction : public Action
{
public:
    RepopAction(PlayerbotAI* botAI) : Action(botAI, "repop") {}

    bool Execute(Event event) override;
    bool isUseful() override;
};

// SelfResurrectAction action registration

class SelfResurrectAction : public Action
{
public:
    SelfResurrectAction(PlayerbotAI* botAI) : Action(botAI, "self resurrect") {}
    virtual bool Execute(Event event) override;
    bool isUseful() override;
};

#endif
