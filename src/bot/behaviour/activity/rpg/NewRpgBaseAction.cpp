/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

#include "NewRpgBaseAction.h"
#include "BankAction.h"
#include "BotEventCounter.h"
#include "BotMovementFlags.h"
#include "BotPathGenerator.h"
#include "BroadcastHelper.h"
#include "CraftValue.h"
#include "CellImpl.h"
#include "ChatHelper.h"
#include "ConditionMgr.h"
#include "Containers.h"
#include "Creature.h"
#include "DBCStores.h"
#include "EmoteAction.h"
#include "FishValues.h"
#include "GameEventMgr.h"
#include "GameObject.h"
#include "GatherNodeMgr.h"
#include "GossipDef.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "GridTerrainData.h"
#include "GrindTargetValue.h"
#include "GuildCreateActions.h"
#include "GuildOrderMgr.h"
#include "GuildOrderValues.h"
#include "IVMapMgr.h"
#include "Item.h"
#include "ItemSourceMgr.h"
#include "ItemTemplate.h"
#include "LastMovementValue.h"
#include "LootObjectStack.h"
#include "LootStore.h"
#include "LootValues.h"
#include "Map.h"
#include "MapMgr.h"
#include "ModelIgnoreFlags.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInitArgs.h"
#include "NearestGameObjects.h"
#include "NewRpgHelpers.h"
#include "NewRpgInfo.h"
#include "PlayerMovementMgr.h"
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
#include "PlayerbotFactory.h"
#include "PlayerbotTextMgr.h"
#include "Playerbots.h"
#include "PossibleRpgTargetsValue.h"
#include "Position.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "Random.h"
#include "RandomPlayerbotMgr.h"
#include "ReputationMgr.h"
#include "ServerFacade.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "SpawnEntries.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StatsWeightCalculator.h"
#include "Timer.h"
#include "Trainer.h"
#include "TrainerAction.h"
#include "TravelMgr.h"
#include "WaypointMovementGenerator.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <numeric>
#include <optional>
#include <sstream>
#include <unordered_map>
#include <utility>

namespace
{
// A trip longer than this starts with a mount. The mount cast gets MOUNT_CAST_WAIT_MS to finish
// before the move starts, because the move interrupts it.
constexpr float MOUNT_TRIP_DISTANCE = 50.0f;
constexpr uint32 MOUNT_CAST_WAIT_MS = 3 * IN_MILLISECONDS;
constexpr uint32 MOUNT_TRY_INTERVAL = 5 * IN_MILLISECONDS;

// Nearer than this to the goal of a trip, a bot goes to a random spot beside it.
constexpr float BESIDE_DISTANCE = 100.0f;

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
// With urand(0, n) == 0 a bot chooses between its class quests only.
constexpr uint32 CLASS_QUEST_ROLL = 10;

// cmangos RequestQuestTravelTargetAction: only a bot with room for this many quests goes to a quest giver.
constexpr uint32 QUEST_GIVER_FREE_SLOTS = 5;
// With broken gear, or sick after a resurrection.
constexpr uint32 QUEST_GIVER_FREE_SLOTS_WEAK = 10;

// An area has no level below this for the bot (cmangos TravelMgr::IsLocationLevelValid).
constexpr int32 AREA_LEVEL_MIN = 6;
// Without anything to do for its quests, a bot goes this far for a new one, as in cmangos.
constexpr float QUEST_GIVER_RANGE = 10000.0f;

/// The room in the log that a bot needs before it goes to a quest giver.
uint32 GetNeededQuestSlots(bool canFightEqual)
{
    return canFightEqual ? QUEST_GIVER_FREE_SLOTS : QUEST_GIVER_FREE_SLOTS_WEAK;
}

/// How far a quest can be from the bot, as in cmangos: more for a higher level.
float GetQuestRange(Player* bot)
{
    constexpr float RANGE_BASE = 1000.0f;
    constexpr float RANGE_PER_LEVEL_SQUARE = 75.0f;
    float const level = bot->GetLevel();
    return RANGE_BASE + level * level * RANGE_PER_LEVEL_SQUARE;
}

// How long a bot waits before it uses the same altar, signal fire or crystal again.
constexpr uint32 USED_OBJECT_WAIT = MINUTE * IN_MILLISECONDS;

// The levels at which a bot goes to these continents (cmangos TravelMgr::IsLocationLevelValid).
constexpr uint32 OUTLAND_LEVEL_MIN = 58;
constexpr uint32 NORTHREND_LEVEL_MIN = 68;
// The travel manager gives this distance when there is no way to another map.
constexpr float NO_WAY_DISTANCE = 200000.0f;

/// In 2D. For a place on another map it is the way over the nearest ship, zeppelin or portal.
float GetDistanceToPlace(Player* bot, uint32 mapId, float x, float y)
{
    if (mapId == bot->GetMapId())
    {
        return bot->GetExactDist2d(x, y);
    }

    return WorldPosition(bot).fDist(WorldPosition(mapId, x, y, 0.0f));
}

/// The highest level of an area for the bot (cmangos TravelMgr::IsLocationLevelValid). With broken gear, or sick after
/// a resurrection, it goes to easier ones, and with each death in a row to a still easier one.
int32 GetAreaLevelMax(Player* bot)
{
    AiObjectContext* context = GET_PLAYERBOT_AI(bot)->GetAiObjectContext();
    int32 level = bot->GetLevel();
    if (!context->GetValue<bool>("can fight equal")->Get())
    {
        level -= 2 + int32(context->GetValue<uint32>("death count")->Get());
    }
    // As in cmangos: a healthy group goes to harder ones.
    else if (context->GetValue<bool>("can fight boss")->Get())
    {
        level += 5;
    }
    else if (context->GetValue<bool>("can fight elite")->Get())
    {
        level += 2;
    }

    return std::max(level, AREA_LEVEL_MIN);
}

/// Whether a place is in reach and not in an area for a higher level.
/// `areaId`: 0 when it is not known.
bool IsPlaceForBot(Player* bot, uint32 mapId, float x, float y, float range = 0.0f, uint32 areaId = 0)
{
    bool const isOtherMap = mapId != bot->GetMapId();
    float const distance = GetDistanceToPlace(bot, mapId, x, y);
    if (distance > (range ? range : GetQuestRange(bot)))
    {
        return false;
    }

    if (isOtherMap)
    {
        MapEntry const* map = sMapStore.LookupEntry(mapId);
        if (!map || !map->IsContinent() || distance >= NO_WAY_DISTANCE)
        {
            return false;
        }
    }

    // On another map only from the terrain: the objects there can change while the bot looks.
    if (!areaId && isOtherMap)
    {
        GridTerrainData const* terrain = sMapMgr->CreateBaseMap(mapId)->GetGridTerrainData(x, y);
        areaId = terrain ? terrain->getArea(x, y) : 0;
    }

    uint32 zoneId = 0;
    if (AreaTableEntry const* area = areaId ? sAreaTableStore.LookupEntry(areaId) : nullptr)
    {
        zoneId = area->zone ? area->zone : area->ID;
    }
    else if (!isOtherMap)
    {
        bot->GetMap()->GetZoneAndAreaId(bot->GetPhaseMask(), zoneId, areaId, x, y, MAX_HEIGHT);
    }

    if (isOtherMap)
    {
        // The start zones of the blood elves and draenei are on the map of Outland.
        uint32 const continent = GetVirtualMapForMapAndZone(mapId, zoneId);
        if ((continent == MAP_OUTLAND && bot->GetLevel() < OUTLAND_LEVEL_MIN) ||
            (continent == MAP_NORTHREND && bot->GetLevel() < NORTHREND_LEVEL_MIN))
        {
            return false;
        }
    }

    // cmangos refuses an area without a level. Then nobody could hand in a quest there.
    return sTravelMgr.GetAreaLevel(areaId) <= GetAreaLevelMax(bot);
}

/// In which band of distances is this one?
size_t GetTravelBand(float distance)
{
    return std::lower_bound(std::begin(TRAVEL_BANDS), std::end(TRAVEL_BANDS), distance) - std::begin(TRAVEL_BANDS);
}

/// Picks one of the places as cmangos does: a random one in the nearest distance band that has any, and
/// sometimes one in a longer band. Returns its index. There must be at least one place.
size_t PickByDistance(std::vector<float> const& distances, bool isNearestOnly = false)
{
    std::vector<size_t> bands[std::size(TRAVEL_BANDS) + 1];
    for (size_t i = 0; i < distances.size(); ++i)
    {
        bands[GetTravelBand(distances[i])].push_back(i);
    }

    std::vector<size_t> const* picked = nullptr;
    for (std::vector<size_t> const& band : bands)
    {
        if (band.empty())
        {
            continue;
        }

        picked = &band;
        if (isNearestOnly || urand(0, TRAVEL_LONGER_BAND_ROLL))
        {
            break;
        }
    }

    return (*picked)[urand(0, picked->size() - 1)];
}

/// The place with the lowest cost (GetTripCost), and of equal ones the nearest, or one that is hardly farther: not all
/// bots at a quest giver go for the same quest.
size_t PickByCost(std::vector<float> const& costs, std::vector<float> const& distances)
{
    constexpr float SAME = 100.0f;
    float const maxCost = *std::min_element(costs.begin(), costs.end()) + SAME;
    float nearest = std::numeric_limits<float>::max();
    for (size_t i = 0; i < costs.size(); ++i)
    {
        if (costs[i] <= maxCost)
        {
            nearest = std::min(nearest, distances[i]);
        }
    }

    std::vector<size_t> picks;
    for (size_t i = 0; i < costs.size(); ++i)
    {
        if (costs[i] <= maxCost && distances[i] <= nearest + SAME)
        {
            picks.push_back(i);
        }
    }

    return picks[urand(0, picks.size() - 1)];
}

/// In yards. Nearby the distance does not count, so there the easiest quest goes first.
float GetTripCost(float distance, int32 levels = 0)
{
    constexpr float NEARBY = 500.0f;
    // For the area and for the quest: together 600 yards, or a walk of one and a half minutes.
    constexpr float YARDS_PER_LEVEL = 300.0f;
    return std::max(distance, NEARBY) + YARDS_PER_LEVEL * float(levels);
}

/// The items that quests ask for, and the materials for them.
std::unordered_set<uint32> const& GetQuestItems()
{
    static std::unordered_set<uint32> const items = []
    {
        std::unordered_set<uint32> found;
        for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
        {
            found.insert(std::begin(quest->RequiredItemId), std::end(quest->RequiredItemId));
            found.insert(std::begin(quest->ItemDrop), std::end(quest->ItemDrop));
        }
        found.erase(0);
        return found;
    }();
    return items;
}

/// The items of quests and what drops them: creature entries, and gameobject entries as negative numbers. The quest
/// item tables do not list every source, the loot templates do. The rule is that of cmangos
/// (EntryQuestRelationMapValue): a quest item counts always, and another one (meat, a spice) only with a good chance.
/// In cmangos that is 5%, and then a bot looks for a herb in chests. A quest item can also be inside another item, such
/// as a clam.
std::unordered_multimap<uint32, int32> BuildQuestItemSources()
{
    constexpr float MIN_CHANCE = 20.0f;
    auto const isQuestItem = [](uint32 itemId)
    {
        ItemTemplate const* proto = GetQuestItems().contains(itemId) ? sObjectMgr->GetItemTemplate(itemId) : nullptr;
        return proto && proto->Class == ITEM_CLASS_QUEST;
    };

    std::unordered_multimap<uint32, uint32> insideOf;
    for (auto const& [itemId, proto] : *sObjectMgr->GetItemTemplateStore())
    {
        if (proto.HasFlag(ITEM_FLAG_HAS_LOOT))
        {
            ForEachLoot(ObjectGuid::Create<HighGuid::Item>(itemId), LOOT_CORPSE,
                        [&, container = itemId](uint32 inner, float)
                        {
                            if (isQuestItem(inner))
                            {
                                insideOf.emplace(container, inner);
                            }
                        });
        }
    }

    std::unordered_multimap<uint32, int32> sources;
    auto const addSource = [&](ObjectGuid guid, int32 entry)
    {
        ForEachLoot(guid, LOOT_CORPSE,
                    [&](uint32 itemId, float chance)
                    {
                        if (isQuestItem(itemId) || (chance > MIN_CHANCE && GetQuestItems().contains(itemId)))
                        {
                            sources.emplace(itemId, entry);
                        }

                        auto const inner = insideOf.equal_range(itemId);
                        for (auto itr = inner.first; itr != inner.second; ++itr)
                        {
                            sources.emplace(itr->second, entry);
                        }
                    });
    };

    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        addSource(ObjectGuid::Create<HighGuid::Unit>(entry, uint32(1)), int32(entry));
    }

    for (auto const& [entry, object] : *sObjectMgr->GetGameObjectTemplates())
    {
        addSource(ObjectGuid::Create<HighGuid::GameObject>(entry, uint32(1)), -int32(entry));
    }

    return sources;
}

/// Built on the first use. The loot templates do not change while the server runs.
std::unordered_multimap<uint32, int32> const& QuestItemSources()
{
    static std::unordered_multimap<uint32, int32> const sources = BuildQuestItemSources();
    return sources;
}

/// The vendors that always have an item of a quest, for gold (ItemVendorListValue of cmangos).
std::unordered_multimap<uint32, uint32> const& QuestItemVendors()
{
    static std::unordered_multimap<uint32, uint32> const vendors = []
    {
        std::unordered_multimap<uint32, uint32> found;
        for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
        {
            VendorItemData const* sold = sObjectMgr->GetNpcVendorItemList(entry);
            if (!sold)
            {
                continue;
            }

            for (VendorItem const* item : sold->m_items)
            {
                if (!item->maxcount && !item->ExtendedCost && GetQuestItems().contains(item->item))
                {
                    found.emplace(item->item, entry);
                }
            }
        }
        return found;
    }();
    return vendors;
}

/// Whether a creature attacks the bot, by its template.
bool IsHostileEntry(Player* bot, uint32 entry)
{
    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry);
    FactionTemplateEntry const* faction = creature ? sFactionTemplateStore.LookupEntry(creature->faction) : nullptr;
    return faction && faction->IsHostileTo(*bot->GetFactionTemplateEntry());
}

/// From cmangos: also with an unfriendly reputation an NPC does no business with this bot.
bool RefusesBusiness(Player* bot, uint32 entry)
{
    if (IsHostileEntry(bot, entry))
    {
        return true;
    }

    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry);
    FactionTemplateEntry const* faction = creature ? sFactionTemplateStore.LookupEntry(creature->faction) : nullptr;
    FactionEntry const* reputation = faction ? sFactionStore.LookupEntry(faction->faction) : nullptr;
    return reputation && reputation->CanHaveReputation() &&
           bot->GetReputationMgr().GetRank(reputation) <= REP_UNFRIENDLY;
}

/// Whether the bot can buy this item of a quest there, all that it needs (QuestObjectiveTravelDestination of cmangos).
bool CanBuyQuestItem(Player* bot, uint32 vendor, uint32 itemId, uint32 count)
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    if (!proto || RefusesBusiness(bot, vendor))
    {
        return false;
    }

    // A vendor sells whole stacks.
    uint32 const perPurchase = std::max<uint32>(1, proto->BuyCount);
    return uint64(proto->BuyPrice) * ((count + perPurchase - 1) / perPurchase) <= bot->GetMoney();
}

/// A place where a creature or object for a quest stands.
struct QuestSpawn
{
    WorldPosition pos;
    uint32 phaseMask;
    uint32 areaId;
    // It is only there while one of these game events runs. Empty: always.
    std::vector<uint16> events{};
};

/// Is it there now? In cmangos only an event that ran at the start of the server counts, so bots never find those who
/// take a quest of the Darkmoon Faire when it opens later.
bool IsThereNow(QuestSpawn const& spawn)
{
    return spawn.events.empty() ||
           std::ranges::any_of(spawn.events, [](uint16 eventId) { return sGameEventMgr->IsActiveEvent(eventId); });
}

/// The game events of each spawn. Those that bring it are in the upper half of the lists.
template <typename GuidLists>
std::unordered_map<ObjectGuid::LowType, std::vector<uint16>> GetEventsOfSpawns(GuidLists const& lists)
{
    std::unordered_map<ObjectGuid::LowType, std::vector<uint16>> found;
    size_t const events = sGameEventMgr->GetEventMap().size();
    for (size_t eventId = 1; eventId < events && events + eventId - 1 < lists.size(); ++eventId)
    {
        for (ObjectGuid::LowType const spawnId : lists[events + eventId - 1])
        {
            found[spawnId].push_back(uint16(eventId));
        }
    }

    return found;
}

/// Where a creature (entry) or a gameobject (-entry) spawns. Built on the first use: there are far too many spawns to
/// look at all of them for each quest. Ask IsThereNow before a bot goes there. A spawn that a game master adds counts
/// after the next start of the server.
std::vector<QuestSpawn> const& GetSpawns(int32 entry)
{
    static std::unordered_map<int32, std::vector<QuestSpawn>> const spawns = []
    {
        std::unordered_map<int32, std::vector<QuestSpawn>> found;
        auto const add = [&found](int32 spawnEntry, SpawnData const& data, uint32 spawnId, auto const& eventsOfSpawns)
        {
            auto const events = eventsOfSpawns.find(spawnId);
            found[spawnEntry].push_back({WorldPosition(data.mapid, data.posX, data.posY, data.posZ), data.phaseMask,
                                         sTravelMgr.GetSpawnArea(spawnId, spawnEntry > 0),
                                         events != eventsOfSpawns.end() ? events->second : std::vector<uint16>()});
        };

        auto const creatureEvents = GetEventsOfSpawns(sGameEventMgr->GameEventCreatureGuids);
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
        {
            for (uint32 const creature : GetPossibleSpawnEntries(data))
            {
                add(int32(creature), data, spawnId, creatureEvents);
            }
        }

        auto const objectEvents = GetEventsOfSpawns(sGameEventMgr->GameEventGameobjectGuids);
        for (auto const& [spawnId, data] : sObjectMgr->GetAllGOData())
        {
            add(-int32(data.id), data, spawnId, objectEvents);
        }

        return found;
    }();
    static std::vector<QuestSpawn> const none;
    auto const itr = spawns.find(entry);
    return itr != spawns.end() ? itr->second : none;
}

/// What a quest needs: a creature (entry) or a gameobject (-entry) for one of its objectives.
struct QuestEntry
{
    int32 objectiveIdx;
    int32 entry;
    bool isVendor;
    // cmangos does not know this place.
    bool isExtra;
    // Not in the list of enemies, also when it stands there: it is invisible without an item, or a critter (a sick
    // gazelle that the bot heals).
    bool isUnseen{false};
};

/// Is a creature of this quest missing in the list of enemies, also when it stands next to the bot?
bool IsUnseen(Quest const* quest, int32 entry)
{
    CreatureTemplate const* creature = entry > 0 ? sObjectMgr->GetCreatureTemplate(entry) : nullptr;
    return creature && (creature->type == CREATURE_TYPE_CRITTER || NewRpgHelpers::GetSightItemForQuest(quest));
}

/// The rule is that of cmangos (EntryQuestRelationMapValue). Only entries with a spawn count.
std::unordered_map<uint32, std::vector<QuestEntry>> BuildQuestEntries()
{
    std::unordered_multimap<uint32, int32> sources = QuestItemSources();
    for (auto const& [entry, items] : *sObjectMgr->GetCreatureQuestItemMap())
    {
        for (uint32 const item : items)
        {
            sources.emplace(item, int32(entry));
        }
    }

    for (auto const& [entry, items] : *sObjectMgr->GetGameObjectQuestItemMap())
    {
        for (uint32 const item : items)
        {
            sources.emplace(item, -int32(entry));
        }
    }

    std::unordered_multimap<uint32, uint32> sameCredit;
    for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
    {
        for (uint32 const other : creature.KillCredit)
        {
            if (other)
            {
                sameCredit.emplace(other, entry);
            }
        }
    }

    std::unordered_map<uint32, std::vector<QuestEntry>> quests;
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        std::vector<QuestEntry> entries;
        auto const add = [&](int32 objectiveIdx, int32 entry, bool isExtra, bool isVendor = false)
        {
            bool const isKnown = std::any_of(entries.begin(), entries.end(), [&](QuestEntry const& other)
                                             { return other.objectiveIdx == objectiveIdx && other.entry == entry; });
            if (!isKnown && !GetSpawns(entry).empty())
            {
                entries.push_back({objectiveIdx, entry, isVendor, isExtra, IsUnseen(quest, entry)});
            }
        };
        auto const addDrops = [&](int32 objectiveIdx, uint32 item, bool isExtra)
        {
            auto const drops = sources.equal_range(item);
            for (auto itr = drops.first; item && itr != drops.second; ++itr)
            {
                add(objectiveIdx, itr->second, isExtra);
            }
        };

        std::vector<int32> objectives;
        for (int32 idx = 0; idx < QUEST_OBJECTIVES_COUNT; ++idx)
        {
            int32 const entry = quest->RequiredNpcOrGo[idx];
            if (!entry)
            {
                continue;
            }

            objectives.push_back(idx);
            add(idx, entry, /*isExtra*/ false);
            if (entry > 0)
            {
                for (uint32 const creature : NewRpgHelpers::GetTalkCreaturesForCredit(entry))
                {
                    add(idx, int32(creature), /*isExtra*/ true);
                }

                // Player::KilledMonster of the core also counts these.
                auto const credits = sameCredit.equal_range(uint32(entry));
                for (auto itr = credits.first; itr != credits.second; ++itr)
                {
                    add(idx, int32(itr->second), /*isExtra*/ false);
                }
            }
        }

        for (int32 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            uint32 const item = quest->RequiredItemId[i];
            if (!item)
            {
                continue;
            }

            int32 const idx = NewRpgHelpers::QUEST_MARKER_ITEM + i;
            objectives.push_back(idx);
            addDrops(idx, item, /*isExtra*/ false);
            auto const vendors = QuestItemVendors().equal_range(item);
            for (auto itr = vendors.first; itr != vendors.second; ++itr)
            {
                add(idx, int32(itr->second), /*isExtra*/ false, /*isVendor*/ true);
            }
        }

        for (int32 i = 0; i < QUEST_SOURCE_ITEM_IDS_COUNT; ++i)
        {
            addDrops(NewRpgHelpers::QUEST_MARKER_MATERIAL + i, quest->ItemDrop[i], /*isExtra*/ true);
        }

        if (quest->HasSpecialFlag(QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT))
        {
            objectives.push_back(NewRpgHelpers::QUEST_MARKER_EXPLORE);
            for (uint32 const creature : NewRpgHelpers::GetTalkCreaturesForQuest(questId))
            {
                add(NewRpgHelpers::QUEST_MARKER_EXPLORE, int32(creature), /*isExtra*/ true);
            }
        }

        for (int32 const idx : objectives)
        {
            for (uint32 const creature : NewRpgHelpers::GetClickCreaturesForQuest(questId))
            {
                add(idx, int32(creature), /*isExtra*/ true);
            }

            // A creature that only comes when the bot uses an object, such as an altar, or an item at a summoning
            // circle. Or one that counts after the bot used the item of the quest on another creature.
            bool const hasOwn = std::any_of(entries.begin(), entries.end(),
                                            [idx](QuestEntry const& other) { return other.objectiveIdx == idx; });
            if (hasOwn)
            {
                continue;
            }

            for (int32 const target : NewRpgHelpers::GetItemTargetsForQuest(questId))
            {
                add(idx, target, /*isExtra*/ false);
            }

            for (uint32 const object : NewRpgHelpers::GetUsedObjectsForQuest(questId))
            {
                add(idx, -int32(object), /*isExtra*/ true);
            }

            for (int32 const place : NewRpgHelpers::GetItemPlacesForQuest(questId))
            {
                add(idx, place, /*isExtra*/ true);
            }
        }

        if (!entries.empty())
        {
            quests.emplace(questId, std::move(entries));
        }
    }
    return quests;
}

/// The creatures and objects of this quest.
std::vector<QuestEntry> const& GetQuestEntries(uint32 questId)
{
    static std::unordered_map<uint32, std::vector<QuestEntry>> const quests = BuildQuestEntries();
    static std::vector<QuestEntry> const none;
    auto const itr = quests.find(questId);
    return itr != quests.end() ? itr->second : none;
}

/// Must somebody wear an item of this quest to see its creature (the glasses of "Spectrecles")? A bot does not change
/// its gear for a quest.
bool NeedsGearToSee(Quest const* quest)
{
    ItemTemplate const* item = sObjectMgr->GetItemTemplate(quest->GetSrcItemId());
    return item && std::ranges::any_of(item->Spells,
                                       [](_Spell const& spell)
                                       {
                                           SpellInfo const* spellInfo = spell.SpellTrigger == ITEM_SPELLTRIGGER_ON_EQUIP
                                                                            ? sSpellMgr->GetSpellInfo(spell.SpellId)
                                                                            : nullptr;
                                           return spellInfo && NewRpgHelpers::IsSightSpell(spellInfo);
                                       });
}

/// Can somebody sell this item at the auction house? Then a bot buys it for its quest.
bool IsForSale(uint32 itemId)
{
    ItemTemplate const* item = sObjectMgr->GetItemTemplate(itemId);
    return item && item->Class != ITEM_CLASS_QUEST && item->Bonding != BIND_WHEN_PICKED_UP &&
           item->Bonding != BIND_QUEST_ITEM && item->Bonding != BIND_QUEST_ITEM1;
}

/// The quests with a part that has no place that we know: nothing in the world drops the item and nobody can sell it,
/// or the creature that counts stands nowhere. For example the quests of a battleground.
std::unordered_set<uint32> BuildQuestsWithoutPlace()
{
    std::unordered_set<uint32> quests;
    for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
    {
        std::vector<QuestEntry> const& entries = GetQuestEntries(questId);
        auto const hasPlace = [&entries](auto const& isPart)
        {
            return std::any_of(entries.begin(), entries.end(),
                               [&](QuestEntry const& entry) { return isPart(entry.objectiveIdx); });
        };
        bool isMissing = NeedsGearToSee(quest);
        for (int32 i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            isMissing |= quest->RequiredNpcOrGo[i] && !hasPlace([i](int32 idx) { return idx == i; });
        }

        // With the materials the bot makes or finds the rest.
        bool const hasMaterial = hasPlace([](int32 idx) { return NewRpgHelpers::IsMaterialMarker(idx); });
        for (int32 i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT && !hasMaterial; ++i)
        {
            uint32 const item = quest->RequiredItemId[i];
            isMissing |= item && item != quest->GetSrcItemId() && !IsForSale(item) &&
                         !hasPlace([i](int32 idx) { return idx == NewRpgHelpers::QUEST_MARKER_ITEM + i; });
        }

        if (isMissing)
        {
            quests.insert(questId);
        }
    }

    return quests;
}

/// Whether the bot can open the object, with an item that it has or with a skill. A quest item can be in a herb or an
/// ore vein. `canFindKey`: a key counts also when the bot does not have it yet.
bool CanOpenLock(Player* bot, GameObjectTemplate const* object, bool canFindKey)
{
    LockEntry const* lock = sLockStore.LookupEntry(object->GetLockId());
    if (!lock)
    {
        return true;
    }

    bool isLocked = false;
    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_ITEM)
        {
            isLocked = true;
            if (canFindKey || !lock->Index[i] || bot->HasItemCount(lock->Index[i]))
            {
                return true;
            }
        }
        else if (lock->Type[i] == LOCK_KEY_SKILL)
        {
            isLocked = true;
            uint32 const skill = SkillByLockType(LockType(lock->Index[i]));
            if (skill == SKILL_NONE || (bot->HasSkill(skill) && bot->GetSkillValue(skill) >= lock->Skill[i]))
            {
                return true;
            }
        }
    }
    return !isLocked;
}

/// QuestObjectiveTravelDestination::IsPossible of cmangos. The quest itself is checked when the bot takes it.
bool IsQuestEntryPossible(Player* bot, Quest const* quest, QuestEntry const& entry, bool canFightElite)
{
    constexpr uint32 MAX_LEVELS_ABOVE = 4;
    // Not in cmangos: a bot without the skill does not go to a herb or an ore vein.
    if (entry.entry < 0)
    {
        GameObjectTemplate const* object = sObjectMgr->GetGameObjectTemplate(uint32(-entry.entry));
        return object && CanOpenLock(bot, object, /*canFindKey*/ true);
    }

    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry.entry);
    if (!creature)
    {
        return false;
    }

    if (entry.isVendor)
    {
        // The character of a player that lives on alone buys nothing (AlwaysOnlineAlts).
        int32 const item = entry.objectiveIdx - NewRpgHelpers::QUEST_MARKER_ITEM;
        return !sRandomPlayerbotMgr.IsFreeAlt(bot) &&
               CanBuyQuestItem(bot, entry.entry, quest->RequiredItemId[item], quest->RequiredItemCount[item]);
    }

    // Only for a creature that the bot fights: the bot can talk to one of any level.
    if (!IsHostileEntry(bot, entry.entry) && entry.isExtra)
    {
        return true;
    }

    return creature->maxlevel <= bot->GetLevel() + MAX_LEVELS_ABOVE &&
           (creature->rank <= CREATURE_ELITE_NORMAL || canFightElite);
}

/// Whether the bot can get an item of its quests itself, now or later: a creature drops it, a vendor always has it, or
/// it is in an object that the bot can open.
bool HasWayToQuestItem(Player* bot, uint32 itemId)
{
    for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slot)))
        {
            for (QuestEntry const& entry : GetQuestEntries(quest->GetQuestId()))
            {
                if (NewRpgHelpers::GetQuestMarkerItem(quest, entry.objectiveIdx) != itemId)
                {
                    continue;
                }

                GameObjectTemplate const* object =
                    entry.entry < 0 ? sObjectMgr->GetGameObjectTemplate(uint32(-entry.entry)) : nullptr;
                if (object ? CanOpenLock(bot, object, /*canFindKey*/ true)
                           : !entry.isVendor || !RefusesBusiness(bot, entry.entry))
                {
                    return true;
                }
            }
        }
    }

    return false;
}

/// Whether the bot fights this creature for the quest: no vendor, and nobody to talk to or to use an item on.
bool IsPrey(Player* bot, QuestEntry const& entry)
{
    if (entry.entry < 0 || entry.isVendor || entry.isExtra || entry.isUnseen ||
        entry.objectiveIdx == NewRpgHelpers::QUEST_MARKER_EXPLORE)
    {
        return false;
    }

    // Nobody can attack these.
    constexpr uint32 NO_TARGET = UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC;
    CreatureTemplate const* creature = sObjectMgr->GetCreatureTemplate(entry.entry);
    FactionTemplateEntry const* faction = creature ? sFactionTemplateStore.LookupEntry(creature->faction) : nullptr;
    return faction && !(creature->unit_flags & NO_TARGET) && !faction->IsFriendlyTo(*bot->GetFactionTemplateEntry());
}

/// The level that a bot needs for its quest: that of the quest, or of the creatures that it fights there. Some quests
/// have a too low level of their own.
int32 GetNeededLevel(Player* bot, uint32 questId, std::vector<QuestPlace> const& places)
{
    // For each objective the easiest creature counts.
    std::unordered_map<int32, int32> preyLevels;
    for (QuestPlace const& place : places)
    {
        CreatureTemplate const* prey = place.isPrey ? sObjectMgr->GetCreatureTemplate(place.entry) : nullptr;
        int32 const level = prey ? prey->minlevel : 0;
        auto const [itr, isNew] = preyLevels.try_emplace(place.objectiveIdx, level);
        itr->second = std::min(itr->second, level);
    }

    int32 needed = bot->GetQuestLevel(sObjectMgr->GetQuestTemplate(questId));
    for (auto const& [objectiveIdx, level] : preyLevels)
    {
        needed = std::max(needed, level);
    }

    return needed;
}

/// A quest in the log that a bot can go for now.
struct QuestChoice
{
    enum Fit
    {
        FITS,
        TOO_HARD,
        GREY
    };

    uint32 questId;
    float distance;
    bool isFinished;
    Fit fit;
    // That of the area and that of the quest together.
    int32 levels;
};

/// How well a quest fits now: far too hard, grey, or good, and the level that it needs.
QuestChoice GetQuestChoice(Player* bot, uint32 questId, std::vector<QuestPlace> const& places)
{
    QuestPlace const& nearest =
        *std::min_element(places.begin(), places.end(), [](QuestPlace const& left, QuestPlace const& right)
                          { return left.distance < right.distance; });

    int32 const botLevel = bot->GetLevel();
    int32 const needed = GetNeededLevel(bot, questId, places);
    int32 const greyLevels = sWorld->getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF);
    bool const isGrey = greyLevels >= 0 && botLevel > needed + greyLevels;

    uint32 areaId = nearest.areaId;
    if (!areaId && nearest.pos.GetMapId() == bot->GetMapId())
    {
        areaId = bot->GetMap()->GetAreaId(bot->GetPhaseMask(), nearest.pos.GetPositionX(), nearest.pos.GetPositionY(),
                                          nearest.pos.GetPositionZ());
    }

    // Without a level of the area the quest tells it.
    int32 const areaLevel = sTravelMgr.GetAreaLevel(areaId);
    return {questId, nearest.distance, bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE,
            needed > botLevel ? QuestChoice::TOO_HARD
            : isGrey          ? QuestChoice::GREY
                              : QuestChoice::FITS,
            needed + (areaLevel > 0 ? areaLevel : needed)};
}

/// Not in cmangos, which only looks at the distance: a bot works from the easy areas and quests up. Each level more
/// counts as a longer way, so an easier quest goes first when it is not much farther away. Quests that are too hard or
/// grey wait for the others, also for one to hand in that is not far away. That one only counts with its distance.
/// Returns the cost of each quest that is left.
std::vector<float> PreferEasyQuests(std::vector<QuestChoice>& choices)
{
    // When only quests that are too hard or grey are open.
    constexpr float LAST_CHOICE_YARDS = 2000.0f;
    auto const lowest = [&choices](auto const& get)
    {
        int32 found = std::numeric_limits<int32>::max();
        for (QuestChoice const& choice : choices)
        {
            if (!choice.isFinished)
            {
                found = std::min(found, int32(get(choice)));
            }
        }

        return found;
    };

    int32 const bestFit = lowest([](QuestChoice const& choice) { return choice.fit; });
    std::erase_if(choices,
                  [bestFit](QuestChoice const& choice) { return !choice.isFinished && choice.fit != bestFit; });
    int32 const lowestLevels = lowest([](QuestChoice const& choice) { return choice.levels; });
    std::vector<float> costs;
    for (QuestChoice const& choice : choices)
    {
        bool const isLastChoice = !choice.isFinished && choice.fit != QuestChoice::FITS;
        costs.push_back(GetTripCost(choice.distance, choice.isFinished ? 0 : choice.levels - lowestLevels) +
                        (isLastChoice ? LAST_CHOICE_YARDS : 0.0f));
    }

    return costs;
}

// By quest: creatures (entry) and gameobjects (-entry).
using QuestNpcs = std::unordered_map<uint32, std::vector<int32>>;

/// Puts creatures and objects in one list for each quest. Objects have a negative number.
QuestNpcs MakeQuestNpcs(QuestRelations const& creatures, QuestRelations const& objects)
{
    QuestNpcs found;
    for (auto const& [entry, quest] : creatures)
    {
        found[quest].push_back(int32(entry));
    }

    for (auto const& [entry, quest] : objects)
    {
        found[quest].push_back(-int32(entry));
    }

    return found;
}

/// Who gives or takes this quest. Empty when nobody does.
std::vector<int32> const& FindQuestNpcs(QuestNpcs const& npcs, uint32 questId)
{
    static std::vector<int32> const none;
    auto const itr = npcs.find(questId);
    return itr != npcs.end() ? itr->second : none;
}

/// Those that take a finished quest.
std::vector<int32> const& GetQuestEnders(uint32 questId)
{
    static QuestNpcs const enders =
        MakeQuestNpcs(*sObjectMgr->GetCreatureQuestInvolvedRelationMap(), *sObjectMgr->GetGOQuestInvolvedRelationMap());
    return FindQuestNpcs(enders, questId);
}

/// Those that give it.
std::vector<int32> const& GetQuestStarters(uint32 questId)
{
    static QuestNpcs const starters =
        MakeQuestNpcs(*sObjectMgr->GetCreatureQuestRelationMap(), *sObjectMgr->GetGOQuestRelationMap());
    return FindQuestNpcs(starters, questId);
}

// The choice of the target for a quest item is that of cmangos (CanUseItemOn::GetQuestItemUse).
constexpr uint32 QUEST_ITEM_SEARCH_INTERVAL = 2 * IN_MILLISECONDS;
constexpr uint32 QUEST_OBJECT_SEARCH_INTERVAL = 2 * IN_MILLISECONDS;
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
// A quest object this near counts without a line of sight.
constexpr float QUEST_OBJECT_NEAR_RANGE = 60.0f;
// The way to a quest object in view. After this time, or without a way, the bot takes another one first.
constexpr uint32 QUEST_OBJECT_WAY_TIME = 2 * MINUTE * IN_MILLISECONDS;
constexpr uint32 QUEST_OBJECT_NO_WAY_WAIT = MINUTE * IN_MILLISECONDS;

constexpr int32 NPC_MANA_TAP_COUNTER = 15468;
constexpr int32 NPC_MANA_WYRM = 15274;
constexpr uint32 SPELL_AWAKEN_PEON = 19938;
constexpr uint32 SPELL_PEON_SLEEP = 17743;

/// What a quest item is still needed for.
struct QuestItemNeeds
{
    // What the quests of the item still need: creature entries, and object entries as negative numbers.
    std::unordered_set<int32> entries;
    // A quest of the item asks for items only, not for a creature or an object.
    bool onlyItems{false};
    // The quest gave this item to the bot (GetSrcItemId).
    bool isSourceItem{false};
};

/// Items that work on another creature than the one that counts for the quest.
void AddSpecialItemTargets(uint32 itemEntry, std::unordered_set<int32>& entries)
{
    switch (itemEntry)
    {
        case 17117:                 // Rat Catcher's Flute
            entries.insert(13016);  // Deeprun Rat
            break;
        case 39253:                 // Gift of the Harvester
            entries.insert(28819);  // Scarlet Miner
            break;
        case 39645:                 // Makeshift Cover
            entries.insert(28936);  // Scarlet Commander
            break;
        default:
            break;
    }
}

/// Does the bot see invisible creatures already, with the glasses or the drink of a quest?
bool SeesWithItem(Player* bot, uint32 itemEntry)
{
    SpellInfo const* spellInfo = NewRpgHelpers::GetItemUseSpell(sObjectMgr->GetItemTemplate(itemEntry));
    return spellInfo && NewRpgHelpers::IsSightSpell(spellInfo) && bot->HasAura(spellInfo->Id);
}

/// The items for its quests that the bot has with it and can use.
std::map<uint32, QuestItemNeeds> GetUsableQuestItems(Player* bot)
{
    std::map<uint32, QuestItemNeeds> items;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        {
            continue;
        }

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            continue;
        }

        QuestStatusData const& status = bot->getQuestStatusMap().at(questId);
        std::unordered_set<int32> entries;
        bool onlyItems = true;
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            if (!quest->RequiredNpcOrGo[i] || !quest->RequiredNpcOrGoCount[i])
            {
                continue;
            }

            onlyItems = false;
            if (status.CreatureOrGOCount[i] < quest->RequiredNpcOrGoCount[i])
            {
                entries.insert(quest->RequiredNpcOrGo[i]);
            }
        }

        auto const add = [&](uint32 itemEntry, bool isSourceItem)
        {
            if (!itemEntry || !bot->HasItemCount(itemEntry) || SeesWithItem(bot, itemEntry))
            {
                return;
            }

            QuestItemNeeds& needs = items[itemEntry];
            needs.entries.insert(entries.begin(), entries.end());
            if (!entries.empty())
            {
                AddSpecialItemTargets(itemEntry, needs.entries);
            }
            needs.onlyItems |= onlyItems;
            needs.isSourceItem |= isSourceItem;
        };

        add(quest->GetSrcItemId(), true);
        add(NewRpgHelpers::GetSightItemForQuest(quest), false);
        // handed out by the quest (brands, flares, nets, standards)
        for (int i = 0; i < QUEST_SOURCE_ITEM_IDS_COUNT; ++i)
        {
            add(quest->ItemDrop[i], false);
        }
    }
    return items;
}

/// How far the first effect of the spell reaches (GetScriptTargetRadius of cmangos).
float GetQuestItemRadius(Player* bot, SpellInfo const* spellInfo)
{
    constexpr float UNLIMITED = 50000.0f;
    float const castRange = spellInfo->GetMaxRange(spellInfo->IsPositive());
    SpellEffectInfo const& effect = spellInfo->Effects[EFFECT_0];
    float radius = effect.HasRadius() ? effect.CalcRadius(bot) : castRange;
    if (radius >= UNLIMITED)
    {
        radius = 200.0f;
    }
    else if (radius <= 0.0f)
    {
        radius = bot->GetVisibilityRange();
    }

    return castRange > 0.0f ? std::min(radius, castRange) : radius;
}

/// The spell needs no choice of a target, it works where the bot stands.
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

/// Is this creature there, alive, and on the list?
bool IsNeededCreature(Player* bot, Creature* creature, std::unordered_set<int32> const& entries)
{
    return creature->IsInWorld() && creature->IsAlive() && (creature->GetPhaseMask() & bot->GetPhaseMask()) &&
           entries.contains(int32(creature->GetEntry()));
}

/// Whether this item opens the lock of the object: a termite mound with a jar, a cage with its key. 0: any item.
bool IsOpenedByItem(GameObject* go, uint32 itemEntry)
{
    LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
    if (!lock)
    {
        return false;
    }

    for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
    {
        if (lock->Type[i] == LOCK_KEY_ITEM && (!itemEntry || lock->Index[i] == itemEntry))
        {
            return true;
        }
    }

    return false;
}

/// Do the conditions of the spell name this object? For example the ground where a shovel finds ore.
bool IsNamedBySpell(Player* bot, GameObject* go, SpellEffectInfo const& effect)
{
    ConditionList const* conditions = effect.ImplicitTargetConditions;
    return conditions && sConditionMgr->IsObjectMeetToConditions(go, bot, *conditions);
}

/// Is this object there, and on the list?
bool IsNeededObject(Player* bot, GameObject* go, std::unordered_set<int32> const& entries)
{
    return go->IsInWorld() && go->isSpawned() && (go->GetPhaseMask() & bot->GetPhaseMask()) &&
           entries.contains(-int32(go->GetEntry()));
}

/// Does a script of this creature wait for this spell?
bool HasSpellHitScript(uint32 creatureEntry, uint32 spellId)
{
    std::vector<uint32> const& creatures = NewRpgHelpers::GetSpellHitCreatures(spellId);
    return std::find(creatures.begin(), creatures.end(), creatureEntry) != creatures.end();
}

/// The spells of a player that a creature waits for, by its script. The scripts of the core for the Draenei Survivor
/// and for the Garments quests of the priest are in C++, the others are in the database.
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
    {
        for (SmartScriptHolder const& holder :
             sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        {
            if (holder.event.type == SMART_EVENT_SPELLHIT && holder.event.spellHit.spell)
            {
                spells.push_back(holder.event.spellHit.spell);
            }
        }
    }

    return spells;
}

/// The conditions of the spell name this creature as a target.
bool IsNamedBySpellConditions(Creature* creature, uint32 spellId)
{
    ConditionList const conditions =
        sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL, spellId);
    return std::any_of(conditions.begin(), conditions.end(),
                       [creature](Condition const* condition)
                       {
                           return condition->ConditionType == CONDITION_OBJECT_ENTRY_GUID &&
                                  !condition->NegativeCondition && condition->ConditionValue1 == TYPEID_UNIT &&
                                  condition->ConditionValue2 == creature->GetEntry();
                       });
}

/// The nearest creature that fits. `alsoDead`: dead ones count too.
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
    {
        if (accept(creature) && (!best || bot->GetDistance(creature) < bot->GetDistance(best)))
        {
            best = creature;
        }
    }

    return best;
}

/// The nearest object that fits.
template <typename Accept>
GameObject* FindNearestObject(Player* bot, float range, Accept const& accept)
{
    std::list<GameObject*> objects;
    AnyGameObjectInObjectRangeCheck check(bot, range);
    Acore::GameObjectListSearcher<AnyGameObjectInObjectRangeCheck> searcher(bot, objects, check);
    Cell::VisitObjects(bot, searcher, range);

    GameObject* best = nullptr;
    for (GameObject* go : objects)
    {
        if (accept(go) && (!best || bot->GetDistance(go) < bot->GetDistance(best)))
        {
            best = go;
        }
    }

    return best;
}

/// Dead, on its way to another place, or carried by something: it cannot do anything for a quest now
bool IsOutOfAction(Player* bot)
{
    return !bot->IsAlive() || bot->GetMovementMgr().IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle() ||
           bot->GetTransport();
}
}  // namespace

bool NewRpgHelpers::HasTaker(uint32 questId)
{
    static std::unordered_set<uint32> const quests = []
    {
        std::unordered_set<uint32> found;
        for (auto const& [id, quest] : sObjectMgr->GetQuestTemplates())
        {
            std::vector<int32> const& enders = GetQuestEnders(id);
            bool const isOnContinent = std::any_of(
                enders.begin(), enders.end(),
                [](int32 entry)
                {
                    std::vector<QuestSpawn> const& spawns = GetSpawns(entry);
                    return std::any_of(spawns.begin(), spawns.end(),
                                       [](QuestSpawn const& spawn)
                                       {
                                           MapEntry const* map = sMapStore.LookupEntry(spawn.pos.GetMapId());
                                           return map && map->IsContinent();
                                       });
                });
            if (isOnContinent)
            {
                found.insert(id);
            }
        }

        return found;
    }();
    return quests.contains(questId);
}

bool NewRpgHelpers::HasPlaceForEachPart(uint32 questId)
{
    static std::unordered_set<uint32> const quests = BuildQuestsWithoutPlace();
    return !quests.contains(questId);
}

// The core changes the map of a taxi flight on a client packet (HandleMoveSplineDoneOpcode), which a bot
// never sends. And when something stops the bot in the air, the core waits without end for a movement that is
// over. Do both here for every flight of the bot.
void NewRpgBaseAction::ContinueTaxi()
{
    if (bot->GetMovementMgr().IsBeingTeleported())
    {
        return;
    }

    if (!bot->movespline->Finalized())
    {
        return;
    }

    MotionMaster* mm = bot->GetMotionMaster();
    if (!mm || mm->GetCurrentMovementGeneratorType() != FLIGHT_MOTION_TYPE)
    {
        return;
    }

    // Check if we are at our destination.
    uint32 nextDest = bot->m_taxi.GetTaxiDestination();
    if (!nextDest)
    {
        return;
    }

    TaxiNodesEntry const* nextNode = sTaxiNodesStore.LookupEntry(nextDest);
    if (!nextNode)
    {
        return;
    }

    FlightPathMovementGenerator* flight = dynamic_cast<FlightPathMovementGenerator*>(mm->top());
    if (!flight || flight->HasArrived())
    {
        return;
    }

    // The bot stands still in the air: fly on from the last point of the flight that it passed.
    if (nextNode->map_id == bot->GetMapId())
    {
        LOG_DEBUG("playerbots", "[New RPG] {} was stopped in the air and flies on at ({:.0f},{:.0f},{:.0f}) map {}",
                  bot->GetName(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), bot->GetMapId());
        flight->Reset(bot);
        return;
    }

    LOG_DEBUG("playerbots", "[New RPG] {} continuing taxi across map boundary (next node {} on map {})", bot->GetName(),
              nextDest, nextNode->map_id);

    flight->SetCurrentNodeAfterTeleport();

    if (flight->HasArrived())
    {
        return;
    }

    TaxiPathNodeEntry const* node = flight->GetPath()[flight->GetCurrentNode()];
    flight->SkipCurrentNode();

    bot->GetMovementMgr().TeleportTo(nextNode->map_id, node->x, node->y, node->z, bot->GetOrientation(),
                                     TELE_TO_NOT_LEAVE_TAXI);
}

bool NewRpgBaseAction::MoveFarTo(WorldPosition dest, bool countRetry, bool isBeside)
{
    // Route the bot's A->B locomotion through the shared movement
    // orchestrator: it resolves the full route (navmesh for short
    // moves, travel-node graph for cross-map / long moves) and
    // dispatches the next leg.
    if (dest == WorldPosition())
    {
        return false;
    }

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
        vehicle && !bot->InBattleground() && info.GetStatus() != RPG_GO_OUTDOOR_PVP)
    {
        if (vehicle->isMoving())
        {
            return true;
        }

        LOG_DEBUG("playerbots", "[New RPG] {} gets off {}", bot->GetName(), vehicle->GetName());
        bot->ExitVehicle();
        return true;
    }

    WorldPosition& lastDest = countRetry ? info.moveFarPos : info.moveObjectPos;
    bool const newDest =
        dest.GetMapId() != lastDest.GetMapId() || dest.GetExactDist(lastDest) > NewRpgInfo::MOVE_FAR_SAME_DEST_RANGE;
    if (newDest)
    {
        lastDest = dest;
        if (countRetry)
        {
            info.moveFarRetry = 0;
            // The next spawn of the same creature is a part of the same trip, as in cmangos
            // (RefreshTravelTargetAction).
            if (!std::exchange(info.isNextSpawn, false))
            {
                info.travelExtensions = 0;
            }

            info.hadLastTry = false;
            info.moveFarSpot = WorldPosition();
            info.ClearRoute();
            if (!bot->GetGroup() && sRandomPlayerbotMgr.IsRandomBot(bot))
            {
                NewRpgHelpers::ChooseRoute(botAI, dest);
            }

            StartTripTimer();
        }
    }

    // Another move still has its commitment window (a loot approach, ForceToWait). Do not replace it.
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    // As in cmangos (MoveToTravelTargetAction): near the goal the bot goes to a random spot beside it, so that bots do
    // not stand in each other. After a failed move it takes another one.
    bool const hasSpot = isBeside && dest.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(dest) < BESIDE_DISTANCE;
    if (hasSpot && info.moveFarSpot == WorldPosition())
    {
        float const angle = frand(0.0f, 2.0f * float(M_PI));
        float const distance = INTERACTION_DISTANCE * frand(0.5f, 0.9f);
        info.moveFarSpot = WorldPosition(dest.GetMapId(), dest.GetPositionX() + std::cos(angle) * distance,
                                         dest.GetPositionY() + std::sin(angle) * distance, dest.GetPositionZ());
    }
    WorldPosition const spot = hasSpot ? info.moveFarSpot : dest;

    // Let the bot finish this part of its way, as in cmangos. The next part begins just before the end of it.
    if (!newDest && bot->isMoving())
    {
        G3D::Vector3 const end = bot->movespline->FinalDestination();
        if (botAI->GetMoveTimeLeft() > PlayerbotAI::NEXT_PART_TIME || spot.GetExactDist(end.x, end.y, end.z) < 1.0f)
        {
            return true;
        }
    }

    if (countRetry && WaitForGroup(dest))
    {
        return true;
    }

    // These are not path failures, so they do not count for the retry limit.
    float const distance = WorldPosition(bot).distance(spot);
    if (!botAI->CanMove() || BotMovementFlags::IsFloating(bot) || distance < 1.0f)
    {
        return false;
    }

    // The mount action has a low relevance and the statuses take every tick, so a bot never mounted
    // for a trip. As in cmangos, it mounts at the start of a long trip, and again on the way: after a fight, or when it
    // comes out of a house.
    if (countRetry && !bot->IsMounted() && !bot->IsInCombat() && distance > MOUNT_TRIP_DISTANCE &&
        (newDest || GetMSTimeDiffToNow(info.mountTry) >= MOUNT_TRY_INTERVAL))
    {
        info.mountTry = getMSTime();
        if (botAI->DoSpecificAction("check mount state", Event(), true))
        {
            return true;
        }
    }

    // Do not interrupt the mount cast with the move.
    if (bot->HasUnitState(UNIT_STATE_CASTING) && GetMSTimeDiffToNow(info.mountTry) < MOUNT_CAST_WAIT_MS)
    {
        return true;
    }

    EmitDebugMove("MoveFar", "travel", dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    WorldPosition const goal = countRetry ? NewRpgHelpers::GetNextGoal(botAI, dest) : dest;
    bool hasMoved = JourneyTo(goal == dest ? spot : goal);
    if (!hasMoved && countRetry && (!(goal == dest) || info.prefersFlight))
    {
        // No way to the town, or the flight did not start.
        info.ClearRoute();
        hasMoved = JourneyTo(spot);
    }

    if (hasMoved)
    {
        if (countRetry)
        {
            GiveTimeForWay(distance);
            TakeBackRetry(distance);
        }

        return true;
    }

    // On a roof or a tent beside its goal, where it landed with its mount, no walk leads down. Nor from a rock.
    if (countRetry && !bot->InBattleground() && (JumpDown(spot) || JumpOffSmallPlace()))
    {
        return true;
    }

    // No path. The status update ends the status when this passes MOVE_FAR_MAX_RETRY.
    if (countRetry)
    {
        info.moveFarSpot = WorldPosition();
        info.moveFarRetry += 2;
        info.moveFarFailDistance = distance;
        info.moveFarFailPos = WorldPosition(bot);
        info.lastFailedStep = info.lastMoveStep;
        info.lastFailedResult = info.lastMoveResult;
        info.lastFailedFlight = info.lastFlight;
    }

    return false;
}

bool NewRpgBaseAction::FindWayWithLastTry()
{
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.hadLastTry || info.moveFarPos.GetMapId() != bot->GetMapId() || bot->InBattleground() ||
        !botAI->CanMove() || BotMovementFlags::IsFloating(bot))
    {
        return false;
    }

    info.hadLastTry = true;
    if (!sPlayerbotAIConfig.GetPathSearch(bot->GetMapId()).LastTryMaxNodes)
    {
        return false;
    }

    WorldPosition const start(bot);
    WorldPosition goal = info.moveFarPos.GetSpotToUse(start, bot);
    auto const begin = std::chrono::steady_clock::now();
    std::vector<WorldPosition> const way = goal.GetPathOfLastTry(start, bot);
    float const milliseconds =
        std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - begin).count();

    // tools/missing_node_finder reads this line: a travel node helps where only this search finds a way.
    LOG_DEBUG("playerbots",
              "[Path] {} searches again ({:.0f},{:.0f},{:.0f}) -> ({:.0f},{:.0f},{:.0f}) map {}, {:.0f} "
              "yards, {:.1f} ms: {}",
              bot->GetName(), start.GetPositionX(), start.GetPositionY(), start.GetPositionZ(), goal.GetPositionX(),
              goal.GetPositionY(), goal.GetPositionZ(), bot->GetMapId(), goal.distance(start), milliseconds,
              way.empty() ? "no way" : "found");
    if (way.empty())
    {
        return false;
    }

    // The next move follows it. The time limit of the trip is for the straight line, and this way can be much longer.
    AI_VALUE(LastMovement&, "last movement").setPath(TravelPath(way), /*isWhole*/ true);
    info.moveFarRetry = 0;
    info.ClearRoute();
    if (info.IsTraveling())
    {
        info.ExtendTravel(GetTripTime(goal.getPathLength(way)));
    }

    return true;
}

uint32 NewRpgBaseAction::GetTripTime(float distance) const
{
    // cmangos TravelTarget::SetStatus: two times the travel time in a straight line, plus one wait. A cmangos trip
    // goes to another area; here a trip can be 20 yards long, and one fight or a slow tick in a city takes longer
    // than that. So a trip gets at least MIN_TRIP_TIME.
    float const travelTime = distance / bot->GetSpeed(MOVE_RUN) * IN_MILLISECONDS;
    return std::max(MIN_TRIP_TIME, uint32(2.0f * travelTime) + sPlayerbotAIConfig.MaxWaitForMove);
}

// TravelTarget::DecRetry of cmangos.
void NewRpgBaseAction::TakeBackRetry(float distance)
{
    NewRpgInfo& info = botAI->rpgInfo;
    if (!info.moveFarRetry && info.travelExtensions)
    {
        --info.travelExtensions;
    }
    else if (info.moveFarRetry && (distance < info.moveFarFailDistance ||
                                   info.moveFarFailPos.distance(WorldPosition(bot)) > sPlayerbotAIConfig.ReactDistance))
    {
        --info.moveFarRetry;
    }
}

// cmangos always takes the straight line. A way over travel nodes can be three times as long: most journeys over nodes
// that failed only ran out of time.
void NewRpgBaseAction::GiveTimeForWay(float distance)
{
    // A way through a portal has no real length.
    constexpr float MAX_RATIO = 5.0f;
    constexpr float MIN_LENGTH = 500.0f;
    NewRpgInfo& info = botAI->rpgInfo;
    TravelPath const& way = AI_VALUE(LastMovement&, "last movement").lastPath;
    // Once for each time limit: a bot that does not get on must run out of time.
    if (!info.knowsWay && info.IsTraveling() && way.UsesNodes())
    {
        info.SetWay(
            GetTripTime(std::min(way.GetLengthLeft(WorldPosition(bot)), std::max(MIN_LENGTH, distance * MAX_RATIO))));
    }
}

void NewRpgBaseAction::StartTripTimer()
{
    float const distance = botAI->rpgInfo.GetTravelLeft(WorldPosition(bot));
    botAI->rpgInfo.StartTravel(GetTripTime(distance), distance,
                               bot->GetMapId() == botAI->rpgInfo.moveFarPos.GetMapId());
}

bool NewRpgBaseAction::MoveWorldObjectTo(ObjectGuid guid, float distance, bool countRetry)
{
    WorldObject* object = botAI->GetWorldObject(guid);
    if (!object)
    {
        return false;
    }

    Map* map = bot->GetMap();
    if (!map)
    {
        return false;
    }

    // 8-angle deterministic iteration around the target. For each angle,
    // validate the candidate against the navmesh and snap it to walkable
    // ground. Reject if no valid poly within 5y XY+Z or if the snap drifts
    // the Z by >10y. First angle that passes both LOS and navmesh-snap wins.
    //
    // The filter is the ground part of the bot filter: no steep polys, water, lava or slime. The core
    // finds no path for a bot to a point on a poly that its filter excludes.
    dtNavMeshQuery const* navMeshQuery = map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    // From cmangos: not all bots on one line. Each bot has its own place in the eighth of the circle from which it
    // comes, always the same one, or it would walk around the object.
    constexpr float EIGHTH = static_cast<float>(M_PI) / 4.0f;
    uint32 const seed = bot->GetGUID().GetCounter() * 2654435761u + object->GetGUID().GetCounter();
    float const part = (seed >> 16) % 100 / 100.0f;
    float const baseAngle = std::floor(object->GetAngle(bot) / EIGHTH) * EIGHTH + part * EIGHTH;

    // Place the approach ring INSIDE the requested range, not on its edge.
    // Landing the bot at exactly `distance` leaves it at the very limit of
    // interaction/loot range (any drift and it's out) and pushes the ring
    // onto ground farther from the object — more likely a slope edge or by
    // a wall. Pulling it ~2y inward keeps the bot comfortably in range and
    // on ground nearer where the object actually stands (so, walkable),
    // while staying clear of the object's own footprint.
    float const ringDist = std::max({distance - 2.0f + (part - 0.5f), 2.5f, LootObject::GetPlaceDistance(object)});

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

        for (float step = 0.0f; step < 2.0f * static_cast<float>(M_PI); step += static_cast<float>(M_PI) / 4.0f)
        {
            float const angle = baseAngle + step;
            float x = object->GetPositionX() + std::cos(angle) * ringDist;
            float y = object->GetPositionY() + std::sin(angle) * ringDist;
            float z = object->GetPositionZ();

            // LOS check at eye height (preference passes only).
            if (requireLos && !bot->IsWithinLOS(x, y, z + bot->GetCollisionHeight()))
            {
                continue;
            }

            // Navmesh-snap validation (cmangos ClosestCorrectPoint port).
            if (navMeshQuery)
            {
                dtQueryFilter filter;
                filter.setIncludeFlags(includeFlags);
                filter.setExcludeFlags(excludeFlags);

                float const point[VERTEX_SIZE] = {y, z, x};
                float const extents[VERTEX_SIZE] = {5.0f, 5.0f, 5.0f};
                float closest[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};
                dtPolyRef polyRef = INVALID_POLYREF;

                if (!dtStatusSucceed(navMeshQuery->findNearestPoly(point, extents, &filter, &polyRef, closest)) ||
                    polyRef == INVALID_POLYREF)
                {
                    continue;
                }

                float const snappedZ = closest[1];
                if (std::fabs(snappedZ - z) > 10.0f)
                {
                    continue;
                }

                x = closest[2];
                y = closest[0];
                z = snappedZ;

                // The snap can move the point away from the object. Use the next angle when the point
                // is out of the requested range.
                if (object->GetExactDist2d(x, y) > distance + bot->GetObjectSize())
                {
                    continue;
                }
            }

            // Near the object, check that the bot can walk to the point: a point on a roof, a branch or
            // the other side of a wall is on the navmesh but not reachable. Farther away the path is
            // only partial, and the route decides. A bot that moves already has its point.
            if (botAI->GetMoveTimeLeft() <= PlayerbotAI::NEXT_PART_TIME &&
                bot->GetExactDist(x, y, z) < APPROACH_CHECK_RANGE)
            {
                PathGenerator probe(bot);
                probe.CalculatePath(x, y, z, false);
                PathType const type = probe.GetPathType();
                G3D::Vector3 const& end = probe.GetActualEndPosition();
                float const endGap = std::fabs(end.x - x) + std::fabs(end.y - y) + std::fabs(end.z - z);
                if ((type & (PATHFIND_NOPATH | PATHFIND_SHORT)) || type == PATHFIND_BLANK ||
                    endGap > APPROACH_REACH_TOLERANCE)
                {
                    continue;
                }
            }

            return MoveFarTo(WorldPosition(object->GetMapId(), x, y, z), countRetry);
        }
    }

    // Under water there is no ground to walk to. The bot swims to the object itself.
    G3D::Vector3 const inWater = BotPathGenerator::RaiseToSeaFloor(
        bot, G3D::Vector3(object->GetPositionX(), object->GetPositionY(), object->GetPositionZ()));
    if (map->IsInWater(bot->GetPhaseMask(), inWater.x, inWater.y, inWater.z, bot->GetCollisionHeight()))
    {
        return MoveFarTo(WorldPosition(object->GetMapId(), inWater.x, inWater.y, inWater.z), countRetry);
    }

    return false;
}

bool NewRpgBaseAction::MoveRandomNear(float moveStep, MovementPriority priority, WorldObject*)
{
    return !IsWaitingForLastMove(priority) && WalkAtRandom(moveStep, bot->GetOrientation(), float(M_PI));
}

bool NewRpgBaseAction::RoamNear(WorldPosition const& place, float range, float moveStep)
{
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    // Without the pause at the end of a walk it runs in a zigzag. The pause is a part of what the bot does here: an
    // action of a lower relevance has to wait.
    NewRpgInfo& info = botAI->rpgInfo;
    if (botAI->GetMoveTimeLeft() || GetMSTimeDiffToNow(info.roamStart) < info.roamTime)
    {
        return true;
    }

    // As in cmangos it gets off at its goal ("travel target working"). The mount action never gets a turn here.
    if (bot->IsMounted() && botAI->DoSpecificAction("check mount state", Event(), true))
    {
        return true;
    }

    // Not straight back to where it came from, and not far away from the place.
    constexpr float MAX_TURN = 2.0f * float(M_PI) / 3.0f;
    constexpr float MAX_TURN_TO_PLACE = float(M_PI) / 3.0f;
    constexpr float MAX_WAY_BACK = 200.0f;
    float const distance = place.GetMapId() == bot->GetMapId() ? bot->GetExactDist2d(&place) : 0.0f;
    bool const goesBack = distance > range && distance < MAX_WAY_BACK;
    if (!WalkAtRandom(moveStep, goesBack ? bot->GetAngle(&place) : bot->GetOrientation(),
                      goesBack ? MAX_TURN_TO_PLACE : MAX_TURN))
    {
        return false;
    }

    info.roamStart = getMSTime();
    info.roamTime = botAI->GetMoveTimeLeft() + urand(1, 3) * IN_MILLISECONDS;
    return true;
}

bool NewRpgBaseAction::WalkAtRandom(float moveStep, float direction, float maxTurn)
{
    // No ground move while the bot is on a taxi.
    if (bot->IsInFlight())
    {
        return false;
    }

    Map* map = bot->GetMap();
    const float x = bot->GetPositionX();
    const float y = bot->GetPositionY();
    const float z = bot->GetPositionZ();
    // Below the surface the water has no navmesh. There the bot swims in a straight line.
    bool const isInWater = botAI->TouchesWater();
    uint32 const acceptMask = RELAXED_PATH_ACCEPT_MASK | (isInWater ? PATHFIND_NOT_USING_PATH : 0);
    // Retry random samples so one bad roll doesn't lock the bot in place. The last ones go in any direction.
    constexpr int ATTEMPTS = 8;
    constexpr int ATTEMPTS_AHEAD = 5;
    for (int attempt = 0; attempt < ATTEMPTS; ++attempt)
    {
        float distance = (0.4f + rand_norm() * 0.6f) * moveStep;
        float const turn = attempt < ATTEMPTS_AHEAD ? maxTurn : float(M_PI);
        float const angle = direction + frand(-turn, turn);
        float dx = x + distance * cos(angle);
        float dy = y + distance * sin(angle);
        float dz = z;

        PathResult path = GeneratePath(dx, dy, dz, acceptMask, /*forceDestination=*/false);

        if (!path.reachable)
        {
            continue;
        }

        // A bot that stands in an object, such as a cage or an effigy, collides with it in every direction. Then the
        // way on the navmesh is enough.
        bool const isLastAttempt = attempt + 1 == ATTEMPTS;
        if (isLastAttempt)
        {
            dx = path.actualEnd.x;
            dy = path.actualEnd.y;
            dz = path.actualEnd.z;
        }
        else if (!map->CanReachPositionAndGetValidCoords(bot, dx, dy, dz))
        {
            continue;
        }

        // A bot in the water looks around in the water, as in cmangos. On land it stays out of it. The deep sea is
        // never a goal: a swimmer gets tired there and dies.
        LiquidData const liquid = map->GetLiquidData(bot->GetPhaseMask(), dx, dy, dz, bot->GetCollisionHeight(), {});
        if ((liquid.Status & MAP_LIQUID_STATUS_SWIMMING) && (!isInWater || (liquid.Flags & MAP_LIQUID_TYPE_DARK_WATER)))
        {
            continue;
        }

        // Reject samples whose straight-line passes through visual
        // obstacles (trees, models) that aren't in the navmesh. The
        // smooth-path step can otherwise interpolate a waypoint inside
        // a tree, making the bot visibly walk through it.
        if (!isLastAttempt && !bot->IsWithinLOS(dx, dy, dz))
        {
            continue;
        }

        // Hand the validated nearby destination to the shared
        // orchestrator, which resolves the short move via navmesh.
        bool moved = JourneyTo(bot->GetMapId(), dx, dy, dz);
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
    {
        return false;
    }

    botAI->RemoveShapeshift();
    bot->GetSession()->SendLearnNewTaxiNode(flightMaster);

    if (!botAI->StartTaxi(taxiNodes, flightMaster))
    {
        LOG_DEBUG("playerbots", "[New RPG] Bot {} flight ({} nodes, {} to {}) failed", bot->GetName(), taxiNodes.size(),
                  taxiNodes.front(), taxiNodes.back());
        return false;
    }

    sBotEventCounter.Add(bot, BotEvent::FLIGHT_MASTER);
    LOG_DEBUG("playerbots", "[New RPG] Bot {} taking flight ({} nodes, {} to {})", bot->GetName(), taxiNodes.size(),
              taxiNodes.front(), taxiNodes.back());
    EmitDebugMove("TravelPlan:flight", "taxi", flightMaster->GetPositionX(), flightMaster->GetPositionY(),
                  flightMaster->GetPositionZ());
    return true;
}

// The bot turns to the object and selects it, as QuestAction::ProcessQuests does. The core does not turn
// a unit that moves, so the bot stops first.
void NewRpgBaseAction::TurnToObject(WorldObject* object)
{
    if (bot->isMoving())
    {
        bot->StopMoving();
    }

    if (!bot->HasInArc(CAST_ANGLE_IN_FRONT, object))
    {
        bot->SetFacingToObject(object);
    }

    bot->SetSelection(object->GetGUID());
}

// @TODO: Fix redundant code
// Quest related method refer to TalkToQuestGiverAction.h
// The core lets them talk from 8 yards, middle to middle. A bot that stopped there stood too far away.
bool NewRpgBaseAction::WalksNearerTo(WorldObject const* object) const
{
    constexpr float TALK_DISTANCE = 4.0f;
    constexpr float MIN_GAIN = 0.5f;
    float const distance = bot->GetExactDist2d(object);
    if (!bot->isMoving() || bot->movespline->Finalized() || distance <= TALK_DISTANCE)
    {
        return false;
    }

    G3D::Vector3 const end = bot->movespline->FinalDestination();
    return object->GetExactDist2d(end.x, end.y) + MIN_GAIN < distance;
}

bool NewRpgBaseAction::InteractWithNpcOrGameObjectForQuest(ObjectGuid guid)
{
    WorldObject* object = ObjectAccessor::GetWorldObject(*bot, guid);
    if (!object || !bot->CanInteractWithQuestGiver(object))
    {
        return false;
    }

    TurnToObject(object);

    bot->PrepareQuestMenu(guid);
    QuestMenu const& menu = bot->PlayerTalkClass->GetQuestMenu();
    if (menu.Empty())
    {
        return true;
    }

    for (uint8 idx = 0; idx < menu.GetMenuItemCount(); idx++)
    {
        QuestMenuItem const& item = menu.GetItem(idx);
        Quest const* quest = sObjectMgr->GetQuestTemplate(item.QuestId);
        if (!quest)
        {
            continue;
        }

        if (NewRpgHelpers::WantsQuest(bot, quest))
        {
            if (!AcceptQuest(quest, guid))
            {
                continue;
            }

            if (botAI->GetMaster())
            {
                botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "new_rpg_quest_accepted", "Quest accepted %quest", {{"%quest", ChatHelper::FormatQuest(quest)}}));
            }
            BroadcastHelper::BroadcastQuestAccepted(botAI, bot, quest);
            botAI->RecordQuestAccepted(quest->GetQuestId());
            LOG_DEBUG("playerbots", "[New RPG] {} accept quest {}", bot->GetName(), quest->GetQuestId());
        }
        // Not after an accept: a quest without objectives is complete at once, but its giver does not
        // have to be the one that takes it.
        else if (NewRpgHelpers::WantsToHandOver(bot, object, quest) ||
                 (bot->GetQuestStatus(item.QuestId) == QUEST_STATUS_COMPLETE && bot->CanRewardQuest(quest, 0, false)))
        {
            if (!TurnInQuest(quest, guid))
            {
                continue;
            }

            if (botAI->GetMaster())
            {
                botAI->TellMasterNoFacing(PlayerbotTextMgr::instance().GetBotTextOrDefault(
                    "new_rpg_quest_rewarded", "Quest rewarded %quest", {{"%quest", ChatHelper::FormatQuest(quest)}}));
            }
            BroadcastHelper::BroadcastQuestTurnedIn(botAI, bot, quest);
            botAI->RecordQuestRewarded(quest->GetQuestId());
            // The last one of its list: it takes no other quest here.
            if (NewRpgHelpers::EndListedQuest(botAI, quest->GetQuestId()))
            {
                break;
            }

            // Not the same again at once: the bot would stay here as long as it has something to give.
            constexpr uint32 REPEAT_BLOCK_TIME = 10 * MINUTE;
            if (quest->IsRepeatable())
            {
                botAI->BlockQuest(quest->GetQuestId(), REPEAT_BLOCK_TIME);
            }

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
            {
                return false;
            }

            // exist (we need look pets also for some interaction (quest/etc)
            Creature* creature = ObjectAccessor::GetCreatureOrPetOrVehicle(*bot, guid);
            if (!creature)
            {
                return false;
            }

            if (!creature->IsWithinDistInMap(bot, INTERACTION_DISTANCE))
            {
                return false;
            }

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
        // A visit (NewRpgDoWanderNpcAction)
        case TYPEID_PLAYER:
            return questGiver->ToPlayer()->IsWithinDistInMap(bot, INTERACTION_DISTANCE);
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
    {
        return 0;
    }
    else
    {
        // From cmangos: first what the leader of the guild wants the bot to have.
        for (uint8 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            if (GuildOrderHelpers::NeedsForItself(bot, quest->RewardChoiceItemId[i]))
            {
                return i;
            }
        }

        for (uint8 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
        {
            ItemUsage usage = AI_VALUE2(ItemUsage, "item usage", quest->RewardChoiceItemId[i]);
            if (usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE)
            {
                bestUsage = ITEM_USAGE_EQUIP;
            }
            else if (usage == ITEM_USAGE_BAD_EQUIP && bestUsage != ITEM_USAGE_EQUIP)
            {
                bestUsage = usage;
            }
            else if (usage != ITEM_USAGE_NONE && bestUsage == ITEM_USAGE_NONE)
            {
                bestUsage = usage;
            }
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
                {
                    rewardSlot = botAI->FindEquipSlot(rewardProto, NULL_SLOT, true);
                }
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

std::unordered_map<uint32, uint32> NewRpgBaseAction::GetQuestItemsToBuy()
{
    std::unordered_map<uint32, uint32> items = NewRpgHelpers::GetMissingQuestItems(bot);
    std::erase_if(items, [this](auto const& item) { return HasWayToQuestItem(bot, item.first); });
    return items;
}

void NewRpgBaseAction::OrganizeQuestLog()
{
    constexpr uint32 CHECK_INTERVAL = 10 * IN_MILLISECONDS;
    // The bots of a player: CleanQuestLogAction.
    if (botAI->HasGameClientMaster() || GetMSTimeDiffToNow(botAI->rpgInfo.questLogCheck) < CHECK_INTERVAL)
    {
        return;
    }

    botAI->rpgInfo.questLogCheck = getMSTime();
    NewRpgHelpers::CleanQuestLog(botAI);
}

bool NewRpgBaseAction::SearchQuestGiverAndAcceptOrReward()
{
    OrganizeQuestLog();
    if (StopOnTheWay())
    {
        return true;
    }

    ObjectGuid npcOrGo = AI_VALUE(ObjectGuid, "new rpg quest giver");
    if (!npcOrGo)
    {
        ChooseStopOnTheWay();
        return false;
    }

    // A lift can take the bot away from it.
    WorldObject* object = ObjectAccessor::GetWorldObject(*bot, npcOrGo);
    if (!object || bot->GetDistance(object) > NewRpgHelpers::QUEST_GIVER_SEARCH_DISTANCE)
    {
        return false;
    }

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
        info.IgnoreQuestGiver(npcOrGo);
        info.questGiver.Clear();
        RESET_AI_VALUE(ObjectGuid, "new rpg quest giver");
        return false;
    }

    if (bot->CanInteractWithQuestGiver(object))
    {
        if (WalksNearerTo(object))
        {
            return true;
        }

        InteractWithNpcOrGameObjectForQuest(npcOrGo);
        RESET_AI_VALUE(ObjectGuid, "new rpg quest giver");
        PlayEmoteAt(object->ToCreature());
        ForceToWait(urand(4, 9) * IN_MILLISECONDS);
        ChooseVendorForJunk();
        return true;
    }
    return MoveWorldObjectTo(npcOrGo);
}

bool NewRpgBaseAction::CanStopAt(WorldObject const* object) const
{
    constexpr float MAX_DISTANCE = 40.0f;
    constexpr float MAX_FLOOR_HEIGHT = 10.0f;
    Creature const* creature = object ? object->ToCreature() : nullptr;
    return object && (!creature || (creature->IsAlive() && creature->GetReactionTo(bot) > REP_UNFRIENDLY)) &&
           !botAI->rpgInfo.IsQuestGiverIgnored(object->GetGUID()) &&
           std::fabs(object->GetPositionZ() - bot->GetPositionZ()) <= MAX_FLOOR_HEIGHT &&
           bot->GetDistance(object) < MAX_DISTANCE;
}

void NewRpgBaseAction::ChooseVendorForJunk()
{
    constexpr uint8 MIN_BAGS = 50;
    // The bags of the bots and characters of a player are for the player.
    if (botAI->HasGameClientMaster() || sRandomPlayerbotMgr.IsFreeAlt(bot) ||
        AI_VALUE(uint8, "bag space") <= MIN_BAGS ||
        AI_VALUE2(uint32, "item count", "usage " + std::to_string(ITEM_USAGE_VENDOR)) <= 1)
    {
        return;
    }

    Creature* nearest = nullptr;
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest npcs"))
    {
        if (Creature* creature = botAI->GetCreature(guid);
            creature && creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR) && CanStopAt(creature) &&
            (!nearest || bot->GetDistance(creature) < bot->GetDistance(nearest)))
        {
            nearest = creature;
        }
    }

    if (nearest)
    {
        botAI->rpgInfo.StartStop(nearest->GetGUID());
    }
}

void NewRpgBaseAction::ChooseStopOnTheWay()
{
    constexpr uint32 SEARCH_INTERVAL = 3 * IN_MILLISECONDS;
    NewRpgInfo& info = botAI->rpgInfo;
    if (info.stop || NewRpgHelpers::HasOrder(botAI) || !bot->isMoving() ||
        GetMSTimeDiffToNow(info.stopSearch) < SEARCH_INTERVAL)
    {
        return;
    }

    info.stopSearch = getMSTime();
    if (botAI->HasGameClientMaster() || sRandomPlayerbotMgr.IsFreeAlt(bot) || bot->GetTransport() ||
        bot->IsInFlight() || botAI->IsAirborne())
    {
        return;
    }

    auto const getChance = [](WorldObject const* object) -> uint32
    {
        if (GameObject const* go = object->ToGameObject())
        {
            return go->GetGoType() == GAMEOBJECT_TYPE_MAILBOX ? sPlayerbotAIConfig.RpgPassByChanceMailbox : 0;
        }

        Creature const* creature = object->ToCreature();
        if (creature && creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR))
        {
            return sPlayerbotAIConfig.RpgPassByChanceVendor;
        }

        return creature && creature->HasNpcFlag(UNIT_NPC_FLAG_TRAINER) ? sPlayerbotAIConfig.RpgPassByChanceTrainer : 0;
    };

    for (char const* const list : {"nearest npcs", "nearest game objects no los"})
    {
        for (ObjectGuid const& guid : AI_VALUE(GuidVector, list))
        {
            WorldObject const* object = botAI->GetWorldObject(guid);
            uint32 const chance = object ? getChance(object) : 0;
            // One draw for each of them.
            if (!chance || !CanStopAt(object) || !info.MeetOnTheWay(guid) || !roll_chance_i(int32(chance)))
            {
                continue;
            }

            LOG_DEBUG("playerbots", "[New RPG] {} stops at {} on its way", bot->GetName(), object->GetName());
            info.StartStop(guid);
            return;
        }
    }
}

bool NewRpgBaseAction::StopOnTheWay()
{
    constexpr uint32 MAX_TIME = 40 * IN_MILLISECONDS;
    constexpr uint32 STAY_MIN = 3 * IN_MILLISECONDS;
    constexpr uint32 STAY_MAX = 8 * IN_MILLISECONDS;

    NewRpgInfo& info = botAI->rpgInfo;
    if (!info.stop)
    {
        return false;
    }

    WorldObject* object = botAI->GetWorldObject(info.stop);
    Creature* creature = object ? object->ToCreature() : nullptr;
    if (!object || (creature && !creature->IsAlive()) || GetMSTimeDiffToNow(info.stopSince) > MAX_TIME)
    {
        info.stop.Clear();
        return false;
    }

    if (IsWithinInteractionDist(object))
    {
        if (WalksNearerTo(object))
        {
            return true;
        }

        info.stop.Clear();
        TurnToObject(object);
        bot->HandleEmoteCommand(creature ? EMOTE_ONESHOT_TALK : EMOTE_ONESHOT_USE_STANDING);
        if (creature && roll_chance_i(50))
        {
            creature->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
        }

        if (!creature)
        {
            TakeMail();
        }
        else
        {
            DoBusinessWith(creature);
        }

        ForceToWait(urand(STAY_MIN, STAY_MAX));
        return true;
    }

    if (MoveWorldObjectTo(info.stop, INTERACTION_DISTANCE))
    {
        return true;
    }

    // After the talk with the quest giver the bot waits for some seconds. That says nothing about the way.
    if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) && botAI->CanMove())
    {
        info.IgnoreQuestGiver(info.stop);
        info.stop.Clear();
    }

    return false;
}

void NewRpgBaseAction::DoBusinessWith(Creature* creature)
{
    // The character of a player only sells grey things and repairs its gear. The player orders everything else.
    bool const isOfPlayer = sRandomPlayerbotMgr.IsFreeAlt(bot) || botAI->HasGameClientMaster();
    if (creature->HasNpcFlag(UNIT_NPC_FLAG_VENDOR))
    {
        if (AI_VALUE(bool, "can sell"))
        {
            SellTo(creature, isOfPlayer ? "gray" : "vendor only");
        }

        // Buying sorts the whole list of the vendor: not without money.
        if (!isOfPlayer && bot->GetMoney() >= 1 * SILVER)
        {
            botAI->DoSpecificAction("buy", Event("buy", "vendor"), true);
        }
    }

    if (creature->HasNpcFlag(UNIT_NPC_FLAG_REPAIR) && AI_VALUE(bool, "can repair"))
    {
        botAI->DoSpecificAction("repair", Event("repair"), true);
    }

    if (isOfPlayer)
    {
        return;
    }

    if (creature->HasNpcFlag(UNIT_NPC_FLAG_BANKER))
    {
        BankAction(botAI).Visit();
    }

    if (creature->HasNpcFlag(UNIT_NPC_FLAG_TRAINER))
    {
        TrainerAction(botAI).LearnFrom(creature);
    }

    if (creature->HasNpcFlag(UNIT_NPC_FLAG_AUCTIONEER))
    {
        for (char const* action : {"auction sell", "auction buy"})
        {
            botAI->DoSpecificAction(action, Event(), true);
        }
    }
}

void NewRpgBaseAction::SellTo(Creature* vendor, std::string const& what)
{
    uint32 const before = AI_VALUE(uint8, "bag space");
    botAI->DoSpecificAction("sell", Event("sell", what), true);
    botAI->DoSpecificAction("smart destroy item", Event("smart destroy item", "worthless"), true);
    RESET_AI_VALUE(uint8, "bag space");
    LOG_DEBUG("playerbots", "[Bags] {} sells ({}) to {}, bags {}%, were {}%", bot->GetName(), what, vendor->GetName(),
              AI_VALUE(uint8, "bag space"), before);
}

bool NewRpgBaseAction::IsLootObject(int32 entry)
{
    GameObjectTemplate const* object = entry < 0 ? sObjectMgr->GetGameObjectTemplate(-entry) : nullptr;
    return object && object->type == GAMEOBJECT_TYPE_CHEST;
}

bool NewRpgBaseAction::HasQuestLoot(GameObject* go)
{
    if (!go || !go->IsInWorld() || !go->isSpawned() || !(go->GetPhaseMask() & bot->GetPhaseMask()))
    {
        return false;
    }

    // The loot strategy does not open an object of the other faction (LootObject::Refresh).
    if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE) || go->IsHostileTo(bot))
    {
        return false;
    }

    // per-player quest drops via gameobject_questitem (Webwood Eggs…)
    if (GameObjectQuestItemList const* items = sObjectMgr->GetGameObjectQuestItemList(go->GetEntry()))
    {
        for (uint32 const itemId : *items)
        {
            if (itemId && bot->HasQuestForItem(itemId))
            {
                return true;
            }
        }
    }

    // standard loot template (chests, fishing holes)
    GameObjectTemplate const* info = go->GetGOInfo();
    uint32 const lootId = info ? info->GetLootId() : 0;
    return lootId && LootTemplates_Gameobject.HaveQuestLootForPlayer(lootId, bot);
}

bool NewRpgBaseAction::CanLootQuestObject(GameObject* go)
{
    return HasQuestLoot(go) && !botAI->rpgInfo.IsQuestTargetUsed(go->GetGUID()) &&
           CanOpenLock(bot, go->GetGOInfo(), /*canFindKey*/ false);
}

GameObject* NewRpgBaseAction::FindQuestObjectToLoot(uint32 entry)
{
    uint32& lastSearch = botAI->rpgInfo.questLootSearch;
    if (lastSearch && GetMSTimeDiffToNow(lastSearch) < QUEST_OBJECT_SEARCH_INTERVAL)
    {
        return nullptr;
    }

    GameObject* best = nullptr;
    float bestDistance = PossibleNewRpgTargetsValue::GetSearchRange(bot);
    uint32 leftAlone = 0;
    for (ObjectGuid const guid : AI_VALUE(GuidVector, "possible new rpg game objects"))
    {
        GameObject* go = botAI->GetGameObject(guid);
        if ((entry && guid.GetEntry() != entry) || !HasQuestLoot(go))
        {
            continue;
        }

        if (!CanLootQuestObject(go))
        {
            ++leftAlone;
            continue;
        }

        // Farther away only what it can see: not something in a cave below it.
        float const distance = bot->GetDistance(go);
        if (distance < bestDistance && (distance < QUEST_OBJECT_NEAR_RANGE || bot->IsWithinLOSInMap(go)))
        {
            best = go;
            bestDistance = distance;
        }
    }

    lastSearch = best ? 0 : getMSTime();
    if (!best && leftAlone)
    {
        LOG_DEBUG("playerbots", "[New RPG] {} takes nothing for a quest: it leaves {} objects in view alone",
                  bot->GetName(), leftAlone);
    }

    return best;
}

bool NewRpgBaseAction::TryLootQuestGO(ObjectGuid& pursuedGO)
{
    if (IsOutOfAction(bot))
    {
        return false;
    }

    // The bot stands at the object. Returns false when the loot strategy does not open it.
    auto waitForLoot = [&]() -> bool
    {
        NewRpgInfo& info = botAI->rpgInfo;
        // After a fight, or when the bot comes back later, the time starts again.
        if (info.questLootObject != pursuedGO || GetMSTimeDiffToNow(info.questLootLast) > QUEST_LOOT_PAUSE)
        {
            info.questLootObject = pursuedGO;
            info.questLootSince = getMSTime();
            // "add all loot" only comes by chance, and often not before the bot gives up here. In cmangos the bot stays
            // at the place for minutes.
            AI_VALUE(LootObjectStack*, "available loot")->AddAgain(pursuedGO);
        }
        info.questLootLast = getMSTime();

        if (GetMSTimeDiffToNow(info.questLootSince) < QUEST_LOOT_WAIT)
        {
            return true;
        }

        WorldObject* object = botAI->GetWorldObject(pursuedGO);
        float const distance = object ? bot->GetDistance(object) : -1.0f;
        float const height = object ? object->GetPositionZ() - bot->GetPositionZ() : 0.0f;
        LOG_DEBUG("playerbots",
                  "[New RPG] {} cannot loot quest object {}: {:.1f} yards away, {:.1f} yards higher, {}, "
                  "nearest loot {}, loot target {}",
                  bot->GetName(), pursuedGO.GetEntry(), distance, height,
                  LootObject(bot, pursuedGO).IsLootPossible(bot) ? "loot possible" : "loot not possible",
                  AI_VALUE(LootObject, "nearest loot").guid.GetEntry(),
                  AI_VALUE(LootObject, "loot target").guid.GetEntry());
        info.SetQuestTargetUsed(pursuedGO, QUEST_LOOT_FAILED_WAIT);
        info.questLootObject.Clear();
        pursuedGO.Clear();
        return false;
    };

    // stick with the committed target — re-picking nearest every tick
    // causes zig-zag walks in dense spawn clusters
    GameObject* go = pursuedGO ? botAI->GetGameObject(pursuedGO) : nullptr;
    if (!CanLootQuestObject(go))
    {
        go = FindQuestObjectToLoot();
    }

    if (!go)
    {
        pursuedGO.Clear();
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    pursuedGO = go->GetGUID();
    if (info.questLootGoal != pursuedGO)
    {
        info.questLootGoal = pursuedGO;
        info.questLootGoalSince = getMSTime();
    }

    // 2.5y sits inside the 3.5y loot gate with headroom
    constexpr float LOOT_RANGE = 2.5f;
    // in range — loot strategy opens it
    if (bot->GetDistance(go) <= LOOT_RANGE)
    {
        return waitForLoot();
    }

    bool const isTooLong = GetMSTimeDiffToNow(info.questLootGoalSince) > QUEST_OBJECT_WAY_TIME;
    if (!isTooLong && MoveWorldObjectTo(pursuedGO, LOOT_RANGE))
    {
        return true;
    }

    // A bot that cannot move now says nothing about the way. Otherwise it takes another one.
    if (isTooLong || (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) && botAI->CanMove() &&
                      !BotMovementFlags::IsFloating(bot)))
    {
        LOG_DEBUG("playerbots", "[New RPG] {} does not get to quest object {}, {:.0f} yards away: {}", bot->GetName(),
                  pursuedGO.GetEntry(), bot->GetDistance(go), isTooLong ? "it takes too long" : "no way");
        info.SetQuestTargetUsed(pursuedGO, QUEST_OBJECT_NO_WAY_WAIT);
        info.questLootGoal.Clear();
    }

    pursuedGO.Clear();
    return false;
}

bool NewRpgBaseAction::TryCastQuestSpell(float searchRange)
{
    if (IsOutOfAction(bot) || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questSpellSearch && GetMSTimeDiffToNow(info.questSpellSearch) < QUEST_SPELL_SEARCH_INTERVAL)
    {
        return false;
    }

    std::unordered_set<int32> entries;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        for (int32 marker = 0; marker < QUEST_OBJECTIVES_COUNT; ++marker)
        {
            if (quest->RequiredNpcOrGo[marker] > 0 && NewRpgHelpers::IsQuestMarkerOpen(bot, quest, marker))
            {
                entries.insert(quest->RequiredNpcOrGo[marker]);
            }
        }
    }
    // Thirst Unending counts an invisible helper. Arcane Torrent has to hit a Mana Wyrm.
    if (entries.contains(NPC_MANA_TAP_COUNTER))
    {
        entries.insert(NPC_MANA_WYRM);
    }

    auto const getSpell = [this](Creature* c) -> uint32
    {
        for (uint32 spellId : GetQuestSpellsFor(c))
        {
            if (bot->HasSpell(spellId) && !bot->GetSpellHistory()->HasCooldown(spellId))
            {
                return spellId;
            }
        }

        return 0;
    };
    Creature* target = entries.empty()
                           ? nullptr
                           : FindNearestCreature(bot, searchRange,
                                                 [&](Creature* c)
                                                 {
                                                     return IsNeededCreature(bot, c, entries) && !c->IsHostileTo(bot) &&
                                                            !info.IsQuestTargetUsed(c->GetGUID()) && getSpell(c);
                                                 });
    if (!target)
    {
        info.questSpellSearch = getMSTime();
        return false;
    }

    uint32 const spellId = getSpell(target);
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    if (!spellInfo)
    {
        return false;
    }

    float const reach = bot->GetSpellMaxRangeForTarget(target, spellInfo);
    float const useRange = std::max(INTERACTION_DISTANCE, std::min(reach - 2.0f, QUEST_ITEM_MAX_USE_RANGE));
    if (bot->GetDistance(target) > useRange || !bot->IsWithinLOSInMap(target))
    {
        if (MoveWorldObjectTo(target->GetGUID(), INTERACTION_DISTANCE))
        {
            return true;
        }

        info.SetQuestTargetUsed(target->GetGUID());
        return false;
    }

    info.SetQuestTargetUsed(target->GetGUID(), QUEST_SPELL_TARGET_WAIT);
    if (bot->isMoving())
    {
        bot->StopMoving();
    }

    if (bot->IsMounted())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }

    if (!botAI->CastSpell(spellId, target))
    {
        return false;
    }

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
            {
                continue;
            }

            entries.insert(quest->RequiredNpcOrGo[marker]);
            auto const& creatures = NewRpgHelpers::GetTalkCreaturesForCredit(quest->RequiredNpcOrGo[marker]);
            entries.insert(creatures.begin(), creatures.end());
        }

        // A friendly creature that has the quest item often attacks after the talk. Not for things that also drop
        // elsewhere: a guard that can have Runecloth stays friendly.
        for (int32 marker = NewRpgHelpers::QUEST_MARKER_ITEM;
             marker < NewRpgHelpers::QUEST_MARKER_ITEM + QUEST_ITEM_OBJECTIVES_COUNT; ++marker)
        {
            if (!NewRpgHelpers::IsQuestMarkerOpen(bot, quest, marker))
            {
                continue;
            }

            uint32 const itemId = NewRpgHelpers::GetQuestMarkerItem(quest, marker);
            ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
            if (!proto || proto->Class != ITEM_CLASS_QUEST)
            {
                continue;
            }

            auto const sources = QuestItemSources().equal_range(itemId);
            for (auto itr = sources.first; itr != sources.second; ++itr)
            {
                if (itr->second > 0)
                {
                    entries.insert(itr->second);
                }
            }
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
    if (IsOutOfAction(bot) || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questTalkSearch && GetMSTimeDiffToNow(info.questTalkSearch) < QUEST_TALK_SEARCH_INTERVAL)
    {
        return false;
    }

    std::unordered_set<int32> const entries = GetQuestTalkEntries();
    Creature* target = entries.empty() ? nullptr
                                       : FindNearestCreature(bot, searchRange,
                                                             [&](Creature* c)
                                                             {
                                                                 return IsNeededCreature(bot, c, entries) &&
                                                                        c->HasNpcFlag(UNIT_NPC_FLAG_GOSSIP) &&
                                                                        !c->IsHostileTo(bot) &&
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
        {
            return true;
        }

        info.SetQuestTargetUsed(guid);
        return false;
    }

    if (WalksNearerTo(target))
    {
        return true;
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
        {
            if (item.OptionType == GOSSIP_OPTION_GOSSIP && !item.BoxMoney && !item.IsCoded)
            {
                options.push_back(id);
            }
        }

        if (options.empty() || menu.GetSenderGUID() != guid || !seenMenus.insert(menu.GetMenuId()).second)
        {
            break;
        }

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
    if (IsOutOfAction(bot) || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questClickSearch && GetMSTimeDiffToNow(info.questClickSearch) < QUEST_TALK_SEARCH_INTERVAL)
    {
        return false;
    }

    std::unordered_set<int32> entries;
    for (Quest const* quest : botAI->GetCurrentIncompleteQuests())
    {
        auto const& creatures = NewRpgHelpers::GetClickCreaturesForQuest(quest->GetQuestId());
        entries.insert(creatures.begin(), creatures.end());
    }

    Creature* target = entries.empty() ? nullptr
                                       : FindNearestCreature(bot, searchRange,
                                                             [&](Creature* c)
                                                             {
                                                                 return IsNeededCreature(bot, c, entries) &&
                                                                        c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) &&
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
        {
            return true;
        }

        info.SetQuestTargetUsed(guid);
        return false;
    }

    if (WalksNearerTo(target))
    {
        return true;
    }

    info.SetQuestTalkDone(guid);
    if (bot->IsMounted())
    {
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }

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
    {
        return false;
    }

    for (AreaTrigger const* place : NewRpgHelpers::GetExplorePlaces(quest->GetQuestId()))
    {
        if (!bot->IsInAreaTriggerRadius(place))
        {
            continue;
        }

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
    if (IsOutOfAction(bot) || botAI->IsAirborne() || IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL) ||
        sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    if (info.questVendorSearch && GetMSTimeDiffToNow(info.questVendorSearch) < QUEST_VENDOR_SEARCH_INTERVAL)
    {
        return false;
    }

    std::unordered_map<uint32, uint32> missing = NewRpgHelpers::GetMissingQuestItems(bot);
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
        {
            return 0;
        }

        uint32 const perPurchase = std::max<uint32>(1, proto->BuyCount);
        uint32 const purchases = (need->second + perPurchase - 1) / perPurchase;
        return uint64(proto->BuyPrice) * purchases <= bot->GetMoney() ? purchases : 0;
    };
    auto const isVendor = [&](Creature* c) -> bool
    {
        if (!c->IsInWorld() || !c->IsAlive() || !c->IsVendor() || c->IsHostileTo(bot) ||
            !(c->GetPhaseMask() & bot->GetPhaseMask()) || info.IsQuestTargetUsed(c->GetGUID()))
        {
            return false;
        }

        VendorItemData const* items = c->GetVendorItems();
        if (!items)
        {
            return false;
        }

        for (uint32 slot = 0; slot < items->GetItemCount(); ++slot)
        {
            if (VendorItem const* sold = items->GetItem(slot); sold && getPurchases(sold))
            {
                return true;
            }
        }

        return false;
    };

    Creature* vendor = FindNearestCreature(bot, searchRange, isVendor);
    if (!vendor)
    {
        info.questVendorSearch = getMSTime();
        return false;
    }

    bool const isNear = bot->GetDistance(vendor) <= INTERACTION_DISTANCE;
    if (isNear ? WalksNearerTo(vendor) : MoveWorldObjectTo(vendor->GetGUID(), INTERACTION_DISTANCE))
    {
        return true;
    }

    info.SetQuestTargetUsed(vendor->GetGUID());
    if (!isNear)
    {
        return false;
    }

    bool bought = false;
    VendorItemData const* items = vendor->GetVendorItems();
    for (uint32 slot = 0; slot < items->GetItemCount(); ++slot)
    {
        VendorItem const* sold = items->GetItem(slot);
        uint32 const purchases = sold ? getPurchases(sold) : 0;
        if (!purchases)
        {
            continue;
        }

        uint32 const before = bot->GetItemCount(sold->item);
        for (uint32 i = 0; i < purchases; ++i)
        {
            bot->BuyItemFromVendorSlot(vendor->GetGUID(), slot, sold->item, 1, NULL_BAG, NULL_SLOT);
        }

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
    {
        ForceToWait(1000);
    }

    return bought;
}

bool NewRpgBaseAction::TryUseQuestGO(ObjectGuid& pursuedGO, float searchRange)
{
    if (IsOutOfAction(bot))
    {
        return false;
    }

    std::unordered_set<uint32> neededGoEntries;
    std::unordered_set<uint32> usedEntries;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
        {
            continue;
        }
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        {
            continue;
        }
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            continue;
        }
        QuestStatusData const& qs = bot->getQuestStatusMap().at(questId);
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 entry = quest->RequiredNpcOrGo[i];
            if (entry >= 0)
            {
                continue;
            }
            if (qs.CreatureOrGOCount[i] >= quest->RequiredNpcOrGoCount[i])
            {
                continue;
            }
            neededGoEntries.insert(uint32(-entry));
        }
        std::vector<uint32> const& objects = NewRpgHelpers::GetUsedObjectsForQuest(questId);
        usedEntries.insert(objects.begin(), objects.end());
    }
    if (neededGoEntries.empty() && usedEntries.empty())
    {
        return false;
    }

    auto isValidTarget = [&](GameObject* go) -> bool
    {
        if (!go || !go->IsInWorld() || !go->isSpawned() || botAI->rpgInfo.IsQuestTargetUsed(go->GetGUID()))
        {
            return false;
        }
        if (!(go->GetPhaseMask() & bot->GetPhaseMask()))
        {
            return false;
        }
        if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE))
        {
            return false;
        }
        // TryUseQuestItem opens an object that needs a key.
        return neededGoEntries.contains(go->GetEntry()) ||
               (usedEntries.contains(go->GetEntry()) && !IsOpenedByItem(go, 0));
    };
    // The quest does not count the use of such an object, so the bot waits longer before it uses the same one again.
    auto const setUsed = [&](GameObject* go)
    {
        bool const isCounted = neededGoEntries.contains(go->GetEntry());
        botAI->rpgInfo.SetQuestTargetUsed(go->GetGUID(),
                                          isCounted ? NewRpgInfo::USED_QUEST_TARGET_WAIT : USED_OBJECT_WAIT);
    };
    // Without a way to it the bot leaves this one alone for a while. While it is busy a move fails too.
    auto const goTo = [&](GameObject* go)
    {
        if (MoveWorldObjectTo(go->GetGUID(), INTERACTION_DISTANCE))
        {
            return true;
        }

        if (!IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
        {
            setUsed(go);
            pursuedGO.Clear();
        }
        return false;
    };

    // commitment first
    if (pursuedGO)
    {
        GameObject* existing = botAI->GetGameObject(pursuedGO);
        if (existing && isValidTarget(existing) && bot->GetDistance(existing) <= searchRange)
        {
            if (bot->GetDistance(existing) > INTERACTION_DISTANCE)
            {
                return goTo(existing);
            }
            setUsed(existing);
            existing->Use(bot);
            ForceToWait(2000);
            pursuedGO.Clear();
            return true;
        }
        pursuedGO.Clear();
    }

    uint32& lastSearch = botAI->rpgInfo.questUseSearch;
    if (lastSearch && GetMSTimeDiffToNow(lastSearch) < QUEST_OBJECT_SEARCH_INTERVAL)
    {
        return false;
    }

    GuidVector possibleGameObjects = AI_VALUE(GuidVector, "possible new rpg game objects");
    GameObject* best = nullptr;
    float bestDist = searchRange;
    for (ObjectGuid guid : possibleGameObjects)
    {
        GameObject* go = botAI->GetGameObject(guid);
        if (!isValidTarget(go))
        {
            continue;
        }
        float d = bot->GetDistance(go);
        if (d >= bestDist)
        {
            continue;
        }
        best = go;
        bestDist = d;
    }
    if (!best)
    {
        lastSearch = getMSTime();
        return false;
    }

    pursuedGO = best->GetGUID();

    if (bot->GetDistance(best) > INTERACTION_DISTANCE)
    {
        return goTo(best);
    }

    setUsed(best);
    best->Use(bot);
    ForceToWait(2000);
    pursuedGO.Clear();
    return true;
}

bool NewRpgBaseAction::TryUseQuestItem(ObjectGuid& pursuedGO, ObjectGuid& pursuedTarget, float searchRange)
{
    if (IsOutOfAction(bot) || botAI->IsAirborne())
    {
        return false;
    }

    // A move fails while the bot is busy with the last one. That says nothing about the target.
    if (IsWaitingForLastMove(MovementPriority::MOVEMENT_NORMAL))
    {
        return false;
    }

    NewRpgInfo& info = botAI->rpgInfo;
    bool const pursues = !pursuedGO.IsEmpty() || !pursuedTarget.IsEmpty();
    if (!pursues && info.questItemSearch && GetMSTimeDiffToNow(info.questItemSearch) < QUEST_ITEM_SEARCH_INTERVAL)
    {
        return false;
    }

    std::map<uint32, QuestItemNeeds> const candidates = GetUsableQuestItems(bot);
    if (candidates.empty())
    {
        // The quest can be gone while the bot walks there.
        pursuedGO.Clear();
        pursuedTarget.Clear();
        return false;
    }

    info.questItemSearch = getMSTime();

    auto const prepare = [this]()
    {
        if (bot->isMoving())
        {
            bot->StopMoving();
        }

        if (bot->IsMounted())
        {
            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
        }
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
        {
            continue;
        }

        SpellInfo const* spellInfo = NewRpgHelpers::GetItemUseSpell(item->GetTemplate());
        if (!spellInfo || bot->GetSpellHistory()->HasCooldown(spellInfo->Id, itemEntry))
        {
            continue;
        }

        // The quest has creatures or objects to do, and the bot has done them.
        if (needs.entries.empty() && !needs.onlyItems)
        {
            continue;
        }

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
                {
                    return false;
                }
                if (!(go->GetPhaseMask() & bot->GetPhaseMask()))
                {
                    return false;
                }
                if (go->HasGameObjectFlag(GO_FLAG_NOT_SELECTABLE))
                {
                    return false;
                }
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
                    {
                        continue;
                    }
                    float d = bot->GetDistance(go);
                    if (d >= bestDist)
                    {
                        continue;
                    }
                    best = go;
                    bestDist = d;
                }
            }
            if (!best)
            {
                continue;
            }

            float const radius = focusRadius(best);
            if (bot->GetDistance(best) > radius)
            {
                pursuedGO = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), radius))
                {
                    return true;
                }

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
                {
                    return sConditionMgr->IsObjectMeetToConditions(c, bot, *conditions);
                }

                if (spellInfo->Id == SPELL_AWAKEN_PEON && !c->HasAura(SPELL_PEON_SLEEP))
                {
                    return false;
                }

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
            {
                continue;
            }

            // From a distance when the item allows it, so that a hostile creature does not attack first.
            float const reach = picksUnit ? bot->GetSpellMaxRangeForTarget(best, spellInfo) : radius;
            float const useRange = std::max(INTERACTION_DISTANCE, std::min(reach - 2.0f, QUEST_ITEM_MAX_USE_RANGE));
            if (bot->GetDistance(best) > useRange || !bot->IsWithinLOSInMap(best))
            {
                pursuedTarget = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), INTERACTION_DISTANCE))
                {
                    return true;
                }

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
                {
                    ServerFacade::instance().SetFacingTo(bot, best);
                }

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
                {
                    return false;
                }

                // Often a creature counts that comes out of the object, such as a prisoner in a cage.
                return needs.entries.contains(-int32(go->GetEntry())) || IsOpenedByItem(go, itemEntry) ||
                       (!picksObject && IsNamedBySpell(bot, go, effect));
            };

            // commitment first
            GameObject* best = pursuedGO ? botAI->GetGameObject(pursuedGO) : nullptr;
            if (!isValidObject(best) || bot->GetDistance(best) > searchRange)
            {
                pursuedGO.Clear();
                best = FindNearestObject(bot, searchRange, isValidObject);
            }
            if (!best)
            {
                continue;
            }

            if (bot->GetDistance(best) > INTERACTION_DISTANCE)
            {
                pursuedGO = best->GetGUID();
                if (MoveWorldObjectTo(best->GetGUID(), INTERACTION_DISTANCE))
                {
                    return true;
                }

                info.SetQuestTargetUsed(best->GetGUID());
                pursuedGO.Clear();
                continue;
            }

            pursuedGO.Clear();
            SpellCastTargets targets;
            if (picksObject)
            {
                targets.SetGOTarget(best);
            }
            return useItem(item, targets, best->GetGUID());
        }

        // D: self / area, near a creature or an object that the quest needs. Only the one item that the quest hands out
        // (a potion): the others can be scripted items that should never be used on self.
        if (!needs.isSourceItem || info.IsQuestTargetUsed(bot->GetGUID()) ||
            (!IsHereUseTarget(targetA) && !(spellInfo->Targets & TARGET_FLAG_DEST_LOCATION)))
        {
            continue;
        }

        float const hereRadius = std::min(radius, QUEST_ITEM_HERE_RADIUS);
        auto const needsCreature = [&](Creature* c) { return IsNeededCreature(bot, c, needs.entries); };
        auto const needsObject = [&](GameObject* go) { return IsNeededObject(bot, go, needs.entries); };
        if (!NewRpgHelpers::IsSightSpell(spellInfo) && !FindNearestCreature(bot, hereRadius, needsCreature) &&
            !FindNearestObject(bot, hereRadius, needsObject))
        {
            continue;
        }

        SpellCastTargets targets;
        if (spellInfo->IsTargetingArea())
        {
            targets.SetDst(*bot);
        }
        else
        {
            targets.SetUnitTarget(bot);
        }
        return useItem(item, targets, bot->GetGUID());
    }

    return false;
}

bool NewRpgBaseAction::HasNearbyQuestMob(float range)
{
    // The caller gives the tick to the grind action. Do that only when the grind action has a target.
    // The grind action refuses some mobs that this test accepts: no experience, too high a level, an
    // elite, no line of sight, a different height. Without a grind target the bot would wait near such
    // a mob and not move again. The same in the air: there the bot does not attack (AttackAction), so it must fly on.
    // And the same in combat: when the attacker is no target, for example because it cannot die, the bot must get away.
    // Nor does it attack without the strategy or work for it, or when the player told it to stay.
    bool const attacks = botAI->HasStrategy("grind", BOT_STATE_NON_COMBAT) || NewRpgHelpers::FightsForWork(botAI);
    if (!attacks || botAI->IsAirborne() || bot->IsInCombat() || botAI->HasStrategy("stay", BOT_STATE_NON_COMBAT) ||
        !AI_VALUE(Unit*, "grind target"))
    {
        return false;
    }

    return NearestQuestMob(range) != nullptr;
}

bool NewRpgBaseAction::HasCreatureAboutToAttack()
{
    // In the air the bot does not attack (AttackAction), so it must fly on. The same when it already runs from a
    // creature that is too strong (AttackersValue::RunsPast), or swims with little health or mana
    // (NewRpgRestMultiplier).
    return !botAI->IsAirborne() && !bot->IsInCombat() && !NewRpgHelpers::IsWeakSwimmer(bot) &&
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
        {
            continue;
        }
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        {
            continue;
        }
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
        {
            continue;
        }
        QuestStatusData const& qs = bot->getQuestStatusMap().at(questId);
        for (int i = 0; i < QUEST_OBJECTIVES_COUNT; ++i)
        {
            int32 entry = quest->RequiredNpcOrGo[i];
            if (entry <= 0)
            {
                continue;
            }
            if (qs.CreatureOrGOCount[i] >= quest->RequiredNpcOrGoCount[i])
            {
                continue;
            }
            neededCreatureEntries.insert(uint32(entry));
        }
        for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
        {
            if (!quest->RequiredItemCount[i])
            {
                continue;
            }
            if (qs.ItemCount[i] >= quest->RequiredItemCount[i])
            {
                continue;
            }
            if (quest->RequiredItemId[i])
            {
                neededItemIds.insert(quest->RequiredItemId[i]);
            }
        }
        for (uint32 const material : quest->ItemDrop)
        {
            if (material && bot->HasQuestForItem(material))
            {
                neededItemIds.insert(material);
            }
        }
        NewRpgHelpers::AddCorpseCreatures(bot, questId, neededCreatureEntries);
    }
    if (neededCreatureEntries.empty() && neededItemIds.empty())
    {
        return nullptr;
    }

    GuidVector possibleTargets = AI_VALUE(GuidVector, "possible targets");
    Creature* nearest = nullptr;
    float nearestDist = 0.0f;
    for (ObjectGuid guid : possibleTargets)
    {
        Creature* c = botAI->GetCreature(guid);
        if (!c || !c->IsInWorld() || !c->IsAlive() || botAI->rpgInfo.IsQuestTargetUsed(guid))
        {
            continue;
        }
        if (!(c->GetPhaseMask() & bot->GetPhaseMask()))
        {
            continue;
        }
        float const dist = bot->GetDistance(c);
        if (dist > range)
        {
            continue;
        }

        bool relevant = false;

        // direct kill objective, or a corpse for the item of a quest
        if (std::any_of(neededCreatureEntries.begin(), neededCreatureEntries.end(),
                        [&](uint32 needed) { return NewRpgHelpers::CountsAs(c->GetEntry(), needed); }))
        {
            relevant = true;
        }

        // drops a required quest item — HaveQuestLootForPlayer
        // already filters by what this player still needs
        if (!relevant && !neededItemIds.empty())
        {
            CreatureTemplate const* tmpl = c->GetCreatureTemplate();
            if (tmpl && tmpl->lootid && LootTemplates_Creature.HaveQuestLootForPlayer(tmpl->lootid, bot))
            {
                relevant = true;
            }
        }

        if (!relevant)
        {
            continue;
        }

        if (!nearest || dist < nearestDist)
        {
            nearestDist = dist;
            nearest = c;
        }
    }
    return nearest;
}

std::vector<QuestPlace> NewRpgBaseAction::GetQuestPlaces(uint32 questId, bool otherMaps)
{
    std::vector<QuestPlace> places;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    QuestStatus const status = quest ? bot->GetQuestStatus(questId) : QUEST_STATUS_NONE;
    if (status == QUEST_STATUS_COMPLETE)
    {
        // Some quests cost money, or the bot has no room for the reward.
        if (!bot->CanRewardQuest(quest, 0, false))
        {
            return places;
        }

        for (int32 const entry : GetQuestEnders(questId))
        {
            if (entry < 0 || !RefusesBusiness(bot, entry))
            {
                AddQuestPlace(places, entry, -1, /*isPrey*/ false, otherMaps);
            }
        }

        return places;
    }

    if (status != QUEST_STATUS_INCOMPLETE)
    {
        return places;
    }

    if (NewRpgHelpers::IsTooWeakForQuest(botAI, quest))
    {
        return places;
    }

    // Without it the bot would walk there for nothing: it does not see the creature.
    if (uint32 const sightItem = NewRpgHelpers::GetSightItemForQuest(quest); sightItem && !bot->HasItemCount(sightItem))
    {
        return places;
    }

    if (NewRpgHelpers::IsPetInTheWay(bot, quest))
    {
        return places;
    }

    bool const canFightElite = AI_VALUE(bool, "can fight elite");
    for (QuestEntry const& entry : GetQuestEntries(questId))
    {
        if (NewRpgHelpers::IsQuestMarkerOpen(bot, quest, entry.objectiveIdx) &&
            IsQuestEntryPossible(bot, quest, entry, canFightElite))
        {
            AddQuestPlace(places, entry.entry, entry.objectiveIdx, IsPrey(bot, entry), otherMaps);
        }
    }

    if (NewRpgHelpers::IsQuestMarkerOpen(bot, quest, NewRpgHelpers::QUEST_MARKER_EXPLORE))
    {
        for (AreaTrigger const* place : NewRpgHelpers::GetExplorePlaces(questId))
        {
            if ((otherMaps || place->map == bot->GetMapId()) && IsPlaceForBot(bot, place->map, place->x, place->y) &&
                NewRpgHelpers::IsInReachOfPlayer(botAI, WorldPosition(place->map, place->x, place->y, place->z)))
            {
                places.push_back({WorldPosition(place->map, place->x, place->y, place->z),
                                  NewRpgHelpers::QUEST_MARKER_EXPLORE,
                                  GetDistanceToPlace(bot, place->map, place->x, place->y), 0, false, 0});
            }
        }
    }

    // First the materials: with them the bot makes or uses the rest.
    auto const isMaterial = [](QuestPlace const& place) { return NewRpgHelpers::IsMaterialMarker(place.objectiveIdx); };
    if (std::any_of(places.begin(), places.end(), isMaterial))
    {
        std::erase_if(places, [&](QuestPlace const& place) { return !isMaterial(place); });
    }

    return places;
}

std::vector<QuestPlace> NewRpgBaseAction::GetStarterPlaces(uint32 questId)
{
    std::vector<QuestPlace> places;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest || !NewRpgHelpers::WantsQuest(bot, quest))
    {
        return places;
    }

    for (int32 const entry : GetQuestStarters(questId))
    {
        if (entry < 0 || !RefusesBusiness(bot, entry))
        {
            AddQuestPlace(places, entry, -1, /*isPrey*/ false, /*otherMaps*/ true);
        }
    }

    return places;
}

// From cmangos (QuestRelationTravelDestination and QuestObjectiveTravelDestination with a focus list).
bool NewRpgBaseAction::StartListedQuest()
{
    NewRpgInfo& info = botAI->rpgInfo;
    std::vector<uint32> quests;
    std::vector<QuestPlace> nearest;
    std::vector<float> distances;
    for (uint32 const questId : info.onlyQuests)
    {
        if (botAI->IsQuestBlocked(questId))
        {
            continue;
        }

        std::vector<QuestPlace> const places =
            bot->GetQuestStatus(questId) == QUEST_STATUS_NONE ? GetStarterPlaces(questId) : GetQuestPlaces(questId);
        if (places.empty())
        {
            continue;
        }

        quests.push_back(questId);
        nearest.push_back(PickQuestPlace(places));
        distances.push_back(nearest.back().distance);
    }

    if (quests.empty())
    {
        return false;
    }

    size_t const picked = PickByDistance(distances, /*isNearestOnly*/ true);
    uint32 const questId = quests[picked];
    bool const hasQuest = bot->GetQuestStatus(questId) != QUEST_STATUS_NONE;
    LOG_DEBUG("playerbots", "[New RPG] {} {} quest {} of its list, {:.0f} yards, {} to choose from", bot->GetName(),
              hasQuest ? "goes for" : "fetches", questId, distances[picked], quests.size());
    info.activity = RPG_STATUS_END;
    info.questToFetch = hasQuest ? 0 : questId;
    if (hasQuest)
    {
        info.ChangeToDoQuest(questId);
    }
    else
    {
        info.ChangeToGoInnOrVillage(nearest[picked].pos, /*toQuestGiver*/ true);
    }

    return true;
}

void NewRpgBaseAction::AddQuestPlace(std::vector<QuestPlace>& places, int32 entry, int32 objectiveIdx, bool isPrey,
                                     bool otherMaps)
{
    std::vector<QuestPlace> nearest;
    size_t nearestBand = std::numeric_limits<size_t>::max();
    // Whether something of it lives here, asked only when it can spawn in sight.
    std::optional<bool> isAliveHere;
    // Another map only when the entry has no spawn on this one: the way there is always longer.
    for (bool const isOtherMap : {false, true})
    {
        if (isOtherMap && (!otherMaps || !nearest.empty()))
        {
            break;
        }

        for (QuestSpawn const& spawn : GetSpawns(entry))
        {
            if ((spawn.pos.GetMapId() != bot->GetMapId()) != isOtherMap || !IsThereNow(spawn) ||
                (!isOtherMap && !(spawn.phaseMask & bot->GetPhaseMask())) ||
                !NewRpgHelpers::IsInReachOfPlayer(botAI, spawn.pos))
            {
                continue;
            }

            float const distance =
                GetDistanceToPlace(bot, spawn.pos.GetMapId(), spawn.pos.GetPositionX(), spawn.pos.GetPositionY());
            size_t const band = GetTravelBand(distance);
            if (band > nearestBand)
            {
                continue;
            }

            // The bot sees that this camp is empty. In cmangos it stays around for a minute then.
            if (isPrey && !isOtherMap && distance < sPlayerbotAIConfig.SightDistance)
            {
                if (!isAliveHere)
                {
                    isAliveHere = HasLivingTarget(entry);
                }

                if (!*isAliveHere)
                {
                    continue;
                }
            }

            if (band < nearestBand)
            {
                nearestBand = band;
                nearest.clear();
            }
            nearest.push_back({spawn.pos, objectiveIdx, distance, entry, isPrey, spawn.areaId});
        }
    }

    Acore::Containers::RandomShuffle(nearest);
    for (QuestPlace const& place : nearest)
    {
        if (!IsPlaceForBot(bot, place.pos.GetMapId(), place.pos.GetPositionX(), place.pos.GetPositionY(), 0.0f,
                           place.areaId))
        {
            continue;
        }

        places.push_back(place);
        break;
    }
}

bool NewRpgBaseAction::IsAtSpawn(int32 entry, float distance)
{
    std::vector<QuestSpawn> const& spawns = GetSpawns(entry);
    return std::any_of(spawns.begin(), spawns.end(),
                       [&](QuestSpawn const& spawn)
                       {
                           return spawn.pos.GetMapId() == bot->GetMapId() && (spawn.phaseMask & bot->GetPhaseMask()) &&
                                  bot->GetExactDist(&spawn.pos) <= distance && IsThereNow(spawn);
                       });
}

bool NewRpgBaseAction::HasLivingTarget(uint32 entry)
{
    // The list of cmangos does not ask whether something is in between.
    GuidVector const targets = AI_VALUE(GuidVector, "possible targets no los");
    return std::any_of(targets.begin(), targets.end(),
                       [&](ObjectGuid guid)
                       {
                           // The core can change a creature into another one: its GUID keeps the first entry.
                           Creature const* creature = guid.IsCreatureOrVehicle() ? botAI->GetCreature(guid) : nullptr;
                           return creature && creature->GetEntry() == entry && creature->IsAlive();
                       });
}

void NewRpgBaseAction::GoToPlace(NewRpgInfo::DoQuest& data, QuestPlace const& place)
{
    data.pos = place.pos;
    // The middle of a place to explore can be in the air, or in a wall when it is large.
    if (!place.entry)
    {
        float const ground =
            GetPlaceMap(place.pos.GetMapId())
                ->GetHeight(place.pos.GetPositionX(), place.pos.GetPositionY(), place.pos.GetPositionZ() + 2.0f);
        if (ground > INVALID_HEIGHT)
        {
            data.pos.setZ(ground);
        }
    }

    if (place.pos.GetMapId() != bot->GetMapId())
    {
        sBotEventCounter.Add(bot, BotEvent::OTHER_CONTINENT);
        LOG_DEBUG("playerbots",
                  "[New RPG] {} (level {}) travels to another continent for quest {}: map {} to {}, "
                  "{:.0f} yards",
                  bot->GetName(), bot->GetLevel(), data.questId, bot->GetMapId(), place.pos.GetMapId(), place.distance);
    }

    data.objectiveIdx = place.objectiveIdx;
    data.entry = place.entry;
    data.isPrey = place.isPrey;
    data.from = WorldPosition();
    data.lastReachPOI = 0;
    data.pursuedLootGO.Clear();
    data.pursuedUseGO.Clear();
    data.pursuedUseTarget.Clear();
}

void NewRpgBaseAction::ChooseAgain(NewRpgInfo::DoQuest& data)
{
    if (!botAI->rpgInfo.isOrder)
    {
        botAI->rpgInfo.ChangeToIdle();
        return;
    }

    // The player asked for this quest: the bot goes on with it until it is handed in.
    data.pos = WorldPosition();
    data.objectiveIdx = 0;
    data.entry = 0;
    data.lastReachPOI = 0;
}

bool NewRpgBaseAction::HasOtherSpawn(NewRpgInfo::DoQuest const& data) const
{
    std::vector<QuestSpawn> const& spawns = GetSpawns(data.entry);
    return data.entry && data.pos.GetMapId() == bot->GetMapId() &&
           std::any_of(spawns.begin(), spawns.end(),
                       [&](QuestSpawn const& spawn)
                       {
                           return spawn.pos.GetMapId() == bot->GetMapId() &&
                                  spawn.pos.GetExactDist(&data.pos) >= 1.0f && IsThereNow(spawn);
                       });
}

bool NewRpgBaseAction::GoToNextSpawn(NewRpgInfo::DoQuest& data)
{
    constexpr int32 GO_ON_CHANCE = 90;
    // WorldPointSquareContainer::GetNextPoint of cmangos: to any spawn of the map, or to one in the same grid.
    constexpr int32 ANY_ON_MAP_CHANCE = 20;
    constexpr int32 NEAREST_CHANCE = 10;
    constexpr uint32 TRIES = 5;
    NewRpgInfo& info = botAI->rpgInfo;
    if (!data.entry || data.pos.GetMapId() != bot->GetMapId() ||
        info.travelExtensions >= NewRpgInfo::MAX_TRAVEL_EXTENSIONS || !roll_chance_i(GO_ON_CHANCE))
    {
        return false;
    }

    GridCoord const grid = Acore::ComputeGridCoord(data.pos.GetPositionX(), data.pos.GetPositionY());
    // Others took all objects in view (FindQuestObjectToLoot).
    bool const isTaken = data.lastReachPOI && IsLootObject(data.entry) && !data.pursuedLootGO && info.questLootSearch;
    bool const isEmptyHere = isTaken || (data.isPrey && !HasLivingTarget(data.entry));
    float const viewRange = isTaken ? QUEST_OBJECT_NEAR_RANGE : sPlayerbotAIConfig.SightDistance;
    std::vector<QuestSpawn> onMap;
    std::vector<QuestSpawn> inGrid;
    for (QuestSpawn const& spawn : GetSpawns(data.entry))
    {
        if (spawn.pos.GetMapId() != bot->GetMapId() || !(spawn.phaseMask & bot->GetPhaseMask()) || !IsThereNow(spawn) ||
            spawn.pos.GetExactDist(&data.pos) < 1.0f || !NewRpgHelpers::IsInReachOfPlayer(botAI, spawn.pos) ||
            (isEmptyHere && bot->GetExactDist2d(spawn.pos) < viewRange))
        {
            continue;
        }

        onMap.push_back(spawn);
        if (Acore::ComputeGridCoord(spawn.pos.GetPositionX(), spawn.pos.GetPositionY()) == grid)
        {
            inGrid.push_back(spawn);
        }
    }

    // The only one: the bot goes on here, but not with a trip that does not get there.
    if (onMap.empty())
    {
        if (!data.lastReachPOI || isEmptyHere)
        {
            return false;
        }

        onMap.push_back({data.pos, bot->GetPhaseMask(), bot->GetAreaId()});
    }

    // Not in cmangos: to one of the nearest places behind these, and not to any in 500 yards.
    constexpr size_t NEAREST_PLACES = 3;
    if (isTaken && onMap.size() > NEAREST_PLACES)
    {
        std::partial_sort(onMap.begin(), onMap.begin() + NEAREST_PLACES, onMap.end(),
                          [this](QuestSpawn const& left, QuestSpawn const& right)
                          { return bot->GetExactDist2d(left.pos) < bot->GetExactDist2d(right.pos); });
        onMap.resize(NEAREST_PLACES);
    }

    bool const isAnyOnMap = isTaken || inGrid.empty() || roll_chance_i(ANY_ON_MAP_CHANCE);
    std::vector<QuestSpawn> const& spawns = isAnyOnMap ? onMap : inGrid;
    auto const isNearer = [&](QuestSpawn const& left, QuestSpawn const& right)
    { return left.pos.GetExactDist(&data.pos) < right.pos.GetExactDist(&data.pos); };
    for (uint32 i = 0; i < TRIES; ++i)
    {
        auto next = spawns.begin() + urand(0, spawns.size() - 1);
        if (!isAnyOnMap && roll_chance_i(NEAREST_CHANCE))
        {
            next = std::min_element(spawns.begin(), spawns.end(), isNearer);
        }

        if (!IsPlaceForBot(bot, next->pos.GetMapId(), next->pos.GetPositionX(), next->pos.GetPositionY(), 0.0f,
                           next->areaId))
        {
            continue;
        }

        ++info.travelExtensions;
        info.isNextSpawn = true;
        // A new trip with its own time, also when the next spawn is very near.
        info.moveFarPos = WorldPosition();
        GoToPlace(data, {next->pos, data.objectiveIdx, bot->GetExactDist2d(next->pos), data.entry, data.isPrey,
                         next->areaId});
        data.from = WorldPosition(bot);
        return true;
    }

    return false;
}

QuestPlace const& NewRpgBaseAction::PickQuestPlace(std::vector<QuestPlace> const& places)
{
    std::vector<float> distances;
    for (QuestPlace const& place : places)
    {
        distances.push_back(place.distance);
    }

    return places[PickByDistance(distances, /*isNearestOnly*/ true)];
}

Map* NewRpgBaseAction::GetPlaceMap(uint32 mapId) const
{
    return mapId == bot->GetMapId() ? bot->GetMap() : sMapMgr->CreateBaseMap(mapId);
}

float NewRpgBaseAction::GetDistanceTo(WorldPosition const& pos) const
{
    return pos.GetMapId() == bot->GetMapId() ? bot->GetDistance(pos) : std::numeric_limits<float>::max();
}

std::string NewRpgBaseAction::DescribeDistance(WorldPosition const& pos) const
{
    return pos.GetMapId() == bot->GetMapId() ? Acore::StringFormat("{:.0f} yards away", bot->GetDistance(pos))
                                             : "on another map";
}

std::vector<WorldPosition> NewRpgBaseAction::GetQuestGivers(float maxDistance, bool isOtherMap)
{
    std::vector<WorldPosition> givers;
    // It takes a new quest only when it meets the giver.
    if (botAI->rpgInfo.staysNearPlayer)
    {
        return givers;
    }

    for (TravelMgr::QuestGiverPlace const& place : sTravelMgr.GetValidQuestGivers(bot))
    {
        WorldPosition const giver(place.loc);
        if ((giver.GetMapId() != bot->GetMapId()) != isOtherMap ||
            (maxDistance && bot->GetExactDist2d(giver) > maxDistance) || botAI->IsQuestGiverBlocked(giver) ||
            !IsPlaceForBot(bot, giver.GetMapId(), giver.GetPositionX(), giver.GetPositionY(), QUEST_GIVER_RANGE,
                           place.areaId))
        {
            continue;
        }

        givers.push_back(giver);
    }

    return givers;
}

// As in cmangos, a quest giver counts as long as it has a quest for the bot. When the bot leaves without that quest,
// for example because the creature is dead, it does not come back for a while.
void NewRpgBaseAction::EndQuestGiverVisit()
{
    auto const* wander = std::get_if<NewRpgInfo::DoWanderNpc>(&botAI->rpgInfo.data);
    if (!wander || wander->giverPos == WorldPosition())
    {
        return;
    }

    // The giver of a quest that the player asked for is not here now.
    if (uint32 const questId = std::exchange(botAI->rpgInfo.questToFetch, 0);
        questId && bot->GetQuestStatus(questId) == QUEST_STATUS_NONE)
    {
        botAI->BlockQuest(questId, QUEST_BLOCK_NO_PATH);
    }

    std::vector<WorldPosition> const givers = GetQuestGivers();
    if (std::find(givers.begin(), givers.end(), wander->giverPos) != givers.end())
    {
        botAI->BlockQuestGiver(wander->giverPos, QUEST_GIVER_BLOCK_VISITED);
    }
}

// From cmangos (MoveToTravelTargetAction).
bool NewRpgBaseAction::WaitForGroup(WorldPosition const& dest)
{
    constexpr float NEAR_RANGE = 50.0f;
    constexpr float FAR_RANGE = 3000.0f;
    Group* group = bot->GetGroup();
    if (!group || !group->IsLeader(bot->GetGUID()) || bot->IsInCombat() || !urand(0, 1))
    {
        return false;
    }

    for (GroupReference* ref = group->GetFirstMember(); ref; ref = ref->next())
    {
        Player* member = ref->GetSource();
        if (member == bot || !botAI->IsSafe(member) || !member->IsAlive() || !member->isMoving())
        {
            continue;
        }

        if (PlayerbotAI* memberAI = GET_PLAYERBOT_AI(member); memberAI && !memberAI->HasFollowStrategy())
        {
            continue;
        }

        float distance = bot->GetExactDist(member);
        if (dest.GetMapId() == member->GetMapId())
        {
            distance = std::min(distance, member->GetExactDist(dest));
        }

        if (distance < NEAR_RANGE || distance > FAR_RANGE)
        {
            continue;
        }

        botAI->SetNextCheckDelay(sPlayerbotAIConfig.MaxWaitForMove * urand(80, 120) / 100);
        return true;
    }

    return false;
}

// From cmangos (HasUpgradeValue).
bool NewRpgBaseAction::HasUpgrade(uint32 entry)
{
    bool hasUpgrade = false;
    ForEachLoot(ObjectGuid::Create<HighGuid::Unit>(entry, uint32(1)), LOOT_CORPSE,
                [&](uint32 itemId, float /*chance*/)
                {
                    ItemTemplate const* proto = hasUpgrade ? nullptr : sObjectMgr->GetItemTemplate(itemId);
                    if (!proto || (proto->Class != ITEM_CLASS_WEAPON && proto->Class != ITEM_CLASS_ARMOR) ||
                        proto->RequiredLevel > bot->GetLevel())
                    {
                        return;
                    }

                    ItemUsage const usage = AI_VALUE2(ItemUsage, "item upgrade", std::to_string(itemId));
                    hasUpgrade = usage == ITEM_USAGE_EQUIP || usage == ITEM_USAGE_REPLACE;
                });
    return hasUpgrade;
}

// From cmangos (BossTravelDestination), but not into dungeons: there the dungeon finder brings the bots.
WorldPosition NewRpgBaseAction::SelectBossPos()
{
    constexpr float RANGE = 2000.0f;
    constexpr int32 CHANCE = 50;
    constexpr uint32 MAX_LEVELS_ABOVE = 3;
    // A look at all that a creature drops takes time.
    constexpr std::size_t TRIES = 3;
    if (!AI_VALUE(bool, "can fight boss") || !roll_chance_i(CHANCE))
    {
        return WorldPosition();
    }

    std::vector<TravelMgr::BossPlace> bosses;
    for (TravelMgr::BossPlace const& boss : sTravelMgr.GetBosses())
    {
        WorldPosition const pos(boss.loc);
        if (pos.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(pos) < RANGE &&
            sObjectMgr->GetCreatureTemplate(boss.entry)->maxlevel <= bot->GetLevel() + MAX_LEVELS_ABOVE &&
            CanHunt(boss.entry) &&
            IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(), RANGE, boss.areaId))
        {
            bosses.push_back(boss);
        }
    }

    Acore::Containers::RandomShuffle(bosses);
    for (std::size_t i = 0; i < std::min(bosses.size(), TRIES); ++i)
    {
        if (!HasUpgrade(bosses[i].entry))
        {
            continue;
        }

        WorldPosition const pos(bosses[i].loc);
        LOG_DEBUG("playerbots", "[New RPG] {} goes to the boss {} with {} members, {:.0f} yards away", bot->GetName(),
                  bosses[i].entry, bot->GetGroup()->GetMembersCount(), bot->GetExactDist2d(pos));
        sBotEventCounter.Add(bot, BotEvent::BOSS_TRIP);
        return pos;
    }

    return WorldPosition();
}

WorldPosition NewRpgBaseAction::SelectRandomGrindPos(Player* bot)
{
    // From cmangos: with broken gear only creatures that are five levels lower.
    constexpr uint32 EASY_LEVELS = 5;
    PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
    bool const isWeak = botAI && !botAI->GetAiObjectContext()->GetValue<bool>("can fight equal")->Get();
    std::vector<WorldLocation> const& locs = sTravelMgr.GetLocsPerLevelCache(
        isWeak ? std::max<uint32>(1, bot->GetLevel() - std::min<uint32>(EASY_LEVELS, bot->GetLevel() - 1))
               : bot->GetLevel());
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
        {
            inCity = true;
        }
    }

    for (auto& loc : locs)
    {
        if (bot->GetMapId() != loc.GetMapId())
        {
            continue;
        }

        if (bot->GetExactDist(loc) > 2500.0f)
        {
            continue;
        }

        if (!inCity && bot->GetMap()->GetZoneId(bot->GetPhaseMask(), loc.GetPositionX(), loc.GetPositionY(),
                                                loc.GetPositionZ()) != bot->GetZoneId())
        {
            continue;
        }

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
    {
        return dest;
    }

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
        {
            inCity = true;
        }
    }

    std::vector<WorldLocation> prepared_locs;
    for (auto& loc : locs)
    {
        if (bot->GetMapId() != loc.GetMapId())
        {
            continue;
        }

        float range = bot->GetLevel() <= 5 ? 500.0f : 2500.0f;
        if (bot->GetExactDist(loc) > range)
        {
            continue;
        }

        if (bot->GetExactDist(loc) < 50.0f)
        {
            continue;
        }

        if (!inCity && bot->GetMap()->GetZoneId(bot->GetPhaseMask(), loc.GetPositionX(), loc.GetPositionY(),
                                                loc.GetPositionZ()) != bot->GetZoneId())
        {
            continue;
        }

        prepared_locs.push_back(loc);
    }
    WorldPosition dest{};
    if (!prepared_locs.empty())
    {
        uint32 idx = urand(0, prepared_locs.size() - 1);
        dest = prepared_locs[idx];
    }

    if (!dest.IsValid())
    {
        return dest;
    }

    LOG_DEBUG("playerbots", "[New RPG] Bot {} select random inn keeper pos Map:{} X:{} Y:{} Z:{} ({} available in {})",
              bot->GetName(), dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(),
              prepared_locs.size(), locs.size());
    return dest;
}

// A player who hangs around in a town does now and then something for fun.
void NewRpgBaseAction::PlayEmoteWhileIdle()
{
    constexpr uint32 emotes[] = {EMOTE_ONESHOT_WAVE,  EMOTE_ONESHOT_LAUGH, EMOTE_ONESHOT_CHEER,
                                 EMOTE_ONESHOT_DANCE, EMOTE_ONESHOT_TALK,  EMOTE_ONESHOT_FLEX};
    // Not every time: mostly it just stands there. Nor while it sits.
    if (bot->IsStandState() && roll_chance_i(50))
    {
        bot->HandleEmoteCommand(emotes[urand(0, std::size(emotes) - 1)]);
    }
}

// From cmangos (RpgSpellAction), here only what is good for the bot itself.
bool NewRpgBaseAction::CastForFun()
{
    if (bot->getPowerType() != POWER_MANA || bot->GetPowerPct(POWER_MANA) < sPlayerbotAIConfig.MediumMana)
    {
        return false;
    }

    auto const isForFun = [this](SpellInfo const* spellInfo)
    {
        constexpr uint32 MAX_COOLDOWN = MINUTE * IN_MILLISECONDS;
        if (!spellInfo || spellInfo->IsPassive() || !spellInfo->IsPositive() || spellInfo->PowerType != POWER_MANA ||
            spellInfo->CalcPowerCost(bot, spellInfo->GetSchoolMask()) <= 0 || spellInfo->Reagent[0] > 0 ||
            spellInfo->GetRecoveryTime() > MAX_COOLDOWN || spellInfo->HasAura(SPELL_AURA_MOD_SHAPESHIFT) ||
            spellInfo->HasAura(SPELL_AURA_MOUNTED) || spellInfo->HasAura(SPELL_AURA_MOD_STEALTH))
        {
            return false;
        }

        return std::ranges::all_of(spellInfo->Effects,
                                   [](SpellEffectInfo const& effect)
                                   {
                                       return !effect.Effect || effect.Effect == SPELL_EFFECT_APPLY_AURA ||
                                              effect.Effect == SPELL_EFFECT_HEAL;
                                   });
    };
    std::vector<uint32> spells;
    for (auto const& [spellId, spell] : bot->GetSpellMap())
    {
        if (spell->State != PLAYERSPELL_REMOVED && spell->Active && isForFun(sSpellMgr->GetSpellInfo(spellId)))
        {
            spells.push_back(spellId);
        }
    }

    uint32 const chosen = spells.empty() ? 0 : spells[urand(0, spells.size() - 1)];
    return chosen && botAI->CanCastSpell(chosen, bot) && botAI->CastSpell(chosen, bot);
}

// From cmangos (RpgEmoteAction).
void NewRpgBaseAction::PlayEmoteAt(Creature* npc)
{
    constexpr int32 WORK_CHANCE = 25;
    constexpr int32 ANSWER_CHANCE = 50;
    constexpr int32 SPELL_CHANCE = 10;
    if (roll_chance_i(SPELL_CHANCE) && CastForFun())
    {
        return;
    }

    if (!npc || roll_chance_i(WORK_CHANCE))
    {
        bot->HandleEmoteCommand(EMOTE_ONESHOT_USE_STANDING);
        return;
    }

    bot->HandleEmoteCommand(TalkAction::GetRandomEmote(npc));
    if (roll_chance_i(ANSWER_CHANCE))
    {
        npc->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
    }
}

void NewRpgBaseAction::SitDownAtTimes()
{
    constexpr int32 CHANCE = 40;
    if (!roll_chance_i(CHANCE))
    {
        return;
    }

    // From cmangos (RpgUseAction): on a chair, when there is a free one.
    for (ObjectGuid const& guid : AI_VALUE(GuidVector, "nearest game objects"))
    {
        if (GameObject* object = botAI->GetGameObject(guid); object && object->isSpawned() &&
                                                             object->GetGoType() == GAMEOBJECT_TYPE_CHAIR &&
                                                             bot->IsWithinDistInMap(object, INTERACTION_DISTANCE))
        {
            object->Use(bot);
            if (bot->IsSitState())
            {
                return;
            }
        }
    }

    bot->SetStandState(UNIT_STAND_STATE_SIT);
}

void NewRpgBaseAction::EndHangingAround()
{
    LOG_DEBUG("playerbots", "[New RPG] {} hung around, {}", bot->GetName(), bot->IsSitState() ? "sitting" : "standing");
    if (bot->IsSitState())
    {
        bot->SetStandState(UNIT_STAND_STATE_STAND);
    }
}

// From cmangos RpgGetMailAction.
void NewRpgBaseAction::TakeMail()
{
    // The letters of a player's own character are for the player: some cost gold (cash on delivery).
    if (!bot->GetMailSize() || botAI->HasGameClientMaster() || sRandomPlayerbotMgr.IsFreeAlt(bot))
    {
        return;
    }

    botAI->RunInWorldThread(
        [](Player* bot)
        {
            PlayerbotAI* botAI = GET_PLAYERBOT_AI(bot);
            if (botAI->DoSpecificAction("mail", Event("rpg action", "take"), true))
            {
                botAI->DoSpecificAction("equip upgrades packet action", Event(), true);
            }
        });
}

std::vector<NewRpgInfo::CityStop> NewRpgBaseAction::SelectCityStops(
    std::vector<TravelMgr::CityPlaceType> const& errands, float range)
{
    using Place = TravelMgr::CityPlace;
    using Type = TravelMgr::CityPlaceType;
    using Kind = NewRpgInfo::StopKind;

    // A city that the bot likes twice as much counts as half as far away. Near ones do not differ much.
    constexpr float NEARBY = 1000.0f;
    std::vector<std::vector<Place> const*> cities;
    std::vector<float> lots;
    for (auto const& [zoneId, places] : sTravelMgr.GetCityPlaces(bot->GetTeamId()))
    {
        auto const weight = sPlayerbotAIConfig.RpgCityWeights.find(zoneId);
        WorldPosition const& pos = places.front().pos;
        auto const isMissing = [&places](Type type)
        { return std::ranges::find(places, type, &Place::type) == places.end(); };
        if (weight == sPlayerbotAIConfig.RpgCityWeights.end() || !weight->second ||
            !IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(), range) ||
            std::ranges::any_of(errands, isMissing))
        {
            continue;
        }

        float const distance = GetDistanceToPlace(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY());
        cities.push_back(&places);
        lots.push_back(float(weight->second) / (distance + NEARBY));
    }

    if (cities.empty())
    {
        return {};
    }

    size_t picked = 0;
    if (!errands.empty())
    {
        picked = std::ranges::max_element(lots) - lots.begin();
    }
    else
    {
        for (float lot = frand(0.0f, std::accumulate(lots.begin(), lots.end(), 0.0f));
             picked + 1 < lots.size() && lot > lots[picked]; ++picked)
        {
            lot -= lots[picked];
        }
    }

    // Each stop is one of the three nearest to the one before it, so the bot does not run through the whole city.
    constexpr size_t NEAREST = 3;
    std::vector<Place> const& places = *cities[picked];
    WorldPosition last(places[urand(0, places.size() - 1)].pos);
    std::vector<std::pair<Kind, Type>> plan;
    for (Type const errand : errands)
    {
        plan.push_back({Kind::Visit, errand});
    }

    if (errands.empty())
    {
        // As players do: errands, a look here and there, and a pause, in no order. The time of the activity ends the
        // visit (RpgStatusMinMinutes and RpgStatusMaxMinutes), so there are more stops than the bot needs.
        constexpr size_t STOPS = 45;
        struct Lot
        {
            Kind kind;
            Type type;
            uint32 weight;
        };
        Lot const kinds[] = {{Kind::Visit, Type::Other, sPlayerbotAIConfig.RpgCityWeightRandomNpc},
                             {Kind::Visit, Type::Mailbox, sPlayerbotAIConfig.RpgCityWeightMail},
                             {Kind::Visit, Type::Bank, sPlayerbotAIConfig.RpgCityWeightBank},
                             {Kind::Visit, Type::Auctioneer, sPlayerbotAIConfig.RpgCityWeightAh},
                             {Kind::Idle, Type::Other, sPlayerbotAIConfig.RpgCityWeightIdle},
                             {Kind::Craft, Type::Other, sPlayerbotAIConfig.RpgCityWeightCraft}};
        uint32 const sum = std::accumulate(std::begin(kinds), std::end(kinds), 0u,
                                           [](uint32 total, Lot const& lot) { return total + lot.weight; });
        if (!sum)
        {
            return {};
        }

        for (size_t i = 0; i < STOPS; ++i)
        {
            uint32 left = urand(1, sum);
            Lot const* lot = std::begin(kinds);
            for (; left > lot->weight; ++lot)
            {
                left -= lot->weight;
            }

            plan.push_back({lot->kind, lot->type});
        }

        // These have a purpose: once, and early in the visit.
        constexpr uint32 EARLY = 5;
        auto const addErrand = [&plan](Type type) { plan.insert(plan.begin() + urand(0, EARLY), {Kind::Visit, type}); };
        if (GuildOrderMgr::MayUseBank(bot->GetGuildId()) && sGuildOrderMgr.HasBankTab(bot->GetGuildId()))
        {
            addErrand(Type::GuildVault);
        }

        // As in cmangos ("should travel named" petition and tabard), but only with a visit to a city.
        constexpr uint32 GUILD_CHARTER = 5863;
        constexpr uint32 GUILD_TABARD = 5976;
        if (botAI->HasStrategy("guild", BOT_STATE_NON_COMBAT) &&
            (bot->GetGuildId() ? !bot->HasItemCount(GUILD_TABARD)
                               : bot->HasItemCount(GUILD_CHARTER) || BuyPetitionAction::canBuyPetition(bot)))
        {
            addErrand(bot->GetGuildId() ? Type::TabardVendor : Type::GuildMaster);
        }
    }

    // A bot buys nothing while it has mail ("auction buy"), and what it buys comes by mail.
    std::pair const auctioneer(Kind::Visit, Type::Auctioneer);
    std::pair const mailbox(Kind::Visit, Type::Mailbox);
    auto itr = std::ranges::find(plan, auctioneer);
    if (itr != plan.end() && AI_VALUE(bool, "can get mail"))
    {
        itr = plan.insert(itr, mailbox) + 1;
    }

    for (; itr != plan.end(); itr = std::find(itr, plan.end(), auctioneer))
    {
        itr = plan.insert(itr + 1, mailbox) + 1;
    }

    std::vector<NewRpgInfo::CityStop> stops;
    // In front of the place, or beside the last one, and not on the same spot as the other bots.
    auto const addStop = [&](Kind kind, Type type)
    {
        bool const isVisit = kind == Kind::Visit;
        float const angle = last.GetOrientation() + frand(-1.0f, 1.0f);
        float const distance = isVisit ? frand(2.5f, 4.5f) : frand(5.0f, 9.0f);
        WorldPosition const pos(
            last.GetMapId(), last.GetPositionX() + distance * std::cos(angle),
            last.GetPositionY() + distance * std::sin(angle), last.GetPositionZ(),
            isVisit ? Position::NormalizeOrientation(angle + float(M_PI)) : frand(0.0f, 2.0f * float(M_PI)));
        stops.push_back({pos, last, type, kind});
    };

    // It makes something beside a forge or a fire, when it needs one.
    bool const isCrafting = std::ranges::any_of(plan, [](auto const& stop) { return stop.first == Kind::Craft; });
    std::unordered_set<uint32> const focuses =
        isCrafting ? SpellToCraftValue::GetWantedFocuses(botAI) : std::unordered_set<uint32>();
    for (auto const& [kind, plannedType] : plan)
    {
        Type const type = kind == Kind::Craft && !focuses.empty() ? Type::Workplace : plannedType;
        if (kind != Kind::Visit && type != Type::Workplace)
        {
            addStop(kind, type);
            continue;
        }

        std::vector<Place const*> closest;
        for (Place const& place : places)
        {
            if (place.type == type && last.GetExactDistSq(&place.pos) > 1.0f &&
                (type != Type::Workplace || focuses.contains(place.focusId)))
            {
                closest.push_back(&place);
            }
        }

        if (closest.empty())
        {
            if (kind == Kind::Craft)
            {
                addStop(kind, plannedType);
            }

            continue;
        }

        size_t const count = std::min(NEAREST, closest.size());
        auto const isNearer = [&last](Place const* a, Place const* b)
        { return last.GetExactDistSq(&a->pos) < last.GetExactDistSq(&b->pos); };
        std::partial_sort(closest.begin(), closest.begin() + count, closest.end(), isNearer);
        last = closest[urand(0, count - 1)]->pos;
        addStop(kind, type);
    }

    std::reverse(stops.begin(), stops.end());
    return stops;
}

WorldPosition NewRpgBaseAction::SelectVendor(bool isToRepair, float range)
{
    TravelMgr::VendorPlaces const& maps = sTravelMgr.GetVendorPlaces(bot->GetTeamId());
    auto const places = maps.find(bot->GetMapId());
    if (places == maps.end())
    {
        return {};
    }

    std::vector<WorldPosition const*> vendors;
    std::vector<float> distances;
    for (TravelMgr::VendorPlace const& place : places->second)
    {
        WorldPosition const& pos = place.pos;
        if (!(isToRepair ? place.repairs : place.sells) ||
            !IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(), range, place.areaId))
        {
            continue;
        }

        vendors.push_back(&pos);
        distances.push_back(bot->GetExactDist2d(pos));
    }

    return vendors.empty() ? WorldPosition() : *vendors[PickByDistance(distances, /*isNearestOnly*/ true)];
}

WorldPosition NewRpgBaseAction::SelectTrainer(Trainer::Type type, float range)
{
    std::vector<QuestPlace> places;
    for (std::vector<uint32> const& entries : PlayerbotFactory::GetTrainerGroups(bot))
    {
        Trainer::Trainer const* trainer = sObjectMgr->GetTrainer(entries.front());
        auto const canLearn = [&](Trainer::Spell const& spell)
        { return PlayerbotFactory::CanLearnFrom(bot, trainer, spell); };
        if (!trainer || trainer->GetTrainerType() != type || !trainer->IsTrainerValidForPlayer(bot) ||
            std::ranges::none_of(trainer->GetSpells(), canLearn))
        {
            continue;
        }

        for (uint32 const entry : entries)
        {
            if (!RefusesBusiness(bot, entry))
            {
                AddQuestPlace(places, int32(entry), 0, /*isPrey*/ false, /*otherMaps*/ !range);
            }
        }
    }

    return PickPlaceWithin(places, range);
}

WorldPosition NewRpgBaseAction::PickPlaceWithin(std::vector<QuestPlace>& places, float range)
{
    std::erase_if(places, [range](QuestPlace const& place) { return range && place.distance > range; });
    return places.empty() ? WorldPosition() : PickQuestPlace(places).pos;
}

WorldPosition NewRpgBaseAction::SelectMailbox(float range)
{
    static std::vector<int32> const mailboxes = []()
    {
        std::vector<int32> entries;
        for (auto const& [entry, object] : *sObjectMgr->GetGameObjectTemplates())
        {
            if (object.type == GAMEOBJECT_TYPE_MAILBOX)
            {
                entries.push_back(-int32(entry));
            }
        }

        return entries;
    }();

    std::vector<QuestPlace> places;
    for (int32 const entry : mailboxes)
    {
        // Those in the towns of the other side have its faction.
        GameObjectTemplateAddon const* addon = sObjectMgr->GetGameObjectTemplateAddon(-entry);
        FactionTemplateEntry const* faction = addon ? sFactionTemplateStore.LookupEntry(addon->faction) : nullptr;
        if (faction && faction->IsHostileTo(*bot->GetFactionTemplateEntry()))
        {
            continue;
        }

        AddQuestPlace(places, entry, 0, /*isPrey*/ false, /*otherMaps*/ false);
    }

    return PickPlaceWithin(places, range);
}

WorldPosition NewRpgBaseAction::SelectBanker(float range)
{
    static std::vector<uint32> const bankers = []()
    {
        std::vector<uint32> entries;
        for (auto const& [entry, creature] : *sObjectMgr->GetCreatureTemplates())
        {
            if (creature.npcflag & UNIT_NPC_FLAG_BANKER)
            {
                entries.push_back(entry);
            }
        }

        return entries;
    }();

    std::vector<QuestPlace> places;
    for (uint32 const entry : bankers)
    {
        if (!RefusesBusiness(bot, entry))
        {
            AddQuestPlace(places, int32(entry), 0, /*isPrey*/ false, /*otherMaps*/ false);
        }
    }

    return PickPlaceWithin(places, range);
}

WorldPosition NewRpgBaseAction::SelectVendorOf(std::vector<uint32> const& items, float range)
{
    std::vector<QuestPlace> places;
    for (uint32 const itemId : items)
    {
        for (uint32 const vendor : sItemSourceMgr.GetVendors(itemId))
        {
            if (!RefusesBusiness(bot, vendor))
            {
                AddQuestPlace(places, int32(vendor), 0, /*isPrey*/ false, /*otherMaps*/ false);
            }
        }
    }

    return PickPlaceWithin(places, range);
}

bool NewRpgBaseAction::CanHunt(uint32 entry)
{
    QuestEntry const prey{0, int32(entry), /*isVendor*/ false, /*isExtra*/ false};
    return IsPrey(bot, prey) && IsQuestEntryPossible(bot, nullptr, prey, AI_VALUE(bool, "can fight elite"));
}

// cmangos GatherTravelDestination: also the creatures with a skin, herbs or ore.
bool NewRpgBaseAction::StartGatherTrip()
{
    std::vector<uint32> skills;
    for (uint32 const skillId : GatherNodeMgr::SKILLS)
    {
        if (botAI->HasSkill(SkillType(skillId)))
        {
            skills.push_back(skillId);
        }
    }

    Acore::Containers::RandomShuffle(skills);
    for (uint32 const skillId : skills)
    {
        NewRpgInfo::DoGather trip;
        std::vector<QuestPlace> places;
        for (bool const otherMaps : {false, true})
        {
            if (!places.empty())
            {
                break;
            }

            for (GatherSource const& source : sGatherNodeMgr.GetSources(skillId))
            {
                bool const isCreature = source.entry > 0;
                if (!GatherNodeMgr::IsOfLevel(bot->GetSkillValue(skillId), source.reqSkillValue) ||
                    (isCreature && !CanHunt(source.entry)))
                {
                    continue;
                }

                if (isCreature)
                {
                    trip.prey.insert(source.entry);
                }

                AddQuestPlace(places, source.entry, 0, isCreature, otherMaps);
            }
        }

        if (places.empty())
        {
            continue;
        }

        QuestPlace const& picked = PickQuestPlace(places);
        trip.place = picked.pos;
        if (!picked.isPrey)
        {
            // Once there it takes everything of its level, herbs and ore.
            trip.prey.clear();
            for (uint32 const other : skills)
            {
                for (GatherSource const& source : sGatherNodeMgr.GetSources(other))
                {
                    if (source.entry < 0 && GatherNodeMgr::IsOfLevel(bot->GetSkillValue(other), source.reqSkillValue))
                    {
                        trip.entries.insert(-source.entry);
                    }
                }
            }
        }

        LOG_DEBUG("playerbots", "[New RPG] {} (level {}) goes {:.0f} yards to gather with skill {}: {} {}",
                  bot->GetName(), bot->GetLevel(), picked.distance, skillId, picked.isPrey ? "creature" : "object",
                  std::abs(picked.entry));
        botAI->rpgInfo.ChangeToGatherTrip(std::move(trip));
        return true;
    }

    return false;
}

bool NewRpgBaseAction::CanExplore(uint32 areaId)
{
    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    int32 const level = sTravelMgr.GetAreaLevel(areaId);
    if (!area || level <= 0 || level > int32(bot->GetLevel()) || NewRpgHelpers::IsAreaExplored(bot, areaId))
    {
        return false;
    }

    // The towns of the other side. Not in cmangos.
    AreaTableEntry const* zone = area->zone ? sAreaTableStore.LookupEntry(area->zone) : area;
    uint32 const enemy = bot->GetTeamId() == TEAM_ALLIANCE ? AREATEAM_HORDE : AREATEAM_ALLY;
    return area->team != enemy && (!zone || zone->team != enemy);
}

std::optional<WorldPosition> NewRpgBaseAction::GetExplorePlace(uint32 areaId, WorldPosition const& start, float range)
{
    if (!CanExplore(areaId))
    {
        return std::nullopt;
    }

    WorldPosition const pos = sTravelMgr.GetRandomCreaturePlace(areaId);
    if (range && (pos.GetMapId() != start.GetMapId() || pos.GetExactDist2d(start) > range))
    {
        return std::nullopt;
    }

    if (!IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY(), 0.0f, areaId))
    {
        return std::nullopt;
    }

    return pos;
}

// cmangos ExploreTravelDestination. The limit of the distance is not in cmangos.
bool NewRpgBaseAction::StartExploring(WorldPosition const& start, float range, uint32 found)
{
    // After the first area only to others nearby.
    constexpr float NEXT_AREA_RANGE = 1000.0f;
    std::vector<NewRpgInfo::GoExplore> trips;
    std::vector<float> distances;
    for (uint32 const areaId : sTravelMgr.GetExploreAreas())
    {
        std::optional<WorldPosition> const pos = GetExplorePlace(areaId, start, range);
        if (!pos)
        {
            continue;
        }

        float const distance = GetDistanceToPlace(bot, pos->GetMapId(), pos->GetPositionX(), pos->GetPositionY());
        if (found && (pos->GetMapId() != bot->GetMapId() || distance > NEXT_AREA_RANGE))
        {
            continue;
        }

        trips.push_back({*pos, areaId, found, start, range});
        distances.push_back(distance);
    }

    if (trips.empty())
    {
        return false;
    }

    std::size_t const picked = PickByDistance(distances);
    NewRpgInfo::GoExplore const& trip = trips[picked];
    LOG_DEBUG("playerbots", "[New RPG] {} (level {}) goes {:.0f} yards to discover area {}, {} areas to choose from",
              bot->GetName(), bot->GetLevel(), distances[picked], trip.areaId, trips.size());
    botAI->rpgInfo.ChangeToGoExplore(trip);
    return true;
}

std::vector<QuestPlace> NewRpgBaseAction::GetPlacesForBot(std::vector<WorldPosition> const& positions)
{
    std::vector<QuestPlace> places;
    for (WorldPosition const& pos : positions)
    {
        if (IsPlaceForBot(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY()))
        {
            places.push_back({pos, 0, GetDistanceToPlace(bot, pos.GetMapId(), pos.GetPositionX(), pos.GetPositionY())});
        }
    }

    return places;
}

WorldPosition NewRpgBaseAction::SelectFishSpot()
{
    if (bot->GetMap()->Instanceable() || !bot->GetSkillValue(SKILL_FISHING) || AI_VALUE(uint8, "bag space") > 80)
    {
        return {};
    }

    // A random bot gets a pole when it starts.
    if (!FishingHelpers::FindFishingPole(bot) &&
        (!sRandomPlayerbotMgr.IsRandomBot(bot) || !bot->GetFreeInventorySpace()))
    {
        return {};
    }

    // As for the grind places: in the area, or at least not far from it.
    constexpr float NEAR_RANGE = 1000.0f;
    constexpr float FAR_RANGE = 2500.0f;
    WorldPosition const spot = sTravelMgr.GetFishingSpot(bot, NEAR_RANGE);
    return spot != WorldPosition() ? spot : sTravelMgr.GetFishingSpot(bot, FAR_RANGE);
}

bool NewRpgBaseAction::SelectRandomFlightTaxiNode(uint32& flightMasterEntry, WorldPosition& flightMasterPos,
                                                  std::vector<uint32>& path)
{
    TravelMgr::FlightMasterInfo const* info = sTravelMgr.GetNearestFlightMasterInfo(bot);
    if (!info)
    {
        return false;
    }

    std::vector<std::vector<uint32>> availablePaths = sTravelMgr.GetOptimalFlightDestinations(bot);
    if (availablePaths.empty())
    {
        return false;
    }

    flightMasterEntry = info->templateEntry;
    flightMasterPos = info->pos;
    path = availablePaths[urand(0, availablePaths.size() - 1)];
    LOG_DEBUG("playerbots", "[New RPG] Bot {} select random flight taxi node from:{} (node {}) to:{} ({} available)",
              bot->GetName(), flightMasterEntry, path[0], path[path.size() - 1], availablePaths.size());
    return true;
}

bool NewRpgBaseAction::RandomChangeStatus(std::vector<NewRpgStatus> candidateStatus)
{
    // What the player asked for goes also with a weight of 0.
    NewRpgStatus const only = botAI->rpgInfo.only;
    auto const getWeight = [only](NewRpgStatus status) -> uint32
    { return only == RPG_STATUS_END ? sPlayerbotAIConfig.RpgStatusProbWeight[status] : status == only; };

    std::vector<NewRpgStatus> availableStatus;
    uint32 probSum = 0;
    for (NewRpgStatus status : candidateStatus)
    {
        if (!getWeight(status))
        {
            continue;
        }

        if (CheckRpgStatusAvailable(status))
        {
            availableStatus.push_back(status);
            probSum += getWeight(status);
        }
    }
    // cmangos TravelStrategy: a bot without money does something for it, not for fun.
    auto const isGrind = [](NewRpgStatus status) { return status == RPG_GO_GRIND || status == RPG_DO_GRIND_NEAR; };
    auto const isForMoney = [&isGrind](NewRpgStatus status) { return status == RPG_DO_QUEST || isGrind(status); };
    if (std::ranges::any_of(availableStatus, isForMoney) && AI_VALUE(bool, "should get money"))
    {
        std::erase_if(availableStatus, std::not_fn(isForMoney));
        probSum = 0;
        for (NewRpgStatus status : availableStatus)
        {
            probSum += getWeight(status);
        }
    }

    // As a player: quest after quest, but nothing else twice in a row when there is a choice.
    NewRpgStatus const last = botAI->rpgInfo.lastActivity;
    auto const isRepeat = [last, &isGrind](NewRpgStatus status)
    { return status != RPG_DO_QUEST && (status == last || (isGrind(status) && isGrind(last))); };
    if (!std::ranges::all_of(availableStatus, isRepeat))
    {
        std::erase_if(availableStatus, isRepeat);
        probSum = 0;
        for (NewRpgStatus status : availableStatus)
        {
            probSum += getWeight(status);
        }
    }

    if (availableStatus.empty() || probSum == 0)
    {
        botAI->rpgInfo.ChangeToDoRest();
        bot->SetStandState(UNIT_STAND_STATE_SIT);
        return true;
    }
    NewRpgStatus chosenStatus = RPG_STATUS_END;

    // The RpgStatusProbWeight lottery chooses the status.
    uint32 rand = urand(1, probSum);
    uint32 accumulate = 0;
    for (NewRpgStatus status : availableStatus)
    {
        accumulate += getWeight(status);
        if (accumulate >= rand)
        {
            chosenStatus = status;
            break;
        }
    }

    float const minMinutes = sPlayerbotAIConfig.RpgStatusMinMinutes[chosenStatus];
    float const maxMinutes = std::max(minMinutes, sPlayerbotAIConfig.RpgStatusMaxMinutes[chosenStatus]);
    float const minutes = frand(minMinutes, maxMinutes);
    LOG_DEBUG("playerbots",
              "[New RPG] {} (level {}) draws activity {} for {:.1f} minutes, after activity {}, {} to choose from",
              bot->GetName(), bot->GetLevel(), uint32(chosenStatus), minutes, uint32(last), availableStatus.size());
    botAI->rpgInfo.StartActivity(chosenStatus, uint32(minutes * MINUTE * IN_MILLISECONDS));
    return StartStatus(chosenStatus);
}

bool NewRpgBaseAction::StartStatus(NewRpgStatus status)
{
    switch (status)
    {
        case RPG_DO_GRIND_NEAR:
        {
            botAI->rpgInfo.ChangeToDoGrindNear(WorldPosition(bot));
            return true;
        }
        case RPG_DO_WANDER_NPC:
        {
            botAI->rpgInfo.ChangeToDoWanderNpc();
            return true;
        }
        case RPG_GO_GRIND:
        {
            WorldPosition pos = SelectBossPos();
            if (pos == WorldPosition())
            {
                pos = SelectRandomGrindPos(bot);
            }

            if (pos != WorldPosition())
            {
                botAI->rpgInfo.ChangeToGoGrind(pos);
                return true;
            }
            return false;
        }
        case RPG_GO_INN_OR_VILLAGE:
        {
            WorldPosition pos = SelectRandomCampPos(bot);
            if (pos != WorldPosition())
            {
                botAI->rpgInfo.ChangeToGoInnOrVillage(pos);
                return true;
            }
            return false;
        }
        case RPG_DO_QUEST:
        {
            std::vector<QuestChoice> choices;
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
                {
                    continue;
                }

                std::vector<QuestPlace> const places = GetQuestPlaces(questId);
                if (!places.empty())
                {
                    choices.push_back(GetQuestChoice(bot, questId, places));
                }
            }

            // Now and then only a class quest, when the bot has one, as in cmangos.
            auto const isClassQuest = [](QuestChoice const& choice)
            { return sObjectMgr->GetQuestTemplate(choice.questId)->GetRequiredClasses() != 0; };
            if (!urand(0, CLASS_QUEST_ROLL) && std::any_of(choices.begin(), choices.end(), isClassQuest))
            {
                std::erase_if(choices, std::not_fn(isClassQuest));
                freeSlots = 0;
            }

            std::vector<float> costs = PreferEasyQuests(choices);
            std::vector<float> distances;
            for (QuestChoice const& choice : choices)
            {
                distances.push_back(choice.distance);
            }

            // Without any choice, the quest givers at any distance.
            std::vector<WorldPosition> givers;
            uint32 const neededSlots = GetNeededQuestSlots(AI_VALUE(bool, "can fight equal"));
            // A weak bot takes only grey quests, and the list of givers has none of those.
            if (choices.empty() && freeSlots >= neededSlots && AI_VALUE(bool, "can fight equal"))
            {
                givers = GetQuestGivers();
                // As in cmangos also over the sea, when there is none on this continent.
                if (givers.empty())
                {
                    givers = GetQuestGivers(0.0f, /*isOtherMap*/ true);
                }
            }

            for (WorldPosition const& giver : givers)
            {
                distances.push_back(
                    GetDistanceToPlace(bot, giver.GetMapId(), giver.GetPositionX(), giver.GetPositionY()));
                costs.push_back(GetTripCost(distances.back()));
            }

            if (distances.empty())
            {
                return false;
            }

            size_t const picked = PickByCost(costs, distances);
            if (picked >= choices.size())
            {
                // GO_INN_OR_VILLAGE becomes DO_WANDER_NPC at the quest giver.
                LOG_DEBUG("playerbots", "[New RPG] {} goes to a quest giver at {:.0f} yards, with {} quests to work on",
                          bot->GetName(), distances[picked], choices.size());
                botAI->rpgInfo.ChangeToGoInnOrVillage(givers[picked - choices.size()], /*toQuestGiver*/ true);
                return true;
            }

            QuestChoice const& choice = choices[picked];
            LOG_DEBUG("playerbots",
                      "[New RPG] {} (level {}) goes for quest {}, {}, levels {}, {:.0f} yards, cost "
                      "{:.0f}, {} to choose from",
                      bot->GetName(), bot->GetLevel(), choice.questId, choice.isFinished ? "finished" : "open",
                      choice.levels, choice.distance, costs[picked], choices.size());
            botAI->rpgInfo.ChangeToDoQuest(choice.questId);
            return true;
        }
        case RPG_GO_TRAVEL_FLIGHT:
        {
            uint32 flightMasterEntry = 0;
            WorldPosition flightMasterPos;
            std::vector<uint32> path;
            if (SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path))
            {
                botAI->rpgInfo.ChangeToGoTravelFlight(flightMasterEntry, flightMasterPos, path);
                return true;
            }
            return false;
        }
        case RPG_DO_GATHER:
            return StartGatherTrip();
        case RPG_GO_CITY:
        {
            std::vector<NewRpgInfo::CityStop> stops = SelectCityStops();
            if (stops.empty())
            {
                return false;
            }

            WorldPosition const& first = stops.back().pos;
            LOG_DEBUG("playerbots",
                      "[New RPG] {} (level {}) goes to the city on map {} at ({:.0f},{:.0f},{:.0f}), {:.0f} "
                      "yards, {} stops",
                      bot->GetName(), bot->GetLevel(), first.GetMapId(), first.GetPositionX(), first.GetPositionY(),
                      first.GetPositionZ(), WorldPosition(bot).distance(first), stops.size());
            botAI->rpgInfo.ChangeToGoCity(std::move(stops));
            botAI->rpgInfo.lastCityVisit = getMSTime();
            return true;
        }
        case RPG_GO_FISH:
        {
            WorldPosition const spot = SelectFishSpot();
            if (spot == WorldPosition() || !FishingHelpers::GetFishingPole(bot))
            {
                return false;
            }

            LOG_DEBUG("playerbots",
                      "[New RPG] {} (level {}) goes to fish on map {} at ({:.0f},{:.0f},{:.0f}), {:.0f} "
                      "yards",
                      bot->GetName(), bot->GetLevel(), spot.GetMapId(), spot.GetPositionX(), spot.GetPositionY(),
                      spot.GetPositionZ(), bot->GetExactDist2d(&spot));
            botAI->rpgInfo.ChangeToGoFish(spot);
            return true;
        }
        case RPG_GO_EXPLORE:
            return StartExploring(WorldPosition(bot), sPlayerbotAIConfig.ExploreMaxDistance);
        case RPG_IDLE:
        {
            botAI->rpgInfo.ChangeToIdle();
            return true;
        }
        case RPG_DO_REST:
        {
            botAI->rpgInfo.ChangeToDoRest();
            bot->SetStandState(UNIT_STAND_STATE_SIT);
            return true;
        }
        case RPG_GO_OUTDOOR_PVP:
        {
            botAI->rpgInfo.ChangeToGoOutdoorPvp();
            return true;
        }
        default:
        {
            botAI->rpgInfo.ChangeToDoRest();
            bot->SetStandState(UNIT_STAND_STATE_SIT);
            return true;
        }
    }
    return false;
}

// cmangos ShouldTravelNamedValue "city": above level 5, and only in a part of each hour.
bool NewRpgBaseAction::IsTimeForCity()
{
    constexpr uint32 CITY_LEVEL_MIN = 6;
    constexpr uint32 PAUSE = HOUR * IN_MILLISECONDS;
    uint32& lastVisit = botAI->rpgInfo.lastCityVisit;
    // It is not saved. So that not all bots go at once after a start of the server, each has another time.
    if (!lastVisit)
    {
        lastVisit = getMSTime() - urand(1, PAUSE);
    }

    return bot->GetLevel() >= CITY_LEVEL_MIN && !bot->GetMap()->Instanceable() &&
           (botAI->rpgInfo.only == RPG_GO_CITY || GetMSTimeDiffToNow(lastVisit) >= PAUSE);
}

bool NewRpgBaseAction::CheckRpgStatusAvailable(NewRpgStatus status)
{
    // In a city a bot trades and uses the guild bank. Not with the things of a player.
    if ((status == RPG_GO_CITY || status == RPG_GO_OUTDOOR_PVP) && !sRandomPlayerbotMgr.IsRandomBot(bot) &&
        botAI->rpgInfo.only != status)
    {
        return false;
    }

    switch (status)
    {
        case RPG_IDLE:
            return true;
        case RPG_DO_REST:
            return !bot->isSwimming();
        case RPG_DO_GRIND_NEAR:
        {
            Unit* target = AI_VALUE(Unit*, "grind target");
            return target != nullptr;
        }
        case RPG_GO_GRIND:
        {
            WorldPosition pos = SelectRandomGrindPos(bot);
            return pos != WorldPosition();
        }
        case RPG_GO_INN_OR_VILLAGE:
        {
            WorldPosition pos = SelectRandomCampPos(bot);
            return pos != WorldPosition();
        }
        case RPG_DO_WANDER_NPC:
        {
            GuidVector possibleTargets = AI_VALUE(GuidVector, "possible new rpg targets");
            return possibleTargets.size() >= 3;
        }
        case RPG_DO_QUEST:
        {
            uint32 freeSlots = 0;
            for (uint8 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            {
                uint32 const questId = bot->GetQuestSlotQuestId(slot);
                if (!questId)
                {
                    ++freeSlots;
                }
                else if (!botAI->IsQuestBlocked(questId) && !NewRpgHelpers::IsQuestTooHardForNow(bot, questId) &&
                         !GetQuestPlaces(questId).empty())
                {
                    return true;
                }
            }

            return AI_VALUE(bool, "can fight equal") && freeSlots >= GetNeededQuestSlots(/*isHealthy*/ true) &&
                   (!GetQuestGivers().empty() || !GetQuestGivers(0.0f, /*isOtherMap*/ true).empty());
        }
        case RPG_DO_GATHER:
        {
            // No point farming with (nearly) full bags - the loot pipeline
            // can't store the harvest (see StoreLootAction).
            constexpr uint8 FULL_BAGS = 80;
            // The areas around a starter zone count as fit for each bot (GetAreaLevelMax). Right for a quest, but
            // for some herbs a low bot does not leave its starter zone. Not in cmangos.
            return bot->GetLevel() >= uint32(AREA_LEVEL_MIN) && !bot->GetMap()->Instanceable() &&
                   std::any_of(std::begin(GatherNodeMgr::SKILLS), std::end(GatherNodeMgr::SKILLS),
                               [this](uint32 skillId) { return botAI->HasSkill(SkillType(skillId)); }) &&
                   AI_VALUE(uint8, "bag space") <= FULL_BAGS;
        }
        case RPG_GO_EXPLORE:
        {
            // Not in cmangos: a low bot first does its quests, and the way to an easy area can lead past strong
            // enemies.
            constexpr uint32 EXPLORE_LEVEL_MIN = 7;
            if (bot->GetLevel() < EXPLORE_LEVEL_MIN || bot->GetMap()->Instanceable())
            {
                return false;
            }

            std::vector<uint32> const& areas = sTravelMgr.GetExploreAreas();
            return std::any_of(
                areas.begin(), areas.end(), [this](uint32 areaId)
                { return GetExplorePlace(areaId, WorldPosition(bot), sPlayerbotAIConfig.ExploreMaxDistance); });
        }
        case RPG_GO_CITY:
            return IsTimeForCity() && !SelectCityStops().empty();
        case RPG_GO_FISH:
            return SelectFishSpot() != WorldPosition();
        case RPG_GO_TRAVEL_FLIGHT:
        {
            uint32 flightMasterEntry = 0;
            WorldPosition flightMasterPos;
            std::vector<uint32> path;
            return SelectRandomFlightTaxiNode(flightMasterEntry, flightMasterPos, path);
        }
        case RPG_GO_OUTDOOR_PVP:
        {
            if (!bot->IsPvP())
            {
                return false;
            }
            uint32 zoneId = bot->GetZoneId();
            if (zoneId == AREA_NAGRAND)
            {
                return false;
            }

            OutdoorPvP* outdoorPvP = sOutdoorPvPMgr->GetOutdoorPvPToZoneId(zoneId);
            return outdoorPvP != nullptr;
        }
        default:
            return false;
    }
    return false;
}
