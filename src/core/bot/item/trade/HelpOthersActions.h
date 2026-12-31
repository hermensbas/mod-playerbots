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
    /// The action with this name.
    HelpOthersAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    /// Yes when it stands still, is not busy, and somebody is near.
    bool isUseful() override;
    /// Helps the first one that it wants to help.
    bool Execute(Event event) override;

protected:
    /// Does it.
    /// @return false when there is nothing to do for this one
    virtual bool Help(Player* player) = 0;
    /// Turns to the other one, and says a sentence.
    void SayTo(Player* player, std::string const& textName, std::string const& text, std::string const& item);

private:
    /// Always for the guild, sometimes for the group, seldom for a stranger.
    bool WantsToHelp(Player* player);
};

/// Gives away something that this bot would sell, and the other one can use.
class GiveUsefulItemAction : public HelpOthersAction
{
public:
    /// The action "give useful item" of a bot.
    GiveUsefulItemAction(PlayerbotAI* botAI) : HelpOthersAction(botAI, "give useful item") {}

protected:
    /// Gives the first item that fits.
    bool Help(Player* player) override;
};

/// Puts a better enchantment on something that the other one wears.
class EnchantForOthersAction : public HelpOthersAction
{
public:
    /// The action "enchant for others" of a bot.
    EnchantForOthersAction(PlayerbotAI* botAI) : HelpOthersAction(botAI, "enchant for others") {}

    /// Yes for a bot that knows enchanting.
    bool isUseful() override;

protected:
    /// Casts the best one that it can, and pays for it itself.
    bool Help(Player* player) override;
};

#endif
