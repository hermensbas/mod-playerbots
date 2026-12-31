/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_COMBATITEMACTIONS_H
#define PLAYERBOTS_COMBATITEMACTIONS_H

#include <span>

#include "Action.h"

class PlayerbotAI;
class SpellInfo;
class Unit;

/// An item for a special moment in a fight (from cmangos, with the items of Wrath of the Lich King). With the cheat
/// "item" a bot that has none gets some.
class UseCombatItemAction : public Action
{
public:
    UseCombatItemAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    bool Execute(Event event) override;
    bool isPossible() override;

protected:
    /// An item to use in a fight, and the skill or level that it needs.
    struct Choice
    {
        uint32 requirement;  // the skill or the level for it
        uint32 itemId;
    };

    // The first one that the bot has, or can get. The best one stands first.
    [[nodiscard]] uint32 Choose(std::span<Choice const> choices, uint32 skillOrLevel) const;
    // 0 when there is none.
    [[nodiscard]] virtual uint32 GetItemId() const = 0;
    [[nodiscard]] virtual bool CanGetForFree() const;
    // Where to throw it. Without a target it works on the bot itself.
    virtual Unit* GetThrowTarget() { return nullptr; }

    [[nodiscard]] SpellInfo const* GetItemSpell() const;
    // One potion in a fight: the core keeps the last one until the fight ends.
    [[nodiscard]] bool CanDrinkPotion() const;
};

/// Engineers. A blast must not free an enemy from a crowd control, or bring more of them into the fight.
class UseExplosiveAction : public UseCombatItemAction
{
public:
    UseExplosiveAction(PlayerbotAI* botAI, std::string const name) : UseCombatItemAction(botAI, name) {}

    bool isUseful() override;
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }

protected:
    bool IsSafeBlast(Unit* center, float radius);
};

/// Damage to several enemies around the target.
class ThrowBombAction : public UseExplosiveAction
{
public:
    ThrowBombAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "throw bomb") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
    Unit* GetThrowTarget() override;
};

/// Holds the target for a moment, so that its cast ends.
class ThrowGrenadeAction : public UseExplosiveAction
{
public:
    ThrowGrenadeAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "throw grenade") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
    Unit* GetThrowTarget() override;
};

/// Damage to all enemies around the bot, and to the bot itself.
class UseSapperChargeAction : public UseExplosiveAction
{
public:
    UseSapperChargeAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "sapper charge") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
};

/// The tank of a group at a boss (cmangos: stoneshield potion).
class DrinkArmorPotionAction : public UseCombatItemAction
{
public:
    DrinkArmorPotionAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "armor potion") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
};

/// No stun and nothing that slows, for who carries the flag.
class DrinkFreeActionPotionAction : public UseCombatItemAction
{
public:
    DrinkFreeActionPotionAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "free action potion") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
};

/// Mana for health. It is no potion.
class UseDarkRuneAction : public UseCombatItemAction
{
public:
    UseDarkRuneAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "dark rune") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
};

/// Made with First Aid. Only when the bot has one.
class UseAntiVenomAction : public UseCombatItemAction
{
public:
    UseAntiVenomAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "anti-venom") {}

    bool isUseful() override;

protected:
    [[nodiscard]] uint32 GetItemId() const override;
    [[nodiscard]] bool CanGetForFree() const override { return false; }
};

#endif
