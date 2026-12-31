/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOTS_LOOTOBJECTSTACK_H
#define PLAYERBOTS_LOOTOBJECTSTACK_H

#include "ObjectGuid.h"
#include <array>
#include <chrono>
#include <vector>

class AiObjectContext;
class PlayerbotAI;
class Player;
class WorldObject;

struct ItemTemplate;

/// The base for the rules which items a bot takes.
class LootStrategy
{
public:
    /// Nothing to set.
    LootStrategy() {}
    /// Nothing to clean up.
    virtual ~LootStrategy() {};
    /// Should the bot take this item?
    virtual bool CanLoot(ItemTemplate const* proto, AiObjectContext* context) = 0;
    /// The name for the order "ll".
    virtual std::string const GetName() = 0;
};

constexpr uint8 MAX_LOOT_LOCK_REQUIREMENTS = 8;

/// What is needed to open a lock: a skill or a key.
struct LootLockRequirement
{
    uint32 SkillId = 0;
    uint32 ReqSkillValue = 0;
    uint32 ReqItem = 0;
    uint32 LockType = 0;
};

/// Something to loot, and what the bot needs to open it.
class LootObject
{
public:
    /// Nothing to loot.
    LootObject() : skillId(0), reqSkillValue(0), reqItem(0) {}
    /// `guid`: what to loot. Finds out what the bot needs to open it.
    LootObject(Player* bot, ObjectGuid guid);
    /// Begins empty.
    LootObject(LootObject const& other) = default;
    /// A copy.
    LootObject& operator=(LootObject const& other) = default;

    /// Is there nothing to loot?
    bool IsEmpty() { return !guid; }
    /// Can the bot open it: skill, key, and not of somebody else? `isByOrder`: a player said so.
    bool IsLootPossible(Player* bot, bool isByOrder = false);
    /// True when the bot is within the server's interaction range for this target: the core
    /// creature range for corpses, or the gameobject's own type/display/spell based range.
    bool IsAtInteractDistance(Player* bot);
    /// How far from the middle of a chest or another object a bot stands: beside it, not on it.
    static float GetPlaceDistance(WorldObject const* object);
    /// Finds out again what the bot needs to open it.
    void Refresh(Player* bot, ObjectGuid guid);
    /// The body or object, or nullptr when it is gone.
    WorldObject* GetWorldObject(Player* bot);
    /// The players in the group who need the same quest items. `corpse`: only those near enough to loot.
    static std::vector<Player*> GetQuestLootReceivers(Player* bot, bool corpse = false);
    /// The kind of its lock.
    uint32 GetLockType() const { return _lockType; }
    ObjectGuid guid;

    uint32 skillId;
    uint32 reqSkillValue;
    uint32 reqItem;

private:
    /// Notes one more way to open the lock.
    void AddLockRequirement(LootLockRequirement const& requirement);

    std::array<LootLockRequirement, MAX_LOOT_LOCK_REQUIREMENTS> _lockRequirements;
    uint8 _lockRequirementCount = 0;
    uint32 _lockType = 0;
    bool _hasUnsupportedLockRequirement = false;
    /// Does the bot need this item for a quest?
    static bool IsNeededForQuest(Player* bot, uint32 itemId);
};

/// Something to loot, and when the bot saw it.
class LootTarget
{
public:
    /// Seen now.
    LootTarget(ObjectGuid guid);
    /// `asOfTime`: when the bot saw it.
    LootTarget(ObjectGuid guid, time_t asOfTime);
    /// Begins empty.
    LootTarget(LootTarget const& other) = default;

public:
    /// A copy.
    LootTarget& operator=(LootTarget const& other) = default;
    /// The order in the list.
    bool operator<(LootTarget const& other) const;
    /// May the bot try it again now?
    bool IsReady() const;
    /// Waits before the next try, longer each time.
    void Defer();

public:
    ObjectGuid guid;
    time_t asOfTime;

private:
    std::chrono::steady_clock::time_point _retryUntil;
    uint8 _retryCount = 0;
};

/// All that the bot wants to loot. What is too old goes away.
class LootTargetList : public std::set<LootTarget>
{
public:
    /// Forgets all that is older than this time.
    void shrink(time_t fromTime);
};

/// Remembers what the bot wants to loot, and gives the nearest thing.
class LootObjectStack
{
public:
    /// `bot`: who loots.
    LootObjectStack(Player* bot) : bot(bot) {}

    /// Adds one.
    /// @return false when it is there already or was looted a short while ago
    bool Add(ObjectGuid guid);
    /// Also when the bot opened it a short time ago: a quest object can be back after a minute.
    void AddAgain(ObjectGuid guid);
    /// It holds something new, such as the skin of a looted corpse.
    void Reopen(ObjectGuid guid);
    /// Forgets this one.
    void Remove(ObjectGuid guid);
    /// Remembers that this one is done, so that it does not come back.
    void MarkCompleted(ObjectGuid guid);
    /// From cmangos ("free move range"): a bot that stays takes only what lies at its place.
    static bool IsInRange(PlayerbotAI* botAI, ObjectGuid guid);
    /// Forgets all.
    void Clear();
    /// The nearest one that the bot can loot. `maxDistance`: 0 = any distance.
    LootObject GetLoot(float maxDistance = 0);

    /// Does the bot wait for a loot window, or for its end?
    bool IsLootPending();
    /// The bot opens this one, and waits for its window.
    void BeginLoot(ObjectGuid guid);
    /// The window of this one is open.
    void LootOpened(ObjectGuid guid);
    /// The bot does not wait for this one any more.
    void CancelLoot(ObjectGuid guid);
    /// It did not work: tries this one again later.
    void RetryLoot(ObjectGuid guid);
    /// Leaves this one alone for some time.
    void DeferLoot(ObjectGuid guid);
    /// May the bot try this one now?
    bool CanAttemptLoot(ObjectGuid guid) const;

private:
    /// The nearest one that the bot can loot. `maxDistance`: 0 = any distance.
    LootObject GetNearest(float maxDistance = 0);

    Player* bot;
    LootTargetList availableLoot;
    ObjectGuid _pendingLoot;
    std::chrono::steady_clock::time_point _pendingUntil;
    bool _awaitingRelease = false;
    // Guids we already opened loot on; blocks "add all loot" from
    // re-adding the same corpse before it despawns.
    LootTargetList completedLoot;
};

#endif
