/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "DBCStores.h"
#include "PlayerbotSpellRepository.h"
#include "UseItemAction.h"
#include "AcceptQuestAction.h"
#include "ChatHelper.h"
#include "Event.h"
#include "ItemPackets.h"
#include "ItemUsageValue.h"
#include "LootObjectStack.h"
#include "NewRpgHelpers.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotFactory.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "ServerFacade.h"

static constexpr uint32 SPELL_HEARTHSTONE = 8690;
static constexpr uint32 SPELL_SCOURGESTONE = 54403;
static constexpr uint32 SPELL_RECENTLY_BANDAGED = 11196;
static constexpr uint32 SPELL_LEARNING_1 = 483;
static constexpr float MAX_PLAYER_SPELL_RANGE = 40.0f;
static constexpr uint32 SPELL_LEARNING_2 = 55884;

// Bandages with the First Aid skill that they need, the best one first.
static constexpr std::pair<uint32, uint32> BANDAGES[] = {
    {400, 34722}, {350, 34721}, {325, 21991}, {300, 21990}, {225, 14530}, {200, 14529}, {175, 8545},
    {150, 8544},  {125, 6451},  {100, 6450},  {75, 3531},   {50, 3530},   {20, 2581},   {1, 1251}};

bool UseItemAction::Execute(Event event)
{
    std::string name = event.getParam();
    if (name.empty())
    {
        name = itemName;
    }

    // "use go": the nearest object (cmangos).
    if (name == "go")
    {
        return UseGameObject(FindNearestObject());
    }

    std::vector<Item*> items = AI_VALUE2(std::vector<Item*>, "inventory items", name);
    GuidVector gos = chat->parseGameobjects(name);

    // An order comes only once: a bot that walks stops for it.
    if (!event.getParam().empty() && bot->isMoving() && (items.empty() || !items.front()->IsPotion()))
    {
        bot->StopMoving();
    }

    if (event.getOwner())
    {
        // As for "cast": the bot ends its cast first. In cmangos the order gets lost.
        if (bot->IsNonMeleeSpellCast(false, /*skipChanneled*/ true, /*skipAutorepeat*/ true))
        {
            SetDuration(sPlayerbotAIConfig.ReactDelay);
            botAI->OrderAgain("u " + event.getParam(), event.getOwner());
            return true;
        }

        bot->InterruptSpell(CURRENT_CHANNELED_SPELL);
    }

    if (!items.empty())
    {
        Item* item = items.front();
        std::string const link = chat->FormatItem(item->GetTemplate());
        bool const isUsed = gos.empty() ? UseItemAuto(item) : UseItemOnGameObject(item, gos.front());
        if (!isUsed && event.getOwner())
        {
            botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("use_command_item_error",
                                                                              "I can't use %item", {{"%item", link}}));
        }

        return isUsed;
    }

    if (!gos.empty())
    {
        return UseGameObject(gos.front());
    }

    if (UseFreeItem(name))
    {
        return true;
    }

    botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault("use_item_none_available",
                                                                      "No items (or game objects) available", {}));
    return false;
}

// From cmangos (RequiresItemToUse): with the cheat "item" also a potion, elixir, scroll, bandage or bomb that the bot
// does not have. It is bound to the bot, so nobody gets it out of a trade.
bool UseItemAction::UseFreeItem(std::string const& name)
{
    constexpr uint32 KINDS[] = {ITEM_SUBCLASS_POTION, ITEM_SUBCLASS_ELIXIR, ITEM_SUBCLASS_FLASK, ITEM_SUBCLASS_SCROLL,
                                ITEM_SUBCLASS_BANDAGE};
    ItemIds const itemIds = chat->parseItems(name);
    ItemTemplate const* proto = itemIds.empty() ? nullptr : sObjectMgr->GetItemTemplate(*itemIds.begin());
    if (!proto || !botAI->HasCheat(BotCheatMask::item) || proto->StartQuest)
    {
        return false;
    }

    bool const isBomb = proto->Class == ITEM_CLASS_TRADE_GOODS && proto->SubClass == ITEM_SUBCLASS_EXPLOSIVES;
    bool const isSupply =
        proto->Class == ITEM_CLASS_CONSUMABLE && std::ranges::find(KINDS, proto->SubClass) != std::end(KINDS);
    ItemPosCountVec dest;
    if ((!isBomb && !isSupply) || bot->CanUseItem(proto) != EQUIP_ERR_OK ||
        bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, proto->ItemId, 1) != EQUIP_ERR_OK)
    {
        return false;
    }

    Item* item = bot->StoreNewItem(dest, proto->ItemId, true);
    if (!item)
    {
        return false;
    }

    item->SetBinding(true);
    // Not `item` after this: it is gone when the cast was good. It stays when the core refuses the cast.
    bool const isUsed = UseItemAuto(item);
    if (bot->HasItemCount(proto->ItemId) && !bot->IsNonMeleeSpellCast(false, false, true))
    {
        bot->DestroyItemCount(proto->ItemId, 1, true);
    }

    return isUsed;
}

ObjectGuid UseItemAction::FindNearestObject()
{
    auto const isUsable = [](GameObject const* object)
    {
        switch (object->GetGoType())
        {
            case GAMEOBJECT_TYPE_GENERIC:
            case GAMEOBJECT_TYPE_TEXT:
            case GAMEOBJECT_TYPE_TRAP:
            case GAMEOBJECT_TYPE_SPELL_FOCUS:
                return false;
            default:
                return object->isSpawned() && !object->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        }
    };

    GameObject const* nearest = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects no los"))
    {
        if (GameObject const* object = botAI->GetGameObject(guid);
            object && isUsable(object) && (!nearest || bot->GetDistance(object) < bot->GetDistance(nearest)))
        {
            nearest = object;
        }
    }

    return nearest ? nearest->GetGUID() : ObjectGuid::Empty;
}

bool UseItemAction::UseGameObject(ObjectGuid guid)
{
    auto fail = [this](char const* name, char const* defaultText)
    {
        botAI->TellError(PlayerbotTextMgr::instance().GetBotTextOrDefault(name, defaultText, {}));
        return false;
    };

    GameObject* go = botAI->GetGameObject(guid);
    if (!go || !go->isSpawned())
    {
        return fail("gameobject_unavailable_error", "Game object is no longer available");
    }

    if (sPlayerbotAIConfig.DisallowedGameObjects.contains(go->GetEntry()))
    {
        return fail("gameobject_disallowed_error", "Game object is disallowed by configuration");
    }

    if (sPlayerbotAIConfig.LootDistance && bot->GetDistance(go) > sPlayerbotAIConfig.LootDistance)
    {
        return fail("gameobject_outside_loot_distance_error", "Game object is outside the configured loot distance");
    }

    if (go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_NOT_SELECTABLE) ||
        (go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_INTERACT_COND) && !go->ActivateToQuest(bot)))
    {
        return fail("gameobject_not_eligible_error", "Game object is not currently eligible for interaction");
    }

    if (!bot->IsAlive() || bot->IsInFlight() || bot->m_mover != bot || bot->IsNonMeleeSpellCast(false) ||
        bot->GetLootGUID())
    {
        return fail("gameobject_cannot_interact_error",
                    "Cannot interact while dead, flying, remotely controlled, casting, or looting");
    }

    if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST || go->GetGOInfo()->GetLootId())
    {
        LootObject loot(bot, guid);
        if (!loot.IsLootPossible(bot))
        {
            return fail("gameobject_cannot_loot_error",
                        "Cannot loot this object: check quest, skill, tools, key, and object state");
        }

        bool inRange = go->IsAtInteractDistance(bot);
        if (botAI->HasStrategy("stay", BOT_STATE_NON_COMBAT) && bot->GetDistance(go) > CONTACT_DISTANCE)
        {
            return fail("gameobject_stay_out_of_range_error", "Game object is out of reach while staying");
        }

        bool canContinue =
            botAI->HasStrategy("loot", BOT_STATE_NON_COMBAT) || botAI->HasStrategy("gather", BOT_STATE_NON_COMBAT);
        if (!inRange && !canContinue)
        {
            return fail("gameobject_approach_unavailable_error",
                        "Move closer or enable the loot or gather strategy to approach this object");
        }

        LootObject previous = AI_VALUE(LootObject, "loot target");
        LootObjectStack* availableLoot = AI_VALUE(LootObjectStack*, "available loot");
        bool added = availableLoot->Add(guid);
        context->GetValue<LootObject>("loot target")->Set(loot);

        std::string objectName = chat->FormatGameobject(go);
        bool requested = botAI->DoSpecificAction(inRange ? "open loot" : "move to loot", Event(), true);
        if (!requested)
        {
            if (added && availableLoot->CanAttemptLoot(guid))
            {
                availableLoot->Remove(guid);
            }
            if (previous.guid != guid || availableLoot->CanAttemptLoot(previous.guid))
            {
                context->GetValue<LootObject>("loot target")->Set(previous);
            }
            else
            {
                context->GetValue<LootObject>("loot target")->Set(LootObject());
            }
            return fail("gameobject_open_failed_error", "Could not approach or open the game object");
        }

        botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            inRange && requested ? "gameobject_open_requested" : "gameobject_loot_queued",
            inRange && requested ? "Opening requested: %gameobject" : "Queued for looting: %gameobject",
            {{"%gameobject", objectName}}));
        return true;
    }

    if (go->GetGOInfo()->GetLockId() && go->HasFlag(GAMEOBJECT_FLAGS, GO_FLAG_LOCKED))
    {
        return OpenLock(go) ||
               fail("gameobject_nonloot_locked_error", "This non-loot object requires an opening spell or key");
    }

    if (!go->IsWithinDistInMap(bot, go->GetInteractionDistance()))
    {
        return fail("gameobject_interact_out_of_range_error", "Move closer to interact with this game object");
    }

    if (bot->isMoving())
    {
        bot->StopMoving();
    }
    ServerFacade::instance().SetFacingTo(bot, go);

    WorldPacket use(CMSG_GAMEOBJ_USE, 8);
    use << guid;
    bot->GetSession()->HandleGameObjectUseOpcode(use);

    go = botAI->GetGameObject(guid);
    if (go && go->isSpawned() && go->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
    {
        WorldPacket report(CMSG_GAMEOBJ_REPORT_USE, 8);
        report << guid;
        bot->GetSession()->HandleGameobjectReportUse(report);
    }

    botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
        "gameobject_interaction_requested", "Game object interaction requested", {}));
    return true;
}

// From cmangos: a door, with its key or with lockpicking.
bool UseItemAction::OpenLock(GameObject* go)
{
    LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
    if (!lock || !go->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
    {
        return false;
    }

    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_ITEM && lock->Index[i] && bot->HasItemCount(lock->Index[i]))
        {
            go->Use(bot);
            return true;
        }

        uint32 const skill = lock->Type[i] == LOCK_KEY_SKILL ? SkillByLockType(LockType(lock->Index[i])) : SKILL_NONE;
        if (skill == SKILL_NONE || !bot->HasSkill(skill) || bot->GetSkillValue(skill) < lock->Skill[i])
        {
            continue;
        }

        for (uint32 const spellId : PlayerbotSpellRepository::Instance().GetOpeningSpells(lock->Index[i]))
        {
            if (!bot->HasSpell(spellId))
            {
                continue;
            }

            SpellCastTargets targets;
            targets.SetGOTarget(go);
            Spell* spell = new Spell(bot, sSpellMgr->GetSpellInfo(spellId), TRIGGERED_NONE);
            return spell->prepare(&targets) == SPELL_CAST_OK;
        }
    }

    return false;
}

bool UseItemAction::UseItemAuto(Item* item)
{
    return UseItem(item, ObjectGuid::Empty, nullptr);
}

bool UseItemAction::UseItemOnGameObject(Item* item, ObjectGuid go)
{
    return UseItem(item, go, nullptr);
}

// In cmangos the order "eat" holds back all other orders until the end of the meal, and the bot does not even fight
// back. Here it waits as in a meal of its own, and an order to attack or an enemy ends that.
void UseItemAction::WaitForMeal(uint32 mealTime)
{
    if (IsReaction())
    {
        botAI->SetNextCheckDelay(mealTime);
    }
    else
    {
        SetDuration(mealTime);
    }
}

bool UseItemAction::UseItem(Item* item, ObjectGuid goGuid, Item* itemTarget, Unit* unitTarget)
{
    if (bot->CanUseItem(item) != EQUIP_ERR_OK)
    {
        return false;
    }

    // Auto Shot and the shot of a wand count as a cast all the time, unless they are left out.
    if (bot->IsNonMeleeSpellCast(false, false, true))
    {
        return false;
    }

    uint8 bagIndex = item->GetBagSlot();
    uint8 slot = item->GetSlot();
    uint8 cast_count = 1;
    ObjectGuid item_guid = item->GetGUID();
    uint32 glyphIndex = 0;
    uint8 castFlags = 0;
    uint32 targetFlag = TARGET_FLAG_NONE;
    GameObject* goTarget = goGuid ? botAI->GetGameObject(goGuid) : nullptr;
    if (goGuid && (!goTarget || !goTarget->isSpawned()))
    {
        return false;
    }

    uint32 spellId = 0;
    ItemTemplate const* itemProto = item->GetTemplate();
    bool const isGenericLearnItem =
        itemProto->Spells[0].SpellId == SPELL_LEARNING_1 || itemProto->Spells[0].SpellId == SPELL_LEARNING_2;

    if (isGenericLearnItem)
    {
        if (bot->HasSpell(itemProto->Spells[1].SpellId))
        {
            return false;
        }
    }
    else if (itemProto->Spells[0].SpellId)
    {
        // Older/direct layout: Spells[0] itself teaches the spell(s), via one or
        // more SPELL_EFFECT_LEARN_SPELL effects (not necessarily in effect slot 0).
        if (SpellInfo const* learnSpellInfo = sSpellMgr->GetSpellInfo(itemProto->Spells[0].SpellId))
        {
            bool foundLearnEffect = false;
            bool allKnown = true;
            for (auto const& effect : learnSpellInfo->Effects)
            {
                if (effect.Effect != SPELL_EFFECT_LEARN_SPELL || !effect.TriggerSpell)
                {
                    continue;
                }

                foundLearnEffect = true;
                if (!bot->HasSpell(effect.TriggerSpell))
                {
                    allKnown = false;
                    break;
                }
            }

            if (foundLearnEffect && allKnown)
            {
                return false;
            }
        }
    }

    // Only check index 0 for generic-learn items; slot 1 is the taught spell id
    uint8 const spellSlotLimit = isGenericLearnItem ? 1 : MAX_ITEM_PROTO_SPELLS;

    for (uint8 i = 0; i < spellSlotLimit; ++i)
    {
        if (itemProto->Spells[i].SpellId > 0)
        {
            spellId = itemProto->Spells[i].SpellId;
            bool canCast = goTarget ? botAI->CanCastSpell(spellId, goTarget, false, item)
                                    : botAI->CanCastSpell(spellId, bot, false, itemTarget, item);
            if (!canCast)
            {
                return false;
            }
        }
    }

    WorldPacket packet(CMSG_USE_ITEM);
    packet << bagIndex << slot << cast_count << spellId << item_guid << glyphIndex << castFlags;

    bool targetSelected = false;

    std::string itemText = chat->FormatItem(item->GetTemplate());
    std::string targetText;

    if (item->GetTemplate()->Stackable > 1)
    {
        uint32 count = item->GetCount();
        if (count > 1)
        {
            itemText += " (" + std::to_string(count) + " available)";
        }
        else
        {
            itemText += " (the last one!)";
        }
    }

    if (goTarget)
    {
        targetFlag = TARGET_FLAG_GAMEOBJECT;

        packet << targetFlag;
        packet << goGuid.WriteAsPacked();
        targetText = chat->FormatGameobject(goTarget);
        targetSelected = true;
    }

    if (itemTarget)
    {
        if (item->GetTemplate()->Class == ITEM_CLASS_GEM)
        {
            bool fit = SocketItem(itemTarget, item) || SocketItem(itemTarget, item, true);
            if (!fit)
            {
                botAI->TellMaster(
                    PlayerbotTextMgr::instance().GetBotTextOrDefault("socket_does_not_fit", "Socket does not fit", {}));
            }

            return fit;
        }
        else
        {
            targetFlag = TARGET_FLAG_ITEM;
            packet << targetFlag;
            packet << itemTarget->GetGUID().WriteAsPacked();
            targetText = chat->FormatItem(itemTarget->GetTemplate());
            targetSelected = true;
        }
    }

    // The one that the action chose comes before the one that the player looks at.
    if (!targetSelected && item->GetTemplate()->Class != ITEM_CLASS_CONSUMABLE && unitTarget)
    {
        targetFlag = TARGET_FLAG_UNIT;
        packet << targetFlag << unitTarget->GetGUID().WriteAsPacked();
        targetText = unitTarget->GetName();
        targetSelected = true;
    }

    Player* master = GetMaster();
    ItemTemplate const* const usedProto = item->GetTemplate();
    // A bandage and a scroll also work on a friend, when the player gives the order (cmangos).
    bool const isForFriend =
        usedProto->Class == ITEM_CLASS_CONSUMABLE && getName() == "use" &&
        (usedProto->SubClass == ITEM_SUBCLASS_BANDAGE || usedProto->SubClass == ITEM_SUBCLASS_SCROLL);
    if (!targetSelected && (usedProto->Class != ITEM_CLASS_CONSUMABLE || isForFriend) && master &&
        IsRealPlayer(botAI->GetMaster()) && !selfOnly)
    {
        if (ObjectGuid masterSelection = master->GetTarget())
        {
            Unit* unit = botAI->GetUnit(masterSelection);
            if (unit && (!isForFriend || bot->IsFriendlyTo(unit)))
            {
                targetFlag = TARGET_FLAG_UNIT;
                packet << targetFlag << masterSelection.WriteAsPacked();
                targetText = unit->GetName();
                targetSelected = true;
            }
        }
    }

    if (uint32 questId = item->GetTemplate()->StartQuest)
    {
        if (Quest const* qInfo = sObjectMgr->GetQuestTemplate(questId))
        {
            // The master-driven "use <item>" path accepts what the player could; the automatic
            // path filters with QuestAction::CanAcceptQuest before calling UseItem.
            AcceptQuestAction acceptQuestAction(botAI);
            return acceptQuestAction.AcceptQuest(qInfo, item_guid);
        }
    }

    // A potion works while the bot runs.
    if (!item->IsPotion())
    {
        bot->ClearUnitState(UNIT_STATE_CHASE);
        bot->ClearUnitState(UNIT_STATE_FOLLOW);
    }

    if (bot->isMoving() && !item->IsPotion())
    {
        bot->StopMoving();
        botAI->SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
        return false;
    }

    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; i++)
    {
        uint32 spellId = item->GetTemplate()->Spells[i].SpellId;
        if (!spellId)
        {
            continue;
        }

        if (!botAI->CanCastSpell(spellId, bot, false))
        {
            continue;
        }

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (spellInfo->Targets & TARGET_FLAG_ITEM)
        {
            Item* itemForSpell = AI_VALUE2(Item*, "item for spell", spellId);
            if (!itemForSpell)
            {
                continue;
            }

            if (itemForSpell->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT))
            {
                continue;
            }

            if (bot->GetTrader())
            {
                if (selfOnly)
                {
                    return false;
                }

                targetFlag = TARGET_FLAG_TRADE_ITEM;
                packet << targetFlag << (uint8)1 << ObjectGuid((uint64)TRADE_SLOT_NONTRADED).WriteAsPacked();
                targetSelected = true;
                targetText = "traded item";
            }
            else
            {
                targetFlag = TARGET_FLAG_ITEM;
                packet << targetFlag;
                packet << itemForSpell->GetGUID().WriteAsPacked();
                targetSelected = true;
                targetText = chat->FormatItem(itemForSpell->GetTemplate());
            }
            uint32 castTime = spellInfo->CalcCastTime();
            botAI->SetNextCheckDelay(castTime + sPlayerbotAIConfig.ReactDelay);
        }

        break;
    }

    if (!targetSelected)
    {
        targetFlag = TARGET_FLAG_NONE;
        packet << targetFlag;

        // Use the actual target if provided
        if (unitTarget)
        {
            packet << unitTarget->GetGUID();
            targetSelected = true;

            if (unitTarget == bot || !unitTarget->IsInWorld() || unitTarget->IsDuringRemoveFromWorld())
            {
                targetText = "self";
            }
            else if (unitTarget->IsHostileTo(bot))
            {
                targetText = "self";
            }
            else
            {
                targetText = unitTarget->GetName();
            }
        }
        else
        {
            packet << bot->GetPackGUID();
            targetSelected = true;
            targetText = "self";
        }
    }

    ItemTemplate const* proto = item->GetTemplate();
    bool isDrink = proto->Spells[0].SpellCategory == 59;
    bool isFood = proto->Spells[0].SpellCategory == 11;
    if (proto->Class == ITEM_CLASS_CONSUMABLE &&
        (proto->SubClass == ITEM_SUBCLASS_FOOD || proto->SubClass == ITEM_SUBCLASS_CONSUMABLE) && (isFood || isDrink))
    {
        if (bot->IsInCombat())
        {
            return false;
        }

        // bot->SetStandState(UNIT_STAND_STATE_SIT);
        bot->CastStop();
        float hp = bot->GetHealthPct();
        float mp = bot->GetPower(POWER_MANA) * 100.0f / bot->GetMaxPower(POWER_MANA);
        float p = 0.f;
        if (isDrink && isFood)
        {
            p = std::min(hp, mp);
            TellConsumableUse(item, "Feasting", p);
        }
        else if (isDrink)
        {
            p = mp;
            TellConsumableUse(item, "Drinking", p);
        }
        else if (isFood)
        {
            p = std::min(hp, mp);
            TellConsumableUse(item, "Eating", p);
        }

        constexpr float MIN_MEAL = 10.0f * IN_MILLISECONDS;
        float const fullMeal = (bot->InBattleground() ? 20.0f : 27.0f) * IN_MILLISECONDS;
        WaitForMeal(uint32(std::max(MIN_MEAL, fullMeal * (100 - p) / 100.0f)));

        bot->GetSession()->HandleUseItemOpcode(packet);

        return true;
    }

    if (!spellId)
    {
        return false;
    }

    // botAI->SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
    std::string useText =
        targetSelected
            ? PlayerbotTextMgr::instance().GetBotTextOrDefault("use_item_on_target", "Using %item on %target",
                                                               {{"%item", itemText}, {"%target", targetText}})
            : PlayerbotTextMgr::instance().GetBotTextOrDefault("use_item", "Using %item", {{"%item", itemText}});
    botAI->TellMasterNoFacing(useText);
    bot->GetSession()->HandleUseItemOpcode(packet);
    return true;
}

void UseItemAction::TellConsumableUse(Item* item, std::string const action, float percent)
{
    if (!sPlayerbotAIConfig.AnnounceConsumableUse)
    {
        return;
    }

    std::ostringstream out;
    out << action << " " << chat->FormatItem(item->GetTemplate());

    if (item->GetTemplate()->Stackable > 1)
    {
        out << "/x" << item->GetCount();
    }

    out << " (" << round(percent) << "%)";
    botAI->TellMasterNoFacing(out.str());
}

bool UseItemAction::SocketItem(Item* item, Item* gem, bool replace)
{
    WorldPacket packet(CMSG_SOCKET_GEMS);
    packet << item->GetGUID();

    // A buckle's gem goes into the first colourless template socket - see WorldSession::HandleSocketOpcode.
    uint8 firstPrismatic = 0;
    while (firstPrismatic < MAX_GEM_SOCKETS && item->GetTemplate()->Socket[firstPrismatic].Color)
    {
        ++firstPrismatic;
    }

    bool const hasPrismaticSocket = item->GetEnchantmentId(PRISMATIC_ENCHANTMENT_SLOT) != 0;

    bool fits = false;
    for (uint32 enchant_slot = SOCK_ENCHANTMENT_SLOT; enchant_slot < SOCK_ENCHANTMENT_SLOT + MAX_GEM_SOCKETS;
         ++enchant_slot)
    {
        uint32 socketIndex = enchant_slot - SOCK_ENCHANTMENT_SLOT;
        uint8 socketColor = item->GetTemplate()->Socket[socketIndex].Color;
        GemPropertiesEntry const* gemProperty = sGemPropertiesStore.LookupEntry(gem->GetTemplate()->GemProperties);

        // A socket added by a buckle carries no colour of its own and takes any gem except a meta one.
        bool const isPrismatic = !socketColor && hasPrismaticSocket && socketIndex == firstPrismatic;
        bool const gemFitsSocket = gemProperty && (isPrismatic ? gemProperty->color != SOCKET_COLOR_META
                                                               : (gemProperty->color & socketColor) != 0);
        if (gemFitsSocket)
        {
            if (fits)
            {
                packet << ObjectGuid::Empty;
                continue;
            }

            uint32 enchant_id = item->GetEnchantmentId(EnchantmentSlot(enchant_slot));
            if (!enchant_id)
            {
                packet << gem->GetGUID();
                fits = true;
                continue;
            }

            SpellItemEnchantmentEntry const* enchantEntry = sSpellItemEnchantmentStore.LookupEntry(enchant_id);
            if (!enchantEntry || !enchantEntry->GemID)
            {
                packet << gem->GetGUID();
                fits = true;
                continue;
            }

            if (replace && enchantEntry->GemID != gem->GetTemplate()->ItemId)
            {
                packet << gem->GetGUID();
                fits = true;
                continue;
            }
        }

        packet << ObjectGuid::Empty;
    }

    if (fits)
    {
        botAI->TellMaster(PlayerbotTextMgr::instance().GetBotTextOrDefault(
            "socketing_item_with_gem", "Socketing %item with %gem",
            {{"%item", chat->FormatItem(item->GetTemplate())}, {"%gem", chat->FormatItem(gem->GetTemplate())}}));

        WorldPackets::Item::SocketGems nicePacket(std::move(packet));
        nicePacket.Read();
        bot->GetSession()->HandleSocketOpcode(nicePacket);
    }

    return fits;
}

bool UseItemAction::isPossible()
{
    return getName() == "use" || AI_VALUE2(uint32, "item count", itemName) > 0;
}

bool UseSpellItemAction::isUseful()
{
    return AI_VALUE2(bool, "spell cast useful", getName());
}

bool UsePotionAction::Execute(Event event)
{
    // Only with the cheat "item", see isPossible.
    if (AI_VALUE2(std::vector<Item*>, "inventory items", itemName).empty())
    {
        std::vector<Item*> const before = botAI->GetInventoryItems();
        PlayerbotFactory(bot, bot->GetLevel()).InitPotions();
        // As in UseFreeItem: nobody can trade and sell what is free.
        for (Item* item : botAI->GetInventoryItems())
        {
            if (std::ranges::find(before, item) == before.end())
            {
                item->SetBinding(true);
            }
        }

        if (AI_VALUE2(std::vector<Item*>, "inventory items", itemName).empty())
        {
            return false;
        }
    }

    return UseItemAction::Execute(event);
}

// A bot can drink one potion in a fight. The core keeps the last one until the fight ends.
bool UsePotionAction::isUseful()
{
    return AI_VALUE2(bool, "combat", "self target") && !bot->GetLastPotionId();
}

bool UsePotionAction::isPossible()
{
    // With the cheat "item" the bot gets one when it has none.
    return UseItemAction::isPossible() ? FindReadyItem(botAI, itemName) != nullptr
                                       : botAI->HasCheat(BotCheatMask::item);
}

Item* UseItemAction::FindReadyItem(PlayerbotAI* botAI, std::string const& name)
{
    std::vector<Item*> const items =
        botAI->GetAiObjectContext()->GetValue<std::vector<Item*>>("inventory items", name)->Get();
    // `ss [spell]` also counts for the items that cast it (cmangos).
    std::set<uint32> const& skipped =
        botAI->GetAiObjectContext()->GetValue<std::set<uint32>&>("skip spells list")->Get();
    auto const isReady = [history = botAI->GetBot()->GetSpellHistory(), &skipped](Item const* item)
    {
        auto const& spells = item->GetTemplate()->Spells;
        if (std::any_of(std::begin(spells), std::end(spells),
                        [&skipped](_Spell const& spell) { return skipped.contains(uint32(spell.SpellId)); }))
        {
            return false;
        }

        return std::none_of(std::begin(spells), std::end(spells),
                            [&](_Spell const& spell)
                            {
                                return spell.SpellId > 0 && spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_USE &&
                                       history->HasCooldown(uint32(spell.SpellId), item->GetEntry());
                            });
    };
    auto const itr = std::find_if(items.begin(), items.end(), isReady);
    return itr != items.end() ? *itr : nullptr;
}

bool UseManaPotion::isUseful()
{
    if (!UsePotionAction::isUseful())
    {
        return false;
    }

    // Nobody heals a bot that is alone, so it keeps its potion for its health until it has almost no mana left.
    return bot->GetGroup() || AI_VALUE2(uint8, "mana", "self target") < sPlayerbotAIConfig.LowMana;
}

Item* UseBandageAction::FindUsableBandage() const
{
    for (auto const& [skill, itemId] : BANDAGES)
    {
        if (bot->GetSkillValue(SKILL_FIRST_AID) >= skill)
        {
            if (Item* bandage = bot->GetItemByEntry(itemId))
            {
                return bandage;
            }
        }
    }

    return nullptr;
}

bool UseBandageAction::Execute(Event /*event*/)
{
    Item* bandage = FindUsableBandage();
    if (!bandage)
    {
        // Only with the cheat "item", see isPossible.
        auto const best = std::find_if(std::begin(BANDAGES), std::end(BANDAGES), [this](auto const& entry)
                                       { return bot->GetSkillValue(SKILL_FIRST_AID) >= entry.first; });
        if (best == std::end(BANDAGES) || !bot->StoreNewItemInBestSlots(best->second, 5))
        {
            return false;
        }

        bandage = FindUsableBandage();
        if (bandage)
        {
            bandage->SetBinding(true);  // As in UseFreeItem
        }
    }

    if (!bandage || bot->IsOnParabolicSpline())
    {
        return false;
    }

    if (bot->isMoving())
    {
        bot->GetMotionMaster()->Clear();
        bot->StopMoving();
    }

    return UseItem(bandage, ObjectGuid::Empty, nullptr, bot);
}

// Every hit ends it. A healer has better ways, and the tank of a dungeon holds the enemies (cmangos).
bool UseBandageAction::isUseful()
{
    if (AI_VALUE(uint8, "my attacker count") || bot->HasAuraType(SPELL_AURA_PERIODIC_DAMAGE) ||
        bot->HasAura(SPELL_RECENTLY_BANDAGED))
    {
        return false;
    }

    if (PlayerbotAI::IsHeal(bot) && bot->GetPowerPct(POWER_MANA) > 10.0f)
    {
        return false;
    }

    // Nobody sits down in sight of an enemy player, unless he is stunned, feared or polymorphed.
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest enemy players"))
    {
        Unit* enemy = botAI->GetUnit(guid);
        if (enemy && enemy->IsAlive() && !enemy->HasUnitState(UNIT_STATE_CONTROLLED) &&
            bot->IsWithinDistInMap(enemy, MAX_PLAYER_SPELL_RANGE) && bot->IsWithinLOSInMap(enemy))
        {
            return false;
        }
    }

    return !PlayerbotAI::IsTank(bot) || !bot->GetMap()->IsDungeon();
}

bool UseBandageAction::isPossible()
{
    return bot->GetSkillValue(SKILL_FIRST_AID) && (botAI->HasCheat(BotCheatMask::item) || FindUsableBandage());
}

bool UseHearthStone::Execute(Event event)
{
    if (bot->isMoving())
    {
        MotionMaster& mm = *bot->GetMotionMaster();
        bot->StopMoving();
        mm.Clear();
    }

    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    botAI->RemoveShapeshift();

    // The start quests of a death knight give the Scourgestone.
    std::string const item = bot->HasItemCount(ITEM_HEARTHSTONE) ? "hearthstone" : "scourgestone";
    bool used = UseItemAction::Execute(Event(event.GetSource(), item));
    if (used)
    {
        RESET_AI_VALUE(bool, "combat::self target");
        RESET_AI_VALUE(WorldPosition, "current position");
        botAI->SetNextCheckDelay(10 * IN_MILLISECONDS);
    }

    return used;
}

bool UseHearthStone::isUseful()
{
    uint32 itemId = ITEM_HEARTHSTONE;
    uint32 spellId = SPELL_HEARTHSTONE;
    if (!bot->HasItemCount(ITEM_HEARTHSTONE))
    {
        if (!bot->HasItemCount(ITEM_SCOURGESTONE))
        {
            return false;
        }

        itemId = ITEM_SCOURGESTONE;
        spellId = SPELL_SCOURGESTONE;
    }

    // The spell does not work in combat.
    if (bot->InBattleground() || bot->IsInCombat() || bot->GetSpellHistory()->HasCooldown(spellId, itemId))
    {
        return false;
    }

    // The leader of a group of bots uses it only when the whole group can.
    Group* group = bot->GetGroup();
    if (group && !botAI->HasGameClientMaster() && group->IsLeader(bot->GetGUID()))
    {
        for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
        {
            // As in cmangos, only the members on this map: another map has its own thread.
            Player* member = ref->GetSource();
            if (member && member->FindMap() == bot->FindMap() &&
                member->GetSpellHistory()->HasCooldown(spellId, itemId))
            {
                return false;
            }
        }
    }

    // Not out of a dungeon while the master is in it or dead.
    Player* master = botAI->GetMaster();
    if (master && master != bot && !WorldPosition(bot).isOverworld() &&
        (bot->GetMapId() == master->GetMapId() || !master->IsAlive()))
    {
        return false;
    }

    // Not high in the air: the cast takes the mount away.
    return !botAI->IsAirborne();
}

bool UseHearthStone::isPossible()
{
    return bot->HasItemCount(ITEM_HEARTHSTONE) || bot->HasItemCount(ITEM_SCOURGESTONE);
}

bool UseRandomRecipe::Execute(Event /*event*/)
{
    std::vector<Item*> recipes = AI_VALUE2(std::vector<Item*>, "inventory items", "recipe");
    std::vector<Item*> const mounts = AI_VALUE2(std::vector<Item*>, "inventory items", "mount");
    recipes.insert(recipes.end(), mounts.begin(), mounts.end());
    Acore::Containers::RandomShuffle(recipes);
    for (Item* recipe : recipes)
    {
        // cmangos: not one that it knows already.
        uint32 const spellId = ItemUsageValue::GetRecipeSpell(recipe->GetTemplate());
        if (!spellId || bot->HasSpell(spellId) || bot->CanUseItem(recipe) != EQUIP_ERR_OK || !UseItemAuto(recipe))
        {
            continue;
        }

        botAI->SetNextCheckDelay(3 * IN_MILLISECONDS);
        return true;
    }

    return false;
}

bool UseRandomRecipe::isUseful()
{
    // As in cmangos: the bot of a player only with "nc +maintenance".
    return !bot->IsInCombat() && !bot->InBattleground() &&
           (!IsRealPlayer(botAI->GetMaster()) || botAI->HasStrategy("maintenance", BOT_STATE_NON_COMBAT));
}

bool UseRandomRecipe::isPossible()
{
    return AI_VALUE2(uint32, "item count", "recipe") || AI_VALUE2(uint32, "item count", "mount");
}

bool UseStartQuestItem::Execute(Event /*event*/)
{
    for (Item* questItem : AI_VALUE2(std::vector<Item*>, "inventory items", "start quest"))
    {
        if (!IsWanted(questItem))
        {
            continue;
        }

        // UseItem can fail before the start-quest accept (e.g. a transient cast state), so keep
        // looking at the other eligible items instead of stopping at the first one.
        if (UseItem(questItem, ObjectGuid::Empty, nullptr, nullptr))
        {
            botAI->SetNextCheckDelay(sPlayerbotAIConfig.GlobalCoolDown);
            return true;
        }
    }

    return false;
}

bool UseStartQuestItem::isUseful()
{
    return !bot->IsInCombat() && !IsRealPlayer(botAI->GetMaster()) && !bot->InBattleground() &&
           !bot->HasUnitState(UNIT_STATE_IN_FLIGHT);
}

bool UseStartQuestItem::isPossible()
{
    for (Item* questItem : AI_VALUE2(std::vector<Item*>, "inventory items", "start quest"))
    {
        if (IsWanted(questItem))
        {
            return true;
        }
    }

    return false;
}

bool UseStartQuestItem::IsWanted(Item const* questItem)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questItem->GetTemplate()->StartQuest);
    return QuestAction::CanAcceptQuest(bot, quest) && !botAI->IsQuestBlocked(quest->GetQuestId()) &&
           NewRpgHelpers::IsQuestWorthDoing(bot, quest) && NewRpgHelpers::IsQuestCapableDoing(bot, quest);
}

namespace
{
constexpr time_t FREE_STONE_COOLDOWN = 2 * MINUTE;

/// The best healthstone for this level.
uint32 GetFreeHealthstone(uint32 level)
{
    constexpr std::pair<uint32, uint32> STONES[] = {{68, 36892}, {60, 22103}, {48, 9421}, {36, 5510},
                                                    {24, 5509},  {12, 5511},  {1, 5512}};
    for (auto const& [minLevel, itemId] : STONES)
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
            level >= minLevel && proto && proto->RequiredLevel <= level)
        {
            return itemId;
        }
    }

    return 0;
}
}  // namespace

// From cmangos: with the cheat "item" also without one, every two minutes.
bool UseHealthstoneAction::isPossible()
{
    if (FindReadyItem(botAI, itemName))
    {
        return true;
    }

    return botAI->HasCheat(BotCheatMask::item) && AI_VALUE2(uint32, "item count", itemName) == 0 &&
           AI_VALUE2(uint8, "health", "self target") < sPlayerbotAIConfig.CriticalHealth &&
           std::time(nullptr) >= nextFreeStone;
}

bool UseHealthstoneAction::Execute(Event event)
{
    if (FindReadyItem(botAI, itemName))
    {
        return UseItemAction::Execute(event);
    }

    uint32 const itemId = GetFreeHealthstone(bot->GetLevel());
    ItemPosCountVec dest;
    if (!itemId || bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, 1) != EQUIP_ERR_OK)
    {
        return false;
    }

    nextFreeStone = std::time(nullptr) + FREE_STONE_COOLDOWN;
    Item* stone = bot->StoreNewItem(dest, itemId, true);
    return stone && UseItemAuto(stone);
}

bool BattleStandardAction::isUseful()
{
    constexpr uint8 MIN_LEVEL = 60;
    constexpr float RANGE = 45.0f;
    constexpr uint32 STANDARDS[] = {/*Alliance*/ 14465, /*Horde*/ 14466};
    return bot->GetLevel() >= MIN_LEVEL && bot->IsInCombat() && std::time(nullptr) >= nextTime &&
           botAI->HasCheat(BotCheatMask::item) &&
           !bot->FindNearestCreature(STANDARDS[bot->GetTeamId() == TEAM_ALLIANCE ? 0 : 1], RANGE);
}

bool BattleStandardAction::Execute(Event /*event*/)
{
    constexpr uint32 SPELL_ALLIANCE_STANDARD = 23034;
    constexpr uint32 SPELL_HORDE_STANDARD = 23035;
    constexpr time_t COOLDOWN = 10 * MINUTE;
    nextTime = std::time(nullptr) + COOLDOWN;
    return botAI->CastSpell(bot->GetTeamId() == TEAM_ALLIANCE ? SPELL_ALLIANCE_STANDARD : SPELL_HORDE_STANDARD, bot);
}
