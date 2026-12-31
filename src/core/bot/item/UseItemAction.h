/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_USEITEMACTION_H
#define PLAYERBOTS_USEITEMACTION_H

#include "Action.h"

class Item;
class ObjectGuid;
class PlayerbotAI;
class Unit;

constexpr uint32 ITEM_HEARTHSTONE = 6948;
constexpr uint32 ITEM_SCOURGESTONE = 40582;

/// The bot uses an item.
class UseItemAction : public Action
{
public:
    /// `itemName`: which item, by its name or kind. `selfOnly`: only on the bot itself.
    UseItemAction(PlayerbotAI* botAI, std::string const name = "use", bool selfOnly = false,
                  std::string const itemName = "")
        : Action(botAI, name), itemName(itemName.empty() ? name : itemName), selfOnly(selfOnly)
    {
    }

    /// Reads which item, and on what, and uses it.
    bool Execute(Event event) override;
    /// Yes when the bot has the item.
    bool isPossible() override;
    /// Uses the item on an object.
    bool UseItemOnGameObject(Item* item, ObjectGuid go);
    /// Such an item in the bags that has no cooldown, or nullptr.
    static Item* FindReadyItem(PlayerbotAI* botAI, std::string const& name);
    /// The nearest object that the bot can click, or an empty GUID.
    ObjectGuid FindNearestObject();
    /// Uses a potion, scroll or bandage that the bot does not have, with the cheat "item".
    bool UseFreeItem(std::string const& name);

protected:
    std::string itemName;
    /// Uses the item. The core finds the target.
    bool UseItemAuto(Item* item);
    /// Uses the item on an object, another item or somebody.
    bool UseItem(Item* item, ObjectGuid go, Item* itemTarget, Unit* unitTarget = nullptr);
    /// Clicks on this object.
    bool UseGameObject(ObjectGuid guid);
    /// Opens the lock of this object with a skill, such as mining.
    bool OpenLock(GameObject* go);
    /// Tells that it eats, drinks or takes something, when the settings want that.
    void TellConsumableUse(Item* item, std::string const action, float percent);
    /// Lets the bot sit as long as the food works.
    void WaitForMeal(uint32 mealTime);
    /// Puts a gem into this item. `replace`: also in place of another gem.
    bool SocketItem(Item* item, Item* gem, bool replace = false);

private:
    bool selfOnly;
};

/// The bot uses an item when its spell is useful now.
class UseSpellItemAction : public UseItemAction
{
public:
    /// `selfOnly`: only on the bot itself.
    UseSpellItemAction(PlayerbotAI* botAI, std::string const name, bool selfOnly = false)
        : UseItemAction(botAI, name, selfOnly)
    {
    }

    /// Yes when its spell would do something.
    bool isUseful() override;
};

/// The bot uses a healthstone.
class UseHealthstoneAction : public UseItemAction
{
public:
    /// The action "healthstone" of a bot.
    UseHealthstoneAction(PlayerbotAI* botAI) : UseItemAction(botAI, "healthstone") {}
    /// Uses it. With the cheat "item" the bot gets one first.
    bool Execute(Event event) override;
    /// Yes when it has one that is ready, or may get one.
    bool isPossible() override;
    /// Yes: health is more important than a cast.
    bool ShouldReactionInterruptCast() const override { return true; }

private:
    time_t nextFreeStone{0};
};

/// From cmangos: in a fight for a base or a flag a bot plants the battle standard of its side. That gives the group
/// more health.
class BattleStandardAction : public Action
{
public:
    /// The action "battle standard" of a bot.
    BattleStandardAction(PlayerbotAI* botAI) : Action(botAI, "battle standard") {}

    /// Plants it.
    bool Execute(Event event) override;
    /// Yes in a battleground, when the cheat "item" is on and none stands near.
    bool isUseful() override;

private:
    time_t nextTime{0};
};

/// The bot drinks a potion. Only one in each fight.
class UsePotionAction : public UseItemAction
{
public:
    /// The action with this name.
    UsePotionAction(PlayerbotAI* botAI, std::string const name) : UseItemAction(botAI, name) {}
    /// Yes: health is more important than a cast.
    bool ShouldReactionInterruptCast() const override { return true; }

    /// Drinks it. With the cheat "item" the bot gets one first.
    bool Execute(Event event) override;
    /// Yes in a fight in which it had none yet.
    bool isUseful() override;
    /// Yes when it has one that is ready, or may get one.
    bool isPossible() override;
};

/// The bot drinks a healing potion.
class UseHealingPotion : public UsePotionAction
{
public:
    /// The action "healing potion" of a bot.
    UseHealingPotion(PlayerbotAI* botAI) : UsePotionAction(botAI, "healing potion") {}
};

/// The bot drinks a mana potion.
class UseManaPotion : public UsePotionAction
{
public:
    /// The action "mana potion" of a bot.
    UseManaPotion(PlayerbotAI* botAI) : UsePotionAction(botAI, "mana potion") {}

    /// Alone only with very little mana.
    bool isUseful() override;
};

/// First Aid on itself, when nothing hits the bot.
class UseBandageAction : public UseItemAction
{
public:
    /// The action "use bandage" of a bot.
    UseBandageAction(PlayerbotAI* botAI) : UseItemAction(botAI, "use bandage", true) {}

    /// Uses it. With the cheat "item" the bot gets one first.
    bool Execute(Event event) override;
    /// Yes when nothing attacks it, and no enemy could stop it soon.
    bool isUseful() override;
    /// Yes when it knows First Aid and has a bandage or the cheat.
    bool isPossible() override;

private:
    /// The best one that it has and can use, or nullptr.
    Item* FindUsableBandage() const;
};

/// The bot goes home with its hearthstone.
class UseHearthStone : public UseItemAction
{
public:
    /// The action "hearthstone" of a bot.
    UseHearthStone(PlayerbotAI* botAI) : UseItemAction(botAI, "hearthstone", true) {}

    /// Stands still and uses it.
    bool Execute(Event event) override;
    /// Yes when it is ready, the bot is not at home, and no fight goes on.
    bool isUseful() override;
    /// Yes when it has one.
    bool isPossible() override;
};

/// The bot learns from a recipe or a mount in its bags.
class UseRandomRecipe : public UseItemAction
{
public:
    /// The action "random recipe" of a bot.
    UseRandomRecipe(PlayerbotAI* botAI) : UseItemAction(botAI, "random recipe", true) {}

    /// Uses the first one that it can learn from.
    bool Execute(Event event) override;
    /// Yes outside of a fight. For the bot of a player only with the strategy "maintenance".
    bool isUseful() override;
    /// Yes when it has one.
    bool isPossible() override;
};

/// The bot uses an item that starts a quest.
class UseStartQuestItem : public UseItemAction
{
public:
    /// The action "start quest item" of a bot.
    UseStartQuestItem(PlayerbotAI* botAI) : UseItemAction(botAI, "start quest item", true) {}

    /// Uses the first one that it wants.
    bool Execute(Event event) override;
    /// Yes outside of a fight, and not for the bot of a player.
    bool isUseful() override;
    /// Yes when it has one that it wants.
    bool isPossible() override;

private:
    /// The rules of a quest giver: not a quest that the bot just dropped, or that it does not do.
    bool IsWanted(Item const* questItem);
};

#endif
