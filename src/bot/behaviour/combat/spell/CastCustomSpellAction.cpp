/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "CastCustomSpellAction.h"
#include "BotEventCounter.h"
#include "CharacterCache.h"
#include "ChatHelper.h"
#include "CraftValue.h"
#include "Event.h"
#include "GameTime.h"
#include "Group.h"
#include "ItemSourceMgr.h"
#include "ItemUsageValue.h"
#include "Playerbots.h"
#include "PlayerMovementMgr.h"
#include "StatsWeightCalculator.h"
#include "ServerFacade.h"
#include <algorithm>

/// The last `sep` in the text that is not inside of a link.
size_t FindLastSeparator(std::string const text, std::string const sep)
{
    size_t pos = text.rfind(sep);
    if (pos == std::string::npos)
    {
        return pos;
    }

    size_t lastLinkBegin = text.rfind("|H");
    size_t lastLinkEnd = text.find("|h|r", lastLinkBegin + 1);
    if (pos >= lastLinkBegin && pos <= lastLinkEnd)
    {
        pos = text.find_last_of(sep, lastLinkBegin);
    }

    return pos;
}

/// Takes the spaces at the beginning away.
static inline void ltrim(std::string& s)
{
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](unsigned char ch) { return !std::isspace(ch); }));
}

bool CastCustomSpellAction::Execute(Event event)
{
    // What the player asks for is not for show (CraftRandomItemAction).
    botAI->rpgInfo.itemForShow = 0;

    // only allow proper vehicle seats
    if (botAI->IsInVehicle() && !botAI->IsInVehicle(false, false, true))
    {
        return false;
    }

    Player* master = GetMaster();
    Unit* target = nullptr;
    std::string text = event.getParam();
    if (text.empty())
    {
        text = qualifier;
    }

    // The spells for its demons and mounts have a name with "summon" too.
    if (std::string const summon = "summon"; bot->IsClass(CLASS_WARLOCK) && text.starts_with(summon) &&
                                             (text.size() == summon.size() || text[summon.size()] == ' ') &&
                                             !AI_VALUE2(uint32, "spell id", text))
    {
        return SummonMember(Acore::String::Trim(text.substr(summon.size())));
    }

    GuidVector gos = chat->parseGameobjects(text);
    if (!gos.empty())
    {
        for (auto go : gos)
        {
            if (!target)
            {
                target = botAI->GetUnit(go);
            }

            if (!botAI->GetUnit(go) || !botAI->GetUnit(go)->IsInWorld())
            {
                continue;
            }

            chat->eraseAllSubStr(text, chat->FormatWorldobject(botAI->GetUnit(go)));
        }

        ltrim(text);
    }

    uint32 spell = 0;
    bool isTargetNamed = false;
    if (!target)
    {
        size_t onPos = FindLastSeparator(text, " on ");
        if (onPos != std::string::npos)
        {
            std::string targetName = text.substr(onPos + 4);
            ltrim(targetName);
            if (!targetName.empty())
            {
                // check if spell still exists after we remove " on PlayerName" part
                std::string truncatedText = text.substr(0, onPos);
                ltrim(truncatedText);
                spell = AI_VALUE2(uint32, "spell id", truncatedText);
                // "greater heal 3 on Bob": the number is no part of the name.
                if (!spell)
                {
                    spell = AI_VALUE2(uint32, "spell id",
                                      truncatedText.substr(0, truncatedText.find_last_not_of("0123456789 ") + 1));
                }

                if (spell)
                {
                    if (Player* targetPlayer = ObjectAccessor::FindPlayerByName(targetName))
                    {
                        // No spell reaches another map, and the thread of that map changes the player meanwhile.
                        if (!botAI->IsSafe(targetPlayer))
                        {
                            botAI->TellError("Cannot cast " + truncatedText + " on " + targetPlayer->GetName());
                            return false;
                        }

                        target = targetPlayer;
                        isTargetNamed = true;
                        text = truncatedText;
                    }
                }
            }
        }
    }

    if (!target)
    {
        if (master && master->GetTarget())
        {
            target = botAI->GetUnit(master->GetTarget());
        }
    }

    if (!target)
    {
        target = bot;
    }

    if (!master)  // Use self as master for permissions.
    {
        master = bot;
    }

    Item* itemTarget = nullptr;

    size_t pos = FindLastSeparator(text, " ");
    uint32 castCount = 1;
    if (pos != std::string::npos)
    {
        std::string const param = text.substr(pos + 1);
        std::vector<Item*> items = InventoryAction::parseItems(param, ITERATE_ITEMS_IN_BAGS);
        if (!items.empty())
        {
            itemTarget = *items.begin();
        }
        else
        {
            castCount = std::max(1, atoi(param.c_str()));
            if (atoi(param.c_str()) > 0)
            {
                text = text.substr(0, pos);
            }
        }
    }

    if (!spell)
    {
        spell = AI_VALUE2(uint32, "spell id", text);
    }

    std::ostringstream msg;
    if (!spell)
    {
        msg << "Unknown spell " << text;
        botAI->TellError(msg.str());
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spell);
    if (!spellInfo)
    {
        msg << "Unknown spell " << text;
        botAI->TellError(msg.str());
        return false;
    }

    // Not in cmangos: there an order gets lost that comes during a cast or the global cooldown, also the second one of
    // "cast fireball 3". The bot ends its cast first, and starts no other one meanwhile.
    if (event.getOwner() && (bot->IsNonMeleeSpellCast(false, /*skipChanneled*/ true, /*skipAutorepeat*/ true) ||
                             bot->GetSpellHistory()->HasGlobalCooldown(spellInfo)))
    {
        // The player can choose another target meanwhile.
        std::string order = event.GetSource() + " " + event.getParam();
        if (gos.empty() && !isTargetNamed && target->IsPlayer())
        {
            order += " on " + target->GetName();
        }

        SetDuration(sPlayerbotAIConfig.ReactDelay);
        botAI->OrderAgain(order, event.getOwner());
        return true;
    }

    // It does not wait for the end of a channel, such as fishing.
    if (event.getOwner())
    {
        bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
    }

    if (target != bot && !bot->HasInArc(CAST_ANGLE_IN_FRONT, target))
    {
        ServerFacade::instance().SetFacingTo(bot, target);
        botAI->SetNextCheckDelay(sPlayerbotAIConfig.ReactDelay);

        // With the number of casts.
        botAI->OrderAgain("cast " + event.getParam(), master);
        return true;
    }

    // From cmangos: it ends its walk, its ride and its form for the spell.
    if (botAI->IsAirborne())
    {
        botAI->LandMount();
        botAI->TellError("I am in the air, and land first");
        return false;
    }

    if (bot->isMoving() && spellInfo->CalcCastTime(bot))
    {
        bot->StopMoving();
    }

    if (bot->IsMounted() && !spellInfo->HasAttribute(SPELL_ATTR0_ALLOW_WHILE_MOUNTED))
    {
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }

    // It ends its meal too.
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    botAI->LeaveFormFor(spellInfo);

    std::ostringstream spellName;
    spellName << ChatHelper::FormatSpell(spellInfo) << " on ";

    bool const hasItemTarget =
        itemTarget && (spellInfo->Targets & TARGET_FLAG_ITEM || spellInfo->Targets & TARGET_FLAG_GAMEOBJECT_ITEM);

    if (bot->GetTrader())
    {
        spellName << "trade item";
    }
    else if (hasItemTarget)
    {
        spellName << chat->FormatItem(itemTarget->GetTemplate());
    }
    else if (target != bot)
    {
        spellName << target->GetName();
    }
    else
    {
        spellName << "self";
    }

    if (!bot->GetTrader() && !botAI->CanCastSpell(spell, target, true, itemTarget))
    {
        msg << "Cannot cast " << spellName.str();
        botAI->TellError(msg.str());
        return false;
    }

    bool result = spell ? botAI->CastSpell(spell, target, itemTarget) : botAI->CastSpell(text, target, itemTarget);
    if (result)
    {
        msg << "Casting " << spellName.str();

        if (castCount > 1)
        {
            std::ostringstream cmd;
            cmd << (isTargetNamed ? "cast" : castString(target)) << " " << text << " " << (castCount - 1);
            if (isTargetNamed)
            {
                cmd << " on " << target->GetName();
            }

            botAI->OrderAgain(cmd.str(), master);
            msg << "|cffffff00(x" << (castCount - 1) << " left)|r";
        }

        botAI->TellMasterNoFacing(msg.str());
    }
    else
    {
        msg << "Cast " << spellName.str() << " is failed";
        botAI->TellError(msg.str());
    }

    return result;
}

// From cmangos: any warlock can do it, without the portal, the spell and a soul shard. Three members must be there.
bool CastCustomSpellAction::SummonMember(std::string name)
{
    constexpr uint32 MEMBERS_NEEDED = 3;
    auto const refuse = [this](std::string const& text)
    {
        botAI->TellError(text);
        return false;
    };

    Player const* master = GetMaster();
    ObjectGuid guid = master ? master->GetTarget() : ObjectGuid();
    if (!name.empty())
    {
        guid = normalizePlayerName(name) ? sCharacterCache->GetCharacterGuidByName(name) : ObjectGuid();
    }

    Group const* group = bot->GetGroup();
    if (!guid || guid == bot->GetGUID() || !group || !group->IsMember(guid))
    {
        return refuse("I can only summon a member of my group. Say: cast summon <name>");
    }

    // cmangos also summons in a battleground. There it would be unfair to the other side.
    if (bot->IsInCombat() || bot->InBattleground())
    {
        return refuse("I cannot summon here and now");
    }

    uint32 members = 0;
    for (GroupReference const* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        if (Player* member = ref->GetSource();
            botAI->IsSafe(member) && bot->IsWithinDistInMap(member, sPlayerbotAIConfig.ReactDistance))
        {
            ++members;
        }
    }

    if (members < MEMBERS_NEEDED)
    {
        return refuse("I need two others of our group here for the ritual");
    }

    // The member can be on another map.
    botAI->RunInWorldThread(
        [guid](Player* bot)
        {
            PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
            Player* target = ObjectAccessor::FindPlayer(guid);
            if (!target)
            {
                botAI->TellError("I cannot find them");
                return;
            }

            // Who is dead or in a fight cannot answer, and a bot does not ask again. A player can still do it later.
            if (PlayerbotAI* targetAI = GET_PLAYERBOT_AI(target); targetAI && !IsSelfBot(target) &&
                                                                  !target->InBattleground() &&
                                                                  (!target->IsAlive() || target->IsInCombat()))
            {
                targetAI->TeleportTo(bot->GetWorldLocation(), false);
                botAI->TellMaster("I summon " + target->GetName());
                return;
            }

            if (target->GetMovementMgr().GetSummonExpireTimer() > GameTime::GetGameTime().count())
            {
                botAI->TellError(target->GetName() + " already has a summon to answer");
                return;
            }

            // As Spell::EffectSummonPlayer.
            target->GetMovementMgr().SetSummonPoint(bot);
            WorldPacket data(SMSG_SUMMON_REQUEST, 8 + 4 + 4);
            data << bot->GetGUID() << uint32(bot->GetZoneId()) << uint32(MAX_PLAYER_SUMMON_DELAY * IN_MILLISECONDS);
            target->SendDirectMessage(&data);
            botAI->TellMaster("I summon " + target->GetName());
        });
    return true;
}

bool CastCustomNcSpellAction::isUseful()
{
    return !bot->IsInCombat();
}

std::string const CastCustomNcSpellAction::castString(WorldObject* target)
{
    return "castnc " + chat->FormatWorldobject(target);
}

bool DisEnchantRandomItemAction::Execute(Event /*event*/)
{
    if (bot->IsMounted() || bot->isMoving())
    {
        return false;
    }

    std::vector<Item*> items =
        AI_VALUE2(std::vector<Item*>, "inventory items", "usage " + std::to_string(ITEM_USAGE_DISENCHANT));
    std::reverse(items.begin(), items.end());

    for (auto& item : items)
    {
        // Don't touch rare+ items if with real player/guild
        if ((botAI->HasGameClientMaster() || botAI->IsInRealGuild()) &&
            item->GetTemplate()->Quality > ITEM_QUALITY_UNCOMMON)
        {
            continue;
        }

        if (CastCustomSpellAction::Execute(
                Event("disenchant random item", "13262 " + chat->FormatQItem(item->GetEntry()))))
        {
            return true;
        }
    }

    return false;
}

bool DisEnchantRandomItemAction::isUseful()
{
    return botAI->HasSkill(SKILL_ENCHANTING) && !bot->IsInCombat() &&
           AI_VALUE2(uint32, "item count", "usage " + std::to_string(ITEM_USAGE_DISENCHANT)) > 0;
}

bool EnchantRandomItemAction::isUseful()
{
    // The others know a few enchantments that are only for their own gear.
    constexpr SkillType SKILLS[] = {SKILL_ENCHANTING, SKILL_ENGINEERING, SKILL_INSCRIPTION, SKILL_LEATHERWORKING,
                                    SKILL_TAILORING};
    return !bot->IsInCombat() &&
           std::ranges::any_of(SKILLS, [this](SkillType skill) { return botAI->HasSkill(skill); });
}

std::pair<SpellInfo const*, Item*> EnchantRandomItemAction::FindBest(PlayerbotAI* botAI, Player* owner)
{
    Player* bot = botAI->GetBot();
    bool const isFree = SpellToCraftValue::IsFreeCrafter(botAI);
    ItemOrders const& orders = botAI->GetAiObjectContext()->GetValue<ItemOrders&>("item orders")->Get();
    // "keep [item]" also means: leave it as it is.
    auto const isKept = [&orders, bot, owner](Item const* item)
    {
        auto const order = orders.find(item->GetEntry());
        return owner == bot && order != orders.end() && order->second == ItemOrder::Keep;
    };
    StatsWeightCalculator calculator(owner);
    SpellInfo const* bestSpell = nullptr;
    Item* bestItem = nullptr;
    float bestGain = 0.0f;
    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo || spellInfo->Effects[EFFECT_0].Effect != SPELL_EFFECT_ENCHANT_ITEM ||
            !spellInfo->ReagentCount[EFFECT_0] || !bot->HasSpell(spellId) ||
            !SpellToCraftValue::HasTools(bot, spellInfo) ||
            (!isFree && !HasReagentsForValue::CountCasts(bot, spellInfo)))
        {
            continue;
        }

        // Such as the rings of an enchanter: it does nothing for somebody else.
        if (owner != bot && spellInfo->HasAttribute(SPELL_ATTR2_ENCHANT_OWN_ITEM_ONLY))
        {
            continue;
        }

        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            // A rune is better for a death knight than any enchantment.
            if (owner->IsClass(CLASS_DEATH_KNIGHT) &&
                (slot == EQUIPMENT_SLOT_MAINHAND || slot == EQUIPMENT_SLOT_OFFHAND))
            {
                continue;
            }

            Item* item = owner->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!item || isKept(item) || !item->IsFitToSpellRequirements(spellInfo) ||
                item->GetTemplate()->ItemLevel < spellInfo->BaseLevel)
            {
                continue;
            }

            auto const getScore = [&calculator, item](uint32 enchantId)
            {
                ItemTemplate const* proto = item->GetTemplate();
                return enchantId ? calculator.CalculateEnchant(enchantId, proto->Delay, proto->IsRangedWeapon()) : 0.0f;
            };
            float const gain = getScore(spellInfo->Effects[EFFECT_0].MiscValue) -
                               getScore(item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT));
            if (gain > bestGain)
            {
                bestGain = gain;
                bestSpell = spellInfo;
                bestItem = item;
            }
        }
    }

    return {bestSpell, bestItem};
}

// From cmangos: something in its bags that it does not need, only for a point.
std::pair<SpellInfo const*, Item*> EnchantRandomItemAction::FindForSkill()
{
    bool const isFree = SpellToCraftValue::IsFreeCrafter(botAI);
    std::vector<Item*> items = botAI->GetInventoryItems();
    std::erase_if(
        items,
        [this](Item const* item)
        {
            if (item->GetTemplate()->Class != ITEM_CLASS_WEAPON && item->GetTemplate()->Class != ITEM_CLASS_ARMOR)
            {
                return true;
            }

            ItemUsage const usage = AI_VALUE2(ItemUsage, "item usage", item->GetEntry());
            return usage != ITEM_USAGE_AH && usage != ITEM_USAGE_BROKEN_AH && usage != ITEM_USAGE_VENDOR &&
                   usage != ITEM_USAGE_DISENCHANT && usage != ITEM_USAGE_NONE;
        });
    if (items.empty())
    {
        return {};
    }

    std::vector<std::pair<SpellInfo const*, Item*>> found;
    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo || spellInfo->Effects[EFFECT_0].Effect != SPELL_EFFECT_ENCHANT_ITEM ||
            !spellInfo->ReagentCount[EFFECT_0] || !bot->HasSpell(spellId) ||
            !ItemUsageValue::SpellGivesSkillUp(spellId, bot) || !SpellToCraftValue::HasTools(bot, spellInfo) ||
            (!isFree && !HasReagentsForValue::CountCasts(bot, spellInfo)))
        {
            continue;
        }

        for (Item* item : items)
        {
            if (item->IsFitToSpellRequirements(spellInfo) && item->GetTemplate()->ItemLevel >= spellInfo->BaseLevel)
            {
                found.push_back({spellInfo, item});
            }
        }
    }

    return found.empty() ? std::pair<SpellInfo const*, Item*>()
                         : Acore::Containers::SelectRandomContainerElement(found);
}

bool EnchantRandomItemAction::Execute(Event /*event*/)
{
    if (bot->IsMounted() || bot->isMoving() || bot->GetTradeData())
    {
        return false;
    }

    auto best = FindBest(botAI, bot);
    // The things of a player are not for practice.
    if (!best.first && sRandomPlayerbotMgr.IsRandomBot(bot) && !botAI->HasGameClientMaster())
    {
        best = FindForSkill();
    }

    auto const [bestSpell, bestItem] = best;
    if (!bestSpell)
    {
        return false;
    }

    LOG_DEBUG("playerbots", "[Craft] {} (level {}) puts {} ({}) on {}", bot->GetName(), bot->GetLevel(),
              bestSpell->SpellName[0], bestSpell->Id, bestItem->GetTemplate()->Name1);
    if (!SpellToCraftValue::Cast(botAI, bestSpell, bestItem))
    {
        return false;
    }

    sBotEventCounter.Add(bot, BotEvent::ITEM_ENCHANTED);
    return true;
}
