#!/usr/bin/env bash
# =============================================================================
#  AzerothCore client-data extraction for mod-playerbots.
#  Better walking maps: `make playerbot-map` in the folder of the module.
#  All maps from your own game client: `make client-map`, or run this script. It
#  finds the server from its own place, and the game client in Makefile.env. Any value below can also be given with the
#  command, for example: EXTRACT_VMAPS=false ./extract_client_maps.sh
# =============================================================================
set -euo pipefail

# ─── PATHS ──────────────────────────────────────────────────────────────────
MODULE_DIR="$(cd "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)"
WOW_CLIENT_DATA="${WOW_CLIENT_DATA:-$(sed -n 's/^CLIENT_DATA=//p' "$MODULE_DIR/Makefile.env")}"
TOOLS_DIR="${TOOLS_DIR:-$MODULE_DIR/../../env/dist/bin}"
SERVER_DATA_DIR="${SERVER_DATA_DIR:-$TOOLS_DIR}"

# ─── TOGGLES ────────────────────────────────────────────────────────────────
EXTRACT_DBC_AND_MAPS="${EXTRACT_DBC_AND_MAPS:-true}"
EXTRACT_VMAPS="${EXTRACT_VMAPS:-true}"
EXTRACT_MMAPS="${EXTRACT_MMAPS:-true}"

MMAP_THREADS="${MMAP_THREADS:-0}"  # 0 = auto-detect (each thread uses 1-2 GB RAM)
MMAP_SINGLE_MAP="${MMAP_SINGLE_MAP:-}"  # e.g. "489" for Warsong Gulch only

# MMap settings come from the core: the mmaps-config.yaml that `make install` puts next to
# mmaps_generator in $TOOLS_DIR. Change them in the core (src/tools/mmaps_generator/mmaps-config.yaml).
MMAPS_CONFIG="$TOOLS_DIR/mmaps-config.yaml"

# =============================================================================
# ─── DO NOT EDIT BELOW ──────────────────────────────────────────────────────
# =============================================================================

mkdir -p "$SERVER_DATA_DIR"
cd "$SERVER_DATA_DIR"
SERVER_DATA_DIR_REAL="$(pwd -P)"

# The mmaps come from the maps and vmaps of the server: only the other two steps read the game client.
USES_CLIENT=false
if [ "$EXTRACT_DBC_AND_MAPS" = true ] || [ "$EXTRACT_VMAPS" = true ]; then
    USES_CLIENT=true
fi

# ─── SAFETY: source MPQs are READ-ONLY to this script ──────────────────────
# Resolve both paths to canonical form and refuse to run if the output dir
# is inside the source. Combined with safe_rm() below, this script cannot
# touch any file inside WOW_CLIENT_DATA.
if [ "$USES_CLIENT" = true ]; then
    if [ -z "$WOW_CLIENT_DATA" ] || [ ! -d "$WOW_CLIENT_DATA" ]; then
        echo "ERROR: no game client. Set CLIENT_DATA in $MODULE_DIR/Makefile.env" >&2
        exit 1
    fi
    WOW_CLIENT_DATA_REAL="$(cd "$WOW_CLIENT_DATA" && pwd -P)"
    case "$SERVER_DATA_DIR_REAL/" in
        "$WOW_CLIENT_DATA_REAL"/|"$WOW_CLIENT_DATA_REAL"/*)
            echo "ERROR: SERVER_DATA_DIR ($SERVER_DATA_DIR_REAL) is inside WOW_CLIENT_DATA — refusing." >&2
            exit 1
            ;;
    esac
fi

# Refuses to remove anything outside SERVER_DATA_DIR. Resolves the parent
# to absolute path so a symlink inside cwd can't trick us into traversing
# into the source. Use this for every cleanup in this script.
safe_rm() {
    local target="$1"
    local parent_abs base
    parent_abs="$(cd "$(dirname -- "$target")" 2>/dev/null && pwd -P)" || return 0
    base="$(basename -- "$target")"
    local abs="$parent_abs/$base"
    case "$abs/" in
        "$SERVER_DATA_DIR_REAL"/|"$SERVER_DATA_DIR_REAL"/*) ;;
        *)
            echo "REFUSING to rm path outside SERVER_DATA_DIR: $target → $abs" >&2
            exit 1 ;;
    esac
    rm -rf -- "$target"
}

[ "$MMAP_THREADS" -eq 0 ] && MMAP_THREADS=$(nproc 2>/dev/null || echo 4)

# The core keeps the version of the downloaded maps in this file. `make start` looks at it: maps that are not complete
# would leave the bots without a way.
echo "INSTALLED_VERSION=unfinished" > data-version

echo "Working dir : $(pwd)"
echo "Tools dir   : $TOOLS_DIR"
echo "Threads     : $MMAP_THREADS"
echo "Steps       : maps=$EXTRACT_DBC_AND_MAPS  vmaps=$EXTRACT_VMAPS  mmaps=$EXTRACT_MMAPS"
echo

# ─── Symlink Data/ → MPQ source (only when extracting from client) ──────────
if [ "$USES_CLIENT" = true ]; then
    has_mpqs() { find "$1" -maxdepth 1 -iname "*.mpq" -print -quit 2>/dev/null | grep -q .; }

    if has_mpqs "$WOW_CLIENT_DATA"; then
        MPQ_DIR="$WOW_CLIENT_DATA"
    elif has_mpqs "$WOW_CLIENT_DATA/Data"; then
        MPQ_DIR="$WOW_CLIENT_DATA/Data"
    else
        echo "ERROR: no .mpq files in $WOW_CLIENT_DATA" >&2
        exit 1
    fi
    MPQ_DIR="$(cd "$MPQ_DIR" && pwd)"

    # Symlink only — refuse to clobber an existing real directory.
    if [ -e Data ] && [ ! -L Data ]; then
        echo "ERROR: Data/ exists in $(pwd) but is not a symlink" >&2
        exit 1
    fi
    ln -sfn "$MPQ_DIR" Data
    echo "Data/ → $MPQ_DIR"
fi

# ─── STEP 1: DBCs + Maps ────────────────────────────────────────────────────
if [ "$EXTRACT_DBC_AND_MAPS" = true ]; then
    echo
    echo "[1/3] Extracting DBCs + Maps..."
    # Clean slate — map_extractor refuses to run if these dirs already exist.
    safe_rm dbc
    safe_rm maps
    safe_rm Cameras
    # -e 7 = bitfield MAP(1)|DBC(2)|CAMERA(4) — extract everything.
    # The old "-e 2" was DBC-only and skipped maps + cameras entirely.
    "$TOOLS_DIR/map_extractor" -e 7 -f 0
    if [ ! -d maps ] || [ -z "$(ls -A maps 2>/dev/null)" ]; then
        echo "ERROR: map_extractor finished but maps/ is empty — check its output above" >&2
        exit 1
    fi
fi

# ─── STEP 2: VMaps ──────────────────────────────────────────────────────────
if [ "$EXTRACT_VMAPS" = true ]; then
    echo
    echo "[2/3] Extracting VMaps..."
    # Clean slate — vmap4_extractor refuses to run if these dirs already exist.
    safe_rm Buildings
    safe_rm vmaps
    "$TOOLS_DIR/vmap4_extractor" -l -d ./Data
    mkdir -p vmaps
    "$TOOLS_DIR/vmap4_assembler" Buildings vmaps
    safe_rm Buildings
    if [ ! -d vmaps ] || [ -z "$(ls -A vmaps 2>/dev/null)" ]; then
        echo "ERROR: vmap4_assembler finished but vmaps/ is empty — check output above" >&2
        exit 1
    fi
fi

# ─── STEP 3: MMaps ──────────────────────────────────────────────────────────
if [ "$EXTRACT_MMAPS" = true ]; then
    if [ ! -d maps ]; then
        echo "ERROR: maps/ missing in $(pwd) — run with EXTRACT_DBC_AND_MAPS=true once" >&2
        exit 1
    fi
    if [ ! -d vmaps ]; then
        echo "ERROR: vmaps/ missing in $(pwd) — run with EXTRACT_VMAPS=true once" >&2
        exit 1
    fi

    echo
    echo "[3/3] Generating MMaps... (do not interrupt)"
    if [ ! -f "$MMAPS_CONFIG" ]; then
        echo "ERROR: $MMAPS_CONFIG not found — build and install the core tools first" >&2
        exit 1
    fi
    echo "Config      : $MMAPS_CONFIG"

    # Wipe any existing tiles before regenerating. Mixed tiles from
    # previous runs (different cellSize / verticesPerTileEdge / etc.)
    # would otherwise be silently kept and mixed with new ones,
    # producing a corrupt navmesh. Clean slate every mmap run, or for the one map that was asked for.
    if [ -n "$MMAP_SINGLE_MAP" ]; then
        MAP_FILES="$(printf '%03d' "$((10#$MMAP_SINGLE_MAP))")"
        for file in "mmaps/$MAP_FILES.mmap" "mmaps/$MAP_FILES"????.mmtile; do
            safe_rm "$file"
        done
    else
        safe_rm mmaps
    fi
    mkdir -p mmaps

    CMD=("$TOOLS_DIR/mmaps_generator" --config "$MMAPS_CONFIG" --threads "$MMAP_THREADS")
    [ -n "$MMAP_SINGLE_MAP" ] && CMD+=("$MMAP_SINGLE_MAP")

    START=$(date +%s)
    "${CMD[@]}"
    ELAPSED=$(( $(date +%s) - START ))

    echo
    echo "MMap done in $((ELAPSED / 60))m $((ELAPSED % 60))s"
    echo "Tiles: $(ls mmaps/*.mmtile 2>/dev/null | wc -l)"
fi

echo "INSTALLED_VERSION=own" > data-version
echo
echo "Done. Restart worldserver to pick up changes."
