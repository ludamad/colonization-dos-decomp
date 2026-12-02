/* Fair, Multi-Core POSIX fork() Monte Carlo Lookahead Engine (--lookahead)
 * for the real 37-module 1994 Sid Meier's Colonization native engine.
 *
 * Key properties:
 *   - Runs in --headless --no-audio mode (no Cocoa/SDL2/CoreAudio initialized),
 *     so POSIX fork() snapshots the exact 1 MiB virtual DOS RAM (g_dos_ram[]),
 *     C globals, and 37-module call stack in ~0.2 ms via copy-on-write.
 *   - Strictly FAIR (ZERO RNG exploitation): every forked rollout child
 *     immediately re-seeds the 1994 CRT LCG (crt_srand_and_rand), host rand(),
 *     and BIOS tick counter via dos_hal_reseed_rollout() with an independent
 *     rollout seed: (decision_id * 131 + candidate_idx * 17 + rollout_k * 997) ^ 0x5A3Cu.
 *   - Strictly read-only on g_dos_ram[] / g_dos_ds[]: emits ONLY UI-legal BIOS
 *     keys and INT 33h mouse events.
 *   - Heuristic-pruned macro-action branching at 5 strategic branch points:
 *       A. FOUND_SITE / LANDFALL (Colony #1, #2, #3 site selection)
 *       B. EXPAND_VS_JOIN        (Colonist join vs found 2nd/3rd colony)
 *       C. COMBAT_POSTURE        (Fortify vs Sortie vs Reinforce)
 *       D. EUROPE_BUY            (Artillery vs Recruit vs Ship vs Save gold)
 *       E. DECLARE_INDEP         (Declare Independence NOW vs Wait 15 turns)
 *   - Pure intrinsic Colonization victory & empire leaf evaluator (no hand-coded
 *     "avoid native villages" heuristics).
 */
#include "dos_native39_ai.h"
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define MCTS_MAX_CANDS 6
#define MCTS_MAX_PROCS 8

typedef struct {
    double   score;
    int      terminal; /* 0=horizon, 1=victory, -1=defeat/abort */
    uint16_t end_turn;
    uint16_t end_year;
    int      colonies;
    int      total_pop;
} MctsRolloutResult;

/* ── Configuration & Runtime State ──────────────────────────────────────── */
static int s_mcts_enabled = 0;
static int s_mcts_horizon = 25;
static int s_mcts_rollouts = 3;
static int s_mcts_decision_id = 0;

/* Macro-Option fork() Rollouts (--macro-lookahead): evaluate 5 whole-strategy options every N turns */
static int s_macro_lookahead = 0;
static int s_macro_interval = 20;
static int s_macro_horizon = 25;
static int s_macro_rollouts = 2;
static int s_macro_strat = 0;       /* 0=Default, 1=AztecNativeTrade, 2=MultiColonyExpand, 3=BellsBlitz, 4=MilSurge */
static int s_macro_next_turn = 10;

/* Child rollout state (only active inside forked children) */
static int s_mcts_in_child = 0;
static int s_mcts_child_pipe_fd = -1;
static int s_mcts_child_nation = 0;
static int s_mcts_target_turn = 0;
static int s_mcts_child_steps = 0;
static int s_mcts_child_max_steps = 0;
static uint32_t s_playout_rng = 0x12345678u;

/* Persistent macro & cooldown state (copied into children on fork, reset/applied per candidate) */
static Native39Macro s_unit_macro;
static int s_combat_posture = 0;       /* 0=default, 1=fortify, 2=sortie, 3=reinforce */
static int s_combat_posture_until = -1;
static int s_eu_buy_override = -1;     /* -1=default, 0=art, 1=recruit, 2=caravel, 3=merch, 4=save */
static int s_wait_indep_until = 0;

static int s_last_landfall_turn = -99;
static int s_last_found_turn = -99;
static int s_last_expand_turn = -99;
static int s_last_combat_turn = -99;
static int s_last_eu_turn = -99;
static int s_last_indep_turn = -99;

/* ── Loadable Recursive Self-Improvement Weights & Telemetry ────────────── */
static Native39Weights s_weights = {
    0,      /* loaded */
    0,      /* use_learned_value */
    0.0,    /* v_bias */
    {0},    /* v_w[20] */
    0.75,   /* value_blend */
    8.0,    /* decl_fort_mil */
    10.0,   /* decl_stockade_mil */
    12.0,   /* decl_open_mil */
    1700.0, /* decl_late_year */
    6.0,    /* decl_late_mil */
    1740.0, /* decl_force_year */
    14.0,   /* art_target */
    0.0,    /* recruit_max_cost (0 = Gen-0 disabled in non-MCTS) */
    1200.0, /* rush_buy_gold */
    4.0,    /* rush_buy_min_art */
    3.0,    /* th_pop2_thresh */
    6.0,    /* th_pop3_thresh */
    80.0,   /* eu_stock_thresh */
    4.0,    /* war_sortie_mil */
    6.0,    /* war_hunt_mil */
    0.0,    /* turn_penalty */
    0,      /* use_learned_policy */
    {0},    /* pi_eu_b */
    {{0}},  /* pi_eu_w */
    0.0,    /* pi_exp_b */
    {0},    /* pi_exp_w */
    {0},    /* pi_cbt_b */
    {{0}}   /* pi_cbt_w */
};

static FILE *s_telemetry_fp = NULL;
static int s_telemetry_last_turn = -99;
static int s_max_turns = 0;
static double s_explore_eps = 0.0;
static uint32_t s_explore_rng = 0xC0101492u;

void native39_set_explore_eps(double eps) {
    if (eps < 0.0) eps = 0.0;
    if (eps > 0.5) eps = 0.5;
    s_explore_eps = eps;
}

double n39_explore_eps(void) {
    return s_explore_eps;
}

static uint32_t n39_explore_next_rand(void) {
    s_explore_rng = s_explore_rng * 1664525u + 1013904223u;
    return s_explore_rng >> 8;
}

const Native39Weights *n39_weights(void) {
    return &s_weights;
}

void native39_set_max_turns(int max_turns) {
    s_max_turns = max_turns > 0 ? max_turns : 0;
}

int n39_max_turns(void) {
    return s_max_turns;
}

int native39_load_weights(const char *path) {
    FILE *fp;
    char line[256];
    if (!path || !path[0]) return -1;
    fp = fopen(path, "r");
    if (!fp) return -1;
    while (fgets(line, (int)sizeof(line), fp)) {
        char *eq, *k = line, *v;
        while (*k == ' ' || *k == '\t') k++;
        if (*k == '#' || *k == '\0' || *k == '\n' || *k == '\r') continue;
        eq = strchr(k, '=');
        if (!eq) continue;
        *eq = '\0';
        v = eq + 1;
        while (*v == ' ' || *v == '\t') v++;
        /* Strip trailing spaces on key */
        {
            char *ke = eq - 1;
            while (ke >= k && (*ke == ' ' || *ke == '\t')) *ke-- = '\0';
        }
        {
            double val = strtod(v, NULL);
            if (strcmp(k, "use_learned_value") == 0) s_weights.use_learned_value = (val >= 0.5) ? 1 : 0;
            else if (strcmp(k, "value_blend") == 0) s_weights.value_blend = val;
            else if (strcmp(k, "v_bias") == 0) s_weights.v_bias = val;
            else if (strncmp(k, "v_w", 3) == 0) {
                int idx = atoi(k + 3);
                if (idx >= 0 && idx < N39_NUM_FEATURES) s_weights.v_w[idx] = val;
            }
            else if (strcmp(k, "decl_fort_mil") == 0) s_weights.decl_fort_mil = val;
            else if (strcmp(k, "decl_stockade_mil") == 0) s_weights.decl_stockade_mil = val;
            else if (strcmp(k, "decl_open_mil") == 0) s_weights.decl_open_mil = val;
            else if (strcmp(k, "decl_late_year") == 0) s_weights.decl_late_year = val;
            else if (strcmp(k, "decl_late_mil") == 0) s_weights.decl_late_mil = val;
            else if (strcmp(k, "decl_force_year") == 0) s_weights.decl_force_year = val;
            else if (strcmp(k, "art_target") == 0) s_weights.art_target = val;
            else if (strcmp(k, "recruit_max_cost") == 0) s_weights.recruit_max_cost = val;
            else if (strcmp(k, "rush_buy_gold") == 0) s_weights.rush_buy_gold = val;
            else if (strcmp(k, "rush_buy_min_art") == 0) s_weights.rush_buy_min_art = val;
            else if (strcmp(k, "th_pop2_thresh") == 0) s_weights.th_pop2_thresh = val;
            else if (strcmp(k, "th_pop3_thresh") == 0) s_weights.th_pop3_thresh = val;
            else if (strcmp(k, "eu_stock_thresh") == 0) s_weights.eu_stock_thresh = val;
            else if (strcmp(k, "war_sortie_mil") == 0) s_weights.war_sortie_mil = val;
            else if (strcmp(k, "war_hunt_mil") == 0) s_weights.war_hunt_mil = val;
            else if (strcmp(k, "turn_penalty") == 0) s_weights.turn_penalty = val;
            else if (strcmp(k, "use_learned_policy") == 0) s_weights.use_learned_policy = (val >= 0.5) ? 1 : 0;
            else if (strncmp(k, "pi_eu_b", 7) == 0) {
                int c = atoi(k + 7);
                if (c >= 0 && c < 4) s_weights.pi_eu_b[c] = val;
            } else if (strncmp(k, "pi_eu_w", 7) == 0) {
                int c = 0, fi = 0;
                if (sscanf(k + 7, "%d_%d", &c, &fi) == 2 && c >= 0 && c < 4 && fi >= 0 && fi < N39_NUM_FEATURES) {
                    s_weights.pi_eu_w[c][fi] = val;
                }
            } else if (strcmp(k, "pi_exp_b") == 0) {
                s_weights.pi_exp_b = val;
            } else if (strncmp(k, "pi_exp_w", 8) == 0) {
                int fi = atoi(k + 8);
                if (fi >= 0 && fi < N39_NUM_FEATURES) s_weights.pi_exp_w[fi] = val;
            } else if (strncmp(k, "pi_cbt_b", 8) == 0) {
                int c = atoi(k + 8);
                if (c >= 0 && c < 3) s_weights.pi_cbt_b[c] = val;
            } else if (strncmp(k, "pi_cbt_w", 8) == 0) {
                int c = 0, fi = 0;
                if (sscanf(k + 8, "%d_%d", &c, &fi) == 2 && c >= 0 && c < 3 && fi >= 0 && fi < N39_NUM_FEATURES) {
                    s_weights.pi_cbt_w[c][fi] = val;
                }
            }
        }
    }
    fclose(fp);
    s_weights.loaded = 1;
    return 0;
}

int native39_set_telemetry_path(const char *path) {
    if (s_telemetry_fp) {
        fclose(s_telemetry_fp);
        s_telemetry_fp = NULL;
    }
    s_telemetry_last_turn = -99;
    if (!path || !path[0]) return 0;
    s_telemetry_fp = fopen(path, "w");
    return s_telemetry_fp ? 0 : -1;
}

void n39_extract_features(int nation, double out_f[N39_NUM_FEATURES]) {
    uint16_t turn = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);
    uint16_t unit_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint16_t col_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    uint16_t rebel_pct = n39_rd16(g_dos_ds + DS_REBEL_PCT);
    int16_t king_nation = n39_rd16s(g_dos_ds + DS_KING_NATION);
    int indep_war = ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x01u) != 0u);
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    int32_t gold = n39_rd32s(nat_rec + 0x2Au);
    int fathers = (int)nat_rec[0x14u];
    uint8_t eu_xy = (uint8_t)(nation - 20);
    int total_pop = 0, my_cols = 0, fort_cnt = 0, stockade_cnt = 0;
    int th_workers = 0, carp_workers = 0;
    int my_mil = 0, my_art = 0, my_ships = 0, at_col_mil = 0;
    int enemies_near_cols = 0, ref_map_units = 0, ref_reserves = 0;
    int col_xs[50], col_ys[50];
    int i, ci;

    if (col_count > 50u) col_count = 50u;
    for (ci = 0; ci < (int)col_count; ++ci) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
        int pop = (int8_t)c[0x1F];
        if (pop > 0 && (int)c[0x1A] == nation) {
            int w;
            col_xs[my_cols] = (int)c[0x00];
            col_ys[my_cols] = (int)c[0x01];
            my_cols++;
            total_pop += pop;
            if ((c[0x84u] & 0x06u) != 0u) fort_cnt++;
            else if ((c[0x84u] & 0x01u) != 0u) stockade_cnt++;
            for (w = 0; w < pop && w < 32; ++w) {
                if (c[0x20u + (uint32_t)w] == 17u) th_workers++;
                else if (c[0x20u + (uint32_t)w] == 13u) carp_workers++;
            }
        }
    }

    if (unit_count > 300u) unit_count = 300u;
    for (i = 0; i < (int)unit_count; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        int uo = (int)(u[3] & 0x0Fu);
        if (uo == nation) {
            if (n39_is_ship_type(u[2])) {
                my_ships++;
            } else if (n39_is_military_type(u[2]) && (u[0] != eu_xy || u[1] != eu_xy)) {
                my_mil++;
                if (u[2] == 11u) my_art++;
                for (ci = 0; ci < my_cols; ++ci) {
                    if ((int)u[0] == col_xs[ci] && (int)u[1] == col_ys[ci]) {
                        at_col_mil++;
                        break;
                    }
                }
            }
        } else if (n39_is_hostile_unit(u, nation, indep_war, king_nation)) {
            int ux = (int)u[0], uy = (int)u[1];
            for (ci = 0; ci < my_cols; ++ci) {
                int dx = abs(ux - col_xs[ci]);
                int dy = abs(uy - col_ys[ci]);
                if ((dx > dy ? dx : dy) <= 4) {
                    enemies_near_cols++;
                    break;
                }
            }
            if (indep_war && king_nation >= 0 && uo == (int)king_nation && !n39_is_ship_type(u[2])) {
                ref_map_units++;
            }
        }
    }

    ref_reserves = (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                   (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                   (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
    if (ref_reserves < 0) ref_reserves = 0;

    out_f[0]  = (double)turn / 300.0;
    out_f[1]  = (double)total_pop / 20.0;
    out_f[2]  = (double)my_cols / 5.0;
    out_f[3]  = (double)my_mil / 16.0;
    out_f[4]  = (double)my_art / 12.0;
    out_f[5]  = (double)fathers / 12.0;
    out_f[6]  = (double)rebel_pct / 100.0;
    out_f[7]  = (double)gold / 5000.0;
    out_f[8]  = (double)fort_cnt / 3.0;
    out_f[9]  = (double)stockade_cnt / 3.0;
    out_f[10] = (double)enemies_near_cols / 10.0;
    out_f[11] = (double)ref_reserves / 30.0;
    out_f[12] = (double)ref_map_units / 15.0;
    out_f[13] = indep_war ? 1.0 : 0.0;
    out_f[14] = (double)th_workers / 6.0;
    out_f[15] = (double)carp_workers / 4.0;
    out_f[16] = ((double)th_workers * (1.0 + (double)rebel_pct / 100.0)) / 10.0;
    out_f[17] = (double)my_ships / 4.0;
    out_f[18] = (double)at_col_mil / 12.0;
    out_f[19] = (ref_reserves + ref_map_units > 0)
                    ? ((double)my_mil / (double)(ref_reserves + ref_map_units))
                    : ((double)my_mil / 12.0);
}

static Native39MLP s_mlp;

int n39_mlp_is_loaded(void) {
    return s_mlp.loaded;
}

int n39_mlp_version(void) {
    return s_mlp.loaded;
}

static double s_knobs[N39_NUM_KNOBS];
static int    s_knobs_loaded = 0;

int native39_load_mlp(const char *path) {
    FILE *fp;
    char hdr[64];
    int i, j;
    if (!path || !path[0]) return -1;
    fp = fopen(path, "r");
    if (!fp) return -1;
    /* Skip leading # comment lines */
    for (;;) {
        int ch = fgetc(fp);
        if (ch == EOF) { fclose(fp); return -1; }
        if (ch == '#') {
            while ((ch = fgetc(fp)) != EOF && ch != '\n') {}
            continue;
        }
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') continue;
        ungetc(ch, fp);
        break;
    }
    if (fscanf(fp, "%63s", hdr) != 1) { fclose(fp); return -1; }
    memset(&s_mlp, 0, sizeof(s_mlp));
    if (strcmp(hdr, "N39_MLP_V1") == 0) {
        int nin = 0, nhid = 0, nout = 0;
        double blend = 0.5;
        if (fscanf(fp, "%d %d %d %lf", &nin, &nhid, &nout, &blend) != 4 ||
            nin != N39_MLP_IN || nhid != N39_MLP_HIDDEN || nout != N39_MLP_OUT) {
            fclose(fp);
            return -1;
        }
        s_mlp.value_blend = blend;
        for (i = 0; i < N39_MLP_HIDDEN; ++i)
            for (j = 0; j < N39_MLP_IN; ++j)
                if (fscanf(fp, "%lf", &s_mlp.w1[i][j]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP_HIDDEN; ++i)
            if (fscanf(fp, "%lf", &s_mlp.b1[i]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP_OUT; ++i)
            for (j = 0; j < N39_MLP_HIDDEN; ++j)
                if (fscanf(fp, "%lf", &s_mlp.w2[i][j]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP_OUT; ++i)
            if (fscanf(fp, "%lf", &s_mlp.b2[i]) != 1) { fclose(fp); return -1; }
        fclose(fp);
        s_mlp.loaded = 1;
        return 0;
    } else if (strcmp(hdr, "N39_MLP_V2") == 0) {
        int nin = 0, nh1 = 0, nh2 = 0, nout = 0;
        double blend = 0.4;
        if (fscanf(fp, "%d %d %d %d %lf", &nin, &nh1, &nh2, &nout, &blend) != 5 ||
            nin != N39_MLP2_IN || nh1 != N39_MLP2_H1 || nh2 != N39_MLP2_H2 || nout != N39_MLP2_OUT) {
            fclose(fp);
            return -1;
        }
        s_mlp.value_blend = blend;
        for (i = 0; i < N39_MLP2_H1; ++i)
            for (j = 0; j < N39_MLP2_IN; ++j)
                if (fscanf(fp, "%lf", &s_mlp.v2_w1[i][j]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP2_H1; ++i)
            if (fscanf(fp, "%lf", &s_mlp.v2_b1[i]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP2_H2; ++i)
            for (j = 0; j < N39_MLP2_H1; ++j)
                if (fscanf(fp, "%lf", &s_mlp.v2_w2[i][j]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP2_H2; ++i)
            if (fscanf(fp, "%lf", &s_mlp.v2_b2[i]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP2_OUT; ++i)
            for (j = 0; j < N39_MLP2_H2; ++j)
                if (fscanf(fp, "%lf", &s_mlp.v2_w3[i][j]) != 1) { fclose(fp); return -1; }
        for (i = 0; i < N39_MLP2_OUT; ++i)
            if (fscanf(fp, "%lf", &s_mlp.v2_b3[i]) != 1) { fclose(fp); return -1; }
        /* Optional trailing KNOBS line: 12 unconstrained floats mapped via sigmoid to [lo, hi] */
        {
            char ktag[32];
            s_knobs_loaded = 0;
            if (fscanf(fp, "%31s", ktag) == 1 && strcmp(ktag, "KNOBS") == 0) {
                int ok_k = 1;
                for (i = 0; i < N39_NUM_KNOBS; ++i) {
                    if (fscanf(fp, "%lf", &s_knobs[i]) != 1) { ok_k = 0; break; }
                }
                if (ok_k) s_knobs_loaded = 1;
            }
        }
        fclose(fp);
        s_mlp.loaded = 2;
        return 0;
    }
    fclose(fp);
    return -1;
}

void n39_extract_features32(int nation, double out_f[N39_MLP_IN]) {
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    uint16_t col_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    uint16_t rebel_pct = n39_rd16(g_dos_ds + DS_REBEL_PCT);
    uint16_t art_bought = n39_rd16(nat_rec + 0x1Eu);
    int indep_war = ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x01u) != 0u);
    int dock_cnt = (int)n39_rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
    int rec_cost = n39_europe_recruit_cost(nation);
    int art_cost = 500 + (int)art_bought * 100;
    int tax_rate = (int)nat_rec[0x03u];
    int total_food = 0, total_lumber = 0, total_sellable = 0;
    int prim_pop = 0, prim_fort = 0, prim_stockade = 0;
    int native_wars = 0;
    int ci, k;

    n39_extract_features(nation, out_f);

    if (col_count > 50u) col_count = 50u;
    for (ci = 0; ci < (int)col_count; ++ci) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
        int pop = (int8_t)c[0x1F];
        if (pop > 0 && (int)c[0x1A] == nation) {
            total_food += (int)n39_rd16s(c + 0x9Au);
            total_lumber += (int)n39_rd16s(c + 0x9Au + 5u * 2u);
            for (k = 1; k <= 12; ++k) {
                int amt;
                if (k == 5 || k == 10 || k == 11) continue;
                amt = (int)n39_rd16s(c + 0x9Au + (uint32_t)k * 2u);
                if (amt > 0) total_sellable += amt;
            }
            if (pop > prim_pop) {
                prim_pop = pop;
                prim_fort = ((c[0x84u] & 0x06u) != 0u) ? 1 : 0;
                prim_stockade = ((c[0x84u] & 0x07u) != 0u) ? 1 : 0;
            }
        }
    }
    for (k = 4; k < 12; ++k) {
        uint8_t dip = g_dos_ds[0x883Cu + (uint32_t)nation * NATION_STRIDE + (uint32_t)k];
        if ((dip & 0x20u) != 0u && (dip & 0x40u) == 0u) native_wars++;
    }

    out_f[20] = (double)tax_rate / 100.0;
    out_f[21] = (double)dock_cnt / 5.0;
    out_f[22] = (double)art_cost / 1500.0;
    out_f[23] = (double)rec_cost / 500.0;
    out_f[24] = (double)total_food / 400.0;
    out_f[25] = (double)total_lumber / 200.0;
    out_f[26] = (double)total_sellable / 400.0;
    out_f[27] = (double)prim_pop / 12.0;
    out_f[28] = (double)prim_fort;
    out_f[29] = (double)prim_stockade;
    out_f[30] = (!indep_war && rebel_pct >= 50u) ? 1.0 : 0.0;
    out_f[31] = (double)native_wars / 4.0;
}

void n39_extract_features48(int nation, double out_f[N39_MLP2_IN]) {
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    uint16_t col_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    uint16_t unit_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    int16_t king_nation = n39_rd16s(g_dos_ds + DS_KING_NATION);
    int indep_war = ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x01u) != 0u);
    int foreign_int = ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x40u) != 0u) ? 1 : 0;
    int32_t gold = n39_rd32s(nat_rec + 0x2Au);
    uint16_t art_bought = n39_rd16(nat_rec + 0x1Eu);
    int art_cost = 500 + (int)art_bought * 100;
    int rec_cost = n39_europe_recruit_cost(nation);
    int w = 0, h = 0;
    const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
    int ref_map_land = 0, king_cols = 0, my_cols = 0, tot_pop = 0;
    int tot_hammers = 0, tot_tools = 0, tot_muskets = 0, tot_horses = 0;
    int prim_pop = 0, prim_carp = 0, prim_press = 0, prim_armory = 0;
    int prim_th = 0, prim_food = 0, prim_lumber = 0;
    int ci, ui;

    n39_extract_features32(nation, out_f);

    if (col_count > 50u) col_count = 50u;
    for (ci = 0; ci < (int)col_count; ++ci) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
        int pop = (int8_t)c[0x1F];
        if (pop <= 0) continue;
        if (indep_war && king_nation >= 0 && (int)c[0x1A] == (int)king_nation) {
            king_cols++;
            continue;
        }
        if ((int)c[0x1A] != nation) continue;
        my_cols++;
        tot_pop += pop;
        tot_hammers += (int)n39_rd16s(c + 0x96u);
        tot_tools   += (int)n39_rd16s(c + 0x9Au + 10u * 2u);
        tot_muskets += (int)n39_rd16s(c + 0x9Au + 11u * 2u);
        tot_horses  += (int)n39_rd16s(c + 0x9Au + 12u * 2u);
        if (pop > prim_pop) {
            int k;
            prim_pop = pop;
            prim_carp = ((c[0x86u] & 0x06u) != 0u) ? 1 : 0;   /* Carpenter Shop / Lumber Mill */
            prim_press = ((c[0x85u] & 0x60u) != 0u) ? 1 : 0;  /* Printing Press / Newspaper */
            prim_armory = ((c[0x84u] & 0x38u) != 0u) ? 1 : 0; /* Armory / Magazine / Arsenal */
            prim_food = (int)n39_rd16s(c + 0x9Au);
            prim_lumber = (int)n39_rd16s(c + 0x9Au + 5u * 2u);
            prim_th = 0;
            for (k = 0; k < pop && k < 32; ++k) {
                if (c[0x20u + (uint32_t)k] == 17u) prim_th++;
            }
        }
    }
    if (unit_count > 300u) unit_count = 300u;
    if (indep_war && king_nation >= 0) {
        for (ui = 0; ui < (int)unit_count; ++ui) {
            const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)ui * UNIT_STRIDE;
            if ((int)(eu[3] & 0x0Fu) == (int)king_nation && (eu[2] == 6 || eu[2] == 8 || eu[2] == 11)) {
                if (!terr || !n39_tile_is_ocean(terr, w, h, (int)eu[0], (int)eu[1])) {
                    ref_map_land++;
                }
            }
        }
    }

    out_f[32] = (double)ref_map_land / 25.0;
    out_f[33] = (double)king_cols / 3.0;
    out_f[34] = (double)foreign_int;
    out_f[35] = (my_cols > 0) ? ((double)tot_pop / (double)my_cols / 10.0) : 0.0;
    out_f[36] = (double)tot_hammers / 200.0;
    out_f[37] = (double)tot_tools / 200.0;
    out_f[38] = (double)tot_muskets / 200.0;
    out_f[39] = (double)tot_horses / 200.0;
    out_f[40] = (double)prim_carp;
    out_f[41] = (double)prim_press;
    out_f[42] = (double)prim_armory;
    out_f[43] = (double)prim_th / 3.0;
    out_f[44] = (double)prim_food / 200.0;
    out_f[45] = (double)prim_lumber / 100.0;
    out_f[46] = (gold >= art_cost) ? 1.0 : 0.0;
    out_f[47] = (gold >= rec_cost) ? 1.0 : 0.0;
}

int n39_mlp_forward(int nation, double out[N39_MLP_OUT]) {
    double x[N39_MLP_IN];
    double h[N39_MLP_HIDDEN];
    int i, j;
    if (s_mlp.loaded != 1) return 0;
    n39_extract_features32(nation, x);
    for (i = 0; i < N39_MLP_HIDDEN; ++i) {
        double sum = s_mlp.b1[i];
        for (j = 0; j < N39_MLP_IN; ++j) sum += s_mlp.w1[i][j] * x[j];
        h[i] = (sum > 0.0) ? sum : 0.0; /* ReLU */
    }
    for (i = 0; i < N39_MLP_OUT; ++i) {
        double sum = s_mlp.b2[i];
        for (j = 0; j < N39_MLP_HIDDEN; ++j) sum += s_mlp.w2[i][j] * h[j];
        out[i] = sum;
    }
    return 1;
}

int n39_mlp2_forward(int nation, double out[N39_MLP2_OUT]) {
    double x[N39_MLP2_IN];
    double h1[N39_MLP2_H1];
    double h2[N39_MLP2_H2];
    int i, j;
    if (s_mlp.loaded != 2) return 0;
    n39_extract_features48(nation, x);
    for (i = 0; i < N39_MLP2_H1; ++i) {
        double sum = s_mlp.v2_b1[i];
        for (j = 0; j < N39_MLP2_IN; ++j) sum += s_mlp.v2_w1[i][j] * x[j];
        h1[i] = (sum > 0.0) ? sum : 0.0;
    }
    for (i = 0; i < N39_MLP2_H2; ++i) {
        double sum = s_mlp.v2_b2[i];
        for (j = 0; j < N39_MLP2_H1; ++j) sum += s_mlp.v2_w2[i][j] * h1[j];
        h2[i] = (sum > 0.0) ? sum : 0.0;
    }
    for (i = 0; i < N39_MLP2_OUT; ++i) {
        double sum = s_mlp.v2_b3[i];
        for (j = 0; j < N39_MLP2_H2; ++j) sum += s_mlp.v2_w3[i][j] * h2[j];
        out[i] = sum;
    }
    return 1;
}

static int n39_pick_from_logits(const double *logits, const int *avail, int n, int fallback) {
    int best = fallback, c;
    double best_v = -1e18;
    for (c = 0; c < n; ++c) {
        if (avail && !avail[c]) continue;
        if (logits[c] > best_v) { best_v = logits[c]; best = c; }
    }
    /* Optional epsilon-greedy exploration during training data collection */
    if (s_explore_eps > 0.0 && !s_mcts_in_child) {
        double u = (double)(n39_explore_next_rand() & 0xFFFFu) / 65536.0;
        if (u < s_explore_eps) {
            int legal[8], nl = 0;
            for (c = 0; c < n && nl < 8; ++c) {
                if (!avail || avail[c]) legal[nl++] = c;
            }
            if (nl > 1) return legal[n39_explore_next_rand() % (uint32_t)nl];
        }
    }
    return best;
}

void n39_telemetry_maybe_log(int nation, uint16_t turn, uint16_t year) {
    double f[N39_MLP2_IN];
    int i;
    if (!s_telemetry_fp || s_mcts_in_child) return;
    if ((int)turn < s_telemetry_last_turn + 6) return;
    s_telemetry_last_turn = (int)turn;
    n39_extract_features48(nation, f);
    fprintf(s_telemetry_fp, "S %u %u", (unsigned)turn, (unsigned)year);
    for (i = 0; i < N39_MLP2_IN; ++i) {
        fprintf(s_telemetry_fp, " %.5f", f[i]);
    }
    fprintf(s_telemetry_fp, "\n");
}

int n39_policy_pick_europe(int nation, int can_art, int can_rec, int can_ship) {
    /* Returns: 0=Artillery, 1=Recruit, 2=Caravel, 3=Save, or -1 if disabled */
    int avail[4];
    int best = 3, c, fi;
    double best_v = -1e18;
    avail[0] = can_art;
    avail[1] = can_rec;
    avail[2] = can_ship;
    avail[3] = 1; /* Save is always legal */
    if (n39_active_macro_strat() == 4 && can_art) return 0; /* MilSurge: buy Artillery! */
    if ((n39_active_macro_strat() == 5 || n39_active_macro_strat() == 6) && can_art) return 0; /* Grandmaster Multi-Colony Fortress */
    if (n39_active_macro_strat() == 2 && can_rec) return 1; /* MultiColonyExpand: recruit colonists! */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 2, avail, 4, 3);
    }
    if (s_mlp.loaded == 1) {
        double out[N39_MLP_OUT];
        n39_mlp_forward(nation, out);
        return n39_pick_from_logits(out + 1, avail, 4, 3);
    }
    if (!s_weights.use_learned_policy) return -1;
    {
        double f[N39_NUM_FEATURES];
        n39_extract_features(nation, f);
        for (c = 0; c < 4; ++c) {
            double v;
            if (!avail[c]) continue;
            v = s_weights.pi_eu_b[c];
            for (fi = 0; fi < N39_NUM_FEATURES; ++fi) v += s_weights.pi_eu_w[c][fi] * f[fi];
            if (v > best_v) { best_v = v; best = c; }
        }
    }
    return best;
}

int n39_policy_should_expand(int nation) {
    if (n39_active_macro_strat() == 2) return 1; /* MultiColonyExpand macro option */
    if (n39_active_macro_strat() == 3) return 0; /* BellsBlitz keeps focus on core colony */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 6, NULL, 2, 0);
    }
    if (s_mlp.loaded == 1) {
        double out[N39_MLP_OUT];
        n39_mlp_forward(nation, out);
        return n39_pick_from_logits(out + 5, NULL, 2, 0);
    }
    if (!s_weights.use_learned_policy) return 0;
    {
        double f[N39_NUM_FEATURES];
        double v = s_weights.pi_exp_b;
        int fi;
        n39_extract_features(nation, f);
        for (fi = 0; fi < N39_NUM_FEATURES; ++fi) v += s_weights.pi_exp_w[fi] * f[fi];
        return (v > 0.0) ? 1 : 0;
    }
}

int n39_policy_pick_combat(int nation) {
    /* Returns: 0=Balanced (smart defend+counterattack), 1=Fortify, 2=Sortie */
    int best = 0, c, fi;
    double best_v = -1e18;
    if (n39_active_macro_strat() == 4 || n39_active_macro_strat() == 5 || n39_active_macro_strat() == 7) return 2; /* Active Sortie + Hit-and-Run! */
    if (n39_active_macro_strat() == 6) return 1; /* Fortress Anvil (Fortify while ref_res>0, auto-Sortie when ref_res==0!) */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 8, NULL, 3, 0);
    }
    if (s_mlp.loaded == 1) {
        double out[N39_MLP_OUT];
        n39_mlp_forward(nation, out);
        return n39_pick_from_logits(out + 7, NULL, 3, 0);
    }
    if (!s_weights.use_learned_policy) return 0;
    {
        double f[N39_NUM_FEATURES];
        n39_extract_features(nation, f);
        for (c = 0; c < 3; ++c) {
            double v = s_weights.pi_cbt_b[c];
            for (fi = 0; fi < N39_NUM_FEATURES; ++fi) v += s_weights.pi_cbt_w[c][fi] * f[fi];
            if (v > best_v) { best_v = v; best = c; }
        }
    }
    return best;
}

int n39_policy_should_declare(int nation) {
    /* Returns -1 if MLP not loaded, 0=Wait, 1=Declare Independence */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 11, NULL, 2, 0);
    }
    if (s_mlp.loaded == 1) {
        double out[N39_MLP_OUT];
        n39_mlp_forward(nation, out);
        return n39_pick_from_logits(out + 10, NULL, 2, 0);
    }
    return -1;
}

int n39_policy_pick_colonist_focus(int nation) {
    /* Returns -1 if V2 MLP not loaded, else 0=Bells(TownHall), 1=Hammers(Carpenter), 2=Growth(Food) */
    if (n39_active_macro_strat() == 3) return 0; /* BellsBlitz: maximize Town Hall */
    if (n39_active_macro_strat() == 2) return 2; /* MultiColonyExpand: maximize Food/Growth */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 13, NULL, 3, 0);
    }
    return -1;
}

int n39_policy_pick_rush_buy(int nation) {
    /* Returns -1 if V2 MLP not loaded, else 0=HoldGold, 1=RushDefense, 2=RushEcon */
    if (n39_active_macro_strat() == 4) return 1; /* MilSurge: RushDefense */
    if (n39_active_macro_strat() == 2 || n39_active_macro_strat() == 3 ||
        n39_active_macro_strat() == 5 || n39_active_macro_strat() == 6) return 2; /* Expand/Bells/Grandmaster: RushEcon */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return n39_pick_from_logits(out + 16, NULL, 3, 1);
    }
    return -1;
}

int n39_active_macro_strat(void) {
    if (s_macro_strat != 0) return s_macro_strat;
    {
        const char *env = getenv("N39_SPEC_PLAN");
        if (env && env[0]) return atoi(env);
    }
    return 0;
}

double n39_knob(int idx, double lo, double hi, double def_val) {
    int ms = n39_active_macro_strat();
    /* Macro-Option Strategy Overrides (active during fork() rollouts, committed window, or N39_SPEC_PLAN) */
    if (ms == 1) { /* AztecNativeTrade + Native-Adjacent Outpost */
        if (idx == 0) return 150.0; /* trade_goods_min_gold */
        if (idx == 1) return 36.0;  /* village_wealth_weight */
        if (idx == 6) return 1.0;   /* scout_explore_enable */
        if (idx == 9) return 55.0;  /* expand_max_rebel */
    } else if (ms == 2) { /* MultiColonyExpand Boom */
        if (idx == 4) return 14.0;  /* recruit_pop_cap */
        if (idx == 9) return 70.0;  /* expand_max_rebel */
    } else if (ms == 3) { /* BellsBlitz */
        if (idx == 9) return 25.0;  /* expand_max_rebel */
    } else if (ms == 4) { /* MilSurge */
        if (idx == 2) return 220.0; /* dragoon_arm_min_gold */
        if (idx == 3) return 24.0;  /* dragoon_target_cnt */
        if (idx == 5) return 0.0;   /* docks_before_fortress -> Fort/Fortress first */
        if (idx == 7) return 600.0; /* muskets_import_gold */
    } else if (ms == 5 || ms == 6) { /* Grandmaster Multi-Colony Fortress + Bells */
        if (idx == 2) return 500.0; /* dragoon_arm_min_gold: preserve rush-buy reserve */
        if (idx == 3) return 14.0;  /* dragoon_target_cnt */
        if (idx == 4) return 16.0;  /* recruit_pop_cap */
        if (idx == 5) return 0.0;   /* Fort/Fortress/Press/Newspaper before Docks */
        if (idx == 7) return 900.0; /* muskets_import_gold */
        if (idx == 9) return 60.0;  /* expand_max_rebel */
    }
    if (!s_knobs_loaded || idx < 0 || idx >= N39_NUM_KNOBS) return def_val;
    {
        double z = s_knobs[idx];
        double sig;
        if (z > 12.0) sig = 1.0;
        else if (z < -12.0) sig = 0.0;
        else sig = 1.0 / (1.0 + exp(-z));
        return lo + (hi - lo) * sig;
    }
}

int n39_policy_gene(int nation, int gene_idx) {
    /* Evolvable Strategy Genes (MLP V2 out[19..21]):
     *   0 = Disposable Outposts + Pre-Independence Dismantle
     *   1 = Royal University Specialist Boom + Galleon/Merchantman
     *   2 = Active Pioneer Terraforming + Coastal Trade Goods
     * Defaults to 1 (enabled) when V2 MLP is not loaded or output >= 0.0. */
    if (gene_idx < 0 || gene_idx > 2) return 1;
    if (n39_active_macro_strat() == 1 && gene_idx == 2) return 1; /* AztecNativeTrade forces Trade Goods ON */
    if (s_mlp.loaded == 2) {
        double out[N39_MLP2_OUT];
        n39_mlp2_forward(nation, out);
        return (out[19 + gene_idx] >= 0.0) ? 1 : 0;
    }
    return 1;
}

void native39_telemetry_finish(void) {
    if (!s_telemetry_fp || s_mcts_in_child) return;
    {
        int nation = n39_human_nation();
        uint16_t year = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
        uint16_t turn = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);
        int won = (n39_rd16(g_dos_ds + DS_INDEP_PENDING) != 0u) ||
                  ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x08u) != 0u);
        double f[N39_MLP2_IN];
        int i;
        n39_extract_features48(nation, f);
        fprintf(s_telemetry_fp, "T %u %u %d", (unsigned)turn, (unsigned)year, won ? 1 : 0);
        for (i = 0; i < N39_MLP2_IN; ++i) {
            fprintf(s_telemetry_fp, " %.5f", f[i]);
        }
        fprintf(s_telemetry_fp, "\n");
        fflush(s_telemetry_fp);
        fclose(s_telemetry_fp);
        s_telemetry_fp = NULL;
    }
}

/* ── Public Configuration & Query API ───────────────────────────────────── */
void native39_mcts_configure(int enabled, int horizon_turns, int rollouts) {
    s_mcts_enabled = enabled ? 1 : 0;
    if (horizon_turns < 5) horizon_turns = 5;
    if (horizon_turns > 80) horizon_turns = 80;
    if (rollouts < 1) rollouts = 1;
    if (rollouts > 12) rollouts = 12;
    s_mcts_horizon = horizon_turns;
    s_mcts_rollouts = rollouts;
    memset(&s_unit_macro, 0, sizeof(s_unit_macro));
    if (s_mcts_enabled) {
        fprintf(stderr, "[mcts] Enabled fair multi-core fork() lookahead (horizon=%d turns, rollouts=%d/candidate)\n",
                s_mcts_horizon, s_mcts_rollouts);
    }
}

void native39_mcts_configure_macro(int enabled, int interval_turns, int horizon_turns, int rollouts) {
    s_macro_lookahead = enabled ? 1 : 0;
    if (interval_turns < 5) interval_turns = 5;
    if (interval_turns > 60) interval_turns = 60;
    if (horizon_turns < 8) horizon_turns = 8;
    if (horizon_turns > 60) horizon_turns = 60;
    if (rollouts < 1) rollouts = 1;
    if (rollouts > 8) rollouts = 8;
    s_macro_interval = interval_turns;
    s_macro_horizon = horizon_turns;
    s_macro_rollouts = rollouts;
    s_macro_strat = 0;
    s_macro_next_turn = 25;
    if (s_macro_lookahead) {
        fprintf(stderr, "[mcts] Enabled Macro-Option fork() lookahead (interval=%d, horizon=%d, rollouts=%d/strat)\n",
                s_macro_interval, s_macro_horizon, s_macro_rollouts);
    }
}

int native39_mcts_is_enabled(void) {
    return (s_mcts_enabled || s_macro_lookahead) ? 1 : 0;
}

int native39_mcts_is_rollout_child(void) {
    return s_mcts_in_child;
}

uint32_t native39_mcts_playout_rand(void) {
    uint32_t x = s_playout_rng;
    if (x == 0u) x = 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    s_playout_rng = x;
    return x;
}

int native39_mcts_indep_wait_until(void) {
    return s_wait_indep_until;
}

int native39_mcts_europe_buy_override(void) {
    return s_eu_buy_override;
}

void native39_mcts_clear_europe_buy_override(void) {
    s_eu_buy_override = -1;
}

int native39_mcts_combat_posture(void) {
    return s_combat_posture;
}

/* ── Intrinsic Game-Objective Leaf Evaluator ──────────────────────────────
 * Pure Colonization victory & empire metrics — ZERO hand-coded village rules!
 */
static MctsRolloutResult mcts_evaluate_leaf(int nation) {
    MctsRolloutResult r;
    uint16_t year = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Au);
    uint16_t turn = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x1Eu);
    uint16_t unit_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
    uint16_t col_count = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
    uint16_t rebel_pct = n39_rd16(g_dos_ds + DS_REBEL_PCT);
    int16_t king_nation = n39_rd16s(g_dos_ds + DS_KING_NATION);
    uint16_t endgame_active = n39_rd16(g_dos_ds + DS_ENDGAME_ACTIVE);
    int indep_win = (n39_rd16(g_dos_ds + DS_INDEP_PENDING) != 0u) ||
                    ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x08u) != 0u);
    int indep_war = ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x01u) != 0u);
    const uint8_t *nat_rec = g_dos_ds + DS_NATIONS_BASE + (uint32_t)nation * NATION_STRIDE;
    int32_t gold = n39_rd32s(nat_rec + 0x2Au);
    int fathers = (int)nat_rec[0x14u];
    uint8_t eu_xy = (uint8_t)(nation - 20);

    int total_pop = 0;
    int my_cols = 0;
    int fort_cnt = 0;
    int stockade_cnt = 0;
    int my_mil = 0;
    int my_art = 0;
    int enemies_near_cols = 0;
    int ref_map_units = 0;
    int ref_reserves = 0;
    int col_xs[50], col_ys[50];
    int i, ci;
    double score = 0.0;

    memset(&r, 0, sizeof(r));
    r.end_turn = turn;
    r.end_year = year;

    if (col_count > 50u) col_count = 50u;
    for (ci = 0; ci < (int)col_count; ++ci) {
        const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)ci * COLONY_STRIDE;
        int pop = (int8_t)c[0x1F];
        if (pop > 0 && (int)c[0x1A] == nation) {
            col_xs[my_cols] = (int)c[0x00];
            col_ys[my_cols] = (int)c[0x01];
            my_cols++;
            total_pop += pop;
            if ((c[0x84u] & 0x06u) != 0u) fort_cnt++;
            else if ((c[0x84u] & 0x01u) != 0u) stockade_cnt++;
        }
    }

    if (unit_count > 300u) unit_count = 300u;
    for (i = 0; i < (int)unit_count; ++i) {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
        int uo = (int)(u[3] & 0x0Fu);
        if (uo == nation) {
            if (n39_is_military_type(u[2]) && (u[0] != eu_xy || u[1] != eu_xy)) {
                my_mil++;
                if (u[2] == 11u) my_art++;
            }
        } else if (n39_is_hostile_unit(u, nation, indep_war, king_nation)) {
            int ux = (int)u[0], uy = (int)u[1];
            for (ci = 0; ci < my_cols; ++ci) {
                int dx = abs(ux - col_xs[ci]);
                int dy = abs(uy - col_ys[ci]);
                if ((dx > dy ? dx : dy) <= 4) {
                    enemies_near_cols++;
                    break;
                }
            }
            if (indep_war && king_nation >= 0 && uo == (int)king_nation && !n39_is_ship_type(u[2])) {
                ref_map_units++;
            }
        }
    }

    ref_reserves = (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 0u) +
                   (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 2u) +
                   (int)n39_rd16s(g_dos_ds + DS_REF_COUNTS + 6u);
    if (ref_reserves < 0) ref_reserves = 0;

    if (indep_win) {
        score += 100000.0 - 100.0 * (double)turn;
        r.terminal = 1;
    } else if (endgame_active == 0u) {
        score -= 50000.0;
        r.terminal = -1;
    }

    score += 220.0 * (double)total_pop;
    score += 380.0 * (double)my_cols;
    score += 240.0 * (double)my_mil + 160.0 * (double)my_art;
    score += 320.0 * (double)fathers;
    /* Scale rebel_pct by population (capped at 8) so staying at Pop=1 to game 100% rebel_pct
     * cannot hack the short-horizon rollout evaluator! */
    {
        int eff_pop = (total_pop > 8) ? 8 : total_pop;
        score += 1.8 * (double)rebel_pct * (double)eff_pop;
    }
    score += 0.30 * (double)gold;
    score += 320.0 * (double)fort_cnt + 140.0 * (double)stockade_cnt;
    score -= 220.0 * (double)enemies_near_cols;
    if (turn >= 35u && my_cols > 0 && my_mil == 0) {
        score -= 500.0; /* Never leave colonies completely undefended! */
    }

    /* During War of Independence, reward killing REF reserves & map units.
     * In peacetime, do NOT penalize ref_reserves (otherwise the evaluator actively
     * punishes Liberty Bells & Founding Fathers because bells grow the King's REF!). */
    if (indep_war) {
        score += 8800.0 - 400.0 * (double)ref_reserves - 450.0 * (double)ref_map_units;
    }
    if (s_weights.turn_penalty > 0.0) {
        score -= s_weights.turn_penalty * (double)turn;
    }

    /* When MLP neural network or linear V_theta is loaded (and NOT pure --macro-lookahead
     * where ES-mutated value heads may be uncalibrated), blend non-terminal value head. */
    if (s_mlp.loaded == 2 && r.terminal == 0 && !(s_macro_lookahead && !s_mcts_enabled)) {
        double out[N39_MLP2_OUT];
        double blend = s_mlp.value_blend;
        double p_win, v_spd, nn_score;
        if (blend < 0.0) blend = 0.0;
        if (blend > 1.0) blend = 1.0;
        n39_mlp2_forward(nation, out);
        p_win = 1.0 / (1.0 + exp(-out[0]));
        v_spd = out[1]; /* expected (1000 - win_turn) / 100, typically 2..8 */
        nn_score = (p_win * (v_spd * 100.0) + (1.0 - p_win) * (-250.0)) * 10.0;
        score = (1.0 - blend) * score + blend * nn_score;
    } else if (s_mlp.loaded == 1 && r.terminal == 0) {
        double out[N39_MLP_OUT];
        double blend = s_mlp.value_blend;
        if (blend < 0.0) blend = 0.0;
        if (blend > 1.0) blend = 1.0;
        n39_mlp_forward(nation, out);
        score = (1.0 - blend) * score + blend * (out[0] * 10.0);
    } else if (s_weights.use_learned_value && r.terminal == 0) {
        double f[N39_NUM_FEATURES];
        double v_pred = s_weights.v_bias;
        double blend = s_weights.value_blend;
        int fi;
        if (blend < 0.0) blend = 0.0;
        if (blend > 1.0) blend = 1.0;
        n39_extract_features(nation, f);
        for (fi = 0; fi < N39_NUM_FEATURES; ++fi) {
            v_pred += s_weights.v_w[fi] * f[fi];
        }
        /* Scale V_theta (target in ~[-250..+850]) into leaf score units (*10.0) */
        score = (1.0 - blend) * score + blend * (v_pred * 10.0);
    }

    r.score = score;
    r.colonies = my_cols;
    r.total_pop = total_pop;
    return r;
}

static void mcts_child_finish_and_exit(int forced_terminal) {
    if (s_mcts_child_pipe_fd >= 0) {
        MctsRolloutResult res = mcts_evaluate_leaf(s_mcts_child_nation);
        if (forced_terminal != 0 && res.terminal == 0) {
            res.terminal = forced_terminal;
        }
        ssize_t nw = write(s_mcts_child_pipe_fd, &res, sizeof(res));
        (void)nw;
        close(s_mcts_child_pipe_fd);
        s_mcts_child_pipe_fd = -1;
    }
    _exit(0);
}

static void mcts_child_exit_hook(int exit_code) {
    (void)exit_code;
    mcts_child_finish_and_exit(0);
}

static void mcts_child_alarm_handler(int sig) {
    (void)sig;
    mcts_child_finish_and_exit(0);
}

/* ── Compass Direction Helper for Clean Candidate Labels ────────────────── */
static const char *compass_dir(int dx, int dy) {
    if (dx == 0 && dy == 0) return "here";
    if (dy < 0 && abs(dy) >= abs(dx) * 2) return "N";
    if (dy > 0 && abs(dy) >= abs(dx) * 2) return "S";
    if (dx < 0 && abs(dx) >= abs(dy) * 2) return "W";
    if (dx > 0 && abs(dx) >= abs(dy) * 2) return "E";
    if (dx < 0 && dy < 0) return "NW";
    if (dx > 0 && dy < 0) return "NE";
    if (dx < 0 && dy > 0) return "SW";
    return "SE";
}

/* ── Candidate Generation via Read-Only Land BFS (ZERO Village Rules!) ──── */
typedef struct {
    int x, y, dist, site_score;
} ReachableSite;

/* True Atlantic/open-ocean harbor check via read-only ocean BFS (excludes inland lakes!) */
static int tile_has_open_sea(const uint8_t *terr, int w, int h, int x, int y) {
    static const int dirs[8][2] = {
        {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}
    };
    int16_t qx[1024], qy[1024];
    uint8_t vis[128 * 128];
    int head = 0, tail = 0, dx, dy, i;
    if (!terr || w <= 0 || h <= 0 || w * h > (int)sizeof(vis)) return 0;
    memset(vis, 0, (size_t)(w * h));
    for (dy = -1; dy <= 1; ++dy) {
        for (dx = -1; dx <= 1; ++dx) {
            int nx = x + dx, ny = y + dy;
            if (!dx && !dy) continue;
            if (n39_tile_is_ocean(terr, w, h, nx, ny)) {
                if (n39_is_high_seas_tile(terr[ny * w + nx])) return 1;
                if (!vis[ny * w + nx] && tail < 1024) {
                    vis[ny * w + nx] = 1;
                    qx[tail] = (int16_t)nx;
                    qy[tail] = (int16_t)ny;
                    tail++;
                }
            }
        }
    }
    while (head < tail) {
        int cx = qx[head], cy = qy[head];
        head++;
        for (i = 0; i < 8; ++i) {
            int nx = cx + dirs[i][0], ny = cy + dirs[i][1];
            if (!n39_tile_is_ocean(terr, w, h, nx, ny)) continue;
            if (n39_is_high_seas_tile(terr[ny * w + nx])) return 1;
            if (!vis[ny * w + nx] && tail < 1024) {
                vis[ny * w + nx] = 1;
                qx[tail] = (int16_t)nx;
                qy[tail] = (int16_t)ny;
                tail++;
            }
        }
    }
    return 0;
}

static int collect_reachable_sites(const uint8_t *terr, int w, int h,
                                   int sx, int sy, int min_dist, int max_dist,
                                   int min_col_dist, int require_coast, int nation,
                                   ReachableSite *out, int max_out) {
    static const int dirs[8][2] = {
        {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}
    };
    int16_t qx[512], qy[512], qd[512];
    uint8_t vis[128 * 128];
    int head = 0, tail = 0, n = 0, i;
    if (!terr || w <= 0 || h <= 0 || w * h > (int)sizeof(vis)) return 0;
    memset(vis, 0, (size_t)(w * h));
    vis[sy * w + sx] = 1;
    qx[tail] = (int16_t)sx;
    qy[tail] = (int16_t)sy;
    qd[tail] = 0;
    tail++;

    while (head < tail) {
        int cx = qx[head], cy = qy[head], cd = qd[head];
        head++;
        if (cd >= min_dist && cd <= max_dist) {
            int sc = n39_score_colony_site(terr, w, h, cx, cy, nation);
            if (sc >= 10 &&
                (!require_coast || tile_has_open_sea(terr, w, h, cx, cy)) &&
                n39_nearest_colony_dist(cx, cy, -1, NULL, NULL) >= min_col_dist) {
                if (n < max_out) {
                    out[n].x = cx;
                    out[n].y = cy;
                    out[n].dist = cd;
                    out[n].site_score = sc;
                    n++;
                }
            }
        }
        if (cd >= max_dist) continue;
        for (i = 0; i < 8 && tail < 512; ++i) {
            int nx = cx + dirs[i][0], ny = cy + dirs[i][1];
            if (!n39_tile_is_land(terr, w, h, nx, ny)) continue;
            if ((terr[ny * w + nx] & 0x1Fu) == 0x18u) continue;
            if (vis[ny * w + nx]) continue;
            if (n39_foreign_unit_or_tribe_at(nx, ny, nation)) continue;
            vis[ny * w + nx] = 1;
            qx[tail] = (int16_t)nx;
            qy[tail] = (int16_t)ny;
            qd[tail] = (int16_t)(cd + 1);
            tail++;
        }
    }
    return n;
}

/* Pick up to max_pick spatially distinct sites (at least sep tiles apart) */
static int pick_diverse_sites(const ReachableSite *sites, int n_sites,
                              int ux, int uy, int sep,
                              ReachableSite *picked, int max_pick) {
    int chosen = 0, iter;
    for (iter = 0; iter < max_pick; ++iter) {
        int best_i = -1, best_val = -99999, i, j;
        for (i = 0; i < n_sites; ++i) {
            int too_close = 0;
            for (j = 0; j < chosen; ++j) {
                int dx = abs(sites[i].x - picked[j].x);
                int dy = abs(sites[i].y - picked[j].y);
                if ((dx > dy ? dx : dy) < sep) { too_close = 1; break; }
            }
            if (too_close) continue;
            /* Prefer high terrain quality and reasonable travel distance */
            {
                int val = sites[i].site_score - sites[i].dist * 2;
                if (iter > 0) {
                    /* Reward angular / spatial diversity from previous picks */
                    int min_d = 999;
                    for (j = 0; j < chosen; ++j) {
                        int d = abs(sites[i].x - picked[j].x) + abs(sites[i].y - picked[j].y);
                        if (d < min_d) min_d = d;
                    }
                    val += (min_d > 8 ? 8 : min_d) * 3;
                } else {
                    (void)ux; (void)uy;
                }
                if (val > best_val) {
                    best_val = val;
                    best_i = i;
                }
            }
        }
        if (best_i < 0) break;
        picked[chosen++] = sites[best_i];
    }
    return chosen;
}

/* ── Multi-Core Parallel POSIX fork() Rollout Orchestrator ──────────────── */
typedef struct {
    pid_t pid;
    int   read_fd;
    int   cand_idx;
    int   rollout_k;
} ActiveChild;

static int mcts_run_parallel_branch(
    const char *branch_name,
    uint16_t year, uint16_t turn, int nation,
    const Native39Macro *cands, int n_cands,
    int horizon_override,
    int *out_is_child)
{
    int dec_id = ++s_mcts_decision_id;
    int eff_horizon = (horizon_override > 0) ? horizon_override : s_mcts_horizon;
    if (horizon_override <= 0) {
        if (strcmp(branch_name, "COMBAT_POSTURE") == 0) {
            eff_horizon = (s_mcts_horizon / 2 > 12) ? (s_mcts_horizon / 2) : 12;
        } else if (strcmp(branch_name, "EUROPE_BUY") == 0 || strcmp(branch_name, "EXPAND_VS_JOIN") == 0) {
            eff_horizon = (s_mcts_horizon * 2 > 45) ? (s_mcts_horizon * 2) : 45;
        } else if (strcmp(branch_name, "DECLARE_INDEP") == 0) {
            eff_horizon = (s_mcts_horizon * 3 > 70) ? (s_mcts_horizon * 3) : 70;
        }
    }
    int is_macro_branch = (strcmp(branch_name, "MACRO_STRATEGY") == 0);
    int eff_rollouts = is_macro_branch ? s_macro_rollouts : s_mcts_rollouts;
    int total_jobs = n_cands * eff_rollouts;
    long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
    int max_procs = (int)(ncpu > 0 ? ncpu : 4);
    ActiveChild active[MCTS_MAX_PROCS];
    int active_cnt = 0;
    int next_job = 0;
    double score_sum[MCTS_MAX_CANDS];
    int score_cnt[MCTS_MAX_CANDS];
    int wins_cnt[MCTS_MAX_CANDS];
    int i, best_c = 0;

    if (max_procs < 2) max_procs = 2;
    if (max_procs > MCTS_MAX_PROCS) max_procs = MCTS_MAX_PROCS;
    if (out_is_child) *out_is_child = 0;

    for (i = 0; i < MCTS_MAX_CANDS; ++i) {
        score_sum[i] = 0.0;
        score_cnt[i] = 0;
        wins_cnt[i] = 0;
    }

    /* CRITICAL: flush all stdio (including --record-keys file) before fork()! */
    fflush(NULL);

    while (next_job < total_jobs || active_cnt > 0) {
        while (active_cnt < max_procs && next_job < total_jobs) {
            int cidx = next_job / eff_rollouts;
            int rk = next_job % eff_rollouts;
            int pfd[2];
            pid_t pid;
            next_job++;

            if (pipe(pfd) != 0) {
                continue;
            }
            pid = fork();
            if (pid < 0) {
                close(pfd[0]);
                close(pfd[1]);
                continue;
            }
            if (pid == 0) {
                /* ── CHILD PROCESS ── */
                /* Common Random Numbers (CRN) across MACRO_STRATEGY candidates for low-variance Q comparison! */
                uint32_t rollout_seed = is_macro_branch
                    ? ((((uint32_t)dec_id * 131u) + ((uint32_t)rk * 997u)) ^ 0x5A3Cu)
                    : ((((uint32_t)dec_id * 131u) + ((uint32_t)cidx * 17u) + ((uint32_t)rk * 997u)) ^ 0x5A3Cu);
                int j;
                close(pfd[0]);
                for (j = 0; j < active_cnt; ++j) {
                    if (active[j].read_fd >= 0) close(active[j].read_fd);
                }

                /* Isolate child from parent recording, DOS file offsets, and disk writes */
                dos_hal_disable_recording_in_child();
                if (s_telemetry_fp) {
                    int tfd = fileno(s_telemetry_fp);
                    if (tfd >= 0) close(tfd);
                    s_telemetry_fp = NULL;
                }
                dos_hal_set_child_exit_hook(mcts_child_exit_hook);
                signal(SIGALRM, mcts_child_alarm_handler);
                alarm(15);

                /* Strictly FAIR independent RNG re-seed (ZERO RNG exploitation!) */
                dos_hal_reseed_rollout(rollout_seed);

                s_mcts_in_child = 1;
                s_mcts_child_pipe_fd = pfd[1];
                s_mcts_child_nation = nation;
                s_mcts_target_turn = (int)turn + eff_horizon;
                s_mcts_child_steps = 0;
                s_mcts_child_max_steps = eff_horizon * 35 + 450;
                s_playout_rng = rollout_seed ^ 0x9E3779B9u;
                if (s_playout_rng == 0u) s_playout_rng = 0xCAFEBABEu;

                if (out_is_child) *out_is_child = 1;
                return cidx;
            }
            /* ── PARENT PROCESS ── */
            close(pfd[1]);
            active[active_cnt].pid = pid;
            active[active_cnt].read_fd = pfd[0];
            active[active_cnt].cand_idx = cidx;
            active[active_cnt].rollout_k = rk;
            active_cnt++;
        }

        if (active_cnt > 0) {
            int status = 0;
            pid_t done = waitpid(-1, &status, 0);
            if (done < 0) {
                if (errno == EINTR) continue;
                break;
            }
            for (i = 0; i < active_cnt; ++i) {
                if (active[i].pid == done) {
                    MctsRolloutResult res;
                    ssize_t nr = read(active[i].read_fd, &res, sizeof(res));
                    int ci = active[i].cand_idx;
                    close(active[i].read_fd);
                    if (nr == (ssize_t)sizeof(res)) {
                        score_sum[ci] += res.score;
                        score_cnt[ci]++;
                        if (res.terminal > 0) wins_cnt[ci]++;
                    } else {
                        /* Crashed or aborted rollout gets a conservative penalty */
                        score_sum[ci] += -50000.0;
                        score_cnt[ci]++;
                    }
                    active[i] = active[active_cnt - 1];
                    active_cnt--;
                    break;
                }
            }
        }
    }

    /* Pick candidate with highest average rollout score */
    {
        double best_avg = -1e18;
        int prefer_sortie_tie = (strcmp(branch_name, "COMBAT_POSTURE") == 0 &&
                                 (g_dos_ds[DS_GAME_OPTS_LOW] & 1u) != 0u);
        for (i = 0; i < n_cands; ++i) {
            double avg = (score_cnt[i] > 0) ? (score_sum[i] / (double)score_cnt[i]) : -1e18;
            /* Small hysteresis prior (+80) on cand0(default) in MACRO_STRATEGY so we only
             * switch away from the trained baseline when a macro option clearly beats it! */
            double adj = (is_macro_branch && i == 0) ? (avg + 80.0) : avg;
            if (adj > best_avg + 1e-6 || (prefer_sortie_tie && i == 1 && adj >= best_avg - 1e-6)) {
                best_avg = adj;
                best_c = i;
            }
        }
    }

    /* Emit crisp observability log on stderr */
    fprintf(stderr, "[mcts#%d Yr %u] BRANCH=%s (H=%d R=%d):",
            dec_id, (unsigned)year, branch_name, eff_horizon, eff_rollouts);
    for (i = 0; i < n_cands; ++i) {
        double avg = (score_cnt[i] > 0) ? (score_sum[i] / (double)score_cnt[i]) : 0.0;
        fprintf(stderr, "%s cand%d(%s)=%.0f%s",
                (i == 0 ? "" : " vs"), i, cands[i].label, avg,
                (wins_cnt[i] > 0 ? "*" : ""));
    }
    fprintf(stderr, " -> PICK cand%d(%s)\n", best_c, cands[best_c].label);
    fflush(stderr);

    /* Log teacher rollout decision (both hard D and full soft-Q distribution Q!) */
    if (s_telemetry_fp && !s_mcts_in_child) {
        int cand_act[MCTS_MAX_CANDS];
        int valid_branch = 0;
        for (i = 0; i < n_cands; ++i) {
            int aid = -1;
            if (strcmp(branch_name, "EUROPE_BUY") == 0) {
                if (cands[i].kind == MACRO_EUROPE_BUY_ART) aid = 0;
                else if (cands[i].kind == MACRO_EUROPE_RECRUIT) aid = 1;
                else if (cands[i].kind == MACRO_EUROPE_BUY_SHIP) aid = 2;
                else if (cands[i].kind == MACRO_EUROPE_SAVE) aid = 3;
            } else if (strcmp(branch_name, "EXPAND_VS_JOIN") == 0) {
                aid = (cands[i].kind == MACRO_EXPAND_COLONY) ? 1 : 0;
            } else if (strcmp(branch_name, "COMBAT_POSTURE") == 0) {
                /* Match n39_policy_pick_combat() indices: 0=Balanced/Reinforce, 1=Fortify, 2=Sortie */
                if (cands[i].kind == MACRO_COMBAT_FORTIFY) aid = 1;
                else if (cands[i].kind == MACRO_COMBAT_SORTIE) aid = 2;
                else if (cands[i].kind == MACRO_COMBAT_REINFORCE) aid = 0;
            } else if (strcmp(branch_name, "DECLARE_INDEP") == 0) {
                aid = (cands[i].kind == MACRO_DECLARE_INDEP) ? 1 : 0;
            } else if (is_macro_branch) {
                aid = cands[i].param;
            }
            cand_act[i] = aid;
            if (aid >= 0) valid_branch = 1;
        }
        if (is_macro_branch && n_cands == 5) {
            /* Log rich 58-feature macro-strategy record for L1/Ridge/Permutation feature discovery!
             * Format: M <turn> <year> <best_c> <q0> <q1> <q2> <q3> <q4> | <48 base feats> <10 map/native feats> */
            double f48[N39_MLP2_IN];
            double mctx[10];
            int w_m = 0, h_m = 0, px_m = 0, py_m = 0, fi;
            const uint8_t *terr_m = n39_get_terrain_ptr(&w_m, &h_m);
            int pcol_m = n39_find_primary_colony(nation, &px_m, &py_m);
            uint16_t tcnt_m = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Au);
            uint16_t ccnt_m = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Eu);
            uint16_t ucnt_m = n39_rd16(g_dos_ds + DS_HEAD_BASE + 0x2Cu);
            int aztec_inca = 0, coastal_v = 0, near_rich = 40, near_any = 30;
            int peace_tribes = 0, tot_tribes = 0, unexp_cnt = 0, scan_cnt = 0;
            int ships_nw = 0, max_pop = 0;
            double fort_lvl = 0.0;
            uint8_t eu_xy_m = (uint8_t)(nation - 20);
            uint16_t ld_off = n39_rd16(g_dos_ds + 0x0168u);
            uint16_t ld_seg = n39_rd16(g_dos_ds + 0x016Au);
            const uint8_t *layer_d = NULL;
            if (ld_seg != 0u && ((uint32_t)ld_seg << 4) + (uint32_t)ld_off + (uint32_t)(w_m * h_m) <= 0x100000u) {
                layer_d = g_dos_ram + ((uint32_t)ld_seg << 4) + (uint32_t)ld_off;
            }
            if (tcnt_m > 71u) tcnt_m = 71u;
            for (i = 0; i < (int)tcnt_m; ++i) {
                const uint8_t *tr = g_dos_ds + DS_TRIBES_BASE + (uint32_t)i * TRIBE_STRIDE;
                int tx = (int)tr[0], ty = (int)tr[1], tnat = (int)tr[2];
                int d, dx, dy, is_coast = 0, is_rich = 0;
                if (tx == 0 && ty == 0) continue;
                if (tnat < 4 || tnat > 11) continue;
                if (tnat == 4 || tnat == 5) { aztec_inca++; is_rich = 1; }
                if ((tr[3] & 0x04u) != 0u) is_rich = 1;
                if (terr_m && w_m > 0 && h_m > 0) {
                    for (dy = -1; dy <= 1 && !is_coast; ++dy) {
                        for (dx = -1; dx <= 1 && !is_coast; ++dx) {
                            if ((dx || dy) && n39_tile_is_ocean(terr_m, w_m, h_m, tx + dx, ty + dy)) is_coast = 1;
                        }
                    }
                }
                if (is_coast) coastal_v++;
                if (pcol_m >= 0) {
                    d = abs(tx - px_m) + abs(ty - py_m);
                    if (d < near_any) near_any = d;
                    if (is_rich && d < near_rich) near_rich = d;
                }
            }
            for (i = 0; i < 8; ++i) {
                const uint8_t *nn = g_dos_ds + DS_NATIVE_NAT_BASE + (uint32_t)i * NATIVE_NAT_STRIDE;
                tot_tribes++;
                if ((nn[0x0Eu + (uint32_t)nation] & 0x20u) == 0u) peace_tribes++;
            }
            if (layer_d && pcol_m >= 0 && w_m > 0 && h_m > 0) {
                uint8_t exp_bit = (uint8_t)(1u << (4 + nation));
                int dy, dx;
                for (dy = -12; dy <= 12; ++dy) {
                    for (dx = -12; dx <= 12; ++dx) {
                        int nx = px_m + dx, ny = py_m + dy;
                        if (nx >= 0 && nx < w_m && ny >= 0 && ny < h_m) {
                            scan_cnt++;
                            if ((layer_d[ny * w_m + nx] & exp_bit) == 0u) unexp_cnt++;
                        }
                    }
                }
            }
            if (ucnt_m > 300u) ucnt_m = 300u;
            for (i = 0; i < (int)ucnt_m; ++i) {
                const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if ((int)(su[3] & 0x0Fu) == nation && n39_is_ship_type(su[2]) &&
                    (su[0] != eu_xy_m || su[1] != eu_xy_m)) ships_nw++;
            }
            if (ccnt_m > 50u) ccnt_m = 50u;
            for (i = 0; i < (int)ccnt_m; ++i) {
                const uint8_t *cc = g_dos_ds + DS_COLONIES_BASE + (uint32_t)i * COLONY_STRIDE;
                int pop = (int8_t)cc[0x1F];
                if (pop > 0 && (int)cc[0x1A] == nation) {
                    if (pop > max_pop) max_pop = pop;
                    if ((cc[0x84u] & 0x04u) != 0u) fort_lvl = 1.0;
                    else if ((cc[0x84u] & 0x02u) != 0u && fort_lvl < 0.5) fort_lvl = 0.5;
                }
            }
            mctx[0] = (double)aztec_inca / 10.0;
            mctx[1] = (double)coastal_v / 10.0;
            mctx[2] = (double)near_rich / 40.0;
            mctx[3] = (double)near_any / 30.0;
            mctx[4] = (tot_tribes > 0) ? ((double)peace_tribes / (double)tot_tribes) : 1.0;
            mctx[5] = (scan_cnt > 0) ? ((double)unexp_cnt / (double)scan_cnt) : 0.0;
            mctx[6] = (double)ships_nw / 4.0;
            mctx[7] = (double)max_pop / 15.0;
            mctx[8] = fort_lvl;
            mctx[9] = (double)g_dos_ds[0x53A6u] / 4.0;

            n39_extract_features48(nation, f48);
            fprintf(s_telemetry_fp, "M %u %u %d", (unsigned)turn, (unsigned)year, best_c);
            for (i = 0; i < 5; ++i) {
                double avg = (score_cnt[i] > 0) ? (score_sum[i] / (double)score_cnt[i]) : 0.0;
                fprintf(s_telemetry_fp, " %.2f", avg);
            }
            fprintf(s_telemetry_fp, " |");
            for (fi = 0; fi < N39_MLP2_IN; ++fi) fprintf(s_telemetry_fp, " %.5f", f48[fi]);
            for (fi = 0; fi < 10; ++fi) fprintf(s_telemetry_fp, " %.5f", mctx[fi]);
            fprintf(s_telemetry_fp, "\n");
            fflush(s_telemetry_fp);
        }
        if (valid_branch && cand_act[best_c] >= 0) {
            double best_avg = (score_cnt[best_c] > 0) ? (score_sum[best_c] / (double)score_cnt[best_c]) : 0.0;
            double second_avg = -1e18;
            double f[N39_MLP2_IN];
            int fi, n_valid = 0;
            for (i = 0; i < n_cands; ++i) {
                if (cand_act[i] >= 0 && score_cnt[i] > 0) n_valid++;
                if (i == best_c) continue;
                {
                    double avg = (score_cnt[i] > 0) ? (score_sum[i] / (double)score_cnt[i]) : -1e18;
                    if (avg > second_avg) second_avg = avg;
                }
            }
            {
                double margin = (second_avg > -1e17) ? (best_avg - second_avg) : 0.0;
                n39_extract_features48(nation, f);
                /* Hard D line (backwards-compatible) */
                fprintf(s_telemetry_fp, "D %s %d %.2f", branch_name, cand_act[best_c], margin);
                for (fi = 0; fi < N39_MLP2_IN; ++fi) {
                    fprintf(s_telemetry_fp, " %.5f", f[fi]);
                }
                fprintf(s_telemetry_fp, "\n");
                /* Full soft-Q distribution Q line for KL-divergence AlphaZero distillation! */
                if (n_valid >= 2) {
                    fprintf(s_telemetry_fp, "Q %s %d", branch_name, n_valid);
                    for (i = 0; i < n_cands; ++i) {
                        if (cand_act[i] >= 0 && score_cnt[i] > 0) {
                            double avg = score_sum[i] / (double)score_cnt[i];
                            fprintf(s_telemetry_fp, " %d:%.2f", cand_act[i], avg);
                        }
                    }
                    fprintf(s_telemetry_fp, " |");
                    for (fi = 0; fi < N39_MLP2_IN; ++fi) {
                        fprintf(s_telemetry_fp, " %.5f", f[fi]);
                    }
                    fprintf(s_telemetry_fp, "\n");
                }
                fflush(s_telemetry_fp);
            }
        }
    }
    return best_c;
}

/* ── Activate & Execute a Selected Macro-Action ─────────────────────────── */
static int mcts_activate_and_emit(
    const Native39Macro *m,
    Native39Screen scr, int nation, uint16_t turn, int16_t active_u,
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    int w = 0, h = 0;
    const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
    (void)scr;

    switch (m->kind) {
        case MACRO_FOUND_AT:
        case MACRO_EXPAND_COLONY: {
            const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
            int ux = (int)u[0], uy = (int)u[1];
            s_unit_macro = *m;
            s_unit_macro.last_x = ux;
            s_unit_macro.last_y = uy;
            if (ux == m->tx && uy == m->ty) {
                s_unit_macro.kind = MACRO_NONE;
                if (n39_colony_at(ux, uy, -1) < 0) {
                    native39_mcts_set_pending_flags(1, -1, -1, -1, -1);
                    *out_key = (uint16_t)'b';
                    return 1;
                }
                return 0;
            }
            if (terr) {
                int sdx = 0, sdy = 0;
                if (n39_bfs_next_land_step(terr, w, h, ux, uy, m->tx, m->ty, nation, 0, &sdx, &sdy)) {
                    s_unit_macro.last_x = ux + sdx;
                    s_unit_macro.last_y = uy + sdy;
                    *out_key = n39_dir_to_key(sdx, sdy);
                    return 1;
                }
            }
            s_unit_macro.kind = MACRO_NONE;
            return 0;
        }
        case MACRO_SHIP_LANDFALL_AT: {
            const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
            int ux = (int)u[0], uy = (int)u[1];
            s_unit_macro = *m;
            if (terr) {
                int dx = m->tx - ux, dy = m->ty - uy;
                if (abs(dx) <= 1 && abs(dy) <= 1 && (dx || dy) &&
                    n39_tile_is_land(terr, w, h, m->tx, m->ty) &&
                    !n39_foreign_unit_or_tribe_at(m->tx, m->ty, nation)) {
                    s_unit_macro.kind = MACRO_NONE;
                    native39_mcts_set_pending_flags(-1, 1, -1, -1, -1);
                    *out_key = n39_dir_to_key(dx, dy);
                    return 1;
                }
                *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, m->tx, m->ty, 0, nation);
                return 1;
            }
            s_unit_macro.kind = MACRO_NONE;
            return 0;
        }
        case MACRO_JOIN_COLONY:
            s_unit_macro.kind = MACRO_NONE;
            *out_key = (uint16_t)'b';
            return 1;
        case MACRO_COMBAT_FORTIFY:
            s_combat_posture = 1;
            s_combat_posture_until = (int)turn + 6;
            return 0; /* let autoplay immediately execute posture 1 */
        case MACRO_COMBAT_SORTIE:
            s_combat_posture = 2;
            s_combat_posture_until = (int)turn + 6;
            return 0; /* let autoplay immediately execute posture 2 */
        case MACRO_COMBAT_REINFORCE:
            s_combat_posture = 3;
            s_combat_posture_until = (int)turn + 6;
            return 0; /* let autoplay immediately execute posture 3 */
        case MACRO_EUROPE_BUY_ART:
            s_eu_buy_override = 0;
            return 0; /* let SCR_EUROPE execute buy_ov=0 */
        case MACRO_EUROPE_RECRUIT:
            s_eu_buy_override = 1;
            return 0; /* let SCR_EUROPE execute buy_ov=1 */
        case MACRO_EUROPE_BUY_SHIP:
            s_eu_buy_override = m->param; /* 2=Caravel, 3=Merchantman */
            return 0;
        case MACRO_EUROPE_SAVE:
            s_eu_buy_override = 4;
            return 0;
        case MACRO_DECLARE_INDEP:
            s_wait_indep_until = 0;
            native39_mcts_set_pending_flags(-1, -1, 1, -1, -1);
            *out_kind = 1;
            *out_x1 = 20;
            *out_y1 = 3;
            *out_x2 = *out_y2 = 0;
            return 1;
        case MACRO_WAIT_INDEP:
            s_wait_indep_until = m->expire_turn;
            return 0; /* fall through to normal map turn */
        default:
            return 0;
    }
}

/* Continue executing an in-flight unit macro (FOUND_AT, EXPAND_COLONY, SHIP_LANDFALL_AT) */
static int mcts_continue_unit_macro(
    int nation, uint16_t turn, int16_t active_u, uint16_t unit_count,
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    const uint8_t *u;
    int ux, uy, w = 0, h = 0;
    const uint8_t *terr;
    (void)out_kind; (void)out_x1; (void)out_y1; (void)out_x2; (void)out_y2;

    if (s_unit_macro.kind == MACRO_NONE) return 0;
    if ((int)turn > s_unit_macro.expire_turn) {
        s_unit_macro.kind = MACRO_NONE;
        return 0;
    }
    if (active_u < 0 || active_u >= (int)unit_count) return 0;

    u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
    if ((int)(u[3] & 0x0Fu) != nation) return 0;
    ux = (int)u[0];
    uy = (int)u[1];

    /* Handle Unit[] index compaction cleanly: if another earlier unit died or joined a colony,
     * re-bind to our marching colonist using its expected tile (last_x, last_y). */
    if ((int)active_u != s_unit_macro.unit_idx) {
        if ((s_unit_macro.kind == MACRO_FOUND_AT || s_unit_macro.kind == MACRO_EXPAND_COLONY) &&
            n39_can_found_colony_type(u[2]) &&
            n39_colony_at(ux, uy, nation) < 0 &&
            abs(ux - s_unit_macro.last_x) <= 2 && abs(uy - s_unit_macro.last_y) <= 2) {
            s_unit_macro.unit_idx = (int)active_u;
        } else {
            return 0;
        }
    }

    terr = n39_get_terrain_ptr(&w, &h);
    if (!terr) {
        s_unit_macro.kind = MACRO_NONE;
        return 0;
    }

    if (s_unit_macro.kind == MACRO_FOUND_AT || s_unit_macro.kind == MACRO_EXPAND_COLONY) {
        if (!n39_can_found_colony_type(u[2]) || n39_tile_is_ocean(terr, w, h, ux, uy)) {
            s_unit_macro.kind = MACRO_NONE;
            return 0;
        }
        s_unit_macro.last_x = ux;
        s_unit_macro.last_y = uy;
        if (ux == s_unit_macro.tx && uy == s_unit_macro.ty) {
            s_unit_macro.kind = MACRO_NONE;
            if (n39_colony_at(ux, uy, -1) < 0 && n39_nearest_colony_dist(ux, uy, -1, NULL, NULL) >= 3) {
                native39_mcts_set_pending_flags(1, -1, -1, -1, -1);
                *out_key = (uint16_t)'b';
                return 1;
            }
            return 0;
        }
        {
            int sdx = 0, sdy = 0;
            if (n39_bfs_next_land_step(terr, w, h, ux, uy, s_unit_macro.tx, s_unit_macro.ty, nation, 0, &sdx, &sdy)) {
                s_unit_macro.last_x = ux + sdx;
                s_unit_macro.last_y = uy + sdy;
                *out_key = n39_dir_to_key(sdx, sdy);
                return 1;
            }
        }
        /* Temporarily blocked (e.g. passing brave): if already >=3 from colonies on valid land,
         * found right here; otherwise wait 1 turn instead of walking back! */
        if (n39_score_colony_site(terr, w, h, ux, uy, nation) >= 12 &&
            n39_colony_at(ux, uy, -1) < 0 &&
            n39_nearest_colony_dist(ux, uy, -1, NULL, NULL) >= 3) {
            s_unit_macro.kind = MACRO_NONE;
            native39_mcts_set_pending_flags(1, -1, -1, -1, -1);
            *out_key = (uint16_t)'b';
            return 1;
        }
        *out_key = K_SPACE;
        return 1;
    }

    if (s_unit_macro.kind == MACRO_SHIP_LANDFALL_AT) {
        int dx = s_unit_macro.tx - ux;
        int dy = s_unit_macro.ty - uy;
        if (!n39_is_ship_type(u[2]) || n39_my_colony_count(nation) > 0) {
            s_unit_macro.kind = MACRO_NONE;
            return 0;
        }
        if (abs(dx) <= 1 && abs(dy) <= 1 && (dx || dy) &&
            n39_tile_is_land(terr, w, h, s_unit_macro.tx, s_unit_macro.ty) &&
            !n39_foreign_unit_or_tribe_at(s_unit_macro.tx, s_unit_macro.ty, nation)) {
            s_unit_macro.kind = MACRO_NONE;
            native39_mcts_set_pending_flags(-1, 1, -1, -1, -1);
            *out_key = n39_dir_to_key(dx, dy);
            return 1;
        }
        *out_key = n39_steer_ship_toward(terr, w, h, ux, uy, s_unit_macro.tx, s_unit_macro.ty, 0, nation);
        return 1;
    }

    return 0;
}

/* ── Main Strategic Decision Hook ───────────────────────────────────────── */
int native39_mcts_on_decision(
    Native39Screen scr,
    int nation, uint16_t year, uint16_t turn,
    int16_t active_u, uint16_t active_nat, uint16_t unit_count,
    uint16_t rebel_pct, int16_t king_nation, int indep_war, uint16_t indep_win,
    int32_t gold, uint16_t art_bought, int prim_col, int cx, int cy,
    int mil_cnt, int art_cnt, int at_col_mil,
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2)
{
    (void)cx; (void)cy; (void)mil_cnt; (void)at_col_mil;

    /* Expire timed combat posture cleanly */
    if (s_combat_posture != 0 && (int)turn > s_combat_posture_until) {
        s_combat_posture = 0;
    }

    /* ── CHILD ROLLOUT TERMINATION CHECK ── */
    if (s_mcts_in_child) {
        uint16_t endgame_active = n39_rd16(g_dos_ds + DS_ENDGAME_ACTIVE);
        int won = (indep_win != 0u) || ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x08u) != 0u);
        s_mcts_child_steps++;
        if (won || endgame_active == 0u ||
            (int)turn >= s_mcts_target_turn ||
            s_mcts_child_steps >= s_mcts_child_max_steps) {
            mcts_child_finish_and_exit(won ? 1 : (endgame_active == 0u ? -1 : 0));
        }
        /* Continue executing the child's chosen candidate unit macro (if any) */
        if (scr == SCR_MAP && (int)active_nat == nation) {
            if (mcts_continue_unit_macro(nation, turn, active_u, unit_count,
                                         out_kind, out_key, out_x1, out_y1, out_x2, out_y2)) {
                return 1;
            }
        }
        return 0; /* Use fast 15% epsilon-greedy playout policy in autoplay.c! */
    }

    /* ── PARENT: Continue in-flight unit macro without re-forking ── */
    if (scr == SCR_MAP && (int)active_nat == nation) {
        if (mcts_continue_unit_macro(nation, turn, active_u, unit_count,
                                     out_kind, out_key, out_x1, out_y1, out_x2, out_y2)) {
            return 1;
        }
    }

    /* Never fork inside dialogs or colony screen or after victory */
    if (indep_win != 0u || ((g_dos_ds[DS_GAME_OPTS_LOW] & 0x08u) != 0u)) return 0;

    /* ── MACRO-OPTION STRATEGY ROLLOUT CHECKPOINT (--macro-lookahead) ──
     * Every s_macro_interval turns in peacetime, project 5 whole-strategy options
     * forward s_macro_horizon turns via parallel CRN fork() rollouts and commit
     * the highest-value macro strategy for the next interval! */
    if (s_macro_lookahead && scr == SCR_MAP && !indep_war && prim_col >= 0 &&
        (int)turn >= s_macro_next_turn && (int)active_nat == nation) {
        static const char *const k_strat_names[5] = {
            "default", "aztec_native", "multi_expand", "bells_blitz", "mil_surge"
        };
        Native39Macro cands[5];
        int ci, is_child = 0, pick;
        memset(cands, 0, sizeof(cands));
        for (ci = 0; ci < 5; ++ci) {
            cands[ci].kind = MACRO_STRAT_COMMIT;
            cands[ci].param = ci;
            snprintf(cands[ci].label, sizeof(cands[ci].label), "%s", k_strat_names[ci]);
        }
        pick = mcts_run_parallel_branch("MACRO_STRATEGY", year, turn, nation,
                                        cands, 5, s_macro_horizon, &is_child);
        s_macro_strat = cands[pick].param;
        if (!is_child) {
            s_macro_next_turn = (int)turn + s_macro_interval;
        }
        return 0; /* Immediately execute this turn under the newly committed macro strategy! */
    }

    /* When ONLY --macro-lookahead is enabled (without slow micro --lookahead), stop here! */
    if (!s_mcts_enabled) return 0;

    /* ── BRANCH POINT D: Europe Purchase Choice (in SCR_EUROPE when gold >= 500) ── */
    if (scr == SCR_EUROPE && gold >= 500 && s_eu_buy_override < 0 &&
        (int)turn >= s_last_eu_turn + 5) {
        int ucount = (int)unit_count;
        uint8_t eu_xy = (uint8_t)(nation - 20);
        int i, has_port_ship = 0, cargo_holds = 0;
        int dock_cnt = (int)n39_rd16(g_dos_ds + DS_EUROPE_DOCK_CNT);
        int32_t art_cost = 500 + (int32_t)art_bought * 100;
        int32_t rec_cost = n39_europe_recruit_cost(nation);
        int ship_cnt = n39_count_my_ships(nation);

        if (ucount > 300) ucount = 300;
        for (i = 0; i < ucount; ++i) {
            const uint8_t *su = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
            if ((int)(su[3] & 0x0Fu) == nation && su[0] == eu_xy && su[1] == eu_xy &&
                n39_is_ship_type(su[2]) && (su[4] & 0x80u) == 0u) {
                has_port_ship = 1;
                cargo_holds = (int)su[0x0C];
                break;
            }
        }
        /* Wait until cargo is unloaded/sold before branching on gold spending! */
        if (has_port_ship && cargo_holds == 0) {
            Native39Macro cands[MCTS_MAX_CANDS];
            int nc = 0;
            memset(cands, 0, sizeof(cands));

            if (gold >= art_cost && art_cnt < 16 && dock_cnt < 5 && nc < MCTS_MAX_CANDS) {
                cands[nc].kind = MACRO_EUROPE_BUY_ART;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "buy_art_%dg", (int)art_cost);
                nc++;
            }
            if (gold >= rec_cost && dock_cnt < 5 && nc < MCTS_MAX_CANDS) {
                cands[nc].kind = MACRO_EUROPE_RECRUIT;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "recruit_%dg", (int)rec_cost);
                nc++;
            }
            if (gold >= 2000 && ship_cnt < 3 && nc < MCTS_MAX_CANDS) {
                cands[nc].kind = MACRO_EUROPE_BUY_SHIP;
                cands[nc].param = 3; /* Merchantman */
                snprintf(cands[nc].label, sizeof(cands[nc].label), "buy_merch");
                nc++;
            } else if (gold >= 1000 && ship_cnt < 3 && nc < MCTS_MAX_CANDS) {
                cands[nc].kind = MACRO_EUROPE_BUY_SHIP;
                cands[nc].param = 2; /* Caravel */
                snprintf(cands[nc].label, sizeof(cands[nc].label), "buy_caravel");
                nc++;
            }
            if (nc < MCTS_MAX_CANDS) {
                cands[nc].kind = MACRO_EUROPE_SAVE;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "save_gold");
                nc++;
            }

            if (nc >= 2) {
                int is_child = 0, pick;
                s_last_eu_turn = (int)turn;
                pick = mcts_run_parallel_branch("EUROPE_BUY", year, turn, nation, cands, nc, 0, &is_child);
                return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                              out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
            }
        }
    }

    if (scr != SCR_MAP || (int)active_nat != nation) return 0;

    /* ── BRANCH POINT E: Declaration of Independence Timing (rebel >= 50%, pre-war) ── */
    if (!indep_war && rebel_pct >= 50u && prim_col >= 0 &&
        (int)turn >= s_wait_indep_until && (int)turn >= s_last_indep_turn + 12) {
        Native39Macro cands[2];
        int is_child = 0, pick;
        int eff_h = (s_mcts_horizon < 35) ? 35 : s_mcts_horizon;
        memset(cands, 0, sizeof(cands));

        cands[0].kind = MACRO_DECLARE_INDEP;
        snprintf(cands[0].label, sizeof(cands[0].label), "declare_now");
        cands[1].kind = MACRO_WAIT_INDEP;
        cands[1].expire_turn = (int)turn + 15;
        snprintf(cands[1].label, sizeof(cands[1].label), "wait_15t");

        s_last_indep_turn = (int)turn;
        pick = mcts_run_parallel_branch("DECLARE_INDEP", year, turn, nation, cands, 2, eff_h, &is_child);
        return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                      out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
    }

    if (active_u < 0 || active_u >= (int)unit_count) return 0;

    {
        const uint8_t *u = g_dos_ds + DS_UNITS_BASE + (uint32_t)active_u * UNIT_STRIDE;
        int ux = (int)u[0], uy = (int)u[1];
        uint8_t utype = u[2];
        uint8_t uflags = u[4];
        int w = 0, h = 0;
        const uint8_t *terr = n39_get_terrain_ptr(&w, &h);
        int ncols = n39_my_colony_count(nation);

        if ((int)(u[3] & 0x0Fu) != nation || !terr) return 0;

        /* ── BRANCH POINT A1: Initial Ship Landfall Choice (Colony #1) ── */
        if (ncols == 0 && n39_is_ship_type(utype) && (int)turn >= s_last_landfall_turn + 12) {
            int has_pass = 0, adj_land = 0, i, dx, dy;
            int land_x = -1, land_y = -1, best_sc = -999;
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *pu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (i != active_u && !n39_is_ship_type(pu[2]) &&
                    (int)(pu[3] & 0x0Fu) == nation && (int)pu[0] == ux && (int)pu[1] == uy) {
                    has_pass = 1;
                    break;
                }
            }
            if (has_pass) {
                for (dy = -1; dy <= 1; ++dy) {
                    for (dx = -1; dx <= 1; ++dx) {
                        int nx = ux + dx, ny = uy + dy;
                        if (!dx && !dy) continue;
                        if (n39_tile_is_land(terr, w, h, nx, ny) && !n39_foreign_unit_or_tribe_at(nx, ny, nation)) {
                            int sc = n39_score_colony_site(terr, w, h, nx, ny, nation);
                            if (sc > best_sc) {
                                best_sc = sc;
                                land_x = nx;
                                land_y = ny;
                                adj_land = 1;
                            }
                        }
                    }
                }
            }
            if (adj_land && land_x >= 0) {
                Native39Macro cands[3];
                int nc = 0, y, x;
                int n_best_x = -1, n_best_y = -1, n_best_val = -9999;
                int s_best_x = -1, s_best_y = -1, s_best_val = -9999;
                memset(cands, 0, sizeof(cands));

                cands[nc].kind = MACRO_SHIP_LANDFALL_AT;
                cands[nc].unit_idx = active_u;
                cands[nc].tx = land_x;
                cands[nc].ty = land_y;
                cands[nc].expire_turn = (int)turn + 4;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "land_here(%d,%d)", land_x, land_y);
                nc++;

                /* Scan coastal land 4..9 tiles North and 4..9 tiles South */
                for (y = 4; y < h - 4; ++y) {
                    for (x = 4; x < w - 4; ++x) {
                        int ddy = y - land_y, ddx = abs(x - land_x);
                        int has_sea = 0, sc;
                        if (ddx > 8 || abs(ddy) < 4 || abs(ddy) > 10) continue;
                        if (!n39_tile_is_land(terr, w, h, x, y)) continue;
                        for (dy = -1; dy <= 1 && !has_sea; ++dy)
                            for (dx = -1; dx <= 1 && !has_sea; ++dx)
                                if (n39_tile_is_ocean(terr, w, h, x + dx, y + dy)) has_sea = 1;
                        if (!has_sea) continue;
                        sc = n39_score_colony_site(terr, w, h, x, y, nation) - (ddx + abs(ddy));
                        if (ddy < 0 && sc > n_best_val) { n_best_val = sc; n_best_x = x; n_best_y = y; }
                        if (ddy > 0 && sc > s_best_val) { s_best_val = sc; s_best_x = x; s_best_y = y; }
                    }
                }
                if (n_best_x >= 0 && nc < 3) {
                    cands[nc].kind = MACRO_SHIP_LANDFALL_AT;
                    cands[nc].unit_idx = active_u;
                    cands[nc].tx = n_best_x;
                    cands[nc].ty = n_best_y;
                    cands[nc].expire_turn = (int)turn + 6;
                    snprintf(cands[nc].label, sizeof(cands[nc].label), "coast_N(%d,%d)", n_best_x, n_best_y);
                    nc++;
                }
                if (s_best_x >= 0 && nc < 3) {
                    cands[nc].kind = MACRO_SHIP_LANDFALL_AT;
                    cands[nc].unit_idx = active_u;
                    cands[nc].tx = s_best_x;
                    cands[nc].ty = s_best_y;
                    cands[nc].expire_turn = (int)turn + 6;
                    snprintf(cands[nc].label, sizeof(cands[nc].label), "coast_S(%d,%d)", s_best_x, s_best_y);
                    nc++;
                }

                if (nc >= 2) {
                    int is_child = 0, pick;
                    s_last_landfall_turn = (int)turn;
                    pick = mcts_run_parallel_branch("LANDFALL", year, turn, nation, cands, nc, 0, &is_child);
                    return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                                  out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
                }
            }
        }

        /* ── BRANCH POINT A2: Colony Founding Site Choice (Colony #1, #2, #3) ── */
        if (n39_can_found_colony_type(utype) && !n39_tile_is_ocean(terr, w, h, ux, uy) &&
            ncols < 3 && n39_colony_at(ux, uy, -1) < 0 &&
            (ncols == 0 || n39_nearest_colony_dist(ux, uy, -1, NULL, NULL) >= 3) &&
            (int)turn >= s_last_found_turn + 8) {
            ReachableSite sites[128], picked[3];
            Native39Macro cands[MCTS_MAX_CANDS];
            int nc = 0, n_sites, n_pick, k;
            int here_sc = n39_score_colony_site(terr, w, h, ux, uy, nation);
            memset(cands, 0, sizeof(cands));

            if (here_sc >= 10) {
                cands[nc].kind = MACRO_FOUND_AT;
                cands[nc].unit_idx = active_u;
                cands[nc].tx = ux;
                cands[nc].ty = uy;
                cands[nc].expire_turn = (int)turn + 2;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "here(%d,%d)", ux, uy);
                nc++;
            }

            n_sites = collect_reachable_sites(terr, w, h, ux, uy, 2, 6, 3, (ncols == 0 ? 1 : 0), nation, sites, 128);
            n_pick = pick_diverse_sites(sites, n_sites, ux, uy, 3, picked, MCTS_MAX_CANDS - nc);
            for (k = 0; k < n_pick && nc < MCTS_MAX_CANDS; ++k) {
                cands[nc].kind = MACRO_FOUND_AT;
                cands[nc].unit_idx = active_u;
                cands[nc].tx = picked[k].x;
                cands[nc].ty = picked[k].y;
                cands[nc].expire_turn = (int)turn + 6;
                snprintf(cands[nc].label, sizeof(cands[nc].label), "move_%s(%d,%d)",
                         compass_dir(picked[k].x - ux, picked[k].y - uy), picked[k].x, picked[k].y);
                nc++;
            }

            if (nc >= 2) {
                int is_child = 0, pick;
                s_last_found_turn = (int)turn;
                pick = mcts_run_parallel_branch("FOUND_SITE", year, turn, nation, cands, nc, 0, &is_child);
                return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                              out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
            }
        }

        /* ── BRANCH POINT B: Colonist Expand vs Join Existing Colony ── */
        if (!indep_war && n39_can_found_colony_type(utype) && ncols >= 1 && ncols < 3 &&
            (int)turn >= s_last_expand_turn + 12) {
            int here_col = n39_colony_at(ux, uy, nation);
            if (here_col >= 0) {
                const uint8_t *c = g_dos_ds + DS_COLONIES_BASE + (uint32_t)here_col * COLONY_STRIDE;
                int pop = (int8_t)c[0x1F];
                if (pop >= 4) {
                    ReachableSite sites[128], picked[2];
                    Native39Macro cands[3];
                    int nc = 0, n_sites, n_pick, k;
                    memset(cands, 0, sizeof(cands));

                    cands[nc].kind = MACRO_JOIN_COLONY;
                    cands[nc].unit_idx = active_u;
                    snprintf(cands[nc].label, sizeof(cands[nc].label), "join_pop%d", pop);
                    nc++;

                    n_sites = collect_reachable_sites(terr, w, h, ux, uy, 4, 12, 4, 0, nation, sites, 128);
                    n_pick = pick_diverse_sites(sites, n_sites, ux, uy, 4, picked, 2);
                    for (k = 0; k < n_pick && nc < 3; ++k) {
                        cands[nc].kind = MACRO_EXPAND_COLONY;
                        cands[nc].unit_idx = active_u;
                        cands[nc].tx = picked[k].x;
                        cands[nc].ty = picked[k].y;
                        cands[nc].expire_turn = (int)turn + 14;
                        snprintf(cands[nc].label, sizeof(cands[nc].label), "expand_%s(%d,%d)",
                                 compass_dir(picked[k].x - ux, picked[k].y - uy), picked[k].x, picked[k].y);
                        nc++;
                    }

                    if (nc >= 2) {
                        int is_child = 0, pick;
                        s_last_expand_turn = (int)turn;
                        pick = mcts_run_parallel_branch("EXPAND_VS_JOIN", year, turn, nation, cands, nc, 0, &is_child);
                        return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                                      out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
                    }
                }
            }
        }

        /* ── BRANCH POINT C: Hostile Native / Combat Posture ── */
        if (n39_is_military_type(utype) && (uflags & 0x08u) == 0u &&
            prim_col >= 0 && !n39_tile_is_ocean(terr, w, h, ux, uy) &&
            (int)turn >= s_last_combat_turn + (indep_war ? 8 : 12)) {
            int hostile_near = 0, i;
            for (i = 0; i < (int)unit_count && i < 300; ++i) {
                const uint8_t *eu = g_dos_ds + DS_UNITS_BASE + (uint32_t)i * UNIT_STRIDE;
                if (!n39_is_hostile_unit(eu, nation, indep_war, king_nation)) continue;
                {
                    int du = abs((int)eu[0] - ux) + abs((int)eu[1] - uy);
                    int dc = n39_nearest_colony_dist((int)eu[0], (int)eu[1], nation, NULL, NULL);
                    if (du <= 6 || dc <= 5) {
                        hostile_near = 1;
                        break;
                    }
                }
            }
            if (hostile_near) {
                Native39Macro cands[3];
                int is_child = 0, pick;
                memset(cands, 0, sizeof(cands));

                cands[0].kind = MACRO_COMBAT_FORTIFY;
                snprintf(cands[0].label, sizeof(cands[0].label), "fortify");
                cands[1].kind = MACRO_COMBAT_SORTIE;
                snprintf(cands[1].label, sizeof(cands[1].label), "sortie");
                cands[2].kind = MACRO_COMBAT_REINFORCE;
                snprintf(cands[2].label, sizeof(cands[2].label), "reinforce");

                s_last_combat_turn = (int)turn;
                pick = mcts_run_parallel_branch("COMBAT_POSTURE", year, turn, nation, cands, 3, 0, &is_child);
                return mcts_activate_and_emit(&cands[pick], scr, nation, turn, active_u,
                                              out_kind, out_key, out_x1, out_y1, out_x2, out_y2);
            }
        }
    }

    return 0;
}
