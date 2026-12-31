/*
 * This file is part of the mod-playerbots module for AzerothCore. See AUTHORS file for Copyright
 * information; released under GNU GPL v2 license, redistribute/modify under version 2 of the License,
 * or (at your option) any later version.
 */

/*
 * Ported from the CMaNGOS playerbots project (https://github.com/cmangos/playerbots), GPL v2,
 * with modifications for AzerothCore.
 * Original authors:
 *   ike3 <ike@email.org> - original author
 *   Sebastiaan Keek (mostlikely4r) <sebastiaan.keek@gmail.com>
 */

#ifndef PLAYERBOTS_PERFMONITOR_H
#define PLAYERBOTS_PERFMONITOR_H

#include "Define.h"
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

class AiNamedObject;
class Event;

enum PerformanceMetric
{
    PERF_MON_TRIGGER,
    PERF_MON_VALUE,
    PERF_MON_ACTION,
    // Whether an action is useful, and whether it is possible.
    PERF_MON_CHECK,
    PERF_MON_MULTIPLIER,
    // What the server does for the bots outside of their turns.
    PERF_MON_RNDBOT,
    // The turns of the bots.
    PERF_MON_TOTAL
};

/// All times are in microseconds.
struct PerformanceData
{
    uint64 minTime = 0;
    uint64 maxTime = 0;
    uint64 totalTime = 0;
    uint64 count = 0;
    // How often a multiplier stopped an action.
    uint64 blocks = 0;

    /// Adds one measurement.
    void Add(uint64 elapsed);
    /// Adds the measurements of another one.
    void Add(PerformanceData const& other);
};

struct PerformanceTree;

/// One thing that was measured. Its parent is what called it.
struct PerformanceNode
{
    /// A node below `parent`, without a time yet.
    PerformanceNode(PerformanceTree* tree, PerformanceNode* parent, PerformanceMetric metric, std::string name)
        : tree(tree), parent(parent), metric(metric), name(std::move(name))
    {
    }

    PerformanceTree* tree;
    PerformanceNode* parent;
    PerformanceMetric metric;
    std::string name;
    PerformanceData data;
    std::map<PerformanceMetric, std::map<std::string, std::unique_ptr<PerformanceNode>, std::less<>>> children;
};

/// Everything that was measured on one map. Each map has its own lock, so the maps do not wait for each other.
struct PerformanceTree
{
    /// An empty tree for this map.
    explicit PerformanceTree(uint32 mapId) : mapId(mapId), root(this, nullptr, PERF_MON_TOTAL, "") {}

    uint32 mapId;
    std::mutex lock;
    PerformanceNode root;
};

/// The measured times of "pmon", ready to show.
struct PerformanceTable
{
    std::map<PerformanceMetric, std::map<std::string, PerformanceData>> rows;
    // Without the time that is part of another one of the same kind.
    std::map<PerformanceMetric, PerformanceData> totals;
};

/// How "pmon" shows its table.
struct PerfMonitorView
{
    // For one update of the server, and not since the start.
    bool perTick = false;
    // With everything that called it.
    bool fullStack = false;
    // Each map apart.
    bool showMap = false;
};

/// Measures what costs time: the parts of the bots, for "pmon" and "rndbot stats".
class PerfMonitor
{
public:
    // The world thread, and everything else outside of the turn of a bot.
    static constexpr uint32 NO_MAP = std::numeric_limits<uint32>::max();

    /// The only one, for the whole server.
    static PerfMonitor& instance()
    {
        static PerfMonitor instance;

        return instance;
    }

    /// Is the measurement on?
    static bool IsEnabled() { return _isEnabled; }
    /// Switches the measurement on or off.
    static void SetEnabled(bool isEnabled) { _isEnabled = isEnabled; }

    /// Each update of the server, with the milliseconds since the last one.
    void CountTick(uint32 diff);
    /// Was anything measured since the last reset?
    bool HasData() const { return _ticks.count > 0; }

    /// Writes the table with all times to the log.
    void PrintStats(PerfMonitorView const& view);
    /// Always by name only: other programs read it.
    void DumpJson(bool perTick);
    /// A few lines for the chat.
    std::vector<std::string> GetMostCostly(PerfMonitorView const& view);
    /// Forgets all times.
    void Reset();

    /// The measurements of this map. Makes the tree when it is not there yet.
    PerformanceTree& GetTree(uint32 mapId);

private:
    /// Begins empty.
    PerfMonitor() = default;
    /// Nothing to clean up.
    ~PerfMonitor() = default;

    /// It cannot be copied.
    PerfMonitor(PerfMonitor const&) = delete;
    /// It cannot be assigned.
    PerfMonitor& operator=(PerfMonitor const&) = delete;

    /// It cannot be moved.
    PerfMonitor(PerfMonitor&&) = delete;
    /// It cannot be moved.
    PerfMonitor& operator=(PerfMonitor&&) = delete;

    /// Adds up the measurements of all maps.
    PerformanceTable Collect(PerfMonitorView const& view);

    inline static bool _isEnabled = false;

    std::mutex _lock;
    std::map<uint32, PerformanceTree> _trees;
    PerformanceData _ticks;
};

#define sPerfMonitor PerfMonitor::instance()

/// Measures until the end of the block, also when an error ends it. What starts in the meantime was called by it.
class PerfMonitorOperation
{
public:
    /// Begins to measure something that belongs to no map.
    PerfMonitorOperation(PerformanceMetric metric, std::string_view name)
    {
        if (PerfMonitor::IsEnabled())
        {
            Start(metric, name, PerfMonitor::NO_MAP);
        }
    }

    /// It only asks for the name when the measurement is on: that makes a copy.
    PerfMonitorOperation(PerformanceMetric metric, AiNamedObject& object, std::string_view detail = {})
    {
        if (PerfMonitor::IsEnabled())
        {
            StartObject(metric, object, detail);
        }
    }

    /// An action, with what asked for it.
    PerfMonitorOperation(AiNamedObject& action, Event& event)
    {
        if (PerfMonitor::IsEnabled())
        {
            StartAction(action, event);
        }
    }

    /// The turn of a bot on this map, or a part of it.
    PerfMonitorOperation(std::string_view name, uint32 mapId)
    {
        if (PerfMonitor::IsEnabled())
        {
            Start(PERF_MON_TOTAL, name, mapId);
        }
    }

    /// Ends the measurement.
    ~PerfMonitorOperation() { Finish(); }

    /// It cannot be copied.
    PerfMonitorOperation(PerfMonitorOperation const&) = delete;
    /// It cannot be assigned.
    PerfMonitorOperation& operator=(PerfMonitorOperation const&) = delete;

    /// Before the end of the block. The last one that started must finish first.
    void Finish()
    {
        if (_node)
        {
            Record();
        }
    }

    /// Counts that this multiplier stopped an action.
    void CountBlock();

private:
    /// Begins the clock for this name, below what is being measured now.
    void Start(PerformanceMetric metric, std::string_view name, uint32 mapId);
    /// Begins the clock for a trigger, a value, an action or a multiplier.
    void StartObject(PerformanceMetric metric, AiNamedObject& object, std::string_view detail);
    /// Begins the clock for an action, with the trigger that asked for it.
    void StartAction(AiNamedObject& action, Event& event);
    /// Stops the clock and adds the time.
    void Record();

    PerformanceNode* _node = nullptr;
    PerformanceNode* _caller = nullptr;
    uint64 _started = 0;
};

#endif
