# colonization-dos-decomp

Portable C decompilation and native game-logic test suite for **Sid Meier's Colonization** (1994 DOS `VICEROY.EXE`).

> **Note:** This repository contains **only** clean-room lifted portable C source code, headers, tests, and build/audit tooling. No copyrighted game binaries, DOS RAM dumps, or game assets are included.

## Repository Layout

- `src/overlays/ovl_01.c` .. `ovl_31.c` — All 31 VROOMM overlays lifted to portable 64-bit / Borland C89-compatible C
- `src/resident/seg000.c` .. `seg007.c` — All 8 resident code segments lifted to portable C
- `src/overlays/portable_casm.h`, `src/overlays/overlay_stubs.h`, `src/defs/viceroy_types.h` — Shared portable types & declarations
- `autoplayer/` — Dual-mode UI-legal autoplayer & seeded fuzzer (`out/autoplayer`):
  - `--mode=native`: emulates normal keyboard/mouse inputs directly on the decompiled C engine with per-step invariant checking and deterministic replay tapes
  - `--mode=pipe`: speaks line-based `OBS` / `KEY` / `MOVE` / `CLICK` over stdin/stdout so `scripts/dosbox-autoplayer.sh` can drive live DOSBox-X with the exact same policy
- `tests/` — Native 64-bit game-logic & multi-seed autoplayer fuzz suites (run with ASan + UBSan against a deterministic synthetic world, or optionally against a local `MEMDUMP.BIN` snapshot)
- `tools/casm/` — Custom byte-preserving C89-to-16-bit-DOS x86 compiler (`casm.ts`, `v2_compile.ts`, `lib/`, `tags/`, `include/`, and standalone test suite) for generating minimal surgical DOS patches
- `tools/check_portable_overlays.py` — Automated portability & zero-raw-pointer-cast audit across all 39 C modules

## Quick Start

```bash
# Run static portability audit + compile all 39 C modules + build autoplayer + run all ASan/UBSan tests + CASM tests
make all

# Run only the native game-logic, trade-route, and multi-seed autoplayer fuzz suites (ASan + UBSan)
make test

# Run the dual-mode autoplayer/fuzzer CLI directly on the native C recompilation
make autoplayer
./out/autoplayer --mode=native --seed=1492 --steps=500 --fuzz=25 --record-tape=/tmp/col.tape
./out/autoplayer --mode=native --replay-tape=/tmp/col.tape

# Drive a live DOSBox-X session through the exact same autoplayer policy
bash scripts/dosbox-autoplayer.sh 50 0.35 42 15

# Run the standalone CASM x86-16 compiler test suite (requires Node >= 22.6 and NASM)
make casm-test
```

If you have a local 1 MB DOSBox memory capture (`MEMDUMP.BIN`) from a running DOS session, placing it in the repo root (or passing its path as an argument to any test binary) automatically runs all tests against the real captured DOS memory state as well.

## Test Suites

1. **`tests/test_memdump_smoke.c`** — World/snapshot loader and map/unit/colony/tribe structural invariants.
2. **`tests/test_seg001_game_logic.c`** — Executes real `src/resident/seg001.c` bounds checks, ocean/forest terrain queries across all 4,176 tiles, colony/village/unit ownership queries, and live doubly-linked unit stack mutations (`unlink_unit_from_chain`, `link_unit_at_tile`).
3. **`tests/test_trade_routes.c`** — Links real `src/overlays/ovl_08.c` + `src/overlays/ovl_18.c` + `src/resident/seg001.c` (25 tests):
   - Trade route record/stop nibble packing, accessibility rules (continent vs ocean vs Europe), and stop compaction
   - Full automated 2-stop land wagon and 3-stop coastal ship delivery cycles with cargo priority sorting (`weight * stock`)
   - End-to-end transatlantic Europe roundtrips (`find_ocean_exit` → `depart_for_europe` → `process_ocean_travel` → sell/buy with royal tax → `depart_from_europe` → `land_arrived_ships`)
   - Manual cargo helpers (`unload_best_cargo`, `load_best_colony_cargo`) and `rebuild_nation_census`
   - **7 verified original 1994 `VICEROY.EXE` trade-route bug reproductions** (before-and-after characterization targets for minimal DOS patches):
     1. **`ovl_18.c:486` (`remove_route_record_and_reindex_units`)**: calls `set_unit_field15_hi` instead of `set_unit_field15_lo` when reindexing units on higher-numbered routes, leaving route indices stale/OOB and clobbering stop indices (even `>= 4`, past `stops[4]`).
     2. **`ovl_08.c:714` (`advance_trade_route`)**: checks Europe commodity boycott before checking `destination == 0x3E7`, blocking domestic colony unloads of boycotted goods.
     3. **`ovl_08.c:704–714`**: only selects the unit's nation record when `destination == 0x3E7`, allowing another nation's boycott mask to bleed into domestic route unloads.
     4. **`ovl_08.c:749`**: 16-bit multiplication wraparound on `weight * stock` causes huge stocks to wrap to `0` (leaving empty) or lose priority to low-value goods.
     5. **`ovl_08.c:738`**: load loop exits when `holds_occupied == capacity`, refusing to top off partially filled holds even though `calc_colony_slot_score` and `distribute_cargo_to_unit` support topping up.
     6. **`ovl_08.c:725` / `ovl_02.c:3640`**: automated domestic route unloads bypass warehouse capacity warnings (`DS:0x0890 == 0`), overflowing warehouses into end-of-turn spoilage.
     7. **`ovl_18.c:435–463` / `ovl_08.c:760`**: removing the last stop from a route leaves `stop_count == 0` on active `order == 2` units (divide-by-zero hazard on `(stop + 1) % stop_count`).
     8. **`seg001.c:1967` / `0x0528C` & `0x053BD`** *(caught live by GCC ASan CI!)*: when a solo trade-route ship (`order == 2`) departs for Europe on an empty high-seas tile, `disband_excess_sea_units` passes `tile_head == -1` into `assign_and_select_best_unit(-1)`, reading out-of-bounds `Unit[-1].x/.y` (`DS:0x3128..0x3129`, 28 bytes before `Unit[0]`). Guarded in portable C with an explicit comment.
