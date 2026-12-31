/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DKRuneforge.h"

#include <algorithm>
#include <vector>

#include "CraftValue.h"
#include "Event.h"
#include "Playerbots.h"
#include "SpellInfo.h"
#include "SpellMgr.h"

namespace
{
constexpr uint32 SPELL_FOCUS_RUNEFORGE = 1552;

constexpr uint32 RUNE_FALLEN_CRUSADER = 53344;
constexpr uint32 RUNE_RAZORICE = 53343;
constexpr uint32 RUNE_CINDERGLACIER = 53341;
constexpr uint32 RUNE_LICHBANE = 53331;
constexpr uint32 RUNE_STONESKIN_GARGOYLE = 62158;  // two hands
constexpr uint32 RUNE_NERUBIAN_CARAPACE = 70164;   // one hand
constexpr uint32 RUNE_SWORDSHATTERING = 53323;     // two hands
constexpr uint32 RUNE_SWORDBREAKING = 54446;       // one hand

// "Runeforging: Preparation For Battle" needs a new rune, also when the best one is there already.
constexpr uint32 QUEST_RUNEFORGING = 12842;

bool HasRune(Item const* weapon)
{
    constexpr uint32 RUNES[] = {RUNE_FALLEN_CRUSADER,   RUNE_RAZORICE,           RUNE_CINDERGLACIER,
                                RUNE_LICHBANE,          RUNE_STONESKIN_GARGOYLE, RUNE_NERUBIAN_CARAPACE,
                                RUNE_SWORDSHATTERING,   RUNE_SWORDBREAKING};
    uint32 const enchantment = weapon->GetEnchantmentId(PERM_ENCHANTMENT_SLOT);
    return enchantment && std::ranges::find(RUNES, enchantment, &Runeforge::GetEnchantment) != std::end(RUNES);
}
}  // namespace

uint32 Runeforge::FindBestRune(Player* bot, Item const* weapon)
{
    // From cmangos: some bots like to fight players. Always the same ones.
    constexpr uint32 ONE_OF = 5;
    std::vector<uint32> runes;
    if (sRandomPlayerbotMgr.IsRandomBot(bot) && bot->GetGUID().GetCounter() % ONE_OF == 0)
        runes = {RUNE_SWORDSHATTERING, RUNE_SWORDBREAKING};
    else if (PlayerbotAI::IsTank(bot))
        runes = {RUNE_STONESKIN_GARGOYLE, RUNE_NERUBIAN_CARAPACE};

    bool const isForQuest = bot->GetQuestStatus(QUEST_RUNEFORGING) == QUEST_STATUS_INCOMPLETE;
    runes.insert(runes.end(), {RUNE_FALLEN_CRUSADER, RUNE_RAZORICE, RUNE_CINDERGLACIER, RUNE_LICHBANE});
    auto const rune = std::find_if(runes.begin(), runes.end(),
                                   [bot, weapon, isForQuest](uint32 spellId)
                                   {
                                       SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
                                       return spellInfo && bot->HasSpell(spellId) &&
                                              weapon->IsFitToSpellRequirements(spellInfo) &&
                                              (!isForQuest || weapon->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) !=
                                                                  GetEnchantment(spellId));
                                   });
    return rune != runes.end() ? *rune : 0;
}

uint32 Runeforge::GetEnchantment(uint32 spellId)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    return spellInfo ? spellInfo->Effects[EFFECT_0].MiscValue : 0;
}

Item* Runeforge::FindWeaponToForge(Player* bot)
{
    for (uint8 slot : {EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND})
    {
        Item* weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        uint32 const spellId = weapon ? FindBestRune(bot, weapon) : 0;
        if (spellId && weapon->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) != GetEnchantment(spellId))
            return weapon;
    }

    return nullptr;
}

bool CanRuneforgeTrigger::IsActive()
{
    Item const* weapon = bot->IsInCombat() ? nullptr : Runeforge::FindWeaponToForge(bot);
    if (!weapon)
        return false;

    // The player may have ordered another rune than the best one.
    if (botAI->HasGameClientMaster() && HasRune(weapon) &&
        bot->GetQuestStatus(QUEST_RUNEFORGING) != QUEST_STATUS_INCOMPLETE)
        return false;

    return SpellToCraftValue::FindFocus(botAI, SPELL_FOCUS_RUNEFORGE);
}

bool RuneforgeAction::Execute(Event event)
{
    uint32 const wanted = event.getParam().empty() ? 0 : chat->parseSpell(event.getParam());
    Item* weapon = wanted ? bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND)
                          : Runeforge::FindWeaponToForge(bot);
    GameObject* forge = SpellToCraftValue::FindFocus(botAI, SPELL_FOCUS_RUNEFORGE);
    if (!weapon || !forge)
    {
        if (event.IsOrder())
            botAI->TellError(forge ? "My weapon needs no rune" : "I see no runeforge here");

        return false;
    }

    if (!bot->IsWithinDistInMap(forge, INTERACTION_DISTANCE))
    {
        constexpr uint32 TIME_BETWEEN_LOOKS = 500;
        bool const isOnItsWay = MoveNear(forge, INTERACTION_DISTANCE - 1.0f) || bot->isMoving();
        // An order holds until the bot is there.
        if (isOnItsWay && event.IsOrder())
        {
            SetDuration(TIME_BETWEEN_LOOKS);
            botAI->OrderAgain(event.GetSource() + " " + event.getParam(), event.getOwner());
        }

        return isOnItsWay;
    }

    if (bot->IsMounted())
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    if (bot->isMoving())
    {
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }

    uint32 const spellId = wanted ? wanted : Runeforge::FindBestRune(bot, weapon);
    bool const isCast = bot->HasSpell(spellId) && botAI->CastSpell(spellId, bot, weapon);
    LOG_DEBUG("playerbots", "[Runeforge] {} (level {}) puts {} on its weapon: {}", bot->GetName(), bot->GetLevel(),
              spellId, isCast);
    return isCast;
}
