/* Mechanically extracted readable C89 source for ovl_11.c.
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* @casm-stub addr=0x08EE seg=0x0000 cc=far-caller */
extern void clear_missions_veneer(int16_t tribe_group, int16_t nation);
/* @casm-mem addr=0x5B1C */
extern int16_t ovl11_relation_words[];
/* @casm-mem addr=0x54F6 */
extern int16_t ovl11_village_relation_words[];
/* @casm-mem addr=0x59A0 */
extern uint8_t ovl11_tribe_policy_limit[];
/* @casm-mem addr=0x3144 */
extern struct Unit ovl11_unit_records[];
/* @casm-mem addr=0x5236 */
extern uint8_t ovl11_unit_type_weight[];
/* @casm-mem addr=0x9410 */
extern uint8_t ovl11_nation_counter[];
/* @casm-mem addr=0x087C */
extern uint8_t mission_notification_descriptor[];
/* @casm-mem addr=0x14C8 */
extern uint8_t ovl11_indianburn_key[];
/* @casm-mem addr=0x54EC */
extern uint8_t ovl11_village_x_by_offset[];
/* @casm-mem addr=0x54ED */
extern uint8_t ovl11_village_y_by_offset[];
/* @casm-mem addr=0x54EE */
extern uint8_t ovl11_village_nation_by_offset[];
/* @casm-mem addr=0x54F1 */
extern uint8_t ovl11_village_mission_by_offset[];
/* @casm-mem addr=0x5394 */
extern int16_t ovl11_active_nation_word;
/* @casm-mem addr=0x543F */
extern uint8_t ovl11_nation_ai_flag_by_offset[];
/* @casm-mem addr=0x8D4A */
extern uint8_t *ovl11_current_tribe_bytes;
/* @casm-mem addr=0x8D4E */
extern uint8_t *ovl11_current_group_bytes;
/* @casm-mem addr=0x00C8 */
extern int8_t ovl11_ring_dx[];
/* @casm-mem addr=0x00DE */
extern int8_t ovl11_ring_dy[];
/* @casm-mem addr=0x3146 */
extern uint8_t ovl11_unit_type_by_offset[];
/* @casm-mem addr=0x3147 */
extern uint8_t ovl11_unit_owner_by_offset[];
/* @casm-mem addr=0x5D46 */
extern uint8_t ovl11_colony_x_by_offset[];
/* @casm-mem addr=0x5D47 */
extern uint8_t ovl11_colony_y_by_offset[];
/* @casm-mem addr=0x5D60 */
extern uint8_t ovl11_colony_nation_by_offset[];
/* @casm-mem addr=0x5D65 */
extern int8_t ovl11_colony_pop_by_offset[];
/* @casm-mem addr=0x5DCA */
extern int8_t ovl11_colony_tile_mask_by_offset[];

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

enum Ovl11RecordOffset {
  OVL11_TRIBE_OFF_X = 0,
  OVL11_TRIBE_OFF_Y = 1,
  OVL11_TRIBE_OFF_STATE = 3,
  OVL11_GROUP_OFF_TERM_A = 2,
  OVL11_GROUP_OFF_TERM_B = 5
};

/* @casm-func addr=0x0000 seg=0x0000 size=145 cc=far-caller locals="int16_t changed, int16_t village_index" label=ovl_11_thunk_2398 pad-after=1 */
void clear_village_missions(int16_t tribe_group, int16_t nation) {
  int16_t changed;
  int16_t village_index;
  /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
  /* @casm loc=ax */ int16_t index;
  /* @casm loc=bx */ int16_t offset;
  /* @casm loc=al */ uint8_t village_nation;
  /* @casm loc=ax */ uint16_t mission_nation;
  changed = cleared;
  village_index = cleared;
  /* @casm branch=short */ goto check;
next_village:
  /* @casm form=imul */ offset = index * TRIBE_STRIDE;
  village_nation = ovl11_village_nation_by_offset[offset];
  village_nation -= (uint8_t)tribe_group;
  if (village_nation != TRIBE_ID_BASE) goto advance;
  mission_nation = (uint16_t)ovl11_village_mission_by_offset[offset] & NATION_INDEX_MASK;
  if (mission_nation != nation) goto advance;
  changed = 1;
  ovl11_village_mission_by_offset[offset] = VILLAGE_MISSION_NONE;
advance:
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
  if (nation >= EUROPEAN_NATION_COUNT) goto done;
  if (player_array[nation].control != PLAYER_CONTROL_HUMAN) goto done;
  turn_overlay_status_text((uint16_t)ovl11_indianburn_key, OVL11_STATUS_TEXT_FLAG);
done:
  return;
}

/* @casm-func addr=0x0092 seg=0x0000 size=95 cc=far-caller pad-after=1 */
void notify_and_clear_village_missions(uint8_t *dialog_file, int16_t tribe_group, int16_t nation) {
  /* @casm frame=bp-r ret=leave */
  /* @casm loc=ax */ int16_t group_type;
  /* @casm loc=bx */ uint8_t *section;
  /* @casm loc=ax */ uint8_t *file;
  /* @casm loc=dx */ uint16_t variant;
  if (nation >= EUROPEAN_NATION_COUNT) goto update_policy;
  if (player_array[nation].control != PLAYER_CONTROL_HUMAN) goto update_policy;
  if (dialog_file == 0) goto update_policy;
  group_type = tribe_group;
  group_type += TRIBE_ID_BASE;
  group_type = (/* @casm form=reset-sp */ get_type_value_a_cached(group_type));
  (/* @casm form=reset-sp */ report_tile_owner_value(OVL11_REPORT_SLOT_PRIMARY, group_type));
  /* @casm form=lea */ section = mission_notification_descriptor;
  file = dialog_file;
  /* @casm form=sub-zero */ variant = 0;
  advance_turn_inner_18B88(file, variant, section);
update_policy:
  (/* @casm form=reset-sp order=rtl */ colony_flag_and_clear(tribe_group + TRIBE_ID_BASE, nation, TRIBE_POLICY_FLAG_MISSION));
  (/* @casm form=far */ clear_missions_veneer(tribe_group, nation));
  return;
}

/* @casm-func addr=0x00F2 seg=0x0000 size=529 cc=far-caller save-regs=si locals="int16_t tribe_id_slot, int16_t old_tier, int16_t new_tier, uint8_t reserved_pad[84], int16_t old_relation, int16_t slot_5e, int16_t village_idx, int16_t new_relation, int16_t burn_chance" label=ovl_11_thunk_0D6C pad-after=1 */
void adjust_tribe_relation(int16_t tribe_group, int16_t nation, int16_t delta) {
  /* @casm frame=enter save=si ret=leave */
  int16_t tribe_id_slot;
  int16_t old_tier;
  int16_t new_tier;
  int16_t old_relation;
  int16_t village_idx;
  int16_t new_relation;
  int16_t burn_chance;
  /* @casm loc=ax */ int16_t clamped = (/* @casm form=far order=rtl */ clamp_value(/* @casm form=far */ get_2d_table_word(tribe_group, nation), TRIBE_RELATION_MIN, TRIBE_RELATION_LIMIT));
  old_relation = clamped;
  old_tier = (/* @casm form=far */ get_percent_tier(clamped));
  if (nation == NATION_FRENCH && delta > 0) delta >>= 1;
  if ((/* @casm form=or */ (/* @casm form=far */ get_nation_bit_flag(nation, FATHER_BIT_POCAHONTAS)) != 0) && delta > 0) delta >>= 1;
  {
    /* @casm loc=bx */ int16_t rel_off = /* @casm form=imul */ tribe_group * TRIBE_GROUP_WORDS;
    rel_off += nation;
    rel_off <<= 1;
    /* @casm loc=si */ int16_t saved_off = rel_off;
    /* @casm loc=ax */ int16_t updated = (/* @casm form=far order=rtl */ clamp_value(
      *(int16_t *)((uint8_t *)ovl11_relation_words + rel_off) + delta, TRIBE_RELATION_MIN, TRIBE_RELATION_LIMIT));
    new_relation = updated;
    *(int16_t *)((uint8_t *)ovl11_relation_words + saved_off) = updated;
    new_tier = (/* @casm form=far */ get_percent_tier(updated));
  }
  old_tier >>= 1;
  new_tier >>= 1;
  if (delta < 0) {
    /* @casm loc=ax */ int16_t tid = tribe_group + TRIBE_ID_BASE;
    /* @casm loc=si */ int16_t saved_tribe = tid;
    (/* @casm form=far order=rtl */ colony_flag_and_clear(tid, nation, TRIBE_POLICY_FLAG_WARNED));
    if (new_relation < TRIBE_RELATION_HOSTILE_THRESHOLD) {
      (/* @casm form=far */ colony_flag_and_clear(saved_tribe, nation, TRIBE_POLICY_FLAG_HOSTILE));
    }
  }
  if (new_relation < TRIBE_RELATION_LIMIT) goto check_bucket;
  if (((uint8_t)(/* @casm form=far order=rtl */ colony_flag_byte_get(tribe_group + TRIBE_ID_BASE, nation)) & TRIBE_POLICY_FLAG_MISSION) == 0) goto check_bucket;
  if (nation < EUROPEAN_NATION_COUNT && ovl11_nation_ai_flag_by_offset[/* @casm form=imul */ nation * PLAYER_STRIDE] == PLAYER_CONTROL_HUMAN) {
    /* @casm loc=ax */ int16_t diff = difficulty;
    burn_chance = diff;
    /* @casm branch=short pad=nop */ goto roll_burn;
  }
  burn_chance = OVL11_BURN_CHANCE_AI_DEFAULT;
roll_burn:
  {
    /* @casm loc=ax */ int16_t roll = (/* @casm form=far */ random_in_range(OVL11_BURN_ROLL_MIN, OVL11_BURN_ROLL_MAX));
    /* @casm loc=cx */ int16_t threshold = burn_chance;
    /* @casm form=inc */ ++threshold;
    /* @casm branch=near */ if (roll > threshold) goto done;
    (/* @casm form=far */ clear_missions_veneer(tribe_group, nation));
    return;
  }
check_bucket:
  {
    /* @casm loc=ax */ int16_t old_val = old_relation;
    /* @casm loc=cx */ int16_t neg_five = TRIBE_RELATION_BUCKET_DIVISOR;
    /* @casm loc=dx */ int16_t old_bucket = old_val / neg_five;
    /* @casm loc=ax */ int16_t capped = new_relation;
    capped = clamp_max_i16(capped, TRIBE_RELATION_MAX);
    /* @casm loc=bx */ int16_t saved_bucket = old_bucket;
    /* @casm branch=near */ if (capped / neg_five == saved_bucket) goto done;
  }
  (/* @casm form=far */ report_tile_owner_value(OVL11_REPORT_SLOT_PRIMARY, /* @casm form=far */ get_type_value_b_cached(nation)));
  (/* @casm form=far */ report_tile_owner_value(OVL11_REPORT_SLOT_SECONDARY, /* @casm form=far */ get_type_value_b_cached(tribe_group + TRIBE_ID_BASE)));
  /* @casm branch=near */ if (delta >= 0) goto done;
  {
    /* @casm loc=ax */ int16_t tid = tribe_group + TRIBE_ID_BASE;
    tribe_id_slot = tid;
  }
  village_idx = 0;
  /* @casm branch=short pad=nop */ goto loop_check;
clamp_village:
  {
    /* @casm loc=bx */ int16_t entry_off;
    /* @casm loc=ax */ int16_t rel_val;
    if (new_tier != 0) goto clamp_high;
    /* Byte offset (village_idx * 9 + nation) * 2 into village relation table. */
    entry_off = village_idx;
    rel_val = entry_off;
    entry_off <<= 3;
    entry_off += rel_val;
    entry_off += nation;
    entry_off <<= 1;
    rel_val = *(int16_t *)((uint8_t *)ovl11_village_relation_words + entry_off);
    if (rel_val <= TRIBE_VILLAGE_REL_LOW_CAP) goto store_village_rel;
    rel_val = TRIBE_VILLAGE_REL_LOW_CAP;
    /* @casm branch=short pad=nop */ goto store_village_rel;
  clamp_high:
    entry_off = village_idx;
    rel_val = entry_off;
    entry_off <<= 3;
    entry_off += rel_val;
    entry_off += nation;
    entry_off <<= 1;
    rel_val = *(int16_t *)((uint8_t *)ovl11_village_relation_words + entry_off);
    rel_val = clamp_max_i16(rel_val, TRIBE_VILLAGE_REL_HIGH_CAP);
  store_village_rel:
    *(int16_t *)((uint8_t *)ovl11_village_relation_words + entry_off) = rel_val;
  }
next_village:
  /* @casm form=inc */ ++village_idx;
loop_check:
  {
    /* @casm loc=ax */ int16_t idx = village_idx;
    if ((int16_t)tribe_count <= idx) goto done;
    /* @casm loc=bx */ int16_t v_off = /* @casm form=imul */ idx * TRIBE_STRIDE;
    /* @casm loc=al */ uint8_t expected_tribe = (uint8_t)tribe_id_slot;
    if (/* @casm form=dir-rm */ ovl11_village_nation_by_offset[v_off] != expected_tribe) goto next_village;
    if (old_tier - new_tier <= 1) goto clamp_village;
    /* @casm loc=bx */ int16_t zero_off = village_idx;
    /* @casm loc=ax */ int16_t tmp = zero_off;
    zero_off <<= 3;
    zero_off += tmp;
    zero_off += nation;
    zero_off <<= 1;
    *(int16_t *)((uint8_t *)ovl11_village_relation_words + zero_off) = 0;
    /* @casm branch=short pad=nop */ goto next_village;
  }
done:
  return;
}

/* @casm-func addr=0x0304 seg=0x0000 size=81 cc=far-caller locals="int16_t index, int16_t result" label=ovl_11_thunk_09F0 pad-after=1 */
int16_t find_tribe_at_occupied_tile(int16_t x, int16_t y) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t index;
  /* @casm loc=stack */ int16_t result = OVL11_INDEX_NONE;
  /* @casm loc=ax */ int16_t current;
  /* @casm loc=bx */ uint16_t offset;
  /* @casm loc=cl */ uint8_t tile_coord;
  current = get_european_at_tile(x, y);
  if (/* @casm form=or */ current < 0) goto done;
  index = 0;
  /* @casm branch=short */ goto test_result;
scan:
  current = index;
  if (/* @casm form=dir-rm */ (int16_t)tribe_count <= current) goto done;
  offset = /* @casm form=imul */ (uint16_t)current * TRIBE_STRIDE;
  tile_coord = (uint8_t)x;
  if (/* @casm form=dir-rm */ ovl11_village_x_by_offset[offset] != tile_coord) goto next;
  tile_coord = (uint8_t)y;
  if (/* @casm form=dir-rm */ ovl11_village_y_by_offset[offset] != tile_coord) goto next;
  result = current;
next:
  /* @casm form=inc */ ++index;
test_result:
  if (result < 0) goto scan;
done:
  return result;
}

/* @casm-func addr=0x0356 seg=0x0000 size=162 cc=far-caller locals="int16_t best_distance, int16_t slot_04, int16_t index, int16_t slot_08, int16_t best" label=ovl_11_thunk_0D84 */
int16_t find_nearest_tribe(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t best_distance;
  /* @casm loc=stack */ int16_t slot_04; /* unused original frame word */
  /* @casm loc=stack */ int16_t index;
  /* @casm loc=stack */ int16_t slot_08; /* unused original frame word */
  /* @casm loc=stack */ int16_t best;
  /* @casm loc=ax */ int16_t current;
  /* @casm loc=bx */ uint16_t offset;
  /* @casm loc=al */ uint8_t requested_nation;
  /* @casm loc=cx */ int16_t candidate;
  best = OVL11_INDEX_NONE;
  best_distance = OVL11_MAX_SEARCH_DIST;
  index = 0;
  /* @casm branch=short pad=nop */ goto test_index;
scan:
  if (nation_filter < 0) goto check_colony;
  offset = /* @casm form=imul */ (uint16_t)current * TRIBE_STRIDE;
  requested_nation = (uint8_t)nation_filter;
  if (/* @casm form=dir-rm */ ovl11_village_nation_by_offset[offset] != requested_nation) goto next;
check_colony:
  if (colony_filter < 0) goto compare_distance;
  current = (/* @casm order=rtl */ find_colony_at_tile(tribe_array[index].x, (/* @casm form=cache-index */ tribe_array[index]).y));
  if (current != colony_filter) goto next;
compare_distance:
  current = (/* @casm order=rtl */ weighted_distance_components(-(tribe_array[index].x - x), -((/* @casm form=cache-index */ tribe_array[index]).y - y)));
  if (current > best_distance) goto next;
  candidate = index;
  best = candidate;
  best_distance = current;
next:
  /* @casm form=inc */ ++index;
test_index:
  current = index;
  if (/* @casm form=dir-rm */ (int16_t)tribe_count > current) goto scan;
  current = best_distance;
  nearest_colony_distance = current;
  if (best < 0) goto done;
  set_colony_by_route(best);
done:
  return best;
}

/* @casm-func addr=0x03F8 seg=0x0000 size=969 cc=far-caller save-regs=si locals="int16_t base_pop, int16_t unit_nation, int16_t scan_x, int16_t excess_pop, int16_t tile_weight_num, int16_t mission, int16_t scan_y, int16_t village_continent, int16_t worked_tile_sum, int16_t colony_dist, int16_t colony_score, int16_t nation_threat[4], int16_t ring_idx, int16_t colony_continent, int16_t tile_threat, int16_t pop_bonus, int16_t village_limit, int16_t village_x, int16_t village_y, int16_t iter_idx, int16_t best_colony_idx, int16_t bit_mask, int16_t tile_mask_byte, int16_t unit_idx, int16_t best_nation, int16_t colony_nation, int16_t tile_weight_den, int16_t colony_idx, int16_t best_score, int16_t colony_pop, int16_t bit_idx, int16_t pad_46, int16_t pad_48" label=ovl_11_thunk_0316 pad-after=1 */
int16_t score_nearby_nations(int16_t village, int16_t *score_out) {
  /* @casm frame=enter save=si ret=leave */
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
    /* @casm loc=ax */ int16_t neg_one = OVL11_INDEX_NONE;
    best_nation = neg_one;
    best_colony_idx = neg_one;
  }
  {
    /* @casm loc=bx */ int16_t v_off = /* @casm form=imul */ village * TRIBE_STRIDE;
    /* @casm loc=ax */ int16_t vx = ovl11_village_x_by_offset[v_off];
    village_x = vx;
    /* @casm loc=cx */ int16_t vy = ovl11_village_y_by_offset[v_off];
    village_y = vy;
    village_continent = (/* @casm form=far */ find_colony_at_tile(vx, vy));
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    colony_score = zero;
    best_score = zero;
    iter_idx = zero;
  }
  /* @casm branch=short */ goto init_threat_cond;
init_threat_body:
  {
    /* @casm loc=si */ int16_t ti = iter_idx;
    nation_threat[ti] = 0;
  }
  /* @casm form=inc */ ++iter_idx;
init_threat_cond:
  if (iter_idx < EUROPEAN_NATION_COUNT) goto init_threat_body;
  {
    /* @casm loc=bx */ int16_t v_off = /* @casm form=imul */ village * TRIBE_STRIDE;
    /* @casm loc=ax */ int16_t v_tribe = ovl11_village_nation_by_offset[v_off];
    /* @casm loc=si */ int16_t g_off = /* @casm form=imul */ v_tribe * TRIBE_GROUP_STRIDE;
    /* @casm loc=ax */ int16_t lim = ovl11_tribe_policy_limit[g_off];
    village_limit = lim;
    /* @casm loc=ax */ int16_t m = (int8_t)ovl11_village_mission_by_offset[v_off];
    mission = m;
  }
  ring_idx = 0;
  /* @casm branch=near pad=nop */ goto ring_cond;
unit_loop:
  {
    /* @casm loc=bx */ int16_t u_off = /* @casm form=imul */ unit_idx * UNIT_STRIDE;
    if (ovl11_unit_type_by_offset[u_off] < UNIT_TYPE_SHIP_MIN) goto unit_weight;
    if (ovl11_unit_type_by_offset[u_off] <= UNIT_TYPE_ARTILLERY) goto unit_next;
  }
unit_weight:
  {
    /* @casm loc=bx */ int16_t u_off = /* @casm form=imul */ unit_idx * UNIT_STRIDE;
    /* @casm loc=bx */ int16_t ut = ovl11_unit_type_by_offset[u_off];
    /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
    /* @casm loc=ax */ int16_t ut_copy = ut;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    ut += ut_copy;
    ut <<= 1;
    if (ovl11_unit_type_weight[ut] <= OVL11_UNIT_NONCOMBAT_WEIGHT) goto unit_next;
    /* @casm loc=ax */ int16_t w = ovl11_unit_type_weight[ut];
    tile_threat += w;
  }
unit_next:
  unit_idx = (/* @casm form=far */ get_unit_next_link(unit_idx));
unit_cond:
  if (unit_idx >= 0) goto unit_loop;
  if (/* @casm form=or */ (/* @casm form=far */ get_tribe_at_tile(scan_x, scan_y)) >= 0) {
    tile_threat >>= 1;
  }
  {
    /* @casm loc=bx */ int16_t ri = ring_idx;
    /* @casm loc=ax */ int16_t abs_d;
    if (ovl11_ring_dx[ri] > 0) {
      abs_d = ovl11_ring_dx[ri];
      /* @casm branch=short pad=nop */ goto check_dx;
    }
    {
      /* @casm loc=al */ int8_t inv = ~ovl11_ring_dx[ri];
      abs_d = inv;
      /* @casm form=inc */ ++abs_d;
    }
  check_dx:
    if (abs_d > OVL11_ADJACENT_RING_RADIUS) goto halve_threat;
    if (ovl11_ring_dy[ri] > 0) {
      abs_d = ovl11_ring_dy[ri];
      /* @casm branch=short pad=nop */ goto check_dy;
    }
    {
      /* @casm loc=al */ int8_t inv = ~ovl11_ring_dy[ri];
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
    /* @casm loc=ax */ int16_t thr = tile_threat;
    /* @casm loc=si */ int16_t un = unit_nation;
    nation_threat[un] += thr;
  }
ring_next:
  /* @casm form=inc */ ++ring_idx;
ring_cond:
  if (ring_idx >= COLONY_RING_TILE_COUNT) goto colony_loop_init;
  {
    /* @casm loc=bx */ int16_t ri = ring_idx;
    if (/* @casm form=or */ (/* @casm form=far order=rtl */ check_bounds_2d(
          scan_x = (int16_t)ovl11_ring_dx[ri] + village_x,
          scan_y = (int16_t)ovl11_ring_dy[ri] + village_y)) == 0) goto ring_next;
  }
  if (/* @casm form=or */ (/* @casm form=far */ check_tile_is_ocean(scan_x, scan_y)) != 0) goto ring_next;
  {
    /* @casm loc=ax */ int16_t u = (/* @casm form=far */ find_unit_at_tile(scan_x, scan_y));
    unit_idx = u;
    if (/* @casm form=or */ u < 0) goto ring_next;
    /* @casm loc=bx */ int16_t u_off = /* @casm form=imul */ u * UNIT_STRIDE;
    /* @casm loc=ax */ int16_t owner = ovl11_unit_owner_by_offset[u_off] & NATION_INDEX_MASK;
    unit_nation = owner;
    if (owner >= EUROPEAN_NATION_COUNT) goto ring_next;
    tile_threat = 0;
    /* @casm branch=near pad=nop */ goto unit_cond;
  }
colony_loop_init:
  colony_idx = 0;
  /* @casm branch=near */ goto colony_cond;
diff_0: /* Discoverer: 1/2 */
  tile_weight_num = 1;
diff_3_tail:
  tile_weight_den = 2;
count_worked:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    worked_tile_sum = zero;
    iter_idx = zero;
  }
  /* @casm branch=short */ goto mask_byte_cond;
diff_1: /* Explorer: 3/4 */
  tile_weight_num = 3;
  tile_weight_den = 4;
  /* @casm branch=short */ goto count_worked;
diff_2: /* Conquistador: 1/1 */
  {
    /* @casm loc=ax */ int16_t one = 1;
    tile_weight_num = one;
    tile_weight_den = one;
  }
  /* @casm branch=short pad=nop */ goto count_worked;
diff_3: /* Governor: 3/2 */
  tile_weight_num = 3;
  /* @casm branch=short pad=nop */ goto diff_3_tail;
diff_4: /* Viceroy: 2/1 */
  tile_weight_num = 2;
  tile_weight_den = 1;
  /* @casm branch=short */ goto count_worked;
bit_next:
  /* @casm form=inc */ ++bit_idx;
bit_cond:
  if (bit_idx >= BITS_PER_BYTE) goto mask_byte_next;
  {
    /* @casm loc=ax */ int16_t mb = tile_mask_byte;
    if ((bit_mask & mb) != 0) {
      /* @casm loc=ax */ int16_t w = tile_weight_num;
      worked_tile_sum += w;
    }
  }
  bit_mask <<= 1;
  /* @casm branch=short */ goto bit_next;
mask_byte_next:
  /* @casm form=inc */ ++iter_idx;
mask_byte_cond:
  if (iter_idx >= COLONY_BUILDING_MASK_BYTES) goto score_colony;
  {
    /* @casm loc=si */ int16_t c_off = /* @casm form=imul */ colony_idx * COLONY_STRIDE;
    /* @casm loc=bx */ int16_t bi = iter_idx;
    tile_mask_byte = ovl11_colony_tile_mask_by_offset[bi + c_off];
  }
  bit_mask = 1;
  bit_idx = 0;
  /* @casm branch=short pad=nop */ goto bit_cond;
score_colony:
  {
    /* @casm loc=bx */ int16_t c_off = /* @casm form=imul */ colony_idx * COLONY_STRIDE;
    /* @casm loc=ax */ int16_t pop = ovl11_colony_pop_by_offset[c_off];
    colony_pop = pop;
    pop = clamp_max_i16(pop, OVL11_BASE_POP_CAP);
    base_pop = pop;
    pop -= colony_pop;
    pop = -pop;
    excess_pop = pop;
    /* @casm loc=ax */ int16_t avg = worked_tile_sum / tile_weight_den;
    worked_tile_sum = avg;
    avg -= OVL11_BUILDING_SCORE_BASELINE;
    avg >>= 2;
    pop_bonus += avg;
    /* @casm loc=ax */ int16_t acc = excess_pop << 1;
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
    /* @casm loc=ax */ int16_t vc = village_continent;
    if (/* @casm form=dir-rm */ colony_continent != vc) {
      /* @casm loc=ax */ int16_t sc = colony_score;
      sc >>= 1;
      colony_score = sc;
    }
  }
  {
    /* @casm loc=si */ int16_t cn = colony_nation;
    /* @casm loc=ax */ int16_t thr = nation_threat[cn];
    colony_score += thr;
  }
  if (colony_nation == NATION_FRENCH) colony_score >>= 1;
  if (/* @casm form=or */ (/* @casm form=far */ get_nation_bit_flag(colony_nation, FATHER_BIT_POCAHONTAS)) != 0) {
    colony_score >>= 1;
  }
  {
    /* @casm loc=ax */ int16_t sc = colony_score;
    if (/* @casm form=dir-rm */ best_score < sc) {
      best_score = sc;
      /* @casm loc=ax */ int16_t ci = colony_idx;
      best_colony_idx = ci;
    }
  }
colony_next:
  /* @casm form=inc */ ++colony_idx;
colony_cond:
  {
    /* @casm loc=ax */ int16_t ci = colony_idx;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ (int16_t)colony_count <= ci) goto finish_mission;
    /* @casm loc=bx */ int16_t c_off = /* @casm form=imul */ ci * COLONY_STRIDE;
    /* @casm loc=ax */ int16_t dist = (/* @casm form=far order=rtl */ calc_weighted_distance_a(
      village_x, village_y, ovl11_colony_x_by_offset[c_off], ovl11_colony_y_by_offset[c_off]));
    colony_dist = dist;
    if (dist > OVL11_MAX_COLONY_THREAT_DIST) goto colony_next;
    c_off = /* @casm form=imul */ colony_idx * COLONY_STRIDE;
    /* @casm loc=ax */ int16_t cn = ovl11_colony_nation_by_offset[c_off];
    colony_nation = cn;
    colony_continent = (/* @casm form=far order=rtl */ find_colony_at_tile(
      ovl11_colony_x_by_offset[c_off], ovl11_colony_y_by_offset[c_off]));
  }
  pop_bonus = 0;
  {
    /* @casm loc=ax */ int16_t one = 1;
    tile_weight_num = one;
    tile_weight_den = one;
  }
  /* @casm branch=near */ if (colony_nation >= EUROPEAN_NATION_COUNT) goto count_worked;
  /* @casm branch=near */ if (ovl11_nation_ai_flag_by_offset[/* @casm form=imul */ colony_nation * PLAYER_STRIDE] != PLAYER_CONTROL_HUMAN) goto count_worked;
  {
    /* @casm loc=ax */ int16_t diff = difficulty;
    pop_bonus = diff;
    /* @casm branch=near */ if (/* @casm form=or */ diff == DIFFICULTY_DISCOVERER) goto diff_0;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto diff_1;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto diff_2;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto diff_3;
    /* @casm branch=near */ if ((/* @casm form=dec */ --diff) == 0) goto diff_4;
    /* @casm branch=near pad=nop */ goto count_worked;
  }
finish_mission:
  if (best_score <= 0) goto write_result;
  {
    /* @casm loc=bx */ int16_t c_off = /* @casm form=imul */ best_colony_idx * COLONY_STRIDE;
    /* @casm loc=ax */ int16_t bn = ovl11_colony_nation_by_offset[c_off];
    best_nation = bn;
    if (mission < 0) goto write_result;
    /* @casm loc=cx */ int16_t mn = (uint8_t)mission & NATION_INDEX_MASK;
    if (bn == mn) goto same_mission_nation;
  }
  if (/* @casm form=test */ ((uint8_t)mission & VILLAGE_MISSION_EXPERT_FLAG) != 0) {
    best_score <<= 1;
    /* @casm branch=short pad=nop */ goto write_result;
  }
  {
    /* @casm loc=ax */ int16_t half = best_score >> 1;
    best_score += half;
    /* @casm branch=short */ goto write_result;
  }
same_mission_nation:
  if (/* @casm form=test */ ((uint8_t)mission & VILLAGE_MISSION_EXPERT_FLAG) != 0) {
    best_score >>= 1;
    /* @casm branch=short pad=nop */ goto write_result;
  }
  {
    /* @casm loc=ax */ int16_t quarter = best_score >> 2;
    best_score -= quarter;
  }
write_result:
  if (score_out != 0) {
    /* @casm loc=ax */ int16_t final_score = best_score;
    *score_out = final_score;
  }
  return best_nation;
}

/* @casm-func addr=0x07C2 seg=0x0000 size=300 cc=far-caller locals="int16_t score, int16_t distance, int16_t base_weight" label=ovl_11_thunk_0D78 */
int16_t village_trade_score(int16_t village, int16_t nation, int16_t x, int16_t y) {
  /* @casm frame=enter ret=leave */
  int16_t score;
  int16_t distance;
  int16_t base_weight;
  (/* @casm form=far */ set_colony_by_route(village));
  /* @casm loc=bx */ uint8_t *tribe = ovl11_current_tribe_bytes;
  distance = (/* @casm form=far order=rtl */ calc_weighted_distance_a(x, y, tribe[OVL11_TRIBE_OFF_X], tribe[OVL11_TRIBE_OFF_Y]));
  if (nation < EUROPEAN_NATION_COUNT && ovl11_nation_ai_flag_by_offset[/* @casm form=imul */ nation * PLAYER_STRIDE] == PLAYER_CONTROL_HUMAN) {
    /* @casm loc=ax */ int16_t val = (((int16_t)difficulty + OVL11_HUMAN_DIFF_BIAS) << 1);
    /* @casm loc=bx */ uint8_t *group = ovl11_current_group_bytes;
    /* @casm loc=cx */ int16_t term = group[OVL11_GROUP_OFF_TERM_A];
    val += term;
    term = group[OVL11_GROUP_OFF_TERM_B];
    val += term;
    val -= distance;
    score = val;
    base_weight = OVL11_TRADE_WEIGHT_HUMAN;
    /* @casm branch=short pad=nop */ goto adjust_relation;
  }
  {
    /* @casm loc=bx */ uint8_t *group = ovl11_current_group_bytes;
    /* @casm loc=ax */ int16_t val = group[OVL11_GROUP_OFF_TERM_A];
    /* @casm loc=cx */ int16_t term = group[OVL11_GROUP_OFF_TERM_B];
    val += term;
    term = difficulty;
    val -= term;
    val -= distance;
    val += OVL11_AI_TRADE_SCORE_BIAS;
    score = val;
    base_weight = OVL11_TRADE_WEIGHT_AI;
  }
adjust_relation:
  {
    /* @casm loc=ax */ int16_t penalty = (-((int16_t)ovl11_nation_counter[nation] - OVL11_NATION_COUNTER_BASELINE)) >> 1;
    penalty = clamp_nonneg_sub_i16(penalty);
    score -= penalty;
  }
  {
    /* @casm loc=ax */ int16_t res = (/* @casm form=far */ get_tile_resource_type(x, y));
    if ((/* @casm form=inc */ ++res) != 0) score <<= 1;
  }
  {
    /* @casm loc=ax */ int16_t clamped = score;
    clamped = clamp_min_i16(clamped, OVL11_MIN_TRADE_SCORE);
    score = clamped;
  }
  /* @casm loc=ax */ int16_t scaled = base_weight * score;
  score = scaled;
  if (nation < EUROPEAN_NATION_COUNT && ovl11_nation_ai_flag_by_offset[/* @casm form=imul */ nation * PLAYER_STRIDE] == PLAYER_CONTROL_HUMAN) {
    /* @casm loc=ax */ int16_t tier = (/* @casm form=far */ get_percent_tier(/* @casm form=far */ get_2d_table_word(current_colony_id, ovl11_active_nation_word)));
    /* @casm form=inc */ ++tier;
    scaled = tier * score;
    score = scaled;
  }
  /* @casm loc=bx */ uint8_t *tribe_end = ovl11_current_tribe_bytes;
  if ((tribe_end[OVL11_TRIBE_OFF_STATE] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    score += scaled >> 1;
  }
  if (/* @casm form=or */ (/* @casm form=far */ get_nation_bit_flag(nation, FATHER_BIT_PETER_MINUIT)) != 0) {
    score = 0;
  }
  score >>= 1;
  return score;
}
