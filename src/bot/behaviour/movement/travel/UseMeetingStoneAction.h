/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_USEMEETINGSTONEACTION_H
#define PLAYERBOTS_USEMEETINGSTONEACTION_H

#include "MovementActions.h"

class Player;
class PlayerbotAI;

/// The order "summon": the bot comes to its player at once.
class SummonAction : public MovementAction
{
public:
    /// Its name is "summon", unless a class that builds on it gives another one.
    SummonAction(PlayerbotAI* botAI, std::string const name = "summon") : MovementAction(botAI, name) {}

    /// Comes to its player.
    bool Execute(Event event) override;
    /// Teleports this one to a free place near the other one. `preserveAuras`: food and other effects go on.
    bool Teleport(Player* summoner, Player* player, bool preserveAuras);

private:
    /// Do the settings and the place allow a summon now? When not, the bot says why.
    bool MayCome(Player* summoner);
};

/// The player used a meeting stone: the bot comes to it.
class UseMeetingStoneAction : public SummonAction
{
public:
    /// The action "use meeting stone" of a bot.
    UseMeetingStoneAction(PlayerbotAI* botAI) : SummonAction(botAI, "use meeting stone") {}

    /// Comes to its player.
    bool Execute(Event event) override;
};

/// The bot says yes to a summon of a warlock or a meeting stone.
class AcceptSummonAction : public Action
{
public:
    /// The action "accept summon" of a bot.
    AcceptSummonAction(PlayerbotAI* botAI) : Action(botAI, "accept summon") {}

    /// Says yes.
    bool Execute(Event event) override;
};

#endif
