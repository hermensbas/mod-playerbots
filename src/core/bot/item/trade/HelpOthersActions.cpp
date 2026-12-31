/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "HelpOthersActions.h"
#include "BotEventCounter.h"
#include "CastCustomSpellAction.h"
#include "ChatHelper.h"
#include "CraftValue.h"
#include "Event.h"
#include "GuildOrderActions.h"
#include "ItemUsageValue.h"
#include "ObjectAccessor.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"

namespace
{
/// What a bot sells or takes apart.
bool IsUseless(PlayerbotAI* botAI, Item const* item)
{
    std::string itemKey = std::to_string(item->GetEntry());
    if (int32 const randomProperty = item->GetItemRandomPropertyId())
    {
        itemKey += "," + std::to_string(randomProperty);
    }

    ItemUsage const usage = botAI->GetAiObjectContext()->GetValue<ItemUsage>("item usage", itemKey)->Get();
    return usage == ITEM_USAGE_NONE || usage == ITEM_USAGE_VENDOR || usage == ITEM_USAGE_AH ||
           usage == ITEM_USAGE_BROKEN_AH || usage == ITEM_USAGE_DISENCHANT;
}
}  // namespace

bool HelpOthersAction::WantsToHelp(Player* player)
{
    if (player->GetGuildId() && player->GetGuildId() == bot->GetGuildId())
    {
        return true;
    }

    if (bot->GetGroup() && bot->GetGroup() == player->GetGroup() && !urand(0, 5))
    {
        return true;
    }

    return !urand(0, 20);
}

void HelpOthersAction::SayTo(Player* player, std::string const& textName, std::string const& text,
                             std::string const& item)
{
    bot->SetFacingToObject(player);
    if (sPlayerbotAIConfig.RandomBotTalk)
    {
        bot->Say(PlayerbotTextMgr::instance().GetBotTextOrDefault(textName, text,
                                                                  {{"%item", item}, {"%player", player->GetName()}}),
                 bot->GetTeamId() == TEAM_ALLIANCE ? LANG_COMMON : LANG_ORCISH);
    }
}

bool HelpOthersAction::isUseful()
{
    return !bot->isMoving() && !bot->GetTradeData() && !bot->IsNonMeleeSpellCast(false) &&
           !AI_VALUE(GuidVector, "bots to help").empty();
}

bool HelpOthersAction::Execute(Event /*event*/)
{
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "bots to help"))
    {
        Player* player = ObjectAccessor::GetPlayer(*bot, guid);
        if (player && GET_PLAYERBOT_AI(player) && !player->GetTradeData() &&
            bot->IsWithinDistInMap(player, INTERACTION_DISTANCE) && WantsToHelp(player) && Help(player))
        {
            return true;
        }
    }

    return false;
}

bool GiveUsefulItemAction::Help(Player* player)
{
    for (Item* item : botAI->GetInventoryItems())
    {
        if (!item->CanBeTraded() || !IsUseless(botAI, item) || IsUseless(GET_PLAYERBOT_AI(player), item))
        {
            continue;
        }

        std::string const link = ChatHelper::FormatItem(item->GetTemplate(), item->GetCount());
        if (!GuildShareItemAction::Give(bot, player, item, item->GetCount()))
        {
            continue;
        }

        SayTo(player, "give_useful_item", "You can use this %item better than me, %player.", link);
        return true;
    }

    return false;
}

bool EnchantForOthersAction::isUseful()
{
    return botAI->HasSkill(SKILL_ENCHANTING) && HelpOthersAction::isUseful();
}

// The core only casts on the item of somebody else in a trade window, and nobody sees the window of two bots.
bool EnchantForOthersAction::Help(Player* player)
{
    auto const [spellInfo, item] = EnchantRandomItemAction::FindBest(botAI, player);
    if (!spellInfo)
    {
        return false;
    }

    if (HasReagentsForValue::CountCasts(bot, spellInfo))
    {
        for (uint8 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (spellInfo->Reagent[i] > 0 && spellInfo->ReagentCount[i])
            {
                bot->DestroyItemCount(spellInfo->Reagent[i], spellInfo->ReagentCount[i], true);
            }
        }
    }
    else if (!SpellToCraftValue::IsFreeCrafter(botAI) || !SpellToCraftValue::IsSimple(spellInfo))
    {
        return false;
    }

    // As Spell::EffectEnchantItemPerm.
    bot->UpdateCraftSkill(spellInfo->Id);
    player->ApplyEnchantment(item, PERM_ENCHANTMENT_SLOT, false);
    item->SetEnchantment(PERM_ENCHANTMENT_SLOT, spellInfo->Effects[EFFECT_0].MiscValue, 0, 0, bot->GetGUID());
    player->ApplyEnchantment(item, PERM_ENCHANTMENT_SLOT, true);
    player->RemoveTradeableItem(item);
    item->SetNotRefundable(player);
    item->ClearSoulboundTradeable(player);

    LOG_DEBUG("playerbots", "[Craft] {} (level {}) puts {} ({}) on {} of {}", bot->GetName(), bot->GetLevel(),
              spellInfo->SpellName[0], spellInfo->Id, item->GetTemplate()->Name1, player->GetName());
    sBotEventCounter.Add(bot, BotEvent::ITEM_ENCHANTED);
    SayTo(player, "enchant_for_others", "Let me enchant this %item for you, %player.",
          ChatHelper::FormatItem(item->GetTemplate()));
    bot->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
    return true;
}
