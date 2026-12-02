#!/usr/bin/env bash
set -euo pipefail

if [ -x /opt/homebrew/bin/python3 ]; then
  export EMSDK_PYTHON="/opt/homebrew/bin/python3"
fi

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/web/dist"
mkdir -p "$OUT"

SRCS=(
  "$ROOT/web/wasm_bridge.c"
  "$ROOT/autoplayer/native_engine.c"
  "$ROOT/autoplayer/autoplayer.c"
  "$ROOT/tests/trade_route_harness.c"
  "$ROOT/tests/ovl04_runtime_shim.c"
  "$ROOT/tests/ovl_full_bridge.c"
  "$ROOT/tests/ovl_ai_bridge.c"
  "$ROOT/tests/ovl_single_source_bridge.c"
  "$ROOT/tests/dos_snapshot.c"
  "$ROOT/src/resident/seg001.c"
  "$ROOT/src/resident/seg002.c"
  "$ROOT/src/overlays/ovl_03.c"
  "$ROOT/src/overlays/ovl_04.c"
  "$ROOT/src/overlays/ovl_06.c"
  "$ROOT/src/overlays/ovl_07.c"
  "$ROOT/src/overlays/ovl_08.c"
  "$ROOT/src/overlays/ovl_11.c"
  "$ROOT/src/overlays/ovl_12.c"
  "$ROOT/src/overlays/ovl_13.c"
  "$ROOT/src/overlays/ovl_14.c"
  "$ROOT/src/overlays/ovl_15.c"
  "$ROOT/src/overlays/ovl_16.c"
  "$ROOT/src/overlays/ovl_18.c"
  "$ROOT/src/overlays/ovl_19.c"
  "$ROOT/src/overlays/ovl_20.c"
)

COMMON_FLAGS=(
  -std=c99 -O2
  -include "$ROOT/src/overlays/portable_casm.h"
  -I"$ROOT/src/overlays"
  -I"$ROOT/src/defs"
  -I"$ROOT/tests"
  -I"$ROOT/autoplayer"
  -Wno-unused-function -Wno-unused-variable -Wno-unused-label -Wno-unused-but-set-variable
  -sWASM=1
  -sMODULARIZE=1
  -sALLOW_MEMORY_GROWTH=1
  -sINITIAL_MEMORY=33554432
  -sEXPORTED_RUNTIME_METHODS='["ccall","cwrap","UTF8ToString","HEAPU8"]'
  -sEXPORTED_FUNCTIONS='["_malloc","_free","_wasm_load_viceroy_exe","_wasm_is_loaded","_wasm_get_patch_set","_wasm_new_game","_wasm_move_unit","_wasm_found_colony","_wasm_set_colony_auto","_wasm_optimize_colony","_wasm_apply_policy_all","_wasm_autowire_routes","_wasm_end_turn","_wasm_get_state_json"]'
)

build_variant() {
  local name="$1"
  local export_fn="$2"
  shift 2
  echo "Building WebAssembly patch set: $name ($export_fn)..."
  emcc "${COMMON_FLAGS[@]}" -sEXPORT_NAME="$export_fn" "$@" "${SRCS[@]}" -o "$OUT/colonize_${name}.js"
}

# 1. Null (Vanilla 1994 Stock — zero COL_PATCH_* defines)
build_variant null ColonizeNull

# 2. Minimal (8 pure bug fixes only — zero gameplay/limit changes)
build_variant minimal ColonizeMinimal \
  -DCOL_PATCH_TRADE_ROUTE_DELETE_REINDEX \
  -DCOL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT \
  -DCOL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW \
  -DCOL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL \
  -DCOL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD \
  -DCOL_PATCH_COMBAT_PROMOTION_RANGE \
  -DCOL_PATCH_COMBAT_RNG_FAIR \
  -DCOL_PATCH_PATHFINDING_PREFER_STRAIGHT

# 3. Full Automation & Empire Suite (-DCOL_PATCH_ALL)
build_variant full ColonizeFull -DCOL_PATCH_ALL

ls -lh "$OUT"/colonize_*
echo "WASM BUILD OK: null, minimal, and full patch sets ready in $OUT"
