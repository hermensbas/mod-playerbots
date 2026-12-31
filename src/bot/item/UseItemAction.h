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
    UseItemAction(PlayerbotAI* botAI, std::string const name = "use", bool selfOnly = false,
                  std::string const itemName = "")
        : Action(botAI, name), itemName(itemName.empty() ? name : itemName), selfOnly(selfOnly)
    {
    }

    bool Execute(Event event) override;
    bool isPossible() override;
    bool UseItemOnGameObject(Item* item, ObjectGuid go);
    // Such an item in the bags that has no cooldown, or nullptr.
    static Item* FindReadyItem(PlayerbotAI* botAI, std::string const& name);
    ObjectGuid FindNearestObject();
    bool UseFreeItem(std::string const& name);

protected:
    std::string itemName;
    bool UseItemAuto(Item* item);
    bool UseItem(Item* item, ObjectGuid go, Item* itemTarget, Unit* unitTarget = nullptr);
    bool UseGameObject(ObjectGuid guid);
    bool OpenLock(GameObject* go);
    void TellConsumableUse(Item* item, std::string const action, float percent);
    void WaitForMeal(uint32 mealTime);
    bool SocketItem(Item* item, Item* gem, bool replace = false);

private:
    bool selfOnly;
};

/// The bot uses an item when its spell is useful now.
class UseSpellItemAction : public UseItemAction
{
public:
    UseSpellItemAction(PlayerbotAI* botAI, std::string const name, bool selfOnly = false)
        : UseItemAction(botAI, name, selfOnly)
    {
    }

    bool isUseful() override;
};

/// The bot uses a healthstone.
class UseHealthstoneAction : public UseItemAction
{
public:
    UseHealthstoneAction(PlayerbotAI* botAI) : UseItemAction(botAI, "healthstone") {}
    bool Execute(Event event) override;
    bool isPossible() override;
    bool ShouldReactionInterruptCast() const override { return true; }

private:
    time_t nextFreeStone{0};
};

/// From cmangos: in a fight for a base or a flag a bot plants the battle standard of its side. That gives the group
/// more health.
class BattleStandardAction : public Action
{
public:
    BattleStandardAction(PlayerbotAI* botAI) : Action(botAI, "battle standard") {}

    bool Execute(Event event) override;
    bool isUseful() override;

private:
    time_t nextTime{0};
};

/// The bot drinks a potion. Only one in each fight.
class UsePotionAction : public UseItemAction
{
public:
    UsePotionAction(PlayerbotAI* botAI, std::string const name) : UseItemAction(botAI, name) {}
    bool ShouldReactionInterruptCast() const override { return true; }

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
};

/// The bot drinks a healing potion.
class UseHealingPotion : public UsePotionAction
{
public:
    UseHealingPotion(PlayerbotAI* botAI) : UsePotionAction(botAI, "healing potion") {}
};

/// The bot drinks a mana potion.
class UseManaPotion : public UsePotionAction
{
public:
    UseManaPotion(PlayerbotAI* botAI) : UsePotionAction(botAI, "mana potion") {}

    bool isUseful() override;
};

/// First Aid on itself, when nothing hits the bot.
class UseBandageAction : public UseItemAction
{
public:
    UseBandageAction(PlayerbotAI* botAI) : UseItemAction(botAI, "use bandage", true) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;

private:
    Item* FindUsableBandage() const;
};

/// The bot goes home with its hearthstone.
class UseHearthStone : public UseItemAction
{
public:
    UseHearthStone(PlayerbotAI* botAI) : UseItemAction(botAI, "hearthstone", true) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
};

/// The bot learns from a recipe or a mount in its bags.
class UseRandomRecipe : public UseItemAction
{
public:
    UseRandomRecipe(PlayerbotAI* botAI) : UseItemAction(botAI, "random recipe", true) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;
};

/// The bot uses an item that starts a quest.
class UseStartQuestItem : public UseItemAction
{
public:
    UseStartQuestItem(PlayerbotAI* botAI) : UseItemAction(botAI, "start quest item", true) {}

    bool Execute(Event event) override;
    bool isUseful() override;
    bool isPossible() override;

private:
    // The rules of a quest giver: not a quest that the bot just dropped, or that it does not do.
    bool IsWanted(Item const* questItem);
};

#endif
