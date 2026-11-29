/* Native C Recompilation Engine backend for the Colonization autoplayer/fuzzer.
 *
 * Emulates Colonization's UI screen state machine (map, landfall prompt,
 * colony naming modal, colony view, Europe harbor) and dispatches normal
 * UI-legal ColInputEvent commands directly into the REAL decompiled game
 * routines (src/resident/seg001.c, src/overlays/ovl_08.c, src/overlays/ovl_18.c).
 *
 * Also validates strict structural invariants after every single step and
 * computes a deterministic FNV-1a state checksum for replay verification.
 */
#ifndef COLONIZE_NATIVE_ENGINE_H
#define COLONIZE_NATIVE_ENGINE_H

#include "col_input.h"

typedef struct NativeEngineStats {
  uint32_t total_steps;
  uint32_t turns_completed;
  uint32_t moves_executed;
  uint32_t landfalls_completed;
  uint32_t colonies_founded;
  uint32_t tiles_plowed;
  uint32_t roads_built;
  uint32_t cargo_loads;
  uint32_t cargo_unloads;
  uint32_t route_steps;
  uint32_t europe_departures;
  uint32_t ocean_ticks;
  uint32_t buildings_completed;
  uint32_t europe_purchases;
  uint32_t units_armed;
  uint32_t combat_battles;
  uint32_t ref_units_killed;
  uint32_t player_units_lost;
  uint32_t colonies_captured_by_ref;
  uint32_t independence_declared_turn;
  uint32_t victory_turn;
  uint32_t invariant_checks;
  uint32_t invariant_failures;
} NativeEngineStats;

typedef struct NativeEngine {
  ColScreenMode screen;
  uint8_t player_nation;
  int16_t selected_unit;       /* Active unit awaiting input (-1 if none) */
  int16_t open_colony_idx;     /* Colony index while COL_SCREEN_COLONY_VIEW is open */
  int16_t pending_landfall_u;  /* Ship index while LANDFALL_PROMPT is open */
  uint8_t pending_landfall_x;
  uint8_t pending_landfall_y;
  int16_t landfall_cursor;     /* 0 = cancel, 1 = make landfall (after Down) */
  int16_t pending_found_u;     /* Colonist index while COLONY_NAME is open */
  int16_t unit_cursor;         /* Round-robin scan cursor for turn iteration */
  uint8_t unit_acted[300];     /* Per-turn acted flags for human units */
  uint32_t combat_rng;         /* Deterministic combat/REF PRNG for bit-exact replays */
  uint16_t colony_tuned_turn[64]; /* Tracks (turn + 1) when colony workers/build were tuned (0 = never) */
  NativeEngineStats stats;
} NativeEngine;

/* Initializes the native engine from `dump_path` (or the self-contained
 * synthetic world if `dump_path` is NULL/missing), spawns a balanced starter
 * expedition for `player_nation` if needed, and selects the first unit.
 * Returns 1 if loaded from real DOS dump, 0 if synthetic. */
int native_engine_init(NativeEngine *eng, const char *dump_path, uint8_t player_nation);

/* Initializes a 100% authentic 1492 New World game via REAL ovl_20 mapgen +
 * native settlements, with all 4 European powers starting on the eastern
 * Atlantic high seas with 0 colonies (1 Caravel/Merchantman + Veteran Soldier
 * + Hardy Pioneer each) and live European (ovl_13+14) & Native (ovl_11+12) AIs! */
int native_engine_init_1492(NativeEngine *eng, uint16_t map_seed, uint8_t player_nation);

/* Builds a read-only ColObservation from the live decompiled C game state. */
void native_engine_observe(const NativeEngine *eng, ColObservation *out);

/* Feeds one normal UI-legal input event into the native C game engine.
 * Returns 0 on success, non-zero if a fatal UI safety violation occurred
 * (e.g. Escape pressed on COL_SCREEN_MAP). */
int native_engine_apply_input(NativeEngine *eng, const ColInputEvent *ev);

/* Checks all game-state structural invariants (map bounds, doubly-linked unit
 * stack symmetry & acyclicity, hold bounds, colony stock non-negativity,
 * trade route stop bounds). Returns 0 if clean, non-zero on violation (printing
 * a clear diagnostic message to stderr). */
int native_engine_check_invariants(NativeEngine *eng);

/* Computes a deterministic 64-bit FNV-1a checksum over core game state
 * (turn, treasury, colonies, units, cargo holds, trade routes) so replay
 * tapes can verify bit-for-bit determinism. */
uint64_t native_engine_state_checksum(const NativeEngine *eng);

#endif /* COLONIZE_NATIVE_ENGINE_H */
