#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
DIST="$ROOT/web/dist"
mkdir -p "$DIST"

SRCS=(
  "$ROOT/web/web_native_game.c"
  "$ROOT/web/platform_vga.c"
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

build_variant() {
  local name="$1"
  local flag="$2"
  echo "Building web/dist/colonize_${name}.wasm ($flag)..."
  emcc -std=c99 -O2 "$flag" \
    -I"$ROOT/src/defs" \
    -I"$ROOT/src/overlays" \
    -I"$ROOT/tests" \
    -I"$ROOT/web" \
    "${SRCS[@]}" \
    -s MODULARIZE=1 \
    -s EXPORT_NAME="CreateColonizeModule" \
    -s FORCE_FILESYSTEM=1 \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s INITIAL_MEMORY=33554432 \
    -s EXPORTED_FUNCTIONS='["_web_init","_web_tick","_web_get_rgba_ptr","_web_mouse_move","_web_mouse_down","_web_key_down","_malloc","_free"]' \
    -s EXPORTED_RUNTIME_METHODS='["FS","ccall","cwrap","HEAPU8"]' \
    -o "$DIST/colonize_${name}.js"
}

build_variant "null"    "-DCOL_PATCH_NULL"
build_variant "minimal" "-DCOL_PATCH_MINIMAL"
build_variant "full"    "-DCOL_PATCH_FULL"

ls -lh "$DIST"/colonize_*.{js,wasm}
