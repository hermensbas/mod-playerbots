/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_BUDGETVALUES_H
#define PLAYERBOTS_BUDGETVALUES_H

#include "NamedObjectContext.h"
#include "Trainer.h"
#include "Value.h"

class Item;
class PlayerbotAI;

enum class NeedMoneyFor : uint32
{
    none = 0,
    repair = 1,
    ammo = 2,
    spells = 3,
    travel = 4,
    consumables = 5,
    gear = 6,
    guild = 7,
    skilltraining = 8,
    tradeskill = 9,
    ah = 10,
    mount = 11,
    anything = 12
};

/// What a repair costs when all gear is broken.
class MaxGearRepairCostValue : public Uint32CalculatedValue
{
public:
    MaxGearRepairCostValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "max repair cost", 60) {}

    uint32 Calculate() override;
};

/// What the repair costs now.
class RepairCostValue : public Uint32CalculatedValue
{
public:
    RepairCostValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "repair cost", 60) {}

    // `isFullCost`: as if the item was broken.
    static uint32 GetRepairCost(Item const* item, bool isFullCost = false);
    uint32 Calculate() override;
};

/// What the bot needs at least: the repair of its first broken weapon. Is no weapon broken, then of everything.
class MinRepairCostValue : public Uint32CalculatedValue
{
public:
    MinRepairCostValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "min repair cost", 60) {}

    uint32 Calculate() override;
};

/// What all that the trainers of one kind (Trainer::Type) can teach the bot now costs.
class TrainCostValue : public Uint32CalculatedValue, public Qualified
{
public:
    TrainCostValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "train cost", 60) {}

    uint32 Calculate() override;
    static uint32 GetCost(Player* bot, Trainer::Type type);
};

/// How much money the bot needs for one purpose.
class MoneyNeededForValue : public Uint32CalculatedValue, public Qualified
{
public:
    MoneyNeededForValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "money needed for", 60) {}

    uint32 Calculate() override;
};

/// How much money the bot needs for this purpose, and for all that are more important.
class TotalMoneyNeededForValue : public Uint32CalculatedValue, public Qualified
{
public:
    TotalMoneyNeededForValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "total money needed for", 60) {}

    uint32 Calculate() override;

private:
    std::vector<NeedMoneyFor> saveMoneyFor = {NeedMoneyFor::repair, NeedMoneyFor::ammo,   NeedMoneyFor::ah,
                                              NeedMoneyFor::guild,  NeedMoneyFor::spells, NeedMoneyFor::travel};
};

/// How much money the bot can spend on this purpose.
class FreeMoneyForValue : public Uint32CalculatedValue, public Qualified
{
public:
    FreeMoneyForValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "free money for") {}

    uint32 Calculate() override;
};

/// Whether the bot has enough money for this purpose.
class HasAllMoneyForValue : public BoolCalculatedValue, public Qualified
{
public:
    HasAllMoneyForValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "has all money for") {}

    bool Calculate() override;
};

/// Whether the bot should earn money first.
class ShouldGetMoneyValue : public BoolCalculatedValue
{
public:
    ShouldGetMoneyValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should get money", 2) {}

    bool Calculate() override;
};

#endif
