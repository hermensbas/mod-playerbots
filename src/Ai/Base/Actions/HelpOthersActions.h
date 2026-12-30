/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_HELPOTHERSACTIONS_H
#define PLAYERBOTS_HELPOTHERSACTIONS_H

#include "Action.h"

/// Does something for another bot that stands next to this one, as in cmangos (RpgTradeUsefulAction, RpgEnchantAction).
class HelpOthersAction : public Action
{
public:
    HelpOthersAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    bool isUseful() override;
    bool Execute(Event event) override;

protected:
    virtual bool Help(Player* player) = 0;
    void SayTo(Player* player, std::string const& textName, std::string const& text, std::string const& item);

private:
    // Always for the guild, sometimes for the group, seldom for a stranger.
    bool WantsToHelp(Player* player);
};

/// Gives away something that this bot would sell, and the other one can use.
class GiveUsefulItemAction : public HelpOthersAction
{
public:
    GiveUsefulItemAction(PlayerbotAI* botAI) : HelpOthersAction(botAI, "give useful item") {}

protected:
    bool Help(Player* player) override;
};

/// Puts a better enchantment on something that the other one wears.
class EnchantForOthersAction : public HelpOthersAction
{
public:
    EnchantForOthersAction(PlayerbotAI* botAI) : HelpOthersAction(botAI, "enchant for others") {}

    bool isUseful() override;

protected:
    bool Help(Player* player) override;
};

#endif
