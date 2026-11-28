/* Readable standalone C89 source for ovl_07.c (unit movement & transport).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

enum Ovl07Const {
  OVL07_MOVE_COST_PER_POINT = 3,
  OVL07_MOVE_COST_FAST = 1,
  OVL07_NATION_RELATION_STRIDE = 316,
  OVL07_NATION_MOVEMENT_STRIDE = 19,
  OVL07_CARGO_UNLOADABLE_WEIGHT = 99,
  OVL07_VISIBILITY_BIT_BASE = 16,
  OVL07_ORDER_NONE = 0,
  OVL07_ORDER_SENTRY = 1,
  OVL07_ORDER_SAIL_A = 2,
  OVL07_ORDER_SAIL_B = 3,
  OVL07_STATUS_BLOCKED = 1,
  OVL07_STATUS_DISEMBARK = 2,
  OVL07_STATUS_DISEMBARK_RIVER = 3,
  OVL07_STATUS_EDGE_EUROPE = 4,
  OVL07_STATUS_HIGH_SEAS = 5,
  OVL07_STATUS_REVEAL = 6,
  OVL07_STATUS_COLONY_BLOCK = 7,
  OVL07_STATUS_COASTAL_BLOCK = 8,
  OVL07_STATUS_NATIVE_LANDING = 9,
  OVL07_ANIM_FLAGS_OWN = 192,
  OVL07_ANIM_FLAGS_FOREIGN = 224,
  OVL07_REL_FLAG_WAR = 2,
  OVL07_REL_FLAG_HOSTILE = 8,
  OVL07_REL_FLAG_PRIVATEER = 128,
  OVL07_REL_FLAG_CLEAR_BIT0 = 254,
  OVL07_COLONY_FLAG_PEACE = 64,
  OVL07_COLONY_TREASURE_FLAG = 64,
  OVL07_GAME_OPT_PEACE = 1,
  OVL07_GAME_OPT_AUTO_REPORT = 128,
  OVL07_MOVE_OPT_SHOW_FOREIGN = 64,
  OVL07_MOVE_OPT_SHOW_NATIVE = 128,
  OVL07_EXPLORE_LANDFALL_BIT = 128,
  OVL07_AI_RETRY_LIMIT = 20,
  OVL07_SOUND_WAGON_ARRIVE = 82,
  OVL07_MUSIC_WAR = 4,
  OVL07_NATION_TREASURE_BIT = 10,
  OVL07_DIALOG_CONFIRM = 2,
  OVL07_DIALOG_SAIL_EUROPE = 1,
  OVL07_REDRAW_RADIUS = 3,
  OVL07_REDRAW_SPAN = 7,
  OVL07_BLOCKED_REDRAW_SPAN = 5,
  OVL07_OFFSET_DELTA_X = 180,
  OVL07_OFFSET_DELTA_Y = 190,
  OVL07_OFFMAP_COORD = 255,
  OVL07_SPECIAL_FIELD_06 = 255,
  OVL07_SPECIAL_FIELD_07 = 45
};

/* Word-sized nation indices and shared movement/creation state in DS. */
/* @casm-mem addr=0x5394 */
extern int16_t active_nation_word;
/* @casm-mem addr=0x5396 */
extern int16_t view_nation_word;
/* @casm-mem addr=0x5398 */
extern uint8_t human_nation_byte;
/* @casm-mem addr=0x5372 */
extern uint16_t creation_counter;
/* @casm-mem addr=0x5374 */
extern uint8_t creation_kind_byte;
/* @casm-mem addr=0x5376 */
extern uint8_t creation_state_76;
/* @casm-mem addr=0x5377 */
extern uint8_t creation_owner_byte;
/* @casm-mem addr=0x5378 */
extern uint8_t creation_owner_copy;
/* @casm-mem addr=0x5379 */
extern uint8_t creation_state_79;
/* @casm-mem addr=0x537B */
extern uint8_t creation_enabled;
/* @casm-mem addr=0x537D */
extern uint8_t creation_state_7d;
/* @casm-mem addr=0x9E4E */
extern uint16_t movement_status;
/* @casm-mem addr=0x9E50 */
extern int16_t blocking_unit;
/* @casm-mem addr=0x53A2 */
extern uint16_t movement_display_default;

/* Movement, terrain, nation, and unit table views in DS. */
/* @casm-mem addr=0x2F76 */
extern uint8_t movement_terrain_cost[];
/* @casm-mem addr=0x883C */
extern uint8_t movement_relation_flags[];
/* @casm-mem addr=0x8848 */
extern uint8_t movement_relation_aux[];
/* @casm-mem addr=0x941C */
extern uint16_t nation_comparison_word[];
/* @casm-mem addr=0x925B */
extern uint8_t nation_movement_byte[];
/* @casm-mem addr=0x5230 */
extern uint8_t unit_type_name_bytes[];
/* @casm-mem addr=0x5236 */
extern uint8_t unit_type_attack_by_offset[];
/* @casm-mem addr=0x5237 */
extern uint8_t transport_capacity_by_offset[];
/* @casm-mem addr=0x5238 */
extern uint8_t unit_cargo_weight[];
/* @casm-mem addr=0x83A6 */
extern uint16_t movement_random_seed;
/* @casm-mem addr=0x5383 */
extern uint8_t movement_option_byte;
/* @casm-mem addr=0x5387 */
extern uint8_t movement_option_87;
/* @casm-mem addr=0x543E */
extern uint8_t player_exploration_flags[];
/* @casm-mem addr=0x543F */
extern uint8_t movement_control_by_offset[];
/* @casm-mem addr=0x5D48 */
extern uint8_t colony_name_by_offset[];
/* @casm-mem addr=0x5D62 */
extern uint8_t colony_treasure_flags_by_offset[];
/* @casm-mem addr=0x8D52 */
extern uint16_t current_tribe_index;
/* @casm-mem addr=0x087C */
extern uint8_t game_dialog_section[];
/* @casm-mem addr=0x13A0 */
extern uint8_t movement_message_13a0[];
/* @casm-mem addr=0x13AD */
extern uint8_t attack_native_dialog_key[];
/* @casm-mem addr=0x13BA */
extern uint8_t attack_euro_dialog_key[];
/* @casm-mem addr=0x13C5 */
extern uint8_t sneak_attack_key[];
/* @casm-mem addr=0x13CB */
extern uint8_t war_human_dialog_key[];
/* @casm-mem addr=0x13D7 */
extern uint8_t war_ai_dialog_key[];
/* @casm-mem addr=0x13E2 */
extern uint8_t move_blocked_key[];
/* @casm-mem addr=0x13EA */
extern uint8_t disembark_dialog_key[];
/* @casm-mem addr=0x13F3 */
extern uint8_t disembark_river_dialog_key[];
/* @casm-mem addr=0x13FD */
extern uint8_t movement_message_13fd[];
/* @casm-mem addr=0x140C */
extern uint8_t sail_europe_dialog_key[];
/* @casm-mem addr=0x1415 */
extern uint8_t colony_block_dialog_key[];
/* @casm-mem addr=0x1420 */
extern uint8_t coastal_block_dialog_key[];
/* @casm-mem addr=0x1429 */
extern uint8_t native_landing_dialog_key[];
/* @casm-mem addr=0x2EBA */
extern uint16_t arrival_name_2eba;
/* @casm-mem addr=0x2DCA */
extern uint16_t arrival_name_2dca;

/* Unit field tables indexed by byte offset (unit_index * UNIT_STRIDE). */
/* @casm-mem addr=0x3144 */
extern struct Unit ovl07_unit_records[];
/* @casm-mem addr=0x3144 */
extern uint8_t unit_x_by_offset[];
/* @casm-mem addr=0x3145 */
extern uint8_t unit_y_by_offset[];
/* @casm-mem addr=0x3146 */
extern uint8_t transport_type_by_offset[];
/* @casm-mem addr=0x3147 */
extern uint8_t unit_owner_by_offset[];
/* @casm-mem addr=0x3149 */
extern uint8_t unit_moves_by_offset[];
/* @casm-mem addr=0x314A */
extern uint8_t unit_creation_field_06[];
/* @casm-mem addr=0x314B */
extern uint8_t unit_creation_field_07[];
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_by_offset[];
/* @casm-mem addr=0x3150 */
extern uint8_t transport_holds_by_offset[];
/* @casm-mem addr=0x315A */
extern uint8_t unit_cycle_by_offset[];

/* Count-indexed view of the last allocated unit: UnitBeforeCount[n] is Unit[n - 1]. */
struct UnitBeforeCount {
  uint8_t pad_00[2];
  uint8_t type;
  uint8_t pad_03[25];
};
/* @casm-mem addr=0x3128 */
extern struct UnitBeforeCount UnitBeforeCount[];

/* Resident and same-overlay dispatch stubs. */
/* @casm-stub addr=0x1a1f:0x16c cc=far-caller */
extern int16_t dispatch_ovl12_visit_native_village(int16_t unit_index, int16_t arg_2, int16_t arg_3);
/* @casm-stub addr=0x181f:0x9f0 cc=far-caller */
extern int16_t dispatch_find_tribe_at_occupied_tile(int16_t x, int16_t y);
/* @casm-stub addr=0x181f:0x652 cc=far-caller */
extern int16_t dispatch_run_dialog_with_secondary_context(uint8_t *text_offset, int16_t context);
/* @casm-stub addr=0x191f:0xa14 cc=far-caller */
extern void dispatch_ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
/* @casm-stub addr=0x1a1f:0x178 cc=far-caller */
extern void dispatch_resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);
/* @casm-stub addr=0x1a1f:0x192 cc=far-caller */
extern void dispatch_process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
/* @casm-stub addr=0x1a1f:0x186 cc=far-caller */
extern void dispatch_ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
/* @casm-stub addr=0x1a1f:0x142 cc=far-caller */
extern void dispatch_execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y);
/* @casm-stub addr=0x181f:0xf6c cc=far-caller */
extern void dispatch_ovl01_show_landfall_message(void);
/* @casm-stub addr=0x1a1f:0x15e cc=far-caller */
extern int16_t dispatch_colony_entry(int16_t unit, int16_t colony);
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void seed_movement_random(uint16_t seed);
/* @casm-stub addr=0x181F:0x0074 cc=far-caller */
extern int16_t dispatch_unit_info_append_text(uint16_t text_id);
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t dispatch_text_menu(uint8_t *section, uint8_t *key, uint16_t variant);
/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void dispatch_call_11B4_twice_far(uint8_t __far *text);
/* @casm-stub addr=0x0C50 seg=0x0000 cc=far-caller */
extern void local_execute_movement(int16_t unit_index, int16_t x, int16_t y);
/* @casm-stub addr=0x1308 seg=0x0000 cc=far-caller */
extern int16_t local_find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first);
/* @casm-stub addr=0x130D seg=0x0000 cc=far-caller reg-args=ax,dx,bx */
extern int16_t local_evaluate_destination(int16_t unit, int16_t x, int16_t y);
/* @casm-stub addr=0x130D seg=0x00C5 cc=far-caller reg-args=ax,dx,bx */
extern int16_t local_evaluate_destination_same_segment(int16_t unit, int16_t x, int16_t y);
/* @casm-stub addr=0x13FA seg=0x0000 cc=far-caller */
extern void local_dispatch_initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner);

/* @casm-func addr=0x0000 seg=0x0000 size=3101 label=ovl_07_thunk_2142 cc=far-caller save-regs=di,si locals="int16_t target_owner, int16_t colony_index, int16_t target_unit, int16_t show_animation, int16_t arrival_colony, int16_t pad_0c, int16_t pad_0e, int16_t initial_unit_count, int16_t destination_chain, int16_t chain_cursor, int16_t pad_16, int16_t different_owner, int16_t show_movement, int16_t moving_chain, int16_t visibility_flags, int16_t origin_x, int16_t movement_completed, int16_t remaining_moves, int16_t visitor, int16_t origin_y, int16_t has_rumor, int16_t terrain, int16_t pad_2e, int16_t pad_30, int16_t animation_flags, int16_t trade_credit, int16_t unused_movement, int16_t moving_owner, int16_t pad_3a, int16_t pad_3c, int16_t movement_cost, int16_t pad_40" */
void execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
  /* @casm frame=enter save=di,si */
  int16_t target_owner;
  int16_t colony_index;
  int16_t target_unit;
  int16_t show_animation;
  int16_t arrival_colony;
  int16_t initial_unit_count;
  int16_t destination_chain;
  int16_t chain_cursor;
  int16_t different_owner;
  int16_t show_movement;
  int16_t moving_chain;
  int16_t visibility_flags;
  int16_t origin_x;
  int16_t movement_completed;
  int16_t remaining_moves;
  int16_t visitor;
  int16_t origin_y;
  int16_t has_rumor;
  int16_t terrain;
  int16_t animation_flags;
  int16_t trade_credit;
  int16_t unused_movement;
  int16_t moving_owner;
  int16_t movement_cost;
  /* @casm loc=ax */ int16_t val;
  /* @casm loc=bx */ int16_t off;
  /* @casm loc=cx */ int16_t aux;
  /* @casm loc=al */ uint8_t byte_val;
  /* @casm loc=cx */ uint16_t uaux;
  /* @casm loc=bx */ struct Tribe *tribe_ptr;
  /* @casm loc=si */ int16_t saved_off;
  /* @casm loc=dx */ int16_t vis_mask;
  /* @casm loc=cl */ uint8_t shift_cnt;
  /* @casm loc=bx */ uint16_t uoff;
  /* @casm loc=ax */ uint16_t uval;
  /* @casm loc=di */ int16_t dest_is_ocean;
  /* @casm loc=bl */ uint8_t type_byte;

  val = -1;
  arrival_colony = val;
  val -= val;
  movement_completed = val;
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  val = unit_count;
  initial_unit_count = val;
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  byte_val = unit_x_by_offset[off];
  /* @casm form=sub-zero */ val = (int16_t)byte_val;
  origin_x = val;
  byte_val = unit_y_by_offset[off];
  origin_y = (uint16_t)byte_val;

  /* Compute terrain movement cost in thirds (1 movement point = 3). */
  val = get_terrain_type_ex(destination_x, destination_y);
  /* @casm form=dir-r */ off = val;
  terrain = off;
  off <<= TERRAIN_TABLE_SHIFT;
  byte_val = movement_terrain_cost[off];
  /* @casm form=sub-zero */ val = (int16_t)byte_val;
  /* @casm form=dir-r */ aux = val;
  val <<= 1;
  /* @casm form=dir-r */ val += aux;
  movement_cost = val;
  if (((uint8_t)screen_read_b(origin_x, origin_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto check_major_river;
  if (((uint8_t)screen_read_b(destination_x, destination_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto check_major_river;
  movement_cost = OVL07_MOVE_COST_FAST;

check_major_river:
  val = screen_read_a(origin_x, origin_y);
  if (((uint8_t)val & TILE_FLAG_RIVER_MAJOR) == 0) goto resolve_tile_owners;
  val = screen_read_a(destination_x, destination_y);
  if (((uint8_t)val & TILE_FLAG_RIVER_MAJOR) == 0) goto resolve_tile_owners;
  val = destination_x;
  if (origin_x == val) goto set_river_cost;
  val = destination_y;
  if (origin_y != val) goto resolve_tile_owners;
set_river_cost:
  movement_cost = OVL07_MOVE_COST_FAST;

resolve_tile_owners:
  val = /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
  moving_owner = val;
  val = get_tribe_at_tile(destination_x, destination_y);
  target_owner = val;
  if (/* @casm form=or */ val < 0) goto check_target_unit;
  val = movement_cost;
  if (val <= OVL07_MOVE_COST_PER_POINT) goto cap_settlement_cost;
  val = OVL07_MOVE_COST_PER_POINT;
cap_settlement_cost:
  movement_cost = val;

check_target_unit:
  val = find_or_report_unit_at_tile(destination_x, destination_y);
  target_unit = val;
  if (/* @casm form=or */ val < 0) goto compare_owners;
  /* @casm form=imul */ off = val * UNIT_STRIDE;
  val = /* @casm form=imm16 */ ((uint16_t)unit_field_1[(uint16_t)off] & NATION_INDEX_MASK);
  target_owner = val;

compare_owners:
  if (target_owner < 0) goto same_owner;
  val = moving_owner;
  if (target_owner == val) goto same_owner;
  different_owner = 1;
  /* @casm branch=short pad=nop */ goto check_village_visit;
same_owner:
  different_owner = 0;

check_village_visit:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_colony_entry;
  val = get_european_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ val < 0) goto check_colony_entry;
  if (/* @casm form=or */ dispatch_ovl12_visit_native_village(unit_index, destination_x, destination_y) == 0) goto check_colony_entry;
  /* @casm branch=near */ goto finish_or_abort;

check_colony_entry:
  if (different_owner == 0) goto compute_remaining_moves;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto compute_remaining_moves;
  if (target_owner >= EUROPEAN_NATION_COUNT) goto compute_remaining_moves;
  val = find_colony_at_coords_validated(destination_x, destination_y);
  if (/* @casm form=or */ val < 0) goto compute_remaining_moves;
  if (/* @casm form=or */ dispatch_colony_entry(unit_index, val) == 0) goto check_colony_entry_units;
  /* @casm branch=near */ goto finish_or_abort;
check_colony_entry_units:
  val = initial_unit_count;
  if (/* @casm form=dir-rm */ unit_count == val) goto compute_remaining_moves;
  /* @casm branch=near */ goto finish_or_abort;

compute_remaining_moves:
  val = get_unit_combat_strength(unit_index);
  /* @casm form=sub-zero */ val = (int16_t)(uint8_t)val;
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  /* @casm form=sub-zero */ uaux = unit_field_2[(uint16_t)off];
  /* @casm form=dir-r */ val -= uaux;
  remaining_moves = val;
  if (different_owner != 0) goto check_hostile_move;
  /* @casm branch=near */ goto apply_movement_cost;

check_hostile_move:
  if (/* @casm form=imm16 */ val >= OVL07_MOVE_COST_PER_POINT) goto check_attack_strength;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto exhaust_moves_abort;
  /* @casm form=imul */ off = moving_owner * PLAYER_STRIDE;
  /* @casm form=dir-rm */ if (movement_control_by_offset[off] == PLAYER_CONTROL_HUMAN) goto check_attack_strength;
exhaust_moves_abort:
  update_unit_field_02(unit_index);
  /* @casm branch=near */ goto finish_or_abort;

check_attack_strength:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  type_byte = transport_type_by_offset[off];
  /* @casm form=wide-copy */ byte_val = type_byte;
  /* @casm form=sub-zero */ off = (int16_t)type_byte;
  /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
  /* @casm form=dir-r */ uaux = off;
  off <<= 1;
  /* @casm form=dir-r */ off += uaux;
  off <<= 1;
  /* @casm form=dir-r */ off += uaux;
  off <<= 1;
  if (unit_type_attack_by_offset[(uint16_t)off] != 0) goto check_domain_match;
  if (byte_val < UNIT_TYPE_SHIP_MIN) goto check_no_attack_msg;
  if (byte_val > UNIT_TYPE_SHIP_MAX) goto check_no_attack_msg;
  /* @casm branch=near */ goto finish_or_abort;
check_no_attack_msg:
  if (moving_owner < EUROPEAN_NATION_COUNT) goto check_human_no_attack;
  /* @casm branch=near */ goto finish_or_abort;
check_human_no_attack:
  if (Player[moving_owner].control == PLAYER_CONTROL_HUMAN) goto show_cannot_attack;
  /* @casm branch=near */ goto finish_or_abort;
show_cannot_attack:
  {
    /* @casm loc=bx form=lea */ uint8_t *cannot_attack = movement_message_13a0;
    ovl_23_thunk_03FE(cannot_attack);
  }
  /* @casm branch=near pad=nop */ goto finish_or_abort;

check_domain_match:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  if (transport_type_by_offset[off] < UNIT_TYPE_SHIP_MIN) goto check_land_not_ocean;
  if (transport_type_by_offset[off] > UNIT_TYPE_SHIP_MAX) goto check_land_not_ocean;
  if (terrain == TERRAIN_OCEAN) goto check_peace_option;
  if (terrain == TERRAIN_HIGH_SEAS) goto check_peace_option;
  /* @casm branch=short */ goto exhaust_moves_abort;
check_land_not_ocean:
  if (terrain != TERRAIN_OCEAN) goto check_land_not_high_seas;
  /* @casm branch=near */ goto exhaust_moves_abort;
check_land_not_high_seas:
  if (terrain != TERRAIN_HIGH_SEAS) goto check_peace_option;
  /* @casm branch=near */ goto exhaust_moves_abort;

check_peace_option:
  if (((uint8_t)game_options & OVL07_GAME_OPT_PEACE) == 0) goto check_target_is_native;
  val = display_lookup_secondary_index;
  if (moving_owner != val) goto check_target_is_native;
  if (target_owner >= EUROPEAN_NATION_COUNT) goto check_target_is_native;
  if (target_owner < EUROPEAN_NATION_COUNT) goto check_peace_target_human;
  /* @casm branch=near */ goto finish_or_abort;
check_peace_target_human:
  if (Player[target_owner].control == PLAYER_CONTROL_HUMAN) goto check_target_is_native;
  /* @casm branch=near */ goto finish_or_abort;

check_target_is_native:
  if (target_owner >= EUROPEAN_NATION_COUNT) goto handle_native_attack;
  /* @casm branch=near */ goto handle_european_attack;

handle_native_attack:
  val = target_owner;
  val -= TRIBE_ID_BASE;
  colony_set_current(val);
  val = /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
  val = get_2d_table_word(current_tribe_index, val);
  if (/* @casm form=imm16 */ val >= TRIBE_RELATION_HOSTILE_THRESHOLD) goto apply_native_anger;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto apply_native_anger;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto apply_native_anger;
  val = colony_flag_byte_get(moving_owner, target_owner);
  if (((uint8_t)val & TRIBE_POLICY_FLAG_WARNED) != 0) goto apply_native_anger;
  val = get_type_value_a_cached(target_owner);
  report_tile_owner_value(0, val);
  val = dispatch_run_dialog_with_secondary_context(attack_native_dialog_key, 1);
  /* @casm form=dec */ --val;
  if (val == 0) goto confirm_native_attack;
  /* @casm branch=near */ goto finish_or_abort;
confirm_native_attack:
  colony_flag_or_set(moving_owner, target_owner, TRIBE_POLICY_FLAG_WARNED);

apply_native_anger:
  val = (uint8_t)(difficulty);
  val += 5;
  trade_credit = val;
  val = dispatch_find_tribe_at_occupied_tile(destination_x, destination_y);
  if (/* @casm form=or */ val < 0) goto commit_native_anger;
  set_colony_by_route(val);
  trade_credit <<= 1;
  val = /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
  /* @casm form=dir-r */ saved_off = val;
  saved_off <<= 1;
  tribe_ptr = current_tribe;
  ((uint8_t *)tribe_ptr + saved_off)[11] += 1;
  if ((((uint8_t *)tribe_ptr)[3] & TRIBE_STATE_FLAG_CAPITAL) == 0) goto commit_native_anger;
  val = 3;
  val = (int16_t)((int32_t)val * trade_credit);
  trade_credit = val;
commit_native_anger:
  (/* @casm order=rtl */ trade_overlay_apply_credit(current_tribe_index, /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK), trade_credit, 0));
  /* @casm branch=near */ goto apply_movement_cost;

handle_european_attack:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_attacker_privateer;
  if (Unit[target_unit].type != UNIT_TYPE_PRIVATEER) goto check_attacker_privateer;
  /* @casm branch=near */ goto apply_movement_cost;

check_attacker_privateer:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_treaty_status;
  if (Unit[unit_index].type != UNIT_TYPE_PRIVATEER) goto check_treaty_status;
  /* @casm form=imul */ saved_off = target_owner * OVL07_NATION_RELATION_STRIDE;
  off = moving_owner;
  movement_relation_flags[off + saved_off] |= OVL07_REL_FLAG_PRIVATEER;
  val = random_in_range(0, TRIBE_RELATION_LIMIT);
  aux = (uint8_t)difficulty;
  /* @casm form=inc */ ++aux;
  if (/* @casm form=dir-r */ val < aux) goto compare_nation_strength;
  /* @casm branch=near */ goto apply_movement_cost;
compare_nation_strength:
  off = moving_owner;
  off <<= 1;
  val = *(uint16_t *)((uint8_t *)nation_comparison_word + off);
  off = target_owner;
  off <<= 1;
  if ((uint16_t)(*(uint16_t *)((uint8_t *)nation_comparison_word + off)) < (uint16_t)(val)) goto mark_privateer_war;
  off = moving_owner;
  movement_relation_flags[off + saved_off] |= OVL07_REL_FLAG_HOSTILE;
  /* @casm branch=near pad=nop */ goto apply_movement_cost;
mark_privateer_war:
  /* @casm form=imul */ saved_off = target_owner * OVL07_NATION_RELATION_STRIDE;
  off = moving_owner;
  movement_relation_flags[off + saved_off] |= OVL07_REL_FLAG_WAR;
  /* @casm branch=near */ goto apply_movement_cost;

check_treaty_status:
  if (moving_owner >= EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto apply_movement_cost;
  }
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_ai_treaty_guard;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto check_ai_treaty_guard;
  val = colony_flag_byte_get(moving_owner, target_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) == 0) goto check_ai_treaty_guard;
  val = get_type_value_a_cached(target_owner);
  report_tile_owner_value(0, val);
  val = dispatch_run_dialog_with_secondary_context(attack_euro_dialog_key, 1);
  if (/* @casm form=imm16 */ val == OVL07_DIALOG_CONFIRM) goto check_ai_treaty_guard;
  /* @casm branch=near */ goto finish_or_abort;

check_ai_treaty_guard:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_sneak_attack;
  val = colony_flag_byte_get(moving_owner, target_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) == 0) goto check_sneak_attack;
  /* @casm form=imul */ saved_off = moving_owner * OVL07_NATION_RELATION_STRIDE;
  off = target_owner;
  if (movement_relation_aux[off + saved_off] == 0) goto check_sneak_attack;
  /* @casm branch=near */ goto finish_or_abort;

check_sneak_attack:
  if (target_owner >= EUROPEAN_NATION_COUNT) goto check_war_declaration;
  if (Player[target_owner].control != PLAYER_CONTROL_HUMAN) goto check_war_declaration;
  val = colony_flag_byte_get(target_owner, moving_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) == 0) goto check_war_declaration;
  val = get_type_value_a_cached(moving_owner);
  report_tile_owner_value(0, val);
  set_music_track_with_notify(OVL07_MUSIC_WAR);
  /* @casm loc=bx form=lea */ uint8_t *section = game_dialog_section;
  /* @casm loc=ax form=lea */ uint8_t *key = sneak_attack_key;
  /* @casm form=sub-zero */ vis_mask = 0;
  dispatch_text_menu(section, key, vis_mask);

check_war_declaration:
  val = colony_flag_byte_get(moving_owner, target_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) != 0) goto announce_war;
  val = colony_flag_byte_get(target_owner, moving_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) != 0) goto announce_war;
  /* @casm branch=near */ goto clear_peace_bit;

announce_war:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto announce_ai_war;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto announce_ai_war;
  val = get_type_value_a_cached(target_owner);
  report_tile_owner_value(0, val);
  val = get_type_value_a_cached(moving_owner);
  report_tile_owner_value(1, val);
  set_music_track_with_notify(OVL07_MUSIC_WAR);
  (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(war_human_dialog_key, 1));
  /* @casm branch=short */ goto check_war_flag_update;
announce_ai_war:
  val = get_type_value_b_cached(moving_owner);
  report_tile_owner_value(0, val);
  val = get_type_value_b_cached(target_owner);
  report_tile_owner_value(1, val);
  (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(war_ai_dialog_key, 2));

check_war_flag_update:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto clear_peace_treaty;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto clear_peace_treaty;
  val = colony_flag_byte_get(target_owner, moving_owner);
  if (((uint8_t)val & OVL07_COLONY_FLAG_PEACE) == 0) goto clear_peace_treaty;
  /* @casm form=imul */ saved_off = target_owner * OVL07_NATION_RELATION_STRIDE;
  off = moving_owner;
  movement_relation_flags[off + saved_off] |= OVL07_REL_FLAG_WAR;
clear_peace_treaty:
  colony_flag_and_clear(moving_owner, target_owner, OVL07_COLONY_FLAG_PEACE);
clear_peace_bit:
  /* @casm form=imul */ saved_off = moving_owner * OVL07_NATION_RELATION_STRIDE;
  off = target_owner;
  movement_relation_flags[off + saved_off] &= OVL07_REL_FLAG_CLEAR_BIT0;

apply_movement_cost:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  val = (int16_t)(unit_moves_by_offset[off] < 1);
  unused_movement = val;
  if (different_owner != 0) goto check_partial_move_roll;
  byte_val = (uint8_t)movement_cost;
  unit_moves_by_offset[(uint16_t)off] += byte_val;
  saved_off = off;
  val = (/* @casm order=rtl */ check_tile_is_ocean(destination_x, destination_y));
  dest_is_ocean = val;
  val = (/* @casm order=rtl */ check_tile_is_ocean(origin_x, origin_y));
  if (/* @casm form=dir-r */ val == dest_is_ocean) goto check_partial_move_roll;
  val = get_indian_nation_at_tile(origin_x, origin_y);
  if (/* @casm form=or */ val >= 0) goto check_partial_move_roll;
  val = get_indian_nation_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ val >= 0) goto check_partial_move_roll;
  val = get_unit_combat_strength(unit_index);
  unit_moves_by_offset[(uint16_t)saved_off] = (uint8_t)val;

check_partial_move_roll:
  val = movement_cost;
  if (remaining_moves >= val) goto check_native_territory;
  if (unused_movement != 0) goto check_native_territory;
  seed_movement_random(movement_random_seed);
  if (different_owner != 0) goto check_native_territory;
  val = random_in_range(1, movement_cost);
  if (val <= remaining_moves) goto check_native_territory;
  /* @casm branch=near */ goto mark_move_completed;

check_native_territory:
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto compute_visibility;
  target_owner = (int16_t)read_visitor_nibble_hi(destination_x, destination_y);
  saved_off = (int16_t)(target_owner - TRIBE_ID_BASE);
  val = (/* @casm order=rtl */ get_2d_table_word(saved_off, moving_owner));
  if (target_owner < EUROPEAN_NATION_COUNT) goto compute_visibility;
  if (/* @casm form=imm16 */ val >= TRIBE_RELATION_HOSTILE_THRESHOLD) goto compute_visibility;
  colony_set_current(saved_off);
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  /* @casm form=sub-zero */ val = colony_owner_index[(uint16_t)off];

compute_visibility:
  show_movement = movement_display_default;
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  byte_val = unit_owner_by_offset[off];
  byte_val &= NATION_INDEX_MASK;
  if (byte_val == view_nation) goto compute_animation;
  /* @casm form=sub-zero */ val = (int16_t)byte_val;
  saved_off = off;
  val = (/* @casm order=rtl */ get_tile_visibility_flags(destination_x, destination_y, val));
  visibility_flags = val;
  set_chain_flag_bits(unit_index, val);
  /* @casm form=sub-zero */ val = unit_owner_by_offset[(uint16_t)saved_off];
  shift_cnt = view_nation;
  vis_mask = OVL07_VISIBILITY_BIT_BASE;
  vis_mask <<= shift_cnt;
  if ((vis_mask & val) != 0) goto force_show_movement;
  if (/* @casm form=or */ check_nation_adjacent_to_tile(destination_x, destination_y, view_nation_word) == 0) goto compute_animation;
force_show_movement:
  show_movement = 1;

compute_animation:
  show_animation = show_movement;
  if (different_owner != 0) goto check_own_nation_display;
  byte_val = Unit[unit_index].owner;
  byte_val &= NATION_INDEX_MASK;
  if (byte_val < EUROPEAN_NATION_COUNT) goto check_foreign_anim_opt;
  /* @casm form=share-tail */ if ((movement_option_byte & OVL07_MOVE_OPT_SHOW_NATIVE) != 0) goto check_own_nation_display;
  /* @casm branch=short pad=nop */ goto disable_animation;
check_foreign_anim_opt:
  if ((movement_option_byte & OVL07_MOVE_OPT_SHOW_FOREIGN) != 0) goto check_own_nation_display;
disable_animation:
  show_animation = 0;

check_own_nation_display:
  byte_val = Unit[unit_index].owner;
  byte_val &= NATION_INDEX_MASK;
  if (byte_val != view_nation) goto dispatch_combat_or_move;
  val = 1;
  show_movement = val;
  show_animation = val;

dispatch_combat_or_move:
  if (different_owner == 0) goto execute_noncombat_move;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_defender_human;
  if (Player[moving_owner].control == PLAYER_CONTROL_HUMAN) goto force_combat_redraw;
check_defender_human:
  if (target_owner >= EUROPEAN_NATION_COUNT) goto resolve_combat;
  if (Player[target_owner].control != PLAYER_CONTROL_HUMAN) goto resolve_combat;
force_combat_redraw:
  show_movement = 1;
resolve_combat:
  dispatch_ov16_resolve_attack(unit_index, destination_x, destination_y, show_movement, 1);
  /* @casm branch=near pad=nop */ goto finish_or_abort;

execute_noncombat_move:
  if (show_movement == 0) goto detach_and_animate;
  set_chain_field1_hi(unit_index, view_nation_word);
detach_and_animate:
  assign_or_detach_unit(unit_index);
  if (show_animation == 0) goto update_moving_chain_orders;
  animation_flags = OVL07_ANIM_FLAGS_OWN;
  byte_val = Unit[unit_index].owner;
  byte_val &= NATION_INDEX_MASK;
  if (byte_val == view_nation) goto run_animation;
  animation_flags = OVL07_ANIM_FLAGS_FOREIGN;
run_animation:
  animate_unit_movement(unit_index, animation_flags, -1, origin_x, origin_y, destination_x, destination_y);

update_moving_chain_orders:
  val = find_unit(unit_index);
  moving_chain = val;
  /* @casm branch=short pad=nop */ goto sentry_step;
sentry_loop:
  /* @casm form=imul */ off = val * UNIT_STRIDE;
  unit_order_by_offset[(uint16_t)off] = OVL07_ORDER_SENTRY;
  val = chain_cursor;
sentry_step:
  val = get_unit_next_link(val);
  chain_cursor = val;
  if (/* @casm form=or */ val >= 0) goto sentry_loop;

  val = find_or_report_unit_at_tile(destination_x, destination_y);
  val = find_unit(val);
  destination_chain = val;
  if (/* @casm form=or */ val < 0) goto check_colony_arrival;
  val = check_tile_is_ocean(destination_x, destination_y);
  if (/* @casm form=or */ val == 0) goto check_colony_arrival;
  val = chain_has_native_unit(moving_chain);
  if (/* @casm form=or */ val != 0) goto check_colony_arrival;
  /* @casm form=imul */ off = destination_chain * UNIT_STRIDE;
  if (unit_order_by_offset[off] != OVL07_ORDER_SENTRY) goto board_ship_chain;
  unit_order_by_offset[off] = OVL07_ORDER_NONE;
board_ship_chain:
  set_chain_movement_status(moving_chain, 1);
  val = destination_chain;
  if (/* @casm form=or */ check_unit_can_be_damaged() == 0) goto check_colony_arrival;
  recall_unit_to_tile(destination_chain);

check_colony_arrival:
  val = chain_has_native_unit(unit_index);
  if (/* @casm form=or */ val != 0) goto find_arrival_colony;
  if (Unit[unit_index].type == UNIT_TYPE_WAGON_TRAIN) goto find_arrival_colony;
  /* @casm branch=near */ goto update_unit_position;

find_arrival_colony:
  val = find_colony_at_coords_validated(destination_x, destination_y);
  colony_index = val;
  if (/* @casm form=or */ val >= 0) goto handle_colony_arrival;
  /* @casm branch=near */ goto update_unit_position;

handle_colony_arrival:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  if (transport_type_by_offset[off] != UNIT_TYPE_WAGON_TRAIN) goto wake_arrived_chain;
  byte_val = unit_owner_by_offset[off];
  byte_val &= NATION_INDEX_MASK;
  if (byte_val >= EUROPEAN_NATION_COUNT) goto wake_arrived_chain;
  /* @casm form=imul */ uoff = (/* @casm form=sub-zero */ (uint16_t)byte_val) * PLAYER_STRIDE;
  /* @casm form=dir-rm */ if (movement_control_by_offset[uoff] != PLAYER_CONTROL_HUMAN) goto wake_arrived_chain;
  decode_sound_flags(OVL07_SOUND_WAGON_ARRIVE);

wake_arrived_chain:
  update_unit_field_02(unit_index);
  Unit[unit_index].aux_16 = 0;
  val = unit_index;
  destination_chain = val;
  val = find_unit_chain_tail_a(val);
  /* @casm branch=short pad=nop */ goto arrived_step;
arrived_loop:
  /* @casm form=imul */ off = val * UNIT_STRIDE;
  if (unit_order_by_offset[(uint16_t)off] != OVL07_ORDER_SENTRY) goto arrived_next;
  unit_order_by_offset[(uint16_t)off] = OVL07_ORDER_NONE;
arrived_next:
  val = get_unit_next_link(unit_index);
arrived_step:
  unit_index = val;
  if (/* @casm form=or */ val >= 0) goto arrived_loop;

  val = destination_chain;
  unit_index = val;
  /* @casm form=imul */ off = val * UNIT_STRIDE;
  byte_val = unit_field_1[(uint16_t)off];
  byte_val &= NATION_INDEX_MASK;
  if (byte_val != view_nation) goto check_ship_arrival_report;
  saved_off = off;
  (/* @casm order=rtl */ display_and_wait(1));
  type_byte = transport_type_by_offset[(uint16_t)saved_off];
  /* @casm form=sub-zero */ uoff = (uint16_t)type_byte;
  /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
  /* @casm form=dir-r */ uval = uoff;
  uoff <<= 1;
  /* @casm form=dir-r */ uoff += uval;
  uoff <<= 1;
  /* @casm form=dir-r */ uoff += uval;
  uoff <<= 1;
  (/* @casm order=rtl */ dispatch_unit_info_append_text(*(uint16_t *)(unit_type_name_bytes + uoff)));
  if (transport_type_by_offset[(uint16_t)saved_off] != UNIT_TYPE_WAGON_TRAIN) goto append_ship_arrival;
  (/* @casm form=shared-call order=rtl */ dispatch_unit_info_append_text(arrival_name_2eba));
  /* @casm branch=short */ goto append_colony_name;
append_ship_arrival:
  (/* @casm form=shared-call order=rtl */ dispatch_unit_info_append_text(arrival_name_2dca));
append_colony_name:
  /* @casm form=imul */ val = colony_index * COLONY_STRIDE;
  {
    /* @casm loc=ax */ uint8_t *colony_name = colony_name_by_offset + (uint16_t)val;
    dispatch_call_11B4_twice_far((uint8_t __far *)colony_name);
  }
  call_chain_02D4_035C(1, 120, 0);

check_ship_arrival_report:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  if (transport_type_by_offset[off] < UNIT_TYPE_SHIP_MIN) goto update_unit_position;
  if (transport_type_by_offset[off] > UNIT_TYPE_SHIP_MAX) goto update_unit_position;
  if (((uint8_t)game_options & OVL07_GAME_OPT_AUTO_REPORT) == 0) goto update_unit_position;
  byte_val = unit_owner_by_offset[off];
  byte_val &= NATION_INDEX_MASK;
  if (byte_val != human_nation_byte) goto update_unit_position;
  if ((movement_option_87 & OVL07_GAME_OPT_AUTO_REPORT) != 0) goto update_unit_position;
  val = colony_index;
  arrival_colony = val;

update_unit_position:
  has_rumor = check_tile_has_rumor(destination_x, destination_y);
  visibility_flags = (/* @casm order=rtl */ get_tile_visibility_flags(destination_x, destination_y, /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK)));
  visitor = (int8_t)read_visitor_nibble_hi(destination_x, destination_y);
  clear_chain_field1_hi(unit_index);
  move_and_continue_unit(unit_index, destination_x, destination_y);
  if (visitor < 0) goto update_chain_visibility;
  set_chain_field1_hi(unit_index, visitor);
update_chain_visibility:
  mark_unit_chain_for_directions(unit_index);
  set_chain_flag_bits(unit_index, visibility_flags);
  val = check_tile_is_ocean(origin_x, origin_y);
  if (/* @casm form=or */ val == 0) goto reveal_and_redraw;
  val = check_tile_is_ocean(destination_x, destination_y);
  if (/* @casm form=or */ val != 0) goto reveal_and_redraw;
  val = get_indian_nation_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ val >= 0) goto reveal_and_redraw;
  val = /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & OWNER_VISIBILITY_MASK);
  visibility_flags = val;
  val = find_or_report_unit_at_tile(origin_x, origin_y);
  if (/* @casm form=or */ val < 0) goto reveal_and_redraw;
  set_chain_flag_bits(val, visibility_flags);

reveal_and_redraw:
  calc_unit_explore_and_reveal(unit_index);
  if (show_movement == 0) goto check_rumor;
  (/* @casm order=rtl */ ovl_21_thunk_09BA(/* @casm form=imm16 */ destination_x - OVL07_REDRAW_RADIUS, /* @casm form=imm16 */ destination_y - OVL07_REDRAW_RADIUS, OVL07_REDRAW_SPAN, OVL07_REDRAW_SPAN, 1));

check_rumor:
  if (has_rumor == 0) goto verify_unit_survived;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto verify_unit_survived;
  dispatch_resolve_lost_city_rumor(unit_index, destination_x, destination_y);

verify_unit_survived:
  val = initial_unit_count;
  if (/* @casm form=dir-rm */ unit_count == val) goto check_diplomatic_contacts;
  /* @casm branch=near */ goto finish_or_abort;

check_diplomatic_contacts:
  val = find_adjacent_colony_owner(destination_x, destination_y, moving_owner);
  if (/* @casm form=or */ val == 0) goto check_treasure_cash_in;
  dispatch_process_nearby_diplomatic_contacts(unit_index, destination_x, destination_y);

check_treasure_cash_in:
  if (Unit[unit_index].type != UNIT_TYPE_TREASURE) goto check_arrival_report;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_arrival_report;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto check_arrival_report;
  val = get_indian_nation_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ val < 0) goto check_arrival_report;
  /* @casm form=imul */ off = moving_owner * OVL07_NATION_MOVEMENT_STRIDE;
  /* @casm branch=short */ if (nation_movement_byte[(uint16_t)off] == 0) goto check_colony_port_flag;
  if (((uint8_t)game_options & OVL07_GAME_OPT_PEACE) != 0) goto check_colony_port_flag;
  val = get_nation_bit_flag(moving_owner, OVL07_NATION_TREASURE_BIT);
  if (/* @casm form=or */ val == 0) goto check_arrival_report;
check_colony_port_flag:
  val = find_colony_at_coords_validated(destination_x, destination_y);
  /* @casm form=imul */ off = val * COLONY_STRIDE;
  /* @casm branch=short */ if ((colony_treasure_flags_by_offset[off] & OVL07_COLONY_TREASURE_FLAG) == 0) goto check_arrival_report;
  dispatch_ov16_cash_treasure(unit_index, moving_owner);

check_arrival_report:
  if (arrival_colony <= 0) goto mark_move_completed;
  turn_overlay_expeditionary_force(arrival_colony);

mark_move_completed:
  movement_completed = 1;

finish_or_abort:
  val = initial_unit_count;
  if (/* @casm form=dir-rm */ unit_count != val) goto done;
  if (movement_completed != 0) goto done;
  Unit[unit_index].order = OVL07_ORDER_NONE;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto increment_ai_retry;
  if (Player[moving_owner].control == PLAYER_CONTROL_HUMAN) goto done;
increment_ai_retry:
  /* @casm form=imul */ off = unit_index * UNIT_STRIDE;
  /* @casm form=inc */ ++unit_cycle_by_offset[off];
  if (unit_cycle_by_offset[off] < OVL07_AI_RETRY_LIMIT) goto done;
  unit_cycle_by_offset[off] = 0;
  update_unit_field_02(unit_index);
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* @casm-func addr=0x0C1E seg=0x0000 size=50 cc=far-caller save-regs=si label=ovl_07_thunk_2150 */
void move_unit_by_offset(int16_t unit_index, uint8_t *offset_record) {
  /* @casm loc=bx */ uint8_t *record = offset_record;
  /* @casm loc=ax */ int16_t delta_x;
  /* @casm loc=ax */ int16_t delta_y;
  /* @casm loc=cx */ uint16_t x;
  /* @casm loc=cx */ uint16_t y;
  /* @casm loc=cl */ uint8_t x_low;
  /* @casm loc=cl */ uint8_t y_low;
  delta_x = (int8_t)record[OVL07_OFFSET_DELTA_X];
  x_low = (/* @casm loc=si form=cache-index */ ovl07_unit_records[unit_index]).x;
  x = (uint16_t)x_low;
  /* @casm form=dir-r */ x += delta_x;
  delta_y = (int8_t)record[OVL07_OFFSET_DELTA_Y];
  y_low = (/* @casm loc=si form=cache-index */ ovl07_unit_records[unit_index]).y;
  y = (uint16_t)y_low;
  /* @casm form=dir-r */ delta_y += y;
  (/* @casm order=rtl */ local_execute_movement(unit_index, x, delta_y));
  return;
}
/* @casm-thunk target=0x1a1f:0x142 label=loc_0C50 */
/* @casm-pad bytes=1 byte=0x00 */

/* @casm-func addr=0x0C56 seg=0x0000 size=342 cc=far-caller save-regs=si label=ovl_07_thunk_21A0 locals="int16_t unresolved, int16_t index, uint8_t free_space[64], int16_t capacity_found, int16_t cargo_weight, int16_t ship_count, int16_t chain_cursor, int16_t remaining_capacity" */
int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first) {
  /* @casm frame=enter save=si */
  int16_t unresolved;
  int16_t index;
  uint8_t free_space[64];
  int16_t capacity_found;
  int16_t cargo_weight;
  int16_t ship_count;
  int16_t chain_cursor;
  int16_t remaining_capacity;
  /* @casm loc=ax */ int16_t chain_result;
  /* @casm loc=bx */ uint16_t record_offset;
  /* @casm loc=si */ int16_t slot;
  /* @casm loc=ax */ uint16_t saved_offset;
  /* @casm loc=bl */ uint8_t type_byte;
  /* @casm loc=al */ uint8_t hold_byte;
  /* @casm loc=ax */ uint16_t occupied;
  /* @casm loc=bx */ uint16_t type_offset;
  /* @casm loc=cx */ uint16_t type_index;
  /* @casm loc=cl */ uint8_t capacity_byte;
  /* @casm loc=cx */ uint16_t available;
  /* @casm loc=al */ uint8_t required_byte;
  /* @casm loc=ax */ int16_t count;

  /* @casm form=sub-zero */ chain_result = 0;
  capacity_found = chain_result;
  ship_count = chain_result;
  if (relink_first == chain_result) goto collect_ships;
  relink_unit_to_chain_head(unit_index);

collect_ships:
  /* Collect free capacity from each ship in the chain. */
  chain_result = find_unit_chain_tail_a(unit_index);
  /* @casm branch=short pad=nop */ goto test_ship_chain;
check_ship:
  record_offset = /* @casm form=imul */ chain_result * UNIT_STRIDE;
  if (transport_type_by_offset[record_offset] < UNIT_TYPE_SHIP_MIN) goto next_ship;
  if (transport_type_by_offset[record_offset] > UNIT_TYPE_SHIP_MAX) goto next_ship;
  /* @casm form=dir-r */ saved_offset = record_offset;
  type_byte = transport_type_by_offset[record_offset];
  /* @casm form=dir-r */ slot = saved_offset;
  hold_byte = transport_holds_by_offset[slot];
  /* @casm form=sub-zero */ occupied = (uint16_t)hold_byte;
  /* @casm form=sub-zero */ type_offset = (uint16_t)type_byte;
  /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
  /* @casm form=dir-r */ type_index = type_offset;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += type_index;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += type_index;
  type_offset <<= 1;
  capacity_byte = transport_capacity_by_offset[type_offset];
  /* @casm form=sub-zero */ available = (uint16_t)capacity_byte;
  /* @casm form=dir-r */ available -= occupied;
  remaining_capacity = available;
  slot = ship_count;
  capacity_byte = (uint8_t)available;
  free_space[slot] = capacity_byte;
  /* @casm form=inc */ ++ship_count;
next_ship:
  chain_result = get_unit_next_link(chain_cursor);
test_ship_chain:
  chain_cursor = chain_result;
  if (/* @casm form=or */ chain_result >= 0) goto check_ship;

  /* Reserve capacity for each non-ship unit that requires transport. */
  chain_result = find_unit_chain_tail_a(unit_index);
  /* @casm branch=short */ goto test_cargo_chain;
assign_cargo:
  count = ship_count;
  if (index >= count) goto check_unresolved;
  required_byte = (uint8_t)cargo_weight;
  slot = index;
  if (free_space[slot] < required_byte) goto next_slot;
  free_space[slot] -= required_byte;
  unresolved = 0;
next_slot:
  /* @casm form=inc */ ++index;
test_unresolved:
  if (unresolved != 0) goto assign_cargo;
check_unresolved:
  if (unresolved == 0) goto next_cargo;
  /* @casm branch=near */ goto done;
next_cargo:
  chain_result = get_unit_next_link(chain_cursor);
test_cargo_chain:
  chain_cursor = chain_result;
  if (/* @casm form=or */ chain_result < 0) goto test_capacity;
  record_offset = /* @casm form=imul */ chain_result * UNIT_STRIDE;
  if (transport_type_by_offset[record_offset] < UNIT_TYPE_SHIP_MIN) goto measure_cargo;
  if (transport_type_by_offset[record_offset] <= UNIT_TYPE_SHIP_MAX) goto next_cargo;
measure_cargo:
  record_offset = /* @casm form=imul */ chain_result * UNIT_STRIDE;
  type_byte = transport_type_by_offset[record_offset];
  /* @casm form=sub-zero */ type_offset = (uint16_t)type_byte;
  /* @casm form=dir-r */ saved_offset = type_offset;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += saved_offset;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += saved_offset;
  type_offset <<= 1;
  hold_byte = unit_cargo_weight[type_offset];
  /* @casm form=sub-zero */ occupied = (uint16_t)hold_byte;
  cargo_weight = occupied;
  if (/* @casm form=imm16 */ (int16_t)occupied >= OVL07_CARGO_UNLOADABLE_WEIGHT) goto next_cargo;
  unresolved = 1;
  index = 0;
  /* @casm branch=short */ goto test_unresolved;

test_capacity:
  if (ship_count == 0) goto done;
  if (relink_first == 0) goto scan_capacity;
  required_byte = (uint8_t)required_space;
  slot = ship_count;
  if (*(free_space + slot - 1) < required_byte) goto done;
  hold_byte = *(free_space + slot - 1);
  /* @casm form=sub-zero */ occupied = (uint16_t)hold_byte;
  capacity_found = occupied;
  /* @casm pad=nop */ return capacity_found;
scan_capacity:
  index = 0;
  /* @casm branch=short pad=nop */ goto test_slot;
scan_slot:
  count = ship_count;
  if (index >= count) goto done;
  required_byte = (uint8_t)required_space;
  slot = index;
  if (free_space[slot] < required_byte) goto advance_slot;
  hold_byte = free_space[slot];
  /* @casm form=sub-zero */ occupied = (uint16_t)hold_byte;
  capacity_found = occupied;
advance_slot:
  /* @casm form=inc */ ++index;
test_slot:
  if (capacity_found == 0) goto scan_slot;
done:
  return capacity_found;
}

/* @casm-func addr=0x0DAC seg=0x0000 size=834 cc=far-caller reg-args=ax,dx,bx spill-args=destination_y,destination_x,unit_index save-regs=si label=ovl_07_thunk_21AE locals="int16_t pad_02, int16_t target_unit, int16_t target_tile, int16_t origin_terrain, int16_t allowed, int16_t pad_0c, int16_t target_tribe, int16_t eligible_unit, int16_t original_unit, int16_t target_owner, int16_t origin_x, int16_t target_terrain, int16_t origin_y, int16_t pad_1c" */
int16_t evaluate_movement_destination(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
  /* @casm frame=enter save=si */
  int16_t target_unit;
  int16_t target_tile;
  int16_t origin_terrain;
  int16_t allowed;
  int16_t target_tribe;
  int16_t eligible_unit;
  int16_t original_unit;
  int16_t target_owner;
  int16_t origin_x;
  int16_t target_terrain;
  int16_t origin_y;
  /* @casm loc=bx */ int16_t dest_y_reg = destination_y;
  /* @casm loc=dx */ int16_t dest_x_reg = destination_x;
  /* @casm loc=ax */ int16_t val;
  /* @casm loc=ax */ uint16_t uval;
  /* @casm loc=bx */ uint16_t unit_offset;
  /* @casm loc=si */ uint16_t saved_unit_offset;
  /* @casm loc=ax */ uint16_t saved_offset_ax;
  /* @casm loc=al */ uint8_t byte_val;
  /* @casm loc=bl */ uint8_t type_byte;
  /* @casm loc=cx */ uint16_t type_index;
  /* @casm loc=cl */ uint8_t owner_byte;

  /* @casm form=sub-zero */ val = 0;
  allowed = val;
  movement_status = val;
  /* @casm branch=near */ if (dest_y_reg < 1) goto done;
  val = map_size_y;
  /* @casm form=dec */ --val;
  /* @casm branch=near */ if (val <= dest_y_reg) goto done;
  val = map_size_x;
  /* @casm form=dec */ --val;
  if (val <= dest_x_reg) goto check_edge_ship;
  if (dest_x_reg >= 1) goto inside_map;

check_edge_ship:
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] < UNIT_TYPE_SHIP_MIN) goto done;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] > UNIT_TYPE_SHIP_MAX) goto done;
  movement_status = OVL07_STATUS_EDGE_EUROPE;
  return allowed;

inside_map:
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  byte_val = unit_x_by_offset[unit_offset];
  /* @casm form=sub-zero */ uval = (uint16_t)byte_val;
  origin_x = uval;
  byte_val = unit_y_by_offset[unit_offset];
  origin_y = (uint16_t)byte_val;
  saved_unit_offset = unit_offset;
  target_owner = (/* @casm order=rtl */ get_tribe_at_tile(dest_x_reg, destination_y));
  target_tribe = check_tile_has_tribe(destination_x, destination_y);
  assign_or_detach_unit(unit_index);

  val = screen_read_a(destination_x, destination_y);
  /* @casm form=sub-zero */ uval = (uint16_t)(uint8_t)val;
  target_tile = uval;
  byte_val = (uint8_t)target_tile;
  byte_val &= TERRAIN_INDEX_MASK;
  target_terrain = (uint16_t)byte_val;

  val = screen_read_a(origin_x, origin_y);
  byte_val = (uint8_t)val;
  byte_val &= TERRAIN_INDEX_MASK;
  /* @casm form=sub-zero */ uval = (uint16_t)byte_val;
  origin_terrain = uval;
  if (target_terrain == TERRAIN_OCEAN) goto check_ocean_entry;
  if (target_terrain != TERRAIN_HIGH_SEAS) goto check_land_entry;

check_ocean_entry:
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  if (transport_type_by_offset[unit_offset] < UNIT_TYPE_SHIP_MIN) goto check_board_ship;
  if (transport_type_by_offset[unit_offset] <= UNIT_TYPE_SHIP_MAX) goto check_land_entry;

check_board_ship:
  val = find_or_report_unit_at_tile(destination_x, destination_y);
  target_unit = val;
  /* @casm branch=near */ if (/* @casm form=or */ val < 0) goto finish;
  unit_offset = /* @casm form=imul */ val * UNIT_STRIDE;
  byte_val = unit_owner_by_offset[unit_offset];
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  byte_val ^= unit_owner_by_offset[unit_offset];
  /* @casm branch=near */ if ((byte_val & NATION_INDEX_MASK) != 0) goto finish;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  type_byte = transport_type_by_offset[unit_offset];
  /* @casm form=sub-zero */ unit_offset = (uint16_t)type_byte;
  saved_offset_ax = unit_offset;
  unit_offset <<= 1;
  unit_offset += saved_offset_ax;
  unit_offset <<= 1;
  unit_offset += saved_offset_ax;
  unit_offset <<= 1;
  byte_val = unit_cargo_weight[unit_offset];
  /* @casm form=sub-zero */ uval = (uint16_t)byte_val;
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm order=rtl */ local_find_transport_capacity(target_unit, uval, 0)) == 0) goto finish;

check_land_entry:
  if (target_terrain == TERRAIN_OCEAN) goto check_ship_rules;
  if (target_terrain == TERRAIN_HIGH_SEAS) goto check_ship_rules;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] < UNIT_TYPE_SHIP_MIN) goto check_land_from_ocean;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] > UNIT_TYPE_SHIP_MAX) goto check_land_from_ocean;
  val = (uint16_t)unit_owner_by_offset[unit_offset] & NATION_INDEX_MASK;
  if (val == target_owner) goto check_ship_rules;
  if (target_owner >= EUROPEAN_NATION_COUNT) goto check_ship_rules;
  if (target_owner < 0) goto check_disembark;
  if (target_owner >= EUROPEAN_NATION_COUNT) goto check_disembark;

check_ship_rules:
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] < UNIT_TYPE_SHIP_MIN) goto allow_move;
  /* @casm branch=near */ if (transport_type_by_offset[unit_offset] > UNIT_TYPE_SHIP_MAX) goto allow_move;
  if (target_terrain == TERRAIN_OCEAN) goto check_coastal_block;
  /* @casm branch=near */ if (target_terrain != TERRAIN_HIGH_SEAS) goto check_high_seas;

check_coastal_block:
  byte_val = (uint8_t)screen_read_c_nibble(destination_x, destination_y);
  /* @casm form=dec */ --byte_val;
  if (byte_val != (uint8_t)0) goto coastal_blocked;
  /* @casm branch=near */ goto check_colony_block;
coastal_blocked:
  movement_status = OVL07_STATUS_COASTAL_BLOCK;
  /* @casm branch=near pad=nop */ goto finish;

check_disembark:
  if (target_tribe < 0) goto check_origin_water;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  val = (uint16_t)unit_owner_by_offset[unit_offset] & NATION_INDEX_MASK;
  /* @casm branch=near */ if (val != target_tribe) goto finish;
check_origin_water:
  if (origin_terrain == TERRAIN_OCEAN) goto scan_passengers;
  if (origin_terrain == TERRAIN_HIGH_SEAS) goto scan_passengers;
  val = get_indian_nation_at_tile(origin_x, origin_y);
  /* @casm branch=near */ if (/* @casm form=or */ val < 0) goto finish;

scan_passengers:
  eligible_unit = -1;
  val = unit_index;
  original_unit = val;
  val = find_unit_chain_tail_a(val);
  /* @casm branch=short */ goto passenger_step;
passenger_loop:
  if (/* @casm form=or */ val < 0) goto passenger_done;
  unit_offset = /* @casm form=imul */ val * UNIT_STRIDE;
  saved_offset_ax = unit_offset;
  type_byte = transport_type_by_offset[unit_offset];
  /* @casm form=sub-zero */ unit_offset = (uint16_t)type_byte;
  type_index = unit_offset;
  unit_offset <<= 1;
  unit_offset += type_index;
  unit_offset <<= 1;
  unit_offset += type_index;
  unit_offset <<= 1;
  if (unit_cargo_weight[unit_offset] >= OVL07_CARGO_UNLOADABLE_WEIGHT) goto passenger_next;
  saved_unit_offset = saved_offset_ax;
  byte_val = (uint8_t)(/* @casm order=rtl */ get_unit_combat_strength(unit_index));
  /* @casm form=dir-rm */ if (unit_moves_by_offset[saved_unit_offset] >= byte_val) goto passenger_next;
  eligible_unit = unit_index;
passenger_next:
  val = get_unit_next_link(unit_index);
passenger_step:
  unit_index = val;
  if (eligible_unit < 0) goto passenger_loop;
passenger_done:
  unit_index = original_unit;
  /* @casm branch=near */ if (eligible_unit < 0) goto finish;
  blocking_unit = eligible_unit;
  if (((uint8_t)target_tile & TILE_FLAG_RIVER_MAJOR) == 0) goto status_disembark;
  movement_status = OVL07_STATUS_DISEMBARK_RIVER;
  /* @casm branch=near */ goto finish;
status_disembark:
  movement_status = OVL07_STATUS_DISEMBARK;
  /* @casm branch=near pad=nop */ goto finish;

check_land_from_ocean:
  if (origin_terrain == TERRAIN_OCEAN) goto check_native_landing;
  /* @casm branch=near */ if (origin_terrain != TERRAIN_HIGH_SEAS) goto check_ship_rules;
check_native_landing:
  /* @casm branch=near */ if (target_tribe < 0) goto check_ship_rules;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  val = (uint16_t)unit_owner_by_offset[unit_offset] & NATION_INDEX_MASK;
  /* @casm branch=near */ if (val == target_tribe) goto check_ship_rules;
  movement_status = OVL07_STATUS_NATIVE_LANDING;
  /* @casm branch=short pad=nop */ goto finish;

check_colony_block:
  val = get_colony_owner_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ val < 0) goto check_high_seas;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  owner_byte = unit_owner_by_offset[unit_offset];
  type_index = (uint16_t)owner_byte & NATION_INDEX_MASK;
  if ((int16_t)type_index == val) goto check_high_seas;
  if (transport_type_by_offset[unit_offset] < UNIT_TYPE_WARSHIP_MIN) goto block_colony;
  if (transport_type_by_offset[unit_offset] <= UNIT_TYPE_SHIP_MAX) goto check_high_seas;
block_colony:
  movement_status = OVL07_STATUS_COLONY_BLOCK;
  /* @casm branch=short pad=nop */ goto finish;

check_high_seas:
  if (target_terrain != TERRAIN_HIGH_SEAS) goto allow_move;
  if (origin_terrain != TERRAIN_HIGH_SEAS) goto allow_move;
  val = destination_x;
  if (origin_x >= val) goto allow_move;
  unit_offset = /* @casm form=imul */ unit_index * UNIT_STRIDE;
  if (unit_order_by_offset[unit_offset] == OVL07_ORDER_SAIL_B) goto allow_move;
  if (unit_order_by_offset[unit_offset] == OVL07_ORDER_SAIL_A) goto allow_move;
  movement_status = OVL07_STATUS_HIGH_SEAS;
  /* @casm branch=short */ goto finish;

allow_move:
  allowed = 1;
finish:
  move_and_continue_unit(unit_index, origin_x, origin_y);
done:
  return allowed;
}

/* @casm-func addr=0x10EE seg=0x00C5 size=537 cc=far-caller locals="int16_t result, int16_t chain_cursor, int16_t scan_x, int16_t scan_y, int16_t dest_x, int16_t dialog_result, int16_t dest_y, int16_t found_land" label=ovl_07_thunk_144E */
int16_t move_active_unit_with_feedback(int16_t delta_x, int16_t delta_y) {
  /* @casm frame=enter */
  int16_t result;
  int16_t chain_cursor;
  int16_t scan_x;
  int16_t scan_y;
  int16_t dest_x;
  int16_t dialog_result;
  int16_t dest_y;
  int16_t found_land;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=ax */ uint16_t coord_x;
  /* @casm loc=cx */ uint16_t coord_y;
  /* @casm loc=dx */ int16_t target_x;
  /* @casm loc=ax */ int16_t status;
  /* @casm loc=ax */ int16_t cursor_result;
  /* @casm loc=ax */ int16_t saved_offset;
  /* @casm loc=bl */ uint8_t unit_type;
  /* @casm loc=bx */ uint16_t type_offset;
  /* @casm loc=cx */ uint16_t type_index;
  /* @casm loc=ax */ int16_t scan_limit;

  result = 1;
  /* @casm form=imul */ record_offset = active_unit * UNIT_STRIDE;
  /* @casm form=sub-zero */ coord_x = unit_x_by_offset[record_offset];
  coord_x += delta_x;
  dest_x = coord_x;
  /* @casm form=sub-zero */ coord_y = unit_y_by_offset[record_offset];
  coord_y += delta_y;
  dest_y = coord_y;
  /* @casm form=dir-r */ target_x = coord_x;
  /* @casm form=dir-r */ record_offset = coord_y;
  status = local_evaluate_destination_same_segment(active_unit, target_x, record_offset);
  if (/* @casm form=or */ status == 0) goto read_status;
  /* @casm branch=near */ goto execute_move;

read_status:
  status = movement_status;
  /* @casm branch=near */ goto dispatch_status;

status_blocked:
  {
    /* @casm loc=bx form=lea */ uint8_t *section = game_dialog_section;
    /* @casm loc=ax form=lea */ uint8_t *file = move_blocked_key;
    /* @casm loc=dx form=sub-zero */ uint16_t zero = 0;
    advance_turn_inner_18B88(file, zero, section);
  }
  return result;

status_disembark:
  if (movement_status != OVL07_STATUS_DISEMBARK) goto prompt_disembark_river;
  status = (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(disembark_dialog_key, 3));
  goto check_disembark_choice;
prompt_disembark_river:
  status = (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(disembark_river_dialog_key, 3));
check_disembark_choice:
  dialog_result = status;
  if (/* @casm form=imm16 */ status == OVL07_DIALOG_CONFIRM) goto wake_disembarking_units;
  /* @casm branch=near */ goto done;

wake_disembarking_units:
  recall_unit_to_tile(blocking_unit);
  cursor_result = find_unit_chain_tail_a(active_unit);
  /* @casm branch=short */ goto wake_step;
wake_next:
  cursor_result = get_unit_next_link(chain_cursor);
wake_step:
  chain_cursor = cursor_result;
  if (/* @casm form=or */ cursor_result >= 0) goto wake_unit;
  /* @casm branch=near */ goto execute_move;
wake_unit:
  /* @casm form=imul */ record_offset = cursor_result * UNIT_STRIDE;
  /* @casm form=dir-r */ saved_offset = record_offset;
  unit_type = transport_type_by_offset[record_offset];
  /* @casm form=sub-zero */ type_offset = (uint16_t)unit_type;
  /* @casm form=dir-r */ type_index = type_offset;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += type_index;
  type_offset <<= 1;
  /* @casm form=dir-r */ type_offset += type_index;
  type_offset <<= 1;
  if (unit_cargo_weight[type_offset] >= OVL07_CARGO_UNLOADABLE_WEIGHT) goto wake_next;
  /* @casm form=dir-r */ record_offset = saved_offset;
  unit_order_by_offset[record_offset] = OVL07_ORDER_NONE;
  /* @casm branch=short pad=nop */ goto wake_next;

status_sail_europe:
  if (((uint8_t)game_options & OVL07_GAME_OPT_PEACE) == 0) goto prompt_sail_europe;
  {
    /* @casm loc=bx form=lea */ uint8_t *message = movement_message_13fd;
    runtime_thunk_far_call(message);
  }
  dialog_result = OVL07_DIALOG_CONFIRM;
  /* @casm branch=short pad=nop */ goto check_sail_choice;
prompt_sail_europe:
  dialog_result = dispatch_run_dialog_with_secondary_context(sail_europe_dialog_key, 0);
check_sail_choice:
  if (dialog_result != OVL07_DIALOG_SAIL_EUROPE) goto check_edge_cancel;
  ovl_08_thunk_1208__far_191F_0208();
  (/* @casm form=keep-sp */ show_unit_info_a(active_unit));
  return result;
check_edge_cancel:
  if (movement_status != OVL07_STATUS_EDGE_EUROPE) goto stay_on_high_seas;
  /* @casm branch=near */ goto done;
stay_on_high_seas:
  /* @casm branch=short */ goto execute_move;

status_reveal:
  (/* @casm order=rtl form=keep-sp */ ovl_21_thunk_09BA(/* @casm form=dec */ (/* @casm form=dec */ dest_x - 1) - 1, /* @casm form=dec */ (/* @casm form=dec */ dest_y - 1) - 1, OVL07_BLOCKED_REDRAW_SPAN, OVL07_BLOCKED_REDRAW_SPAN, 1));
  /* @casm pad=nop */ return result;

status_colony_block:
  (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(colony_block_dialog_key, 0));
feedback_return:
  return result;

status_coastal_block:
  (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(coastal_block_dialog_key, 0));
  /* @casm branch=short pad=nop */ goto feedback_return;

status_native_landing:
  (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(native_landing_dialog_key, 0));
  /* @casm branch=short pad=nop */ goto feedback_return;

dispatch_status:
  /* @casm switch=dense form=switch-head pad=nop branch=near */
  switch (status) {
    case OVL07_STATUS_BLOCKED: goto status_blocked;
    case OVL07_STATUS_DISEMBARK: case OVL07_STATUS_DISEMBARK_RIVER: goto status_disembark;
    case OVL07_STATUS_EDGE_EUROPE: case OVL07_STATUS_HIGH_SEAS: goto status_sail_europe;
    case OVL07_STATUS_REVEAL: goto status_reveal;
    case OVL07_STATUS_COLONY_BLOCK: goto status_colony_block;
    case OVL07_STATUS_COASTAL_BLOCK: goto status_coastal_block;
    case OVL07_STATUS_NATIVE_LANDING: goto status_native_landing;
    default: goto done;
  }

execute_move:
  dispatch_execute_unit_movement(active_unit, dest_x, dest_y);
  result = 0;
  set_viewport_target(dest_x, dest_y);
  /* @casm form=imul */ record_offset = active_nation_word * PLAYER_STRIDE;
  /* @casm branch=short */ if ((player_exploration_flags[(uint16_t)record_offset] & OVL07_EXPLORE_LANDFALL_BIT) != 0) goto done;
  found_land = 0;
  scan_limit = dest_y;
  /* @casm form=dec */ --scan_limit;
  scan_y = scan_limit;
  /* @casm branch=short pad=nop */ goto check_landfall_y;
next_landfall_x:
  /* @casm form=inc */ ++scan_x;
check_landfall_x:
  if (found_land != 0) goto next_landfall_y;
  scan_limit = dest_x;
  /* @casm form=inc */ ++scan_limit;
  if (scan_limit < scan_x) goto next_landfall_y;
  status = check_tile_is_ocean(scan_x, scan_y);
  if (/* @casm form=or */ status != 0) goto next_landfall_x;
  /* @casm form=imul */ record_offset = active_nation_word * PLAYER_STRIDE;
  player_exploration_flags[(uint16_t)record_offset] |= OVL07_EXPLORE_LANDFALL_BIT;
  found_land = 1;
  dispatch_ovl01_show_landfall_message();
  /* @casm branch=short */ goto next_landfall_x;
next_landfall_y:
  /* @casm form=inc */ ++scan_y;
check_landfall_y:
  if (found_land != 0) goto done;
  scan_limit = dest_y;
  /* @casm form=inc */ ++scan_limit;
  if (scan_limit < scan_y) goto done;
  scan_limit = dest_x;
  /* @casm form=dec */ --scan_limit;
  scan_x = scan_limit;
  /* @casm branch=short pad=nop */ goto check_landfall_x;

done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x1a1f:0x1a0 label=loc_1308 */
/* @casm-thunk target=0x1a1f:0x1ae label=loc_130D */

/* @casm-func addr=0x1312 seg=0x0000 size=42 cc=far-caller label=ovl_07_thunk_21BC */
void initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner) {
  /* @casm ret=leave */
  creation_counter = 0;
  {
    /* @casm loc=al */ uint8_t kind = (uint8_t)creation_kind;
    creation_kind_byte = kind;
  }
  {
    /* @casm loc=al */ uint8_t owner = (uint8_t)creation_owner;
    creation_owner_byte = owner;
    creation_owner_copy = owner;
  }
  {
    /* @casm loc=al form=sub-zero */ uint8_t zero = 0;
    creation_state_79 = zero;
    creation_state_76 = zero;
    creation_state_7d = zero;
  }
  creation_enabled = 1;
  return;
}

/* @casm-func addr=0x133C seg=0x0000 size=82 cc=far-caller locals="uint16_t new_unit" label=ovl_07_thunk_1A20 */
int16_t create_special_unit(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner) {
  /* @casm frame=enter */
  uint16_t new_unit;
  /* @casm loc=bx */ int16_t unit_offset;

  local_dispatch_initialize_unit_creation_state(creation_kind, creation_owner);
  (/* @casm order=rtl */ set_unit_field1_lo((new_unit = unit_count++), owner));
  /* @casm form=imul */ unit_offset = new_unit * UNIT_STRIDE;
  transport_type_by_offset[unit_offset] = UNIT_TYPE_SPECIAL;
  unit_creation_field_06[unit_offset] = OVL07_SPECIAL_FIELD_06;
  unit_creation_field_07[unit_offset] = OVL07_SPECIAL_FIELD_07;
  transport_holds_by_offset[unit_offset] = 0;
  link_unit_at_tile(new_unit, x, y);
  return new_unit;
}

/* @casm-func addr=0x138E seg=0x0000 size=82 cc=far-caller locals="uint16_t new_unit" label=ovl_07_thunk_21CA */
int16_t create_offmap_unit(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner) {
  /* @casm frame=enter */
  uint16_t new_unit;
  /* @casm loc=bx */ int16_t record_offset;
  /* @casm loc=al */ uint8_t offmap_coordinate;
  /* @casm loc=al */ uint8_t kind;

  (/* @casm order=rtl */ set_unit_field1_lo((new_unit = unit_count++), owner));
  offmap_coordinate = OVL07_OFFMAP_COORD;
  /* @casm form=imul */ record_offset = new_unit * UNIT_STRIDE;
  unit_x_by_offset[record_offset] = offmap_coordinate;
  unit_y_by_offset[record_offset] = offmap_coordinate;
  /* Nonzero unit_kind selects a Caravel (UNIT_TYPE_SHIP_MIN); zero selects Colonist. */
  kind = branchless_nonzero_mask_imm8_u8(unit_kind, UNIT_TYPE_SHIP_MIN);
  transport_type_by_offset[record_offset] = kind;
  unit_creation_field_06[record_offset] = OVL07_SPECIAL_FIELD_06;
  transport_holds_by_offset[record_offset] = 0;
  link_unit_at_tile(new_unit, x, y);
  return new_unit;
}

/* @casm-func addr=0x13E0 seg=0x0000 size=26 cc=far-caller no-prologue label=ovl_07_thunk_1A06 */
void remove_last_special_unit(void) {
  /* @casm loc=ax */ int16_t last;

  if (UnitBeforeCount[unit_count].type != UNIT_TYPE_SPECIAL) goto done;
  last = unit_count;
  /* @casm form=dec */ --last;
  delete_unit_from_array(last);
done:
  return;
}
/* @casm-thunk target=0x1a1f:0x1bc label=loc_13FA */
/* @casm-pad bytes=1 byte=0x00 */
