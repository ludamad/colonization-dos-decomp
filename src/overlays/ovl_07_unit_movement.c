/* Unit movement, embarkation, terrain restrictions and exploration.
 * The CASM directives preserve the original 8086 instruction encodings and
 * stack layouts; the same source compiles as portable C99. Named jumps
 * retain instruction layouts that cannot yet be reproduced by structured C. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern void execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern void move_unit_by_offset(int16_t unit_index, uint8_t *offset_record);
extern int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first);
extern int16_t evaluate_movement_destination(int16_t unit_index, int16_t destination_x, int16_t destination_y);
extern int16_t move_active_unit_with_feedback(int16_t delta_x, int16_t delta_y);
extern void initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner);
extern int16_t create_special_unit(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner);
extern int16_t create_offmap_unit(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner);
extern void remove_last_special_unit(void);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"
#include "../defs/ds_accessors.h"

enum Ovl07Const {
  OVL07_MOVE_COST_PER_POINT = 3,
  OVL07_MOVE_COST_FAST = 1,
  OVL07_NATION_RELATION_STRIDE = 316,
  OVL07_NATION_MOVEMENT_STRIDE = 19,
  OVL07_CARGO_UNLOADABLE_WEIGHT = 99,
  OVL07_CAPITAL_ANGER_MULTIPLIER = 3,
  OVL07_NATIVE_ANGER_BASE = 5,
  OVL07_TRIBE_ALARM_HIGH_OFFSET = 11,
  OVL07_TRIBE_STATE_OFFSET = 3,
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
  OVL07_NO_COLONY = 255,
  OVL07_SPECIAL_SPRITE = 45
};

/* Word-sized nation indices and shared movement/creation state in DS. */
#ifdef __CASM__
/* @casm-mem addr=0x5394 */
extern int16_t order_active_nation;
#else
#define order_active_nation (active_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern uint16_t debug_reveal;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F76 */
extern uint8_t terrain_movement_cost_table[];
#else
#define terrain_movement_cost_table (((uint8_t *)(void *)(g_dos_ds + 0x2F76)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x941C */
extern int16_t census_total_attack_words[4];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5383 */
extern uint8_t game_options_high;
#endif
#ifdef __CASM__
/* @casm-mem addr=0x8D52 */
extern int16_t current_native_id;
#else
#define current_native_id ((*(int16_t *)(void *)&current_colony_id))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x3144 */
extern struct Unit Unit[];
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern int16_t view_nation_word;
#else
#define view_nation_word (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5398 */
extern uint8_t human_nation_byte;
#else
#define human_nation_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x5398)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5372 */
extern uint16_t creation_counter;
#else
#define creation_counter ((((casm_u_u16 *)(void *)(g_dos_ds + 0x5372))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5374 */
extern uint8_t creation_kind_byte;
#else
#define creation_kind_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x5374)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5376 */
extern uint8_t creation_state_76;
#else
#define creation_state_76 ((*(uint8_t *)(void *)(g_dos_ds + 0x5376)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5377 */
extern uint8_t creation_owner_byte;
#else
#define creation_owner_byte ((*(uint8_t *)(void *)(g_dos_ds + 0x5377)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5378 */
extern uint8_t creation_owner_copy;
#else
#define creation_owner_copy ((*(uint8_t *)(void *)(g_dos_ds + 0x5378)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5379 */
extern uint8_t creation_state_79;
#else
#define creation_state_79 ((*(uint8_t *)(void *)(g_dos_ds + 0x5379)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x537B */
extern uint8_t creation_enabled;
#else
#define creation_enabled ((*(uint8_t *)(void *)(g_dos_ds + 0x537B)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x537D */
extern uint8_t creation_state_7d;
#else
#define creation_state_7d ((*(uint8_t *)(void *)(g_dos_ds + 0x537D)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E4E */
extern uint16_t movement_status;
#else
#define movement_status ((((casm_u_u16 *)(void *)(g_dos_ds + 0x9E4E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x9E50 */
extern int16_t blocking_unit;
#else
#define blocking_unit ((((casm_u_i16 *)(void *)(g_dos_ds + 0x9E50))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x83A6 */
extern uint16_t movement_random_seed;
#else
#define movement_random_seed ((((casm_u_u16 *)(void *)(g_dos_ds + 0x83A6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5387 */
extern uint8_t movement_option_87; /* Arrival report suppression flags. */
#else
#define movement_option_87 ((*(uint8_t *)(void *)(g_dos_ds + 0x5387)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x087C */
extern uint8_t game_dialog_section[];
#else
#define game_dialog_section (((uint8_t *)(void *)(g_dos_ds + 0x087C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13A0 */
extern uint8_t movement_message_13a0[]; /* Unit cannot attack. */
#else
#define movement_message_13a0 (((uint8_t *)(void *)(g_dos_ds + 0x13A0)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13AD */
extern uint8_t attack_native_dialog_key[];
#else
#define attack_native_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13AD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13BA */
extern uint8_t attack_euro_dialog_key[];
#else
#define attack_euro_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13BA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13C5 */
extern uint8_t sneak_attack_key[];
#else
#define sneak_attack_key (((uint8_t *)(void *)(g_dos_ds + 0x13C5)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13CB */
extern uint8_t war_human_dialog_key[];
#else
#define war_human_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13CB)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13D7 */
extern uint8_t war_ai_dialog_key[];
#else
#define war_ai_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13D7)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13E2 */
extern uint8_t move_blocked_key[];
#else
#define move_blocked_key (((uint8_t *)(void *)(g_dos_ds + 0x13E2)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13EA */
extern uint8_t disembark_dialog_key[];
#else
#define disembark_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13EA)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13F3 */
extern uint8_t disembark_river_dialog_key[];
#else
#define disembark_river_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x13F3)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x13FD */
extern uint8_t movement_message_13fd[]; /* Sailing unavailable. */
#else
#define movement_message_13fd (((uint8_t *)(void *)(g_dos_ds + 0x13FD)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x140C */
extern uint8_t sail_europe_dialog_key[];
#else
#define sail_europe_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x140C)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1415 */
extern uint8_t colony_block_dialog_key[];
#else
#define colony_block_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1415)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1420 */
extern uint8_t coastal_block_dialog_key[];
#else
#define coastal_block_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1420)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1429 */
extern uint8_t native_landing_dialog_key[];
#else
#define native_landing_dialog_key (((uint8_t *)(void *)(g_dos_ds + 0x1429)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2EBA */
extern uint16_t arrival_name_2eba; /* Wagon arrival text. */
#else
#define arrival_name_2eba ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2EBA))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2DCA */
extern uint16_t arrival_name_2dca; /* Ship arrival text. */
#else
#define arrival_name_2dca ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2DCA))->v))
#endif

/* Resident and same-overlay dispatch stubs. */
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x16c cc=far-caller */
extern int16_t dispatch_ovl12_visit_native_village(int16_t unit_index, int16_t destination_x, int16_t destination_y);
#else
#define dispatch_ovl12_visit_native_village ovl_12_thunk_216C
#endif
/* @casm-stub addr=0x181f:0x9f0 cc=far-caller */
extern int16_t calc_bonuses_inner_18BE0(int16_t x, int16_t y);
#ifdef __CASM__
/* @casm-stub addr=0x181f:0x652 cc=far-caller */
extern int16_t dispatch_run_dialog_with_secondary_context(uint8_t *text_offset, int16_t context);
#else
#define dispatch_run_dialog_with_secondary_context advance_turn_inner_18842
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191f:0xa14 cc=far-caller */
extern void dispatch_ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
#else
extern void ov16_resolve_attack(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
#define dispatch_ov16_resolve_attack ov16_resolve_attack
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x178 cc=far-caller */
extern void dispatch_resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);
#else
extern void resolve_lost_city_rumor(int16_t unit, int16_t tile_x, int16_t tile_y);
#define dispatch_resolve_lost_city_rumor resolve_lost_city_rumor
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x192 cc=far-caller */
extern void dispatch_process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
#else
extern void process_nearby_diplomatic_contacts(int16_t unit_index_arg, int16_t destination_x, int16_t destination_y);
#define dispatch_process_nearby_diplomatic_contacts process_nearby_diplomatic_contacts
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x186 cc=far-caller */
extern void dispatch_ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
#else
extern void ov16_cash_treasure(int16_t treasure_unit, int16_t nation);
#define dispatch_ov16_cash_treasure ov16_cash_treasure
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x142 cc=far-caller */
extern void dispatch_execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y);
#else
void execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y);
#define dispatch_execute_unit_movement execute_unit_movement
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181f:0xf6c cc=far-caller */
extern void dispatch_ovl01_show_landfall_message(void);
#else
extern void ovl01_show_landfall_message(void);
#define dispatch_ovl01_show_landfall_message ovl01_show_landfall_message
#endif
#ifdef __CASM__
/* @casm-stub addr=0x1a1f:0x15e cc=far-caller */
extern int16_t dispatch_colony_entry(int16_t unit, int16_t colony);
#else
extern int16_t handle_unit_enter_colony(int16_t unit_index, int16_t colony_index);
#define dispatch_colony_entry handle_unit_enter_colony
#endif
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x04CA cc=far-caller */
extern void seed_movement_random(uint16_t seed);
#else
#define seed_movement_random call_palette_update
#endif
/* @casm-stub addr=0x181F:0x0074 cc=far-caller */
extern int16_t dispatch_unit_info_append_text(uint16_t text_id);
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t dispatch_text_menu(uint8_t *section, uint8_t *key, uint16_t variant);
/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void dispatch_call_11B4_twice_far(uint8_t __far *text);
#ifdef __CASM__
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
#else
int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first);
int16_t evaluate_movement_destination(int16_t unit_index, int16_t destination_x, int16_t destination_y);
void initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner);
#define local_execute_movement execute_unit_movement
#define local_find_transport_capacity find_transport_capacity
#define local_evaluate_destination_same_segment evaluate_movement_destination
#define local_dispatch_initialize_unit_creation_state initialize_unit_creation_state
#endif

/* Apply movement costs, diplomacy, combat, embarkation, and arrival effects. */
/* @casm-func addr=0x0000 seg=0x0000 size=3101 label=ovl_07_thunk_2142 cc=far-caller save-regs=di,si locals="int16_t target_owner, int16_t colony_index, int16_t target_unit, int16_t show_animation, int16_t arrival_colony, int16_t pad_0c, int16_t pad_0e, int16_t initial_unit_count, int16_t destination_chain, int16_t chain_cursor, int16_t pad_16, int16_t different_owner, int16_t show_movement, int16_t moving_chain, int16_t visibility_flags, int16_t origin_x, int16_t movement_completed, int16_t remaining_moves, int16_t visitor, int16_t origin_y, int16_t has_rumor, int16_t terrain, int16_t pad_2e, int16_t pad_30, int16_t animation_flags, int16_t trade_credit, int16_t has_not_moved, int16_t moving_owner, int16_t pad_3a, int16_t pad_3c, int16_t movement_cost, int16_t pad_40" */
void execute_unit_movement(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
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
  int16_t has_not_moved;
  int16_t moving_owner;
  int16_t movement_cost;
  int16_t working_value;
  int16_t record_offset;
  /* @casm loc=cx */ int16_t scratch_word;
  uint8_t working_byte;
  /* @casm loc=cx */ uint16_t unsigned_word;
  struct Tribe *tribe_ptr;
  int16_t saved_record_offset;
  int16_t visibility_mask;
  uint8_t visibility_shift;
  uint16_t unsigned_offset;
  int16_t destination_is_ocean;
  /* @casm loc=bl */ uint8_t unit_type;

  working_value = -1;
  arrival_colony = working_value;
  working_value -= working_value;
  movement_completed = working_value;
  record_offset = unit_index * UNIT_STRIDE;
  working_value = unit_count;
  initial_unit_count = working_value;
  record_offset = unit_index * UNIT_STRIDE;
  working_byte = ds_unit_x_get(record_offset);
  working_value = (int16_t)working_byte;
  origin_x = working_value;
  working_byte = ds_unit_y_get(record_offset);
  origin_y = (uint16_t)working_byte;

  /* Movement cost is measured in thirds of a movement point. */
  working_value = get_terrain_type_ex(destination_x, destination_y);
  record_offset = working_value;
  terrain = record_offset;
  record_offset <<= TERRAIN_TABLE_SHIFT;
  working_byte = terrain_movement_cost_table[record_offset];
  working_value = (int16_t)working_byte;
  scratch_word = working_value;
  working_value <<= 1;
  working_value += scratch_word;
  movement_cost = working_value;
  if ((((uint8_t)screen_read_b(origin_x, origin_y) & TILE_FLAG_ROAD_OR_RIVER) != 0) && (((uint8_t)screen_read_b(destination_x, destination_y) & TILE_FLAG_ROAD_OR_RIVER) != 0)) {
    movement_cost = OVL07_MOVE_COST_FAST;
  }
  working_value = screen_read_a(origin_x, origin_y);
  if (((uint8_t)working_value & TILE_FLAG_RIVER_MAJOR) != 0) {
    working_value = screen_read_a(destination_x, destination_y);
    if (((uint8_t)working_value & TILE_FLAG_RIVER_MAJOR) != 0) {
      working_value = destination_x;
      if (origin_x != working_value) {
        working_value = destination_y;
        if (origin_y != working_value) goto resolve_tile_owners;
      }
      movement_cost = OVL07_MOVE_COST_FAST;
    }
  }
/* Resolve the owner of the destination before checking entry or combat. */
resolve_tile_owners:
  working_value = ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
  moving_owner = working_value;
  working_value = get_tribe_at_tile(destination_x, destination_y);
  target_owner = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    working_value = movement_cost;
    if (working_value > OVL07_MOVE_COST_PER_POINT) {
      working_value = OVL07_MOVE_COST_PER_POINT;
    }
    movement_cost = working_value;
  }
  working_value = find_or_report_unit_at_tile(destination_x, destination_y);
  target_unit = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    record_offset = working_value * UNIT_STRIDE;
    working_value = ((uint16_t)ds_unit_owner_get((uint16_t)record_offset) & NATION_INDEX_MASK);
    target_owner = working_value;
  }
  if (target_owner >= 0) {
    working_value = moving_owner;
    if (target_owner != working_value) {
      different_owner = 1;
      /* @casm branch=short pad=nop */ goto check_village_visit;
    }
  }
  different_owner = 0;

check_village_visit:
  if (moving_owner < EUROPEAN_NATION_COUNT) {
    working_value = get_european_at_tile(destination_x, destination_y);
    if ((/* @casm form=or */ working_value >= 0) && (/* @casm form=or */ dispatch_ovl12_visit_native_village(unit_index, destination_x, destination_y) != 0)) {
      /* @casm branch=near */ goto finish_or_abort;
    }
  }
  if (((different_owner != 0) && (moving_owner < EUROPEAN_NATION_COUNT)) && (target_owner < EUROPEAN_NATION_COUNT)) {
    working_value = find_colony_at_coords_validated(destination_x, destination_y);
    if (/* @casm form=or */ working_value >= 0) {
      if (/* @casm form=or */ dispatch_colony_entry(unit_index, working_value) != 0) {
        /* @casm branch=near */ goto finish_or_abort;
      }
      working_value = initial_unit_count;
      if (/* @casm form=dir-rm */ unit_count != working_value) {
        /* @casm branch=near */ goto finish_or_abort;
      }
    }
  }
  working_value = get_unit_combat_strength(unit_index);
  working_value = (int16_t)(uint8_t)working_value;
  record_offset = unit_index * UNIT_STRIDE;
  unsigned_word = ds_unit_moves_get((uint16_t)record_offset);
  working_value -= unsigned_word;
  remaining_moves = working_value;
  if (different_owner == 0) {
    /* @casm branch=near */ goto apply_movement_cost;
  }
  if (working_value >= OVL07_MOVE_COST_PER_POINT) goto check_attack_strength;
  if (moving_owner < EUROPEAN_NATION_COUNT) {
    record_offset = moving_owner * PLAYER_STRIDE;
    /* @casm form=dir-rm */ if (ds_player_control_get(record_offset) == PLAYER_CONTROL_HUMAN) goto check_attack_strength;
  }
exhaust_moves_abort:
  update_unit_field_02(unit_index);
  goto finish_or_abort;

check_attack_strength:
  record_offset = unit_index * UNIT_STRIDE;
  unit_type = ds_unit_type_get(record_offset);
  /* @casm form=wide-copy */ working_byte = unit_type;
  record_offset = (int16_t)unit_type;
  /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
  unsigned_word = record_offset;
  record_offset <<= 1;
  record_offset += unsigned_word;
  record_offset <<= 1;
  record_offset += unsigned_word;
  record_offset <<= 1;
  if (ds_unit_type_attack_get((uint16_t)record_offset) != 0) goto check_domain_match;
  if ((working_byte >= UNIT_TYPE_SHIP_MIN) && (working_byte <= UNIT_TYPE_SHIP_MAX)) {
    /* @casm branch=near */ goto finish_or_abort;
  }
  if (moving_owner >= EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto finish_or_abort;
  }
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) {
    /* @casm branch=near */ goto finish_or_abort;
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *cannot_attack = movement_message_13a0;
    ovl_23_thunk_03FE(cannot_attack);
  }
  /* @casm branch=near pad=nop */ goto finish_or_abort;

check_domain_match:
  record_offset = unit_index * UNIT_STRIDE;
  if ((ds_unit_type_get(record_offset) >= UNIT_TYPE_SHIP_MIN) && (ds_unit_type_get(record_offset) <= UNIT_TYPE_SHIP_MAX)) {
    if (terrain == TERRAIN_OCEAN) goto check_peace_option;
    if (terrain == TERRAIN_HIGH_SEAS) goto check_peace_option;
    goto exhaust_moves_abort;
  }
  if (terrain == TERRAIN_OCEAN) {
    /* @casm branch=near */ goto exhaust_moves_abort;
  }
  if (terrain == TERRAIN_HIGH_SEAS) {
    /* @casm branch=near */ goto exhaust_moves_abort;
  }
check_peace_option:
  if ((ds_game_options_low_get() & OVL07_GAME_OPT_PEACE) != 0) {
    working_value = display_lookup_secondary_index;
    if ((moving_owner == working_value) && (target_owner < EUROPEAN_NATION_COUNT)) {
      if (target_owner >= EUROPEAN_NATION_COUNT) {
        /* @casm branch=near */ goto finish_or_abort;
      }
      if (Player[target_owner].control != PLAYER_CONTROL_HUMAN) {
        /* @casm branch=near */ goto finish_or_abort;
      }
    }
  }
  if (target_owner < EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto handle_european_attack;
  }
  working_value = target_owner;
  working_value -= TRIBE_ID_BASE;
  colony_set_current(working_value);
  working_value = ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
  working_value = get_2d_table_word(current_native_id, working_value);
  if (((working_value < TRIBE_RELATION_HOSTILE_THRESHOLD) && (moving_owner < EUROPEAN_NATION_COUNT)) && (Player[moving_owner].control == PLAYER_CONTROL_HUMAN)) {
    working_value = colony_flag_byte_get(moving_owner, target_owner);
    if (((uint8_t)working_value & TRIBE_POLICY_FLAG_WARNED) == 0) {
      working_value = get_type_value_a_cached(target_owner);
      report_tile_owner_value(0, working_value);
      working_value = dispatch_run_dialog_with_secondary_context(attack_native_dialog_key, 1);
      /* @casm form=dec */ --working_value;
      if (working_value != 0) {
        /* @casm branch=near */ goto finish_or_abort;
      }
      colony_flag_or_set(moving_owner, target_owner, TRIBE_POLICY_FLAG_WARNED);
    }
  }
  working_value = (uint8_t)(difficulty);
  working_value += OVL07_NATIVE_ANGER_BASE;
  trade_credit = working_value;
  /* Find the occupied native village at the destination. */
  working_value = calc_bonuses_inner_18BE0(destination_x, destination_y);
  if (/* @casm form=or */ working_value >= 0) {
    set_colony_by_route(working_value);
    trade_credit <<= 1;
    working_value = ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK);
    saved_record_offset = working_value;
    saved_record_offset <<= 1;
    tribe_ptr = current_tribe;
    ((uint8_t *)tribe_ptr + saved_record_offset)[OVL07_TRIBE_ALARM_HIGH_OFFSET] += 1;
    if ((((uint8_t *)tribe_ptr)[OVL07_TRIBE_STATE_OFFSET] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
      working_value = OVL07_CAPITAL_ANGER_MULTIPLIER;
      working_value = (int16_t)((int32_t)working_value * trade_credit);
      trade_credit = working_value;
    }
  }
  (/* @casm order=rtl */ trade_overlay_apply_credit(current_native_id, /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK), trade_credit, 0));
  goto apply_movement_cost;

/* European combat may trigger a treaty warning or declaration of war. */
handle_european_attack:
  if ((moving_owner < EUROPEAN_NATION_COUNT) && (
#ifndef __CASM__
      target_unit >= 0 &&
#endif
      Unit[target_unit].type == UNIT_TYPE_PRIVATEER)) {
    /* @casm branch=near */ goto apply_movement_cost;
  }
  if ((moving_owner < EUROPEAN_NATION_COUNT) && (Unit[unit_index].type == UNIT_TYPE_PRIVATEER)) {
    saved_record_offset = target_owner * OVL07_NATION_RELATION_STRIDE;
    record_offset = moving_owner;
    ds_nation_diplomacy_or(record_offset + saved_record_offset, OVL07_REL_FLAG_PRIVATEER);
    working_value = random_in_range(0, TRIBE_RELATION_LIMIT);
    scratch_word = (uint8_t)difficulty;
    /* @casm form=inc */ ++scratch_word;
    if (working_value >= scratch_word) {
      /* @casm branch=near */ goto apply_movement_cost;
    }
    record_offset = moving_owner;
    record_offset <<= 1;
    working_value = *(uint16_t *)((uint8_t *)census_total_attack_words + record_offset);
    record_offset = target_owner;
    record_offset <<= 1;
    if ((uint16_t)(*(uint16_t *)((uint8_t *)census_total_attack_words + record_offset)) >= (uint16_t)(working_value)) {
      record_offset = moving_owner;
      ds_nation_diplomacy_or(record_offset + saved_record_offset, OVL07_REL_FLAG_HOSTILE);
      /* @casm branch=near pad=nop */ goto apply_movement_cost;
    }
    saved_record_offset = target_owner * OVL07_NATION_RELATION_STRIDE;
    record_offset = moving_owner;
    ds_nation_diplomacy_or(record_offset + saved_record_offset, OVL07_REL_FLAG_WAR);
    goto apply_movement_cost;
  }
  if (moving_owner >= EUROPEAN_NATION_COUNT) {
    /* @casm branch=near */ goto apply_movement_cost;
  }
  if ((moving_owner < EUROPEAN_NATION_COUNT) && (Player[moving_owner].control == PLAYER_CONTROL_HUMAN)) {
    working_value = colony_flag_byte_get(moving_owner, target_owner);
    if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) != 0) {
      working_value = get_type_value_a_cached(target_owner);
      report_tile_owner_value(0, working_value);
      working_value = dispatch_run_dialog_with_secondary_context(attack_euro_dialog_key, 1);
      if (working_value != OVL07_DIALOG_CONFIRM) {
        /* @casm branch=near */ goto finish_or_abort;
      }
    }
  }
  if (moving_owner < EUROPEAN_NATION_COUNT) {
    working_value = colony_flag_byte_get(moving_owner, target_owner);
    if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) != 0) {
      saved_record_offset = moving_owner * OVL07_NATION_RELATION_STRIDE;
      record_offset = target_owner;
      if (ds_nation_rel_aux_get(record_offset + saved_record_offset) != 0) {
        /* @casm branch=near */ goto finish_or_abort;
      }
    }
  }
  if ((target_owner < EUROPEAN_NATION_COUNT) && (Player[target_owner].control == PLAYER_CONTROL_HUMAN)) {
    working_value = colony_flag_byte_get(target_owner, moving_owner);
    if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) != 0) {
      working_value = get_type_value_a_cached(moving_owner);
      report_tile_owner_value(0, working_value);
      set_music_track_with_notify(OVL07_MUSIC_WAR);
      /* @casm loc=bx form=lea */ uint8_t *section = game_dialog_section;
      /* @casm loc=ax form=lea */ uint8_t *key = sneak_attack_key;
      /* @casm form=sub-zero */ visibility_mask = 0;
      dispatch_text_menu(section, key, visibility_mask);
    }
  }
  working_value = colony_flag_byte_get(moving_owner, target_owner);
  if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) == 0) {
    working_value = colony_flag_byte_get(target_owner, moving_owner);
    if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) == 0) {
      /* @casm branch=near */ goto clear_peace_bit;
    }
  }
  if ((moving_owner < EUROPEAN_NATION_COUNT) && (Player[moving_owner].control == PLAYER_CONTROL_HUMAN)) {
    working_value = get_type_value_a_cached(target_owner);
    report_tile_owner_value(0, working_value);
    working_value = get_type_value_a_cached(moving_owner);
    report_tile_owner_value(1, working_value);
    set_music_track_with_notify(OVL07_MUSIC_WAR);
    (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(war_human_dialog_key, 1));
  } else {
    working_value = get_type_value_b_cached(moving_owner);
    report_tile_owner_value(0, working_value);
    working_value = get_type_value_b_cached(target_owner);
    report_tile_owner_value(1, working_value);
    (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(war_ai_dialog_key, 2));
  }
  if ((moving_owner < EUROPEAN_NATION_COUNT) && (Player[moving_owner].control == PLAYER_CONTROL_HUMAN)) {
    working_value = colony_flag_byte_get(target_owner, moving_owner);
    if (((uint8_t)working_value & OVL07_COLONY_FLAG_PEACE) != 0) {
      saved_record_offset = target_owner * OVL07_NATION_RELATION_STRIDE;
      record_offset = moving_owner;
      ds_nation_diplomacy_or(record_offset + saved_record_offset, OVL07_REL_FLAG_WAR);
    }
  }
  colony_flag_and_clear(moving_owner, target_owner, OVL07_COLONY_FLAG_PEACE);
clear_peace_bit:
  saved_record_offset = moving_owner * OVL07_NATION_RELATION_STRIDE;
  record_offset = target_owner;
  ds_nation_diplomacy_and(record_offset + saved_record_offset, OVL07_REL_FLAG_CLEAR_BIT0);

/* Charge movement, including land/water transitions and partial moves. */
apply_movement_cost:
  record_offset = unit_index * UNIT_STRIDE;
  working_value = (int16_t)(ds_unit_moves_get(record_offset) < 1);
  has_not_moved = working_value;
  if (different_owner == 0) {
    working_byte = (uint8_t)movement_cost;
    ds_unit_moves_add((uint16_t)record_offset, working_byte);
    saved_record_offset = record_offset;
    working_value = (/* @casm order=rtl */ check_tile_is_ocean(destination_x, destination_y));
    destination_is_ocean = working_value;
    working_value = (/* @casm order=rtl */ check_tile_is_ocean(origin_x, origin_y));
    if (working_value != destination_is_ocean) {
      working_value = get_indian_nation_at_tile(origin_x, origin_y);
      if (/* @casm form=or */ working_value < 0) {
        working_value = get_indian_nation_at_tile(destination_x, destination_y);
        if (/* @casm form=or */ working_value < 0) {
          working_value = get_unit_combat_strength(unit_index);
          ds_unit_moves_set((uint16_t)saved_record_offset, (uint8_t)working_value);
        }
      }
    }
  }
  working_value = movement_cost;
  if ((remaining_moves < working_value) && (has_not_moved == 0)) {
    seed_movement_random(movement_random_seed);
    if (different_owner == 0) {
      working_value = random_in_range(1, movement_cost);
      if (working_value > remaining_moves) {
        /* @casm branch=near */ goto mark_move_completed;
      }
    }
  }
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto compute_visibility;
#ifdef __CASM__
  working_value = (/* @casm order=rtl */ get_2d_table_word((saved_record_offset = (working_value = (target_owner = (working_value = (int16_t)read_visitor_nibble_hi(destination_x, destination_y))) - TRIBE_ID_BASE)), moving_owner));
#else
  target_owner = (int16_t)read_visitor_nibble_hi(destination_x, destination_y);
  saved_record_offset = (int16_t)(target_owner - TRIBE_ID_BASE);
  working_value = get_2d_table_word(saved_record_offset, moving_owner);
#endif
  if ((target_owner >= EUROPEAN_NATION_COUNT) && (working_value < TRIBE_RELATION_HOSTILE_THRESHOLD)) {
    colony_set_current(saved_record_offset);
    record_offset = unit_index * UNIT_STRIDE;
    working_value = ds_unit_type_get((uint16_t)record_offset);
  }
/* Calculate visibility and decide whether the movement should animate. */
compute_visibility:
  show_movement = debug_reveal;
  record_offset = unit_index * UNIT_STRIDE;
  working_byte = ds_unit_owner_get(record_offset);
  working_byte &= NATION_INDEX_MASK;
  if (working_byte != view_nation) {
    working_value = (int16_t)working_byte;
    saved_record_offset = record_offset;
    working_value = (/* @casm order=rtl */ get_tile_visibility_flags(destination_x, destination_y, working_value));
    visibility_flags = working_value;
    set_chain_flag_bits(unit_index, working_value);
    working_value = ds_unit_owner_get((uint16_t)saved_record_offset);
    visibility_shift = view_nation;
    visibility_mask = OVL07_VISIBILITY_BIT_BASE;
    visibility_mask <<= visibility_shift;
    if ((visibility_mask & working_value) == 0) {
      if (/* @casm form=or */ check_nation_adjacent_to_tile(destination_x, destination_y, view_nation_word) == 0) goto compute_animation;
    }
    show_movement = 1;
  }
compute_animation:
  show_animation = show_movement;
  if (different_owner != 0) goto check_own_nation_display;
  working_byte = Unit[unit_index].owner;
  working_byte &= NATION_INDEX_MASK;
  if (working_byte >= EUROPEAN_NATION_COUNT) {
    /* @casm form=share-tail */ if ((game_options_high & OVL07_MOVE_OPT_SHOW_NATIVE) != 0) goto check_own_nation_display;
    /* @casm branch=short pad=nop */ goto disable_animation;
  }
  if ((game_options_high & OVL07_MOVE_OPT_SHOW_FOREIGN) != 0) goto check_own_nation_display;
disable_animation:
  show_animation = 0;

check_own_nation_display:
  working_byte = Unit[unit_index].owner;
  working_byte &= NATION_INDEX_MASK;
  if (working_byte == view_nation) {
    working_value = 1;
    show_movement = working_value;
    show_animation = working_value;
  }
  if (different_owner == 0) goto execute_noncombat_move;
  if (moving_owner < EUROPEAN_NATION_COUNT) {
    if (Player[moving_owner].control == PLAYER_CONTROL_HUMAN) goto force_combat_redraw;
  }
  if (target_owner >= EUROPEAN_NATION_COUNT) goto resolve_combat;
  if (Player[target_owner].control != PLAYER_CONTROL_HUMAN) goto resolve_combat;
force_combat_redraw:
  show_movement = 1;
resolve_combat:
  dispatch_ov16_resolve_attack(unit_index, destination_x, destination_y, show_movement, 1);
  /* @casm branch=near pad=nop */ goto finish_or_abort;

execute_noncombat_move:
  if (show_movement != 0) {
    set_chain_field1_hi(unit_index, view_nation_word);
  }
  assign_or_detach_unit(unit_index);
  if (show_animation != 0) {
    animation_flags = OVL07_ANIM_FLAGS_OWN;
    working_byte = Unit[unit_index].owner;
    working_byte &= NATION_INDEX_MASK;
    if (working_byte != view_nation) {
      animation_flags = OVL07_ANIM_FLAGS_FOREIGN;
    }
    animate_unit_movement(unit_index, animation_flags, -1, origin_x, origin_y, destination_x, destination_y);
  }
  working_value = find_unit(unit_index);
  moving_chain = working_value;
  /* The original loop enters at its padded bottom test. */
  /* @casm branch=short pad=nop */ goto sentry_step;
  do {
    record_offset = working_value * UNIT_STRIDE;
    ds_unit_order_set((uint16_t)record_offset, OVL07_ORDER_SENTRY);
    working_value = chain_cursor;
sentry_step:
    working_value = get_unit_next_link(working_value);
    chain_cursor = working_value;
  } while (/* @casm form=or */ working_value >= 0);

  working_value = find_or_report_unit_at_tile(destination_x, destination_y);
  working_value = find_unit(working_value);
  destination_chain = working_value;
  if (/* @casm form=or */ working_value >= 0) {
    working_value = check_tile_is_ocean(destination_x, destination_y);
    if (/* @casm form=or */ working_value != 0) {
      working_value = chain_has_native_unit(moving_chain);
      if (/* @casm form=or */ working_value == 0) {
        record_offset = destination_chain * UNIT_STRIDE;
        if (ds_unit_order_get(record_offset) == OVL07_ORDER_SENTRY) {
          ds_unit_order_set(record_offset, OVL07_ORDER_NONE);
        }
        set_chain_movement_status(moving_chain, 1);
        working_value = destination_chain;
        if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {
          recall_unit_to_tile(destination_chain);
        }
      }
    }
  }
  working_value = chain_has_native_unit(unit_index);
  if ((/* @casm form=or */ working_value == 0) && (Unit[unit_index].type != UNIT_TYPE_WAGON_TRAIN)) {
    /* @casm branch=near */ goto update_unit_position;
  }
  working_value = find_colony_at_coords_validated(destination_x, destination_y);
  colony_index = working_value;
  if (/* @casm form=or */ working_value < 0) {
    /* @casm branch=near */ goto update_unit_position;
  }
  record_offset = unit_index * UNIT_STRIDE;
  if (ds_unit_type_get(record_offset) == UNIT_TYPE_WAGON_TRAIN) {
    working_byte = ds_unit_owner_get(record_offset);
    working_byte &= NATION_INDEX_MASK;
    if (working_byte < EUROPEAN_NATION_COUNT) {
      unsigned_offset = ((uint16_t)working_byte) * PLAYER_STRIDE;
      /* @casm form=dir-rm */ if (ds_player_control_get(unsigned_offset) == PLAYER_CONTROL_HUMAN) {
        decode_sound_flags(OVL07_SOUND_WAGON_ARRIVE);
      }
    }
  }
  update_unit_field_02(unit_index);
  Unit[unit_index].aux_16 = 0;
  working_value = unit_index;
  destination_chain = working_value;
  working_value = find_unit_chain_tail_a(working_value);
  /* Start by testing the chain tail, then advance passenger by passenger. */
  /* @casm branch=short pad=nop */ goto arrived_step;
  do {
    record_offset = working_value * UNIT_STRIDE;
    if (ds_unit_order_get((uint16_t)record_offset) == OVL07_ORDER_SENTRY) {
      ds_unit_order_set((uint16_t)record_offset, OVL07_ORDER_NONE);
    }
    working_value = get_unit_next_link(unit_index);
arrived_step:
    unit_index = working_value;
  } while (/* @casm form=or */ working_value >= 0);

  working_value = destination_chain;
  unit_index = working_value;
  record_offset = working_value * UNIT_STRIDE;
  working_byte = ds_unit_owner_get((uint16_t)record_offset);
  working_byte &= NATION_INDEX_MASK;
  if (working_byte != view_nation) goto check_ship_arrival_report;
  saved_record_offset = record_offset;
  (/* @casm order=rtl */ display_and_wait(1));
  unit_type = ds_unit_type_get((uint16_t)saved_record_offset);
  unsigned_offset = (uint16_t)unit_type;
  /* @casm form=shift-add */ unsigned_offset *= UNIT_TYPE_PROPS_STRIDE;
  (/* @casm order=rtl */ dispatch_unit_info_append_text(ds_unit_type_name_res_get(unsigned_offset)));
  if (ds_unit_type_get((uint16_t)saved_record_offset) == UNIT_TYPE_WAGON_TRAIN) {
    (/* @casm form=shared-call order=rtl */ dispatch_unit_info_append_text(arrival_name_2eba));
  } else {
    (/* @casm form=shared-call order=rtl */ dispatch_unit_info_append_text(arrival_name_2dca));
  }
  working_value = colony_index * COLONY_STRIDE;
  {
    uint8_t *colony_name = ds_colony_name_ptr((uint16_t)working_value);
    dispatch_call_11B4_twice_far((uint8_t __far *)colony_name);
  }
  call_chain_02D4_035C(1, 120, 0);

check_ship_arrival_report:
  record_offset = unit_index * UNIT_STRIDE;
  if (((ds_unit_type_get(record_offset) >= UNIT_TYPE_SHIP_MIN) && (ds_unit_type_get(record_offset) <= UNIT_TYPE_SHIP_MAX)) && ((ds_game_options_low_get() & OVL07_GAME_OPT_AUTO_REPORT) != 0)) {
    working_byte = ds_unit_owner_get(record_offset);
    working_byte &= NATION_INDEX_MASK;
    if ((working_byte == human_nation_byte) && ((movement_option_87 & OVL07_GAME_OPT_AUTO_REPORT) == 0)) {
      working_value = colony_index;
      arrival_colony = working_value;
    }
  }
/* Relink the chain, reveal the surrounding map and resolve tile events. */
update_unit_position:
  has_rumor = check_tile_has_rumor(destination_x, destination_y);
  visibility_flags = (get_tile_visibility_flags(destination_x, destination_y, ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK)));
  visitor = (int8_t)read_visitor_nibble_hi(destination_x, destination_y);
  clear_chain_field1_hi(unit_index);
  move_and_continue_unit(unit_index, destination_x, destination_y);
  if (visitor >= 0) {
    set_chain_field1_hi(unit_index, visitor);
  }
  mark_unit_chain_for_directions(unit_index);
  set_chain_flag_bits(unit_index, visibility_flags);
  working_value = check_tile_is_ocean(origin_x, origin_y);
  if (/* @casm form=or */ working_value != 0) {
    working_value = check_tile_is_ocean(destination_x, destination_y);
    if (/* @casm form=or */ working_value == 0) {
      working_value = get_indian_nation_at_tile(destination_x, destination_y);
      if (/* @casm form=or */ working_value < 0) {
        working_value = ((uint16_t)Unit[unit_index].owner & OWNER_VISIBILITY_MASK);
        visibility_flags = working_value;
        working_value = find_or_report_unit_at_tile(origin_x, origin_y);
        if (/* @casm form=or */ working_value >= 0) {
          set_chain_flag_bits(working_value, visibility_flags);
        }
      }
    }
  }
  calc_unit_explore_and_reveal(unit_index);
  if (show_movement != 0) {
    (/* @casm order=rtl */ ovl_21_thunk_09BA(destination_x - OVL07_REDRAW_RADIUS, destination_y - OVL07_REDRAW_RADIUS, OVL07_REDRAW_SPAN, OVL07_REDRAW_SPAN, 1));
  }
  if ((has_rumor != 0) && (moving_owner < EUROPEAN_NATION_COUNT)) {
    dispatch_resolve_lost_city_rumor(unit_index, destination_x, destination_y);
  }
  working_value = initial_unit_count;
  if (/* @casm form=dir-rm */ unit_count != working_value) {
    /* @casm branch=near */ goto finish_or_abort;
  }
  working_value = find_adjacent_colony_owner(destination_x, destination_y, moving_owner);
  if (/* @casm form=or */ working_value != 0) {
    dispatch_process_nearby_diplomatic_contacts(unit_index, destination_x, destination_y);
  }
  if (Unit[unit_index].type != UNIT_TYPE_TREASURE) goto check_arrival_report;
  if (moving_owner >= EUROPEAN_NATION_COUNT) goto check_arrival_report;
  if (Player[moving_owner].control != PLAYER_CONTROL_HUMAN) goto check_arrival_report;
  working_value = get_indian_nation_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ working_value < 0) goto check_arrival_report;
  record_offset = moving_owner * OVL07_NATION_MOVEMENT_STRIDE;
  if ((ds_census_ships_get((uint16_t)record_offset) != 0) && ((ds_game_options_low_get() & OVL07_GAME_OPT_PEACE) == 0)) {
    working_value = get_nation_bit_flag(moving_owner, OVL07_NATION_TREASURE_BIT);
    if (/* @casm form=or */ working_value == 0) goto check_arrival_report;
  }
  working_value = find_colony_at_coords_validated(destination_x, destination_y);
  record_offset = working_value * COLONY_STRIDE;
  if ((ds_colony_bonus_flags_get(record_offset) & OVL07_COLONY_TREASURE_FLAG) != 0) {
    dispatch_ov16_cash_treasure(unit_index, moving_owner);
  }
check_arrival_report:
  if (arrival_colony > 0) {
    turn_overlay_expeditionary_force(arrival_colony);
  }
mark_move_completed:
  movement_completed = 1;

finish_or_abort:
  working_value = initial_unit_count;
  if ((/* @casm form=dir-rm */ unit_count == working_value) && (movement_completed == 0)) {
    Unit[unit_index].order = OVL07_ORDER_NONE;
    if (moving_owner < EUROPEAN_NATION_COUNT) {
      if (Player[moving_owner].control == PLAYER_CONTROL_HUMAN) goto done;
    }
    record_offset = unit_index * UNIT_STRIDE;
    ds_unit_aux16_inc(record_offset);
    if (ds_unit_aux16_get(record_offset) >= OVL07_AI_RETRY_LIMIT) {
      ds_unit_aux16_set(record_offset, 0);
      update_unit_field_02(unit_index);
    }
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Apply signed movement deltas from a motion record. */
/* @casm-func addr=0x0C1E seg=0x0000 size=50 cc=far-caller save-regs=si label=ovl_07_thunk_2150 */
void move_unit_by_offset(int16_t unit_index, uint8_t *offset_record) {
  uint8_t *record = offset_record;
  int16_t delta_x;
  int16_t delta_y;
  /* @casm loc=cx */ uint16_t x;
  /* @casm loc=cx */ uint16_t y;
  /* @casm loc=cl */ uint8_t x_low;
  /* @casm loc=cl */ uint8_t y_low;
  delta_x = (int8_t)record[OVL07_OFFSET_DELTA_X];
  x_low = (/* @casm loc=si form=cache-index */ Unit[unit_index]).x;
  x = (uint16_t)x_low;
  x += delta_x;
  delta_y = (int8_t)record[OVL07_OFFSET_DELTA_Y];
  y_low = (Unit[unit_index]).y;
  y = (uint16_t)y_low;
  delta_y += y;
  (/* @casm order=rtl */ local_execute_movement(unit_index, x, delta_y));
  return;
}
/* @casm-thunk target=0x1a1f:0x142 label=movement_dispatch_thunk */
/* @casm-pad bytes=1 byte=0x00 */

/* Pack passengers into available ship holds and return suitable free capacity. */
/* @casm-func addr=0x0C56 seg=0x0000 size=342 cc=far-caller save-regs=si label=ovl_07_thunk_21A0 locals="int16_t cargo_unassigned, int16_t index, uint8_t free_space[64], int16_t available_capacity, int16_t cargo_weight, int16_t ship_count, int16_t chain_cursor, int16_t remaining_capacity" */
int16_t find_transport_capacity(int16_t unit_index, int16_t required_space, int16_t relink_first) {
  int16_t cargo_unassigned;
  int16_t index;
  uint8_t free_space[64];
  int16_t available_capacity;
  int16_t cargo_weight;
  int16_t ship_count;
  int16_t chain_cursor;
  int16_t remaining_capacity;
  int16_t chain_result;
  uint16_t record_offset;
  int16_t slot_index;
  uint16_t saved_offset;
  /* @casm loc=bl */ uint8_t unit_type;
  uint8_t hold_byte;
  uint16_t occupied;
  uint16_t type_offset;
  /* @casm loc=cx */ uint16_t type_index;
  /* @casm loc=cl */ uint8_t capacity_byte;
  /* @casm loc=cx */ uint16_t available;
  uint8_t required_byte;
  int16_t count;

  /* @casm form=sub-zero */ chain_result = 0;
  available_capacity = chain_result;
  ship_count = chain_result;
  if (relink_first != chain_result) {
    relink_unit_to_chain_head(unit_index);
  }
  /* Collect free capacity from each ship in the chain. */
  chain_result = find_unit_chain_tail_a(unit_index);
  /* The padded initial transfer preserves the original bottom-test layout. */
  /* @casm branch=short pad=nop */ goto test_ship_chain;
  do {
    record_offset = chain_result * UNIT_STRIDE;
    if ((ds_unit_type_get(record_offset) >= UNIT_TYPE_SHIP_MIN) && (ds_unit_type_get(record_offset) <= UNIT_TYPE_SHIP_MAX)) {
      saved_offset = record_offset;
      unit_type = ds_unit_type_get(record_offset);
      slot_index = saved_offset;
      hold_byte = ds_unit_holds_get(slot_index);
      occupied = (uint16_t)hold_byte;
      type_offset = (uint16_t)unit_type;
      /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
      type_index = type_offset;
      type_offset <<= 1;
      type_offset += type_index;
      type_offset <<= 1;
      type_offset += type_index;
      type_offset <<= 1;
      capacity_byte = ds_unit_type_capacity_get(type_offset);
      available = (uint16_t)capacity_byte;
      available -= occupied;
      remaining_capacity = available;
      (void)remaining_capacity;
      slot_index = ship_count;
      capacity_byte = (uint8_t)available;
      free_space[slot_index] = capacity_byte;
      /* @casm form=inc */ ++ship_count;
    }
    chain_result = get_unit_next_link(chain_cursor);
test_ship_chain:
    chain_cursor = chain_result;
  } while (/* @casm form=or */ chain_result >= 0);

  /* Reserve capacity for each non-ship unit that requires transport. */
  chain_result = find_unit_chain_tail_a(unit_index);
  goto test_cargo_chain;
assign_cargo:
  count = ship_count;
  if (index >= count) goto check_unresolved;
  required_byte = (uint8_t)cargo_weight;
  slot_index = index;
  if (free_space[slot_index] >= required_byte) {
    free_space[slot_index] -= required_byte;
    cargo_unassigned = 0;
  }
  /* @casm form=inc */ ++index;
test_unresolved:
  if (cargo_unassigned != 0) goto assign_cargo;
check_unresolved:
  if (cargo_unassigned != 0) {
    /* @casm branch=near */ goto done;
  }
next_cargo:
  chain_result = get_unit_next_link(chain_cursor);
test_cargo_chain:
  chain_cursor = chain_result;
  if (/* @casm form=or */ chain_result >= 0) {
    record_offset = chain_result * UNIT_STRIDE;
    if (ds_unit_type_get(record_offset) >= UNIT_TYPE_SHIP_MIN) {
      if (ds_unit_type_get(record_offset) <= UNIT_TYPE_SHIP_MAX) goto next_cargo;
    }
    record_offset = chain_result * UNIT_STRIDE;
    unit_type = ds_unit_type_get(record_offset);
    type_offset = (uint16_t)unit_type;
    saved_offset = type_offset;
    type_offset <<= 1;
    type_offset += saved_offset;
    type_offset <<= 1;
    type_offset += saved_offset;
    type_offset <<= 1;
    hold_byte = ds_unit_type_weight_get(type_offset);
    occupied = (uint16_t)hold_byte;
    cargo_weight = occupied;
    if ((int16_t)occupied >= OVL07_CARGO_UNLOADABLE_WEIGHT) goto next_cargo;
    cargo_unassigned = 1;
    index = 0;
    goto test_unresolved;
  }
  if (ship_count == 0) goto done;
  if (relink_first != 0) {
    required_byte = (uint8_t)required_space;
    slot_index = ship_count;
    if (*(free_space + slot_index - 1) < required_byte) goto done;
    hold_byte = *(free_space + slot_index - 1);
    occupied = (uint16_t)hold_byte;
    available_capacity = occupied;
    /* @casm pad=nop */ return available_capacity;
  }
  index = 0;
  /* @casm branch=short pad=nop */ goto test_slot;
scan_slot:
  count = ship_count;
  if (index >= count) goto done;
  required_byte = (uint8_t)required_space;
  slot_index = index;
  if (free_space[slot_index] >= required_byte) {
    hold_byte = free_space[slot_index];
    occupied = (uint16_t)hold_byte;
    available_capacity = occupied;
  }
  /* @casm form=inc */ ++index;
test_slot:
  if (available_capacity == 0) goto scan_slot;
done:
  return available_capacity;
}

/* Check terrain, ownership and transport constraints; report failure via movement_status. */
/* @casm-func addr=0x0DAC seg=0x0000 size=834 cc=far-caller reg-args=ax,dx,bx spill-args=destination_y,destination_x,unit_index save-regs=si label=ovl_07_thunk_21AE locals="int16_t pad_02, int16_t target_unit, int16_t target_tile, int16_t origin_terrain, int16_t allowed, int16_t pad_0c, int16_t target_tribe, int16_t eligible_unit, int16_t original_unit, int16_t target_owner, int16_t origin_x, int16_t target_terrain, int16_t origin_y, int16_t pad_1c" */
int16_t evaluate_movement_destination(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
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
  int16_t dest_x_reg = destination_x;
  int16_t working_value;
  uint16_t unsigned_value;
  uint16_t unit_offset;
  uint16_t saved_unit_offset;
  uint16_t saved_offset_ax;
  uint8_t working_byte;
  /* @casm loc=bl */ uint8_t unit_type;
  /* @casm loc=cx */ uint16_t type_index;
  /* @casm loc=cl */ uint8_t owner_byte;

  /* @casm form=sub-zero */ working_value = 0;
  allowed = working_value;
  movement_status = working_value;
  /* @casm branch=near */ if (dest_y_reg < 1) goto done;
  working_value = map_size_y;
  /* @casm form=dec */ --working_value;
  /* @casm branch=near */ if (working_value <= dest_y_reg) goto done;
  working_value = map_size_x;
  /* @casm form=dec */ --working_value;
  if (working_value > dest_x_reg) {
    if (dest_x_reg >= 1) goto inside_map;
  }
  unit_offset = unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (ds_unit_type_get(unit_offset) < UNIT_TYPE_SHIP_MIN) goto done;
  /* @casm branch=near */ if (ds_unit_type_get(unit_offset) > UNIT_TYPE_SHIP_MAX) goto done;
  movement_status = OVL07_STATUS_EDGE_EUROPE;
  return allowed;

inside_map:
  unit_offset = unit_index * UNIT_STRIDE;
  working_byte = ds_unit_x_get(unit_offset);
  unsigned_value = (uint16_t)working_byte;
  origin_x = unsigned_value;
  working_byte = ds_unit_y_get(unit_offset);
  origin_y = (uint16_t)working_byte;
  saved_unit_offset = unit_offset;
  target_owner = (/* @casm order=rtl */ get_tribe_at_tile(dest_x_reg, destination_y));
  target_tribe = check_tile_has_tribe(destination_x, destination_y);
  assign_or_detach_unit(unit_index);

  working_value = screen_read_a(destination_x, destination_y);
  unsigned_value = (uint16_t)(uint8_t)working_value;
  target_tile = unsigned_value;
  working_byte = (uint8_t)target_tile;
  working_byte &= TERRAIN_INDEX_MASK;
  target_terrain = (uint16_t)working_byte;

  working_value = screen_read_a(origin_x, origin_y);
  working_byte = (uint8_t)working_value;
  working_byte &= TERRAIN_INDEX_MASK;
  unsigned_value = (uint16_t)working_byte;
  origin_terrain = unsigned_value;
  if (target_terrain != TERRAIN_OCEAN) {
    if (target_terrain != TERRAIN_HIGH_SEAS) goto check_land_entry;
  }
  unit_offset = unit_index * UNIT_STRIDE;
  if (ds_unit_type_get(unit_offset) >= UNIT_TYPE_SHIP_MIN) {
    if (ds_unit_type_get(unit_offset) <= UNIT_TYPE_SHIP_MAX) goto check_land_entry;
  }
  working_value = find_or_report_unit_at_tile(destination_x, destination_y);
  target_unit = working_value;
  /* @casm branch=near */ if (/* @casm form=or */ working_value < 0) goto finish;
  unit_offset = working_value * UNIT_STRIDE;
  working_byte = ds_unit_owner_get(unit_offset);
  unit_offset = unit_index * UNIT_STRIDE;
  working_byte ^= ds_unit_owner_get(unit_offset);
  /* @casm branch=near */ if ((working_byte & NATION_INDEX_MASK) != 0) goto finish;
  unit_offset = unit_index * UNIT_STRIDE;
  unit_type = ds_unit_type_get(unit_offset);
  unit_offset = (uint16_t)unit_type;
  saved_offset_ax = unit_offset;
  unit_offset <<= 1;
  unit_offset += saved_offset_ax;
  unit_offset <<= 1;
  unit_offset += saved_offset_ax;
  unit_offset <<= 1;
  working_byte = ds_unit_type_weight_get(unit_offset);
  unsigned_value = (uint16_t)working_byte;
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm order=rtl */ local_find_transport_capacity(target_unit, unsigned_value, 0)) == 0) goto finish;

check_land_entry:
  if ((target_terrain != TERRAIN_OCEAN) && (target_terrain != TERRAIN_HIGH_SEAS)) {
    unit_offset = unit_index * UNIT_STRIDE;
    /* @casm branch=near */ if (ds_unit_type_get(unit_offset) < UNIT_TYPE_SHIP_MIN) goto check_land_from_ocean;
    /* @casm branch=near */ if (ds_unit_type_get(unit_offset) > UNIT_TYPE_SHIP_MAX) goto check_land_from_ocean;
    working_value = (uint16_t)ds_unit_owner_get(unit_offset) & NATION_INDEX_MASK;
    if ((working_value != target_owner) && (target_owner < EUROPEAN_NATION_COUNT)) {
      if (target_owner < 0) goto check_disembark;
      if (target_owner >= EUROPEAN_NATION_COUNT) goto check_disembark;
    }
  }
check_ship_rules:
  unit_offset = unit_index * UNIT_STRIDE;
  /* @casm branch=near */ if (ds_unit_type_get(unit_offset) < UNIT_TYPE_SHIP_MIN) goto allow_move;
  /* @casm branch=near */ if (ds_unit_type_get(unit_offset) > UNIT_TYPE_SHIP_MAX) goto allow_move;
  if (target_terrain != TERRAIN_OCEAN) {
    /* @casm branch=near */ if (target_terrain != TERRAIN_HIGH_SEAS) goto check_high_seas;
  }
  working_byte = (uint8_t)screen_read_c_nibble(destination_x, destination_y);
  /* @casm form=dec */ --working_byte;
  if (working_byte == (uint8_t)0) {
    /* @casm branch=near */ goto check_colony_block;
  }
  movement_status = OVL07_STATUS_COASTAL_BLOCK;
  /* @casm branch=near pad=nop */ goto finish;

check_disembark:
  if (target_tribe >= 0) {
    unit_offset = unit_index * UNIT_STRIDE;
    working_value = (uint16_t)ds_unit_owner_get(unit_offset) & NATION_INDEX_MASK;
    /* @casm branch=near */ if (working_value != target_tribe) goto finish;
  }
  if ((origin_terrain != TERRAIN_OCEAN) && (origin_terrain != TERRAIN_HIGH_SEAS)) {
    working_value = get_indian_nation_at_tile(origin_x, origin_y);
    /* @casm branch=near */ if (/* @casm form=or */ working_value < 0) goto finish;
  }
  eligible_unit = -1;
  working_value = unit_index;
  original_unit = working_value;
  working_value = find_unit_chain_tail_a(working_value);
  goto passenger_step;
  do {
    if (/* @casm form=or */ working_value < 0) goto passenger_done;
    unit_offset = working_value * UNIT_STRIDE;
    saved_offset_ax = unit_offset;
    unit_type = ds_unit_type_get(unit_offset);
    unit_offset = (uint16_t)unit_type;
    type_index = unit_offset;
    unit_offset <<= 1;
    unit_offset += type_index;
    unit_offset <<= 1;
    unit_offset += type_index;
    unit_offset <<= 1;
    if (ds_unit_type_weight_get(unit_offset) < OVL07_CARGO_UNLOADABLE_WEIGHT) {
      saved_unit_offset = saved_offset_ax;
      working_byte = (uint8_t)(/* @casm order=rtl */ get_unit_combat_strength(unit_index));
      if (ds_unit_moves_get(saved_unit_offset) < working_byte) {
        eligible_unit = unit_index;
      }
    }
    working_value = get_unit_next_link(unit_index);
passenger_step:
    unit_index = working_value;
  } while (eligible_unit < 0);
passenger_done:
  unit_index = original_unit;
  /* @casm branch=near */ if (eligible_unit < 0) goto finish;
  blocking_unit = eligible_unit;
  if (((uint8_t)target_tile & TILE_FLAG_RIVER_MAJOR) != 0) {
    movement_status = OVL07_STATUS_DISEMBARK_RIVER;
    goto finish;
  }
  movement_status = OVL07_STATUS_DISEMBARK;
  /* @casm branch=near pad=nop */ goto finish;

check_land_from_ocean:
  if (origin_terrain != TERRAIN_OCEAN) {
    /* @casm branch=near */ if (origin_terrain != TERRAIN_HIGH_SEAS) goto check_ship_rules;
  }
  /* @casm branch=near */ if (target_tribe < 0) goto check_ship_rules;
  unit_offset = unit_index * UNIT_STRIDE;
  working_value = (uint16_t)ds_unit_owner_get(unit_offset) & NATION_INDEX_MASK;
  /* @casm branch=near */ if (working_value == target_tribe) goto check_ship_rules;
  movement_status = OVL07_STATUS_NATIVE_LANDING;
  /* @casm branch=short pad=nop */ goto finish;

check_colony_block:
  working_value = get_colony_owner_at_tile(destination_x, destination_y);
  if (/* @casm form=or */ working_value >= 0) {
    unit_offset = unit_index * UNIT_STRIDE;
    owner_byte = ds_unit_owner_get(unit_offset);
    type_index = (uint16_t)owner_byte & NATION_INDEX_MASK;
    if ((int16_t)type_index != working_value) {
      if (ds_unit_type_get(unit_offset) >= UNIT_TYPE_WARSHIP_MIN) {
        if (ds_unit_type_get(unit_offset) <= UNIT_TYPE_SHIP_MAX) goto check_high_seas;
      }
      movement_status = OVL07_STATUS_COLONY_BLOCK;
      /* @casm branch=short pad=nop */ goto finish;
    }
  }
check_high_seas:
  if ((target_terrain == TERRAIN_HIGH_SEAS) && (origin_terrain == TERRAIN_HIGH_SEAS)) {
    working_value = destination_x;
    if (origin_x < working_value) {
      unit_offset = unit_index * UNIT_STRIDE;
      if ((ds_unit_order_get(unit_offset) != OVL07_ORDER_SAIL_B) && (ds_unit_order_get(unit_offset) != OVL07_ORDER_SAIL_A)) {
        movement_status = OVL07_STATUS_HIGH_SEAS;
        goto finish;
      }
    }
  }
allow_move:
  allowed = 1;
finish:
  move_and_continue_unit(unit_index, origin_x, origin_y);
done:
  return allowed;
}

/* Move the active unit or handle the destination status with player feedback. */
/* @casm-func addr=0x10EE seg=0x00C5 size=537 cc=far-caller locals="int16_t result, int16_t chain_cursor, int16_t scan_x, int16_t scan_y, int16_t dest_x, int16_t dialog_result, int16_t dest_y, int16_t found_land" label=ovl_07_thunk_144E */
int16_t move_active_unit_with_feedback(int16_t delta_x, int16_t delta_y) {
  int16_t result;
  int16_t chain_cursor;
  int16_t scan_x;
  int16_t scan_y;
  int16_t dest_x;
  int16_t dialog_result;
  int16_t dest_y;
  int16_t found_land;
  int16_t record_offset;
  uint16_t coord_x;
  /* @casm loc=cx */ uint16_t coord_y;
  int16_t target_x;
  int16_t status;
  int16_t cursor_result;
  int16_t saved_offset;
  /* @casm loc=bl */ uint8_t unit_type;
  uint16_t type_offset;
  /* @casm loc=cx */ uint16_t type_index;
  int16_t scan_limit;

  result = 1;
  record_offset = active_unit * UNIT_STRIDE;
  coord_x = ds_unit_x_get(record_offset);
  coord_x += delta_x;
  dest_x = coord_x;
  coord_y = ds_unit_y_get(record_offset);
  coord_y += delta_y;
  dest_y = coord_y;
  target_x = coord_x;
  record_offset = coord_y;
  status = local_evaluate_destination_same_segment(active_unit, target_x, record_offset);
  if (/* @casm form=or */ status != 0) {
    /* @casm branch=near */ goto execute_move;
  }
  status = movement_status;
  goto dispatch_status;

status_blocked:
  {
    /* @casm loc=bx form=lea */ uint8_t *section = game_dialog_section;
    /* @casm loc=ax form=lea */ uint8_t *file = move_blocked_key;
    /* @casm loc=dx form=sub-zero */ uint16_t zero = 0;
    advance_turn_inner_18B88(file, zero, section);
  }
  return result;

status_disembark:
  if (movement_status == OVL07_STATUS_DISEMBARK) {
    status = (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(disembark_dialog_key, 3));
  } else {
    status = (/* @casm form=shared-call order=rtl */ dispatch_run_dialog_with_secondary_context(disembark_river_dialog_key, 3));
  }
  dialog_result = status;
  if (status != OVL07_DIALOG_CONFIRM) {
    /* @casm branch=near */ goto done;
  }
  recall_unit_to_tile(blocking_unit);
  cursor_result = find_unit_chain_tail_a(active_unit);
  goto wake_step;
wake_next:
  cursor_result = get_unit_next_link(chain_cursor);
wake_step:
  chain_cursor = cursor_result;
  if (/* @casm form=or */ cursor_result < 0) {
    /* @casm branch=near */ goto execute_move;
  }
  record_offset = cursor_result * UNIT_STRIDE;
  saved_offset = record_offset;
  unit_type = ds_unit_type_get(record_offset);
  type_offset = (uint16_t)unit_type;
  type_index = type_offset;
  type_offset <<= 1;
  type_offset += type_index;
  type_offset <<= 1;
  type_offset += type_index;
  type_offset <<= 1;
  if (ds_unit_type_weight_get(type_offset) >= OVL07_CARGO_UNLOADABLE_WEIGHT) goto wake_next;
  record_offset = saved_offset;
  ds_unit_order_set(record_offset, OVL07_ORDER_NONE);
  /* @casm branch=short pad=nop */ goto wake_next;

status_sail_europe:
  if ((ds_game_options_low_get() & OVL07_GAME_OPT_PEACE) != 0) {
    {
      /* @casm loc=bx form=lea */ uint8_t *message = movement_message_13fd;
      runtime_thunk_far_call(message);
    }
    dialog_result = OVL07_DIALOG_CONFIRM;
    /* @casm branch=short pad=nop */ goto check_sail_choice;
  }
  dialog_result = dispatch_run_dialog_with_secondary_context(sail_europe_dialog_key, 0);
check_sail_choice:
  if (dialog_result == OVL07_DIALOG_SAIL_EUROPE) {
    ovl_08_thunk_1208__far_191F_0208();
    (/* @casm form=keep-sp */ show_unit_info_a(active_unit));
    return result;
  }
  if (movement_status == OVL07_STATUS_EDGE_EUROPE) {
    /* @casm branch=near */ goto done;
  }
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
  record_offset = order_active_nation * PLAYER_STRIDE;
  if ((ds_player_explore_get((uint16_t)record_offset) & OVL07_EXPLORE_LANDFALL_BIT) != 0) goto done;
  found_land = 0;
  scan_limit = dest_y;
  /* @casm form=dec */ --scan_limit;
  scan_y = scan_limit;
  /* @casm branch=short pad=nop */ goto check_landfall_y;
next_landfall_x:
  /* @casm form=inc */ ++scan_x;
check_landfall_x:
  if (found_land == 0) {
    scan_limit = dest_x;
    /* @casm form=inc */ ++scan_limit;
    if (scan_limit >= scan_x) {
      status = check_tile_is_ocean(scan_x, scan_y);
      if (/* @casm form=or */ status != 0) goto next_landfall_x;
      record_offset = order_active_nation * PLAYER_STRIDE;
      ds_player_explore_or((uint16_t)record_offset, OVL07_EXPLORE_LANDFALL_BIT);
      found_land = 1;
      dispatch_ovl01_show_landfall_message();
      goto next_landfall_x;
    }
  }
  /* @casm form=inc */ ++scan_y;
check_landfall_y:
  if (found_land == 0) {
    scan_limit = dest_y;
    /* @casm form=inc */ ++scan_limit;
    if (scan_limit >= scan_y) {
      scan_limit = dest_x;
      /* @casm form=dec */ --scan_limit;
      scan_x = scan_limit;
      /* @casm branch=short pad=nop */ goto check_landfall_x;
    }
  }
done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x1a1f:0x1a0 label=transport_capacity_thunk */
/* @casm-thunk target=0x1a1f:0x1ae label=destination_rules_thunk */

/* Reset shared state for the special-unit creation sequence. */
/* @casm-func addr=0x1312 seg=0x0000 size=42 cc=far-caller label=ovl_07_thunk_21BC */
void initialize_unit_creation_state(uint16_t creation_kind, uint16_t creation_owner) {

  creation_counter = 0;
  {
    uint8_t kind = (uint8_t)creation_kind;
    creation_kind_byte = kind;
  }
  {
    uint8_t owner = (uint8_t)creation_owner;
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

/* Append and link a special unit at the given tile. */
/* @casm-func addr=0x133C seg=0x0000 size=82 cc=far-caller locals="uint16_t new_unit" label=ovl_07_thunk_1A20 */
int16_t create_special_unit(uint16_t creation_kind, int16_t x, int16_t y, uint16_t owner, uint16_t creation_owner) {
  uint16_t new_unit;
  int16_t unit_offset;

  local_dispatch_initialize_unit_creation_state(creation_kind, creation_owner);
#ifndef __CASM__
  if ((uint16_t)unit_count >= (uint16_t)COL_PATCH_MAX_UNITS) {
    return -1;
  }
#endif
  (/* @casm order=rtl */ set_unit_field1_lo((new_unit = unit_count++), owner));
  unit_offset = new_unit * UNIT_STRIDE;
  ds_unit_type_set(unit_offset, UNIT_TYPE_SPECIAL);
  ds_unit_colony_id_set(unit_offset, OVL07_NO_COLONY);
  ds_unit_sprite_set(unit_offset, OVL07_SPECIAL_SPRITE);
  ds_unit_holds_set(unit_offset, 0);
  link_unit_at_tile(new_unit, x, y);
  return new_unit;
}

/* Append a colonist or caravel with record_offset-map coordinates. */
/* @casm-func addr=0x138E seg=0x0000 size=82 cc=far-caller locals="uint16_t new_unit" label=ovl_07_thunk_21CA */
int16_t create_offmap_unit(uint16_t unit_kind, int16_t x, int16_t y, uint16_t owner) {
  uint16_t new_unit;
  int16_t record_offset;
  uint8_t offmap_coordinate;
  uint8_t kind;

#ifndef __CASM__
  if ((uint16_t)unit_count >= (uint16_t)COL_PATCH_MAX_UNITS) {
    return -1;
  }
#endif
  (/* @casm order=rtl */ set_unit_field1_lo((new_unit = unit_count++), owner));
  offmap_coordinate = OVL07_OFFMAP_COORD;
  record_offset = new_unit * UNIT_STRIDE;
  ds_unit_x_set(record_offset, offmap_coordinate);
  ds_unit_y_set(record_offset, offmap_coordinate);
  /* Nonzero unit_kind selects a Caravel (UNIT_TYPE_SHIP_MIN); zero selects Colonist. */
  kind = branchless_nonzero_mask_imm8_u8(unit_kind, UNIT_TYPE_SHIP_MIN);
  ds_unit_type_set(record_offset, kind);
  ds_unit_colony_id_set(record_offset, OVL07_NO_COLONY);
  ds_unit_holds_set(record_offset, 0);
  link_unit_at_tile(new_unit, x, y);
  return new_unit;
}

/* Remove the last record only if it is a temporary special unit. */
/* @casm-func addr=0x13E0 seg=0x0000 size=26 cc=far-caller no-prologue label=ovl_07_thunk_1A06 */
void remove_last_special_unit(void) {
  int16_t last;

  if (ds_unit_last_type_get(unit_count) == UNIT_TYPE_SPECIAL) {
    last = unit_count;
    /* @casm form=dec */ --last;
    delete_unit_from_array(last);
  }
  return;
}
/* @casm-thunk target=0x1a1f:0x1bc label=creation_state_thunk */
/* @casm-pad bytes=1 byte=0x00 */
