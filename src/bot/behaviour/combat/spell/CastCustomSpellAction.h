/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CASTCUSTOMSPELLACTION_H
#define PLAYERBOTS_CASTCUSTOMSPELLACTION_H

#include "ListSpellsAction.h"

class PlayerbotAI;
class SpellInfo;
class WorldObject;

/// Also in an own strategy: "cast::fireball" (cmangos).
class CastCustomSpellAction : public InventoryAction, public Qualified
{
public:
    /// Its name is "cast custom spell", unless a class that builds on it gives another one.
    CastCustomSpellAction(PlayerbotAI* botAI, std::string const name = "cast custom spell")
        : InventoryAction(botAI, name)
    {
    }

    /// Reads the spell and its target from the text, and casts it.
    bool Execute(Event event) override;
    /// The order as text, to cast it once more.
    virtual std::string const castString(WorldObject* /*target*/) { return "cast"; }

protected:
    bool ncCast = false;

private:
    /// "cast summon <name>" of a warlock, or only "cast summon" with the member as the target of the player.
    bool SummonMember(std::string name);
};

/// The order "castnc": casts a spell, only outside of a fight.
class CastCustomNcSpellAction : public CastCustomSpellAction
{
public:
    /// Its name is "cast custom nc spell", unless a class that builds on it gives another one.
    CastCustomNcSpellAction(PlayerbotAI* botAI, std::string const name = "cast custom nc spell")
        : CastCustomSpellAction(botAI, name)
    {
    }

    /// Yes outside of a fight.
    bool isUseful() override;
    /// The order as text, to cast it once more.
    std::string const castString(WorldObject* target) override;
};

/// Disenchants an item that the bot does not need.
class DisEnchantRandomItemAction : public CastCustomSpellAction
{
public:
    /// For the spell "disenchant random item".
    DisEnchantRandomItemAction(PlayerbotAI* botAI) : CastCustomSpellAction(botAI, "disenchant random item") {}

    /// Yes when it knows enchanting and has such an item.
    bool isUseful() override;
    /// Disenchants one of these items.
    bool Execute(Event event) override;
};

/// Puts a better enchantment on something that the bot wears (from cmangos).
class EnchantRandomItemAction : public Action
{
public:
    /// The action "enchant random item" of a bot.
    EnchantRandomItemAction(PlayerbotAI* botAI) : Action(botAI, "enchant random item") {}

    /// Yes for a profession with enchantments, outside of a fight.
    bool isUseful() override;
    /// Enchants something that it wears, or something cheap to get better at it.
    bool Execute(Event event) override;

    /// The best that the bot can do for something that the owner wears, or nullptr. Never a worse one (cmangos).
    static std::pair<SpellInfo const*, Item*> FindBest(PlayerbotAI* botAI, Player* owner);

private:
    /// A spell and an item with which its skill still goes up.
    std::pair<SpellInfo const*, Item*> FindForSkill();
};

#endif
