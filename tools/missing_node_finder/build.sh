#!/usr/bin/env bash
# Builds navq next to this script, with the Detour library of the core. The core must be compiled once.
# Usage: ./build.sh [folder of the core]
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
core="$(cd "${1:-$here/../../../..}" && pwd)"
include="$core/deps/recastnavigation/Detour/Include"
[ -d "$include" ] || { echo "No Detour in $core. Give the folder of the core: ./build.sh /path/to/azerothcore"; exit 1; }

library="$(find "$core/var/build" "$core/build" -name libDetour.a 2>/dev/null | head -1 || true)"
[ -n "$library" ] || { echo "libDetour.a not found in $core/var/build or $core/build. Compile the core first."; exit 1; }

"${CXX:-g++}" -O2 -std=c++17 "$here/navq.cpp" -I"$include" "$library" -o "$here/navq"
echo "Done: $here/navq"
