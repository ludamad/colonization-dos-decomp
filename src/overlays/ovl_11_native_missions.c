/* Native missions, tribal relations, and village trade scoring.
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2.
 * Explicit branches and intermediate values preserve original instruction layout. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void clear_village_missions(int16_t tribe_group, int16_t nation);
extern void notify_and_clear_village_missions(uint8_t *dialog_file, int16_t tribe_group, int16_t nation);
extern void adjust_tribe_relation(int16_t tribe_group, int16_t nation, int16_t delta);
extern int16_t find_tribe_at_occupied_tile(int16_t x, int16_t y);
extern int16_t find_nearest_tribe(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter);
extern int16_t score_nearby_nations(int16_t village, int16_t *score_out);
extern int16_t village_trade_score(int16_t village, int16_t nation, int16_t x, int16_t y);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"
#include "../defs/ds_accessors.h"

#ifdef __CASM__
/* @casm-stub addr=0x08EE seg=0x0000 cc=far-caller */
extern void clear_missions_veneer(int16_t tribe_group, int16_t nation);
/* @casm-mem addr=0x9410 */
extern uint8_t ovl11_nation_counter[];
/* @casm-mem addr=0x087C */
extern uint8_t mission_notification_descriptor[];
/* @casm-mem addr=0x14C8 */
extern uint8_t ovl11_indianburn_key[];
/* @casm-mem addr=0x5394 */
extern int16_t ovl11_active_nation_word;
/* @casm-mem addr=0x00C8 */
extern int8_t ovl11_ring_dx[];
/* @casm-mem addr=0x00DE */
extern int8_t ovl11_ring_dy[];
#else
void clear_village_missions(int16_t tribe_group, int16_t nation);
#define clear_missions_veneer clear_village_missions
#define ovl11_nation_counter census_colonist_count
#define tribe_array Tribe
extern uint8_t mission_notification_descriptor[];
extern uint8_t ovl11_indianburn_key[];
extern int16_t order_active_nation;
#define ovl11_active_nation_word order_active_nation
#define ovl11_ring_dx colony_x_coords
#define ovl11_ring_dy colony_y_coords
#endif

enum Ovl11Const {
  OVL11_INDEX_NONE = -1,
  OVL11_REPORT_SLOT_PRIMARY = 0,
  OVL11_REPORT_SLOT_SECONDARY = 1,
  OVL11_STATUS_TEXT_FLAG = 1,
  OVL11_BURN_ROLL_MIN = 0,
  OVL11_BURN_ROLL_MAX = 10,
  OVL11_BURN_CHANCE_AI_DEFAULT = 1,
  OVL11_MAX_SEARCH_DIST = 9999,
  OVL11_UNIT_NONCOMBAT_WEIGHT = 1,
  OVL11_ADJACENT_RING_RADIUS = 1,
  OVL11_MAX_COLONY_THREAT_DIST = 6,
  OVL11_BASE_POP_CAP = 6,
  OVL11_BUILDING_SCORE_BASELINE = 8,
  OVL11_DIST_DENOM_BIAS = 4,
  OVL11_TRADE_WEIGHT_HUMAN = 65,
  OVL11_TRADE_WEIGHT_AI = 50,
  OVL11_HUMAN_DIFF_BIAS = 3,
  OVL11_AI_TRADE_SCORE_BIAS = 12,
  OVL11_NATION_COUNTER_BASELINE = 10,
  OVL11_MIN_TRADE_SCORE = 1
};


/* @casm-func addr=0x0000 seg=0x0000 size=145 cc=far-caller locals="int16_t changed, int16_t village_index" label=ovl_11_thunk_2398 pad-after=1 */
void clear_village_missions(int16_t tribe_group, int16_t nation) {
  int16_t changed;
  int16_t village_index;
  /* @casm form=sub-zero */ int16_t cleared = 0;
  int16_t index;
  int16_t offset;
  uint8_t village_nation;
  uint16_t mission_nation;
  changed = cleared;
  village_index = cleared;
  goto check;
next_village:
  offset = index * TRIBE_STRIDE;
  village_nation = ds_tribe_nation_get(offset);
  village_nation -= (uint8_t)tribe_group;
  if (village_nation == TRIBE_ID_BASE) {
    mission_nation = (uint16_t)ds_tribe_mission_get(offset) & NATION_INDEX_MASK;
    if (mission_nation == nation) {
      changed = 1;
      ds_tribe_mission_set(offset, VILLAGE_MISSION_NONE);
    }
  }
  /* @casm form=inc */ ++village_index;
check:
  index = village_index;
  if ((int16_t)tribe_count > index) goto next_village;
  if (changed == 0) goto done;
  index = tribe_group;
  index += TRIBE_ID_BASE;
  index = (int16_t)get_type_value_a_cached(index);
  report_tile_owner_value(OVL11_REPORT_SLOT_PRIMARY, index);
  index = (int16_t)get_type_value_b_cached(nation);
  report_tile_owner_value(OVL11_REPORT_SLOT_SECONDARY, index);
  if (nation < EUROPEAN_NATION_COUNT && player_array[nation].control == PLAYER_CONTROL_HUMAN) {
    ds_turn_status_text_key(ovl11_indianburn_key, OVL11_STATUS_TEXT_FLAG);
  }
done:
  return;
}

/* @casm-func addr=0x0092 seg=0x0000 size=95 cc=far-caller pad-after=1 */
void notify_and_clear_village_missions(uint8_t *dialog_file, int16_t tribe_group, int16_t nation) {
  int16_t group_type;
  uint8_t *section;
  uint8_t *file;
  uint16_t variant;
  if (nation < EUROPEAN_NATION_COUNT && player_array[nation].control == PLAYER_CONTROL_HUMAN && dialog_file != 0) {
    group_type = tribe_group;
    group_type += TRIBE_ID_BASE;
    group_type = (/* @casm form=reset-sp */ get_type_value_a_cached(group_type));
    (/* @casm form=reset-sp */ report_tile_owner_value(OVL11_REPORT_SLOT_PRIMARY, group_type));
    /* @casm form=lea */ section = mission_notification_descriptor;
    file = dialog_file;
    /* @casm form=sub-zero */ variant = 0;
    advance_turn_inner_18B88(file, variant, section);
  }
  (/* @casm form=reset-sp order=rtl */ colony_flag_and_clear(tribe_group + TRIBE_ID_BASE, nation, TRIBE_POLICY_FLAG_MISSION));
  clear_missions_veneer(tribe_group, nation);
  return;
}

/* @casm-func addr=0x00F2 seg=0x0000 size=529 cc=far-caller save-regs=si locals="int16_t village_tribe_id, int16_t old_tier, int16_t new_tier, uint8_t reserved_pad[84], int16_t old_relation, int16_t unused_relation_word, int16_t village_idx, int16_t new_relation, int16_t burn_chance" label=ovl_11_thunk_0D6C pad-after=1 */
void adjust_tribe_relation(int16_t tribe_group, int16_t nation, int16_t delta) {
  int16_t village_tribe_id;
  int16_t old_tier;
  int16_t new_tier;
  int16_t old_relation;
  int16_t village_idx;
  int16_t new_relation;
  int16_t burn_chance;
  int16_t clamped = (/* @casm order=rtl */ clamp_value(get_2d_table_word(tribe_group, nation), TRIBE_RELATION_MIN, TRIBE_RELATION_LIMIT));
  old_relation = clamped;
  old_tier = (get_percent_tier(clamped));
  if (nation == NATION_FRENCH && delta > 0) delta >>= 1;
  if ((/* @casm form=or */ (get_nation_bit_flag(nation, FATHER_BIT_POCAHONTAS)) != 0) && delta > 0) delta >>= 1;
  {
    int16_t rel_off = tribe_group * TRIBE_GROUP_WORDS;
    rel_off += nation;
    rel_off <<= 1;
    int16_t saved_off = rel_off;
    int16_t updated = (/* @casm order=rtl */ clamp_value(
      ds_native_nation_credit_get(rel_off) + delta, TRIBE_RELATION_MIN, TRIBE_RELATION_LIMIT));
    new_relation = updated;
    ds_native_nation_credit_set(saved_off, updated);
    new_tier = (get_percent_tier(updated));
  }
  old_tier >>= 1;
  new_tier >>= 1;
  if (delta < 0) {
    int16_t tid = tribe_group + TRIBE_ID_BASE;
    int16_t saved_tribe = tid;
    (/* @casm order=rtl */ colony_flag_and_clear(tid, nation, TRIBE_POLICY_FLAG_WARNED));
    if (new_relation < TRIBE_RELATION_HOSTILE_THRESHOLD) {
      colony_flag_and_clear(saved_tribe, nation, TRIBE_POLICY_FLAG_HOSTILE);
    }
  }
  if (new_relation < TRIBE_RELATION_LIMIT) goto check_bucket;
  if (((uint8_t)(/* @casm order=rtl */ colony_flag_byte_get(tribe_group + TRIBE_ID_BASE, nation)) & TRIBE_POLICY_FLAG_MISSION) == 0) goto check_bucket;
  if (nation < EUROPEAN_NATION_COUNT && ds_player_control_by_nation(nation) == PLAYER_CONTROL_HUMAN) {
    int16_t diff = difficulty;
    burn_chance = diff;
    /* @casm pad=nop */ goto roll_burn;
  }
  burn_chance = OVL11_BURN_CHANCE_AI_DEFAULT;
roll_burn:
  {
    int16_t roll = (random_in_range(OVL11_BURN_ROLL_MIN, OVL11_BURN_ROLL_MAX));
    /* @casm loc=cx */ int16_t threshold = burn_chance;
    /* @casm form=inc */ ++threshold;
    /* @casm branch=near */ if (roll > threshold) goto done;
    clear_missions_veneer(tribe_group, nation);
    return;
  }
check_bucket:
  {
    int16_t old_val = old_relation;
    int16_t neg_five = TRIBE_RELATION_BUCKET_DIVISOR;
    /* @casm loc=dx */ int16_t old_bucket = old_val / neg_five;
    /* @casm loc=ax */ int16_t capped = new_relation;
    capped = clamp_max_i16(capped, TRIBE_RELATION_MAX);
    /* @casm loc=bx */ int16_t saved_bucket = old_bucket;
    /* @casm branch=near */ if (capped / neg_five == saved_bucket) goto done;
  }
  report_tile_owner_value(OVL11_REPORT_SLOT_PRIMARY, get_type_value_b_cached(nation));
  report_tile_owner_value(OVL11_REPORT_SLOT_SECONDARY, get_type_value_b_cached(tribe_group + TRIBE_ID_BASE));
  /* @casm branch=near */ if (delta >= 0) goto done;
  {
    int16_t tid = tribe_group + TRIBE_ID_BASE;
    village_tribe_id = tid;
  }
  village_idx = 0;
  /* @casm pad=nop */ goto loop_check;
clamp_village:
  {
    int16_t entry_off;
    int16_t rel_val;
    if (new_tier != 0) goto clamp_high;
    /* Byte offset (village_idx * 9 + nation) * 2 into village relation table. */
    entry_off = village_idx;
    rel_val = entry_off;
    entry_off <<= 3;
    entry_off += rel_val;
    entry_off += nation;
    entry_off <<= 1;
    rel_val = ds_tribe_credit_get(entry_off);
    if (rel_val <= TRIBE_VILLAGE_REL_LOW_CAP) goto store_village_rel;
    rel_val = TRIBE_VILLAGE_REL_LOW_CAP;
    /* @casm pad=nop */ goto store_village_rel;
  clamp_high:
    entry_off = village_idx;
    rel_val = entry_off;
    entry_off <<= 3;
    entry_off += rel_val;
    entry_off += nation;
    entry_off <<= 1;
    rel_val = ds_tribe_credit_get(entry_off);
    rel_val = clamp_max_i16(rel_val, TRIBE_VILLAGE_REL_HIGH_CAP);
  store_village_rel:
    ds_tribe_credit_set(entry_off, rel_val);
  }
next_village:
  /* @casm form=inc */ ++village_idx;
loop_check:
  {
    int16_t idx = village_idx;
    if ((int16_t)tribe_count <= idx) goto done;
    int16_t v_off = idx * TRIBE_STRIDE;
    uint8_t expected_tribe = (uint8_t)village_tribe_id;
    if (/* @casm form=dir-rm */ ds_tribe_nation_get(v_off) != expected_tribe) goto next_village;
    if (old_tier - new_tier <= 1) goto clamp_village;
    int16_t zero_off = village_idx;
    int16_t tmp = zero_off;
    zero_off <<= 3;
    zero_off += tmp;
    zero_off += nation;
    zero_off <<= 1;
    ds_tribe_credit_set(zero_off, 0);
    /* @casm pad=nop */ goto next_village;
  }
done:
  return;
}

/* @casm-func addr=0x0304 seg=0x0000 size=81 cc=far-caller locals="int16_t index, int16_t result" label=ovl_11_thunk_09F0 pad-after=1 */
int16_t find_tribe_at_occupied_tile(int16_t x, int16_t y) {
  int16_t index;
  int16_t result = OVL11_INDEX_NONE;
  int16_t current;
  uint16_t offset;
  /* @casm loc=cl */ uint8_t tile_coord;
  current = get_european_at_tile(x, y);
  if (/* @casm form=or */ current < 0) goto done;
  index = 0;
  goto test_result;
scan:
  current = index;
  if ((int16_t)tribe_count <= current) goto done;
  offset = (uint16_t)current * TRIBE_STRIDE;
  tile_coord = (uint8_t)x;
  if (/* @casm form=dir-rm */ ds_tribe_x_get(offset) == tile_coord) {
    tile_coord = (uint8_t)y;
    if (/* @casm form=dir-rm */ ds_tribe_y_get(offset) == tile_coord) {
      result = current;
    }
  }
  /* @casm form=inc */ ++index;
test_result:
  if (result < 0) goto scan;
done:
  return result;
}

/* @casm-func addr=0x0356 seg=0x0000 size=162 cc=far-caller locals="int16_t best_distance, int16_t unused_distance_word, int16_t index, int16_t unused_index_word, int16_t best" label=ovl_11_thunk_0D84 */
int16_t find_nearest_tribe(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter) {
  int16_t best_distance;
#ifdef __CASM__
  int16_t unused_distance_word; /* unused original frame word */
#endif
  int16_t index;
#ifdef __CASM__
  int16_t unused_index_word; /* unused original frame word */
#endif
  int16_t best;
  int16_t current;
  uint16_t offset;
  uint8_t requested_nation;
  /* @casm loc=cx */ int16_t candidate;
  best = OVL11_INDEX_NONE;
  best_distance = OVL11_MAX_SEARCH_DIST;
  index = 0;
  /* @casm pad=nop */ goto test_index;
scan:
  if (nation_filter >= 0) {
    offset = (uint16_t)current * TRIBE_STRIDE;
    requested_nation = (uint8_t)nation_filter;
    if (/* @casm form=dir-rm */ ds_tribe_nation_get(offset) != requested_nation) goto next;
  }
  if (colony_filter >= 0) {
    current = (find_colony_at_tile(tribe_array[index].x, (tribe_array[index]).y));
    if (current != colony_filter) goto next;
  }
  current = (/* @casm order=rtl */ weighted_distance_components(-(tribe_array[index].x - x), -((tribe_array[index]).y - y)));
  if (current > best_distance) goto next;
  candidate = index;
  best = candidate;
  best_distance = current;
next:
  /* @casm form=inc */ ++index;
test_index:
  current = index;
  if ((int16_t)tribe_count > current) goto scan;
  current = best_distance;
  nearest_colony_distance = current;
  if (best < 0) goto done;
  set_colony_by_route(best);
done:
  return best;
}

/* @casm-func addr=0x03F8 seg=0x0000 size=969 cc=far-caller save-regs=si locals="int16_t base_pop, int16_t unit_nation, int16_t scan_x, int16_t excess_pop, int16_t tile_weight_num, int16_t mission, int16_t scan_y, int16_t village_continent, int16_t worked_tile_sum, int16_t colony_dist, int16_t colony_score, int16_t nation_threat[4], int16_t ring_idx, int16_t colony_continent, int16_t tile_threat, int16_t pop_bonus, int16_t village_limit, int16_t village_x, int16_t village_y, int16_t iter_idx, int16_t best_colony_idx, int16_t bit_mask, int16_t tile_mask_byte, int16_t unit_idx, int16_t best_nation, int16_t colony_nation, int16_t tile_weight_den, int16_t colony_idx, int16_t best_score, int16_t colony_pop, int16_t bit_idx, int16_t pad_46, int16_t pad_48" label=ovl_11_thunk_0316 pad-after=1 */
int16_t score_nearby_nations(int16_t village, int16_t *score_out) {
  int16_t base_pop;
  int16_t unit_nation;
  int16_t scan_x;
  int16_t excess_pop;
  int16_t tile_weight_num;
  int16_t mission;
  int16_t scan_y;
  int16_t village_continent;
  int16_t worked_tile_sum;
  int16_t colony_dist;
  int16_t colony_score;
  int16_t nation_threat[4];
  int16_t ring_idx;
  int16_t colony_continent;
  int16_t tile_threat;
  int16_t pop_bonus;
  int16_t village_limit;
  int16_t village_x;
  int16_t village_y;
  int16_t iter_idx;
  int16_t best_colony_idx;
  int16_t bit_mask;
  int16_t tile_mask_byte;
  int16_t unit_idx;
  int16_t best_nation;
  int16_t colony_nation;
  int16_t tile_weight_den;
  int16_t colony_idx;
  int16_t best_score;
  int16_t colony_pop;
  int16_t bit_idx;
  {
    int16_t neg_one = OVL11_INDEX_NONE;
    best_nation = neg_one;
    best_colony_idx = neg_one;
  }
  {
    int16_t v_off = village * TRIBE_STRIDE;
    int16_t vx = ds_tribe_x_get(v_off);
    village_x = vx;
    /* @casm loc=cx */ int16_t vy = ds_tribe_y_get(v_off);
    village_y = vy;
    village_continent = (find_colony_at_tile(vx, vy));
  }
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    colony_score = zero;
    best_score = zero;
    iter_idx = zero;
  }
  goto init_threat_cond;
init_threat_body:
  {
    /* @casm loc=si */ int16_t ti = iter_idx;
    nation_threat[ti] = 0;
  }
  /* @casm form=inc */ ++iter_idx;
init_threat_cond:
  if (iter_idx < EUROPEAN_NATION_COUNT) goto init_threat_body;
  {
    int16_t v_off = village * TRIBE_STRIDE;
    int16_t v_tribe = ds_tribe_nation_get(v_off);
    int16_t g_off = v_tribe * TRIBE_GROUP_STRIDE;
    int16_t lim = ds_native_nation_policy_limit_get(g_off);
    village_limit = lim;
    int16_t m = (int8_t)ds_tribe_mission_get(v_off);
    mission = m;
  }
  /* Sum nearby combat-unit threats, weighted by distance from the village. */
  ring_idx = 0;
  /* @casm pad=nop */ goto ring_cond;
unit_loop:
  {
    int16_t u_off = unit_idx * UNIT_STRIDE;
    if (ds_unit_type_get(u_off) < UNIT_TYPE_SHIP_MIN) goto unit_weight;
    if (ds_unit_type_get(u_off) <= UNIT_TYPE_ARTILLERY) goto unit_next;
  }
unit_weight:
  {
    int16_t u_off = unit_idx * UNIT_STRIDE;
    int16_t ut = ds_unit_type_get(u_off);
    /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
    int16_t ut_copy = ut;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    if (ds_unit_type_attack_get(ut) <= OVL11_UNIT_NONCOMBAT_WEIGHT) goto unit_next;
    int16_t w = ds_unit_type_attack_get(ut);
    tile_threat += w;
  }
unit_next:
  unit_idx = (get_unit_next_link(unit_idx));
unit_cond:
  if (unit_idx >= 0) goto unit_loop;
  if (/* @casm form=or */ (get_tribe_at_tile(scan_x, scan_y)) >= 0) {
    tile_threat >>= 1;
  }
  {
    int16_t ri = ring_idx;
    int16_t abs_d;
    if (ovl11_ring_dx[ri] > 0) {
      abs_d = ovl11_ring_dx[ri];
      /* @casm pad=nop */ goto check_dx;
    }
    {
      int8_t inv = ~ovl11_ring_dx[ri];
      abs_d = inv;
      /* @casm form=inc */ ++abs_d;
    }
  check_dx:
    if (abs_d > OVL11_ADJACENT_RING_RADIUS) goto halve_threat;
    if (ovl11_ring_dy[ri] > 0) {
      abs_d = ovl11_ring_dy[ri];
      /* @casm pad=nop */ goto check_dy;
    }
    {
      int8_t inv = ~ovl11_ring_dy[ri];
      abs_d = inv;
      /* @casm form=inc */ ++abs_d;
    }
  check_dy:
    if (abs_d <= OVL11_ADJACENT_RING_RADIUS) goto accum_threat;
  halve_threat:
    tile_threat >>= 1;
  }
accum_threat:
  {
    int16_t thr = tile_threat;
    /* @casm loc=si */ int16_t un = unit_nation;
    nation_threat[un] += thr;
  }
ring_next:
  /* @casm form=inc */ ++ring_idx;
ring_cond:
  if (ring_idx >= COLONY_RING_TILE_COUNT) goto colony_loop_init;
  {
    int16_t ri = ring_idx;
    if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d(
          scan_x = (int16_t)ovl11_ring_dx[ri] + village_x,
          scan_y = (int16_t)ovl11_ring_dy[ri] + village_y)) == 0) goto ring_next;
  }
  if (/* @casm form=or */ (check_tile_is_ocean(scan_x, scan_y)) != 0) goto ring_next;
  {
    int16_t u = (find_unit_at_tile(scan_x, scan_y));
    unit_idx = u;
    if (/* @casm form=or */ u < 0) goto ring_next;
    int16_t u_off = u * UNIT_STRIDE;
    int16_t owner = ds_unit_owner_get(u_off) & NATION_INDEX_MASK;
    unit_nation = owner;
    if (owner >= EUROPEAN_NATION_COUNT) goto ring_next;
    tile_threat = 0;
    /* @casm pad=nop */ goto unit_cond;
  }
colony_loop_init:
  /* Evaluate nearby colonies using population, buildings, and nation threat. */
  colony_idx = 0;
  goto colony_cond;
discoverer_weight: /* Discoverer: 1/2 */
  tile_weight_num = 1;
weight_denominator_two:
  tile_weight_den = 2;
count_worked:
  {
    /* @casm form=sub-zero */ int16_t zero = 0;
    worked_tile_sum = zero;
    iter_idx = zero;
  }
  goto mask_byte_cond;
explorer_weight: /* Explorer: 3/4 */
  tile_weight_num = 3;
  tile_weight_den = 4;
  goto count_worked;
conquistador_weight: /* Conquistador: 1/1 */
  {
    int16_t one = 1;
    tile_weight_num = one;
    tile_weight_den = one;
  }
  /* @casm pad=nop */ goto count_worked;
governor_weight: /* Governor: 3/2 */
  tile_weight_num = 3;
  /* @casm pad=nop */ goto weight_denominator_two;
viceroy_weight: /* Viceroy: 2/1 */
  tile_weight_num = 2;
  tile_weight_den = 1;
  goto count_worked;
bit_next:
  /* @casm form=inc */ ++bit_idx;
bit_cond:
  if (bit_idx >= BITS_PER_BYTE) goto mask_byte_next;
  {
    int16_t mb = tile_mask_byte;
    if ((bit_mask & mb) != 0) {
      worked_tile_sum += tile_weight_num;
    }
  }
  bit_mask <<= 1;
  goto bit_next;
mask_byte_next:
  /* @casm form=inc */ ++iter_idx;
mask_byte_cond:
  if (iter_idx >= COLONY_BUILDING_MASK_BYTES) goto score_colony;
  {
    int16_t c_off = colony_idx * COLONY_STRIDE;
    int16_t bi = iter_idx;
    tile_mask_byte = ds_colony_tile_mask_get(bi + c_off);
  }
  bit_mask = 1;
  bit_idx = 0;
  /* @casm pad=nop */ goto bit_cond;
score_colony:
  {
    int16_t c_off = colony_idx * COLONY_STRIDE;
    int16_t pop = ds_colony_pop_get(c_off);
    colony_pop = pop;
    pop = clamp_max_i16(pop, OVL11_BASE_POP_CAP);
    base_pop = pop;
    pop -= colony_pop;
    pop = -pop;
    excess_pop = pop;
    int16_t avg = worked_tile_sum / tile_weight_den;
    worked_tile_sum = avg;
    avg -= OVL11_BUILDING_SCORE_BASELINE;
    avg >>= 2;
    pop_bonus += avg;
    int16_t acc = excess_pop << 1;
    /* @casm loc=cx */ int16_t half_pop = colony_pop >> 1;
    if (half_pop > village_limit) half_pop = village_limit;
    acc += half_pop;
    acc += base_pop;
    acc += pop_bonus;
    acc <<= 1;
    acc -= colony_dist;
    /* @casm form=dec */ --acc;
    /* @casm loc=cx */ int16_t denom = colony_dist + OVL11_DIST_DENOM_BIAS;
    colony_score = acc / denom;
  }
  {
    int16_t vc = village_continent;
    if (colony_continent != vc) {
      int16_t sc = colony_score;
      sc >>= 1;
      colony_score = sc;
    }
  }
  {
    /* @casm loc=si */ int16_t cn = colony_nation;
    int16_t thr = nation_threat[cn];
    colony_score += thr;
  }
  if (colony_nation == NATION_FRENCH) colony_score >>= 1;
  if (/* @casm form=or */ (get_nation_bit_flag(colony_nation, FATHER_BIT_POCAHONTAS)) != 0) {
    colony_score >>= 1;
  }
  {
    int16_t sc = colony_score;
    if (best_score < sc) {
      best_score = sc;
      best_colony_idx = colony_idx;
    }
  }
colony_next:
  /* @casm form=inc */ ++colony_idx;
colony_cond:
  {
    int16_t ci = colony_idx;
    /* @casm branch=near */ if ((int16_t)colony_count <= ci) goto finish_mission;
    int16_t c_off = ci * COLONY_STRIDE;
    int16_t dist = (calc_weighted_distance_a(
      village_x, village_y, ds_colony_x_get(c_off), ds_colony_y_get(c_off)));
    colony_dist = dist;
    if (dist > OVL11_MAX_COLONY_THREAT_DIST) goto colony_next;
    c_off = colony_idx * COLONY_STRIDE;
    int16_t cn = ds_colony_nation_get(c_off);
    colony_nation = cn;
    colony_continent = (find_colony_at_tile(
      ds_colony_x_get(c_off), ds_colony_y_get(c_off)));
  }
  pop_bonus = 0;
  {
    int16_t one = 1;
    tile_weight_num = one;
    tile_weight_den = one;
  }
  /* @casm branch=near */ if (colony_nation >= EUROPEAN_NATION_COUNT) goto count_worked;
  /* @casm branch=near */ if (ds_player_control_by_nation(colony_nation) != PLAYER_CONTROL_HUMAN) goto count_worked;
  {
    int16_t diff = difficulty;
    pop_bonus = diff;
    /* @casm branch=near */ if (/* @casm form=or */ diff == DIFFICULTY_DISCOVERER) goto discoverer_weight;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto explorer_weight;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto conquistador_weight;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto governor_weight;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto viceroy_weight;
    /* @casm pad=nop */ goto count_worked;
  }
finish_mission:
  /* Adjust the winning score for the existing mission and its expertise. */
  if (best_score <= 0) goto write_result;
  {
    int16_t c_off = best_colony_idx * COLONY_STRIDE;
    int16_t bn = ds_colony_nation_get(c_off);
    best_nation = bn;
    if (mission < 0) goto write_result;
    /* @casm loc=cx */ int16_t mn = (uint8_t)mission & NATION_INDEX_MASK;
    if (bn == mn) goto same_mission_nation;
  }
  if (((uint8_t)mission & VILLAGE_MISSION_EXPERT_FLAG) != 0) {
    best_score <<= 1;
    /* @casm pad=nop */ goto write_result;
  }
  {
    int16_t half = best_score >> 1;
    best_score += half;
    goto write_result;
  }
same_mission_nation:
  if (((uint8_t)mission & VILLAGE_MISSION_EXPERT_FLAG) != 0) {
    best_score >>= 1;
    /* @casm pad=nop */ goto write_result;
  }
  {
    int16_t quarter = best_score >> 2;
    best_score -= quarter;
  }
write_result:
  if (score_out != 0) {
    int16_t final_score = best_score;
    *score_out = final_score;
  }
  return best_nation;
}

/* @casm-func addr=0x07C2 seg=0x0000 size=300 cc=far-caller locals="int16_t score, int16_t distance, int16_t base_weight" label=ovl_11_thunk_0D78 */
int16_t village_trade_score(int16_t village, int16_t nation, int16_t x, int16_t y) {
  int16_t score;
  int16_t distance;
  int16_t base_weight;
  set_colony_by_route(village);
  distance = ds_cur_tribe_dist_a(x, y);
  if (nation < EUROPEAN_NATION_COUNT && ds_player_control_by_nation(nation) == PLAYER_CONTROL_HUMAN) {
    score = ds_cur_native_human_score(difficulty, OVL11_HUMAN_DIFF_BIAS, distance);
    base_weight = OVL11_TRADE_WEIGHT_HUMAN;
    /* @casm pad=nop */ goto adjust_relation;
  }
  score = ds_cur_native_ai_score(difficulty, distance, OVL11_AI_TRADE_SCORE_BIAS);
  base_weight = OVL11_TRADE_WEIGHT_AI;
adjust_relation:
  {
    int16_t penalty = (-((int16_t)ovl11_nation_counter[nation] - OVL11_NATION_COUNTER_BASELINE)) >> 1;
    penalty = clamp_nonneg_sub_i16(penalty);
    score -= penalty;
  }
  {
    int16_t res = (get_tile_resource_type(x, y));
    if ((/* @casm form=inc */ ++res) != 0) score <<= 1;
  }
  {
    score = clamp_min_i16(score, OVL11_MIN_TRADE_SCORE);
  }
  int16_t scaled = base_weight * score;
  score = scaled;
  if (nation < EUROPEAN_NATION_COUNT && ds_player_control_by_nation(nation) == PLAYER_CONTROL_HUMAN) {
    int16_t tier = (get_percent_tier(get_2d_table_word(current_colony_id, ovl11_active_nation_word)));
    /* @casm form=inc */ ++tier;
    scaled = tier * score;
    score = scaled;
  }
  if ((ds_cur_tribe_state_bx_get() & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    score += scaled >> 1;
  }
  if (/* @casm form=or */ (get_nation_bit_flag(nation, FATHER_BIT_PETER_MINUIT)) != 0) {
    score = 0;
  }
  score >>= 1;
  return score;
}

#ifdef __CASM__
/* @casm-thunk target=0x1a1f:0x0398 label=clear_missions_tail */
/* @casm-pad bytes=13 byte=0x00 */
#endif
