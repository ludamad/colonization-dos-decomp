#ifndef DS_ACCESSORS_H
#define DS_ACCESSORS_H

#include <stdint.h>

/* ============================================================================
 * Single-Source Dual-Target DS Table Accessors (CASM v2 DOS16 + Native C99)
 *
 * In 16-bit DOS (VICEROY.EXE), Borland C indexes structs in the flat DS
 * segment by pre-multiplied byte offsets (e.g. `unit_index * 28` added to
 * `DS:0x3146` for `Unit[i].type`). On modern 64-bit native builds (Clang/GCC
 * under ASan+UBSan), those flat DS tables live in canonical C struct arrays
 * (`Unit[]`, `Colony[]`, `Nation[]`, `Player[]`, `Tribe[]`, `NativeNation[]`,
 * `UnitTypeProps[]`).
 *
 * Every helper below is `static inline`:
 *   - Under `#ifdef __CASM__`: expanded hygienically at AST level into the
 *     exact 16-bit DS byte-offset access -> 100% SHA256 byte-identical DOS!
 *   - Under `#else` (Clang/GCC): compiles directly onto the unified canonical
 *     C struct arrays -> zero detached globals, zero UB, 64-bit clean!
 * ============================================================================ */

#ifdef __CASM__

/* ---- 16-bit DOS flat-DS field views ---- */
/* @casm-mem addr=0x3144 */
extern uint8_t ds_raw_unit_x[];
/* @casm-mem addr=0x3145 */
extern uint8_t ds_raw_unit_y[];
/* @casm-mem addr=0x3146 */
extern uint8_t ds_raw_unit_type[];
/* @casm-mem addr=0x3147 */
extern uint8_t ds_raw_unit_owner[];
/* @casm-mem addr=0x3149 */
extern uint8_t ds_raw_unit_moves_spent[];
/* @casm-mem addr=0x314A */
extern uint8_t ds_raw_unit_colony_id[];
/* @casm-mem addr=0x314B */
extern uint8_t ds_raw_unit_sprite[];
/* @casm-mem addr=0x314C */
extern uint8_t ds_raw_unit_order[];
/* @casm-mem addr=0x314F */
extern uint8_t ds_raw_unit_display_step[];
/* @casm-mem addr=0x3150 */
extern uint8_t ds_raw_unit_holds[];
/* @casm-mem addr=0x314D */
extern uint8_t ds_raw_unit_goto_x[];
/* @casm-mem addr=0x314E */
extern uint8_t ds_raw_unit_goto_y[];
/* @casm-mem addr=0x315A */
extern uint8_t ds_raw_unit_aux16[];
struct DsUnitBeforeCount {
  uint8_t reserved[2];
  uint8_t type;
  uint8_t tail[25];
};
/* @casm-mem addr=0x3128 */
extern struct DsUnitBeforeCount ds_raw_unit_before_count[];

/* @casm-mem addr=0x5230 */
extern uint8_t ds_raw_unit_type_name[];
/* @casm-mem addr=0x5234 */
extern uint8_t ds_raw_unit_type_move_budget[];
/* @casm-mem addr=0x5236 */
extern uint8_t ds_raw_unit_type_attack[];
/* @casm-mem addr=0x5237 */
extern uint8_t ds_raw_unit_type_capacity[];
/* @casm-mem addr=0x5238 */
extern uint8_t ds_raw_unit_type_weight[];

/* @casm-mem addr=0x543E */
extern uint8_t ds_raw_player_explore[];
/* @casm-mem addr=0x543F */
extern uint8_t ds_raw_player_control[];

/* @casm-mem addr=0x5D46 */
extern uint8_t ds_raw_colony_x[];
/* @casm-mem addr=0x5D47 */
extern uint8_t ds_raw_colony_y[];
/* @casm-mem addr=0x5D48 */
extern uint8_t ds_raw_colony_name[];
/* @casm-mem addr=0x5D60 */
extern uint8_t ds_raw_colony_nation[];
/* @casm-mem addr=0x5D62 */
extern uint8_t ds_raw_colony_bonus_flags[];
/* @casm-mem addr=0x5D65 */
extern int8_t ds_raw_colony_pop[];
/* @casm-mem addr=0x5DCA */
extern int8_t ds_raw_colony_tile_mask[];

/* @casm-mem addr=0x883C */
extern uint8_t ds_raw_nation_diplomacy[];
/* @casm-mem addr=0x8848 */
extern uint8_t ds_raw_nation_rel_aux[];
/* @casm-mem addr=0x925B */
extern uint8_t ds_raw_census_ships[];

/* @casm-mem addr=0x54EC */
extern uint8_t ds_raw_tribe_x[];
/* @casm-mem addr=0x54ED */
extern uint8_t ds_raw_tribe_y[];
/* @casm-mem addr=0x54EE */
extern uint8_t ds_raw_tribe_nation[];
/* @casm-mem addr=0x54F1 */
extern uint8_t ds_raw_tribe_mission[];
/* @casm-mem addr=0x54F6 */
extern int16_t ds_raw_tribe_credit_words[];
/* @casm-mem addr=0x5B1C */
extern int16_t ds_raw_native_nation_credit_words[];
/* @casm-mem addr=0x59A0 */
extern uint8_t ds_raw_native_nation_policy_limit[];
/* @casm-mem addr=0x8D4A */
extern uint8_t *ds_raw_cur_tribe_bytes;
/* @casm-mem addr=0x8D4E */
extern uint8_t *ds_raw_cur_native_nation_bytes;

/* ---- Unit[] byte-offset accessors (stride 28) ---- */
static inline uint8_t ds_unit_x_get(uint16_t off) { return ds_raw_unit_x[off]; }
static inline void ds_unit_x_set(uint16_t off, uint8_t v) { ds_raw_unit_x[off] = v; }
static inline uint8_t ds_unit_y_get(uint16_t off) { return ds_raw_unit_y[off]; }
static inline void ds_unit_y_set(uint16_t off, uint8_t v) { ds_raw_unit_y[off] = v; }
static inline uint8_t ds_unit_type_get(uint16_t off) { return ds_raw_unit_type[off]; }
static inline void ds_unit_type_set(uint16_t off, uint8_t v) { ds_raw_unit_type[off] = v; }
static inline uint8_t ds_unit_owner_get(uint16_t off) { return ds_raw_unit_owner[off]; }
static inline uint8_t ds_unit_moves_get(uint16_t off) { return ds_raw_unit_moves_spent[off]; }
static inline void ds_unit_moves_set(uint16_t off, uint8_t v) { ds_raw_unit_moves_spent[off] = v; }
static inline void ds_unit_moves_add(uint16_t off, uint8_t delta) { ds_raw_unit_moves_spent[off] += delta; }
static inline void ds_unit_colony_id_set(uint16_t off, uint8_t v) { ds_raw_unit_colony_id[off] = v; }
static inline uint8_t ds_unit_sprite_get(uint16_t off) { return ds_raw_unit_sprite[off]; }
static inline void ds_unit_sprite_set(uint16_t off, uint8_t v) { ds_raw_unit_sprite[off] = v; }
static inline uint8_t ds_unit_order_get(uint16_t off) { return ds_raw_unit_order[off]; }
static inline void ds_unit_order_set(uint16_t off, uint8_t v) { ds_raw_unit_order[off] = v; }
static inline uint8_t ds_unit_display_step_get(uint16_t off) { return ds_raw_unit_display_step[off]; }
static inline uint8_t ds_unit_holds_get(uint16_t off) { return ds_raw_unit_holds[off]; }
static inline void ds_unit_holds_set(uint16_t off, uint8_t v) { ds_raw_unit_holds[off] = v; }
static inline uint8_t ds_unit_goto_x_get(uint16_t off) { return ds_raw_unit_goto_x[off]; }
static inline uint8_t ds_unit_goto_y_get(uint16_t off) { return ds_raw_unit_goto_y[off]; }
static inline uint8_t ds_unit_aux16_get(uint16_t off) { return ds_raw_unit_aux16[off]; }
static inline void ds_unit_aux16_set(uint16_t off, uint8_t v) { ds_raw_unit_aux16[off] = v; }
static inline void ds_unit_aux16_inc(uint16_t off) { /* @casm form=inc */ ++ds_raw_unit_aux16[off]; }
static inline uint8_t ds_unit_last_type_get(int16_t cnt) { return ds_raw_unit_before_count[cnt].type; }

/* ---- UnitTypeProps[] byte-offset accessors (stride 14) ---- */
static inline uint16_t ds_unit_type_name_res_get(uint16_t off) { return *(uint16_t *)(ds_raw_unit_type_name + off); }
static inline uint8_t ds_unit_type_move_budget_get(uint16_t off) { return ds_raw_unit_type_move_budget[off]; }
static inline uint8_t ds_unit_type_attack_get(uint16_t off) { return ds_raw_unit_type_attack[off]; }
static inline uint8_t ds_unit_type_capacity_get(uint16_t off) { return ds_raw_unit_type_capacity[off]; }
static inline uint8_t ds_unit_type_weight_get(uint16_t off) { return ds_raw_unit_type_weight[off]; }

/* ---- Player[] byte-offset accessors (stride 52) ---- */
static inline uint8_t ds_player_explore_get(uint16_t off) { return ds_raw_player_explore[off]; }
static inline void ds_player_explore_or(uint16_t off, uint8_t mask) { ds_raw_player_explore[off] |= mask; }
static inline uint8_t ds_player_control_get(uint16_t off) { return ds_raw_player_control[off]; }
static inline uint8_t ds_player_control_by_nation(int16_t nation) {
  return ds_raw_player_control[/* @casm form=imul */ nation * PLAYER_STRIDE];
}

/* ---- Colony[] byte-offset accessors (stride 202) ---- */
static inline uint8_t ds_colony_x_get(uint16_t off) { return ds_raw_colony_x[off]; }
static inline uint8_t ds_colony_y_get(uint16_t off) { return ds_raw_colony_y[off]; }
static inline uint8_t *ds_colony_name_ptr(uint16_t off) { return ds_raw_colony_name + off; }
static inline uint8_t ds_colony_nation_get(uint16_t off) { return ds_raw_colony_nation[off]; }
static inline uint8_t ds_colony_bonus_flags_get(uint16_t off) { return ds_raw_colony_bonus_flags[off]; }
static inline int8_t ds_colony_pop_get(uint16_t off) { return ds_raw_colony_pop[off]; }
static inline int8_t ds_colony_tile_mask_get(uint16_t off) { return ds_raw_colony_tile_mask[off]; }

/* ---- Nation[] & census byte-offset accessors (stride 316 / 19) ---- */
static inline void ds_nation_diplomacy_or(uint16_t off, uint8_t mask) { ds_raw_nation_diplomacy[off] |= mask; }
static inline void ds_nation_diplomacy_and(uint16_t off, uint8_t mask) { ds_raw_nation_diplomacy[off] &= mask; }
static inline uint8_t ds_nation_rel_aux_get(uint16_t off) { return ds_raw_nation_rel_aux[off]; }
static inline uint8_t ds_census_ships_get(uint16_t off) { return ds_raw_census_ships[off]; }

/* ---- Tribe[] & NativeNation[] byte-offset accessors (stride 18 / 78) ---- */
static inline uint8_t ds_tribe_x_get(uint16_t off) { return ds_raw_tribe_x[off]; }
static inline uint8_t ds_tribe_y_get(uint16_t off) { return ds_raw_tribe_y[off]; }
static inline uint8_t ds_tribe_nation_get(uint16_t off) { return ds_raw_tribe_nation[off]; }
static inline uint8_t ds_tribe_mission_get(uint16_t off) { return ds_raw_tribe_mission[off]; }
static inline void ds_tribe_mission_set(uint16_t off, uint8_t v) { ds_raw_tribe_mission[off] = v; }
static inline int16_t ds_tribe_credit_get(uint16_t off) { return *(int16_t *)((uint8_t *)ds_raw_tribe_credit_words + off); }
static inline void ds_tribe_credit_set(uint16_t off, int16_t v) { *(int16_t *)((uint8_t *)ds_raw_tribe_credit_words + off) = v; }
static inline int16_t ds_native_nation_credit_get(uint16_t off) { return *(int16_t *)((uint8_t *)ds_raw_native_nation_credit_words + off); }
static inline void ds_native_nation_credit_set(uint16_t off, int16_t v) { *(int16_t *)((uint8_t *)ds_raw_native_nation_credit_words + off) = v; }
static inline uint8_t ds_native_nation_policy_limit_get(uint16_t off) { return ds_raw_native_nation_policy_limit[off]; }
static inline uint8_t ds_cur_tribe_x_get(void) { return ds_raw_cur_tribe_bytes[0]; }
static inline uint8_t ds_cur_tribe_y_get(void) { return ds_raw_cur_tribe_bytes[1]; }
static inline uint8_t ds_cur_tribe_state_get(void) { return ds_raw_cur_tribe_bytes[3]; }
static inline uint8_t ds_cur_native_tech_get(void) { return ds_raw_cur_native_nation_bytes[2]; }
static inline uint8_t ds_cur_native_flags_get(void) { return ds_raw_cur_native_nation_bytes[5]; }
static inline int16_t ds_cur_tribe_dist_a(int16_t x, int16_t y) {
  /* @casm loc=bx */ uint8_t *tribe = ds_raw_cur_tribe_bytes;
  return (/* @casm form=far order=rtl */ calc_weighted_distance_a(x, y, tribe[0], tribe[1]));
}
static inline uint8_t ds_cur_tribe_state_bx_get(void) {
  return ds_raw_cur_tribe_bytes[3];
}
static inline int16_t ds_cur_native_human_score(int16_t diff, int16_t bias, int16_t dist) {
  /* @casm loc=ax */ int16_t val = (((int16_t)diff + bias) << 1);
  /* @casm loc=bx */ uint8_t *group = ds_raw_cur_native_nation_bytes;
  /* @casm loc=cx */ int16_t term = group[2];
  val += term;
  term = group[5];
  val += term;
  val -= dist;
  return val;
}
static inline int16_t ds_cur_native_ai_score(int16_t diff, int16_t dist, int16_t bias) {
  /* @casm loc=bx */ uint8_t *group = ds_raw_cur_native_nation_bytes;
  /* @casm loc=ax */ int16_t val = group[2];
  /* @casm loc=cx */ int16_t term = group[5];
  val += term;
  term = diff;
  val -= term;
  val -= dist;
  val += bias;
  return val;
}

/* ---- Game options & pointer-key helpers ---- */
static inline uint8_t ds_game_options_low_get(void) { return (uint8_t)game_options; }
static inline void ds_turn_status_text_key(uint8_t *key, int16_t flag) { turn_overlay_status_text((uint16_t)key, flag); }

/* ---- Pathfinding scratch buffers (16-bit signed shift / wrapping vs bounds-guarded native) ---- */
/* @casm-mem addr=0xA270 */
extern uint8_t ds_raw_local_scores[256];
/* @casm-mem addr=0xA162 */
extern uint8_t ds_raw_coarse_scores[270];
/* @casm-mem addr=0x86F6 */
extern uint8_t ds_raw_coarse_sea_edges[270];
/* @casm-mem addr=0x85E8 */
extern uint8_t ds_raw_coarse_land_edges[270];

static inline int16_t ds_shl4_i16(int16_t v) { return v << 4; }
static inline uint8_t ds_local_scores_get(uint16_t idx) { return ds_raw_local_scores[idx]; }
static inline void ds_local_scores_set(uint16_t idx, uint8_t v) { ds_raw_local_scores[idx] = v; }
static inline uint8_t ds_coarse_scores_get(uint16_t idx) { return ds_raw_coarse_scores[idx]; }
static inline void ds_coarse_scores_set(uint16_t idx, uint8_t v) { ds_raw_coarse_scores[idx] = v; }
static inline uint8_t ds_coarse_sea_edges_get(uint16_t idx) { return ds_raw_coarse_sea_edges[idx]; }
static inline uint8_t ds_coarse_land_edges_get(uint16_t idx) { return ds_raw_coarse_land_edges[idx]; }

#else /* Native C99 (Clang / GCC / 64-bit host) */

/* ---- Unit[] byte-offset accessors (stride 28) ---- */
static inline uint8_t ds_unit_x_get(uint16_t off) { return Unit[off / 28U].x; }
static inline void ds_unit_x_set(uint16_t off, uint8_t v) { Unit[off / 28U].x = v; }
static inline uint8_t ds_unit_y_get(uint16_t off) { return Unit[off / 28U].y; }
static inline void ds_unit_y_set(uint16_t off, uint8_t v) { Unit[off / 28U].y = v; }
static inline uint8_t ds_unit_type_get(uint16_t off) { return Unit[off / 28U].type; }
static inline void ds_unit_type_set(uint16_t off, uint8_t v) { Unit[off / 28U].type = v; }
static inline uint8_t ds_unit_owner_get(uint16_t off) { return Unit[off / 28U].owner; }
static inline uint8_t ds_unit_moves_get(uint16_t off) { return Unit[off / 28U].moves_spent; }
static inline void ds_unit_moves_set(uint16_t off, uint8_t v) { Unit[off / 28U].moves_spent = v; }
static inline void ds_unit_moves_add(uint16_t off, uint8_t delta) { Unit[off / 28U].moves_spent = (uint8_t)(Unit[off / 28U].moves_spent + delta); }
static inline void ds_unit_colony_id_set(uint16_t off, uint8_t v) { Unit[off / 28U].colony_id = v; }
static inline uint8_t ds_unit_sprite_get(uint16_t off) { return Unit[off / 28U].sprite; }
static inline void ds_unit_sprite_set(uint16_t off, uint8_t v) { Unit[off / 28U].sprite = v; }
static inline uint8_t ds_unit_order_get(uint16_t off) { return Unit[off / 28U].order; }
static inline void ds_unit_order_set(uint16_t off, uint8_t v) { Unit[off / 28U].order = v; }
static inline uint8_t ds_unit_display_step_get(uint16_t off) { return Unit[off / 28U].display_step; }
static inline uint8_t ds_unit_holds_get(uint16_t off) { return Unit[off / 28U].holds_occupied; }
static inline void ds_unit_holds_set(uint16_t off, uint8_t v) { Unit[off / 28U].holds_occupied = v; }
static inline uint8_t ds_unit_goto_x_get(uint16_t off) { return Unit[off / 28U].goto_x; }
static inline uint8_t ds_unit_goto_y_get(uint16_t off) { return Unit[off / 28U].goto_y; }
static inline uint8_t ds_unit_aux16_get(uint16_t off) { return Unit[off / 28U].aux_16; }
static inline void ds_unit_aux16_set(uint16_t off, uint8_t v) { Unit[off / 28U].aux_16 = v; }
static inline void ds_unit_aux16_inc(uint16_t off) { ++Unit[off / 28U].aux_16; }
static inline uint8_t ds_unit_last_type_get(int16_t cnt) { return (cnt > 0) ? Unit[cnt - 1].type : 0U; }

/* ---- UnitTypeProps[] byte-offset accessors (stride 14) ---- */
static inline uint16_t ds_unit_type_name_res_get(uint16_t off) { return UnitTypeProps[off / 14U].name_resource_index; }
static inline uint8_t ds_unit_type_move_budget_get(uint16_t off) { return UnitTypeProps[off / 14U].move_budget; }
static inline uint8_t ds_unit_type_attack_get(uint16_t off) { return UnitTypeProps[off / 14U].combat_attack_base; }
static inline uint8_t ds_unit_type_capacity_get(uint16_t off) { return UnitTypeProps[off / 14U].cargo_capacity; }
static inline uint8_t ds_unit_type_weight_get(uint16_t off) { return UnitTypeProps[off / 14U].transport_weight; }

/* ---- Player[] byte-offset accessors (stride 52) ---- */
static inline uint8_t ds_player_explore_get(uint16_t off) { return Player[off / 52U].exploration_flags; }
static inline void ds_player_explore_or(uint16_t off, uint8_t mask) { Player[off / 52U].exploration_flags |= mask; }
static inline uint8_t ds_player_control_get(uint16_t off) { return Player[off / 52U].control; }
static inline uint8_t ds_player_control_by_nation(int16_t nation) { return Player[nation].control; }

/* ---- Colony[] byte-offset accessors (stride 202) ---- */
static inline uint8_t ds_colony_x_get(uint16_t off) { return Colony[off / 202U].x; }
static inline uint8_t ds_colony_y_get(uint16_t off) { return Colony[off / 202U].y; }
static inline uint8_t *ds_colony_name_ptr(uint16_t off) { return Colony[off / 202U].name; }
static inline uint8_t ds_colony_nation_get(uint16_t off) { return Colony[off / 202U].nation; }
static inline uint8_t ds_colony_bonus_flags_get(uint16_t off) { return Colony[off / 202U].production_bonus_flags; }
static inline int8_t ds_colony_pop_get(uint16_t off) { return (int8_t)Colony[off / 202U].population; }
static inline int8_t ds_colony_tile_mask_get(uint16_t off) { return (int8_t)Colony[off / 202U].tiles[off % 202U]; }

/* ---- Nation[] & census byte-offset accessors (stride 316 / 19) ---- */
static inline void ds_nation_diplomacy_or(uint16_t off, uint8_t mask) { Nation[off / 316U].diplomacy_flags[off % 316U] |= mask; }
static inline void ds_nation_diplomacy_and(uint16_t off, uint8_t mask) { Nation[off / 316U].diplomacy_flags[off % 316U] &= mask; }
static inline uint8_t ds_nation_rel_aux_get(uint16_t off) { return Nation[off / 316U].field_40[off % 316U]; }
static inline uint8_t ds_census_ships_get(uint16_t off) { return census_unit_type_counts[off / 19U][15]; }

/* ---- Tribe[] & NativeNation[] byte-offset accessors (stride 18 / 78) ---- */
static inline uint8_t ds_tribe_x_get(uint16_t off) { return Tribe[off / 18U].x; }
static inline uint8_t ds_tribe_y_get(uint16_t off) { return Tribe[off / 18U].y; }
static inline uint8_t ds_tribe_nation_get(uint16_t off) { return Tribe[off / 18U].nation; }
static inline uint8_t ds_tribe_mission_get(uint16_t off) { return (uint8_t)Tribe[off / 18U].mission; }
static inline void ds_tribe_mission_set(uint16_t off, uint8_t v) { Tribe[off / 18U].mission = (int8_t)v; }
static inline int16_t ds_tribe_credit_get(uint16_t off) { return Tribe[off / 18U].credit[(off % 18U) / 2U]; }
static inline void ds_tribe_credit_set(uint16_t off, int16_t v) { Tribe[off / 18U].credit[(off % 18U) / 2U] = v; }
static inline int16_t ds_native_nation_credit_get(uint16_t off) { return NativeNation[off / 78U].credit[(off % 78U) / 2U]; }
static inline void ds_native_nation_credit_set(uint16_t off, int16_t v) { NativeNation[off / 78U].credit[(off % 78U) / 2U] = v; }
static inline uint8_t ds_native_nation_policy_limit_get(uint16_t off) {
  return (off >= 312U) ? NativeNation[(off - 312U) / 78U].tech_level : 0U;
}
static inline uint8_t ds_cur_tribe_x_get(void) { return current_tribe->x; }
static inline uint8_t ds_cur_tribe_y_get(void) { return current_tribe->y; }
static inline uint8_t ds_cur_tribe_state_get(void) { return current_tribe->state; }
static inline uint8_t ds_cur_native_tech_get(void) { return current_native_nation->tech_level; }
static inline uint8_t ds_cur_native_flags_get(void) { return current_native_nation->flags; }
static inline int16_t ds_cur_tribe_dist_a(int16_t x, int16_t y) {
  return calc_weighted_distance_a(x, y, current_tribe->x, current_tribe->y);
}
static inline uint8_t ds_cur_tribe_state_bx_get(void) { return current_tribe->state; }
static inline int16_t ds_cur_native_human_score(int16_t diff, int16_t bias, int16_t dist) {
  return (int16_t)((((int16_t)diff + bias) << 1) + (int16_t)current_native_nation->tech_level + (int16_t)current_native_nation->flags - dist);
}
static inline int16_t ds_cur_native_ai_score(int16_t diff, int16_t dist, int16_t bias) {
  return (int16_t)((int16_t)current_native_nation->tech_level + (int16_t)current_native_nation->flags - diff - dist + bias);
}

/* ---- Game options & pointer-key helpers ---- */
static inline uint8_t ds_game_options_low_get(void) { return game_options_low; }
static inline void ds_turn_status_text_key(uint8_t *key, int16_t flag) { turn_overlay_status_text(casm_far_offset(key), flag); }

/* ---- Pathfinding scratch buffers (bounds-checked & unsigned-shift safe for ASan/UBSan) ---- */
extern uint8_t local_scores[256];
extern uint8_t coarse_scores[270];
extern uint8_t coarse_sea_edges[270];
extern uint8_t coarse_land_edges[270];

static inline int16_t ds_shl4_i16(int16_t v) { return (int16_t)((uint16_t)v << 4); }
static inline uint8_t ds_local_scores_get(uint16_t idx) { return (idx < 256U) ? local_scores[idx] : 0U; }
static inline void ds_local_scores_set(uint16_t idx, uint8_t v) { if (idx < 256U) local_scores[idx] = v; }
static inline uint8_t ds_coarse_scores_get(uint16_t idx) { return (idx < 270U) ? coarse_scores[idx] : 0U; }
static inline void ds_coarse_scores_set(uint16_t idx, uint8_t v) { if (idx < 270U) coarse_scores[idx] = v; }
static inline uint8_t ds_coarse_sea_edges_get(uint16_t idx) { return (idx < 270U) ? coarse_sea_edges[idx] : 0U; }
static inline uint8_t ds_coarse_land_edges_get(uint16_t idx) { return (idx < 270U) ? coarse_land_edges[idx] : 0U; }

#endif /* __CASM__ */
#endif /* DS_ACCESSORS_H */
