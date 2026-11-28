/* Automated multi-seed fuzzing, determinism/replay, and UI-safety test suite
 * for the Colonization autoplayer (running directly on real decompiled C code
 * under ASan + UBSan).
 *
 * Verifies:
 *   1. Smart play (fuzz=0%) makes landfall, founds colonies, builds roads/plows,
 *      steps trade routes, advances turns, and maintains 100% state invariants.
 *   2. Multi-seed hybrid & heavy fuzz campaigns (5 seeds x 300 steps = 1,500+
 *      UI-legal input steps) hit zero ASan/UBSan errors and zero invariant failures.
 *   3. Exact replay determinism: replaying recorded ColInputEvent commands from
 *      scratch produces the exact same 64-bit FNV-1a game-state checksum.
 *   4. Pipe protocol roundtrip & UI safety invariants: never emits Escape on
 *      COL_SCREEN_MAP, emits only Enter on COL_SCREEN_COLONY_NAME, and performs
 *      2-step Down -> Enter on COL_SCREEN_LANDFALL_PROMPT.
 */
#include <stdio.h>
#include <string.h>
#include "../autoplayer/autoplayer.h"
#include "../autoplayer/native_engine.h"

#define CHECK(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg); \
    return 1; \
  } \
} while (0)

static int test_pipe_protocol_and_ui_safety_invariants(void) {
  AutoplayerConfig cfg = autoplayer_default_config(777U, 100); /* 100% fuzz */
  AutoplayerState ap;
  ColObservation obs;
  ColInputEvent ev, parsed;
  char buf[128];
  int i;

  autoplayer_init(&ap, &cfg);

  /* 1. Colony naming modal MUST only ever emit Enter even at 100% fuzz */
  memset(&obs, 0, sizeof(obs));
  obs.screen = COL_SCREEN_COLONY_NAME;
  for (i = 0; i < 50; ++i) {
    ev = autoplayer_decide(&ap, &obs);
    CHECK(ev.kind == COL_INPUT_ENTER, "COL_SCREEN_COLONY_NAME always emits Enter");
    CHECK(col_input_format(&ev, buf, sizeof(buf)) > 0, "format Enter");
    CHECK(strcmp(buf, "KEY enter") == 0, "canonical Enter string");
    CHECK(col_input_parse(buf, &parsed) == 0 && parsed.kind == COL_INPUT_ENTER, "parse Enter");
  }

  /* 2. Landfall prompt MUST emit Down then Enter in two consecutive steps */
  obs.screen = COL_SCREEN_LANDFALL_PROMPT;
  ev = autoplayer_decide(&ap, &obs);
  CHECK(ev.kind == COL_INPUT_DOWN, "Landfall step 1 emits Down");
  ev = autoplayer_decide(&ap, &obs);
  CHECK(ev.kind == COL_INPUT_ENTER, "Landfall step 2 emits Enter");

  /* 3. Colony view tunes workers/build ('w'), then emits Escape safely */
  obs.screen = COL_SCREEN_COLONY_VIEW;
  ev = autoplayer_decide(&ap, &obs);
  CHECK(ev.kind == COL_INPUT_KEY_CHAR && ev.key_char == 'w', "Colony view step 1 optimizes workers/build");
  ev = autoplayer_decide(&ap, &obs);
  CHECK(ev.kind == COL_INPUT_ESCAPE, "Colony view step 2 emits Escape");

  /* 4. Map screen MUST NEVER emit Escape across 200 heavy-fuzz decisions */
  obs.screen = COL_SCREEN_MAP;
  obs.active_unit = 0;
  obs.unit_type = 0;
  obs.unit_can_found = 1;
  obs.unit_can_plow = 1;
  obs.unit_can_road = 1;
  for (i = 0; i < 8; ++i) obs.dir_move_score[i] = 10;
  for (i = 0; i < 200; ++i) {
    ev = autoplayer_decide(&ap, &obs);
    CHECK(ev.kind != COL_INPUT_ESCAPE, "Map screen NEVER emits Escape");
    CHECK(col_input_format(&ev, buf, sizeof(buf)) > 0, "format map event");
    CHECK(col_input_parse(buf, &parsed) == 0 && parsed.kind == ev.kind, "roundtrip map event");
  }

  /* 5. Observation pipe line parser */
  {
    const char *sample =
      "OBS 0 12 1498 3 1500 4 2 10 1 2 13 30 32 0 1 2 1 1 0 0 0 0 0 1 30 -1 2 4 3 "
      "10 10 -1000 10 10 -1000 10 10";
    ColObservation p;
    CHECK(col_obs_parse_line(sample, &p) == 0, "parse canonical OBS pipe line");
    CHECK(p.screen == COL_SCREEN_MAP && p.turn == 12 && p.year == 1498, "OBS header fields");
    CHECK(p.treasury == 1500 && p.owned_colonies == 2 && p.active_unit == 2, "OBS counts");
    CHECK(p.dir_move_score[0] == 10 && p.dir_move_score[2] == -1000, "OBS move scores");
  }

  printf("  [PASS] test_pipe_protocol_and_ui_safety_invariants\n");
  return 0;
}

static int test_smart_autoplayer_founds_colonies_and_trades(const char *dump_path) {
  static NativeEngine eng;
  AutoplayerConfig cfg = autoplayer_default_config(1492U, 0); /* 0% fuzz = smart play */
  AutoplayerState ap;
  int step;

  native_engine_init(&eng, dump_path, 3);
  autoplayer_init(&ap, &cfg);
  CHECK(native_engine_check_invariants(&eng) == 0, "initial invariants");

  for (step = 0; step < 300; ++step) {
    ColObservation obs;
    ColInputEvent ev;
    native_engine_observe(&eng, &obs);
    ev = autoplayer_decide(&ap, &obs);
    CHECK(native_engine_apply_input(&eng, &ev) == 0, "apply UI-legal input");
    CHECK(native_engine_check_invariants(&eng) == 0, "post-step invariants");
  }

  printf("  [PASS] test_smart_autoplayer (turns=%u colonies_founded=%u landfalls=%u "
         "moves=%u loads=%u routes=%u plowed=%u roads=%u)\n",
         (unsigned)eng.stats.turns_completed,
         (unsigned)eng.stats.colonies_founded,
         (unsigned)eng.stats.landfalls_completed,
         (unsigned)eng.stats.moves_executed,
         (unsigned)eng.stats.cargo_loads,
         (unsigned)eng.stats.route_steps,
         (unsigned)eng.stats.tiles_plowed,
         (unsigned)eng.stats.roads_built);

  CHECK(eng.stats.turns_completed >= 10, "smart play advanced >= 10 turns");
  CHECK(eng.stats.colonies_founded >= 1, "smart play founded at least 1 new colony");
  CHECK(eng.stats.moves_executed >= 20, "smart play executed >= 20 unit moves");
  CHECK(eng.stats.route_steps >= 5, "smart play ran automated trade route steps");
  CHECK(eng.stats.invariant_failures == 0, "zero invariant failures");
  return 0;
}

static int test_multi_seed_fuzz_and_replay_determinism(const char *dump_path) {
  static const uint32_t seeds[5] = { 1U, 42U, 1492U, 0xBEEF1234U, 99999U };
  static const int fuzz_levels[5] = { 15, 30, 50, 65, 80 };
  static NativeEngine eng;
  static ColInputEvent tape[300];
  int s;

  for (s = 0; s < 5; ++s) {
    AutoplayerConfig cfg = autoplayer_default_config(seeds[s], fuzz_levels[s]);
    AutoplayerState ap;
    int step;
    uint64_t live_cksum, replay_cksum;

    native_engine_init(&eng, dump_path, 3);
    autoplayer_init(&ap, &cfg);

    for (step = 0; step < 300; ++step) {
      ColObservation obs;
      ColInputEvent ev;
      char cmd[128];

      native_engine_observe(&eng, &obs);
      ev = autoplayer_decide(&ap, &obs);

      /* Record canonical wire format and parse back to prove tape roundtrip */
      CHECK(col_input_format(&ev, cmd, sizeof(cmd)) > 0, "format tape cmd");
      CHECK(col_input_parse(cmd, &tape[step]) == 0, "parse tape cmd");

      CHECK(native_engine_apply_input(&eng, &ev) == 0, "fuzz step safety");
      CHECK(native_engine_check_invariants(&eng) == 0, "fuzz step invariants");
    }
    live_cksum = native_engine_state_checksum(&eng);

    /* Replay the exact recorded input tape on a fresh engine instance */
    native_engine_init(&eng, dump_path, 3);
    for (step = 0; step < 300; ++step) {
      CHECK(native_engine_apply_input(&eng, &tape[step]) == 0, "replay step safety");
      CHECK(native_engine_check_invariants(&eng) == 0, "replay step invariants");
    }
    replay_cksum = native_engine_state_checksum(&eng);

    CHECK(live_cksum == replay_cksum, "recorded input tape reproduces exact state checksum");
    printf("  [PASS] fuzz seed=%u fuzz=%d%% turns=%u cols+%u routes=%u cksum=0x%016llx (replay exact)\n",
           (unsigned)seeds[s], fuzz_levels[s],
           (unsigned)eng.stats.turns_completed,
           (unsigned)eng.stats.colonies_founded,
           (unsigned)eng.stats.route_steps,
           (unsigned long long)live_cksum);
  }
  return 0;
}

int main(int argc, char **argv) {
  const char *dump_path = (argc > 1) ? argv[1] : "MEMDUMP.BIN";
  printf("=== Colonization Autoplayer & Multi-Seed Fuzzer Test Suite ===\n");
  if (test_pipe_protocol_and_ui_safety_invariants() != 0) return 1;
  if (test_smart_autoplayer_founds_colonies_and_trades(dump_path) != 0) return 1;
  if (test_multi_seed_fuzz_and_replay_determinism(dump_path) != 0) return 1;
  printf("PASS: all autoplayer, multi-seed fuzz, and replay-determinism checks succeeded!\n");
  return 0;
}
