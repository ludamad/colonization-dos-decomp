# colonization-dos-decomp

Portable C decompilation, native ASan/UBSan test suites, and dual-mode full-game autoplayer for **Sid Meier's Colonization** (1994 DOS `VICEROY.EXE`).

> **Note:** This repository contains **only** clean-room lifted portable C source code, headers, tests, and build/audit tooling. No copyrighted game binaries, DOS RAM dumps, or game assets are included.

## Repository Layout

- `src/overlays/ovl_01_main_loop.c` .. `ovl_31_memory_rects.c` — All 31 VROOMM overlays lifted to portable 64-bit / Borland C89-compatible C (see [`docs/MODULES.md`](docs/MODULES.md))
- `src/resident/seg000_vga_sound_startup.c` .. `seg007_rtlink_vmm_allocator.c` — All 8 resident code segments lifted to portable C
- `src/overlays/portable_casm.h`, `src/overlays/overlay_stubs.h`, `src/defs/viceroy_types.h` — Shared portable types & declarations
- `autoplayer/` — Dual-mode UI-legal full-game autoplayer & seeded fuzzer (`out/autoplayer`):
  - `--mode=native`: emulates normal keyboard/mouse inputs directly on **6 linked real decompiled game modules** (`seg001`, `seg002`, `ovl_03`, `ovl_04`, `ovl_08`, `ovl_18`), capable of playing a complete zero-cheat game from 1492 through Exploration, Economy, Europe Trade, Sons of Liberty, Declaration of Independence, and **defeating the Royal Expeditionary Force (REF)** for **REAL `ovl_03` Independence Victory**!
  - `--mode=pipe`: speaks line-based `OBS` / `KEY` / `MOVE` / `CLICK` over stdin/stdout so `scripts/dosbox-autoplayer.sh` drives live DOSBox-X with the exact same policy
- `tests/` — **9 native 64-bit ASan + UBSan test suites** (running on a self-contained deterministic world, or optionally against a local `MEMDUMP.BIN`)
- `tools/casm/` — Custom byte-preserving C89-to-16-bit-DOS x86 compiler (`casm.ts`, `v2_compile.ts`, `lib/`, `tags/`, `include/`, and 73 standalone compiler tests)
- `tools/check_portable_overlays.py` — Automated portability & zero-raw-pointer-cast audit across all 39 C modules

## Quick Start

```bash
# Run static portability audit + compile all 39 C modules + build autoplayer + run all 9 ASan/UBSan tests + 73 CASM tests
make all

# Run all 10 native game-logic, economy, market, combat, pathfinding, trade-route, fuzz, and full-game victory suites (ASan + UBSan)
make test

# Verify all 11 toggleable bugfix & QoL patches (-DCOL_PATCH_ALL) under ASan + UBSan
make test-patched

# Build and run the full 37-module native SDL2 executable (zero hand-written renderer; links all 37 real 1994 modules)
# Requires your own legally owned 1994 Colonization asset directory (containing .PAL/.SS/.PIK/GSOUND.COL/etc.)
make native39
./out/colonize_native39 --data-dir /path/to/colonization/assets

# Build with all 11 community QoL & bugfix patches enabled (Fast AI, REF surrender fix, visited village badges, 64-route/16-item Trade Routes + Suggest Route)
rm -f out/colonize_native39 out/native39/obj/*.o
make native39 EXTRA_CFLAGS="-DCOL_PATCH_ALL"
./out/colonize_native39 --data-dir /path/to/colonization/assets --fast-ai --speed 2

# Watch the realistic multi-colony autoplayer, the Extended Trade Route + Suggest Route demo, or the emergent Fork-MCTS 3-colony 1492->1829 Victory tape live (F12 pauses, any key/click takes over!)
./out/colonize_native39 --data-dir /path/to/colonization/assets --seed 1492 --autoplay --fast-ai --speed 4
./out/colonize_native39 --data-dir /path/to/colonization/assets --seed 1492 --keys-file tapes/native39_trade_demo.keys --fast-ai --speed 10 --key-delay 15
./out/colonize_native39 --data-dir /path/to/colonization/assets --seed 1492 --keys-file tapes/native39_mcts_victory_1492.keys --speed 12 --key-delay 10

# Run multi-core POSIX fork() Fair Monte Carlo Lookahead headless (records a pure UI-legal replay tape you can watch live!)
./out/colonize_native39 --headless --no-audio --data-dir /path/to/colonization/assets --seed 1492 --lookahead --lookahead-horizon 30 --lookahead-rollouts 4 --record-keys /tmp/mcts_run.keys

# Run Recursive Self-Improvement (CEM policy evolution + 20-feature Ridge value distillation across train & held-out seeds)
python3 tools/self_improve.py --generations 4 --pop 8 --workers 12
# Play or run lookahead with the learned weights (tapes/learned_weights.txt):
./out/colonize_native39 --seed 1492 --weights tapes/learned_weights.txt --autoplay --fast-ai --speed 8
./out/colonize_native39 --seed 1492 --keys-file tapes/native39_learned_mcts_1492.keys --speed 12 --key-delay 10 --fast-ai

# Watch the headless full-game autoplayer win Independence Victory from 1492 -> 1653 with bit-exact replay!
make autoplayer
./out/autoplayer --mode=native --seed=1492 --steps=7000 --fuzz=0 --record-tape=/tmp/victory.tape
./out/autoplayer --mode=native --replay-tape=/tmp/victory.tape

# Drive a live DOSBox-X session through the exact same UI-legal autoplayer policy
bash scripts/dosbox-autoplayer.sh 50 0.35 42 15

# Run the standalone CASM x86-16 compiler test suite (requires Node >= 22.6 and NASM)
make casm-test
```

## Toggleable Patches (`src/defs/col_patches.h`)

By default (no `COL_PATCH_*` macros defined), all modules preserve 100% stock 1994 `VICEROY.EXE` behavior (and compile byte-identically on 16-bit DOS via CASM). Enable individual flags (`-DCOL_PATCH_<NAME>`) or the full suite (`-DCOL_PATCH_ALL`):

- `COL_PATCH_TRADE_ROUTE_DELETE_REINDEX` (`ovl_18`) — Fix route deletion clobbering stop index instead of route index
- `COL_PATCH_TRADE_ROUTE_DOMESTIC_BOYCOTT` (`ovl_08`) — Only enforce Europe boycotts at Europe stops
- `COL_PATCH_TRADE_ROUTE_SCORE_OVERFLOW` (`ovl_08`) — Saturate `weight * stock` at `32767` instead of wrapping mod `65536`
- `COL_PATCH_TRADE_ROUTE_TOPOFF_PARTIAL` (`ovl_08`) — Allow automated trade routes to top off partially filled holds
- `COL_PATCH_TRADE_ROUTE_ZERO_STOP_GUARD` (`ovl_18` + `ovl_08`) — Clear unit orders on 0-stop route & guard `% stop_count` divide-by-zero
- `COL_PATCH_COMBAT_PROMOTION_RANGE` (`ovl_16`) — Clamp `promotion_range >= 1` for Petty Criminals/Servants on high difficulty
- `COL_PATCH_COMBAT_RNG_FAIR` (`ovl_16`) — Best-of-3 fair combat RNG (preserves 50/50 parity, reduces extreme upsets)
- `COL_PATCH_PATHFINDING_PREFER_STRAIGHT` (`ovl_19`) — Prefer straight (N/E/S/W) over diagonal steps when total path cost ties
- `COL_PATCH_REF_SURRENDER_DEADLOCK` (`ovl_03` + `ovl_06`) — Fix all 4 verified 1994 War of Independence REF surrender soft-locks (stuck Man-o-War warship restore, non-Atlantic/unlandable landing fallback, warship reserve leak on 300-unit cap failure, and ocean-stranded REF land units blocking victory)
- `COL_PATCH_VISITED_VILLAGES_INFO` (`ovl_12` + `ovl_21` + `ovl_09`) — Remember visited native villages (using unused `Tribe.state` bit `0x80`), render a crisp gold/cyan visited badge on the 1994 map, and display retained taught skill & desired commodity in the sidebar
- `COL_PATCH_TRADE_ROUTES_EXTENDED` (`seg001` + `ovl_08` + `ovl_18`, native host builds) — Expand Trade Routes from 12 → 64 slots and 6 → all 16 commodity types per stop, add warehouse-safe & reserve-respecting arrival/end-of-turn load/unload, and add a **Suggest** button / `Suggest Smart Route` menu option (auto-detecting raw-to-factory feeds, high-price coastal→Europe exports, and inland→port feeders)

## `native39` Live Flags & Hotkeys

All `native39` QoL controls are 100% read-only on `g_dos_ram[]` and drive the real 1994 engine using only UI-legal keyboard/mouse inputs:

- `--fast-ai` — Skip AI/native turn animation delays and accelerate timer pumps during non-human turns (`| FastAI` shown in window title; live toggle **`Ctrl+F`** or **`Shift+F12`**)
- `--mlp FILE` — Load a V1 (`32 → 48 → 12`) or V2 (`48 → 64 → 48 → 22`, ~8 µs pure-C99 inference) Multi-Head Neural Network (`tapes/policy_mlp_v2.txt` Diverse-PBT champion: **83.3%** on 24 unseen Val seeds & **75.0%, AvgWinYr 1687.4, 0 deaths** on 24 unseen Test seeds; `tapes/policy_mlp_v2_viceroy.txt` for Viceroy). Train on CPU with `python3 tools/es_az_train.py --difficulty viceroy` or `python3 tools/az_train.py`
- `--difficulty D` — Select difficulty via UI-legal startup menu navigation (`0..4` or `discoverer|explorer|conquistador|governor|viceroy`)
- `--explore-eps P` — Optional ε-greedy policy exploration rate during self-play data collection
- `--lookahead` (`--lookahead-horizon H`, `--lookahead-rollouts R`, requires `--headless --no-audio`) — Multi-core POSIX `fork()` Fair Monte Carlo Lookahead with variable branch horizons (`H=12` tactical combat, `H=45` economy/expansion, `H=70` independence) and full Soft-Q telemetry (`--telemetry FILE`)
- **`F11`** — Toggle fullscreen
- **`F12`** — Pause/resume `--keys-file` replay or toggle the live multi-colony autoplayer
- **`Ctrl+E`** — Toggle **Auto-Shuttle Europe** for the active ship (loads colony exports, sails to High Seas → Europe, sells cargo, boards dock units, returns & unloads)
- **`Ctrl+P`** — Toggle **Auto-Pioneer** for the active pioneer (clears forest, plows, and builds roads around your colonies until tools run out)
- **`Ctrl+X`** — Toggle **Auto-Explore / Visit Villages** for the active scout/ship/explorer (prioritizes unvisited peaceful native villages and unexplored fog)
- **Any manual key / mouse click** — Immediately hands control back to the player and cancels automation for the active unit

## Native Test Suites (All 9 Pass Under ASan + UBSan + `-O2`)

1. **`tests/test_memdump_smoke.c`** — World/snapshot loader and map/unit/colony/tribe structural invariants.
2. **`tests/test_seg001_game_logic.c`** — Real `seg001_map_units_combat.c` map bounds, ocean/forest queries, ownership, and live doubly-linked unit stack mutations.
3. **`tests/test_seg002_colony_economy.c`** — Real `seg002_colony_economy.c` warehouse capacity tiers, cargo hold transfers/compaction, training nibbles, and 5×5 field yields.
4. **`tests/test_ovl03_colony_turn.c`** — Real `ovl_03_colony_turn_endgame.c` colony founding, 200-food colonist growth, hammer building completion, Liberty Bells → Rebel Sentiment >= 50%, warehouse spoilage, and real `ovl03_process_endgame_state()` Independence Victory & Defeat.
5. **`tests/test_ovl04_europe_market.c`** — Real `ovl_04_europe_market.c` bid/ask spreads, royal tax, boycotts, dynamic price pressure (including Dutch price-crash resistance), Artillery surcharge purchases, and European specialist recruitment.
6. **`tests/test_combat_and_independence.c`** — Real `seg001_map_units_combat.c` combat firepower (`calc_unit_firepower`, `calc_ai_combat_score`, Veteran +50%, Fort/Fortress defense, damaged Artillery penalty), War of Independence declaration, and REF amphibious landing waves.
7. **`tests/test_trade_routes.c`** — Real `ovl_08` + `ovl_18` + `ovl_04` + `seg002` + `seg001` (25 tests, including **7 verified original 1994 `VICEROY.EXE` trade-route bug repros** + GCC-ASan-caught bug #8 at `seg001:0x0528C`).
8. **`tests/test_autoplayer_fuzz.c`** — UI safety invariants, pipe protocol roundtrip, smart play, and 5-seed fuzzing with bit-exact FNV-1a replay checksum verification.
9. **`tests/test_full_game_win.c`** — Proves across 3 independent seeds (`1492`, `1776`, `42`) that the 100% UI-legal grand-strategy autoplayer plays from 1492 → expands → builds 14+ real buildings → trades & purchases Artillery/Veterans in Europe → reaches >= 60% Rebel Sentiment → Declares Independence → defeats all 16 REF regiments in 26–29 real battles → achieves **REAL `ovl_03` Independence Victory** with bit-for-bit replay tape determinism!
