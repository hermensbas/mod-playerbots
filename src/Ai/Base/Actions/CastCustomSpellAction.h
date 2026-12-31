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

// Also in an own strategy: "cast::fireball" (cmangos).
class CastCustomSpellAction : public InventoryAction, public Qualified
{
public:
    CastCustomSpellAction(PlayerbotAI* botAI, std::string const name = "cast custom spell")
        : InventoryAction(botAI, name)
    {
    }

    bool Execute(Event event) override;
    virtual std::string const castString(WorldObject* /*target*/) { return "cast"; }

protected:
    bool ncCast = false;

private:
    // "cast summon <name>" of a warlock, or only "cast summon" with the member as the target of the player.
    bool SummonMember(std::string name);
    // Puts an order at the end of the list, as if the player gave it again.
    void OrderAgain(std::string const& order, Player* player);
};

class CastCustomNcSpellAction : public CastCustomSpellAction
{
public:
    CastCustomNcSpellAction(PlayerbotAI* botAI, std::string const name = "cast custom nc spell")
        : CastCustomSpellAction(botAI, name)
    {
    }

    bool isUseful() override;
    std::string const castString(WorldObject* target) override;
};

class DisEnchantRandomItemAction : public CastCustomSpellAction
{
public:
    DisEnchantRandomItemAction(PlayerbotAI* botAI) : CastCustomSpellAction(botAI, "disenchant random item") {}

    bool isUseful() override;
    bool Execute(Event event) override;
};

// Puts a better enchantment on something that the bot wears (from cmangos).
class EnchantRandomItemAction : public Action
{
public:
    EnchantRandomItemAction(PlayerbotAI* botAI) : Action(botAI, "enchant random item") {}

    bool isUseful() override;
    bool Execute(Event event) override;

    // The best that the bot can do for something that the owner wears, or nullptr. Never a worse one (cmangos).
    static std::pair<SpellInfo const*, Item*> FindBest(PlayerbotAI* botAI, Player* owner);

private:
    std::pair<SpellInfo const*, Item*> FindForSkill();
};

#endif
