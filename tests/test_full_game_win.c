/* Full-Game Realistic Victory Proof & Replay-Determinism Test Suite.
 *
 * Plays complete games of Sid Meier's Colonization from 1492 through:
 *   1. Exploration, landfall & colony founding (REAL ovl_08 + ovl_03)
 *   2. Colony workforce & construction (REAL seg002 + ovl_03 Docks/Stockade/Fort)
 *   3. Transatlantic Europe trade & Artillery/Veteran purchases (REAL ovl_04 + ovl_08)
 *   4. Revolutionary Sons of Liberty >= 50% (REAL ovl_03 + seg001)
 *   5. Declaration of Independence (KEY i) & defeating the 16-regiment REF (REAL seg001 firepower!)
 *   6. REAL ovl_03.c::ovl03_process_endgame_state() INDEPENDENCE VICTORY (game_options_low & 8)!
 *
 * Uses 100% UI-legal inputs (zero cheats, zero direct memory writes) and proves
 * bit-for-bit identical replay tape execution under ASan + UBSan! */
#include <stdio.h>
#include "autoplayer.h"
#include "native_engine.h"
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"

static int g_failed = 0;

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    g_failed = 1; \
    return; \
  } \
} while (0)

#define MAX_WIN_STEPS 24000

static void test_full_game_independence_victory_seed(uint32_t seed) {
  static NativeEngine eng;
  static NativeEngine eng_replay;
  static ColInputEvent tape[MAX_WIN_STEPS];
  AutoplayerConfig cfg = autoplayer_default_config(seed, 0); /* 0% random fuzz: pure grand strategy */
  AutoplayerState ap;
  ColObservation obs;
  int step;
  int tape_len = 0;
  uint64_t cksum_live, cksum_replay;

  cfg.target_colonies = 2;
  native_engine_init(&eng, NULL, 3); /* Dutch */
  autoplayer_init(&ap, &cfg);

  for (step = 0; step < MAX_WIN_STEPS; ++step) {
    ColInputEvent ev;
    native_engine_observe(&eng, &obs);
    if (obs.independence_won || obs.game_lost) break;

    ev = autoplayer_decide(&ap, &obs);
    tape[tape_len++] = ev;
    CHECK(native_engine_apply_input(&eng, &ev) == 0, "UI-legal input accepted");
    CHECK(native_engine_check_invariants(&eng) == 0, "game invariants hold");
  }

  native_engine_observe(&eng, &obs);
  printf("  seed=%u: result=%s year=%u turns=%u steps=%d cols=%u(+%u) bldgs=%u "
         "rebels=%u%% ff=%u mil=%u eur_buys=%u battles=%u ref_killed=%u ref_left=%u+%u "
         "lost=%u tory=%u interv=%u decl=T%u win=T%u\n",
         (unsigned)seed,
         obs.independence_won ? "INDEPENDENCE_VICTORY" :
           (obs.game_lost ? "DEFEAT" : "TIMEOUT"),
         (unsigned)obs.year,
         (unsigned)eng.stats.turns_completed,
         tape_len,
         (unsigned)obs.owned_colonies,
         (unsigned)eng.stats.colonies_founded,
         (unsigned)eng.stats.buildings_completed,
         (unsigned)obs.global_rebel_pct,
         (unsigned)Nation[3].father_count,
         (unsigned)obs.military_units,
         (unsigned)eng.stats.europe_purchases,
         (unsigned)eng.stats.combat_battles,
         (unsigned)eng.stats.ref_units_killed,
         (unsigned)obs.ref_units_on_map,
         (unsigned)obs.ref_reserves_europe,
         (unsigned)eng.stats.player_units_lost,
         (unsigned)ovl_bridge_stats.tory_uprisings,
         (unsigned)ovl_bridge_stats.foreign_interventions,
         (unsigned)eng.stats.independence_declared_turn,
         (unsigned)eng.stats.victory_turn);

  CHECK(obs.independence_declared == 1, "autoplayer achieved >=50% rebel sentiment & declared Independence!");
  CHECK(obs.independence_won == 1, "autoplayer defeated the REF & won REAL ovl_03 Independence Victory!");
  CHECK(eng.stats.buildings_completed >= 2, "autoplayer completed real buildings via ovl_03!");
  CHECK(eng.stats.ref_units_killed >= 10, "autoplayer defeated real REF regiments in combat!");
  CHECK(eng.stats.invariant_failures == 0, "zero invariant violations across entire full game");

  cksum_live = native_engine_state_checksum(&eng);

  /* Bit-for-bit replay verification over the entire recorded victory tape! */
  native_engine_init(&eng_replay, NULL, 3);
  for (step = 0; step < tape_len; ++step) {
    CHECK(native_engine_apply_input(&eng_replay, &tape[step]) == 0, "replay step succeeded");
  }
  CHECK(native_engine_check_invariants(&eng_replay) == 0, "replay invariants clean");
  cksum_replay = native_engine_state_checksum(&eng_replay);
  CHECK(cksum_live == cksum_replay, "full-game victory replay checksum matches bit-for-bit!");
  printf("  [PASS] full-game Independence Victory seed=%u (cksum=0x%016llx replay exact!)\n",
         (unsigned)seed, (unsigned long long)cksum_live);
}

static int test_full_game_1492_mapgen_victory(uint32_t seed) {
  static NativeEngine eng;
  static NativeEngine eng_replay;
  static ColInputEvent tape[MAX_WIN_STEPS];
  AutoplayerConfig cfg = autoplayer_default_config(seed, 0);
  AutoplayerState ap;
  ColObservation obs;
  int step;
  int tape_len = 0;
  uint64_t cksum_live, cksum_replay;

  native_engine_init_1492(&eng, (uint16_t)seed, 3); /* Dutch: open Atlantic, 0 colonies, REAL ovl_20 world mapgen! */
  autoplayer_init(&ap, &cfg);

  for (step = 0; step < MAX_WIN_STEPS; ++step) {
    ColInputEvent ev;
    native_engine_observe(&eng, &obs);
    if (obs.independence_won || obs.game_lost) break;

    ev = autoplayer_decide(&ap, &obs);
    tape[tape_len++] = ev;
    if (native_engine_apply_input(&eng, &ev) != 0) { g_failed = 1; return 0; }
    if (native_engine_check_invariants(&eng) != 0) { g_failed = 1; return 0; }
  }

  native_engine_observe(&eng, &obs);
  printf("  1492-mapgen seed=%u: result=%s year=%u turns=%u steps=%d cols=%u(+%u) bldgs=%u "
         "rebels=%u%% ff=%u mil=%u eur_buys=%u battles=%u ref_killed=%u ref_left=%u+%u "
         "lost=%u decl=T%u win=T%u\n",
         (unsigned)seed,
         obs.independence_won ? "INDEPENDENCE_VICTORY" :
           (obs.game_lost ? "DEFEAT" : "TIMEOUT"),
         (unsigned)obs.year,
         (unsigned)eng.stats.turns_completed,
         tape_len,
         (unsigned)obs.owned_colonies,
         (unsigned)eng.stats.colonies_founded,
         (unsigned)eng.stats.buildings_completed,
         (unsigned)obs.global_rebel_pct,
         (unsigned)Nation[3].father_count,
         (unsigned)obs.military_units,
         (unsigned)eng.stats.europe_purchases,
         (unsigned)eng.stats.combat_battles,
         (unsigned)eng.stats.ref_units_killed,
         (unsigned)obs.ref_units_on_map,
         (unsigned)obs.ref_reserves_europe,
         (unsigned)eng.stats.player_units_lost,
         (unsigned)eng.stats.independence_declared_turn,
         (unsigned)eng.stats.victory_turn);

  if (eng.stats.invariant_failures != 0) {
    fprintf(stderr, "FAIL: invariant failures on 1492 seed=%u\n", (unsigned)seed);
    g_failed = 1;
    return 0;
  }

  /* Verify bit-for-bit replay determinism on every 1492 mapgen game! */
  cksum_live = native_engine_state_checksum(&eng);
  native_engine_init_1492(&eng_replay, (uint16_t)seed, 3);
  for (step = 0; step < tape_len; ++step) {
    if (native_engine_apply_input(&eng_replay, &tape[step]) != 0) { g_failed = 1; return 0; }
  }
  if (native_engine_check_invariants(&eng_replay) != 0) { g_failed = 1; return 0; }
  cksum_replay = native_engine_state_checksum(&eng_replay);
  if (cksum_live != cksum_replay) {
    fprintf(stderr, "FAIL: 1492 mapgen replay checksum mismatch on seed=%u\n", (unsigned)seed);
    g_failed = 1;
    return 0;
  }
  if (obs.independence_won && eng.stats.colonies_founded >= 1 && eng.stats.ref_units_killed >= 10) {
    printf("  [PASS] 1492 ovl_20 mapgen Independence Victory seed=%u (cksum=0x%016llx replay exact!)\n",
           (unsigned)seed, (unsigned long long)cksum_live);
    return 1;
  }
  return 0;
}

int main(void) {
  static const uint32_t seeds[3] = { 1492U, 1776U, 42U };
  /* 5 diverse unseen 1492 ovl_20 mapgen seeds (held out from MC training seeds 1..10) */
  static const uint32_t mapgen_seeds[5] = { 106U, 108U, 112U, 115U, 118U };
  int i, mapgen_wins = 0;
  printf("=== Full-Game Realistic Independence Victory Test Suite ===\n");
  for (i = 0; i < 3; ++i) {
    test_full_game_independence_victory_seed(seeds[i]);
  }
  for (i = 0; i < 5; ++i) {
    mapgen_wins += test_full_game_1492_mapgen_victory(mapgen_seeds[i]);
  }
  if (mapgen_wins < 4) {
    fprintf(stderr, "FAIL: expected >= 4/5 1492 ovl_20 mapgen Independence Victories, got %d/5\n", mapgen_wins);
    g_failed = 1;
  }
  if (g_failed) return 1;
  printf("PASS: realistic full-game autoplayer won Independence Victory on 3/3 synthetic + %d/5 unseen 1492 ovl_20 mapgen seeds!\n", mapgen_wins);
  return 0;
}
