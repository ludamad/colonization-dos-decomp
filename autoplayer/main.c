/* Dual-mode Colonization Autoplayer & Fuzzer CLI.
 *
 * Modes:
 *   1. Native C recompilation fuzz/play mode (default):
 *        ./out/autoplayer --mode=native --seed=42 --steps=500 --fuzz=25 \
 *                         [--dump=MEMDUMP.BIN] [--record-tape=run.tape] \
 *                         [--replay-tape=run.tape] [--quiet]
 *      Directly drives the real decompiled C code through normal UI-legal
 *      keyboard/mouse events and verifies game invariants after every step.
 *
 *   2. Live DOSBox-X pipe mode:
 *        ./out/autoplayer --mode=pipe --seed=42 --fuzz=25
 *      Reads one "OBS ..." line per step from stdin (from scripts/dosbox-autoplayer.sh)
 *      and writes one canonical UI-legal input command ("KEY b", "MOVE 2",
 *      "KEY enter", "KEY down", "KEY space", "KEY esc", "CLICK x y") to stdout.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "autoplayer.h"
#include "native_engine.h"

static int run_pipe_mode(uint32_t seed, int fuzz_pct) {
  AutoplayerConfig cfg = autoplayer_default_config(seed, fuzz_pct);
  AutoplayerState ap;
  char line[1024];
  char cmd[128];

  autoplayer_init(&ap, &cfg);
  while (fgets(line, sizeof(line), stdin) != NULL) {
    ColObservation obs;
    ColInputEvent ev;
    if (line[0] == '\n' || line[0] == '\r' || line[0] == '#') continue;
    if (strncmp(line, "QUIT", 4) == 0) break;
    if (col_obs_parse_line(line, &obs) != 0) {
      fprintf(stderr, "pipe: failed to parse observation line\n");
      return 2;
    }
    ev = autoplayer_decide(&ap, &obs);
    col_input_format(&ev, cmd, sizeof(cmd));
    printf("%s\n", cmd);
    fflush(stdout);
  }
  return 0;
}

static int run_native_mode(uint32_t seed, int max_steps, int fuzz_pct,
                           const char *dump_path, const char *record_path,
                           const char *replay_path, int quiet) {
  static NativeEngine eng;
  AutoplayerConfig cfg = autoplayer_default_config(seed, fuzz_pct);
  AutoplayerState ap;
  FILE *rec_fp = NULL;
  FILE *rep_fp = NULL;
  int from_file;
  int step;
  char cmd[128];

  if (record_path) {
    rec_fp = fopen(record_path, "w");
    if (!rec_fp) { fprintf(stderr, "Failed to open %s for writing\n", record_path); return 1; }
    fprintf(rec_fp, "# colonization-dos-decomp replay tape seed=%u fuzz=%d\n",
            (unsigned)seed, fuzz_pct);
  }
  if (replay_path) {
    rep_fp = fopen(replay_path, "r");
    if (!rep_fp) { fprintf(stderr, "Failed to open %s for reading\n", replay_path); return 1; }
  }

  from_file = native_engine_init(&eng, dump_path, 3); /* Dutch human player */
  autoplayer_init(&ap, &cfg);

  if (native_engine_check_invariants(&eng) != 0) {
    if (rec_fp) fclose(rec_fp);
    if (rep_fp) fclose(rep_fp);
    return 1;
  }

  for (step = 0; step < max_steps; ++step) {
    ColObservation obs;
    ColInputEvent ev;

    if (rep_fp) {
      char rline[256];
      int got = 0;
      while (fgets(rline, sizeof(rline), rep_fp) != NULL) {
        if (rline[0] == '#' || rline[0] == '\n' || rline[0] == '\r') continue;
        if (col_input_parse(rline, &ev) != 0) {
          fprintf(stderr, "Replay tape parse error at step %d: %s", step, rline);
          fclose(rep_fp);
          return 1;
        }
        got = 1;
        break;
      }
      if (!got) break;
    } else {
      native_engine_observe(&eng, &obs);
      ev = autoplayer_decide(&ap, &obs);
    }

    if (rec_fp) {
      col_input_format(&ev, cmd, sizeof(cmd));
      fprintf(rec_fp, "%s\n", cmd);
    }

    if (native_engine_apply_input(&eng, &ev) != 0) {
      fprintf(stderr, "Step %d aborted due to safety violation!\n", step);
      if (rec_fp) fclose(rec_fp);
      if (rep_fp) fclose(rep_fp);
      return 1;
    }
    if (native_engine_check_invariants(&eng) != 0) {
      fprintf(stderr, "Step %d invariant violation (seed=%u)!\n", step, (unsigned)seed);
      if (rec_fp) fclose(rec_fp);
      if (rep_fp) fclose(rep_fp);
      return 1;
    }
    if (!rep_fp) {
      ColObservation post;
      native_engine_observe(&eng, &post);
      if (post.independence_won || post.game_lost) break;
    }
  }

  if (rec_fp) fclose(rec_fp);
  if (rep_fp) fclose(rep_fp);

  if (!quiet) {
    ColObservation fin;
    uint64_t cksum = native_engine_state_checksum(&eng);
    native_engine_observe(&eng, &fin);
    printf("Autoplayer [%s] seed=%u result=%s year=%u turns=%u steps=%u "
           "colonies=%u(+%u) buildings=%u rebel=%u%% mil=%u europe_buys=%u "
           "battles=%u ref_killed=%u lost=%u decl_turn=%u win_turn=%u "
           "invariants=%u/0fail checksum=0x%016llx\n",
           from_file ? dump_path : "synthetic",
           (unsigned)seed,
           fin.independence_won ? "INDEPENDENCE_VICTORY" :
             (fin.game_lost ? "DEFEAT" : "IN_PROGRESS"),
           (unsigned)fin.year,
           (unsigned)eng.stats.turns_completed,
           (unsigned)eng.stats.total_steps,
           (unsigned)fin.owned_colonies,
           (unsigned)eng.stats.colonies_founded,
           (unsigned)eng.stats.buildings_completed,
           (unsigned)fin.global_rebel_pct,
           (unsigned)fin.military_units,
           (unsigned)eng.stats.europe_purchases,
           (unsigned)eng.stats.combat_battles,
           (unsigned)eng.stats.ref_units_killed,
           (unsigned)eng.stats.player_units_lost,
           (unsigned)eng.stats.independence_declared_turn,
           (unsigned)eng.stats.victory_turn,
           (unsigned)eng.stats.invariant_checks,
           (unsigned long long)cksum);
  }
  return 0;
}

int main(int argc, char **argv) {
  int pipe_mode = 0;
  uint32_t seed = 42U;
  int steps = 300;
  int steps_set = 0;
  int fuzz_pct = 25;
  int quiet = 0;
  const char *dump_path = "MEMDUMP.BIN";
  const char *record_path = NULL;
  const char *replay_path = NULL;
  int i;

  for (i = 1; i < argc; ++i) {
    if (strcmp(argv[i], "--mode=pipe") == 0) pipe_mode = 1;
    else if (strcmp(argv[i], "--mode=native") == 0) pipe_mode = 0;
    else if (strncmp(argv[i], "--seed=", 7) == 0) seed = (uint32_t)strtoul(argv[i] + 7, NULL, 10);
    else if (strncmp(argv[i], "--steps=", 8) == 0) { steps = atoi(argv[i] + 8); steps_set = 1; }
    else if (strncmp(argv[i], "--fuzz=", 7) == 0) fuzz_pct = atoi(argv[i] + 7);
    else if (strncmp(argv[i], "--dump=", 7) == 0) dump_path = argv[i] + 7;
    else if (strncmp(argv[i], "--record-tape=", 14) == 0) record_path = argv[i] + 14;
    else if (strncmp(argv[i], "--replay-tape=", 14) == 0) replay_path = argv[i] + 14;
    else if (strcmp(argv[i], "--quiet") == 0) quiet = 1;
  }

  /* When replaying a tape without an explicit --steps limit, replay to EOF. */
  if (replay_path && !steps_set) {
    steps = 1000000;
  }

  if (pipe_mode) {
    return run_pipe_mode(seed, fuzz_pct);
  }
  return run_native_mode(seed, steps, fuzz_pct, dump_path, record_path, replay_path, quiet);
}
