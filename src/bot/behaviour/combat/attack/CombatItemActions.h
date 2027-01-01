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
    /// The action with this name.
    UseCombatItemAction(PlayerbotAI* botAI, std::string const name) : Action(botAI, name) {}

    /// Uses the item. With the cheat it gets some first.
    bool Execute(Event event) override;
    /// Yes when it may use the item, and it is ready.
    bool isPossible() override;

protected:
    /// An item to use in a fight, and the skill or level that it needs.
    struct Choice
    {
        uint32 requirement;  // the skill or the level for it
        uint32 itemId;
    };

    /// The first one that the bot has, or can get. The best one stands first.
    [[nodiscard]] uint32 Choose(std::span<Choice const> choices, uint32 skillOrLevel) const;
    /// 0 when there is none.
    [[nodiscard]] virtual uint32 GetItemId() const = 0;
    /// May the bot get this item without buying it?
    [[nodiscard]] virtual bool CanGetForFree() const;
    /// Where to throw it. Without a target it works on the bot itself.
    virtual Unit* GetThrowTarget() { return nullptr; }

    /// The spell of the item, or nullptr without an item.
    [[nodiscard]] SpellInfo const* GetItemSpell() const;
    /// One potion in a fight: the core keeps the last one until the fight ends.
    [[nodiscard]] bool CanDrinkPotion() const;
};

/// Engineers. A blast must not free an enemy from a crowd control, or bring more of them into the fight.
class UseExplosiveAction : public UseCombatItemAction
{
public:
    /// The action with this name.
    UseExplosiveAction(PlayerbotAI* botAI, std::string const name) : UseCombatItemAction(botAI, name) {}

    /// Not in an arena or on a mount, and only when the target is near enough.
    bool isUseful() override;
    /// It makes threat for several enemies.
    ActionThreatType getThreatType() override { return ActionThreatType::Aoe; }

protected:
    /// Is nobody there who sleeps, or who is not in the fight?
    bool IsSafeBlast(Unit* center, float radius);
};

/// Damage to several enemies around the target.
class ThrowBombAction : public UseExplosiveAction
{
public:
    /// The action "throw bomb" of a bot.
    ThrowBombAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "throw bomb") {}

    /// Yes when there are enough enemies around the target.
    bool isUseful() override;

protected:
    /// The best one for its skill in engineering, or 0.
    [[nodiscard]] uint32 GetItemId() const override;
    /// Its enemy.
    Unit* GetThrowTarget() override;
};

/// Holds the target for a moment, so that its cast ends.
class ThrowGrenadeAction : public UseExplosiveAction
{
public:
    /// The action "throw grenade" of a bot.
    ThrowGrenadeAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "throw grenade") {}

    /// Yes when the enemy casts something that this stops.
    bool isUseful() override;

protected:
    /// The best one for its skill in engineering, or 0.
    [[nodiscard]] uint32 GetItemId() const override;
    /// Its enemy.
    Unit* GetThrowTarget() override;
};

/// Damage to all enemies around the bot, and to the bot itself.
class UseSapperChargeAction : public UseExplosiveAction
{
public:
    /// The action "sapper charge" of a bot.
    UseSapperChargeAction(PlayerbotAI* botAI) : UseExplosiveAction(botAI, "sapper charge") {}

    /// Yes with enough enemies around it, and enough health left afterwards.
    bool isUseful() override;

protected:
    /// The best one for its skill in engineering, or 0.
    [[nodiscard]] uint32 GetItemId() const override;
};

/// The tank of a group at a boss (cmangos: stoneshield potion).
class DrinkArmorPotionAction : public UseCombatItemAction
{
public:
    /// The action "armor potion" of a bot.
    DrinkArmorPotionAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "armor potion") {}

    /// Yes for a tank that a boss attacks, at the beginning of the fight.
    bool isUseful() override;

protected:
    /// The best one for its level, or 0.
    [[nodiscard]] uint32 GetItemId() const override;
};

/// No stun and nothing that slows, for who carries the flag.
class DrinkFreeActionPotionAction : public UseCombatItemAction
{
public:
    /// The action "free action potion" of a bot.
    DrinkFreeActionPotionAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "free action potion") {}

    /// Yes in a battleground with an enemy player near.
    bool isUseful() override;

protected:
    /// The potion, or 0 below its level.
    [[nodiscard]] uint32 GetItemId() const override;
};

/// Mana for health. It is no potion.
class UseDarkRuneAction : public UseCombatItemAction
{
public:
    /// The action "dark rune" of a bot.
    UseDarkRuneAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "dark rune") {}

    /// Yes in a fight with little mana and enough health. Not for mages.
    bool isUseful() override;

protected:
    /// The rune, or 0 below its level.
    [[nodiscard]] uint32 GetItemId() const override;
};

/// Made with First Aid. Only when the bot has one.
class UseAntiVenomAction : public UseCombatItemAction
{
public:
    /// The action "anti-venom" of a bot.
    UseAntiVenomAction(PlayerbotAI* botAI) : UseCombatItemAction(botAI, "anti-venom") {}

    /// Yes when it is poisoned and has some.
    bool isUseful() override;

protected:
    /// The best one for its skill in first aid, or 0.
    [[nodiscard]] uint32 GetItemId() const override;
    /// Never: it is not worth a cheat.
    [[nodiscard]] bool CanGetForFree() const override { return false; }
};

#endif
