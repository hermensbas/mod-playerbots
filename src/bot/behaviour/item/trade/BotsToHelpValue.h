/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BOTSTOHELPVALUE_H
#define PLAYERBOTS_BOTSTOHELPVALUE_H

#include "Value.h"

/// Some random bots near this one that it can give items and enchantments, while it has time for them. As in cmangos
/// not for players.
class BotsToHelpValue : public ObjectGuidListCalculatedValue
{
public:
    /// Its name is "bots to help", unless a class that builds on it gives another one.
    BotsToHelpValue(PlayerbotAI* botAI, std::string const name = "bots to help")
        : ObjectGuidListCalculatedValue(botAI, name, 5)
    {
    }

    /// Some of those near it, at random.
    GuidVector Calculate() override;

protected:
    /// Only bots without a player.
    virtual bool CanBeHelped(Player* player);
    /// Is this one near, alive, and not in a fight, a duel or hidden?
    bool IsNearAndCalm(Player* player);

private:
    /// Has this bot time for others?
    bool CanHelpOthers();
};

/// The same for buffs. As in cmangos players and their bots get those too.
class PlayersToBuffValue : public BotsToHelpValue
{
public:
    /// The value "players to buff" of a bot.
    PlayersToBuffValue(PlayerbotAI* botAI) : BotsToHelpValue(botAI, "players to buff") {}

protected:
    /// Everybody who is near and not in a fight.
    bool CanBeHelped(Player* player) override;
};

#endif
