/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_CRAFTVALUE_H
#define PLAYERBOTS_CRAFTVALUE_H

#include "NamedObjectContext.h"
#include "Value.h"
#include <algorithm>
#include <limits>
#include <map>
#include <vector>

class GameObject;
class Item;
class Player;
class PlayerbotAI;
class SpellInfo;

/// What a player ordered the bot to make, what it needs for it, and what it has got.
class CraftData
{
public:
    /// Nothing to make yet.
    CraftData() : itemId(0) {}

    uint32 itemId;
    // How many pieces the spell makes at once.
    uint32 made{1};
    std::map<uint32, uint32> required, obtained;

    /// Is there nothing to make?
    bool IsEmpty() { return itemId == 0; }
    /// Forgets the order.
    void Reset() { itemId = 0; }
    /// Does it need this item?
    bool IsRequired(uint32 item) { return required.find(item) != required.end(); }
    /// For how many pieces the bot got the materials.
    uint32 CountPieces() const
    {
        uint32 casts = std::numeric_limits<uint32>::max();
        for (auto const& [item, count] : required)
        {
            auto const found = obtained.find(item);
            casts = std::min(casts, found != obtained.end() && count ? found->second / count : 0);
        }

        return required.empty() ? 0 : casts * made;
    }
    /// Counts what the player gave for it.
    void AddObtained(uint32 itemId, uint32 count)
    {
        if (IsRequired(itemId))
        {
            obtained[itemId] += count;
        }
    }

    /// Not as in cmangos: also when the materials were for fewer pieces.
    void Crafted(uint32 count)
    {
        uint32 const casts = (count + made - 1) / made;
        for (auto const& [item, needed] : required)
        {
            obtained[item] -= std::min(obtained[item], needed * casts);
        }
    }
};

/// What the bot makes for a player.
class CraftValue : public ManualSetValue<CraftData&>
{
public:
    /// Its name is "craft", unless a class that builds on it gives another one.
    CraftValue(PlayerbotAI* botAI, std::string const name = "craft") : ManualSetValue<CraftData&>(botAI, data, name) {}

private:
    CraftData data;
};

/// How often the bot can cast the spell in the qualifier with the reagents that it has.
class HasReagentsForValue : public Uint32CalculatedValue, public Qualified
{
public:
    /// The value "has reagents for" of a bot.
    HasReagentsForValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "has reagents for") {}

    /// How often the bot can cast the spell in the qualifier.
    uint32 Calculate() override;

    /// How often the player can cast this spell with the reagents in its bags.
    static uint32 CountCasts(Player* bot, SpellInfo const* spellInfo);
};

/// The spells of its professions that make an item from materials.
class CraftSpellsValue : public CalculatedValue<std::vector<uint32>>
{
public:
    /// The value "craft spells" of a bot, looked up again after 60 seconds.
    CraftSpellsValue(PlayerbotAI* botAI) : CalculatedValue<std::vector<uint32>>(botAI, "craft spells", 60) {}

    /// Looks through the spells of the bot.
    std::vector<uint32> Calculate() override;
};

/// Whether the bot has a use for what the spell in the qualifier makes, or learns from it.
class ShouldCraftSpellValue : public BoolCalculatedValue, public Qualified
{
public:
    /// The value "should craft spell" of a bot, looked up again after 5 seconds.
    ShouldCraftSpellValue(PlayerbotAI* botAI) : BoolCalculatedValue(botAI, "should craft spell", 5) {}

    /// Yes when the bot uses, sells or needs what comes out, or gets better at its profession.
    bool Calculate() override;
};

/// A random spell that the bot can and should craft at this place, or 0.
class SpellToCraftValue : public Uint32CalculatedValue
{
public:
    /// The value "spell to craft" of a bot, looked up again after 30 seconds.
    SpellToCraftValue(PlayerbotAI* botAI) : Uint32CalculatedValue(botAI, "spell to craft", 30) {}

    /// Chooses one of the spells that make sense here. 0 when there is none.
    uint32 Calculate() override;

    /// Random bots that no player leads need no materials with the cheat "item" (cmangos): they should look busy. Not
    /// the bots of a player or in the guild of a player: their goods end up with the player or in the guild bank.
    static bool IsFreeCrafter(PlayerbotAI* botAI);
    /// Whether the bot wears or uses this thing itself.
    static bool IsForItself(PlayerbotAI* botAI, uint32 itemId);
    /// Without materials a bot makes no blue or better items, and nothing that has a cooldown.
    static bool IsSimple(SpellInfo const* spellInfo);
    /// The hammer of a smith and so on.
    static bool HasTools(Player* bot, SpellInfo const* spellInfo);
    /// With the materials of the bot, or without any when it may craft for free.
    static bool Cast(PlayerbotAI* botAI, SpellInfo const* spellInfo, Item* itemTarget = nullptr);
    /// Whether the bot has the materials and the tools for the spell, and a forge and so on when it needs one.
    static bool IsPossible(PlayerbotAI* botAI, uint32 spellId, bool canBeFree = false, bool checkFocus = true);
    /// The nearest forge, anvil, fire and so on, or nullptr.
    static GameObject* FindFocus(PlayerbotAI* botAI, uint32 focusId);
    /// The forges, anvils or fires that the bot needs for something that it can make now.
    static std::unordered_set<uint32> GetWantedFocuses(PlayerbotAI* botAI);

private:
    /// Something simple, only to look busy.
    uint32 PickForShow(std::vector<uint32> const& spells);
};

#endif
