/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#ifndef PLAYERBOT_GATHERNODEMGR_H
#define PLAYERBOT_GATHERNODEMGR_H

#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "ObjectGuid.h"
#include "SharedDefines.h"
#include "TravelMgr.h"

class GameObject;
struct CreatureTemplate;
struct GameObjectTemplate;
class Map;
class Player;
class PlayerbotAI;

/// A place with a herb or ore, and the skill it needs.
struct GatherNodeSpawn
{
    ObjectGuid::LowType spawnId{0};
    uint32 entry{0};
    WorldPosition pos{};
    uint32 skillId{0};  // SKILL_HERBALISM or SKILL_MINING
    uint32 reqSkillValue{0};
};

/// A creature (entry) or an object (-entry) somewhere on a continent that gives herbs, ore or a skin.
struct GatherSource
{
    int32 entry{0};
    uint32 reqSkillValue{0};
};

/// Index of gatherable gameobject spawns (herbs/veins) on continent maps,
/// built once from sObjectMgr spawn data at world init. Immutable afterwards.
class GatherNodeMgr
{
public:
    /// The only one, for the whole server.
    static GatherNodeMgr& instance()
    {
        static GatherNodeMgr instance;
        return instance;
    }

    /// Finds all herbs and veins of the world. Only once, at the start.
    void Load();

    /// The skill that a herb or a vein needs, and how much of it. False for any other object.
    static bool GetGatherSkill(GameObjectTemplate const* goInfo, uint32& skillId, uint32& reqSkillValue);

    /// The rule of the core for the corpse of a creature: a skin, or herbs or ore from it.
    static uint32 GetNeededLootSkill(CreatureTemplate const* creature);

    static constexpr uint32 SKILLS[] = {SKILL_HERBALISM, SKILL_MINING, SKILL_SKINNING};
    /// Whether a bot with this skill can take it, and it is not far below the skill.
    static bool IsOfLevel(uint32 skillValue, uint32 reqSkillValue);
    /// Everything that needs this skill.
    std::vector<GatherSource> const& GetSources(uint32 skillId) const;

    /// From cmangos: enemies stand around it. For a bot that follows somebody one is enough, for another one two that
    /// are not much weaker.
    static bool IsGuarded(PlayerbotAI* botAI, GameObject* node);

    /// Random pick among the 4 nearest unvisited usable nodes in the bot's
    /// current zone (jitter keeps co-located bots from herding on one route).
    /// `entries`: only these objects, or any when it is empty.
    GatherNodeSpawn const* GetNextNode(Player* bot, std::unordered_set<ObjectGuid::LowType> const& visited,
                                       std::unordered_set<uint32> const& entries = {});

    /// Live (spawned + GO_STATE_READY) object for a spawn point, nullptr if
    /// none. Only meaningful when the grid at the spawn position is loaded.
    static GameObject* FindLiveNode(Map* map, ObjectGuid::LowType spawnId);

    /// True when the spawn point is verifiably empty right now: grid loaded
    /// and no live object. An unloaded grid yields false ("unknown"). Never
    /// record this verdict anywhere - nodes respawn, so liveness must be
    /// re-evaluated at every decision.
    static bool IsVerifiablyDown(Map* map, WorldPosition const& pos, ObjectGuid::LowType spawnId);

    /// Nearest unvisited usable node within `radius` that is verifiably up
    /// right now, or nullptr. Deliberately not zone-filtered: a live node
    /// just across a zone border still counts as "passing by".
    GatherNodeSpawn const* GetNearestLiveNode(Player* bot, std::unordered_set<ObjectGuid::LowType> const& visited,
                                              float radius, std::unordered_set<uint32> const& entries = {});

private:
    /// Has the bot the profession for this node, and enough skill?
    bool IsUsable(PlayerbotAI* botAI, Player* bot, GatherNodeSpawn const& node);

    /// All nodes of this zone, or nullptr.
    std::vector<GatherNodeSpawn> const* GetZoneNodes(uint32 mapId, uint32 zoneId) const;

    // Bucketed per zone, so GetNextNode touches only the bot's zone instead of the whole continent.
    std::unordered_map<uint32 /*mapId*/, std::unordered_map<uint32 /*zoneId*/, std::vector<GatherNodeSpawn>>> _nodes;
    std::unordered_map<uint32 /*skillId*/, std::vector<GatherSource>> _sources;
};

#define sGatherNodeMgr GatherNodeMgr::instance()

#endif
