/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "PartyMemberWithoutItemValue.h"
#include "Playerbots.h"

/// Is this a living member near the bot without the item?
class PlayerWithoutItemPredicate : public FindPlayerPredicate, public PlayerbotAIAware
{
public:
    /// `item`: which item, by its name or kind.
    PlayerWithoutItemPredicate(PlayerbotAI* botAI, std::string const item)
        : FindPlayerPredicate(), PlayerbotAIAware(botAI), item(item)
    {
    }

    /// Is it one? Only bots.
    bool Check(Unit* unit) override
    {
        if (!unit->IsAlive())
        {
            return false;
        }

        Player* member = unit->ToPlayer();
        if (!member)
        {
            return false;
        }

        if (!(member->IsInSameGroupWith(botAI->GetBot()) || member->IsInSameRaidWith(botAI->GetBot())))
        {
            return false;
        }

        PlayerbotAI* memberbotAI = GET_PLAYERBOT_AI(member);
        if (!memberbotAI)
        {
            return false;
        }

        return !memberbotAI->GetAiObjectContext()->GetValue<uint32>("item count", item)->Get();
    }

private:
    std::string const item;
};

Unit* PartyMemberWithoutItemValue::Calculate()
{
    FindPlayerPredicate* predicate = CreatePredicate();
    Unit* unit = FindPartyMember(*predicate);
    delete predicate;
    return unit;
}

FindPlayerPredicate* PartyMemberWithoutItemValue::CreatePredicate()
{
    return new PlayerWithoutItemPredicate(botAI, qualifier);
}

/// Is this a member without food? Not those who need none.
class PlayerWithoutFoodPredicate : public PlayerWithoutItemPredicate
{
public:
    /// The one "conjured food" of a bot.
    PlayerWithoutFoodPredicate(PlayerbotAI* botAI) : PlayerWithoutItemPredicate(botAI, "conjured food") {}

    /// Is it one? A mage makes its own food.
    bool Check(Unit* unit) override
    {
        if (!PlayerWithoutItemPredicate::Check(unit))
        {
            return false;
        }

        Player* member = unit->ToPlayer();
        if (!member)
        {
            return false;
        }

        return member->getClass() != CLASS_MAGE;
    }
};

/// Is this a member without water? Not those who use no mana.
class PlayerWithoutWaterPredicate : public PlayerWithoutItemPredicate
{
public:
    /// The one "conjured water" of a bot.
    PlayerWithoutWaterPredicate(PlayerbotAI* botAI) : PlayerWithoutItemPredicate(botAI, "conjured water") {}

    /// Is it one? Only classes with mana, and no mage.
    bool Check(Unit* unit) override
    {
        if (!PlayerWithoutItemPredicate::Check(unit))
        {
            return false;
        }

        Player* member = dynamic_cast<Player*>(unit);
        if (!member)
        {
            return false;
        }

        uint8 cls = member->getClass();
        return cls == CLASS_DRUID || cls == CLASS_HUNTER || cls == CLASS_PALADIN || cls == CLASS_PRIEST ||
               cls == CLASS_SHAMAN || cls == CLASS_WARLOCK;
    }
};

FindPlayerPredicate* PartyMemberWithoutFoodValue::CreatePredicate()
{
    return new PlayerWithoutFoodPredicate(botAI);
}

FindPlayerPredicate* PartyMemberWithoutWaterValue::CreatePredicate()
{
    return new PlayerWithoutWaterPredicate(botAI);
}
