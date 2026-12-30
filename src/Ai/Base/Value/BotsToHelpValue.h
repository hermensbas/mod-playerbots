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
    BotsToHelpValue(PlayerbotAI* botAI, std::string const name = "bots to help")
        : ObjectGuidListCalculatedValue(botAI, name, 5)
    {
    }

    GuidVector Calculate() override;

protected:
    virtual bool CanBeHelped(Player* player);
    bool IsNearAndCalm(Player* player);

private:
    bool CanHelpOthers();
};

/// The same for buffs. As in cmangos players and their bots get those too.
class PlayersToBuffValue : public BotsToHelpValue
{
public:
    PlayersToBuffValue(PlayerbotAI* botAI) : BotsToHelpValue(botAI, "players to buff") {}

protected:
    bool CanBeHelped(Player* player) override;
};

#endif
