/* Internal shared types & helpers between dos_native39_autoplay.c and dos_native39_mcts.c.
 * Strictly read-only on g_dos_ram[] / g_dos_ds[]: NEVER mutates game state.
 */
#ifndef DOS_NATIVE39_AI_H
#define DOS_NATIVE39_AI_H

#include "dos_hal.h"
#include <stdint.h>

/* ── Real 1994 DGROUP offsets (verified against gen_ds_layout.S) ────────── */
#define DS_COLONY_DX         0x00C8u /* colony_x_coords[20] (int8_t) */
#define DS_COLONY_DY         0x00DEu /* colony_y_coords[20] (int8_t) */
#define DS_INDEP_PENDING     0x0104u /* ovl03_independence_pending (1 = VICTORY!) */
#define DS_MAP_TERRAIN_FAR   0x015Cu
#define DS_BLDG_SLOT_XY      0x0266u /* 15 pairs of (u16 x, u16 y) for colony panorama */
#define DS_COLONY_VIEW_FLAG  0x0890u
#define DS_EUROPE_VIEW_FLAG  0x0892u
#define DS_EUROPE_PANEL      0x0F9Au /* 0=cargo, 1=ships, 2=dock units */
#define DS_EUROPE_SHIP_CNT   0x0FA2u
#define DS_DIALOG_PORTRAIT   0x1F66u
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_NATION_UNIT_CAP) || defined(COL_PATCH_EXPANDED_UNIT_LIMIT)
#define DS_UNITS_BASE        0xA900u /* Unit[600], stride 28 (relocated to high DS) */
#else
#define DS_UNITS_BASE        0x3144u /* Unit[300], stride 28 */
#endif
#define DS_HEAD_BASE         0x5370u /* Head, 156 bytes */
#define DS_GAME_OPTS_LOW     0x5382u /* game_options_low (bit0=war, bit3=won) */
#define DS_DECL_CENTURY      0x53A7u /* declaration_year_century */
#define DS_ENDGAME_ACTIVE    0x53C2u /* ovl03_endgame_active (1=running, 0=ended) */
#define DS_REBEL_PCT         0x53D0u /* rebel_percent_global (0..100) */
#define DS_KING_NATION       0x53D2u /* display_lookup_secondary_index (-1 pre-war) */
#define DS_INDEP_ALLY        0x53D4u /* independence_ally (-1 none) */
#define DS_REF_COUNTS        0x53DAu /* royal_force_counts[4]: Reg, Cav, MoW, Art */
#define DS_PLAYERS_BASE      0x540Eu /* Player[4], stride 52 */
#define DS_TRIBES_BASE       0x54ECu /* Tribe[71], stride 18 */
#define DS_NATIVE_NAT_BASE   0x5AD6u /* NativeNation[8], stride 78 */
#define DS_COLONIES_BASE     0x5D46u /* Colony[50], stride 202 */
#define DS_MAP_WIDTH         0x853Au
#define DS_MAP_HEIGHT        0x853Cu
#define DS_NATIONS_BASE      0x8808u /* Nation[4], stride 316 */
#define DS_CURRENT_COLONY_ID 0x8D52u /* current_colony_id (active colony in ovl_02) */
#define DS_CARGO_BLDG_MAP    0x8E82u /* cargo_building_map[15] */
#define DS_EUROPE_DOCK_CNT   0x9E2Au

#define UNIT_STRIDE       28u
#define TRIBE_STRIDE      18u
#define NATIVE_NAT_STRIDE 78u
#define COLONY_STRIDE     202u
#define NATION_STRIDE     316u

/* BIOS 16-bit keycodes matching dos_hal_core.c */
#define K_ENTER 0x1C0Du
#define K_ESC   0x011Bu
#define K_SPACE 0x3920u
#define K_UP    0x4800u
#define K_DOWN  0x5000u
#define K_LEFT  0x4B00u
#define K_RIGHT 0x4D00u
#define K_HOME  0x4700u /* NW */
#define K_PGUP  0x4900u /* NE */
#define K_END   0x4F00u /* SW */
#define K_PGDN  0x5100u /* SE */
#define K_ALT_O 0x1800u /* Alt+O = ORDERS menu */

typedef enum {
    SCR_PRE_GAME = 0,
    SCR_DIALOG,
    SCR_COLONY,
    SCR_EUROPE,
    SCR_MAP,
    SCR_OTHER
} Native39Screen;

typedef enum {
    MACRO_NONE = 0,
    MACRO_FOUND_AT,         /* Walk unit_idx to (tx,ty) and found colony ('b') */
    MACRO_SHIP_LANDFALL_AT, /* Sail ship unit_idx near (tx,ty) and disembark */
    MACRO_JOIN_COLONY,      /* Join current colony ('b') immediately */
    MACRO_EXPAND_COLONY,    /* Leave colony, march unit_idx to (tx,ty), found colony */
    MACRO_COMBAT_FORTIFY,   /* Garrison/fortify in nearest colony until expire_turn */
    MACRO_COMBAT_SORTIE,    /* Sortie & attack nearest hostile unit/village until expire_turn */
    MACRO_COMBAT_REINFORCE, /* March military toward threatened/primary colony until expire_turn */
    MACRO_EUROPE_BUY_ART,   /* In SCR_EUROPE: purchase Artillery */
    MACRO_EUROPE_RECRUIT,   /* In SCR_EUROPE: rush-recruit immigrant ('r') */
    MACRO_EUROPE_BUY_SHIP,  /* In SCR_EUROPE: purchase Caravel (param=2) or Merchantman (param=3) */
    MACRO_EUROPE_SAVE,      /* In SCR_EUROPE: skip purchase, board & sail */
    MACRO_DECLARE_INDEP,    /* Trigger GAME -> DECLARE INDEPENDENCE immediately */
    MACRO_WAIT_INDEP,       /* Postpone independence until expire_turn */
    MACRO_STRAT_COMMIT      /* Commit whole-strategy macro option (param = 0..4) for interval turns */
} Native39MacroKind;

typedef struct {
    Native39MacroKind kind;
    int unit_idx;
    int tx;
    int ty;
    int last_x;
    int last_y;
    int param;
    int expire_turn;
    char label[32];
} Native39Macro;

/* Shared read-only helpers implemented in dos_native39_autoplay.c */
uint16_t n39_rd16(const uint8_t *p);
int16_t  n39_rd16s(const uint8_t *p);
int32_t  n39_rd32s(const uint8_t *p);

int  n39_is_ocean_tile(uint8_t t);
int  n39_is_high_seas_tile(uint8_t t);
int  n39_is_ship_type(uint8_t utype);
int  n39_is_military_type(uint8_t utype);
int  n39_can_found_colony_type(uint8_t utype);
int  n39_ship_hold_capacity(uint8_t utype);
const uint8_t *n39_get_terrain_ptr(int *out_w, int *out_h);
int  n39_tile_is_land(const uint8_t *terr, int w, int h, int x, int y);
int  n39_tile_is_ocean(const uint8_t *terr, int w, int h, int x, int y);
int  n39_human_nation(void);
int  n39_colony_at(int x, int y, int nation);
int  n39_find_primary_colony(int nation, int *out_cx, int *out_cy);
int  n39_nearest_colony_dist(int x, int y, int nation, int *out_cx, int *out_cy);
int  n39_my_colony_count(int nation);
int  n39_count_my_military(int nation, int *out_art, int *out_at_col, int cx, int cy);
int  n39_count_my_ships(int nation);
int  n39_foreign_unit_or_tribe_at(int x, int y, int nation);
int  n39_is_hostile_unit(const uint8_t *u, int nation, int indep_war, int king_nation);
int  n39_score_colony_site(const uint8_t *terr, int w, int h, int x, int y, int nation);
uint16_t n39_dir_to_key(int dx, int dy);
uint16_t n39_steer_ship_toward(const uint8_t *terr, int w, int h, int ux, int uy,
                               int tx, int ty, int allow_colony_tile, int nation);
int  n39_bfs_next_land_step(const uint8_t *terr, int w, int h, int ux, int uy,
                            int tx, int ty, int nation, int allow_attack_target,
                            int *out_dx, int *out_dy);
int  n39_europe_recruit_cost(int nation);

/* Hooks implemented in dos_native39_mcts.c called by dos_native39_autoplay.c */
int  native39_mcts_on_decision(
    Native39Screen scr,
    int nation, uint16_t year, uint16_t turn,
    int16_t active_u, uint16_t active_nat, uint16_t unit_count,
    uint16_t rebel_pct, int16_t king_nation, int indep_war, uint16_t indep_win,
    int32_t gold, uint16_t art_bought, int prim_col, int cx, int cy,
    int mil_cnt, int art_cnt, int at_col_mil,
    int *out_kind, uint16_t *out_key,
    uint16_t *out_x1, uint16_t *out_y1,
    uint16_t *out_x2, uint16_t *out_y2);

/* Query active macro / stochastic playout policy from dos_native39_mcts.c */
int  native39_mcts_is_rollout_child(void);
uint32_t native39_mcts_playout_rand(void);
int  native39_mcts_indep_wait_until(void);
int  native39_mcts_europe_buy_override(void); /* -1=default, 0=art, 1=recruit, 2=caravel, 3=merch, 4=save */
void native39_mcts_clear_europe_buy_override(void);
int  native39_mcts_combat_posture(void); /* 0=default, 1=fortify, 2=sortie, 3=reinforce */
void native39_mcts_set_pending_flags(int colony_name, int landfall, int decl_step,
                                     int eu_purchase_downs, int eu_recruit);

/* Recursive self-improvement weights & Multi-Head ReLU MLP (V1: 32->48->12, V2: 48->64->48->22) */
#define N39_NUM_FEATURES 20
#define N39_MLP_IN       32
#define N39_MLP_HIDDEN   48
#define N39_MLP_OUT      12 /* V1: [0]=V, [1..4]=EU, [5..6]=EXP, [7..9]=CBT, [10..11]=DECL */

#define N39_MLP2_IN      48
#define N39_MLP2_H1      64
#define N39_MLP2_H2      48
#define N39_MLP2_OUT     22 /* V2: [0]=P(win), [1]=E[spd], [2..5]=EU, [6..7]=EXP, [8..10]=CBT, [11..12]=DECL, [13..15]=FOCUS, [16..18]=RUSH, [19..21]=AUX */

typedef struct {
    int    loaded;        /* 0=none, 1=V1, 2=V2 */
    double value_blend;
    double w1[N39_MLP_HIDDEN][N39_MLP_IN];
    double b1[N39_MLP_HIDDEN];
    double w2[N39_MLP_OUT][N39_MLP_HIDDEN];
    double b2[N39_MLP_OUT];
    double v2_w1[N39_MLP2_H1][N39_MLP2_IN];
    double v2_b1[N39_MLP2_H1];
    double v2_w2[N39_MLP2_H2][N39_MLP2_H1];
    double v2_b2[N39_MLP2_H2];
    double v2_w3[N39_MLP2_OUT][N39_MLP2_H2];
    double v2_b3[N39_MLP2_OUT];
} Native39MLP;

typedef struct {
    int    loaded;
    int    use_learned_value;
    /* Learned linear value function V_theta(phi(s)) predicting (1000 - win_turn) */
    double v_bias;
    double v_w[N39_NUM_FEATURES];
    double value_blend;       /* 0.0 = hand heuristic, 1.0 = pure learned V_theta */
    /* Learnable strategic policy knobs (exact Gen-0 defaults when not loaded!) */
    double decl_fort_mil;     /* default 8.0 */
    double decl_stockade_mil; /* default 10.0 */
    double decl_open_mil;     /* default 12.0 */
    double decl_late_year;    /* default 1700.0 */
    double decl_late_mil;     /* default 6.0 */
    double decl_force_year;   /* default 1740.0 */
    double art_target;        /* default 14.0 */
    double recruit_max_cost;  /* default 0.0 (disabled in Gen-0 non-MCTS; >0 enables early cheap recruits!) */
    double rush_buy_gold;     /* default 1200.0 */
    double rush_buy_min_art;  /* default 4.0 */
    double th_pop2_thresh;    /* default 3.0 */
    double th_pop3_thresh;    /* default 6.0 */
    double eu_stock_thresh;   /* default 80.0 */
    double war_sortie_mil;    /* default 4.0 (min defenders at primary colony to sortie!) */
    double war_hunt_mil;      /* default 6.0 (min defenders at primary colony to hunt REF!) */
    double turn_penalty;      /* default 0.0 (Gen-0), >0 penalizes late turns in MCTS leaf */
    /* Distilled rollout policy heads pi_theta(a | phi(s)) — explore non-default actions! */
    int    use_learned_policy;
    double pi_eu_b[4];                        /* 0=Artillery, 1=Recruit, 2=Caravel, 3=Save */
    double pi_eu_w[4][N39_NUM_FEATURES];
    double pi_exp_b;                          /* >0 => Expand to 2nd/3rd colony vs Join */
    double pi_exp_w[N39_NUM_FEATURES];
    double pi_cbt_b[3];                       /* 0=Fortify, 1=Sortie, 2=Reinforce */
    double pi_cbt_w[3][N39_NUM_FEATURES];
} Native39Weights;

const Native39Weights *n39_weights(void);
void n39_extract_features(int nation, double out_f[N39_NUM_FEATURES]);
void n39_extract_features32(int nation, double out_f[N39_MLP_IN]);
void n39_extract_features48(int nation, double out_f[N39_MLP2_IN]);
void n39_telemetry_maybe_log(int nation, uint16_t turn, uint16_t year);
int  n39_max_turns(void);
int  n39_mlp_is_loaded(void);
int  n39_mlp_version(void);
int  n39_mlp_forward(int nation, double out[N39_MLP_OUT]);
int  n39_mlp2_forward(int nation, double out[N39_MLP2_OUT]);
int  n39_policy_pick_europe(int nation, int can_art, int can_rec, int can_ship);
int  n39_policy_should_expand(int nation);
int  n39_policy_pick_combat(int nation);
int  n39_policy_should_declare(int nation);
int  n39_policy_pick_colonist_focus(int nation); /* -1=default, 0=Bells, 1=Hammers, 2=Growth */
int  n39_policy_pick_rush_buy(int nation);       /* -1=default, 0=HoldGold, 1=RushDefense, 2=RushEcon */
int  n39_policy_gene(int nation, int gene_idx);  /* 0..2 -> MLP V2 out[19..21] >= 0.0 (default 1) */
#define N39_NUM_KNOBS 12
double n39_knob(int idx, double lo, double hi, double def_val); /* Auto-tuned continuous/binary strategy knob */
int  n39_active_macro_strat(void); /* 0=Default, 1=AztecNativeTrade, 2=MultiColonyExpand, 3=BellsBlitz, 4=MilSurge */
double n39_explore_eps(void);

#endif /* DOS_NATIVE39_AI_H */
