/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "AddLootAction.h"

#include <algorithm>

#include "CellImpl.h"
#include "Event.h"
#include "GameObject.h"
#include "GatherNodeMgr.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "LootObjectStack.h"
#include "NewRpgHelpers.h"
#include "PlayerbotAIConfig.h"
#include "Playerbots.h"
#include "ServerFacade.h"

/// From cmangos: in a group a bot stays closer to the others, and most of all in the group of a player.
static float ChooseByGroup(PlayerbotAI* botAI, Player* bot, float alone, float member, float memberOfPlayer)
{
    Group const* group = bot->GetGroup();
    if (!group || group->IsLeader(bot->GetGUID()))
    {
        return alone;
    }

    return botAI->HasGameClientMaster() ? memberOfPlayer : member;
}

bool AddLootAction::Execute(Event event)
{
    ObjectGuid guid = event.getObject();
    if (!guid)
    {
        return false;
    }

    GameObject* go = botAI->GetGameObject(guid);
    if (!go || go->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER ||
        sPlayerbotAIConfig.DisallowedGameObjects.contains(go->GetEntry()))
    {
        return false;
    }

    LootObject loot(bot, guid);
    if (loot.IsEmpty() || !loot.IsLootPossible(bot))
    {
        return false;
    }

    return AI_VALUE(LootObjectStack*, "available loot")->Add(guid);
}

bool AddAllLootAction::Execute(Event /*event*/)
{
    bool added = false;

    GuidVector gos = context->GetValue<GuidVector>("nearest game objects")->Get();
    for (GuidVector::iterator i = gos.begin(); i != gos.end(); i++)
    {
        added |= AddLoot(*i);
    }

    GuidVector corpses = context->GetValue<GuidVector>("nearest corpses")->Get();
    for (GuidVector::iterator i = corpses.begin(); i != corpses.end(); i++)
    {
        added |= AddLoot(*i);
    }

    return added;
}

bool AddLootAction::isUseful()
{
    return true;
}

bool AddAllLootAction::isUseful()
{
    return true;
}

float AddAllLootAction::GetMaxDistance()
{
    constexpr float NOT_SET = 0.1f;
    float const range = AI_VALUE2(float, "range", "loot");
    if (range >= NOT_SET)
    {
        return range;
    }

    return ChooseByGroup(botAI, bot, sPlayerbotAIConfig.LootDistance, sPlayerbotAIConfig.GroupMemberLootDistance,
                         sPlayerbotAIConfig.GroupMemberLootDistanceWithActiveMaster);
}

bool AddAllLootAction::IsNear(ObjectGuid guid)
{
    WorldObject* object = botAI->GetWorldObject(guid);
    if (!object)
    {
        return false;
    }

    // A bot on its own trip or at its own place takes what is near itself.
    Player* master = GetMaster();
    bool const isFollowing =
        master && botAI->IsSafe(master) && !NewRpgHelpers::HasOrder(botAI) && botAI->HasFollowStrategy();
    return ServerFacade::instance().IsDistanceLessOrEqualThan(
        ServerFacade::instance().GetDistance2d(isFollowing ? master : bot, object), GetMaxDistance());
}

// Herbs and ore between enemies. Not for a quest.
bool AddAllLootAction::IsGuardedNode(ObjectGuid guid)
{
    GameObject* node = guid.IsGameObject() ? botAI->GetGameObject(guid) : nullptr;
    uint32 skillId = 0;
    uint32 reqSkillValue = 0;
    return node && GatherNodeMgr::GetGatherSkill(node->GetGOInfo(), skillId, reqSkillValue) &&
           botAI->HasSkill(SkillType(skillId)) && !node->ActivateToQuest(bot) && GatherNodeMgr::IsGuarded(botAI, node);
}

bool AddAllLootAction::IsNextToEnemies(ObjectGuid guid)
{
    // cmangos: 30 yards. Here only as far as the enemy notices the bot.
    constexpr float MAX_RANGE = 30.0f;
    constexpr float MARGIN = 5.0f;
    bool const isMember = bot->GetGroup() && !bot->InBattleground() && botAI->GetGroupLeader() != bot;
    WorldObject const* loot = isMember ? botAI->GetWorldObject(guid) : nullptr;
    if (!loot)
    {
        return false;
    }

    for (ObjectGuid const enemyGuid : AI_VALUE(GuidVector, "possible targets no los"))
    {
        Unit* enemy = botAI->GetUnit(enemyGuid);
        if (enemy && enemy->IsAlive() && enemy->IsCreature() && enemy->IsHostileTo(bot) &&
            enemy->GetExactDist(loot) < std::min(MAX_RANGE, enemy->ToCreature()->GetAggroRange(bot) + MARGIN))
        {
            return true;
        }
    }

    return false;
}

bool AddAllLootAction::AddLoot(ObjectGuid guid)
{
    if (guid.IsGameObject() && sPlayerbotAIConfig.DisallowedGameObjects.contains(guid.GetEntry()))
    {
        return false;
    }

    if (!IsNear(guid) || IsGuardedNode(guid) || !LootObjectStack::IsInRange(botAI, guid) || IsNextToEnemies(guid))
    {
        return false;
    }

    return AI_VALUE(LootObjectStack*, "available loot")->Add(guid);
}

float AddGatheringLootAction::GetMaxDistance()
{
    return ChooseByGroup(botAI, bot, sPlayerbotAIConfig.GatheringDistance,
                         sPlayerbotAIConfig.GroupMemberGatheringDistance,
                         sPlayerbotAIConfig.GroupMemberGatheringDistanceWithActiveMaster);
}

bool AddGatheringLootAction::isUseful()
{
    // Not for a bot that cannot open anything of it.
    constexpr SkillType SKILLS[] = {SKILL_HERBALISM, SKILL_MINING, SKILL_SKINNING, SKILL_ENGINEERING,
                                    SKILL_LOCKPICKING};
    return std::ranges::any_of(SKILLS, [this](SkillType skill) { return botAI->HasSkill(skill); });
}

bool AddGatheringLootAction::AddLoot(ObjectGuid guid)
{
    LootObject loot(bot, guid);
    if (loot.IsEmpty() || !loot.IsLootPossible(bot) || loot.skillId == SKILL_NONE)
    {
        return false;
    }

    // As in cmangos: first the loot, then the skin of the same corpse.
    if (guid.IsCreatureOrVehicle())
    {
        AI_VALUE(LootObjectStack*, "available loot")->Reopen(guid);
    }

    return AddAllLootAction::AddLoot(guid);
}
