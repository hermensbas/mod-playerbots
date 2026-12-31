/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 *
 * Ported from cmangos-playerbots.
 */

#include "CraftValue.h"
#include "Containers.h"
#include "ItemUsageValue.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "Playerbots.h"
#include "RandomPlayerbotMgr.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <algorithm>
#include <limits>
#include <unordered_map>

uint32 HasReagentsForValue::Calculate()
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(std::stoi(getQualifier()));
    return spellInfo ? CountCasts(bot, spellInfo) : 0;
}

uint32 HasReagentsForValue::CountCasts(Player* bot, SpellInfo const* spellInfo)
{
    uint32 casts = std::numeric_limits<uint32>::max();
    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
    {
        if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i])
        {
            casts = std::min(casts, bot->GetItemCount(spellInfo->Reagent[i]) / spellInfo->ReagentCount[i]);
        }
    }

    return casts;
}

/// Does this spell make an item from materials, with a profession?
static bool IsCraftSpell(SpellInfo const* spellInfo)
{
    SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
    if (!(effect.Effect == SPELL_EFFECT_CREATE_ITEM && effect.ItemType) && effect.Effect != SPELL_EFFECT_CREATE_ITEM_2)
    {
        return false;
    }

    if (!std::any_of(spellInfo->ReagentCount.begin(), spellInfo->ReagentCount.end(),
                     [](uint32 count) { return count > 0; }))
    {
        return false;
    }

    // Not a Healthstone and so on.
    SkillLineAbilityMapBounds const bounds = sSpellMgr->GetSkillLineAbilityMapBounds(spellInfo->Id);
    return std::any_of(bounds.first, bounds.second,
                       [](auto const& entry) { return IsProfessionSkill(entry.second->SkillLine); });
}

std::vector<uint32> CraftSpellsValue::Calculate()
{
    std::vector<uint32> spells;
    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (spellInfo && IsCraftSpell(spellInfo) && bot->HasSpell(spellId))
        {
            spells.push_back(spellId);
        }
    }

    return spells;
}

bool ShouldCraftSpellValue::Calculate()
{
    uint32 const spellId = std::stoi(getQualifier());
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    // Not from what it collects for a quest. A herb can be of use for the profession too, and then the usage is SKILL.
    for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
    {
        if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i] &&
            (!botAI->GetCurrentQuestsRequiringItemId(spellInfo->Reagent[i]).empty() ||
             AI_VALUE2(ItemUsage, "item usage", spellInfo->Reagent[i]) == ITEM_USAGE_QUEST))
        {
            return false;
        }
    }

    if (ItemUsageValue::SpellGivesSkillUp(spellId, bot))
    {
        return true;
    }

    uint32 const itemId = spellInfo->Effects[EFFECT_0].ItemType;
    if (!itemId)
    {
        return true;  // the research of an inscriber, once a day
    }

    if (SpellToCraftValue::IsForItself(botAI, itemId))
    {
        return true;
    }

    switch (AI_VALUE2(ItemUsage, "item usage", itemId))
    {
        // cmangos: to sell it, only when it must earn its living.
        case ITEM_USAGE_SKILL:
        case ITEM_USAGE_AMMO:
        case ITEM_USAGE_DISENCHANT:
        case ITEM_USAGE_AH:
        case ITEM_USAGE_VENDOR:
            return !botAI->HasCheat(BotCheatMask::item);
        default:
            return false;
    }
}

GameObject* SpellToCraftValue::FindFocus(PlayerbotAI* botAI, uint32 focusId)
{
    constexpr float MAX_WAY = 40.0f;
    Player* bot = botAI->GetBot();
    AiObjectContext* context = botAI->GetAiObjectContext();
    GameObject* nearest = nullptr;
    float minDistance = MAX_WAY;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects"))
    {
        GameObject* object = botAI->GetGameObject(guid);
        GameObjectTemplate const* info = object && object->isSpawned() ? object->GetGOInfo() : nullptr;
        if (!info || info->type != GAMEOBJECT_TYPE_SPELL_FOCUS || info->spellFocus.focusId != focusId)
        {
            continue;
        }

        float const distance = bot->GetDistance(object);
        if (distance < minDistance)
        {
            minDistance = distance;
            nearest = object;
        }
    }

    return nearest;
}

std::unordered_set<uint32> SpellToCraftValue::GetWantedFocuses(PlayerbotAI* botAI)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    bool const isFree = IsFreeCrafter(botAI);
    std::unordered_set<uint32> focuses;
    for (uint32 const spellId : AI_VALUE(std::vector<uint32>, "craft spells"))
    {
        if (uint32 const focusId = sSpellMgr->GetSpellInfo(spellId)->RequiresSpellFocus;
            focusId && !focuses.contains(focusId) && IsPossible(botAI, spellId, isFree, /*checkFocus*/ false))
        {
            focuses.insert(focusId);
        }
    }

    return focuses;
}

bool SpellToCraftValue::IsFreeCrafter(PlayerbotAI* botAI)
{
    return botAI->HasCheat(BotCheatMask::item) && sRandomPlayerbotMgr.IsRandomBot(botAI->GetBot()) &&
           !botAI->HasGameClientMaster() && !botAI->IsInRealGuild();
}

bool SpellToCraftValue::IsForItself(PlayerbotAI* botAI, uint32 itemId)
{
    AiObjectContext* context = botAI->GetAiObjectContext();
    switch (AI_VALUE2(ItemUsage, "item usage", itemId))
    {
        case ITEM_USAGE_EQUIP:
        case ITEM_USAGE_REPLACE:
        case ITEM_USAGE_BAD_EQUIP:
        case ITEM_USAGE_QUEST:
        case ITEM_USAGE_USE:
            return true;
        default:
            return false;
    }
}

bool SpellToCraftValue::IsSimple(SpellInfo const* spellInfo)
{
    if (spellInfo->GetRecoveryTime())
    {
        return false;
    }

    ItemTemplate const* product = sObjectMgr->GetItemTemplate(spellInfo->Effects[EFFECT_0].ItemType);
    return !product || product->Quality <= ITEM_QUALITY_UNCOMMON;
}

bool SpellToCraftValue::HasTools(Player* bot, SpellInfo const* spellInfo)
{
    return std::none_of(spellInfo->Totem.begin(), spellInfo->Totem.end(),
                        [bot](uint32 item) { return item && !bot->HasItemCount(item); }) &&
           std::none_of(spellInfo->TotemCategory.begin(), spellInfo->TotemCategory.end(),
                        [bot](uint32 category) { return category && !bot->HasItemTotemCategory(category); });
}

bool SpellToCraftValue::Cast(PlayerbotAI* botAI, SpellInfo const* spellInfo, Item* itemTarget)
{
    Player* bot = botAI->GetBot();
    if (HasReagentsForValue::CountCasts(bot, spellInfo))
    {
        return botAI->CastSpell(spellInfo->Id, bot, itemTarget);
    }

    if (!IsFreeCrafter(botAI) || !IsSimple(spellInfo))
    {
        return false;
    }

    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    SpellCastTargets targets;
    if (itemTarget)
    {
        targets.SetItemTarget(itemTarget);
    }
    else
    {
        targets.SetUnitTarget(bot);
    }

    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
    return spell->prepare(&targets) == SPELL_CAST_OK;
}

bool SpellToCraftValue::IsPossible(PlayerbotAI* botAI, uint32 spellId, bool canBeFree, bool checkFocus)
{
    Player* bot = botAI->GetBot();
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo || (!(canBeFree && IsSimple(spellInfo)) && !HasReagentsForValue::CountCasts(bot, spellInfo)))
    {
        return false;
    }

    return HasTools(bot, spellInfo) && !bot->GetSpellHistory()->HasCooldown(spellId) &&
           (!checkFocus || !spellInfo->RequiresSpellFocus || FindFocus(botAI, spellInfo->RequiresSpellFocus));
}

uint32 SpellToCraftValue::PickForShow(std::vector<uint32> const& spells)
{
    std::vector<uint32> simple;
    std::vector<uint32> atFocus;
    for (uint32 const spellId : spells)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (IsSimple(spellInfo))
        {
            (spellInfo->RequiresSpellFocus ? atFocus : simple).push_back(spellId);
        }
    }

    // Better at the forge or the fire than somewhere on the road.
    std::vector<uint32> const& picked = atFocus.empty() ? simple : atFocus;
    return picked.empty() ? 0 : Acore::Containers::SelectRandomContainerElement(picked);
}

uint32 SpellToCraftValue::Calculate()
{
    bool const isFree = IsFreeCrafter(botAI);
    std::vector<uint32> spells = AI_VALUE(std::vector<uint32>, "craft spells");
    // Most recipes of a smith need the same anvil: look only once for each kind.
    std::unordered_map<uint32, bool> hasFocus;
    std::erase_if(spells,
                  [this, isFree, &hasFocus](uint32 spellId)
                  {
                      SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
                      if (uint32 const focusId = spellInfo ? spellInfo->RequiresSpellFocus : 0)
                      {
                          auto const [focus, isNew] = hasFocus.try_emplace(focusId, false);
                          if (isNew)
                          {
                              focus->second = FindFocus(botAI, focusId) != nullptr;
                          }

                          if (!focus->second)
                          {
                              return true;
                          }
                      }

                      return !IsPossible(botAI, spellId, isFree, /*checkFocus*/ false);
                  });
    Acore::Containers::RandomShuffle(spells);
    if (!isFree)
    {
        auto const needed = std::find_if(spells.begin(), spells.end(), [this](uint32 spellId)
                                         { return AI_VALUE2(bool, "should craft spell", spellId); });
        return needed == spells.end() ? 0 : *needed;
    }

    // Without materials it can make almost all that it knows, up to 400 things. To ask for each one takes too long, so
    // it asks for a few: first for what it has the materials for.
    constexpr std::size_t MAX_QUESTIONS = 10;
    std::stable_partition(spells.begin(), spells.end(), [this](uint32 spellId)
                          { return HasReagentsForValue::CountCasts(bot, sSpellMgr->GetSpellInfo(spellId)) > 0; });
    for (std::size_t i = 0; i < std::min(spells.size(), MAX_QUESTIONS); ++i)
    {
        if (AI_VALUE2(bool, "should craft spell", spells[i]))
        {
            return spells[i];
        }
    }

    return PickForShow(spells);
}
