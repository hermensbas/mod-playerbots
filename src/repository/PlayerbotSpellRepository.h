/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_PLAYERBOTSPELLREPOSITORY_H
#define PLAYERBOTS_PLAYERBOTSPELLREPOSITORY_H

#include "DBCStructure.h"

#include <cstdint>
#include <map>
#include <set>
#include <unordered_map>
#include <vector>

class SpellInfo;

/// One SkillLineAbility row of a profession, in the order of the bits in a profession link.
struct TradeSkillLinkEntry
{
    uint32_t spellId;
    uint32_t raceMask;
    uint32_t classMask;
    bool bindOnPickup;  // the recipe creates a bind-on-pickup item
};

/// A link to a profession, and the recipes that belong to it.
struct TradeSkillLinkData
{
    uint32_t tradeSpellId;  // profession spell the link opens
    std::vector<TradeSkillLinkEntry> entries;
};

/// Answers questions about spells and professions from lists that are made once at the start.
class PlayerbotSpellRepository
{
public:
    /// The only one, for the whole server.
    static PlayerbotSpellRepository& Instance()
    {
        static PlayerbotSpellRepository instance;

        return instance;
    }

    /// Builds the lists. Once, at the start.
    void Initialize();

    /// The skill to which this spell belongs, or nullptr.
    SkillLineAbilityEntry const* GetSkillLine(uint32_t spellId) const;
    /// Does a vendor sell this item?
    bool IsItemBuyable(uint32_t itemId) const;
    /// The spells that open this kind of lock.
    std::vector<uint32_t> const& GetOpeningSpells(uint32_t lockType) const;
    /// The riding skill that this mount needs.
    uint32_t GetRequiredRidingSkill(SpellInfo const* mountSpell) const;
    /// What is needed for the link of a profession, or nullptr.
    TradeSkillLinkData const* GetTradeSkillLinkData(uint32_t skillId) const;

private:
    /// Begins empty.
    PlayerbotSpellRepository() = default;
    /// Nothing to clean up.
    ~PlayerbotSpellRepository() = default;

    /// Prepares the links of the professions.
    void InitTradeSkillLinks(std::unordered_map<uint32_t, std::vector<SkillLineAbilityEntry const*>>& abilitiesBySkill);

    /// It cannot be copied.
    PlayerbotSpellRepository(PlayerbotSpellRepository const&) = delete;
    /// It cannot be assigned.
    PlayerbotSpellRepository& operator=(PlayerbotSpellRepository const&) = delete;

    /// It cannot be moved.
    PlayerbotSpellRepository(PlayerbotSpellRepository&&) = delete;
    /// It cannot be moved.
    PlayerbotSpellRepository& operator=(PlayerbotSpellRepository&&) = delete;

    std::map<uint32_t, SkillLineAbilityEntry const*> skillSpells;
    std::set<uint32_t> vendorItems;
    std::map<uint32_t, std::vector<uint32_t>> _openingSpells;
    std::unordered_map<uint32_t, uint32_t> _ridingSkillByMount;
    std::unordered_map<uint32_t, TradeSkillLinkData> _tradeSkillLinks;
};

#endif
