/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgBaseAction.h"
#include "BotPathGenerator.h"
#include "BroadcastHelper.h"
#include "CellImpl.h"
#include "ChatHelper.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "GatherNodeMgr.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "GridTerrainData.h"
#include "GrindTargetValue.h"
#include "IVMapMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "LootObjectStack.h"
#include "LootValues.h"
#include "Map.h"
#include "MapMgr.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "MoveSplineInitArgs.h"
#include "NearestGameObjects.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "QuestLevelRules.h"
#include "NewRpgStrategy.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectDefines.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "OutdoorPvPMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "PlayerbotAI.h"
#include "PlayerbotAIConfig.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "Position.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StatsWeightCalculator.h"
#include "Timer.h"
#include "TravelMgr.h"
#include "WaypointMovementGenerator.h"
#include "G3D/Vector2.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <sstream>
#include <unordered_map>

namespace
{
constexpr float CrossMapPoiRank = 1.0e9f;
constexpr uint64 PressureLogHashOffset = 14695981039346656037ull;
constexpr uint64 PressureLogHashPrime = 1099511628211ull;

// A trip longer than this starts with a mount. The mount cast gets MOUNT_CAST_WAIT_MS to finish
// before the move starts, because the move interrupts it.
constexpr float MOUNT_TRIP_DISTANCE = 50.0f;
// The terrain of the void in Outland is at -500. No place that a bot goes to is that deep.
constexpr float VOID_FLOOR_HEIGHT = -490.0f;
constexpr uint32 MOUNT_CAST_WAIT_MS = 3 * IN_MILLISECONDS;

// The shortest time limit of a trip.
constexpr uint32 MIN_TRIP_TIME = MINUTE * IN_MILLISECONDS;

// MoveWorldObjectTo checks that a point next to the object can be reached when the bot is nearer than
// APPROACH_CHECK_RANGE; the path must end within APPROACH_REACH_TOLERANCE (sum of the axes) of it.
constexpr float APPROACH_CHECK_RANGE = 60.0f;
constexpr float APPROACH_REACH_TOLERANCE = 2.0f;

// The distance bands of cmangos (travelPartitions).
constexpr float TRAVEL_BANDS[] = {100.0f,  250.0f,  500.0f,  1000.0f, 2000.0f,
                                  3000.0f, 4000.0f, 5000.0f, 6000.0f, 10000.0f};
// With urand(0, n) == 0 the bot goes on to a longer band, as in cmangos: 1 in 11.
constexpr uint32 TRAVEL_LONGER_BAND_ROLL = 10;

// cmangos RequestQuestTravelTargetAction: a bot with room for this many quests also goes to quest givers in the area.
constexpr uint32 QUEST_GIVER_FREE_SLOTS = 5;
constexpr float QUEST_GIVER_AREA_RANGE = 400.0f;
constexpr float QUEST_GIVER_AREA_RANGE_PER_LEVEL = 10.0f;
// Not from cmangos: only for this many quests in one place. For a single quest, the way costs more than it brings.
constexpr uint32 QUEST_GIVER_AREA_QUESTS = 3;
constexpr float QUEST_GIVER_PLACE_RANGE = 60.0f;

// How far a quest can be from the bot, as in cmangos: more for a higher level. A bot of a low level keeps
// the smallest range.
constexpr float QUEST_RANGE_MIN = 1500.0f;
constexpr float QUEST_RANGE_BASE = 1000.0f;
constexpr float QUEST_RANGE_PER_LEVEL_SQUARE = 75.0f;

// An area has no level below this for the bot (cmangos TravelMgr::IsLocationLevelValid).
constexpr uint32 AREA_LEVEL_MIN = 6;

float GetQuestRange(Player* bot)
{
    float const level = bot->GetLevel();
    return std::max(QUEST_RANGE_MIN, QUEST_RANGE_BASE + level * level * QUEST_RANGE_PER_LEVEL_SQUARE);
}

// Spawns this near to a spot where the bot found nothing are not the next destination.
constexpr float QUEST_SPAWN_SEARCHED_RADIUS = 50.0f;
// A spawn this far outside the polygon of a quest POI still belongs to its area: the polygon is coarse,
// and a POI can be a single point.
constexpr float QUEST_POI_AREA_MARGIN = 100.0f;
// How long a bot waits before it uses the same altar, signal fire or crystal again.
constexpr uint32 USED_OBJECT_WAIT = MINUTE * IN_MILLISECONDS;

// The levels at which a bot goes to these continents (cmangos TravelMgr::IsLocationLevelValid).
constexpr uint32 OUTLAND_LEVEL_MIN = 58;
constexpr uint32 NORTHREND_LEVEL_MIN = 68;
// The travel manager gives this distance when there is no way to another map.
constexpr float NO_WAY_DISTANCE = 200000.0f;
// The level of a whole zone is a mean, so a place in it can be easier than that.
constexpr int32 ZONE_LEVEL_MARGIN = 5;

// Only some areas have a level, and most zones have none. As in cmangos (TravelMgr::GetAreaLevel), the level of a
// zone is the mean of its areas.
std::unordered_map<uint32, int32> BuildZoneLevels()
{
    std::unordered_map<uint32, std::pair<int32, int32>> sums;
    for (AreaTableEntry const* area : sAreaTableStore)
        if (area->zone && area->area_level > 0)
        {
            sums[area->zone].first += area->area_level;
            ++sums[area->zone].second;
        }

    std::unordered_map<uint32, int32> levels;
    for (auto const& [zone, sum] : sums)
        levels[zone] = sum.first / sum.second;

    return levels;
}

bool IsAreaForLevel(uint32 zoneId, uint32 areaId, int32 level)
{
    static std::unordered_map<uint32, int32> const zoneLevels = BuildZoneLevels();
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    if (area && area->area_level > 0)
        return area->area_level <= level;

    auto const zone = zoneLevels.find(zoneId);
    return zone == zoneLevels.end() || zone->second <= level + ZONE_LEVEL_MARGIN;
}

// In 2D. For a place on another map it is the way over the nearest ship, zeppelin or portal.
float GetDistanceToPlace(Player* bot, uint32 mapId, float x, float y)
{
    if (mapId == bot->GetMapId())
        return bot->GetExactDist2d(x, y);

    return WorldPosition(bot).fDist(WorldPosition(mapId, x, y, 0.0f));
}

// Whether a place is in reach and not in an area for a higher level. Places on the map of the bot that are nearer than
// QUEST_RANGE_MIN are always good: the bot is already in that area or next to it.
bool IsPlaceForBot(Player* bot, uint32 mapId, float x, float y)
{
    bool const isOtherMap = mapId != bot->GetMapId();
    float const distance = GetDistanceToPlace(bot, mapId, x, y);
    if (!isOtherMap && distance < QUEST_RANGE_MIN)
        return true;

    if (distance > GetQuestRange(bot))
        return false;

    if (isOtherMap)
    {
        MapEntry const* map = sMapStore.LookupEntry(mapId);
        if (!map || !map->IsContinent() || distance >= NO_WAY_DISTANCE)
            return false;
    }

    uint32 zoneId = 0;
    uint32 areaId = 0;
    sMapMgr->GetZoneAndAreaId(bot->GetPhaseMask(), zoneId, areaId, mapId, x, y, MAX_HEIGHT);
    if (isOtherMap)
    {
        // The start zones of the blood elves and draenei are on the map of Outland.
        uint32 const continent = GetVirtualMapForMapAndZone(mapId, zoneId);
        if ((continent == MAP_OUTLAND && bot->GetLevel() < OUTLAND_LEVEL_MIN) ||
            (continent == MAP_NORTHREND && bot->GetLevel() < NORTHREND_LEVEL_MIN))
            return false;
    }

    return IsAreaForLevel(zoneId, areaId, int32(std::max<uint32>(bot->GetLevel(), AREA_LEVEL_MIN)));
}

// Picks one of the places as cmangos does: a random one in the nearest distance band that has any, and
// sometimes one in a longer band. Returns its index. There must be at least one place.
size_t PickByDistance(std::vector<float> const& distances)
{
    std::vector<size_t> bands[std::size(TRAVEL_BANDS) + 1];
    for (size_t i = 0; i < distances.size(); ++i)
        bands[std::lower_bound(std::begin(TRAVEL_BANDS), std::end(TRAVEL_BANDS), distances[i]) -
              std::begin(TRAVEL_BANDS)].push_back(i);

    std::vector<size_t> const* picked = nullptr;
    for (std::vector<size_t> const& band : bands)
    {
        if (band.empty())
            continue;

        picked = &band;
        if (urand(0, TRAVEL_LONGER_BAND_ROLL))
            break;
    }

    return (*picked)[urand(0, picked->size() - 1)];
}

// Whether the point is in the polygon of the POI, or within `margin` of its outline.
bool IsInQuestPOIArea(QuestPOI const& poi, float x, float y, float margin)
{
    std::vector<QuestPOIPoint> const& points = poi.points;
    bool inside = false;
    float nearestSq = std::numeric_limits<float>::max();

    for (size_t i = 0, j = points.size() - 1; i < points.size(); j = i++)
    {
        float const ax = float(points[j].x);
        float const ay = float(points[j].y);
        float const bx = float(points[i].x);
        float const by = float(points[i].y);

        // A ray from the point crosses the outline an odd number of times when the point is inside.
        if ((ay > y) != (by > y) && x < (bx - ax) * (y - ay) / (by - ay) + ax)
            inside = !inside;

        // The distance to the nearest point of this side of the outline.
        float const sideX = bx - ax;
        float const sideY = by - ay;
        float const lengthSq = sideX * sideX + sideY * sideY;
        float const along =
            lengthSq > 0.0f ? std::clamp(((x - ax) * sideX + (y - ay) * sideY) / lengthSq, 0.0f, 1.0f) : 0.0f;
        float const gapX = ax + along * sideX - x;
        float const gapY = ay + along * sideY - y;
        nearestSq = std::min(nearestSq, gapX * gapX + gapY * gapY);
    }

    return inside || nearestSq <= margin * margin;
}

// Whether the creature of this objective is an invisible one that only counts for the quest.
bool IsHelperObjective(Quest const* quest, int32 objectiveIdx)
{
    if (objectiveIdx >= QUEST_OBJECTIVES_COUNT || quest->RequiredNpcOrGo[objectiveIdx] <= 0)
        return false;

    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(quest->RequiredNpcOrGo[objectiveIdx]);
    return creature && ((creature->flags_extra & CREATURE_FLAG_EXTRA_TRIGGER) ||
                        (creature->unit_flags & UNIT_FLAG_NOT_SELECTABLE));
}

// Quest items and what drops them: creature entries, and gameobject entries as negative numbers. The quest
// item tables do not list every source, the loot templates do. Left out: other items (cloth, leather),
// which drop in too many places to be a destination, and reference rows, whose id is a loot reference
// and not an item.
std::unordered_multimap<uint32, int32> BuildQuestItemSources()
{
    std::unordered_multimap<uint32, int32> sources;
    auto const add = [&sources](LootTemplateAccess const* loot, int32 entry)
    {
        if (!loot)
            return;

        for (LootStoreItem const* item : loot->Entries)
        {
            if (item->reference)
                continue;

            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item->itemid);
            if (proto && proto->Class == ITEM_CLASS_QUEST)
                sources.emplace(item->itemid, entry);
        }
    };

    for (auto const& itr : *sObjectMgr->GetCreatureTemplates())
        add(DropMapValue::GetLootTemplate(ObjectGuid::Create<HighGuid::Unit>(itr.first, uint32(1))),
            int32(itr.first));

    for (auto const& itr : *sObjectMgr->GetGameObjectTemplates())
        add(DropMapValue::GetLootTemplate(ObjectGuid::Create<HighGuid::GameObject>(itr.first, uint32(1))),
            -int32(itr.first));

    return sources;
}

// Built on the first use. The loot templates do not change while the server runs.
std::unordered_multimap<uint32, int32> const& QuestItemSources()
{
    static std::unordered_multimap<uint32, int32> const sources = BuildQuestItemSources();
    return sources;
}

// The choice of the target for a quest item is that of cmangos (CanUseItemOn::GetQuestItemUse).
constexpr uint32 QUEST_ITEM_SEARCH_INTERVAL = 2 * IN_MILLISECONDS;
constexpr uint32 QUEST_VENDOR_SEARCH_INTERVAL = 5 * IN_MILLISECONDS;
constexpr uint32 QUEST_SPELL_SEARCH_INTERVAL = 5 * IN_MILLISECONDS;
constexpr uint32 QUEST_TALK_SEARCH_INTERVAL = 5 * IN_MILLISECONDS;
// A menu can lead to another menu.
constexpr uint32 QUEST_TALK_MAX_MENUS = 8;
// The next spell on the same creature (heal, then fortitude) can come after this time.
constexpr uint32 QUEST_SPELL_TARGET_WAIT = 5 * IN_MILLISECONDS;
// An item that works where the bot stands needs its creature or object this near.
constexpr float QUEST_ITEM_HERE_RADIUS = 40.0f;
// The bot uses an item on a creature from this far at most.
constexpr float QUEST_ITEM_MAX_USE_RANGE = 25.0f;

// The loot strategy opens a quest object that the bot stands at. After this time it did not, and the bot leaves the
// object alone.
constexpr uint32 QUEST_LOOT_WAIT = 10 * IN_MILLISECONDS;
constexpr uint32 QUEST_LOOT_PAUSE = 5 * IN_MILLISECONDS;
constexpr uint32 QUEST_LOOT_FAILED_WAIT = 5 * MINUTE * IN_MILLISECONDS;

constexpr int32 NPC_MANA_TAP_COUNTER = 15468;
constexpr int32 NPC_MANA_WYRM = 15274;
constexpr uint32 SPELL_AWAKEN_PEON = 19938;
constexpr uint32 SPELL_PEON_SLEEP = 17743;

struct QuestItemNeeds
{
    // What the quests of the item still need: creature entries, and object entries as negative numbers.
    std::unordered_set<int32> entries;
    // A quest of the item asks for items only, not for a creature or an object.
    bool onlyItems{false};
    // The quest gave this item to the bot (GetSrcItemId).
    bool isSourceItem{false};
};

// Items that work on another creature than the one that counts for the quest.
void AddSpecialItemTargets(uint32 itemEntry, std::unordered_set<int32>& entries)
{
    switch (itemEntry)
    {
        case 17117:  // Rat Catcher's Flute
            entries.insert(13016);  // Deeprun Rat
            break;
        case 39253:  // Gift of the Harvester
            entries.insert(28819);  // Scarlet Miner
            break;
        case 39645:  // Makeshift Cover
            entries.insert(28936);  // Scarlet Commander
            break;
        default:
            break;
    }
}

std::map<uint32, QuestItemNeeds> GetUsableQuestItems(Player* bot)
{
    std::map<uint32, QuestItemNeeds> items;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            continue;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;

        QuestStatusData const& status = bot->getQuestStatusMap().at(questId);
        std::unordered_set<int32> entries;
        bool onlyItems = true;
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            if (!quest->RequiredNpcOrGo[i] || !quest->RequiredNpcOrGoCount[i])
                continue;

            onlyItems = false;
            if (status.CreatureOrGOCount[i] < quest->RequiredNpcOrGoCount[i])
                entries.insert(quest->RequiredNpcOrGo[i]);
        }

        auto const add = [&](uint32 itemEntry, bool isSourceItem)
        {
            if (!itemEntry || !bot->HasItemCount(itemEntry))
                return;

            QuestItemNeeds& needs = items[itemEntry];
            needs.entries.insert(entries.begin(), entries.end());
            if (!entries.empty())
                AddSpecialItemTargets(itemEntry, needs.entries);
            needs.onlyItems |= onlyItems;
            needs.isSourceItem |= isSourceItem;
        };

        add(quest->GetSrcItemId(), true);
        // handed out by the quest (brands, flares, nets, standards)
        for (int i = 0; i < QUEST_SOURCE_ITEM_IDS_COUNT; ++i)
            add(quest->ItemDrop[i], false);
    }
    return items;
}

SpellInfo const* GetItemUseSpell(ItemTemplate const* proto)
{
    for (uint8 i = 0; i < MAX_ITEM_PROTO_SPELLS; ++i)
        if (proto->Spells[i].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE && proto->Spells[i].SpellId > 0)
            return sSpellMgr->GetSpellInfo(proto->Spells[i].SpellId);

    return nullptr;
}

// How far the first effect of the spell reaches (GetScriptTargetRadius of cmangos).
float GetQuestItemRadius(Player* bot, SpellInfo const* spellInfo)
{
    constexpr float UNLIMITED = 50000.0f;
    float const castRange = spellInfo->GetMaxRange(spellInfo->IsPositive());
    SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
    float radius = effect.HasRadius() ? effect.CalcRadius(bot) : castRange;
    if (radius >= UNLIMITED)
        radius = 200.0f;
    else if (radius <= 0.0f)
        radius = bot->GetVisibilityRange();

    return castRange > 0.0f ? std::min(radius, castRange) : radius;
}

// The spell needs no choice of a target, it works where the bot stands.
bool IsHereUseTarget(uint32 target)
{
    switch (target)
    {
        case 0:
        case TARGET_UNIT_CASTER:
        case TARGET_DEST_HOME:
        case TARGET_DEST_DB:
        case TARGET_DEST_CASTER:
        case TARGET_SRC_CASTER:
        case TARGET_DEST_CASTER_SUMMON:
        case TARGET_DEST_CASTER_FRONT_RIGHT:
        case TARGET_DEST_CASTER_BACK_RIGHT:
        case TARGET_DEST_CASTER_BACK_LEFT:
        case TARGET_DEST_CASTER_FRONT_LEFT:
        case TARGET_DEST_NEARBY_ENTRY:
        case TARGET_DEST_CASTER_FRONT:
        case TARGET_DEST_CASTER_BACK:
        case TARGET_DEST_CASTER_RIGHT:
        case TARGET_DEST_CASTER_LEFT:
        case TARGET_DEST_CASTER_FRONT_LEAP:
        case TARGET_DEST_CASTER_RANDOM:
        case TARGET_DEST_CASTER_RADIUS:
        case TARGET_DEST_DEST_RANDOM:
        case TARGET_DEST_DEST:
        case TARGET_DEST_DEST_RADIUS:
            return true;
        default:
            return false;
    }
}

bool IsNeededCreature(Player* bot, Creature* creature, std::unordered_set<int32> const& entries)
{
    return creature->IsInWorld() && creature->IsAlive() && (creature->GetPhaseMask() & bot->GetPhaseMask()) &&
           entries.contains(int32(creature->GetEntry()));
}

// Whether this item opens the lock of the object: a termite mound with a jar, a cage with its key. 0: any item.
bool IsOpenedByItem(GameObject* go, uint32 itemEntry)
{
    LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
    if (!lock)
        return false;

    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
        if (lock->Type[i] == LOCK_KEY_ITEM && (!itemEntry || lock->Index[i] == itemEntry))
            return true;

    return false;
}

// Whether the bot can open the object, with an item that it has or with a skill. A quest item can be in a herb or an
// ore vein.
bool CanOpenLock(Player* bot, GameObject* go)
{
    LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
    if (!lock)
        return true;

    bool isLocked = false;
    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_ITEM)
        {
            isLocked = true;
            if (!lock->Index[i] || bot->HasItemCount(lock->Index[i]))
                return true;
        }
        else if (lock->Type[i] == LOCK_KEY_SKILL)
        {
            isLocked = true;
            uint32 const skill = SkillByLockType(LockType(lock->Index[i]));
            if (skill == SKILL_NONE || (bot->HasSkill(skill) && bot->GetSkillValue(skill) >= lock->Skill[i]))
                return true;
        }
    }
    return !isLocked;
}

bool IsNeededObject(Player* bot, GameObject* go, std::unordered_set<int32> const& entries)
{
    return go->IsInWorld() && go->isSpawned() && (go->GetPhaseMask() & bot->GetPhaseMask()) &&
           entries.contains(-int32(go->GetEntry()));
}

// The creature that the quest counts is often not the one that the item is used on: its script gives the credit when
// the spell hits it, or changes it into the creature that counts. These scripts name the right creatures.
std::unordered_multimap<uint32, uint32> BuildSpellHitCreatures()
{
    std::unordered_multimap<uint32, uint32> creatures;
    for (auto const& itr : *sObjectMgr->GetCreatureTemplates())
    {
        if (itr.second.AIName != "SmartAI")
            continue;

        for (SmartScriptHolder const& holder :
             sSmartScriptMgr->GetScript(int32(itr.first), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.event.type == SMART_EVENT_SPELLHIT && holder.event.spellHit.spell)
                creatures.emplace(holder.event.spellHit.spell, itr.first);
    }
    return creatures;
}

bool HasSpellHitScript(uint32 creatureEntry, uint32 spellId)
{
    // Built on the first use. The scripts change only when a game master reloads them.
    static std::unordered_multimap<uint32, uint32> const creatures = BuildSpellHitCreatures();
    auto const [begin, end] = creatures.equal_range(spellId);
    return std::any_of(begin, end, [creatureEntry](auto const& itr) { return itr.second == creatureEntry; });
}

// The spells of a player that a creature waits for, by its script. The scripts of the core for the Draenei Survivor and
// for the Garments quests of the priest are in C++, the others are in the database.
std::vector<uint32> GetQuestSpellsFor(Creature* creature)
{
    switch (creature->GetEntry())
    {
        case 16483:  // Draenei Survivor: Gift of the Naaru, one spell for each class
            return {28880, 59542, 59543, 59544, 59545, 59547, 59548};
        case 12423:  // Guard Roberts
        case 12427:  // Mountaineer Dolf
        case 12428:  // Deathguard Kel
        case 12429:  // Sentinel Shaya
        case 12430:  // Grunt Kor'ja: first Lesser Heal (Rank 2), then Power Word: Fortitude (Rank 1)
            return {creature->GetHealthPct() < 90.0f ? 2052u : 1243u};
        default:
            break;
    }

    std::vector<uint32> spells;
    if (creature->GetCreatureTemplate()->AIName == "SmartAI")
        for (SmartScriptHolder const& holder :
             sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.event.type == SMART_EVENT_SPELLHIT && holder.event.spellHit.spell)
                spells.push_back(holder.event.spellHit.spell);

    return spells;
}

// The conditions of the spell name this creature as a target.
bool IsNamedBySpellConditions(Creature* creature, uint32 spellId)
{
    ConditionList const conditions =
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellId);
    return std::any_of(conditions.begin(), conditions.end(), [creature](Condition const* condition)
    {
        return condition->ConditionType == CONDITION_OBJECT_ENTRY_GUID && !condition->NegativeCondition &&
               condition->ConditionValue1 == TYPEID_UNIT && condition->ConditionValue2 == creature->GetEntry();
    });
}

template <typename Accept>
Creature* FindNearestCreature(Player* bot, float range, Accept const& accept, bool alsoDead = false)
{
    std::list<Creature*> creatures;
    auto check = [&](Creature* creature)
    { return (alsoDead || creature->IsAlive()) && bot->IsWithinDistInMap(creature, range); };
    Acore::CreatureListSearcher<decltype(check)> searcher(bot, creatures, check);
    Cell::VisitObjects(bot, searcher, range);

    Creature* best = nullptr;
    for (Creature* creature : creatures)
        if (accept(creature) && (!best || bot->GetDistance(creature) < bot->GetDistance(best)))
            best = creature;

    return best;
}

template <typename Accept>
GameObject* FindNearestObject(Player* bot, float range, Accept const& accept)
{
    std::list<GameObject*> objects;
    AnyGameObjectInObjectRangeCheck check(bot, range);
    Acore::GameObjectListSearcher<AnyGameObjectInObjectRangeCheck> searcher(bot, objects, check);
    Cell::VisitObjects(bot, searcher, range);

    GameObject* best = nullptr;
    for (GameObject* go : objects)
        if (accept(go) && (!best || bot->GetDistance(go) < bot->GetDistance(best)))
            best = go;

    return best;
}
}  // namespace

// The core changes the map of a taxi flight on a client packet (HandleMoveSplineDoneOpcode), which a bot
// never sends. And when something stops the bot in the air, the core waits without end for a movement that is
// over. Do both here for every flight of the bot.
void NewRpgBaseAction::ContinueTaxi()
{
    if (bot->IsBeingTeleported())
        return;

    if (!bot->movespline->Finalized())
        return;

    MotionMaster* mm = bot->GetMotionMaster();
    if (!mm || mm->GetCurrentMovementGeneratorType() != FLIGHT_MOTION_TYPE)
        return;

    // Check if we are at our destination.
    uint32 nextDest = bot->m_taxi.GetTaxiDestination();
    if (!nextDest)
        return;

    TaxiNodesEntry const* nextNode = sTaxiNodesStore.LookupEntry(nextDest);
    if (!nextNode)
        return;

    FlightPathMovementGenerator* flight = dynamic_cast<FlightPathMovementGenerator*>(mm->top());
    if (!flight || flight->HasArrived())
        return;

    // The bot stands still in the air: fly on from the last point of the flight that it passed.
    if (nextNode->map_id == bot->GetMapId())
    {
        LOG_DEBUG("playerbots", "[New RPG] {} was stopped in the air and flies on at ({:.0f},{:.0f},{:.0f}) map {}",
                  bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());
        flight->Reset(bot);
        return;
    }

    LOG_DEBUG("playerbots", "[New RPG] {} continuing taxi across map boundary (next node {} on map {})",
              bot->GetName(), nextDest, nextNode->map_id);

    flight->SetCurrentNodeAfterTeleport();

    if (flight->HasArrived())
        return;

    TaxiPathNodeEntry const* node = flight->GetPath()[flight->GetCurrentNode()];
    flight->SkipCurrentNode();

    bot->TeleportTo(nextNode->map_id, node->x, node->y, node->z, bot->GetOrientation(), TELE_TO_NOT_LEAVE_TAXI);
}

bool NewRpgBaseAction::MoveFarTo(WorldPosition dest, bool countRetry)
{
    // Route the bot's A->B locomotion through the shared movement
    // orchestrator: it resolves the full route (navmesh for short
    // moves, travel-node graph for cross-map / long moves) and
    // dispatches the next leg.
    if (dest == WorldPosition())
        return false;

    // A ground move would fight the flight spline. Consume the tick; a false result would send the
    // caller to MoveRandomNear, which is also a ground move.
    if (bot->IsInFlight())
    {
        ContinueTaxi();
        return true;
    }

    NewRpgInfo& info = botAI->rpgInfo;

    // A bot does not steer the vehicle of a quest (the mustang of "Mounting Up"), and as a passenger it cannot move. A
    // vehicle that moves goes its own way, with the bot. No path is found from the air (Vic's Flying Machine), so wait.
    if (Unit* vehicle = bot->GetVehicleBase();
        vehicle && !bot->InBattleground() && info.GetStatus() != RPG_OUTDOOR_PVP)
    {
        if (vehicle->isMoving())
            return true;

        LOG_DEBUG("playerbots", "[New RPG] {} gets off {}", bot->GetName(), vehicle->GetName());
        bot->ExitVehicle();
        return true;
    }

    WorldPosition& lastDest = countRetry ? info.moveFarPos : info.moveObjectPos;
    bool const newDest = dest.GetMapId() != lastDest.GetMapId() ||
                         dest.GetExactDist(lastDest) > NewRpgInfo::MOVE_FAR_SAME_DEST_RANGE;
    if (newDest)
    {
        lastDest = dest;
        if (countRetry)
        {
            info.moveFarRetry = 0;
            info.travelExtensions = 0;
            StartTripTimer(dest);
        }
    }

    // Another move still has its commitment window (a loot approach, ForceToWait). Do not replace it.
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    // Let the dispatched leg finish. cmangos does not issue travel movement again while the bot is
    // moving, and in this core every new dispatch first stops the bot, which shows as stutter.
    if (!newDest && bot->isMoving())
        return true;

    // These are not path failures, so they do not count for the retry limit.
    float const distance = WorldPosition(bot).distance(dest);
    if (!botAI->CanMove() || distance < 1.0f)
        return false;

    // The mount action has a low relevance and the statuses take every tick, so a bot never mounted
    // for a trip. Mount at the start of a long trip of the status.
    if (countRetry && newDest && !bot->IsMounted() && !bot->IsInCombat() &&
        distance > MOUNT_TRIP_DISTANCE &&
        botAI->DoSpecificAction("check mount state", Event(), true))
    {
        info.mountTry = getMSTime();
        return true;
    }

    // Do not interrupt the mount cast with the move.
    if (bot->HasUnitState(UNIT_STATE_CASTING) && GetMSTimeDiffToNow(info.mountTry) < MOUNT_CAST_WAIT_MS)
        return true;

    EmitDebugMove("MoveFar", "moveto2", dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    if (MoveTo2(dest))
    {
        if (countRetry && info.moveFarRetry)
            --info.moveFarRetry;

        return true;
    }

    // No path. The status update ends the status when this passes MOVE_FAR_MAX_RETRY.
    if (countRetry)
    {
        info.moveFarRetry += 2;
        info.lastFailedStep = info.lastMoveStep;
        info.lastFailedResult = info.lastMoveResult;
        info.lastFailedFlight = info.lastFlight;
    }

    return false;
}

void NewRpgBaseAction::StartTripTimer(WorldPosition const& dest)
{
    // cmangos TravelTarget::SetStatus: two times the travel time in a straight line, plus one wait. A cmangos trip
    // goes to another area; here a trip can be 20 yards long, and one fight or a slow tick in a city takes longer
    // than that. So a trip gets at least MIN_TRIP_TIME.
    float const distance = WorldPosition(bot).distance(dest);
    float const travelTime = distance / bot->GetSpeed(MOVE_RUN) * IN_MILLISECONDS;
    botAI->rpgInfo.StartTravel(
        std::max(MIN_TRIP_TIME, uint32(2.0f * travelTime) + sPlayerbotAIConfig.MaxWaitForMove), distance);
}

void NewRpgBaseAction::MarkUnreachable(ObjectGuid guid)
{
    lastUnreachableGO = guid;
    lastUnreachableGOMs = getMSTime();
}

bool NewRpgBaseAction::IsMarkedUnreachable(ObjectGuid guid) const
{
    return guid == lastUnreachableGO && GetMSTimeDiffToNow(lastUnreachableGOMs) < 60 * 1000;
}

bool NewRpgBaseAction::MoveWorldObjectTo(ObjectGuid guid, float distance, bool countRetry)
{
    WorldObject* object = botAI->GetWorldObject(guid);
    if (!object)
        return false;

    Map* map = bot->GetMap();
    if (!map)
        return false;

    // 8-angle deterministic iteration around the target. For each angle,
    // validate the candidate against the navmesh and snap it to walkable
    // ground. Reject if no valid poly within 5y XY+Z or if the snap drifts
    // the Z by >10y. First angle that passes both LOS and navmesh-snap wins.
    //
    // The filter is the ground part of the bot filter: no steep polys, water, lava or slime. The core
    // finds no path for a bot to a point on a poly that its filter excludes.
    dtNavMeshQuery const* navMeshQuery =
        map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    float const baseAngle = object->GetAngle(bot);

    // Place the approach ring INSIDE the requested range, not on its edge.
    // Landing the bot at exactly `distance` leaves it at the very limit of
    // interaction/loot range (any drift and it's out) and pushes the ring
    // onto ground farther from the object — more likely a slope edge or by
    // a wall. Pulling it ~2y inward keeps the bot comfortably in range and
    // on ground nearer where the object actually stands (so, walkable),
    // while staying clear of the object's own footprint.
    float const ringDist = std::max(distance - 2.0f, 2.5f);

    // LOS is a PREFERENCE, never a hard reject (reference parity: the
    // source only biases its angle choice by LOS and always produces a
    // destination). A giver on another floor occludes every eye-height
    // ray from below, and with deterministic angles a hard reject wedges
    // the approach forever — no destination, no MoveFarTo, no node
    // routing. Pass order: with LOS, then without LOS.
    for (int pass = 0; pass < 2; ++pass)
    {
        bool const requireLos = pass == 0;
        uint16 const includeFlags = NAV_GROUND;
        uint16 const excludeFlags = BOT_NAV_GROUND_STEEP | NAV_WATER | NAV_MAGMA | NAV_SLIME;

        for (float step = 0.0f; step < 2.0f * static_cast<float>(M_PI);
             step += static_cast<float>(M_PI) / 4.0f)
        {
            float const angle = baseAngle + step;
            float x = object->GetPositionX() + std::cos(angle) * ringDist;
            float y = object->GetPositionY() + std::sin(angle) * ringDist;
            float z = object->GetPositionZ();

            // LOS check at eye height (preference passes only).
            if (requireLos && !bot->IsWithinLOS(x, y, z + bot->GetCollisionHeight()))
                continue;

            // Navmesh-snap validation (cmangos ClosestCorrectPoint port).
            if (navMeshQuery)
            {
                dtQueryFilter filter;
                filter.setIncludeFlags(includeFlags);
                filter.setExcludeFlags(excludeFlags);

                float const point[VERTEX_SIZE] = { y, z, x };
                float const extents[VERTEX_SIZE] = { 5.0f, 5.0f, 5.0f };
                float closest[VERTEX_SIZE] = { 0.0f, 0.0f, 0.0f };
                dtPolyRef polyRef = INVALID_POLYREF;

                if (!dtStatusSucceed(navMeshQuery->findNearestPoly(
                        point, extents, &filter, &polyRef, closest)) ||
                    polyRef == INVALID_POLYREF)
                    continue;

                float const snappedZ = closest[1];
                if (std::fabs(snappedZ - z) > 10.0f)
                    continue;

                x = closest[2];
                y = closest[0];
                z = snappedZ;

                // The snap can move the point away from the object. Use the next angle when the point
                // is out of the requested range.
                if (object->GetExactDist2d(x, y) > distance + bot->GetObjectSize())
                    continue;
            }

            // Near the object, check that the bot can walk to the point: a point on a roof, a branch or
            // the other side of a wall is on the navmesh but not reachable. Farther away the path is
            // only partial, and the route decides. A bot that moves already has its point.
            if (!bot->isMoving() && bot->GetExactDist(x, y, z) < APPROACH_CHECK_RANGE)
            {
                PathGenerator probe(bot);
                probe.CalculatePath(x, y, z, false);
                PathType const type = probe.GetPathType();
                G3D::Vector3 const& end = probe.GetActualEndPosition();
                float const endGap = std::fabs(end.x - x) + std::fabs(end.y - y) + std::fabs(end.z - z);
                if ((type & (PATHFIND_NOPATH | PATHFIND_SHORT)) || type == PATHFIND_BLANK ||
                    endGap > APPROACH_REACH_TOLERANCE)
                    continue;
            }

            return MoveFarTo(WorldPosition(object->GetMapId(), x, y, z), countRetry);
        }
    }

    // Under water there is no ground to walk to. The bot swims to the object itself.
    G3D::Vector3 const inWater = BotPathGenerator::RaiseToSeaFloor(
        bot, G3D::Vector3(object->GetPositionX(), object->GetPositionY(), object->GetPositionZ()));
    if (map->IsInWater(bot->GetPhaseMask(), inWater.x, inWater.y, inWater.z, bot->GetCollisionHeight()))
        return MoveFarTo(WorldPosition(object->GetMapId(), inWater.x, inWater.y, inWater.z), countRetry);

    return false;
}

bool NewRpgBaseAction::MoveRandomNear(float moveStep, MovementPriority priority, WorldObject*)
{
    // No ground move while the bot is on a taxi.
    if (bot->IsInFlight())
        return false;

    if (IsWaitingForLastMove(priority))
        return false;

    Map* map = bot->GetMap();
    const float x = bot->GetPositionX();
    const float y = bot->GetPositionY();
    const float z = bot->GetPositionZ();
    // Below the surface the water has no navmesh. There the bot swims in a straight line.
    bool const isInWater = botAI->IsInWater();
    uint32 const acceptMask = RELAXED_PATH_ACCEPT_MASK | (isInWater ? PATHFIND_NOT_USING_PATH : 0);
    // Retry random samples so one bad roll doesn't lock the bot in place.
    constexpr int ATTEMPTS = 8;
    for (int attempt = 0; attempt < ATTEMPTS; ++attempt)
    {
        float distance = (0.4f + rand_norm() * 0.6f) * moveStep;
        float angle = (float)rand_norm() * 2 * static_cast<float>(M_PI);
        float dx = x + distance * cos(angle);
        float dy = y + distance * sin(angle);
        float dz = z;

        PathResult path = GeneratePath(dx, dy, dz, acceptMask, /*forceDestination=*/false);

        if (!path.reachable)
            continue;

        // A bot that stands in an object, such as a cage or an effigy, collides with it in every direction. Then the way
        // on the navmesh is enough.
        bool const isLastAttempt = attempt + 1 == ATTEMPTS;
        if (isLastAttempt)
        {
            dx = path.actualEnd.x;
            dy = path.actualEnd.y;
            dz = path.actualEnd.z;
        }
        else if (!map->CanReachPositionAndGetValidCoords(bot, dx, dy, dz))
            continue;

        // A bot in the water looks around in the water, as in cmangos. On land it stays out of it. The deep sea is never
        // a goal: a swimmer gets tired there and dies.
        LiquidData const liquid = map->GetLiquidData(bot->GetPhaseMask(), dx, dy, dz, bot->GetCollisionHeight(), {});
        if ((liquid.Status & MAP_LIQUID_STATUS_SWIMMING) &&
            (!isInWater || (liquid.Flags & MAP_LIQUID_TYPE_DARK_WATER)))
            continue;

        // Reject samples whose straight-line passes through visual
        // obstacles (trees, models) that aren't in the navmesh. The
        // smooth-path step can otherwise interpolate a waypoint inside
        // a tree, making the bot visibly walk through it.
        if (!isLastAttempt && !bot->IsWithinLOS(dx, dy, dz))
            continue;

        // Hand the validated nearby destination to the shared
        // orchestrator, which resolves the short move via navmesh.
        bool moved = MoveTo2(bot->GetMapId(), dx, dy, dz);
        if (moved)
        {
            EmitDebugMove("MoveRandomNear", "mmap", dx, dy, dz);
            return true;
        }
    }

    EmitDebugMove("MoveRandomNear", "all-fail", x, y, z);
    return false;
}

bool NewRpgBaseAction::ForceToWait(uint32 duration, MovementPriority priority)
{
    AI_VALUE(LastMovement&, "last movement")
        .Set(bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetOrientation(),
             duration, priority);
    return true;
}

bool NewRpgBaseAction::TakeFlight(std::vector<uint32> const& taxiNodes, Creature* flightMaster)
{
    if (taxiNodes.size() < 2 || !flightMaster || !flightMaster->IsAlive())
        return false;

    botAI->RemoveShapeshift();
    // Unit::Dismount clears only the mount display; the mount aura must go too.
    bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    bot->GetSession()->SendLearnNewTaxiNode(flightMaster);

    if (!bot->ActivateTaxiPathTo(taxiNodes, flightMaster, 0))
    {
        LOG_DEBUG("playerbots", "[New RPG] Bot {} flight ({} nodes, {} to {}) failed",
                  bot->GetName(), taxiNodes.size(), taxiNodes.front(), taxiNodes.back());
        return false;
    }

    LOG_DEBUG("playerbots", "[New RPG] Bot {} taking flight ({} nodes, {} to {})",
              bot->GetName(), taxiNodes.size(), taxiNodes.front(), taxiNodes.back());
    EmitDebugMove("TravelPlan:flight", "taxi", flightMaster->GetPositionX(), flightMaster->GetPositionY(),
                  flightMaster->GetPositionZ());
    return true;
}

// The bot turns to the object and selects it, as QuestAction::ProcessQuests does. The core does not turn
// a unit that moves, so the bot stops first.
void NewRpgBaseAction::TurnToObject(WorldObject* object)
{
    if (bot->isMoving())
        bot->StopMoving();

    if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, object))
        bot->SetFacingToObject(object);

    bot->SetSelection(object->GetGUID());
}

/// @TODO: Fix redundant code
/// Quest related method refer to TalkToQuestGiverAction.h
bool NewRpgBaseAction::InteractWithNpcOrGameObjectForQuest(ObjectGuid guid)
{
    WorldObject* object = ObjectAccessor::GetWorldObject(*bot, guid);
    if (!object || !bot->CanInteractWithQuestGiver(object))
        return false;

    TurnToObject(object);

    bot->PrepareQuestMenu(guid);
    QuestMenu const& menu = bot->PlayerTalkClass->GetQuestMenu();
    if (menu.Empty())
        return true;

    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
            continue;

        if (IsQuestAcceptableFromMenu(item.QuestId, quest))
        {
            if (!AcceptQuest(quest, guid))
                continue;

            if (botAI->GetMaster())
                botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "new_rpg_quest_accepted",
                    "Quest accepted %quest",
                    {{"%quest", ChatHelper::FormatQuest(quest)}}));
            BroadcastHelper::BroadcastQuestAccepted(botAI, bot, quest);
            botAI->RecordQuestAccepted(quest->GetQuestId());
            LOG_DEBUG("playerbots", "[New RPG] {} accept quest {}", bot->GetName(), quest->GetQuestId());
        }
        // Not after an accept: a quest without objectives is complete at once, but its giver does not
        // have to be the one that takes it.
        else if (bot->GetQuestStatus(item.QuestId) == QUEST_STATUS_COMPLETE && bot->CanRewardQuest(quest, 0, false))
        {
            if (!TurnInQuest(quest, guid))
                continue;

            if (botAI->GetMaster())
                botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "new_rpg_quest_rewarded",
                    "Quest rewarded %quest",
                    {{"%quest", ChatHelper::FormatQuest(quest)}}));
            BroadcastHelper::BroadcastQuestTurnedIn(botAI, bot, quest);
            botAI->RecordQuestRewarded(quest->GetQuestId());
            LOG_DEBUG("playerbots", "[New RPG] {} turned in quest {}", bot->GetName(), quest->GetQuestId());
        }
    }
    return true;
}

bool NewRpgBaseAction::IsWithinInteractionDist(Object* questGiver)
{
    // This is a variant of Player::CanInteractWithQuestGiver
    // that only keep the distance check
    switch (questGiver->GetTypeId())
    {
        case TYPEID_UNIT:
        {
            ObjectGuid guid = questGiver->GetGUID();
            // unit checks
            if (!guid)
                return false;

            // exist (we need look pets also for some interaction (quest/etc)
            Creature* creature = ObjectAccessor::GetCreatureOrPetOrVehicle(*bot, guid);
            if (!creature)
                return false;

            if (!creature->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
                return false;

            return true;
        }
        case TYPEID_GAMEOBJECT:
        {
            ObjectGuid guid = questGiver->GetGUID();
            if (GameObject* go = bot->GetMap()->GetGameObject(guid))
            {
                if (go->IsWithinDistInMap(bot))
                {
                    return true;
                }
            }
            return false;
        }
        default:
            break;
    }
    return false;
}

bool NewRpgBaseAction::AcceptQuest(Quest const* quest, ObjectGuid guid)
{
    WorldPacket p(CMSG_QUESTGIVER_ACCEPT_QUEST);
    uint32 unk1 = 0;
    p << guid << quest->GetQuestId() << unk1;
    p.rpos(0);
    bot->GetSession()->HandleQuestgiverAcceptQuestOpcode(p);

    // The core refuses without an answer.
    return bot->GetQuestStatus(quest->GetQuestId()) != QUEST_STATUS_NONE;
}

bool NewRpgBaseAction::TurnInQuest(Quest const* quest, ObjectGuid guid)
{
    uint32 questID = quest->GetQuestId();

    if (bot->GetQuestRewardStatus(questID))
    {
        return false;
    }

    if (!bot->CanRewardQuest(quest, false))
    {
        return false;
    }

    bot->PlayDistanceSound(621);

    WorldPacket p(CMSG_QUESTGIVER_CHOOSE_REWARD);
    p << guid << quest->GetQuestId();
    if (quest->GetRewChoiceItemsCount() <= 1)
    {
        p << 0;
        bot->GetSession()->HandleQuestgiverChooseRewardOpcode(p);
    }
    else
    {
        uint32 bestId = BestRewardIndex(quest);
        p << bestId;
        bot->GetSession()->HandleQuestgiverChooseRewardOpcode(p);
    }

    // The core refuses without an answer. A rewarded quest is no longer complete, also a repeatable one.
    return bot->GetQuestStatus(questID) != QUEST_STATUS_COMPLETE;
}

uint32 NewRpgBaseAction::BestRewardIndex(Quest const* quest)
{
    ItemIds returnIds;
    ItemUsage bestUsage = ITEM_USAGE_NONE;
    if (quest->GetRewChoiceItemsCount() <= 1)
        return 0;
    else
    {
        for (uint8 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", quest->RewardChoiceItemId[i]);
            if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE)
                bestUsage = ITEM_USAGE_EQUIP;
            else if (usage == ITEM_USAGE_BAD_EQUIP && bestUsage != ITEM_USAGE_EQUIP)
                bestUsage = usage;
            else if (usage != ITEM_USAGE_NONE && bestUsage == ITEM_USAGE_NONE)
                bestUsage = usage;
        }
        StatsWeightCalculator calc(bot);
        uint32 best = 0;
        float bestScore = 0;
        for (uint8 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", quest->RewardChoiceItemId[i]);
            if (usage == bestUsage || usage == ITEM_USAGE_REPLACE)
            {
                uint32 const itemId = quest->RewardChoiceItemId[i];
                ItemTemplate const* rewardProto = sObjectMgr->GetItemTemplate(itemId);
                uint8 rewardSlot = NULL_SLOT;
                if (rewardProto)
                    rewardSlot = botAI->FindEquipSlot(rewardProto, NULL_SLOT, true);
                float score = calc.CalculateItem(itemId, 0, rewardSlot);
                if (score > bestScore)
                {
                    bestScore = score;
                    best = i;
                }
            }
        }
        return best;
    }
}

bool NewRpgBaseAction::OrganizeQuestLog()
{
    int32 freeSlotNum = 0;

    for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
    {
        uint32 questId = bot->GetQuestSlotQuestId(i);
        if (!questId)
            freeSlotNum++;
    }

    // it's ok if we have two more free slots
    if (freeSlotNum >= 2)
        return false;

    auto dropSlot = [&](uint16 slot, Quest const* quest, QuestDropReason reason) -> bool
    {
        LOG_DEBUG("playerbots", "[New RPG] {} drop quest {}", bot->GetName(), quest->GetQuestId());
        WorldPacket packet(CMSG_QUESTLOG_REMOVE_QUEST);
        packet << (uint8)slot;
        WorldPackets::Quest::QuestLogRemoveQuest removeQuest(std::move(packet));
        removeQuest.Read();
        bot->GetSession()->HandleQuestLogRemoveQuest(removeQuest);
        if (bot->GetQuestSlotQuestId(slot) != 0)
            return false;

        if (botAI->GetMaster())
            botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                "new_rpg_quest_dropped",
                "Quest dropped %quest",
                {{"%quest", ChatHelper::FormatQuest(quest)}}));
        botAI->RecordQuestDropped(quest->GetQuestId(), reason);
        return true;
    };

    // remove quests that not worth doing or not capable of doing
    int32 dropped = 0;
    for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
    {
        uint32 questId = bot->GetQuestSlotQuestId(i);
        if (!questId)
            continue;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        bool const worthDoing = NewRpgHelpers::IsQuestWorthDoing(bot, quest);
        bool const capableDoing = NewRpgHelpers::IsQuestCapableDoing(bot, quest);
        bool const failed = bot->GetQuestStatus(questId) == QUEST_STATUS_FAILED;
        if (!worthDoing || !capableDoing || failed)
        {
            QuestDropReason const reason = !worthDoing    ? QuestDropReason::NotWorth
                                           : !capableDoing ? QuestDropReason::NotCapable
                                                           : QuestDropReason::Failed;
            if (dropSlot(i, quest, reason))
                dropped++;
        }
    }

    freeSlotNum += dropped;
    if (freeSlotNum < 2)
    {
        // Skip the scan when the quest log did not change since the last scan.
        uint64 logKey = PressureLogHashOffset;
        for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
        {
            logKey ^= bot->GetQuestSlotQuestId(i);
            logKey *= PressureLogHashPrime;
        }

        if (botAI->rpgInfo.pressureLogKey == logKey)
            return true;

        botAI->rpgInfo.pressureLogKey = logKey;
    }
    while (freeSlotNum < 2)
    {
        uint16 worstSlot = MAX_QUEST_LOG_SIZE;
        float worstDist = -1.0f;
        for (uint16 i = 0; i < MAX_QUEST_LOG_SIZE; ++i)
        {
            uint32 questId = bot->GetQuestSlotQuestId(i);
            if (!questId)
                continue;

            Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
            // Never drop sort quests (class, profession, holiday).
            if (quest->GetZoneOrSort() < 0)
                continue;

            // Use x/y only: a height lookup can load the terrain of a far grid.
            bool const complete = bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE;
            float dist = std::numeric_limits<float>::max();
            bool hasSameMapPoi = false;
            bool hasOtherMapPoi = false;
            if (QuestPOIVector const* pois = sObjectMgr->GetQuestPOIVector(questId))
            {
                for (QuestPOI const& poi : *pois)
                {
                    // A completed quest uses only its turn-in POI (ObjectiveIndex -1).
                    if (complete && poi.ObjectiveIndex != -1)
                        continue;

                    if (poi.points.empty())
                        continue;

                    if (poi.MapId != bot->GetMapId())
                    {
                        hasOtherMapPoi = true;
                        continue;
                    }

                    float dx = 0.0f, dy = 0.0f;
                    for (QuestPOIPoint const& point : poi.points)
                    {
                        dx += point.x;
                        dy += point.y;
                    }
                    dx /= float(poi.points.size());
                    dy /= float(poi.points.size());

                    hasSameMapPoi = true;
                    float const d = bot->GetDistance2d(dx, dy);
                    if (d < dist)
                        dist = d;
                }
            }

            // Drop a quest with no POI first, then a quest with POIs only on other maps.
            if (!hasSameMapPoi)
                dist = hasOtherMapPoi ? CrossMapPoiRank : std::numeric_limits<float>::max();

            if (dist > worstDist)
            {
                worstDist = dist;
                worstSlot = i;
            }
        }

        if (worstSlot == MAX_QUEST_LOG_SIZE)
            break;

        Quest const* worstQuest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(worstSlot));
        if (!dropSlot(worstSlot, worstQuest, QuestDropReason::LogFull))
            break;

        // If the bot can accept the quest again, it accepts and drops it in a loop.
        botAI->BlockQuest(worstQuest->GetQuestId(), QUEST_BLOCK_NO_PROGRESS);
        freeSlotNum++;
    }

    return true;
}

bool NewRpgBaseAction::SearchQuestGiverAndAcceptOrReward()
{
    OrganizeQuestLog();
    ObjectGuid npcOrGo = AI_VALUE(ObjectGuid, "new rpg quest giver");
    if (!npcOrGo)
        return false;

    WorldObject* object = ObjectAccessor::GetWorldObject(*bot, npcOrGo);
    if (!object)
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questGiver != npcOrGo || GetMSTimeDiffToNow(info.questGiverLastTry) > questGiverRetryGap)
    {
        info.questGiver = npcOrGo;
        info.questGiverSince = getMSTime();
    }
    info.questGiverLastTry = getMSTime();

    // Unreachable, or an offer the interaction never clears: let the status action and grinding resume.
    if (GetMSTimeDiffToNow(info.questGiverSince) > questGiverGiveUpTime)
    {
        LOG_DEBUG("playerbots", "[New RPG] {} gives up on quest giver {}", bot->GetName(), npcOrGo.ToString());
        info.ignoredQuestGivers.insert(npcOrGo);
        info.questGiver.Clear();
        return false;
    }

    if (bot->CanInteractWithQuestGiver(object))
    {
        InteractWithNpcOrGameObjectForQuest(npcOrGo);
        ForceToWait(5000);
        return true;
    }
    return MoveWorldObjectTo(npcOrGo);
}

bool NewRpgBaseAction::IsQuestAcceptableFromMenu(uint32 questId, Quest const* quest)
{
    if (botAI->IsQuestBlocked(questId))
        return false;

    return bot->GetQuestStatus(questId) == QUEST_STATUS_NONE && bot->CanTakeQuest(quest, false) &&
           bot->CanAddQuest(quest, false) && NewRpgHelpers::IsQuestWorthDoing(bot, quest) &&
           NewRpgHelpers::IsQuestCapableDoing(bot, quest);
}

bool NewRpgBaseAction::TryLootQuestGO(ObjectGuid& pursuedGO, float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() ||
        bot->GetVehicle() || bot->GetTransport())
        return false;

    // valid = spawned, selectable, holds a quest item we still need.
    // INTERACT_COND is fine — ConditionMgr already gates on quest state.
    auto isValidTarget = [&](GameObject* go) -> bool
    {
        if (!go || !go->IsInWorld() || !go->isSpawned())
            return false;
        if (!(go->GetPhaseMask() & bot->GetPhaseMask()))
            return false;
        // The loot strategy does not open an object of the other faction (LootObject::Refresh).
        if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE) || go->IsHostileTo(bot))
            return false;
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || botAI->rpgInfo.IsQuestTargetUsed(go->GetGUID()) || !CanOpenLock(bot, go))
            return false;

        // per-player quest drops via gameobject_questitem (Webwood Eggs…)
        if (GameObjectQuestItemList const* items =
                sObjectMgr->GetGameObjectQuestItemList(go->GetEntry()))
        {
            for (size_t i = 0; i < MAX_GAMEOBJECT_QUEST_ITEMS && i < items->size(); ++i)
            {
                uint32 itemId = uint32((*items)[i]);
                if (!itemId)
                    continue;
                if (bot->HasQuestForItem(itemId))
                    return true;
            }
        }

        // standard loot template (chests, fishing holes)
        if (uint32 lootId = info->GetLootId())
        {
            if (LootTemplates_Gameobject.HaveQuestLootForPlayer(lootId, bot))
                return true;
        }
        return false;
    };

    // The bot stands at the object. Returns false when the loot strategy does not open it.
    auto waitForLoot = [&]() -> bool
    {
        NewRpgInfo& info = botAI->rpgInfo;
        // After a fight, or when the bot comes back later, the time starts again.
        if (info.questLootObject != pursuedGO || GetMSTimeDiffToNow(info.questLootLast) > QUEST_LOOT_PAUSE)
        {
            info.questLootObject = pursuedGO;
            info.questLootSince = getMSTime();
        }
        info.questLootLast = getMSTime();

        if (GetMSTimeDiffToNow(info.questLootSince) < QUEST_LOOT_WAIT)
            return true;

        WorldObject* object = botAI->GetWorldObject(pursuedGO);
        float const distance = object ? bot->GetDistance(object) : -1.0f;
        float const height = object ? object->GetPositionZ() - bot->GetPositionZ() : 0.0f;
        LOG_DEBUG("playerbots", "[New RPG] {} cannot loot quest object {}: {:.1f} yards away, {:.1f} yards higher, {}, "
                  "nearest loot {}, loot target {}", bot->GetName(), pursuedGO.GetEntry(), distance, height,
                  LootObject(bot, pursuedGO).IsLootPossible(bot) ? "loot possible" : "loot not possible",
                  AI_VALUE(LootObject, "nearest loot").guid.GetEntry(),
                  AI_VALUE(LootObject, "loot target").guid.GetEntry());
        info.SetQuestTargetUsed(pursuedGO, QUEST_LOOT_FAILED_WAIT);
        info.questLootObject.Clear();
        pursuedGO.Clear();
        return false;
    };

    // 2.5y sits inside the 3.5y loot gate with headroom
    const float lootRange = 2.5f;

    // stick with the committed target — re-picking nearest every tick
    // causes zig-zag walks in dense spawn clusters
    if (pursuedGO)
    {
        GameObject* existing = botAI->GetGameObject(pursuedGO);
        if (existing && isValidTarget(existing) &&
            bot->GetDistance(existing) <= searchRange)
        {
            if (bot->GetDistance(existing) > lootRange)
            {
                if (MoveWorldObjectTo(existing->GetGUID(), lootRange))
                    return true;
                // Unreachable: un-commit and remember, so the picker
                // below tries a DIFFERENT spawn next tick instead of
                // re-committing this one forever.
                if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
                    MarkUnreachable(pursuedGO);
                pursuedGO.Clear();
                return false;
            }
            // in range — loot strategy opens it
            return waitForLoot();
        }
        pursuedGO.Clear();
    }

    GuidVector possibleGameObjects = AI_VALUE(GuidVector, "possible new rpg game objects");
    if (possibleGameObjects.empty())
        return false;

    GameObject* best = nullptr;
    float bestDist = searchRange;
    for (ObjectGuid guid : possibleGameObjects)
    {
        if (IsMarkedUnreachable(guid))
            continue;
        GameObject* go = botAI->GetGameObject(guid);
        if (!isValidTarget(go))
            continue;
        float d = bot->GetDistance(go);
        if (d >= bestDist)
            continue;
        best = go;
        bestDist = d;
    }
    if (!best)
        return false;

    // commit
    pursuedGO = best->GetGUID();

    if (bot->GetDistance(best) > lootRange)
    {
        if (MoveWorldObjectTo(best->GetGUID(), lootRange))
            return true;
        if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
            MarkUnreachable(pursuedGO);
        pursuedGO.Clear();
        return false;
    }

    // in range — consume the tick so we don't fall through to wander
    return waitForLoot();
}

bool NewRpgBaseAction::TryCastQuestSpell(float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle() ||
        bot->GetTransport() || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questSpellSearch && GetMSTimeDiffToNow(info.questSpellSearch) < QUEST_SPELL_SEARCH_INTERVAL)
        return false;

    std::unordered_set<int32> entries;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        for (int32 marker = 0; marker < QUEST_OBJECTIVES_COUNT; ++marker)
            if (quest->RequiredNpcOrGo[marker] > 0 && NewRpgHelpers::IsQuestMarkerOpen(bot, quest, marker))
                entries.insert(quest->RequiredNpcOrGo[marker]);
    }
    // Thirst Unending counts an invisible helper. Arcane Torrent has to hit a Mana Wyrm.
    if (entries.contains(NPC_MANA_TAP_COUNTER))
        entries.insert(NPC_MANA_WYRM);

    auto const getSpell = [this](Creature* c) -> uint32
    {
        for (uint32 spellId : GetQuestSpellsFor(c))
            if (bot->HasSpell(spellId) && !bot->GetSpellHistory()->HasCooldown(spellId))
                return spellId;

        return 0;
    };
    Creature* target = entries.empty() ? nullptr : FindNearestCreature(bot, searchRange, [&](Creature* c)
    {
        return IsNeededCreature(bot, c, entries) && !c->IsHostileTo(bot) && !info.IsQuestTargetUsed(c->GetGUID()) &&
               getSpell(c);
    });
    if (!target)
    {
        info.questSpellSearch = getMSTime();
        return false;
    }

    uint32 const spellId = getSpell(target);
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
        return false;

    float const reach = bot->GetSpellMaxRangeForTarget(target, spellInfo);
    float const useRange = std::max(INTERACTION_DISTANCE, std::min(reach - 2.0f, QUEST_ITEM_MAX_USE_RANGE));
    if (bot->GetDistance(target) > useRange || !bot->IsWithinLOSInMap(target))
    {
        if (MoveWorldObjectTo(target->GetGUID(), INTERACTION_DISTANCE))
            return true;

        info.SetQuestTargetUsed(target->GetGUID());
        return false;
    }

    info.SetQuestTargetUsed(target->GetGUID(), QUEST_SPELL_TARGET_WAIT);
    if (bot->isMoving())
        bot->StopMoving();

    if (bot->IsMounted())
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    if (!botAI->CastSpell(spellId, target))
        return false;

    LOG_DEBUG("playerbots", "[New RPG] {} casts {} on {} for a quest", bot->GetName(), spellId, target->GetName());
    ForceToWait(2000);
    return true;
}

// The creatures that count for an open quest when the bot talks to them.
std::unordered_set<int32> NewRpgBaseAction::GetQuestTalkEntries()
{
    std::unordered_set<int32> entries;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        for (int32 marker = 0; marker < QUEST_OBJECTIVES_COUNT; ++marker)
        {
            if (quest->RequiredNpcOrGo[marker] <= 0 || !NewRpgHelpers::IsQuestMarkerOpen(bot, quest, marker))
                continue;

            entries.insert(quest->RequiredNpcOrGo[marker]);
            auto const& creatures = NewRpgHelpers::GetTalkCreaturesForCredit(quest->RequiredNpcOrGo[marker]);
            entries.insert(creatures.begin(), creatures.end());
        }

        // A friendly creature that has the item often attacks after the talk.
        for (int32 marker = NewRpgHelpers::QUEST_MARKER_ITEM;
             marker < NewRpgHelpers::QUEST_MARKER_ITEM + QUEST_ITEM_OBJECTIVES_COUNT; ++marker)
        {
            if (!NewRpgHelpers::IsQuestMarkerOpen(bot, quest, marker))
                continue;

            auto const sources =
                QuestItemSources().equal_range(NewRpgHelpers::GetQuestMarkerItem(quest, marker));
            for (auto itr = sources.first; itr != sources.second; ++itr)
                if (itr->second > 0)
                    entries.insert(itr->second);
        }

        if (NewRpgHelpers::IsQuestMarkerOpen(bot, quest, NewRpgHelpers::QUEST_MARKER_EXPLORE))
        {
            auto const& creatures = NewRpgHelpers::GetTalkCreaturesForQuest(quest->GetQuestId());
            entries.insert(creatures.begin(), creatures.end());
        }
    }
    return entries;
}

// cmangos bots talk to each creature that has a menu and take a random option (RpgGossipTalkTrigger). Here only to a
// creature that counts for a quest, and only the options that are talk: not the vendor, the inn or a taxi.
bool NewRpgBaseAction::TryTalkToQuestCreature(float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle() ||
        bot->GetTransport() || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questTalkSearch && GetMSTimeDiffToNow(info.questTalkSearch) < QUEST_TALK_SEARCH_INTERVAL)
        return false;

    std::unordered_set<int32> const entries = GetQuestTalkEntries();
    Creature* target = entries.empty() ? nullptr : FindNearestCreature(bot, searchRange, [&](Creature* c)
    {
        return IsNeededCreature(bot, c, entries) && c->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP) && !c->IsHostileTo(bot) &&
               !info.IsQuestTargetUsed(c->GetGUID());
    });
    if (!target)
    {
        info.questTalkSearch = getMSTime();
        return false;
    }

    ObjectGuid const guid = target->GetGUID();
    if (!bot->GetNPCIfCanInteractWith(guid, UNIT_NPC_FLAG_GOSSIP))
    {
        if (bot->GetDistance(target) > INTERACTION_DISTANCE && MoveWorldObjectTo(guid, INTERACTION_DISTANCE))
            return true;

        info.SetQuestTargetUsed(guid);
        return false;
    }

    info.SetQuestTalkDone(guid);
    int32 const entry = int32(target->GetEntry());
    LOG_DEBUG("playerbots", "[New RPG] {} talks to {} for a quest", bot->GetName(), target->GetName());
    WorldPacket hello(CMSG_GOSSIP_HELLO);
    hello << guid;
    bot->GetSession()->HandleGossipHelloOpcode(hello);

    std::unordered_set<uint32> seenMenus;
    while (seenMenus.size() < QUEST_TALK_MAX_MENUS && GetQuestTalkEntries().contains(entry))
    {
        GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
        std::vector<uint32> options;
        for (auto const& [id, item] : menu.GetMenuItems())
            if (item.OptionType == GOSSIP_OPTION_GOSSIP && !item.BoxMoney && !item.IsCoded)
                options.push_back(id);

        if (options.empty() || menu.GetSenderGUID() != guid || !seenMenus.insert(menu.GetMenuId()).second)
            break;

        WorldPacket select(CMSG_GOSSIP_SELECT_OPTION);
        select << guid << menu.GetMenuId() << options[urand(0, options.size() - 1)];
        bot->GetSession()->HandleGossipSelectOptionOpcode(select);
    }
    bot->PlayerTalkClass->SendCloseGossip();
    ForceToWait(2000);
    return true;
}

// cmangos RpgSpellClickAction: click a creature. Here only one that belongs to a quest of the bot, and no vehicles.
bool NewRpgBaseAction::TryClickQuestCreature(float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle() ||
        bot->GetTransport() || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questClickSearch && GetMSTimeDiffToNow(info.questClickSearch) < QUEST_TALK_SEARCH_INTERVAL)
        return false;

    std::unordered_set<int32> entries;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        auto const& creatures = NewRpgHelpers::GetClickCreaturesForQuest(quest->GetQuestId());
        entries.insert(creatures.begin(), creatures.end());
    }

    Creature* target = entries.empty() ? nullptr : FindNearestCreature(bot, searchRange, [&](Creature* c)
    {
        return IsNeededCreature(bot, c, entries) && c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) &&
               !info.IsQuestTargetUsed(c->GetGUID());
    });
    if (!target)
    {
        info.questClickSearch = getMSTime();
        return false;
    }

    ObjectGuid const guid = target->GetGUID();
    if (bot->GetDistance(target) > INTERACTION_DISTANCE)
    {
        if (MoveWorldObjectTo(guid, INTERACTION_DISTANCE))
            return true;

        info.SetQuestTargetUsed(guid);
        return false;
    }

    info.SetQuestTalkDone(guid);
    if (bot->IsMounted())
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);

    bool const clicked = target->HandleSpellClick(bot);
    LOG_DEBUG("playerbots", "[New RPG] {} clicks {} for a quest: {}", bot->GetName(), target->GetName(),
              clicked ? "done" : "refused");
    ForceToWait(2000);
    return true;
}

// The client of a player tells the server which trigger the player walked into. A bot has to do that itself.
bool NewRpgBaseAction::TryExploreQuestPlace(Quest const* quest)
{
    if (!NewRpgHelpers::IsQuestMarkerOpen(bot, quest, NewRpgHelpers::QUEST_MARKER_EXPLORE))
        return false;

    for (AreaTrigger const* place : NewRpgHelpers::GetExplorePlaces(quest->GetQuestId()))
    {
        if (!bot->IsInAreaTriggerRadius(place))
            continue;

        WorldPacket packet(CMSG_AREATRIGGER);
        packet << place->entry;
        bot->GetSession()->HandleAreaTriggerOpcode(packet);
        LOG_DEBUG("playerbots", "[New RPG] {} explores place {} of quest {}", bot->GetName(), place->entry,
                  quest->GetQuestId());
        return true;
    }
    return false;
}

bool NewRpgBaseAction::TryBuyQuestItem(float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle() ||
        bot->GetTransport() || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questVendorSearch && GetMSTimeDiffToNow(info.questVendorSearch) < QUEST_VENDOR_SEARCH_INTERVAL)
        return false;

    // The items that the quests still need, and how many.
    std::unordered_map<uint32, uint32> missing;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        auto const status = bot->getQuestStatusMap().find(quest->GetQuestId());
        if (status == bot->getQuestStatusMap().end())
            continue;

        for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
            if (quest->RequiredItemId[i] && status->second.ItemCount[i] < quest->RequiredItemCount[i])
                missing[quest->RequiredItemId[i]] += quest->RequiredItemCount[i] - status->second.ItemCount[i];
    }
    if (missing.empty())
    {
        info.questVendorSearch = getMSTime();
        return false;
    }

    // Only for gold, and only when the bot can pay all that it needs.
    auto const getPurchases = [&](VendorItem const* sold) -> uint32
    {
        auto const need = missing.find(sold->item);
        ItemTemplate const* proto = need == missing.end() ? nullptr : sObjectMgr->GetItemTemplate(sold->item);
        if (!proto || sold->ExtendedCost)
            return 0;

        uint32 const perPurchase = std::max<uint32>(1, proto->BuyCount);
        uint32 const purchases = (need->second + perPurchase - 1) / perPurchase;
        return uint64(proto->BuyPrice) * purchases <= bot->GetMoney() ? purchases : 0;
    };
    auto const isVendor = [&](Creature* c) -> bool
    {
        if (!c->IsInWorld() || !c->IsAlive() || !c->IsVendor() || c->IsHostileTo(bot) ||
            !(c->GetPhaseMask() & bot->GetPhaseMask()) || info.IsQuestTargetUsed(c->GetGUID()))
            return false;

        VendorItemData const* items = c->GetVendorItems();
        if (!items)
            return false;

        for (uint32 slot = 0; slot < items->GetItemCount(); ++slot)
            if (VendorItem const* sold = items->GetItem(slot); sold && getPurchases(sold))
                return true;

        return false;
    };

    Creature* vendor = FindNearestCreature(bot, searchRange, isVendor);
    if (!vendor)
    {
        info.questVendorSearch = getMSTime();
        return false;
    }

    if (bot->GetDistance(vendor) > INTERACTION_DISTANCE)
    {
        if (MoveWorldObjectTo(vendor->GetGUID(), INTERACTION_DISTANCE))
            return true;

        info.SetQuestTargetUsed(vendor->GetGUID());
        return false;
    }

    info.SetQuestTargetUsed(vendor->GetGUID());
    bool bought = false;
    VendorItemData const* items = vendor->GetVendorItems();
    for (uint32 slot = 0; slot < items->GetItemCount(); ++slot)
    {
        VendorItem const* sold = items->GetItem(slot);
        uint32 const purchases = sold ? getPurchases(sold) : 0;
        if (!purchases)
            continue;

        uint32 const before = bot->GetItemCount(sold->item);
        for (uint32 i = 0; i < purchases; ++i)
            bot->BuyItemFromVendorSlot(vendor->GetGUID(), slot, sold->item, 1, NULL_BAG, NULL_SLOT);

        uint32 const count = bot->GetItemCount(sold->item) - before;
        if (count)
        {
            bought = true;
            missing.erase(sold->item);
            LOG_DEBUG("playerbots", "[New RPG] {} buys {} of quest item {} from {}", bot->GetName(), count, sold->item,
                      vendor->GetName());
        }
    }

    if (bought)
        ForceToWait(1000);

    return bought;
}

bool NewRpgBaseAction::TryUseQuestGO(ObjectGuid& pursuedGO, float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() ||
        bot->GetVehicle() || bot->GetTransport())
        return false;

    std::unordered_set<uint32> neededGoEntries;
    std::unordered_set<uint32> usedEntries;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
            continue;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;
        QuestStatusData const& qs = bot->getQuestStatusMap().at(questId);
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 entry = quest->RequiredNpcOrGo[i];
            if (entry >= 0)
                continue;
            if (qs.CreatureOrGOCount[i] >= quest->RequiredNpcOrGoCount[i])
                continue;
            neededGoEntries.insert(uint32(-entry));
        }
        std::vector<uint32> const& objects = NewRpgHelpers::GetUsedObjectsForQuest(questId);
        usedEntries.insert(objects.begin(), objects.end());
    }
    if (neededGoEntries.empty() && usedEntries.empty())
        return false;

    auto isValidTarget = [&](GameObject* go) -> bool
    {
        if (!go || !go->IsInWorld() || !go->isSpawned() || botAI->rpgInfo.IsQuestTargetUsed(go->GetGUID()))
            return false;
        if (!(go->GetPhaseMask() & bot->GetPhaseMask()))
            return false;
        if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE))
            return false;
        // TryUseQuestItem opens an object that needs a key.
        return neededGoEntries.contains(go->GetEntry()) ||
               (usedEntries.contains(go->GetEntry()) && !IsOpenedByItem(go, 0));
    };
    // The quest does not count the use of such an object, so the bot waits longer before it uses the same one again.
    auto const setUsed = [&](GameObject* go)
    {
        bool const isCounted = neededGoEntries.contains(go->GetEntry());
        botAI->rpgInfo.SetQuestTargetUsed(go->GetGUID(), isCounted ? NewRpgInfo::USED_QUEST_TARGET_WAIT : USED_OBJECT_WAIT);
    };

    // commitment first
    if (pursuedGO)
    {
        GameObject* existing = botAI->GetGameObject(pursuedGO);
        if (existing && isValidTarget(existing) &&
            bot->GetDistance(existing) <= searchRange)
        {
            if (bot->GetDistance(existing) > INTERACTION_DISTANCE)
                return MoveWorldObjectTo(existing->GetGUID(), INTERACTION_DISTANCE);
            setUsed(existing);
            existing->Use(bot);
            ForceToWait(2000);
            pursuedGO.Clear();
            return true;
        }
        pursuedGO.Clear();
    }

    GuidVector possibleGameObjects = AI_VALUE(GuidVector, "possible new rpg game objects");
    GameObject* best = nullptr;
    float bestDist = searchRange;
    for (ObjectGuid guid : possibleGameObjects)
    {
        GameObject* go = botAI->GetGameObject(guid);
        if (!isValidTarget(go))
            continue;
        float d = bot->GetDistance(go);
        if (d >= bestDist)
            continue;
        best = go;
        bestDist = d;
    }
    if (!best)
        return false;

    pursuedGO = best->GetGUID();

    if (bot->GetDistance(best) > INTERACTION_DISTANCE)
        return MoveWorldObjectTo(best->GetGUID(), INTERACTION_DISTANCE);

    setUsed(best);
    best->Use(bot);
    ForceToWait(2000);
    pursuedGO.Clear();
    return true;
}

bool NewRpgBaseAction::TryUseQuestItem(ObjectGuid& pursuedGO, ObjectGuid& pursuedTarget, float searchRange)
{
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() ||
        bot->GetVehicle() || bot->GetTransport() || botAI->IsAirborne())
        return false;

    // A move fails while the bot is busy with the last one. That says nothing about the target.
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        return false;

    NewRpgInfo& info = botAI->rpgInfo;
    bool const pursues = !pursuedGO.IsEmpty() || !pursuedTarget.IsEmpty();
    if (!pursues && info.questItemSearch && GetMSTimeDiffToNow(info.questItemSearch) < QUEST_ITEM_SEARCH_INTERVAL)
        return false;

    std::map<uint32, QuestItemNeeds> const candidates = GetUsableQuestItems(bot);
    if (candidates.empty())
        return false;

    info.questItemSearch = getMSTime();

    auto const prepare = [this]()
    {
        if (bot->isMoving())
            bot->StopMoving();

        if (bot->IsMounted())
            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    };
    // The target counts as used even when the cast fails, so the bot does not repeat it on every tick.
    auto const useItem = [&](Item* item, SpellCastTargets const& targets, ObjectGuid target)
    {
        info.SetQuestTargetUsed(target);
        prepare();
        bot->CastItemUseSpell(item, targets, 1, 0);
        ForceToWait(2000);
        return true;
    };

    for (auto const& [itemEntry, needs] : candidates)
    {
        Item* item = bot->GetItemByEntry(itemEntry);
        if (!item || bot->CanUseItem(item) != EQUIP_ERR_OK)
            continue;

        SpellInfo const* spellInfo = GetItemUseSpell(item->GetTemplate());
        if (!spellInfo || bot->GetSpellHistory()->HasCooldown(spellInfo->Id, itemEntry))
            continue;

        // The quest has creatures or objects to do, and the bot has done them.
        if (needs.entries.empty() && !needs.onlyItems)
            continue;

        // A: spell needs a focus GO (moonwell / lectern / anvil)
        if (uint32 focusId = spellInfo->RequiresSpellFocus)
        {
            auto focusRadius = [](GameObject* go) -> float
            {
                // half radius so we end up inside, not on the rim
                return std::max<float>(1.0f, float(go->GetGOInfo()->spellFocus.dist) * 0.5f);
            };
            auto isValidFocus = [&](GameObject* go) -> bool
            {
                if (!go || !go->IsInWorld() || !go->isSpawned() || info.IsQuestTargetUsed(go->GetGUID()))
                    return false;
                if (!(go->GetPhaseMask() & bot->GetPhaseMask()))
                    return false;
                if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE))
                    return false;
                GameObjectTemplate const* proto = go->GetGOInfo();
                return proto && proto->type == GAMEOBJECT_TYPE_SPELL_FOCUS && proto->spellFocus.focusId == focusId;
            };

            // commitment first
            GameObject* best = pursuedGO ? botAI->GetGameObject(pursuedGO) : nullptr;
            if (!isValidFocus(best) || bot->GetDistance(best) > searchRange)
            {
                pursuedGO.Clear();
                best = nullptr;
                float bestDist = searchRange;
                for (ObjectGuid guid : AI_VALUE(GuidVector, "possible new rpg game objects"))
                {
                    GameObject* go = botAI->GetGameObject(guid);
                    if (!isValidFocus(go))
                        continue;
                    float d = bot->GetDistance(go);
                    if (d >= bestDist)
                        continue;
                    best = go;
                    bestDist = d;
                }
            }
            if (!best)
                continue;

            float const radius = focusRadius(best);
            if (bot->GetDistance(best) > radius)
            {
                pursuedGO = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), radius))
                    return true;

                info.SetQuestTargetUsed(best->GetGUID());
                pursuedGO.Clear();
                continue;
            }

            pursuedGO.Clear();
            return useItem(item, SpellCastTargets(), best->GetGUID());
        }

        // From here on an item is only used for a creature or an object that its own quest still needs. When the quest
        // wants only items (a caged bird, an essence), the scripts and conditions of the spell name the creature.
        SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
        uint32 const targetA = effect.TargetA.GetTarget();
        uint32 const targetB = effect.TargetB.GetTarget();
        float const radius = GetQuestItemRadius(bot, spellInfo);

        // B: spell works on a creature — walk until the item can reach the required one. Some spells need it as their
        // target, others find it by themselves with the conditions of the spell.
        bool const picksUnit = spellInfo->NeedsExplicitUnitTarget();
        if (picksUnit || targetA == TARGET_UNIT_NEARBY_ENTRY)
        {
            ConditionList const* conditions = effect.ImplicitTargetConditions;
            auto isSpellTarget = [&](Creature* c) -> bool
            {
                if (!picksUnit && conditions)
                    return sConditionMgr->IsObjectMeetToConditions(c, bot, *conditions);

                if (spellInfo->Id == SPELL_AWAKEN_PEON && !c->HasAura(SPELL_PEON_SLEEP))
                    return false;

                uint32 const entry = c->GetEntry();
                return needs.entries.contains(int32(entry)) || HasSpellHitScript(entry, spellInfo->Id) ||
                       IsNamedBySpellConditions(c, spellInfo->Id);
            };
            DeathState const neededState =
                NewRpgHelpers::IsSpellForCorpse(spellInfo->Id) ? DeathState::Corpse : DeathState::Alive;
            auto isValidCreature = [&](Creature* c) -> bool
            {
                return c && c->IsInWorld() && c->getDeathState() == neededState &&
                       (c->GetPhaseMask() & bot->GetPhaseMask()) && !info.IsQuestTargetUsed(c->GetGUID()) &&
                       isSpellTarget(c);
            };

            // commitment first
            Creature* best = pursuedTarget ? botAI->GetCreature(pursuedTarget) : nullptr;
            if (!isValidCreature(best) || bot->GetDistance(best) > searchRange)
            {
                pursuedTarget.Clear();
                best = FindNearestCreature(bot, searchRange, isValidCreature, /*alsoDead*/ true);
            }
            if (!best)
                continue;

            // From a distance when the item allows it, so that a hostile creature does not attack first.
            float const reach = picksUnit ? bot->GetSpellMaxRangeForTarget(best, spellInfo) : radius;
            float const useRange = std::max(INTERACTION_DISTANCE, std::min(reach - 2.0f, QUEST_ITEM_MAX_USE_RANGE));
            if (bot->GetDistance(best) > useRange || !bot->IsWithinLOSInMap(best))
            {
                pursuedTarget = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), INTERACTION_DISTANCE))
                    return true;

                info.SetQuestTargetUsed(best->GetGUID());
                pursuedTarget.Clear();
                continue;
            }

            pursuedTarget.Clear();
            SpellCastTargets targets;
            if (picksUnit)
            {
                prepare();
                if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, best))
                    ServerFacade::instance().SetFacingTo(bot, best);

                if (!botAI->CanCastSpell(spellInfo->Id, best, false, nullptr, item))
                {
                    info.SetQuestTargetUsed(best->GetGUID());
                    continue;
                }
                targets.SetUnitTarget(best);
            }
            return useItem(item, targets, best->GetGUID());
        }

        // C: spell needs a game object — walk to the required one
        bool const picksObject = targetA == TARGET_GAMEOBJECT_TARGET || targetB == TARGET_GAMEOBJECT_TARGET;
        if (picksObject || targetA == TARGET_GAMEOBJECT_NEARBY_ENTRY || targetB == TARGET_GAMEOBJECT_NEARBY_ENTRY)
        {
            auto isValidObject = [&](GameObject* go) -> bool
            {
                if (!go || !go->IsInWorld() || !go->isSpawned() || !(go->GetPhaseMask() & bot->GetPhaseMask()) ||
                    info.IsQuestTargetUsed(go->GetGUID()) ||
                    (picksObject && go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE)))
                    return false;

                // Often a creature counts that comes out of the object, such as a prisoner in a cage.
                return needs.entries.contains(-int32(go->GetEntry())) || IsOpenedByItem(go, itemEntry);
            };

            // commitment first
            GameObject* best = pursuedGO ? botAI->GetGameObject(pursuedGO) : nullptr;
            if (!isValidObject(best) || bot->GetDistance(best) > searchRange)
            {
                pursuedGO.Clear();
                best = FindNearestObject(bot, searchRange, isValidObject);
            }
            if (!best)
                continue;

            if (bot->GetDistance(best) > INTERACTION_DISTANCE)
            {
                pursuedGO = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), INTERACTION_DISTANCE))
                    return true;

                info.SetQuestTargetUsed(best->GetGUID());
                pursuedGO.Clear();
                continue;
            }

            pursuedGO.Clear();
            SpellCastTargets targets;
            if (picksObject)
                targets.SetGOTarget(best);
            return useItem(item, targets, best->GetGUID());
        }

        // D: self / area — fire at bot's position, near a creature or an object that the quest needs. Restrict to
        // GetSrcItemId items (the single item the quest hands the bot for self-use, e.g. a potion). ItemDrop
        // entries can be kill-credit sentinels or scripted items that should never be auto-used on self.
        if (!needs.isSourceItem || info.IsQuestTargetUsed(bot->GetGUID()) ||
            (!IsHereUseTarget(targetA) && !(spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)))
            continue;

        float const hereRadius = std::min(radius, QUEST_ITEM_HERE_RADIUS);
        auto const needsCreature = [&](Creature* c) { return IsNeededCreature(bot, c, needs.entries); };
        auto const needsObject = [&](GameObject* go) { return IsNeededObject(bot, go, needs.entries); };
        if (!FindNearestCreature(bot, hereRadius, needsCreature) && !FindNearestObject(bot, hereRadius, needsObject))
            continue;

        SpellCastTargets targets;
        if (spellInfo->IsTargetingArea())
            targets.SetDst(*bot);
        else
            targets.SetUnitTarget(bot);
        return useItem(item, targets, bot->GetGUID());
    }

    return false;
}

bool NewRpgBaseAction::HasNearbyQuestMob(float range)
{
    // The caller gives the tick to the grind action. Do that only when the grind action has a target.
    // The grind action refuses some mobs that this test accepts: no experience, too high a level, an
    // elite, no line of sight, a different height. Without a grind target the bot would wait near such
    // a mob and not move again. The same in the air: there the bot does not attack (AttackAction), so it must fly on. And
    // the same in combat: when the attacker is no target, for example because it cannot die, the bot must get away.
    if (botAI->IsAirborne() || bot->IsInCombat() || !AI_VALUE(Unit*, "grind target"))
        return false;

    return NearestQuestMob(range) != nullptr;
}

bool NewRpgBaseAction::HasCreatureAboutToAttack()
{
    // In the air the bot does not attack (AttackAction), so it must fly on. The same when it already runs from a creature
    // that is too strong (AttackersValue::RunsPast).
    return !botAI->IsAirborne() && !bot->IsInCombat() &&
           GrindTargetValue::IsAboutToAttack(bot, AI_VALUE(Unit*, "grind target"));
}

Creature* NewRpgBaseAction::NearestQuestMob(float range)
{
    // kill objectives + mobs that drop required quest items
    std::unordered_set<uint32> neededCreatureEntries;
    std::unordered_set<uint32> neededItemIds;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
            continue;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;
        QuestStatusData const& qs = bot->getQuestStatusMap().at(questId);
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 entry = quest->RequiredNpcOrGo[i];
            if (entry <= 0)
                continue;
            if (qs.CreatureOrGOCount[i] >= quest->RequiredNpcOrGoCount[i])
                continue;
            neededCreatureEntries.insert(uint32(entry));
        }
        for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            if (!quest->RequiredItemCount[i])
                continue;
            if (qs.ItemCount[i] >= quest->RequiredItemCount[i])
                continue;
            if (quest->RequiredItemId[i])
                neededItemIds.insert(quest->RequiredItemId[i]);
        }
        for (uint32 const material : quest->ItemDrop)
            if (material && bot->HasQuestForItem(material))
                neededItemIds.insert(material);
        NewRpgHelpers::AddCorpseCreatures(bot, questId, neededCreatureEntries);
    }
    if (neededCreatureEntries.empty() && neededItemIds.empty())
        return nullptr;

    GuidVector possibleTargets = AI_VALUE(GuidVector, "possible targets");
    Creature* nearest = nullptr;
    float nearestDist = 0.0f;
    for (ObjectGuid guid : possibleTargets)
    {
        Creature* c = botAI->GetCreature(guid);
        if (!c || !c->IsInWorld() || !c->IsAlive() || botAI->rpgInfo.IsQuestTargetUsed(guid))
            continue;
        if (!(c->GetPhaseMask() & bot->GetPhaseMask()))
            continue;
        float const dist = bot->GetDistance(c);
        if (dist > range)
            continue;

        bool relevant = false;

        // direct kill objective, or a corpse for the item of a quest
        if (neededCreatureEntries.count(c->GetEntry()))
            relevant = true;

        // drops a required quest item — HaveQuestLootForPlayer
        // already filters by what this player still needs
        if (!relevant && !neededItemIds.empty())
        {
            CreatureTemplate const* tmpl = c->GetCreatureTemplate();
            if (tmpl && tmpl->lootid &&
                LootTemplates_Creature.HaveQuestLootForPlayer(tmpl->lootid, bot))
            {
                relevant = true;
            }
        }

        if (!relevant)
            continue;

        if (!nearest || dist < nearestDist)
        {
            nearestDist = dist;
            nearest = c;
        }
    }
    return nearest;
}

static std::vector<float> GenerateRandomWeights(int n)
{
    std::vector<float> weights(n);
    float sum = 0.0;

    for (int i = 0; i < n; ++i)
    {
        weights[i] = rand_norm();
        sum += weights[i];
    }
    for (int i = 0; i < n; ++i)
    {
        weights[i] /= sum;
    }
    return weights;
}

bool NewRpgBaseAction::AddQuestPoi(QuestPOI const& qPoi, std::vector<POIInfo>& poiInfo)
{
    if (qPoi.points.empty())
        return false;

    float dx = 0.0f, dy = 0.0f;
    std::vector<float> weights = GenerateRandomWeights(qPoi.points.size());
    for (size_t i = 0; i < qPoi.points.size(); i++)
    {
        QuestPOIPoint const& point = qPoi.points[i];
        dx += point.x * weights[i];
        dy += point.y * weights[i];
    }

    // The height is read when the bot chooses the POI: a height lookup can load the terrain of a far grid.
    if (!IsPlaceForBot(bot, qPoi.MapId, dx, dy))
        return false;

    poiInfo.push_back({{dx, dy}, qPoi.ObjectiveIndex, qPoi.MapId});
    return true;
}

bool NewRpgBaseAction::GetQuestPOIPosAndObjectiveIdx(uint32 questId, std::vector<POIInfo>& poiInfo, bool toComplete,
                                                     bool otherMaps)
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    QuestPOIVector const* poiVector = sObjectMgr->GetQuestPOIVector(questId);
    if (!poiVector)
    {
        return false;
    }

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (toComplete && status == QUEST_STATUS_COMPLETE)
    {
        for (QuestPOI const& qPoi : *poiVector)
        {
            if (!otherMaps && qPoi.MapId != bot->GetMapId())
                continue;

            // not the poi pos to reward quest
            if (qPoi.ObjectiveIndex != -1)
                continue;

            AddQuestPoi(qPoi, poiInfo);
        }

        if (poiInfo.empty())
            return false;

        return true;
    }

    if (status != QUEST_STATUS_INCOMPLETE)
        return false;

    // First the materials: at the marker of an item that is made of them, the bot can only use them.
    bool const needsMaterial = std::any_of(poiVector->begin(), poiVector->end(), [&](QuestPOI const& qPoi)
    {
        return NewRpgHelpers::IsMaterialMarker(qPoi.ObjectiveIndex) &&
               NewRpgHelpers::IsQuestMarkerOpen(bot, quest, qPoi.ObjectiveIndex);
    });

    // Get POIs to go
    std::vector<AreaTrigger const*> const& explorePlaces = NewRpgHelpers::GetExplorePlaces(questId);
    for (QuestPOI const& qPoi : *poiVector)
    {
        // The area trigger gives the exact position of a place to explore.
        if ((!otherMaps && qPoi.MapId != bot->GetMapId()) ||
            (qPoi.ObjectiveIndex == NewRpgHelpers::QUEST_MARKER_EXPLORE && !explorePlaces.empty()) ||
            NewRpgHelpers::IsMaterialMarker(qPoi.ObjectiveIndex) != needsMaterial ||
            !NewRpgHelpers::IsQuestMarkerOpen(bot, quest, qPoi.ObjectiveIndex))
            continue;

        AddQuestPoi(qPoi, poiInfo);
    }

    if (!needsMaterial && NewRpgHelpers::IsQuestMarkerOpen(bot, quest, NewRpgHelpers::QUEST_MARKER_EXPLORE))
        for (AreaTrigger const* place : explorePlaces)
            if ((otherMaps || place->map == bot->GetMapId()) && IsPlaceForBot(bot, place->map, place->x, place->y))
                poiInfo.push_back({{place->x, place->y}, NewRpgHelpers::QUEST_MARKER_EXPLORE, place->map});

    if (poiInfo.size() == 0)
    {
        // LOG_DEBUG("playerbots", "[New rpg] {}: No available poi can be found for quest {}", bot->GetName(), questId);
        return false;
    }

    return true;
}

// Resolves the destination for a quest objective. The quest_poi data has no height, and a random point of
// the polygon can be on a roof, in a building or on the hill above a cave. The spawns of the objective
// are where it exists: its creatures or gameobjects, or those that give its item. The POI says where a
// player looks, so only the spawns in its area count; spawns elsewhere count when the area has none.
// Among them the bot takes one as cmangos takes a travel point: a random spawn in the nearest distance
// band around the bot, and sometimes in a longer band. Spawns near `searched`, a spot where the bot
// found nothing, are left out. When no spawn is known, for example for an item that is made from a corpse,
// any creature in the area does: it stands where a bot can go. Without a creature the point stays and the
// function returns surfaceZ.
float NewRpgBaseAction::ResolveQuestPOIDest(Quest const* quest, int32 objectiveIdx, uint32 mapId, float& dx, float& dy,
                                            float surfaceZ, Position const* searched)
{
    if (!quest || objectiveIdx < 0)
        return surfaceZ;

    std::vector<uint32> creatureEntries;
    std::vector<uint32> goEntries;

    if (objectiveIdx == NewRpgHelpers::QUEST_MARKER_EXPLORE)
    {
        // The middle of the trigger can be in the air, or in a wall when the trigger is large.
        for (AreaTrigger const* place : NewRpgHelpers::GetExplorePlaces(quest->GetQuestId()))
        {
            if (place->map != mapId || place->x != dx || place->y != dy)
                continue;

            float const ground = GetPlaceMap(mapId)->GetHeight(dx, dy, place->z + 2.0f);
            return ground > INVALID_HEIGHT ? ground : place->z;
        }

        creatureEntries = NewRpgHelpers::GetTalkCreaturesForQuest(quest->GetQuestId());
    }
    else if (objectiveIdx < QUEST_OBJECTIVES_COUNT)
    {
        int32 const entry = quest->RequiredNpcOrGo[objectiveIdx];
        if (entry > 0)
        {
            creatureEntries = NewRpgHelpers::GetTalkCreaturesForCredit(entry);
            creatureEntries.push_back(entry);
        }
        else if (entry < 0)
            goEntries.push_back(-entry);
    }
    else if (uint32 const itemId = NewRpgHelpers::GetQuestMarkerItem(quest, objectiveIdx))
    {
        for (auto const& [entry, items] : *sObjectMgr->GetGameObjectQuestItemMap())
            if (std::find(items.begin(), items.end(), itemId) != items.end())
                goEntries.push_back(entry);

        for (auto const& [entry, items] : *sObjectMgr->GetCreatureQuestItemMap())
            if (std::find(items.begin(), items.end(), itemId) != items.end())
                creatureEntries.push_back(entry);

        auto const sources = QuestItemSources().equal_range(itemId);
        for (auto itr = sources.first; itr != sources.second; ++itr)
        {
            if (itr->second > 0)
                creatureEntries.push_back(itr->second);
            else
                goEntries.push_back(-itr->second);
        }
    }

    QuestPOIVector const* pois = sObjectMgr->GetQuestPOIVector(quest->GetQuestId());
    auto const isInArea = [&](float x, float y, float margin)
    {
        return pois && std::any_of(pois->begin(), pois->end(), [&](QuestPOI const& poi)
        {
            return poi.MapId == mapId && poi.ObjectiveIndex == objectiveIdx && IsInQuestPOIArea(poi, x, y, margin);
        });
    };

    std::vector<uint32> const& clickCreatures = NewRpgHelpers::GetClickCreaturesForQuest(quest->GetQuestId());
    creatureEntries.insert(creatureEntries.end(), clickCreatures.begin(), clickCreatures.end());

    std::vector<Position> spawns = QuestSpawnPositions(mapId, creatureEntries, goEntries);
    if (pois)
    {
        std::vector<Position> inArea;
        std::copy_if(spawns.begin(), spawns.end(), std::back_inserter(inArea), [&](Position const& spawn)
        { return isInArea(spawn.GetPositionX(), spawn.GetPositionY(), QUEST_POI_AREA_MARGIN); });

        // An invisible helper that counts for the quest can stand anywhere, for example on top of a tower.
        if (!inArea.empty() || IsHelperObjective(quest, objectiveIdx))
            spawns = std::move(inArea);
    }

    // A creature that only comes when the bot uses an object there, such as an altar.
    if (spawns.empty())
    {
        spawns = QuestSpawnPositions(mapId, {}, NewRpgHelpers::GetUsedObjectsForQuest(quest->GetQuestId()));
        std::erase_if(spawns, [&](Position const& spawn)
                      { return !isInArea(spawn.GetPositionX(), spawn.GetPositionY(), QUEST_POI_AREA_MARGIN); });
    }

    auto const isLeftOut = [&](Position const& spawn)
    {
        return (searched && spawn.GetExactDist2d(searched) <= QUEST_SPAWN_SEARCHED_RADIUS) ||
               !IsPlaceForBot(bot, mapId, spawn.GetPositionX(), spawn.GetPositionY());
    };
    std::erase_if(spawns, isLeftOut);

    // Other bots tried these and did not get there.
    auto const isNotReachable = [&](Position const& spawn)
    {
        return NewRpgHelpers::IsPlaceNotReachable(
            bot, WorldPosition(mapId, spawn.GetPositionX(), spawn.GetPositionY(), spawn.GetPositionZ()));
    };
    if (std::erase_if(spawns, isNotReachable) && spawns.empty())
        return INVALID_HEIGHT;

    // Only in the area itself. A marker with one point is an exact place, and its point stays.
    if (spawns.empty())
    {
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            if (data.mapid != mapId || !isInArea(data.posX, data.posY, 0.0f))
                continue;

            CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(data.id);
            if (creature && !creature->Movement.IsFlightAllowed())
                spawns.emplace_back(data.posX, data.posY, data.posZ);
        }

        std::erase_if(spawns, [&](Position const& spawn) { return isLeftOut(spawn) || isNotReachable(spawn); });
    }

    if (spawns.empty())
        return surfaceZ;

    std::vector<float> distances;
    for (Position const& spawn : spawns)
        distances.push_back(GetDistanceToPlace(bot, mapId, spawn.GetPositionX(), spawn.GetPositionY()));

    Position const& spawn = spawns[PickByDistance(distances)];
    dx = spawn.GetPositionX();
    dy = spawn.GetPositionY();
    return spawn.GetPositionZ();
}

// Turn-in variant: the destination is the quest ender, which can be well above the terrain, on a
// platform or in a tower.
float NewRpgBaseAction::ResolveQuestTurnInDest(uint32 questId, uint32 mapId, float& dx, float& dy, float surfaceZ)
{
    std::vector<uint32> creatureEntries;
    std::vector<uint32> goEntries;

    for (auto const& [entry, qId] : *sObjectMgr->GetCreatureQuestInvolvedRelationMap())
        if (qId == questId)
            creatureEntries.push_back(entry);

    for (auto const& [entry, qId] : *sObjectMgr->GetGOQuestInvolvedRelationMap())
        if (qId == questId)
            goEntries.push_back(entry);

    if (creatureEntries.empty() && goEntries.empty())
        return surfaceZ;

    return NearestQuestSpawnPos(mapId, creatureEntries, goEntries, dx, dy, surfaceZ);
}

// Moves the point to the matching spawn nearest to it in 2D and returns the height of that spawn. The
// range covers the error of the POI polygon. Without a spawn in range the point stays and the function
// returns surfaceZ.
float NewRpgBaseAction::NearestQuestSpawnPos(uint32 mapId, std::vector<uint32> const& creatureEntries,
                                             std::vector<uint32> const& goEntries, float& dx, float& dy,
                                             float surfaceZ)
{
    Position const point(dx, dy);
    float bestDist = 100.0f;
    float bestZ = surfaceZ;

    for (Position const& spawn : QuestSpawnPositions(mapId, creatureEntries, goEntries))
    {
        float const dist = spawn.GetExactDist2d(point);
        if (dist >= bestDist)
            continue;

        bestDist = dist;
        dx = spawn.GetPositionX();
        dy = spawn.GetPositionY();
        bestZ = spawn.GetPositionZ();
    }

    return bestZ;
}

Map* NewRpgBaseAction::GetPlaceMap(uint32 mapId) const
{
    return mapId == bot->GetMapId() ? bot->GetMap() : sMapMgr->CreateBaseMap(mapId);
}

// The top surface at the point: ground or water, or INVALID_HEIGHT or less when there is none.
float NewRpgBaseAction::GetSurfaceHeight(uint32 mapId, float x, float y) const
{
    Map* map = GetPlaceMap(mapId);
    float const surface = std::max(map->GetHeight(x, y, MAX_HEIGHT), map->GetWaterLevel(x, y));
    // Between the islands of Outland the terrain is flat at the bottom of the void.
    return surface > VOID_FLOOR_HEIGHT ? surface : INVALID_HEIGHT;
}

float NewRpgBaseAction::GetDistanceTo(WorldPosition const& pos) const
{
    return pos.GetMapId() == bot->GetMapId() ? bot->GetDistance(pos) : std::numeric_limits<float>::max();
}

// The spawn positions of the given creatures and gameobjects on a map.
std::vector<Position> NewRpgBaseAction::QuestSpawnPositions(uint32 mapId, std::vector<uint32> const& creatureEntries,
                                                            std::vector<uint32> const& goEntries) const
{
    std::vector<Position> spawns;
    // A quest item can have many sources, and every spawn in the world is compared with them.
    auto const sorted = [](std::vector<uint32> entries)
    {
        std::sort(entries.begin(), entries.end());
        return entries;
    };

    if (!creatureEntries.empty())
    {
        std::vector<uint32> const entries = sorted(creatureEntries);
        for (auto const& itr : sObjectMgr->GetAllCreatureData())
        {
            CreatureData const& data = itr.second;
            if (data.mapid == mapId && std::binary_search(entries.begin(), entries.end(), data.id))
                spawns.emplace_back(data.posX, data.posY, data.posZ);
        }
    }

    if (!goEntries.empty())
    {
        std::vector<uint32> const entries = sorted(goEntries);
        for (auto const& itr : sObjectMgr->GetAllGOData())
        {
            GameObjectData const& data = itr.second;
            if (data.mapid == mapId && std::binary_search(entries.begin(), entries.end(), data.id))
                spawns.emplace_back(data.posX, data.posY, data.posZ);
        }
    }

    return spawns;
}

size_t NewRpgBaseAction::PickQuestPoi(std::vector<POIInfo> const& poiInfo)
{
    std::vector<float> distances;
    for (POIInfo const& poi : poiInfo)
        distances.push_back(GetDistanceToPlace(bot, poi.mapId, poi.pos.x, poi.pos.y));

    return PickByDistance(distances);
}

std::vector<WorldPosition> NewRpgBaseAction::GetQuestGivers(float maxDistance)
{
    std::vector<WorldPosition> givers;
    for (WorldLocation const& location : sTravelMgr.GetValidQuestGiverLocations(bot))
    {
        WorldPosition const giver(location);
        if (giver.GetMapId() != bot->GetMapId() || (maxDistance && bot->GetExactDist2d(giver) > maxDistance) ||
            botAI->IsQuestGiverBlocked(giver) || NewRpgHelpers::IsPlaceNotReachable(bot, giver) ||
            !IsPlaceForBot(bot, giver.GetMapId(), giver.GetPositionX(), giver.GetPositionY()))
            continue;

        givers.push_back(giver);
    }

    return givers;
}

// As in cmangos, a quest giver counts as long as it has a quest for the bot. When the bot leaves without that quest, for
// example because the creature is dead, it does not come back for a while.
void NewRpgBaseAction::EndQuestGiverVisit()
{
    auto const* wander = std::get_if<NewRpgInfo::WanderNpc>(&botAI->rpgInfo.data);
    if (!wander || wander->giverPos == WorldPosition())
        return;

    std::vector<WorldPosition> const givers = GetQuestGivers();
    if (std::find(givers.begin(), givers.end(), wander->giverPos) != givers.end())
        botAI->BlockQuestGiver(wander->giverPos, QUEST_GIVER_BLOCK_VISITED);
}

WorldPosition NewRpgBaseAction::SelectRandomGrindPos(Player* bot)
{
    std::vector<WorldLocation> const& locs = sTravelMgr.GetLocsPerLevelCache(bot->GetLevel());
    float hiRange = 500.0f;
    float loRange = 2500.0f;
    if (bot->GetLevel() < 5)
    {
        hiRange /= 3;
        loRange /= 3;
    }
    std::vector<WorldLocation> lo_prepared_locs, hi_prepared_locs;

    bool inCity = false;
    if (AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId()))
    {
        if (zone->flags & AREA_FLAG_CAPITAL)
            inCity = true;
    }

    for (auto& loc : locs)
    {
        if (bot->GetMapId() != loc.GetMapId())
            continue;

        if (bot->GetExactDist(loc) > 2500.0f || NewRpgHelpers::IsPlaceNotReachable(bot, WorldPosition(loc)))
            continue;

        if (!inCity && bot->GetMap()->GetZoneId(bot->GetPhaseMask(), loc.GetPositionX(), loc.GetPositionY(),
                                                loc.GetPositionZ()) != bot->GetZoneId())
            continue;

        if (bot->GetExactDist(loc) < hiRange)
        {
            hi_prepared_locs.push_back(loc);
        }

        if (bot->GetExactDist(loc) < loRange)
        {
            lo_prepared_locs.push_back(loc);
        }
    }
    WorldPosition dest{};
    if (urand(1, 100) <= 50 && !hi_prepared_locs.empty())
    {
        uint32 idx = urand(0, hi_prepared_locs.size() - 1);
        dest = hi_prepared_locs[idx];
    }
    else if (!lo_prepared_locs.empty())
    {
        uint32 idx = urand(0, lo_prepared_locs.size() - 1);
        dest = lo_prepared_locs[idx];
    }

    if (!dest.IsValid())
        return dest;

    LOG_DEBUG("playerbots", "[New RPG] Bot {} select random grind pos Map:{} X:{} Y:{} Z:{} ({}+{} available in {})",
              bot->GetName(), dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(),
              hi_prepared_locs.size(), lo_prepared_locs.size() - hi_prepared_locs.size(), locs.size());
    return dest;
}

WorldPosition NewRpgBaseAction::SelectRandomCampPos(Player* bot)
{
    const std::vector<WorldLocation> locs = sTravelMgr.GetTravelHubs(bot);

    bool inCity = false;

    if (AreaTableEntry const* zone = sAreaTableStore.LookupEntry(bot->GetZoneId()))
    {
        if (zone->flags & AREA_FLAG_CAPITAL)
            inCity = true;
    }

    std::vector<WorldLocation> prepared_locs;
    for (auto& loc : locs)
    {
        if (bot->GetMapId() != loc.GetMapId())
            continue;

        float range = bot->GetLevel() <= 5 ? 500.0f : 2500.0f;
        if (bot->GetExactDist(loc) > range)
            continue;

        if (bot->GetExactDist(loc) < 50.0f)
            continue;

        if (!inCity && bot->GetMap()->GetZoneId(bot->GetPhaseMask(), loc.GetPositionX(), loc.GetPositionY(),
                                                loc.GetPositionZ()) != bot->GetZoneId())
            continue;

        prepared_locs.push_back(loc);
    }
    WorldPosition dest{};
    if (!prepared_locs.empty())
    {
        uint32 idx = urand(0, prepared_locs.size() - 1);
        dest = prepared_locs[idx];
    }

    if (!dest.IsValid())
        return dest;

    LOG_DEBUG("playerbots", "[New RPG] Bot {} select random inn keeper pos Map:{} X:{} Y:{} Z:{} ({} available in {})",
              bot->GetName(), dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(),
              prepared_locs.size(), locs.size());
    return dest;
}

std::vector<NewRpgInfo::CityStop> NewRpgBaseAction::SelectCityStops()
{
    using Place = TravelMgr::CityPlace;
    using Type = TravelMgr::CityPlaceType;

    std::vector<std::vector<Place> const*> cities;
    std::vector<float> distances;
    for (auto const& [zoneId, places] : sTravelMgr.GetCityPlaces(bot->GetTeamId()))
    {
        WorldPosition const& pos = places.front().pos;
        if (!IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY()))
            continue;

        cities.push_back(&places);
        distances.push_back(GetDistanceToPlace(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY()));
    }

    if (cities.empty())
        return {};

    // Each stop is one of the three nearest to the one before it, so the bot does not run through the whole city.
    constexpr size_t NEAREST = 3;
    std::vector<Place> places = *cities[PickByDistance(distances)];
    WorldPosition last(places[urand(0, places.size() - 1)].pos);
    std::vector<NewRpgInfo::CityStop> stops;
    for (Type const type : {Type::Bank, Type::Mailbox, Type::Auctioneer, Type::Other, Type::Other})
    {
        std::sort(places.begin(), places.end(), [&last](Place const& a, Place const& b)
                  { return last.GetExactDistSq(&a.pos) < last.GetExactDistSq(&b.pos); });

        std::vector<size_t> near;
        for (size_t i = 0; i < places.size() && near.size() < NEAREST; ++i)
            if (places[i].type == type && !NewRpgHelpers::IsPlaceNotReachable(bot, places[i].pos))
                near.push_back(i);

        if (near.empty())
            continue;

        size_t const picked = near[urand(0, near.size() - 1)];
        last = places[picked].pos;
        places.erase(places.begin() + picked);

        // In front of it, and not on the same spot as the other bots.
        float const angle = last.GetOrientation() + frand(-1.0f, 1.0f);
        float const distance = frand(2.5f, 4.5f);
        WorldPosition const pos(last.GetMapId(), last.GetPositionX() + distance * std::cos(angle),
                                last.GetPositionY() + distance * std::sin(angle), last.GetPositionZ(),
                                Position::NormalizeOrientation(angle + float(M_PI)));
        stops.push_back({pos, last});
    }

    std::reverse(stops.begin(), stops.end());
    return stops;
}

bool NewRpgBaseAction::SelectRandomFlightTaxiNode(uint32& flightMasterEntry, WorldPosition& flightMasterPos, std::vector<uint32>& path)
{
    TravelMgr::FlightMasterInfo const* info = sTravelMgr.GetNearestFlightMasterInfo(bot);
    if (!info)
        return false;

    std::vector<std::vector<uint32>> availablePaths = sTravelMgr.GetOptimalFlightDestinations(bot);
    if (availablePaths.empty())
        return false;

    flightMasterEntry = info->templateEntry;
    flightMasterPos = info->pos;
    path = availablePaths[urand(0, availablePaths.size() - 1)];
    LOG_DEBUG("playerbots", "[New RPG] Bot {} select random flight taxi node from:{} (node {}) to:{} ({} available)",
              bot->GetName(), flightMasterEntry, path[0], path[path.size() - 1], availablePaths.size());
    return true;
}

bool NewRpgBaseAction::RandomChangeStatus(std::vector<NewRpgStatus> candidateStatus)
{
    std::vector<NewRpgStatus> availableStatus;
    uint32 probSum = 0;
    for (NewRpgStatus status : candidateStatus)
    {
        if (sPlayerbotAIConfig.RpgStatusProbWeight[status] == 0)
            continue;

        if (CheckRpgStatusAvailable(status))
        {
            availableStatus.push_back(status);
            probSum += sPlayerbotAIConfig.RpgStatusProbWeight[status];
        }
    }
    if (availableStatus.empty() || probSum == 0)
    {
        botAI->rpgInfo.ChangeToRest();
        bot->SetStandState(UNIT_STAND_STATE_SIT);
        return true;
    }
    NewRpgStatus chosenStatus = RPG_STATUS_END;

    // The RpgStatusProbWeight lottery chooses the status.
    uint32 rand = urand(1, probSum);
    uint32 accumulate = 0;
    for (NewRpgStatus status : availableStatus)
    {
        accumulate += sPlayerbotAIConfig.RpgStatusProbWeight[status];
        if (accumulate >= rand)
        {
            chosenStatus = status;
            break;
        }
    }

    switch (chosenStatus)
    {
        case RPG_WANDER_RANDOM:
        {
            botAI->rpgInfo.ChangeToWanderRandom();
            return true;
        }
        case RPG_WANDER_NPC:
        {
            botAI->rpgInfo.ChangeToWanderNpc();
            return true;
        }
        case RPG_GO_GRIND:
        {
            WorldPosition pos = SelectRandomGrindPos(bot);
            if (pos != WorldPosition())
            {
                botAI->rpgInfo.ChangeToGoGrind(pos);
                return true;
            }
            return false;
        }
        case RPG_GO_CAMP:
        {
            WorldPosition pos = SelectRandomCampPos(bot);
            if (pos != WorldPosition())
            {
                botAI->rpgInfo.ChangeToGoCamp(pos);
                return true;
            }
            return false;
        }
        case RPG_DO_QUEST:
        {
            // As in cmangos, a quest in the nearest distance band is the usual choice. To hand in a quest
            // and to work on one count the same.
            std::vector<uint32> availableQuests;
            std::vector<float> distances;
            uint32 freeSlots = 0;
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            {
                uint32 questId = bot->GetQuestSlotQuestId(slot);
                if (!questId)
                {
                    ++freeSlots;
                    continue;
                }

                if (botAI->IsQuestBlocked(questId) || NewRpgHelpers::IsQuestTooHardForNow(bot, questId))
                    continue;

                std::vector<POIInfo> poiInfo;
                if (!GetQuestPOIPosAndObjectiveIdx(questId, poiInfo, true, true))
                    continue;

                float distance = std::numeric_limits<float>::max();
                for (POIInfo const& poi : poiInfo)
                    distance = std::min(distance, GetDistanceToPlace(bot, poi.mapId, poi.pos.x, poi.pos.y));

                availableQuests.push_back(questId);
                distances.push_back(distance);
            }

            // The quest givers in the area are on the same list, or without any choice the ones at any distance.
            std::vector<WorldPosition> givers;
            if (freeSlots >= QUEST_GIVER_FREE_SLOTS)
            {
                givers = GetQuestGivers(QUEST_GIVER_AREA_RANGE + bot->GetLevel() * QUEST_GIVER_AREA_RANGE_PER_LEVEL);
                // The list has one entry for each quest.
                std::vector<WorldPosition> const all = givers;
                std::erase_if(givers, [&all](WorldPosition const& giver)
                {
                    return std::count_if(all.begin(), all.end(), [&giver](WorldPosition const& other)
                        { return giver.GetExactDist2d(other) <= QUEST_GIVER_PLACE_RANGE; }) < QUEST_GIVER_AREA_QUESTS;
                });
            }
            if (availableQuests.empty() && givers.empty())
                givers = GetQuestGivers();

            for (WorldPosition const& giver : givers)
                distances.push_back(bot->GetExactDist2d(giver));

            if (distances.empty())
                return false;

            size_t const picked = PickByDistance(distances);
            if (picked >= availableQuests.size())
            {
                // GO_CAMP becomes WANDER_NPC at the quest giver.
                LOG_DEBUG("playerbots", "[New RPG] {} goes to a quest giver at {:.0f} yards, with {} quests to work on",
                          bot->GetName(), distances[picked], availableQuests.size());
                botAI->rpgInfo.ChangeToGoCamp(givers[picked - availableQuests.size()], /*toQuestGiver*/ true);
                return true;
            }

            Quest const* quest = sObjectMgr->GetQuestTemplate(availableQuests[picked]);
            if (!quest)
                return false;

            botAI->rpgInfo.ChangeToDoQuest(availableQuests[picked], quest);
            return true;
        }
        case RPG_TRAVEL_FLIGHT:
        {
            uint32 flightMasterEntry = 0;
            WorldPosition flightMasterPos;
            std::vector<uint32> path;
            if (SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path))
            {
                botAI->rpgInfo.ChangeToTravelFlight(flightMasterEntry, flightMasterPos, path);
                return true;
            }
            return false;
        }
        case RPG_DO_GATHER:
        {
            botAI->rpgInfo.ChangeToDoGather();
            return true;
        }
        case RPG_GO_CITY:
        {
            std::vector<NewRpgInfo::CityStop> stops = SelectCityStops();
            if (stops.empty())
                return false;

            WorldPosition const& first = stops.back().pos;
            LOG_DEBUG("playerbots", "[New RPG] {} (level {}) goes to the city on map {} at ({:.0f},{:.0f},{:.0f}), {:.0f} "
                      "yards, {} stops", bot->GetName(), bot->GetLevel(), first.GetMapId(), first.GetPositionX(),
                      first.GetPositionY(), first.GetPositionZ(), WorldPosition(bot).distance(first), stops.size());
            botAI->rpgInfo.ChangeToGoCity(std::move(stops));
            return true;
        }
        case RPG_IDLE:
        {
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }
        case RPG_REST:
        {
            botAI->rpgInfo.ChangeToRest();
            bot->SetStandState(UNIT_STAND_STATE_SIT);
            return true;
        }
        case RPG_OUTDOOR_PVP:
        {
            botAI->rpgInfo.ChangeToOutdoorPvp();
            return true;
        }
        default:
        {
            botAI->rpgInfo.ChangeToRest();
            bot->SetStandState(UNIT_STAND_STATE_SIT);
            return true;
        }
    }
    return false;
}

bool NewRpgBaseAction::CheckRpgStatusAvailable(NewRpgStatus status)
{
    switch (status)
    {
        case RPG_IDLE:
        case RPG_REST:
            return true;
        case RPG_WANDER_RANDOM:
        {
            Unit* target = AI_VALUE(Unit*, "grind target");
            return target != nullptr;
        }
        case RPG_GO_GRIND:
        {
            WorldPosition pos = SelectRandomGrindPos(bot);
            return pos != WorldPosition();
        }
        case RPG_GO_CAMP:
        {
            WorldPosition pos = SelectRandomCampPos(bot);
            return pos != WorldPosition();
        }
        case RPG_WANDER_NPC:
        {
            GuidVector possibleTargets = AI_VALUE(GuidVector, "possible new rpg targets");
            return possibleTargets.size() >= 3;
        }
        case RPG_DO_QUEST:
        {
            std::vector<uint32> availableQuests;
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            {
                uint32 questId = bot->GetQuestSlotQuestId(slot);
                if (botAI->IsQuestBlocked(questId) || NewRpgHelpers::IsQuestTooHardForNow(bot, questId))
                    continue;

                std::vector<POIInfo> poiInfo;
                if (GetQuestPOIPosAndObjectiveIdx(questId, poiInfo, true, true))
                {
                    return true;
                }
            }

            return !GetQuestGivers().empty();
        }
        case RPG_DO_GATHER:
        {
            if (!botAI->HasSkill(SKILL_HERBALISM) && !botAI->HasSkill(SKILL_MINING))
                return false;

            // No point farming with (nearly) full bags - the loot pipeline
            // can't store the harvest (see StoreLootAction).
            if (AI_VALUE(uint8, "bag space") > 80)
                return false;

            return sGatherNodeMgr.HasUsableNodes(bot);
        }
        case RPG_GO_CITY:
        {
            // cmangos ShouldTravelNamedValue "city": above level 5, and only in a part of each hour.
            constexpr uint32 CITY_LEVEL_MIN = 6;
            uint32 const lastVisit = botAI->rpgInfo.lastCityVisit;
            return bot->GetLevel() >= CITY_LEVEL_MIN && !bot->GetMap()->Instanceable() &&
                   (!lastVisit || GetMSTimeDiffToNow(lastVisit) >= HOUR * IN_MILLISECONDS) &&
                   !SelectCityStops().empty();
        }
        case RPG_TRAVEL_FLIGHT:
        {
            uint32 flightMasterEntry = 0;
            WorldPosition flightMasterPos;
            std::vector<uint32> path;
            return SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path);
        }
        case RPG_OUTDOOR_PVP:
        {
            if (!bot->IsPvP())
                return false;
            uint32 zoneId = bot->GetZoneId();
            if (zoneId == AREA_NAGRAND)
                return false;

            OutdoorPvP* outdoorPvP = sOutdoorPvPMgr->GetOutdoorPvPToZoneId(zoneId);
            return outdoorPvP != nullptr;
        }
        default:
            return false;
    }
    return false;
}
