/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "LockpickAction.h"
#include "CellImpl.h"
#include "DBCStores.h"
#include "Event.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "LockpickTargetValue.h"
#include "LootObjectStack.h"
#include "NearestGameObjects.h"
#include "Playerbots.h"
#include "ServerFacade.h"
#include <algorithm>
#include <list>
#include <optional>
#include <vector>

namespace
{
constexpr uint32 SPELL_PICK_LOCK = 1804;
constexpr float SEARCH_RANGE = 30.0f;
// Farther away the bot gives up, for example after a summon.
constexpr float GIVE_UP_RANGE = 35.0f;
constexpr uint32 MAX_TIME = 60 * IN_MILLISECONDS;

/// The skill that a closed door or chest needs. Nothing when a rogue cannot open it that way.
std::optional<uint32> GetNeededSkill(GameObject const* object, Player* bot)
{
    // As in LootAction: not an object of a script, and not one that belongs to an enemy.
    if (!object->isSpawned() || object->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE) || object->IsHostileTo(bot) ||
        (object->HasGameObjectFlag(GO_FLAG_INTERACT_COND) && !object->ActivateToQuest(bot)))
    {
        return std::nullopt;
    }

    bool const isClosedDoor = object->GetGoType() == GAMEOBJECT_TYPE_DOOR && object->GetGoState() == GO_STATE_READY;
    bool const isClosedChest = object->GetGoType() == GAMEOBJECT_TYPE_CHEST && object->getLootState() == GO_READY;
    LockEntry const* lock =
        isClosedDoor || isClosedChest ? sLockStore.LookupEntry(object->GetGOInfo()->GetLockId()) : nullptr;
    if (!lock)
    {
        return std::nullopt;
    }

    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_SKILL && lock->Index[i] == LOCKTYPE_PICKLOCK)
        {
            return lock->Skill[i];
        }
    }

    return std::nullopt;
}

/// A chest for a quest is for the players of the group (LootObject::Refresh).
bool IsForQuestOfPlayer(GameObject const* object, Player* bot, std::vector<Player*> const& players)
{
    return !players.empty() &&
           (object->ActivateToQuest(bot) ||
            std::ranges::any_of(players, [object](Player* player) { return object->ActivateToQuest(player); }));
}
}  // namespace

bool LockpickAction::Execute(Event event)
{
    // The others are silent, so that the whole group does not answer.
    if (!bot->HasSpell(SPELL_PICK_LOCK) || !bot->IsAlive() || bot->IsInCombat())
    {
        return false;
    }

    SET_AI_VALUE(LockpickTarget, "lockpick target", LockpickTarget());

    // The player stands at the lock that they want open.
    Player* requester = event.getOwner() ? event.getOwner() : GetMaster();
    WorldObject const* center = botAI->IsSafe(requester) ? requester : bot;

    std::list<GameObject*> objects;
    AnyGameObjectInObjectRangeCheck check(bot, SEARCH_RANGE);
    Acore::GameObjectListSearcher<AnyGameObjectInObjectRangeCheck> searcher(bot, objects, check);
    Cell::VisitObjects(bot, searcher, SEARCH_RANGE);

    std::vector<Player*> const players = LootObject::GetQuestLootReceivers(bot);
    std::erase_if(objects,
                  [this, &players](GameObject const* object)
                  {
                      return sPlayerbotAIConfig.DisallowedGameObjects.contains(object->GetEntry()) ||
                             !GetNeededSkill(object, bot) || IsForQuestOfPlayer(object, bot, players);
                  });
    if (objects.empty())
    {
        botAI->TellMasterNoFacing("I see no lock here that I can pick");
        return false;
    }

    GameObject* nearest = *std::ranges::min_element(
        objects, {}, [center](GameObject const* object) { return center->GetExactDist(object); });
    uint32 const needed = GetNeededSkill(nearest, bot).value_or(0);
    uint32 const skill = bot->GetSkillValue(SKILL_LOCKPICKING);
    if (skill < needed)
    {
        botAI->TellMasterNoFacing("My Lockpicking is " + std::to_string(skill) + ", and " +
                                  chat->FormatGameobject(nearest) + " needs " + std::to_string(needed));
        return false;
    }

    SET_AI_VALUE(LockpickTarget, "lockpick target",
                 (LockpickTarget{nearest->GetGUID(), bot->GetMapId(), bot->GetInstanceId(), getMSTime()}));
    return true;
}

bool PickLockTargetAction::Execute(Event /*event*/)
{
    LockpickTarget const target = AI_VALUE(LockpickTarget, "lockpick target");
    if (!target.object || bot->IsInCombat())
    {
        return false;
    }

    if (bot->GetMapId() != target.mapId || bot->GetInstanceId() != target.instanceId)
    {
        return GiveUp();
    }

    // It is open now, by the bot or by somebody else.
    GameObject* object = botAI->GetGameObject(target.object);
    if (!object || !GetNeededSkill(object, bot))
    {
        SET_AI_VALUE(LockpickTarget, "lockpick target", LockpickTarget());
        return false;
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(SPELL_PICK_LOCK);
    if (!spellInfo || GetMSTimeDiffToNow(target.since) > MAX_TIME || !bot->IsWithinDistInMap(object, GIVE_UP_RANGE))
    {
        return GiveUp();
    }

    if (!object->IsAtInteractDistance(bot, spellInfo))
    {
        return MoveTo(object, INTERACTION_DISTANCE / 2) || bot->isMoving() ||
               IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) || GiveUp();
    }

    // It would move the bot again, and that ends the cast.
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
    {
        bot->GetMotionMaster()->Clear();
    }

    bot->StopMoving();
    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    if (!bot->IsStandState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }

    ServerFacade::instance().SetFacingTo(bot, object);

    // As the client does it. PlayerbotAI::CastSpell only knows the object of "loot target", and that is never a door.
    Spell* spell = new Spell(bot, spellInfo, TRIGGERED_NONE);
    SpellCastTargets targets;
    targets.SetGOTarget(object);
    switch (spell->prepare(&targets))
    {
        // A lock can fail by chance. The bot tries again, as a player does.
        case SPELL_CAST_OK:
        case SPELL_FAILED_TRY_AGAIN:
        case SPELL_FAILED_MOVING:
        case SPELL_FAILED_NOT_READY:
        case SPELL_FAILED_SPELL_IN_PROGRESS:
            return true;
        default:
            return GiveUp();
    }
}

bool PickLockTargetAction::GiveUp()
{
    SET_AI_VALUE(LockpickTarget, "lockpick target", LockpickTarget());
    botAI->TellMasterNoFacing("I could not pick the lock");
    return false;
}
