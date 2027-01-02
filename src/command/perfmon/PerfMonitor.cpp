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

#include "PerfMonitor.h"
#include "AiObject.h"
#include "Event.h"
#include "JsonUtils.h"
#include "Log.h"
#include "StringFormat.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <sstream>

namespace
{
constexpr double MICROSECONDS_PER_MILLISECOND = 1000.0;
constexpr double MICROSECONDS_PER_SECOND = 1000000.0;

// What this thread measures now.
thread_local PerformanceNode* current = nullptr;

/// The time now, in microseconds.
uint64 Now()
{
    return std::chrono::time_point_cast<std::chrono::microseconds>(std::chrono::steady_clock::now())
        .time_since_epoch()
        .count();
}

/// A part of a total. 0 when there is no total.
double GetRatio(double value, double total)
{
    return total > 0.0 ? value / total : 0.0;
}

/// The name of this kind of measurement, as "pmon" shows it.
std::string GetMetricName(PerformanceMetric metric)
{
    switch (metric)
    {
        case PERF_MON_TRIGGER:
            return "Trigger";
        case PERF_MON_VALUE:
            return "Value";
        case PERF_MON_ACTION:
            return "Action";
        case PERF_MON_CHECK:
            return "Check";
        case PERF_MON_MULTIPLIER:
            return "Mult";
        case PERF_MON_RNDBOT:
            return "RndBot";
        case PERF_MON_TOTAL:
            return "Total";
        default:
            return "?";
    }
}

/// Without what asked for the action.
std::string GetShortName(PerformanceNode const& node)
{
    return node.metric == PERF_MON_ACTION ? node.name.substr(0, node.name.find(" <")) : node.name;
}

/// The name of a row in the table: with everything that called it, or only its own name, and with its map when that is
/// asked.
std::string GetLabel(PerformanceNode const& node, PerfMonitorView const& view)
{
    bool const hasMap = node.tree->mapId != PerfMonitor::NO_MAP;
    std::string const mapId = std::to_string(node.tree->mapId);
    if (node.metric == PERF_MON_TOTAL)
    {
        return hasMap ? node.name + " " + mapId : node.name;
    }

    std::string label = view.fullStack ? node.name : GetShortName(node);
    if (view.fullStack)
    {
        std::string callers;
        for (PerformanceNode const* caller = node.parent; caller && caller->parent; caller = caller->parent)
        {
            if (caller->metric == PERF_MON_TOTAL)
            {
                continue;
            }

            if (!callers.empty())
            {
                callers += "|";
            }

            callers += caller->name;
        }

        if (!callers.empty())
        {
            label += " [" + callers + "]";
        }
    }

    if (view.showMap && hasMap)
    {
        label += " (map " + mapId + ")";
    }

    return label;
}

/// Whether its time is already in the time of another one of the same kind that called it.
bool IsPartOfSameKind(PerformanceNode const& node, bool withSameName)
{
    for (PerformanceNode const* caller = node.parent; caller && caller->parent; caller = caller->parent)
    {
        if (caller->metric == node.metric && (!withSameName || GetShortName(*caller) == GetShortName(node)))
        {
            return true;
        }
    }

    return false;
}

/// Adds the times of this node and of everything below it to the table.
void AddToTable(PerformanceNode const& node, PerfMonitorView const& view, PerformanceTable& table)
{
    if (node.data.count)
    {
        if (view.fullStack || !IsPartOfSameKind(node, true))
        {
            table.rows[node.metric][GetLabel(node, view)].Add(node.data);
        }

        if (!IsPartOfSameKind(node, false))
        {
            table.totals[node.metric].Add(node.data);
        }
    }

    for (auto const& [metric, nodes] : node.children)
    {
        for (auto const& [name, child] : nodes)
        {
            AddToTable(*child, view, table);
        }
    }
}

/// Sets the times of this node and of everything below it to 0.
void ResetNode(PerformanceNode& node)
{
    node.data = PerformanceData();
    for (auto& [metric, nodes] : node.children)
    {
        for (auto& [name, child] : nodes)
        {
            ResetNode(*child);
        }
    }
}

using PerformanceRow = std::pair<std::string, PerformanceData>;

/// The most expensive one comes first.
std::vector<PerformanceRow> GetSorted(std::map<std::string, PerformanceData> const& rows)
{
    std::vector<PerformanceRow> sorted(rows.begin(), rows.end());
    std::sort(sorted.begin(), sorted.end(), [](PerformanceRow const& left, PerformanceRow const& right)
              { return left.second.totalTime > right.second.totalTime; });
    return sorted;
}

/// `ticks`: the updates of the server, for a line that shows one update.
std::string FormatRow(PerformanceMetric metric, std::string name, PerformanceData const& data, double wholeTime,
                      PerformanceData const* ticks)
{
    if (data.blocks)
    {
        name += " [blocked " + std::to_string(data.blocks) + "]";
    }

    std::string const time =
        ticks ? Acore::StringFormat("{:9.3f}ms", GetRatio(data.totalTime / MICROSECONDS_PER_MILLISECOND, ticks->count))
              : Acore::StringFormat("{:10.3f}s", data.totalTime / MICROSECONDS_PER_SECOND);
    std::string const count = ticks ? Acore::StringFormat("{:10.2f}", GetRatio(data.count, ticks->count))
                                    : Acore::StringFormat("{:10d}", data.count);
    return Acore::StringFormat(
        "{:7.3f}% {} | {:7.1f} .. {:7.1f} ({:10.3f} of {}) - {:6}    : {}", 100.0 * GetRatio(data.totalTime, wholeTime),
        time, data.minTime / MICROSECONDS_PER_MILLISECOND, data.maxTime / MICROSECONDS_PER_MILLISECOND,
        GetRatio(data.totalTime / MICROSECONDS_PER_MILLISECOND, data.count), count, GetMetricName(metric), name);
}

/// Hundreds of lines cost nearly nothing. Those are left out. With its callers one thing has many lines, and the server
/// waits until all of them are written. So there, only the share of the time counts, as in cmangos.
bool IsWorthShowing(PerformanceMetric metric, PerformanceData const& data, double wholeTime, bool fullStack)
{
    constexpr double MIN_PERCENT = 0.1;
    constexpr double MIN_PERCENT_MULTIPLIER = 0.01;
    constexpr double MIN_AVERAGE_TIME = 250.0;
    constexpr uint64 MIN_LONGEST_TIME = 1000;

    double const percent = 100.0 * GetRatio(data.totalTime, wholeTime);
    if (percent >= MIN_PERCENT || fullStack)
    {
        return percent >= MIN_PERCENT;
    }

    return GetRatio(data.totalTime, data.count) >= MIN_AVERAGE_TIME || data.maxTime > MIN_LONGEST_TIME || data.blocks ||
           (metric == PERF_MON_MULTIPLIER && percent >= MIN_PERCENT_MULTIPLIER);
}

/// `rows`: those of PERF_MON_TOTAL. Their average is low, because a bot only waits in most updates. So this shows what
/// it costs when a bot thinks.
std::string DescribeTurn(std::map<std::string, PerformanceData> const& rows)
{
    constexpr std::string_view THINKS = "PlayerbotAI::UpdateAIInternal ";

    PerformanceData turns;
    for (auto const& [name, data] : rows)
    {
        if (name.starts_with(THINKS))
        {
            turns.Add(data);
        }
    }

    return Acore::StringFormat("One turn in which a bot thinks takes {:.3f} ms on average, of {} turns.",
                               GetRatio(turns.totalTime / MICROSECONDS_PER_MILLISECOND, turns.count), turns.count);
}

/// From cmangos: the maps are updated at the same time, so the server waits for the busiest one. All copies of a
/// dungeon or a battleground count as one map. `rows`: those of PERF_MON_TOTAL.
std::string DescribeBusiestMap(std::map<std::string, PerformanceData> const& rows, PerformanceData const& ticks)
{
    constexpr std::string_view TURN = "PlayerbotAI::UpdateAI ";

    std::string map;
    uint64 longest = 0;
    for (auto const& [name, data] : rows)
    {
        if (name.starts_with(TURN) && data.totalTime > longest)
        {
            map = name.substr(TURN.size());
            longest = data.totalTime;
        }
    }

    std::string const text = Acore::StringFormat("One update of the server every {:.1f} ms on average.",
                                                 GetRatio(ticks.totalTime / MICROSECONDS_PER_MILLISECOND, ticks.count));
    if (map.empty())
    {
        return text;
    }

    return text + Acore::StringFormat(" The bots of the busiest map ({}) take {:.1f}% of that time.", map,
                                      100.0 * GetRatio(longest, ticks.totalTime));
}
}  // namespace

void PerformanceData::Add(uint64 elapsed)
{
    if (elapsed > 0)
    {
        minTime = minTime ? std::min(minTime, elapsed) : elapsed;
        maxTime = std::max(maxTime, elapsed);
        totalTime += elapsed;
    }

    ++count;
}

void PerformanceData::Add(PerformanceData const& other)
{
    if (other.minTime)
    {
        minTime = minTime ? std::min(minTime, other.minTime) : other.minTime;
    }

    maxTime = std::max(maxTime, other.maxTime);
    totalTime += other.totalTime;
    count += other.count;
    blocks += other.blocks;
}

PerformanceTree& PerfMonitor::GetTree(uint32 mapId)
{
    std::lock_guard<std::mutex> const guard(_lock);
    return _trees.try_emplace(mapId, mapId).first->second;
}

void PerfMonitor::CountTick(uint32 diff)
{
    if (IsEnabled())
    {
        _ticks.Add(uint64(diff) * 1000);
    }
}

PerformanceTable PerfMonitor::Collect(PerfMonitorView const& view)
{
    PerformanceTable table;
    std::lock_guard<std::mutex> const guard(_lock);
    for (auto& [mapId, tree] : _trees)
    {
        std::lock_guard<std::mutex> const treeGuard(tree.lock);
        AddToTable(tree.root, view, table);
    }

    return table;
}

void PerfMonitor::Reset()
{
    _ticks = PerformanceData();
    std::lock_guard<std::mutex> const guard(_lock);
    for (auto& [mapId, tree] : _trees)
    {
        std::lock_guard<std::mutex> const treeGuard(tree.lock);
        ResetNode(tree.root);
    }
}

std::vector<std::string> PerfMonitor::GetMostCostly(PerfMonitorView const& view)
{
    constexpr std::size_t SHOWN = 15;

    PerformanceTable table = Collect(view);
    PerformanceData const turns = table.totals[PERF_MON_TOTAL];
    double const wholeTime = view.perTick ? _ticks.totalTime : turns.totalTime;

    std::map<std::string, PerformanceData> costs;
    for (auto const& [metric, rows] : table.rows)
    {
        if (metric != PERF_MON_TOTAL)
        {
            for (auto const& [name, data] : rows)
            {
                costs[GetMetricName(metric) + " " + name] = data;
            }
        }
    }

    auto const describe = [this, &view, wholeTime](PerformanceData const& data)
    {
        double const percent = 100.0 * GetRatio(data.totalTime, wholeTime);
        double const average = GetRatio(data.totalTime / MICROSECONDS_PER_MILLISECOND, data.count);
        if (view.perTick)
        {
            return Acore::StringFormat("{:.1f}%, {:.2f} ms, {:.1f} x {:.3f} ms", percent,
                                       GetRatio(data.totalTime / MICROSECONDS_PER_MILLISECOND, _ticks.count),
                                       GetRatio(data.count, _ticks.count), average);
        }

        return Acore::StringFormat("{:.1f}%, {:.1f} s, {} x {:.3f} ms", percent,
                                   data.totalTime / MICROSECONDS_PER_SECOND, data.count, average);
    };

    std::vector<std::string> lines = {"All bots together, also while they wait: " + describe(turns)};
    std::vector<PerformanceRow> const sorted = GetSorted(costs);
    for (std::size_t i = 0; i < std::min(sorted.size(), SHOWN); ++i)
    {
        lines.push_back("  " + sorted[i].first + ": " + describe(sorted[i].second));
    }

    lines.push_back(DescribeTurn(table.rows[PERF_MON_TOTAL]));
    lines.push_back(DescribeBusiestMap(table.rows[PERF_MON_TOTAL], _ticks));
    return lines;
}

void PerfMonitor::PrintStats(PerfMonitorView const& view)
{
    PerformanceTable table = Collect(view);
    double const wholeTime = view.perTick ? _ticks.totalTime : table.totals[PERF_MON_TOTAL].totalTime;
    PerformanceData const* const ticks = view.perTick ? &_ticks : nullptr;

    LOG_INFO("playerbots", "{:-^103}", view.perTick ? "[PER TICK]" : "[TOTAL BOT]");
    LOG_INFO("playerbots", "percentage     time  |     min ..     max (      avg  of      count) - type      : name");
    LOG_INFO("playerbots", "{:-^103}", "");

    for (auto const& [metric, rows] : table.rows)
    {
        std::vector<PerformanceRow> const sorted = GetSorted(rows);
        for (auto row = sorted.rbegin(); row != sorted.rend(); ++row)
        {
            if (IsWorthShowing(metric, row->second, wholeTime, view.fullStack))
            {
                LOG_INFO("playerbots", "{}", FormatRow(metric, row->first, row->second, wholeTime, ticks));
            }
        }

        LOG_INFO("playerbots", "{}", FormatRow(metric, "Total", table.totals[metric], wholeTime, ticks));
        LOG_INFO("playerbots", " ");
    }

    LOG_INFO("playerbots", "{}", DescribeTurn(table.rows[PERF_MON_TOTAL]));
    LOG_INFO("playerbots", "{}", DescribeBusiestMap(table.rows[PERF_MON_TOTAL], _ticks));
}

void PerfMonitor::DumpJson(bool perTick)
{
    PerformanceTable table = Collect({});
    uint64 const turnsTime = table.totals[PERF_MON_TOTAL].totalTime;
    double const wholeTime = perTick ? _ticks.totalTime : turnsTime;

    char stamp[32] = "";
    std::time_t const now = std::time(nullptr);
    if (std::tm const* utc = std::gmtime(&now))
    {
        std::strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", utc);
    }

    std::ostringstream out;
    out << "{\n";
    out << "  \"generatedAt\": " << static_cast<uint64>(now) << ",\n";
    out << "  \"generatedAtUtc\": \"" << stamp << "\",\n";
    out << "  \"mode\": \"" << (perTick ? "tick" : "total") << "\",\n";
    out << "  \"enabled\": " << (IsEnabled() ? "true" : "false") << ",\n";
    out << "  \"timeUnit\": \"microseconds\",\n";
    out << "  \"fullTickCount\": " << _ticks.count << ",\n";
    out << "  \"fullTickTotalTime\": " << _ticks.totalTime << ",\n";
    out << "  \"updateAiTotalTime\": " << turnsTime << ",\n";
    out << "  \"metrics\": [\n";

    // The numbers of a whole kind and those of one row have the same names.
    auto const write = [this, wholeTime, &out](PerformanceData const& data, char const* separator)
    {
        out << "\"totalTime\": " << data.totalTime << separator;
        out << "\"count\": " << data.count << separator;
        out << "\"blocks\": " << data.blocks << separator;
        out << "\"minTime\": " << data.minTime << separator;
        out << "\"maxTime\": " << data.maxTime << separator;
        out << "\"avgTime\": " << JsonRatio(data.totalTime, data.count) << separator;
        out << "\"percent\": " << JsonRatio(100.0 * data.totalTime, wholeTime) << separator;
        out << "\"timePerTick\": " << JsonRatio(data.totalTime, _ticks.count) << separator;
        out << "\"callsPerTick\": " << JsonRatio(data.count, _ticks.count);
    };

    bool isFirstMetric = true;
    for (auto const& [metric, rows] : table.rows)
    {
        out << (isFirstMetric ? "" : ",\n");
        isFirstMetric = false;

        out << "    {\n";
        out << "      \"type\": \"" << GetMetricName(metric) << "\",\n      ";
        write(table.totals[metric], ",\n      ");
        out << ",\n      \"rows\": [\n";

        bool isFirstRow = true;
        for (auto const& [name, data] : GetSorted(rows))
        {
            out << (isFirstRow ? "" : ",\n");
            isFirstRow = false;

            out << "        {\"name\": \"" << JsonEscape(name) << "\", ";
            write(data, ", ");
            out << "}";
        }

        out << "\n      ]\n";
        out << "    }";
    }

    out << (isFirstMetric ? "" : "\n") << "  ]\n";
    out << "}\n";

    WriteJsonFile(LogsJsonPath(perTick ? "pmon_tick.json" : "pmon_total.json"), out.str(), "Performance monitor");
}

void PerfMonitorOperation::Start(PerformanceMetric metric, std::string_view name, uint32 mapId)
{
    // Only the turn of a bot knows its map. What it calls belongs to the same one.
    PerformanceTree* tree = current ? current->tree : nullptr;
    if (!tree || (mapId != PerfMonitor::NO_MAP && mapId != tree->mapId))
    {
        tree = &sPerfMonitor.GetTree(mapId);
    }

    PerformanceNode* const parent = current && current->tree == tree ? current : &tree->root;
    {
        std::lock_guard<std::mutex> const guard(tree->lock);
        auto& siblings = parent->children[metric];
        auto node = siblings.find(name);
        if (node == siblings.end())
        {
            std::string const key(name);
            node = siblings.emplace(key, std::make_unique<PerformanceNode>(tree, parent, metric, key)).first;
        }

        _node = node->second.get();
    }

    _caller = current;
    current = _node;
    _started = Now();
}

void PerfMonitorOperation::StartObject(PerformanceMetric metric, AiNamedObject& object, std::string_view detail)
{
    std::string name = object.getName();
    if (!detail.empty())
    {
        name.append(" ").append(detail);
    }

    Start(metric, name, PerfMonitor::NO_MAP);
}

void PerfMonitorOperation::StartAction(AiNamedObject& action, Event& event)
{
    std::string const source = event.GetSource();
    StartObject(PERF_MON_ACTION, action, source.empty() ? source : "<" + source + ">");
}

void PerfMonitorOperation::Record()
{
    uint64 const elapsed = Now() - _started;
    {
        std::lock_guard<std::mutex> const guard(_node->tree->lock);
        _node->data.Add(elapsed);
    }

    current = _caller;
    _node = nullptr;
}

void PerfMonitorOperation::CountBlock()
{
    if (!_node)
    {
        return;
    }

    std::lock_guard<std::mutex> const guard(_node->tree->lock);
    ++_node->data.blocks;
}
