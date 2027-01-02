/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "GrindTargetValue.h"
#include "LootStore.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "Playerbots.h"
#include "PositionValue.h"
#include "ReputationMgr.h"
#include "ServerFacade.h"
#include "SharedDefines.h"

/// Free-move leash — functional port of cmangos CanFreeMoveValue::CanFreeTarget.
/// A bot may only SELECT a grind/attack target within its free-move range of
/// its anchor: its master when following (so it stays with the group, unless
/// the master sent it to a quest or a place), else
/// itself with a wander radius (WanderMaxDistance), or the place that it guards
/// (SightDistance). This stops a bot striking
/// out past nearer hostiles toward a distant mob or a far camp. Range 0 (or in
/// a battleground) disables the leash.
static bool CanFreeTarget(PlayerbotAI* botAI, Player* bot, Unit* unit)
{
    if (!unit || bot->InBattleground())
    {
        return true;
    }

    // Around the place that it guards.
    if (botAI->HasStrategy("guard", BOT_STATE_NON_COMBAT))
    {
        PositionInfo const place = botAI->GetAiObjectContext()->GetValue<PositionMap&>("position")->Get()["guard"];
        float const range = botAI->GetRange("guard");
        if (place.isSet() && place.mapId == bot->GetMapId())
        {
            return range <= 0.0f || unit->GetExactDist(place.x, place.y, place.z) < range;
        }
    }

    Unit* anchor = bot;
    float range = botAI->GetRange("wandermax");

    if (Player* master = botAI->GetMaster())
    {
        if (master != bot && master->IsInWorld() && botAI->IsSafe(master) && botAI->HasFollowStrategy() &&
            !NewRpgHelpers::HasOrder(botAI))
        {
            anchor = master;
            range += botAI->GetRange("follow");
        }
    }

    if (range <= 0.0f)
    {
        return true;
    }

    return anchor->GetDistance(unit) < range;
}

Unit* GrindTargetValue::Calculate()
{
    uint32 memberCount = 1;
    Group* group = bot->GetGroup();
    if (group)
    {
        memberCount = group->GetMembersCount();
    }

    Unit* target = nullptr;
    uint32 assistCount = 0;
    while (!target && assistCount < memberCount)
    {
        target = FindTargetForGrinding(assistCount++);
    }

    return target;
}

Unit* GrindTargetValue::FindTargetForGrinding(uint32 assistCount)
{
    Group* group = bot->GetGroup();
    Player* master = GetMaster();

    if (master && (master == bot || !botAI->IsSafe(master) || !GET_PLAYERBOT_AI(master)))
    {
        master = nullptr;
    }

    // Engage the CLOSEST attacker first, not an arbitrary one. The
    // "attackers" list is hash-ordered (unordered_set), so returning the
    // first alive entry picks a random mob — the bot then walks toward it,
    // possibly the farthest, straight past nearer hostiles into the middle
    // of the pack. Picking the nearest makes it fight outside-in and work
    // inward as each falls.
    GuidVector attackers = context->GetValue<GuidVector>("attackers")->Get();
    Unit* closestAttacker = nullptr;
    float closestDist = 0.0f;
    for (ObjectGuid const guid : attackers)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit || !unit->IsAlive())
        {
            continue;
        }

        // Don't get dragged past the leash chasing a far attacker.
        if (!CanFreeTarget(botAI, bot, unit))
        {
            continue;
        }

        float const dist = bot->GetDistance(unit);
        if (!closestAttacker || dist < closestDist)
        {
            closestDist = dist;
            closestAttacker = unit;
        }
    }
    if (closestAttacker)
    {
        return closestAttacker;
    }

    GuidVector targets = *context->GetValue<GuidVector>("possible targets");
    if (targets.empty())
    {
        return nullptr;
    }

    float distance = 0;
    Unit* result = nullptr;
    std::unordered_map<uint32, bool> needForQuestMap;

    NewRpgStatus const status = botAI->rpgInfo.GetStatus();
    bool const doingQuest = status == RPG_DO_QUEST;
    // A bot that somebody leads is idle too, but it does not run off to each creature around.
    bool const inactiveGrindStatus =
        (status != RPG_DO_GRIND_NEAR && status != RPG_IDLE) ||
        (status != RPG_DO_GRIND_NEAR && NewRpgHelpers::IsLed(botAI) && botAI->HasStrategy("rpg", BOT_STATE_NON_COMBAT));

    for (ObjectGuid const guid : targets)
    {
        Unit* unit = botAI->GetUnit(guid);
        if (!unit)
        {
            continue;
        }

        if (!unit->IsInWorld() || unit->IsDuringRemoveFromWorld())
        {
            continue;
        }

        // The bot could not reach it (InvalidTargetTrigger).
        if (botAI->rpgInfo.IsQuestTargetUsed(guid) || IsTrainingTarget(unit))
        {
            continue;
        }

        if (unit->ToCreature() && !unit->ToCreature()->GetCreatureTemplate()->lootid &&
            bot->GetReactionTo(unit) >= REP_NEUTRAL)
        {
            continue;
        }

        if (!bot->IsHostileTo(unit) && unit->GetNpcFlags() != UNIT_NPC_FLAG_NONE)
        {
            continue;
        }

        if (needForQuestMap.find(unit->GetEntry()) == needForQuestMap.end())
        {
            needForQuestMap[unit->GetEntry()] = needForQuest(unit);
        }
        // The pet of a hunter keeps the entry of its creature.
        bool const questMob = !unit->IsControlledByPlayer() && needForQuestMap[unit->GetEntry()];

        // As in cmangos, a creature that a quest needs is a target without experience too.
        if (!questMob && !bot->isHonorOrXPTarget(unit))
        {
            continue;
        }

        // As in cmangos. A creature on a slope attacks too, so the bot must see it as a target.
        if (std::fabs(bot->GetPositionZ() - unit->GetPositionZ()) > sPlayerbotAIConfig.SpellDistance)
        {
            continue;
        }

        if (!bot->InBattleground() && GetTargetingPlayerCount(unit) > assistCount)
        {
            continue;
        }

        // Bots in bot-groups no have a more limited range to look for grind target
        if (!bot->InBattleground() && master && botAI->HasFollowStrategy() &&
            ServerFacade::instance().GetDistance2d(master, unit) > sPlayerbotAIConfig.ProximityDistance)
        {
            if (botAI->HasStrategy("debug grind", BotState::BOT_STATE_NON_COMBAT))
            {
                botAI->TellMaster(chat->FormatWorldobject(unit) + " ignored (far from master).");
            }
            continue;
        }

        if (!bot->InBattleground() && (int)unit->GetLevel() - (int)bot->GetLevel() > 4 && !unit->GetGUID().IsPlayer())
        {
            continue;
        }

        if (Creature* creature = unit->ToCreature())
        {
            if (CreatureTemplate const* CreatureTemplate = creature->GetCreatureTemplate())
            {
                if (CreatureTemplate->rank > CREATURE_ELITE_NORMAL && !AI_VALUE(bool, "can fight elite"))
                {
                    continue;
                }
            }
        }

        if (!bot->IsWithinLOSInMap(unit))
        {
            continue;
        }

        // Free-move leash: don't select a mob outside the wander radius of
        // our anchor — striking out to a distant one paths us past nearer
        // hostiles into a camp (cmangos CanFreeTarget parity).
        if (!CanFreeTarget(botAI, bot, unit))
        {
            continue;
        }

        float aggroRange = 30.0f;
        if (unit->ToCreature())
        {
            aggroRange = std::min(30.0f, unit->ToCreature()->GetAggroRange(bot) + 10.0f);
        }
        bool outOfAggro = unit->ToCreature() && bot->GetDistance(unit) > aggroRange;

        if (inactiveGrindStatus)
        {
            if (!questMob)
            {
                // While working a quest, skip mobs the quest does not
                // need almost always — at ANY distance, not just beyond
                // aggro range. Otherwise each kill relocates the bot
                // into the next camp mob's radius and the chain never
                // ends. The rare pass-through keeps a camp clearable
                // when the bot is boxed in.
                if (doingQuest)
                {
                    // Not a creature that attacks the bot anyway: a bot that walks on collects them. In cmangos this
                    // rule does not apply on the way to a quest at all, only at the place of the quest.
                    if (!IsAboutToAttack(bot, unit) && urand(0, 99) < 99)
                    {
                        continue;
                    }
                }
                else if (outOfAggro)
                {
                    continue;
                }
            }
        }

        if (group)
        {
            Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
            for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
            {
                Player* member = ObjectAccessor::FindPlayer(itr->guid);
                if (!botAI->IsSafe(member) || !member->IsAlive())
                {
                    continue;
                }

                float d = member->GetDistance(unit);
                if (!result || d < distance)
                {
                    distance = d;
                    result = unit;
                }
            }
        }
        else
        {
            float newdistance = bot->GetDistance(unit);
            // Prefer quest mobs: a non-quest mob has to be more than 20y
            // closer to win the pick. Always while questing, and mostly
            // while grinding (as in cmangos).
            if (!questMob && (doingQuest || urand(0, 99) < 75))
            {
                newdistance += 20.0f;
            }
            else if (questMob)
            {
                newdistance *= 0.5f;
            }

            if (!result || (newdistance < distance))
            {
                distance = newdistance;
                result = unit;
            }
        }
    }

    return result;
}

// Also those of the Argent Tournament, which are for a rider with a lance.
bool GrindTargetValue::IsTrainingTarget(Unit const* unit)
{
    std::string const& name = unit->GetName();
    for (char const* part : {"Dummy", "Charge Target", "Melee Target", "Ranged Target"})
    {
        if (name.find(part) != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

bool GrindTargetValue::IsAboutToAttack(Player* bot, Unit* unit)
{
    Creature* creature = unit ? unit->ToCreature() : nullptr;
    if (!creature || !creature->IsHostileTo(bot) || creature->IsNeutralToAll() || creature->IsTotem())
    {
        return false;
    }

    // cmangos does not start a fight with a creature that is three levels higher.
    if (int32(creature->GetLevel()) >= int32(bot->GetLevel()) + 3)
    {
        return false;
    }

    // CanStartAttack is forced: otherwise it is true only when the creature is near enough to attack already.
    return bot->isInFrontInMap(creature, creature->GetAggroRange(bot) * 1.5f, static_cast<float>(M_PI) / 2.0f) &&
           creature->CanStartAttack(bot, true);
}

bool GrindTargetValue::needForQuest(Unit* target)
{
    if (target->IsCreature() && NewRpgHelpers::IsCorpseNeeded(bot, target->GetEntry()))
    {
        return true;
    }

    if (auto const* order = std::get_if<NewRpgInfo::DoGuildOrder>(&botAI->rpgInfo.data))
    {
        if (target->IsCreature() && order->prey.contains(target->GetEntry()))
        {
            return true;
        }
    }

    if (auto const* gather = std::get_if<NewRpgInfo::DoGather>(&botAI->rpgInfo.data))
    {
        if (target->IsCreature() && gather->isThere && gather->prey.contains(target->GetEntry()))
        {
            return true;
        }
    }

    QuestStatusMap& questMap = bot->getQuestStatusMap();
    for (auto& quest : questMap)
    {
        Quest const* questTemplate = sObjectMgr->GetQuestTemplate(quest.first);
        if (!questTemplate)
        {
            continue;
        }

        uint32 questId = questTemplate->GetQuestId();
        if (!questId)
        {
            continue;
        }

        QuestStatus status = bot->GetQuestStatus(questId);

        if (status == QUEST_STATUS_INCOMPLETE)
        {
            QuestStatusData const* questStatus = &bot->getQuestStatusMap()[questId];

            if (questTemplate->GetQuestLevel() > bot->GetLevel() + 5)
            {
                continue;
            }

            for (int j = 0; j < QUEST_OBJECTIVES_COUNT; j++)
            {
                int32 entry = questTemplate->RequiredNpcOrGo[j];

                if (entry && entry > 0)
                {
                    int required = questTemplate->RequiredNpcOrGoCount[j];
                    int available = questStatus->CreatureOrGOCount[j];

                    if (required && available < required && NewRpgHelpers::CountsAs(target->GetEntry(), uint32(entry)))
                    {
                        return true;
                    }
                }
            }
        }
    }

    if (CreatureTemplate const* data = sObjectMgr->GetCreatureTemplate(target->GetEntry()))
    {
        if (uint32 lootId = data->lootid)
        {
            if (LootTemplates_Creature.HaveQuestLootForPlayer(lootId, bot))
            {
                return true;
            }
        }
    }

    return false;
}

uint32 GrindTargetValue::GetTargetingPlayerCount(Unit* unit)
{
    Group* group = bot->GetGroup();
    if (!group)
    {
        return 0;
    }

    uint32 count = 0;
    Group::MemberSlotList const& groupSlot = group->GetMemberSlots();
    for (Group::member_citerator itr = groupSlot.begin(); itr != groupSlot.end(); itr++)
    {
        Player* member = ObjectAccessor::FindPlayer(itr->guid);
        if (!botAI->IsSafe(member) || !member->IsAlive() || member == bot)
        {
            continue;
        }

        PlayerbotAI* memberAI = GET_PLAYERBOT_AI(member);
        if ((memberAI && *memberAI->GetAiObjectContext()->GetValue<Unit*>("current target") == unit) ||
            (!memberAI && member->GetTarget() == unit->GetGUID()))
        {
            ++count;
        }
    }

    return count;
}
