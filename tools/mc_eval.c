/* Fast -O2 Multi-Seed 1492 Autoplayer Evaluator & Monte Carlo Rollout Harness.
 *
 * Evaluates an AutoplayerPolicy vector across arbitrary 1492 ovl_20 mapgen seeds
 * (and optional randomized Monte Carlo action exploration `--fuzz=N`) using 100%
 * UI-legal inputs, reporting win rate, victory year, Colonization score, and
 * defeat breakdown.
 */
#include <stdio.h>
#include <string.h>
#include "autoplayer.h"
#include "native_engine.h"
#include "trade_route_harness.h"
#include "ovl_full_bridge.h"

static int parse_int(const char *s) {
  int neg = 0, v = 0;
  if (*s == '-') { neg = 1; ++s; }
  while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); ++s; }
  return neg ? -v : v;
}

static int calc_col_score(const ColObservation *obs, uint8_t nat) {
  int pop = 0, i;
  for (i = 0; i < (int)colony_count; ++i) {
    if (Colony[i].nation == nat) pop += (int)Colony[i].population;
  }
  {
    int fathers = (int)Nation[nat].father_count;
    int base = pop + fathers * 5;
    int bonus = 0;
    if (obs->independence_won && obs->year < 1850U) {
      bonus = (int)(1850U - obs->year);
    }
    return base + bonus;
  }
}

static int parse_policy(const char *spec, AutoplayerConfig *cfg) {
  int v[15];
  int n = sscanf(spec, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
                 &v[0], &v[1], &v[2], &v[3], &v[4],
                 &v[5], &v[6], &v[7], &v[8], &v[9],
                 &v[10], &v[11], &v[12], &v[13], &v[14]);
  if (n != 15) return -1;
  cfg->target_colonies              = v[0];
  cfg->policy.min_pop_before_arm    = v[1];
  cfg->policy.min_pop_before_expand = v[2];
  cfg->policy.expand_max_turn       = v[3];
  cfg->policy.min_site_score_second = v[4];
  cfg->policy.decl_rebel_pct        = v[5];
  cfg->policy.decl_mil_ref_pct      = v[6];
  cfg->policy.decl_min_mil          = v[7];
  cfg->policy.decl_min_forts        = v[8];
  cfg->policy.decl_desperation_year = v[9];
  cfg->policy.decl_desperation_mil  = v[10];
  cfg->policy.artillery_buy_cap     = v[11];
  cfg->policy.tools_first_art_price = v[12];
  cfg->policy.sortie_garrison_thresh= v[13];
  cfg->policy.pickup_dock_immigrants= v[14];
  return 0;
}

int main(int argc, char **argv) {
  int start_seed = 1, end_seed = 20;
  int fuzz_pct = 0;
  int max_steps = 24000;
  int opt_diff = -1;
  int verbose = 1;
  const char *policy_spec = NULL;
  const char *record_tape = NULL;
  int i;

  for (i = 1; i < argc; ++i) {
    if (strncmp(argv[i], "--start=", 8) == 0) start_seed = parse_int(argv[i] + 8);
    else if (strncmp(argv[i], "--end=", 6) == 0) end_seed = parse_int(argv[i] + 6);
    else if (strncmp(argv[i], "--fuzz=", 7) == 0) fuzz_pct = parse_int(argv[i] + 7);
    else if (strncmp(argv[i], "--steps=", 8) == 0) max_steps = parse_int(argv[i] + 8);
    else if (strncmp(argv[i], "--diff=", 7) == 0) opt_diff = parse_int(argv[i] + 7);
    else if (strncmp(argv[i], "--policy=", 9) == 0) policy_spec = argv[i] + 9;
    else if (strncmp(argv[i], "--record-tape=", 14) == 0) record_tape = argv[i] + 14;
    else if (strcmp(argv[i], "--quiet") == 0) verbose = 0;
  }

  {
    int wins = 0, defeats = 0, timeouts = 0, total = 0;
    int early_wiped = 0, no_decl = 0, war_lost = 0;
    long sum_win_year = 0, sum_score = 0, sum_decl_turn = 0;
    int decl_count = 0;
    int s;

    for (s = start_seed; s <= end_seed; ++s) {
      static NativeEngine eng;
      AutoplayerConfig cfg = autoplayer_default_config((uint32_t)s, fuzz_pct);
      AutoplayerState ap;
      ColObservation obs;
      FILE *tfp = NULL;
      char cmd[128];
      int step;

      if (policy_spec && parse_policy(policy_spec, &cfg) != 0) {
        fprintf(stderr, "Invalid --policy (expected 15 comma-separated ints)\n");
        return 2;
      }

      native_engine_init_1492(&eng, (uint16_t)s, 3);
      if (opt_diff >= 0 && opt_diff <= 4) {
        extern uint8_t order_difficulty;
        difficulty = (uint8_t)opt_diff;
        order_difficulty = (uint8_t)opt_diff;
        royal_force_counts[0] = (int16_t)(15 + opt_diff * 3);
        royal_force_counts[1] = (int16_t)(8 + opt_diff * 2);
        royal_force_counts[2] = (int16_t)(4 + opt_diff);
        royal_force_counts[3] = (int16_t)(4 + opt_diff);
      }
      autoplayer_init(&ap, &cfg);
      if (record_tape && s == start_seed) {
        tfp = fopen(record_tape, "w");
        if (tfp) {
          fprintf(tfp, "# colonization-dos-decomp 1492 replay tape seed=%d nation=3 diff=%u\n",
                  s, (unsigned)difficulty);
        }
      }
      for (step = 0; step < max_steps; ++step) {
        ColInputEvent ev;
        native_engine_observe(&eng, &obs);
        if (obs.independence_won || obs.game_lost) break;
        ev = autoplayer_decide(&ap, &obs);
        if (tfp) {
          col_input_format(&ev, cmd, sizeof(cmd));
          fprintf(tfp, "%s\n", cmd);
        }
        if (native_engine_apply_input(&eng, &ev) != 0) break;
      }
      if (tfp) fclose(tfp);
      native_engine_observe(&eng, &obs);
      {
        int sc = calc_col_score(&obs, 3);
        const char *res = obs.independence_won ? "WIN" : (obs.game_lost ? "DEFEAT" : "TIMEOUT");
        if (obs.independence_won) {
          ++wins;
          sum_win_year += (long)obs.year;
        } else if (obs.game_lost) {
          ++defeats;
          if (obs.independence_declared) ++war_lost;
          else if (obs.owned_colonies == 0U) ++early_wiped;
          else ++no_decl;
        } else {
          ++timeouts;
        }
        if (eng.stats.independence_declared_turn > 0U) {
          sum_decl_turn += (long)eng.stats.independence_declared_turn;
          ++decl_count;
        }
        sum_score += (long)sc;
        ++total;
        if (verbose) {
          printf("seed=%3d %-7s yr=%u T=%3u cols=%u(+%u) forts=%u reb=%3u%% ff=%2u mil=%2u ref_k=%2u ref_l=%u+%u lost=%2u decl=T%3u score=%3d\n",
                 s, res, (unsigned)obs.year, (unsigned)eng.stats.turns_completed,
                 (unsigned)obs.owned_colonies, (unsigned)eng.stats.colonies_founded,
                 (unsigned)obs.fortified_colonies, (unsigned)obs.global_rebel_pct,
                 (unsigned)Nation[3].father_count, (unsigned)obs.military_units,
                 (unsigned)eng.stats.ref_units_killed, (unsigned)obs.ref_units_on_map,
                 (unsigned)obs.ref_reserves_europe, (unsigned)eng.stats.player_units_lost,
                 (unsigned)eng.stats.independence_declared_turn, sc);
        }
      }
    }
    printf("SUMMARY [%d..%d] wins=%d/%d (%.1f%%) defeats=%d(wiped=%d,nodecl=%d,war=%d) timeouts=%d avg_win_yr=%.1f avg_decl_T=%.1f avg_score=%.1f\n",
           start_seed, end_seed, wins, total, total ? 100.0 * wins / total : 0.0,
           defeats, early_wiped, no_decl, war_lost, timeouts,
           wins ? (double)sum_win_year / wins : 0.0,
           decl_count ? (double)sum_decl_turn / decl_count : 0.0,
           total ? (double)sum_score / total : 0.0);
  }
  return 0;
}
