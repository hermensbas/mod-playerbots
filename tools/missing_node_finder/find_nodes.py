#!/usr/bin/env python3
"""Finds the places where a travel node would help the bots.

Reads the log of the server, takes the trips that ended without a way, and searches each of them again on the
movement maps: with the search size of the bots, and with one that has no limit. Where only the big search arrives, it
follows that way and looks for one place that the bots can reach from both sides. A travel node there solves the trip.

It only reads, and writes its answer to a folder. See README.md for the build of navq and for what to do with the
result.
"""
import argparse
import collections
import csv
import math
import os
import re
import statistics
import subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

UNLIMITED = 65535       # pieces of the map that one search may look at: as many as there can be
ARRIVED = 5.0           # yards
SAME_GOAL = 30.0        # yards: goals nearer than this to each other are one place
STEP = 15.0             # yards between two places that are tried for a node
NODE_EXISTS = 20.0      # yards: a node nearer than this is already there

NUMBERS = r"\((-?\d+),(-?\d+),(-?\d+)\)"
# The two kinds of lines in the log: a journey that ended, and one search on the way.
TRIP = re.compile(r"\] (\S+) ends status \d+: no path to its destination, " + NUMBERS + r" map (\d+) to " + NUMBERS +
                  r" map (\d+)")
SEARCH = re.compile(r"\[Path\] (\S+) searches again " + NUMBERS + r" -> " + NUMBERS +
                    r" map (\d+), .*: (?:found|no way)")


def read_trips(files):
    """Every failed journey and every second search in the log: the bot, the map, from where, to where, and if it was a
    journey."""
    for file in files:
        with open(file, encoding="utf-8", errors="replace") as log:
            for line in log:
                if "no path to its destination" in line and (m := TRIP.search(line)) and m[5] == m[9]:
                    yield (m[1], int(m[5]), tuple(map(float, m.group(2, 3, 4))),
                           tuple(map(float, m.group(6, 7, 8))), True)
                elif "[Path]" in line and (m := SEARCH.search(line)):
                    yield (m[1], int(m[8]), tuple(map(float, m.group(2, 3, 4))),
                           tuple(map(float, m.group(5, 6, 7))), False)


class Place:
    """One goal that bots did not reach, and how often they tried."""

    def __init__(self, map_id, goal):
        """A goal without any journeys yet: group_by_goal counts them."""
        self.map_id, self.goal = map_id, goal
        self.starts, self.bots, self.trips, self.searches = [], set(), 0, 0


def group_by_goal(trips):
    """Goals that are near each other become one place."""
    # The world in squares: only the goals in the same square and the ones around it can be near enough.
    places, cells = [], collections.defaultdict(list)
    for bot, map_id, start, goal, is_trip in trips:
        cell = (map_id, int(goal[0] // SAME_GOAL), int(goal[1] // SAME_GOAL))
        near = (p for x in (-1, 0, 1) for y in (-1, 0, 1) for p in cells[map_id, cell[1] + x, cell[2] + y])
        place = next((p for p in near if math.dist(p.goal, goal) < SAME_GOAL), None)
        if not place:
            place = Place(map_id, goal)
            places.append(place)
            cells[cell].append(place)
        place.bots.add(bot)
        place.trips += is_trip
        place.searches += not is_trip
        place.starts.append(start)
    return places


class Searcher:
    """The same chain of searches as TravelMgr::getPathFromPath, without the cost of creatures."""

    def __init__(self, navq, mmaps):
        """navq is the program that searches, and mmaps the folder with the walking maps."""
        self.navq, self.mmaps, self.results = navq, mmaps, {}

    def search(self, map_id, start, goal, size):
        """Does a search of this size arrive, and which points does it follow?"""
        key = map_id, start, goal, size
        # Many places ask for the same search. Each one costs a new start of the program.
        if key not in self.results:
            command = [self.navq, self.mmaps, str(map_id), "chain", *map(str, start + goal)]
            try:
                out = subprocess.run(command, capture_output=True, text=True, timeout=60,
                                     env={**os.environ, "NAVQ_NODES": str(size)}).stdout
            except subprocess.TimeoutExpired:
                out = ""
            # Each step says how far it ends from the goal. Only the last one counts.
            gaps = re.findall(r"gap=([\d.]+)", out)
            points = [tuple(map(float, p)) for p in re.findall(r"^ P (\S+) (\S+) (\S+)$", out, re.M)]
            self.results[key] = bool(gaps) and float(gaps[-1]) <= ARRIVED, points
        return self.results[key]

    def arrives(self, map_id, start, goal, size):
        """The same search, when only the answer is needed."""
        return self.search(map_id, start, goal, size)[0]


def split_way(points):
    """Places on the way, STEP yards from each other."""
    # walked is the distance since the last place. It goes on over the corners of the way.
    places, walked = [], 0.0
    for a, b in zip(points, points[1:]):
        length = math.dist(a, b)
        while length and walked + length >= STEP:
            part = (STEP - walked) / length
            a = tuple(p + (q - p) * part for p, q in zip(a, b))
            places.append(tuple(round(c, 1) for c in a))
            length, walked = math.dist(a, b), 0.0
        walked += length
    return places


def examine(place, nodes, searcher, size):
    """Why do bots not reach this place, and does a node help? Gives the start of the search, the nearest node, the
    short answer, the explanation, and the place for a node or None."""
    # The start of most trips: the middle one, so that one bot far away does not count.
    middle = tuple(statistics.median(s[i] for s in place.starts) for i in range(3))
    start = min(place.starts, key=lambda s: math.dist(s, middle))
    m, goal = place.map_id, place.goal

    here = sorted((math.dist(n[1], goal), n[0]) for n in nodes.get(m, []))[:1]
    nearest = f"{here[0][1]} ({here[0][0]:.0f} yards)" if here else "none"

    # 1. The search of a bot arrives after all: the map is not the problem.
    if searcher.arrives(m, start, goal, size):
        return start, nearest, "creatures", "the small search arrives here. Creatures on the way, or it works now", None

    # 2. Not even a search without a limit arrives: a node cannot help.
    arrived, points = searcher.search(m, start, goal, UNLIMITED)
    if not arrived:
        return start, nearest, "no way", "no way at any size: the goal has no way in, or the bot no way out", None

    # 3. A node helps at a place on that way that a bot can reach from both sides.
    good = [p for p in split_way(points)
            if searcher.arrives(m, p, goal, size) and searcher.arrives(m, start, p, size)]
    if not good:
        return start, nearest, "two nodes", "one node is not enough on this way", None
    # The middle one is the farthest from the places where it stops working.
    node = good[len(good) // 2]
    old = min((math.dist(n[1], node) for n in nodes.get(m, [])), default=math.inf)
    if old < NODE_EXISTS:
        return start, nearest, "node exists", f"there is a node at {old:.0f} yards from the best place", node
    return start, nearest, "ADD A NODE", f"{len(good)} places work, this is the middle one", node


def read_nodes(mysql):
    """The names and the places of all travel nodes, for each map."""
    query = "SELECT map_id, name, x, y, z FROM playerbots_travelnode"
    out = subprocess.run([*mysql.split(), "-N", "-B", "-e", query], capture_output=True, text=True, check=True).stdout
    nodes = collections.defaultdict(list)
    for line in out.splitlines():
        map_id, name, x, y, z = line.split("\t")
        nodes[int(map_id)].append((name, (float(x), float(y), float(z))))
    return nodes


def write_table(file, places, results):
    """The answers as a CSV file, for a spreadsheet."""
    with open(file, "w", newline="", encoding="utf-8") as out:
        table = csv.writer(out)
        table.writerow(["answer", "map", "node_x", "node_y", "node_z", "goal_x", "goal_y", "goal_z", "from_x", "from_y",
                        "from_z", "trips", "bots", "searches", "nearest_node"])
        for place, (start, nearest, kind, _, node) in zip(places, results):
            table.writerow([kind, place.map_id, *(node or ("", "", "")), *place.goal, *start, place.trips,
                            len(place.bots), place.searches, nearest])


def read_options():
    """The options of the command."""
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("logs", nargs="+", help="Playerbots.log, with debug lines")
    parser.add_argument("--mmaps", required=True, help="folder with the movement maps of the server")
    parser.add_argument("--mysql", required=True, help='for example "mysql -uacore -pacore acore_playerbots"')
    parser.add_argument("--navq", default="./navq")
    parser.add_argument("--size", type=int, default=1024, help="search size of the bots")
    parser.add_argument("--top", type=int, default=40, help="how many places")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--output", type=Path, default=Path("output"), help="folder for report.txt and places.csv")
    return parser.parse_args()


def write_report(places, results, top):
    """The answers as text: some lines for each place, and at the end how many there are of each kind."""
    report = [f"{len(places)} places without a way, {sum(p.trips for p in places)} trips; the first {top}:\n"]
    count = collections.Counter()
    for place, (start, nearest, kind, text, node) in zip(places, results):
        count[kind] += 1
        goal, begin = (" ".join(f"{c:.0f}" for c in p) for p in (place.goal, start))
        report.append(f"{kind:12} map {place.map_id}, goal {goal}, from {begin}: {place.trips} trips, "
                      f"{len(place.bots)} bots, {place.searches} searches")
        report.append(f"{'':12} {text}. Nearest node: {nearest}")
        if node:
            report.append(f"{'':12} .go xyz {node[0]} {node[1]} {node[2]} {place.map_id}")
    report.append("\n" + ", ".join(f"{k}: {v}" for k, v in count.most_common()))

    return "\n".join(report)


def main():
    """Reads the log, examines the places with the most failed journeys, and writes the answers."""
    args = read_options()
    nodes = read_nodes(args.mysql)
    places = sorted(group_by_goal(read_trips(args.logs)), key=lambda p: (-p.trips, -len(p.bots), -p.searches))
    searcher = Searcher(args.navq, args.mmaps)
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda p: examine(p, nodes, searcher, args.size), places[:args.top]))

    report = write_report(places, results, args.top)
    print(report)
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / "report.txt").write_text(report + "\n", encoding="utf-8")
    write_table(args.output / "places.csv", places, results)
    print(f"\nWritten: {args.output / 'report.txt'} and {args.output / 'places.csv'}")


if __name__ == "__main__":
    main()
