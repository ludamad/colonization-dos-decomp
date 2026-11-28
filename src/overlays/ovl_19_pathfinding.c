/* Readable standalone C89 source for ovl_19.c (local/coarse pathfinding & movement).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

enum Ovl19Const {
  OVL19_LOCAL_WINDOW_HALF = 8,
  OVL19_LOCAL_WINDOW_SIZE = 16,
  OVL19_LOCAL_WINDOW_SHIFT = 4,
  OVL19_LOCAL_SCORES_BYTES = 0x100,
  OVL19_LOCAL_QUEUE_LIMIT = 0xE1,
  OVL19_LOCAL_NEAR_RANGE = 7,
  OVL19_LOCAL_SCORE_LIMIT_NEAR = 999,
  OVL19_LOCAL_SCORE_LIMIT_COARSE = 998,
  OVL19_COARSE_WIDTH = 15,
  OVL19_COARSE_HEIGHT = 18,
  OVL19_COARSE_SCORES_BYTES = 0x10E,
  OVL19_COARSE_CELL_SHIFT = 2,
  OVL19_COARSE_LINK_LIMIT = 18,
  OVL19_SCORE_INFINITY = 99,
  OVL19_STEP_COST_INFINITY = 0x270F,
  OVL19_FIXED_COST_CLASS_MAX = 3,
  OVL19_FIXED_STEP_COST = 3,
  OVL19_CHEAP_STEP_COST = 1,
  OVL19_FOREIGN_TILE_PENALTY = 8,
  OVL19_LAND_PROBE_UNIT_DELTA = -12,
  OVL19_DEBUG_FLAG_LOCAL = 16,
  OVL19_DEBUG_FLAG_COARSE = 32,
  OVL19_DEBUG_FLAG_STEP = 64,
  OVL19_DEBUG_SCORE_COLOR = 15,
  OVL19_DEBUG_TEXT_COLOR = 12,
  OVL19_DEBUG_TEXT_X = 5,
  OVL19_DEBUG_TEXT_Y = 190,
  OVL19_ZOOM_MAX = 3,
  OVL19_KEY_ZOOM_IN = 88,
  OVL19_KEY_ZOOM_OUT = 90,
  OVL19_ORDER_NONE = 0,
  OVL19_ORDER_AI_GOTO = 11,
  OVL19_SPRITE_NO_WANDER = 57,
  OVL19_UNIT_OFF_Y = 1,
  OVL19_UNIT_OFF_OWNER = 3,
  OVL19_UNIT_OFF_GOTO_X = 9,
  OVL19_UNIT_OFF_GOTO_Y = 10
};

/* Pathfinding state, BFS queues, score grids, and debug globals in DS. */
/* @casm-mem addr=0x0894 */
extern uint8_t path_debug_flags;
/* @casm-mem addr=0x53A2 */
extern int16_t path_show_all;
/* @casm-mem addr=0x5396 */
extern int16_t path_view_nation_word;
/* @casm-mem addr=0x1DD2 */
extern int16_t path_unit_type;
/* @casm-mem addr=0x1DD4 */
extern int16_t path_cost_override;
/* @casm-mem addr=0x1DD6 */
extern int16_t path_nation_filter;
/* @casm-mem addr=0x1DF2 */
extern int16_t show_local_scores;
/* @casm-mem addr=0x1DF4 */
extern int16_t show_coarse_scores;
/* @casm-mem addr=0xA14E */
extern int16_t path_cursor_x;
/* @casm-mem addr=0xA14C */
extern int16_t path_cursor_y;
/* @casm-mem addr=0xA370 */
extern int16_t path_end_score;
/* @casm-mem addr=0x2D1A */
extern int16_t cached_cursor_x;
/* @casm-mem addr=0x2D1C */
extern int16_t cached_cursor_y;
/* @casm-mem addr=0x2D16 */
extern uint16_t queue_write;
/* @casm-mem addr=0x2D18 */
extern uint16_t queue_read;
/* @casm-mem addr=0xA572 */
extern int16_t coarse_ref_x;
/* @casm-mem addr=0xA574 */
extern int16_t coarse_ref_y;
/* @casm-mem addr=0x0184 */
extern int16_t map_zoom;
/* @casm-mem addr=0x017C */
extern int16_t debug_view_x;
/* @casm-mem addr=0x017E */
extern int16_t debug_view_y;
/* @casm-mem addr=0xA162 */
extern uint8_t coarse_scores[270];
/* @casm-mem addr=0xA270 */
extern uint8_t local_scores[256];
/* @casm-mem addr=0xA372 */
extern uint8_t path_queue_x[256];
/* @casm-mem addr=0xA472 */
extern uint8_t path_queue_y[256];
/* @casm-mem addr=0x86F6 */
extern uint8_t coarse_sea_edges[270];
/* @casm-mem addr=0x85E8 */
extern uint8_t coarse_land_edges[270];
/* @casm-mem addr=0x1DD8 */
extern uint8_t local_debug_format[];
/* @casm-mem addr=0x1DF6 */
extern uint8_t coarse_debug_format[];
/* @casm-mem addr=0x1E28 */
extern uint8_t path_msg_near[];
/* @casm-mem addr=0x1E2C */
extern uint8_t path_msg_three[];
/* @casm-mem addr=0x1E32 */
extern uint8_t path_msg_four[];
/* @casm-mem addr=0x1E37 */
extern uint8_t path_msg_five[];
/* @casm-mem addr=0x1E3C */
extern uint8_t path_msg_step[];
/* @casm-mem addr=0x1E40 */
extern uint8_t path_msg_seven[];
/* @casm-mem addr=0x1DCA */
extern uint8_t path_debug_surface[];
/* @casm-stub addr=0x15B2 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl19_call_local_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y);
/* @casm-stub addr=0x15B7 seg=0x0000 cc=far-caller reg-args=ax,dx */
extern int16_t ovl19_call_direction(int16_t delta_x, int16_t delta_y);
/* @casm-stub addr=0x15BC seg=0x0000 cc=far-caller reg-args=ax,dx,bx */
extern int16_t ovl19_call_local_score(int16_t target_x, int16_t target_y, int16_t cost_limit);
/* @casm-stub addr=0x15C1 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl19_call_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y);
/* @casm-mem addr=0x089E */
extern uint16_t path_debug_surface_offset;
/* @casm-mem addr=0x08A0 */
extern uint16_t path_debug_surface_segment;
/* @casm-mem addr=0x5234 */
extern uint8_t unit_cost_class_table[];
/* @casm-mem addr=0x2F76 */
extern uint8_t terrain_movement_cost_table[];
/* @casm-mem addr=0x3144 */
extern uint8_t ovl19_unit_bytes[];
/* @casm-mem addr=0x3146 */
extern uint8_t ovl19_unit_type[];
/* @casm-mem addr=0x3149 */
extern uint8_t ovl19_unit_moves_spent[];
/* @casm-mem addr=0x314B */
extern uint8_t ovl19_unit_sprite[];
/* @casm-mem addr=0x314C */
extern uint8_t ovl19_unit_order[];
/* @casm-mem addr=0x314F */
extern uint8_t ovl19_unit_display_step[];
/* @casm-mem addr=0x543F */
extern uint8_t ovl19_nation_control_bytes[];

struct PathUnitStep {
  uint8_t x;
  uint8_t y;
  uint8_t type;
  uint8_t owner;
  uint8_t reserved_04[1];
  uint8_t moves_spent;
  uint8_t reserved_06[1];
  uint8_t sprite;
  uint8_t order;
  uint8_t goto_x;
  uint8_t goto_y;
  int8_t display_step;
  uint8_t reserved_0c[16];
};
/* @casm-mem addr=0x3144 */
extern struct PathUnitStep PathUnitStep[];

/* Resident formatting, tile query, and same-overlay dispatch stubs. */
/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller */
extern int16_t ovl19_format_local_debug_message(uint8_t *buffer, uint8_t *format, int16_t origin_x, int16_t origin_y, int16_t target_x, int16_t target_y, int16_t limit, int16_t direction);
/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller */
extern int16_t ovl19_format_coarse_debug_message(uint8_t *buffer, uint8_t *format, int16_t direction, int16_t offset_x, int16_t offset_y, int16_t best_x, int16_t best_y, int16_t original_x, int16_t original_y, int16_t start_x, int16_t start_y);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=bx,ax,dx */
extern void ovl19_render_font_string(uint8_t *surface, int16_t x, int16_t y, int16_t flag, uint8_t __far *text, uint16_t surf_off, uint16_t surf_seg);
/* @casm-stub addr=0x181F:0x077E cc=far-caller */
extern void ovl19_notify_path_step(uint8_t *label, int16_t arg1, int16_t arg2, int16_t arg3);
/* @casm-stub addr=0x191F:0x012C cc=far-caller */
extern void ovl19_draw_debug_score(int16_t x, int16_t y, uint16_t score, int16_t color);
/* @casm-stub addr=0x181F:0x0754 cc=far-caller */
extern uint16_t path_tile_flags_word(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x06B4 cc=far-caller */
extern uint16_t path_tile_nibble_word(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x072C cc=far-caller */
extern int16_t ovl19_tile_data_word(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x090C cc=far-caller */
extern int16_t ovl19_combat_strength_word(int16_t unit_index);

/* @casm-func addr=0x0000 seg=0x0000 size=134 cc=near-callee reg-args=ax,dx,bx spill-args=out_x,start_y,start_x locals="int16_t column, int16_t row, int16_t found" label=loc_0000 */
int16_t ovl19_find_matching_tile(int16_t start_x, int16_t start_y, int16_t *out_x, int16_t ocean, int16_t *out_y) {
  /* @casm frame=enter */
  int16_t column;
  int16_t row;
  int16_t found;
  /* @casm loc=ax */ int16_t value = start_x;

  found = 0;
  column = value;
  /* @casm pad=nop */ goto scan_column;

next_row:
  /* @casm form=inc */ ++row;

scan_row:
  if (found != 0) goto next_column;
  value = start_y;
  /* @casm form=inc */ ++value;
  if (value < row) goto next_column;
  value = (/* @casm order=rtl */ check_tile_is_ocean(column, row));
  if (value != ocean) goto next_row;
  if (/* @casm form=or */ value == 0) goto accept_tile;
  {
    /* @casm loc=al */ uint8_t feature = (uint8_t)(/* @casm order=rtl */ screen_read_c_nibble(column, row));
    if ((/* @casm form=dec */ --feature) != (uint8_t)0) goto next_row;
  }

accept_tile:
  value = column;
  *out_x = value;
  value = row;
  *out_y = value;
  found = 1;
  goto next_row;

next_column:
  /* @casm form=inc */ ++column;

scan_column:
  if (found != 0) goto return_found;
  value = start_x;
  /* @casm form=inc */ ++value;
  if (value < column) goto return_found;
  value = start_y;
  row = value;
  goto scan_row;

return_found:
  value = found;
  /* @casm pad=nop */ return value;
}

/* @casm-func addr=0x0086 seg=0x0000 size=108 cc=far-caller reg-args=ax,dx spill-args=delta_y,delta_x locals="int16_t direction, int16_t result" label=ovl_19_thunk_259C */
int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y) {
  /* @casm frame=enter */
  int16_t direction;
  int16_t result;
  /* @casm loc=bx */ int16_t candidate_direction;
  /* @casm loc=ax */ int16_t sign = delta_x;

  result = DIR_NONE;
  if (/* @casm form=or */ sign <= 0) goto clamp_x_nonpositive;
  sign = 1;
  goto store_x_sign;
clamp_x_nonpositive:
  if (/* @casm form=or */ sign < 0) goto clamp_x_negative;
  sign -= sign;
  goto store_x_sign;
clamp_x_negative:
  sign = -1;
store_x_sign:
  delta_x = sign;

  if (delta_y <= 0) goto clamp_y_nonpositive;
  sign = 1;
  /* @casm pad=nop */ goto store_y_sign;
clamp_y_nonpositive:
  if (delta_y < 0) goto clamp_y_negative;
  sign -= sign;
  goto store_y_sign;
clamp_y_negative:
  sign = -1;
store_y_sign:
  delta_y = sign;

  direction = 0;
scan_direction:
  candidate_direction = direction;
  sign = (int8_t)x_offsets[(uint16_t)candidate_direction];
  if (sign != delta_x) goto advance_direction;
  sign = (int8_t)y_offsets[(uint16_t)candidate_direction];
  if (sign != delta_y) goto advance_direction;
  result = candidate_direction;
advance_direction:
  /* @casm form=inc */ ++direction;
  if (direction < DIR_COUNT) goto scan_direction;
  sign = result;
  /* @casm pad=nop */ return sign;
}

/* @casm-func addr=0x00F2 seg=0x0000 size=2068 cc=far-caller reg-args=ax,dx,bx spill-args=cost_limit,target_y,target_x save-regs=si locals="int16_t target_score, int16_t neighbor_x, int16_t neighbor_y, int16_t window_x, int16_t window_y, int16_t current_score, int16_t direction, int16_t fixed_cost, int16_t terrain, int16_t tile_flags, int16_t best_direction, int16_t tile_feature, int16_t queue_x, int16_t step_cost, int16_t sea_unit, int16_t queue_y, int16_t candidate_score, int16_t show_scores, int16_t tile_unit, int16_t candidate_cost, int16_t tile_owner[1], int16_t old_score, int16_t best_score, int16_t debug_key, int16_t delta_y, int16_t delta_x, uint8_t debug_message[80]" label=ovl_19_thunk_25F0 */
int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit) {
  /* @casm frame=enter */
  int16_t target_score;
  int16_t neighbor_x;
  int16_t neighbor_y;
  int16_t window_x;
  int16_t window_y;
  int16_t current_score;
  int16_t direction;
  int16_t fixed_cost;
  int16_t terrain;
  int16_t tile_flags;
  int16_t best_direction;
  int16_t tile_feature;
  int16_t queue_x;
  int16_t step_cost;
  int16_t sea_unit;
  int16_t queue_y;
  int16_t candidate_score;
  int16_t show_scores;
  int16_t tile_unit;
  int16_t candidate_cost;
  int16_t tile_owner[1];
  int16_t old_score;
  int16_t best_score;
  int16_t debug_key;
  int16_t delta_y;
  int16_t delta_x;
  uint8_t debug_message[80];
  /* @casm loc=dx */ int16_t entry_target_y = target_y;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t column;
  /* @casm loc=si */ int16_t row_offset;

  value = show_local_scores;
  show_scores = value;
  if (/* @casm form=or */ value != 0) goto start_window;
  if ((path_debug_flags & OVL19_DEBUG_FLAG_LOCAL) == 0) goto start_window;
  if (/* @casm form=dir-rm */ path_show_all != value) goto enable_local_display;
  value = path_view_nation_word;
  if (/* @casm form=dir-rm */ path_nation_filter != value) goto start_window;
enable_local_display:
  show_scores = 1;

start_window:
  value = path_cursor_x;
  value -= OVL19_LOCAL_WINDOW_HALF;
  window_x = value;
  value = path_cursor_y;
  value -= OVL19_LOCAL_WINDOW_HALF;
  window_y = value;
  if (path_unit_type < UNIT_TYPE_SHIP_MIN) goto land_unit;
  if (path_unit_type > UNIT_TYPE_SHIP_MAX) goto land_unit;
  sea_unit = 1;
  goto classify_cost;
land_unit:
  sea_unit = 0;

classify_cost:
  column = path_unit_type;
  /* Scale by UNIT_TYPE_PROPS_STRIDE (14) via shift-and-add. */
  value = column;
  column <<= 1;
  column += value;
  column <<= 1;
  column += value;
  column <<= 1;
  if (unit_cost_class_table[(uint16_t)column] > OVL19_FIXED_COST_CLASS_MAX) goto variable_terrain_cost;
  value = 1;
  /* @casm pad=nop */ goto store_cost_class;
variable_terrain_cost:
  /* @casm form=sub-zero */ value = 0;
store_cost_class:
  fixed_cost = value;
  path_end_score = 0;

  /* Reuse cached 16x16 BFS wavefront if cursor matches and target was reached. */
  value = path_cursor_x;
  if (/* @casm form=dir-rm */ cached_cursor_x != value) goto reseed_queue;
  value = path_cursor_y;
  if (/* @casm form=dir-rm */ cached_cursor_y != value) goto reseed_queue;
  row_offset = target_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = entry_target_y;
  if (local_scores[(uint16_t)(column + row_offset)] == 0) goto reseed_queue;
  /* @casm branch=near */ goto initialize_best;

reseed_queue:
  value = path_cursor_x;
  cached_cursor_x = value;
  value = path_cursor_y;
  cached_cursor_y = value;
  crt_memset_and_labs(local_scores, 0, OVL19_LOCAL_SCORES_BYTES);
  queue_read = 0;
  {
    /* @casm loc=al */ uint8_t seed = (uint8_t)path_cursor_x;
    path_queue_x[0] = seed;
    seed = (uint8_t)path_cursor_y;
    path_queue_y[0] = seed;
  }
  queue_write = 1;
  row_offset = path_cursor_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = path_cursor_y;
  local_scores[(uint16_t)(column + row_offset)] = 1;
  value = cost_limit;
  path_end_score = value;

pop_local_queue:
  column = queue_read;
  value = (uint8_t)path_queue_x[(uint16_t)column];
  queue_x = value;
  value = (uint8_t)path_queue_y[(uint16_t)column];
  queue_y = value;
  /* @casm form=inc */ ++queue_read;
  row_offset = queue_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = value;
  value = (uint8_t)local_scores[(uint16_t)(column + row_offset)];
  current_score = value;
  if (value > path_end_score) goto advance_wavefront;
  value = queue_x;
  /* @casm branch=near */ if (target_x != value) goto expand_queued_tile;
  value = column;
  if (target_y != value) goto expand_queued_tile;
  value = current_score;
  path_end_score = value;

advance_wavefront:
  value = queue_read;
  if (/* @casm form=dir-rm */ queue_write == value) goto initialize_best;
  if (/* @casm form=imm16 */ value < OVL19_LOCAL_QUEUE_LIMIT) goto pop_local_queue;

initialize_best:
  best_direction = -1;
  value = path_end_score;
  /* @casm branch=near */ if (cost_limit <= value) goto restore_cursor_if_failed;
  value = OVL19_SCORE_INFINITY;
  best_score = value;
  current_score = value;
  value = path_tile_flags_word(target_x, target_y);
  value &= TILE_FLAG_ROAD_OR_RIVER;
  tile_flags = value;
  value = screen_read_a(target_x, target_y);
  value &= TILE_FLAG_RIVER_MAJOR;
  tile_feature = value;
  row_offset = target_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = target_y;
  value = (/* @casm form=sub-zero */ (uint16_t)local_scores[(uint16_t)(column + row_offset)]);
  target_score = value;
  direction = 0;
  /* @casm branch=near pad=nop2 */ goto target_neighbor_loop;

expand_queued_tile:
  value = path_tile_flags_word(queue_x, column);
  value &= TILE_FLAG_ROAD_OR_RIVER;
  tile_flags = value;
  value = screen_read_a(queue_x, queue_y);
  value &= TILE_FLAG_RIVER_MAJOR;
  tile_feature = value;
  direction = 0;
  /* @casm pad=nop */ goto expansion_loop;

abs_expansion_dx:
  value = neighbor_x;
  value -= path_cursor_x;
  value = ~value;
  /* @casm form=inc */ ++value;
check_expansion_x:
  if (/* @casm form=imm16 */ value < OVL19_LOCAL_WINDOW_HALF) goto expansion_check_y;
next_expansion_direction:
  /* @casm form=inc */ ++direction;
expansion_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto advance_wavefront;
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column];
  value += queue_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column];
  value += queue_x;
  neighbor_x = value;
  value -= path_cursor_x;
  delta_x = value;
  if (/* @casm form=or */ value <= 0) goto abs_expansion_dx;
  /* @casm pad=nop */ goto check_expansion_x;

expansion_check_y:
  value = neighbor_y;
  value -= path_cursor_y;
  delta_y = value;
  if (/* @casm form=or */ value > 0) goto expansion_y_abs;
  value = neighbor_y;
  value -= path_cursor_y;
  value = ~value;
  /* @casm form=inc */ ++value;
expansion_y_abs:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_WINDOW_HALF) goto next_expansion_direction;
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_expansion_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  if (/* @casm form=imm16 */ value == TERRAIN_OCEAN) goto expansion_ocean;
  if (/* @casm form=imm16 */ value != TERRAIN_HIGH_SEAS) goto expansion_land;
expansion_ocean:
  delta_x = 1;
  /* @casm pad=nop */ goto validate_expansion_terrain;
expansion_land:
  delta_x = 0;

validate_expansion_terrain:
  value = sea_unit;
  if (delta_x != value) goto expansion_native_owner;
  if (/* @casm form=or */ value == 0) goto expansion_rumor_check;
  {
    /* @casm loc=al */ uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
    if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto expansion_rumor_check;
  }

expansion_native_owner:
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_expansion_direction;
  value = neighbor_x;
  if (target_x != value) goto expansion_origin_x;
  value = neighbor_y;
  if (target_y == value) goto expansion_rumor_check;
expansion_origin_x:
  value = neighbor_x;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_x != value) goto next_expansion_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_y != value) goto next_expansion_direction;

expansion_rumor_check:
  if (path_unit_type < UNIT_TYPE_NATIVE_MIN) goto expansion_cost_init;
  value = check_tile_has_rumor(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_expansion_direction;

expansion_cost_init:
  value = current_score;
  candidate_cost = value;
  if (path_nation_filter < 0) goto expansion_check_owner;
  value = check_tile_has_tribe(neighbor_x, neighbor_y);
  tile_owner[0] = value;
  if (/* @casm form=or */ value < 0) goto expansion_diplomacy;
  /* @casm branch=near */ if (value != path_nation_filter) goto next_expansion_direction;

expansion_diplomacy:
  value = get_nation_diplomacy_target(neighbor_x, neighbor_y, path_nation_filter);
  if (/* @casm form=or */ value < 0) goto expansion_check_owner;
  /* @casm branch=near */ if (path_nation_filter >= EUROPEAN_NATION_COUNT) goto next_expansion_direction;
  if (Player[path_nation_filter].control == PLAYER_CONTROL_HUMAN) goto expansion_foreign_penalty;
  /* @casm branch=near */ goto next_expansion_direction;
expansion_foreign_penalty:
  candidate_cost += OVL19_FOREIGN_TILE_PENALTY;

expansion_check_owner:
  if (path_nation_filter < 0) goto expansion_check_route;
  value = tile_owner[0];
  if (/* @casm form=dir-rm */ path_nation_filter != value) goto expansion_check_route;
  if (/* @casm form=imm16 */ value >= EUROPEAN_NATION_COUNT) goto expansion_check_tribe;
  if (Player[value].control == PLAYER_CONTROL_HUMAN) goto expansion_check_route;
expansion_check_tribe:
  value = get_tribe_at_tile(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value >= 0) goto expansion_check_route;
  value = find_or_report_unit_at_tile(neighbor_x, neighbor_y);
  tile_unit = value;

expansion_check_route:
  if (tile_flags == 0) goto expansion_cost_override;
  if (((uint8_t)screen_read_b(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) != 0) goto expansion_cheap_step;
expansion_cost_override:
  if (path_cost_override == 0) goto expansion_check_feature;
expansion_cheap_step:
  /* @casm form=inc */ ++candidate_cost;
  /* @casm pad=nop */ goto expansion_previous_score;

expansion_check_feature:
  if (tile_feature == 0) goto expansion_check_fixed_cost;
  value = screen_read_a(neighbor_x, neighbor_y);
  if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) == 0) goto expansion_check_fixed_cost;
  value = queue_x;
  if (neighbor_x == value) goto expansion_cheap_step;
  value = queue_y;
  if (neighbor_y == value) goto expansion_cheap_step;

expansion_check_fixed_cost:
  if (fixed_cost == 0) goto expansion_terrain_cost;
  candidate_cost += OVL19_FIXED_STEP_COST;
  goto expansion_previous_score;

expansion_terrain_cost:
  column = terrain;
  column <<= TERRAIN_TABLE_SHIFT;
  value = (uint8_t)terrain_movement_cost_table[(uint16_t)column];
  {
    /* @casm loc=cx */ int16_t base_cost = value;
    value <<= 1;
    value += base_cost;
  }
  candidate_cost += value;

expansion_previous_score:
  row_offset = neighbor_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = neighbor_y;
  value = (/* @casm form=sub-zero */ (uint16_t)local_scores[(uint16_t)(column + row_offset)]);
  old_score = value;
  if (/* @casm form=or */ value == 0) goto enqueue_improvement;
  /* @casm branch=near */ if (value <= candidate_cost) goto next_expansion_direction;

enqueue_improvement:
  {
    /* @casm loc=al */ uint8_t new_score = (uint8_t)candidate_cost;
    row_offset = neighbor_x;
    row_offset -= window_x;
    row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
    row_offset -= window_y;
    local_scores[(uint16_t)(column + row_offset)] = new_score;
    new_score = (uint8_t)neighbor_x;
    row_offset = queue_write;
    path_queue_x[(uint16_t)row_offset] = new_score;
  }
  {
    /* @casm loc=bl */ uint8_t col_lo = (uint8_t)column;
    path_queue_y[(uint16_t)row_offset] = col_lo;
  }
  value = row_offset;
  {
    /* @casm loc=al */ uint8_t next_write = (uint8_t)value;
    /* @casm form=inc */ ++next_write;
    value = (uint16_t)next_write;
  }
  queue_write = value;
  /* @casm branch=near pad=nop */ goto next_expansion_direction;

/* Backtrack from target tile to choose lowest-cost neighboring step. */
target_abs_dx:
  value = neighbor_x;
  value -= path_cursor_x;
  value = ~value;
  /* @casm form=inc */ ++value;
target_check_x:
  if (/* @casm form=imm16 */ value < OVL19_LOCAL_WINDOW_HALF) goto target_check_y;
next_target_direction:
  /* @casm form=inc */ ++direction;
target_neighbor_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto restore_cursor_if_failed;
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column];
  value += target_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column];
  value += target_x;
  neighbor_x = value;
  value -= path_cursor_x;
  delta_y = value;
  if (/* @casm form=or */ value <= 0) goto target_abs_dx;
  /* @casm pad=nop */ goto target_check_x;

target_check_y:
  value = neighbor_y;
  value -= path_cursor_y;
  delta_y = value;
  if (/* @casm form=or */ value > 0) goto target_y_abs;
  value = neighbor_y;
  value -= path_cursor_y;
  value = ~value;
  /* @casm form=inc */ ++value;
target_y_abs:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_WINDOW_HALF) goto next_target_direction;
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_target_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  if (/* @casm form=imm16 */ value == TERRAIN_OCEAN) goto target_ocean;
  if (/* @casm form=imm16 */ value != TERRAIN_HIGH_SEAS) goto target_land;
target_ocean:
  delta_x = 1;
  /* @casm pad=nop */ goto target_validate_terrain;
target_land:
  delta_x = 0;

target_validate_terrain:
  value = sea_unit;
  if (delta_x != value) goto target_native_owner;
  if (/* @casm form=or */ value == 0) goto target_rumor_check;
  {
    /* @casm loc=al */ uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
    if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto target_rumor_check;
  }

target_native_owner:
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_target_direction;
  value = neighbor_x;
  if (target_x != value) goto target_check_origin_x;
  value = neighbor_y;
  if (target_y == value) goto target_rumor_check;
target_check_origin_x:
  value = neighbor_x;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_x != value) goto next_target_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_y != value) goto next_target_direction;

target_rumor_check:
  if (path_unit_type < UNIT_TYPE_NATIVE_MIN) goto target_score_read;
  value = check_tile_has_rumor(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_target_direction;

target_score_read:
  row_offset = neighbor_x;
  row_offset -= window_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  row_offset -= window_y;
  column = neighbor_y;
  value = (/* @casm form=sub-zero */ (uint16_t)local_scores[(uint16_t)(column + row_offset)]);
  candidate_score = value;
  if (path_nation_filter < 0) goto target_score_nonzero;
  value = check_tile_has_tribe(neighbor_x, column);
  tile_owner[0] = value;
  if (/* @casm form=or */ value < 0) goto target_diplomacy;
  /* @casm branch=near */ if (value != path_nation_filter) goto next_target_direction;

target_diplomacy:
  value = get_nation_diplomacy_target(neighbor_x, neighbor_y, path_nation_filter);
  if (/* @casm form=or */ value < 0) goto target_score_nonzero;
  /* @casm branch=near */ if (path_nation_filter >= EUROPEAN_NATION_COUNT) goto next_target_direction;
  if (Player[path_nation_filter].control == PLAYER_CONTROL_HUMAN) goto target_foreign_penalty;
  /* @casm branch=near */ goto next_target_direction;
target_foreign_penalty:
  candidate_score += OVL19_FOREIGN_TILE_PENALTY;

target_score_nonzero:
  /* @casm branch=near */ if (candidate_score == 0) goto next_target_direction;
  value = candidate_score;
  /* @casm branch=near */ if (target_score <= value) goto next_target_direction;
  if (tile_flags == 0) goto target_check_feature;
  if (((uint8_t)screen_read_b(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto target_check_feature;
target_cheap_step:
  step_cost = OVL19_CHEAP_STEP_COST;
  /* @casm pad=nop */ goto target_total_score;

target_check_feature:
  if (tile_feature == 0) goto target_check_fixed_cost;
  value = screen_read_a(neighbor_x, neighbor_y);
  if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) == 0) goto target_check_fixed_cost;
  value = neighbor_x;
  if (target_x == value) goto target_cheap_step;
  value = neighbor_y;
  if (target_y == value) goto target_cheap_step;

target_check_fixed_cost:
  if (fixed_cost == 0) goto target_terrain_cost;
  step_cost = OVL19_FIXED_STEP_COST;
  /* @casm pad=nop */ goto target_total_score;

target_terrain_cost:
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  column = value;
  column <<= TERRAIN_TABLE_SHIFT;
  value = (uint8_t)terrain_movement_cost_table[(uint16_t)column];
  {
    /* @casm loc=cx */ int16_t base_cost = value;
    value <<= 1;
    value += base_cost;
    step_cost = value;
  }

target_total_score:
  value = best_score;
  {
    /* @casm loc=cx */ int16_t step = step_cost;
    candidate_score += step;
  }
  if (candidate_score <= value) goto target_distance_tiebreak;
  /* @casm branch=near */ goto next_target_direction;

target_distance_tiebreak:
  value = find_or_report_unit_at_tile(neighbor_x, neighbor_y);
  tile_unit = value;
  value = calc_weighted_distance_a(path_cursor_x, path_cursor_y, neighbor_x, neighbor_y);
  candidate_cost = value;
  value = best_score;
  if (candidate_score >= value) goto compare_tiebreak;
  value = candidate_score;
  best_score = value;
select_direction:
  value = direction;
  best_direction = value;
  value = candidate_cost;
  current_score = value;
  /* @casm branch=near pad=nop */ goto next_target_direction;
compare_tiebreak:
  value = current_score;
  /* @casm branch=near */ if (candidate_cost >= value) goto next_target_direction;
  /* @casm pad=nop */ goto select_direction;

restore_cursor_if_failed:
  if (best_direction >= 0) goto maybe_render_local;
  value = cached_cursor_x;
  path_cursor_x = value;
  value = cached_cursor_y;
  path_cursor_y = value;

maybe_render_local:
  /* @casm branch=near */ if (show_scores == 0) goto return_local_direction;

render_local_scores:
  value = target_x;
  debug_view_x = value;
  value = target_y;
  debug_view_y = value;
  value = ovl_21_thunk_0E1C(1);
  queue_x = 0;
  goto debug_row_loop;
next_debug_column:
  /* @casm form=inc */ ++queue_y;
debug_column_loop:
  if (queue_y >= OVL19_LOCAL_WINDOW_SIZE) goto next_debug_row;
  value = window_y;
  value += queue_y;
  delta_y = value;
  row_offset = queue_x;
  row_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  column = queue_y;
  if (local_scores[(uint16_t)(column + row_offset)] == 0) goto next_debug_column;
  {
    /* @casm loc=cx */ uint16_t score_val = (uint16_t)local_scores[(uint16_t)(column + row_offset)];
    (/* @casm order=rtl */ ovl19_draw_debug_score(delta_x, value, score_val, OVL19_DEBUG_SCORE_COLOR));
  }
  /* @casm pad=nop */ goto next_debug_column;
next_debug_row:
  /* @casm form=inc */ ++queue_x;
debug_row_loop:
  if (queue_x >= OVL19_LOCAL_WINDOW_SIZE) goto show_local_debug;
  value = window_x;
  value += queue_x;
  delta_x = value;
  queue_y = 0;
  /* @casm pad=nop */ goto debug_column_loop;

show_local_debug:
  ovl19_format_local_debug_message(debug_message, local_debug_format,
                                   path_cursor_x, path_cursor_y,
                                   target_x, target_y, cost_limit, best_direction);
  set_font_colors(0xFFFF, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR);
  (/* @casm form=lea */ ovl19_render_font_string(path_debug_surface, OVL19_DEBUG_TEXT_X, OVL19_DEBUG_TEXT_Y, 0, debug_message, path_debug_surface_offset, path_debug_surface_segment));
  value = read_key();
  debug_key = value;
  value = crt_toupper_check(value);
  debug_key = value;
  /* @casm pad=nop */ goto dispatch_local_key;

zoom_out_local:
  value = map_zoom;
  /* @casm form=dec */ --value;
  if (value >= 0) goto save_local_zoom;
  /* @casm form=sub-zero */ value = 0;
save_local_zoom:
  map_zoom = value;
  /* @casm branch=near */ goto render_local_scores;

zoom_in_local:
  value = map_zoom;
  /* @casm form=inc */ ++value;
  if (/* @casm form=imm16 */ value <= OVL19_ZOOM_MAX) goto save_local_zoom;
  value = OVL19_ZOOM_MAX;
  goto save_local_zoom;

disable_debug:
  /* @casm form=sub-zero */ value = 0;
  show_local_scores = value;
  show_coarse_scores = value;
  goto redraw_local_view;

dispatch_local_key:
  if ((uint16_t)value == OVL19_KEY_ZOOM_OUT) goto zoom_out_local;
  if ((uint16_t)value > OVL19_KEY_ZOOM_OUT) goto redraw_local_view;
  /* @casm switch=dec-chain */ switch ((uint8_t)value) {
    case KEY_ESCAPE: goto disable_debug;
    case OVL19_KEY_ZOOM_IN: goto zoom_in_local;
  }

redraw_local_view:
  value = ovl_21_thunk_0E1C(1);

return_local_direction:
  value = best_direction;
  /* @casm pad=nop */ return value;
}

/* @casm-func addr=0x0906 seg=0x0000 size=168 cc=far-callee reg-args=ax,dx,bx spill-args=target_x locals="int16_t saved_nation, int16_t result, int16_t pad_06, int16_t pad_08, int16_t pad_0a, int16_t pad_0c" label=ovl_19_thunk_227E */
int16_t ovl19_local_path_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y) {
  /* @casm frame=enter */
  int16_t saved_nation;
  int16_t result;
  /* @casm loc=ax */ int16_t value = target_x;

  result = -1;
  value -= origin_x;
  if (/* @casm form=or */ value > 0) goto compare_x_distance_zero;
  value = target_x;
  value -= origin_x;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_x_distance_zero:
  if (/* @casm form=or */ value != 0) goto check_local_range_x;
  value = target_y;
  value -= origin_y;
  if (/* @casm form=or */ value > 0) goto compare_y_distance_zero;
  value = target_y;
  value -= origin_y;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_y_distance_zero:
  if (/* @casm form=or */ value == 0) goto save_distance;

check_local_range_x:
  value = target_x;
  value -= origin_x;
  if (/* @casm form=or */ value > 0) goto compare_x_range;
  value = target_x;
  value -= origin_x;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_x_range:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_WINDOW_HALF) goto return_distance;
  value = target_y;
  value -= origin_y;
  if (/* @casm form=or */ value > 0) goto compare_y_range;
  value = target_y;
  value -= origin_y;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_y_range:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_WINDOW_HALF) goto return_distance;

  value = branchless_select_if_zero_imm8_i16((uint16_t)ocean, OVL19_LAND_PROBE_UNIT_DELTA, UNIT_TYPE_SHIP_MIN);
  path_unit_type = value;
  value = origin_x;
  path_cursor_x = value;
  value = origin_y;
  path_cursor_y = value;
  value = path_nation_filter;
  saved_nation = value;
  path_nation_filter = -1;
  value = target_x;
  origin_x = cost_limit;
  value = ovl19_call_local_score(value, target_y, origin_x);
  result = value;
  value = saved_nation;
  path_nation_filter = value;
  if (result < 0) goto return_distance;
  value = path_end_score;
save_distance:
  result = value;
return_distance:
  value = result;
  return value;
}

/* @casm-func addr=0x09AE seg=0x0000 size=416 cc=near-caller reg-args=ax,dx,bx spill-args=ocean,tile_y,tile_x save-regs=si locals="int16_t candidate_x, int16_t coarse_x, int16_t candidate_y, int16_t coarse_y, int16_t distance, int16_t direction, int16_t best_direction, int16_t base_x, int16_t base_y, int16_t best_distance" label=loc_09AE */
int16_t ovl19_find_connected_coarse_cell(int16_t tile_x, int16_t tile_y, int16_t ocean) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t candidate_x;
  /* @casm init=uninit */ int16_t coarse_x;
  /* @casm init=uninit */ int16_t candidate_y;
  /* @casm init=uninit */ int16_t coarse_y;
  int16_t distance;
  int16_t direction;
  int16_t best_direction;
  int16_t base_x;
  int16_t base_y;
  int16_t best_distance;
  /* @casm loc=ax */ int16_t value = tile_x;
  /* @casm loc=dx */ int16_t coord_y = tile_y;
  /* @casm loc=bx */ int16_t column = ocean;

  best_direction = -1;
  value >>= OVL19_COARSE_CELL_SHIFT;
  base_x = value;
  coord_y >>= OVL19_COARSE_CELL_SHIFT;
  base_y = coord_y;
  if (/* @casm form=or */ column == 0) goto land_base_cell;
  {
    /* @casm loc=si form=imul */ int16_t row_offset = value * OVL19_COARSE_HEIGHT;
    column = coord_y;
    /* @casm form=share-tail */ if (coarse_sea_edges[(uint16_t)(column + row_offset)] == 0) goto try_base_cell;
    /* @casm pad=nop */ goto set_base_dir;
  }
land_base_cell:
  {
    /* @casm loc=si form=imul */ int16_t row_offset = value * OVL19_COARSE_HEIGHT;
    column = coord_y;
    if (coarse_land_edges[(uint16_t)(column + row_offset)] == 0) goto try_base_cell;
  }
set_base_dir:
  best_direction = DIR_NONE;

try_base_cell:
  if (best_direction != DIR_NONE) goto check_coarse_result;
  {
    /* @casm loc=ax */ int16_t sx = base_x;
    sx <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++sx;
    /* @casm loc=dx */ int16_t sy = base_y;
    sy <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++sy;
    value = (/* @casm order=rtl */ ovl19_find_matching_tile(sx, sy, &candidate_x, ocean, &candidate_y));
  }
  if (/* @casm form=or */ value == 0) goto base_cell_failed;
  value = ovl19_call_local_distance(candidate_x, candidate_y, tile_x, OVL19_COARSE_LINK_LIMIT, ocean, tile_y);
  if (/* @casm form=or */ value >= 0) goto check_coarse_result;
base_cell_failed:
  best_direction = -1;

check_coarse_result:
  /* @casm branch=near */ if (best_direction >= 0) goto publish_coarse_cursor;
  best_distance = OVL19_SCORE_INFINITY;
  direction = 0;
  /* @casm pad=nop */ goto coarse_scan_loop;

check_coarse_y:
  if (coarse_y < 0) goto next_coarse_dir;
  if (coarse_y < OVL19_COARSE_HEIGHT) goto check_sea_edge;
next_coarse_dir:
  /* @casm form=inc */ ++direction;
coarse_scan_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto publish_coarse_cursor;
  column = direction;
  value = (int8_t)(y_offsets[(uint16_t)(column)]);
  value += base_y;
  coarse_y = value;
  value = (int8_t)(x_offsets[(uint16_t)(column)]);
  value += base_x;
  coarse_x = value;
  if (/* @casm form=or */ value < 0) goto next_coarse_dir;
  if (value < OVL19_COARSE_WIDTH) goto check_coarse_y;
  goto next_coarse_dir;

check_sea_edge:
  if (ocean == 0) goto check_land_edge;
  {
    /* @casm loc=si form=imul */ int16_t row_offset = value * OVL19_COARSE_HEIGHT;
    column = coarse_y;
    if (coarse_sea_edges[(uint16_t)(column + row_offset)] != 0) goto candidate_pixel;
  }
check_land_edge:
  if (ocean != 0) goto next_coarse_dir;
  {
    /* @casm loc=si form=imul */ int16_t row_offset = value * OVL19_COARSE_HEIGHT;
    column = coarse_y;
    if (coarse_land_edges[(uint16_t)(column + row_offset)] == 0) goto next_coarse_dir;
  }

candidate_pixel:
  {
    /* @casm loc=ax */ int16_t dx = coarse_x;
    dx <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++dx;
    candidate_x = dx;
    dx -= tile_x;
    dx = -dx;
    /* @casm loc=ax */ int16_t dy = column;
    dy <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++dy;
    candidate_y = dy;
    dy -= tile_y;
    dy = -dy;
    value = (/* @casm order=rtl */ weighted_distance_components(dx, dy));
  }
  distance = value;
  /* @casm branch=near */ if (value >= best_distance) goto next_coarse_dir;
  {
    /* @casm loc=cx */ int16_t *out_y_ptr = &candidate_y;
    /* @casm loc=dx */ int16_t sy = candidate_y;
    /* @casm loc=ax */ int16_t sx = candidate_x;
    value = (/* @casm order=rtl */ ovl19_find_matching_tile(sx, sy, &candidate_x, ocean, out_y_ptr));
  }
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto next_coarse_dir;
  value = ovl19_call_local_distance(candidate_x, candidate_y, tile_x, OVL19_COARSE_LINK_LIMIT, ocean, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_coarse_dir;
  value = distance;
  best_distance = value;
  value = direction;
  best_direction = value;
  /* @casm branch=near pad=nop */ goto next_coarse_dir;

publish_coarse_cursor:
  if (best_direction < 0) goto return_cell_found;
  column = best_direction;
  value = (int8_t)(x_offsets[(uint16_t)(column)]);
  value += base_x;
  path_cursor_x = value;
  value = (int8_t)(y_offsets[(uint16_t)(column)]);
  value += base_y;
  path_cursor_y = value;

return_cell_found:
  if (best_direction < 0) goto return_cell_failed;
  value = 1;
  /* @casm pad=nop */ return value;
return_cell_failed:
  value -= value;
  /* @casm pad=nop */ return value;
}

/* @casm-func addr=0x0B4E seg=0x0000 size=1062 cc=far-callee reg-args=ax,dx,bx spill-args=dest_x,start_y,start_x save-regs=si locals="int16_t neighbor_x, int16_t connected, uint8_t debug_message[80], int16_t neighbor_y, int16_t distance_score, int16_t best_pixel_x[1], int16_t direction, int16_t best_pixel_y, int16_t best_found, int16_t best_direction, int16_t queue_x, int16_t queue_y, int16_t sea_unit, int16_t neighbor_score, int16_t show_scores, int16_t original_pixel_x, int16_t adjacency_mask, int16_t original_pixel_y, int16_t distance, int16_t min_score, int16_t debug_key, int16_t grid_index" label=ovl_19_thunk_27D0 */
int16_t ovl19_find_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y) {
  /* @casm frame=enter */
  int16_t neighbor_x;
  int16_t connected;
  uint8_t debug_message[80];
  int16_t neighbor_y;
  /* @casm loc=stack init=uninit */ int16_t distance_score;
  int16_t best_pixel_x[1];
  int16_t direction;
  /* @casm loc=stack init=uninit */ int16_t best_pixel_y;
  int16_t best_found;
  /* @casm loc=stack init=uninit */ int16_t best_direction;
  int16_t queue_x;
  int16_t queue_y;
  int16_t sea_unit;
  int16_t neighbor_score;
  int16_t show_scores;
  /* @casm loc=stack init=uninit */ int16_t original_pixel_x;
  int16_t adjacency_mask;
  /* @casm loc=stack init=uninit */ int16_t original_pixel_y;
  int16_t distance;
  int16_t min_score;
  int16_t debug_key;
  int16_t grid_index;
  /* @casm loc=dx */ int16_t entry_y = start_y;
  /* @casm loc=bx */ uint16_t column = (uint16_t)dest_x;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=cx */ int16_t score;
  /* @casm loc=al */ uint8_t mask;
  /* @casm loc=si */ int16_t row_offset;

  connected = 0;
  value = show_coarse_scores;
  show_scores = value;
  if (/* @casm form=or */ value != 0) goto set_coarse_target;
  if ((path_debug_flags & OVL19_DEBUG_FLAG_COARSE) == 0) goto set_coarse_target;
  if (/* @casm form=dir-rm */ path_show_all != value) goto enable_coarse_debug;
  value = path_view_nation_word;
  if (/* @casm form=dir-rm */ path_nation_filter != value) goto set_coarse_target;
enable_coarse_debug:
  show_scores = 1;

set_coarse_target:
  value = column;
  path_cursor_x = value;
  value = dest_y;
  path_cursor_y = value;
  if (path_unit_type < UNIT_TYPE_SHIP_MIN) goto land_coarse_unit;
  if (path_unit_type > UNIT_TYPE_SHIP_MAX) goto land_coarse_unit;
  sea_unit = 1;
  goto check_start_cell;
land_coarse_unit:
  sea_unit = 0;

check_start_cell:
  value = start_x;
  column = sea_unit;
  value = ovl19_find_connected_coarse_cell(value, entry_y, column);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto restore_dest_cursor;
  value = path_cursor_x;
  coarse_ref_x = value;
  start_x = value;
  value = path_cursor_y;
  coarse_ref_y = value;
  start_y = value;
  value = ovl19_find_connected_coarse_cell(dest_x, dest_y, sea_unit);

  /* Flood-fill the 15x18 coarse connectivity graph from destination to start. */
  crt_memset_and_labs(coarse_scores, 0, OVL19_COARSE_SCORES_BYTES);
  queue_read = 0;
  {
    /* @casm loc=al */ uint8_t seed_x = (uint8_t)path_cursor_x;
    path_queue_x[0] = seed_x;
  }
  {
    /* @casm loc=al */ uint8_t seed_y = (uint8_t)path_cursor_y;
    path_queue_y[0] = seed_y;
  }
  queue_write = 1;
  /* @casm form=imul */ row_offset = path_cursor_x * OVL19_COARSE_HEIGHT;
  column = path_cursor_y;
  coarse_scores[(uint16_t)(column + row_offset)] = 1;

pop_coarse_queue:
  column = queue_read;
  value = (uint8_t)path_queue_x[(uint16_t)column];
  queue_x = value;
  value = (uint8_t)path_queue_y[(uint16_t)column];
  queue_y = value;
  {
    /* @casm loc=bl */ uint8_t next = (uint8_t)column;
    /* @casm form=inc */ ++next;
    /* @casm form=sub-zero */ column = (uint16_t)next;
    queue_read = column;
  }
  value = queue_x;
  if (/* @casm form=dir-rm */ start_x != value) goto read_coarse_score;
  value = queue_y;
  if (/* @casm form=dir-rm */ start_y != value) goto read_coarse_score;
  connected = 1;
  /* @casm branch=near pad=nop */ goto finish_coarse_search;

restore_dest_cursor:
  value = dest_x;
  path_cursor_x = value;
  value = dest_y;
  path_cursor_y = value;
  /* @casm branch=near pad=nop */ goto preserve_local_debug_flag;

read_coarse_score:
  /* @casm form=imul */ column = queue_x * OVL19_COARSE_HEIGHT;
  column += queue_y;
  value = (uint8_t)coarse_scores[(uint16_t)column];
  distance_score = value;
  grid_index = column;
  if (sea_unit == 0) goto coarse_land_mask;
  mask = coarse_sea_edges[(uint16_t)column];
  /* @casm branch=short pad=nop */ goto store_coarse_mask;
coarse_land_mask:
  /* @casm form=imul */ row_offset = queue_x * OVL19_COARSE_HEIGHT;
  column = queue_y;
  mask = coarse_land_edges[(uint16_t)(column + row_offset)];
store_coarse_mask:
  value = (/* @casm form=sub-zero */ (int16_t)mask);
  adjacency_mask = value;
  direction = 0;

coarse_flood_loop:
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)direction;
    /* @casm loc=ax */ int16_t bit = 1;
    bit <<= shift;
    if ((adjacency_mask & bit) == 0) goto next_coarse_direction;
  }
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column];
  value += queue_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column];
  value += queue_x;
  neighbor_x = value;
  /* @casm form=imul */ row_offset = value * OVL19_COARSE_HEIGHT;
  column = neighbor_y;
  if (coarse_scores[(uint16_t)(column + row_offset)] != 0) goto next_coarse_direction;
  {
    /* @casm loc=cl */ uint8_t next_score = (uint8_t)distance_score;
    /* @casm form=inc */ ++next_score;
    coarse_scores[(uint16_t)(column + row_offset)] = next_score;
  }
  row_offset = queue_write;
  path_queue_x[(uint16_t)row_offset] = (uint8_t)value;
  {
    /* @casm loc=bl */ uint8_t y_byte = (uint8_t)column;
    path_queue_y[(uint16_t)row_offset] = y_byte;
  }
  value = row_offset;
  {
    /* @casm loc=al */ uint8_t next_write = (uint8_t)value;
    /* @casm form=inc */ ++next_write;
    value = (uint16_t)next_write;
    queue_write = value;
  }
next_coarse_direction:
  /* @casm form=inc */ ++direction;
  if (direction < DIR_COUNT) goto coarse_flood_loop;
  if (connected != 0) goto finish_coarse_search;
  value = queue_read;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ queue_write != value) goto pop_coarse_queue;

finish_coarse_search:
  best_found = 0;
  /* @casm branch=near */ if (connected == 0) goto select_cursor;
  min_score = OVL19_SCORE_INFINITY;
  best_direction = -1;
  if (sea_unit == 0) goto coarse_start_land_mask;
  /* @casm form=imul */ row_offset = start_x * OVL19_COARSE_HEIGHT;
  column = start_y;
  mask = coarse_sea_edges[(uint16_t)(column + row_offset)];
  /* @casm branch=short */ goto store_start_mask;
coarse_start_land_mask:
  /* @casm form=imul */ row_offset = start_x * OVL19_COARSE_HEIGHT;
  column = start_y;
  mask = coarse_land_edges[(uint16_t)(column + row_offset)];
store_start_mask:
  value = (/* @casm form=sub-zero */ (int16_t)mask);
  adjacency_mask = value;
  direction = 0;
  /* @casm branch=short pad=nop */ goto best_coarse_loop;

compare_equal_coarse_score:
  value = min_score;
  if (score != value) goto next_best_coarse_dir;
  {
    /* @casm loc=ax */ int16_t pixel_x;
    /* @casm loc=ax */ int16_t pixel_y;
    pixel_x = neighbor_x;
    pixel_x <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_x;
    pixel_y = column;
    pixel_y <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_y;
    value = (/* @casm order=rtl */ calc_weighted_distance_a(dest_x, dest_y, pixel_x, pixel_y));
  }
  distance = value;
  if (value >= distance_score) goto next_best_coarse_dir;
  score = direction;
  best_direction = score;
save_tiebreak:
  distance_score = value;
next_best_coarse_dir:
  /* @casm form=inc */ ++direction;
best_coarse_loop:
  if (direction >= DIR_COUNT) goto publish_best_pixel;
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)direction;
    /* @casm loc=ax */ int16_t bit = 1;
    bit <<= shift;
    if ((adjacency_mask & bit) == 0) goto next_best_coarse_dir;
  }
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column];
  value += start_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column];
  value += start_x;
  neighbor_x = value;
  /* @casm form=imul */ row_offset = value * OVL19_COARSE_HEIGHT;
  column = neighbor_y;
  score = (uint8_t)coarse_scores[(uint16_t)(column + row_offset)];
  neighbor_score = score;
  if (/* @casm form=or */ score == 0) goto next_best_coarse_dir;
  if (score >= min_score) goto compare_equal_coarse_score;
  min_score = score;
  score = direction;
  best_direction = score;
  {
    /* @casm loc=ax */ int16_t pixel_x = value;
    pixel_x <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_x;
    /* @casm loc=bx */ int16_t pixel_y = column;
    pixel_y <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_y;
    value = (/* @casm order=rtl */ calc_weighted_distance_a(dest_x, dest_y, pixel_x, pixel_y));
  }
  /* @casm pad=nop */ goto save_tiebreak;

publish_best_pixel:
  if (best_direction < 0) goto select_cursor;
  column = best_direction;
  value = (int8_t)y_offsets[(uint16_t)column];
  value += start_y;
  value <<= OVL19_COARSE_CELL_SHIFT;
  /* @casm form=inc */ ++value;
  best_pixel_y = value;
  score = value;
  value = (int8_t)x_offsets[(uint16_t)column];
  value += start_x;
  value <<= OVL19_COARSE_CELL_SHIFT;
  /* @casm form=inc */ ++value;
  best_pixel_x[0] = value;
  original_pixel_x = value;
  original_pixel_y = score;
  best_found = 1;
  {
    /* @casm loc=dx */ int16_t *out_y = &best_pixel_y;
    value = (/* @casm order=rtl */ ovl19_find_matching_tile(value, score, best_pixel_x, sea_unit, out_y));
  }

select_cursor:
  if (best_found == 0) goto select_dest_cursor;
  value = best_pixel_x[0];
  path_cursor_x = value;
  value = best_pixel_y;
  goto store_cursor_y;
select_dest_cursor:
  value = dest_x;
  path_cursor_x = value;
  value = dest_y;
store_cursor_y:
  path_cursor_y = value;
  /* @casm branch=near */ if (show_scores == 0) goto preserve_local_debug_flag;

render_coarse_scores:
  value = start_x;
  debug_view_x = value;
  value = start_y;
  debug_view_y = value;
  value = ovl_21_thunk_0E1C(1);
  queue_y = 0;
  goto coarse_debug_y_loop;
next_debug_x:
  /* @casm form=inc */ ++queue_x;
coarse_debug_x_loop:
  if (queue_x >= OVL19_COARSE_WIDTH) goto next_debug_y;
  /* @casm form=imul */ row_offset = queue_x * OVL19_COARSE_HEIGHT;
  column = queue_y;
  if (coarse_scores[(uint16_t)(column + row_offset)] == 0) goto next_debug_x;
  {
    /* @casm loc=ax */ int16_t pixel_x;
    /* @casm loc=bx */ int16_t pixel_y;
    /* @casm loc=ax */ uint16_t score_val;
    pixel_x = queue_x;
    pixel_x <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_x;
    pixel_y = column;
    pixel_y <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++pixel_y;
    score_val = (uint16_t)coarse_scores[(uint16_t)(column + row_offset)];
    (/* @casm order=rtl */ ovl19_draw_debug_score(pixel_x, pixel_y, score_val, OVL19_DEBUG_SCORE_COLOR));
  }
  /* @casm pad=nop */ goto next_debug_x;
next_debug_y:
  /* @casm form=inc */ ++queue_y;
coarse_debug_y_loop:
  if (queue_y >= OVL19_COARSE_HEIGHT) goto show_coarse_debug;
  queue_x = 0;
  goto coarse_debug_x_loop;

show_coarse_debug:
  (/* @casm order=rtl */ ovl19_format_coarse_debug_message(debug_message, coarse_debug_format,
      best_direction, (int8_t)x_offsets[(uint16_t)best_direction], (int8_t)y_offsets[(uint16_t)best_direction],
      best_pixel_x[0], best_pixel_y, original_pixel_x, original_pixel_y, start_x << OVL19_COARSE_CELL_SHIFT, start_y << OVL19_COARSE_CELL_SHIFT));
  set_font_colors(0xFFFF, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR);
  (/* @casm form=lea */ ovl19_render_font_string(path_debug_surface, OVL19_DEBUG_TEXT_X, OVL19_DEBUG_TEXT_Y, 0, debug_message, path_debug_surface_offset, path_debug_surface_segment));
  value = read_key();
  debug_key = value;
  value = crt_toupper_check(value);
  debug_key = value;
  goto dispatch_coarse_key;

zoom_out_coarse:
  value = map_zoom;
  /* @casm form=dec */ --value;
  if (value >= 0) goto save_coarse_zoom;
  value -= value;
save_coarse_zoom:
  map_zoom = value;
  /* @casm branch=near */ goto render_coarse_scores;
zoom_in_coarse:
  value = map_zoom;
  /* @casm form=inc */ ++value;
  if (/* @casm form=imm16 */ value <= OVL19_ZOOM_MAX) goto save_coarse_zoom;
  value = OVL19_ZOOM_MAX;
  goto save_coarse_zoom;
disable_coarse_debug:
  /* @casm form=sub-zero */ value = 0;
  show_scores = value;
  show_local_scores = value;
  show_coarse_scores = value;
  /* @casm pad=nop */ goto redraw_coarse_view;

dispatch_coarse_key:
  if ((uint16_t)value == OVL19_KEY_ZOOM_OUT) goto zoom_out_coarse;
  if ((uint16_t)value > OVL19_KEY_ZOOM_OUT) goto redraw_coarse_view;
  {
    /* @casm loc=al */ uint8_t key = (uint8_t)value;
    /* @casm switch=dec-chain */ switch (key) {
      case KEY_ESCAPE: goto disable_coarse_debug;
      case OVL19_KEY_ZOOM_IN: goto zoom_in_coarse;
    }
  }
redraw_coarse_view:
  value = ovl_21_thunk_0E1C(1);
preserve_local_debug_flag:
  if (show_scores == 0) goto return_connected;
  show_local_scores = 1;
return_connected:
  value = connected;
  /* @casm pad=nop */ return value;
}

/* @casm-func addr=0x0F74 seg=0x0000 size=1598 cc=far-caller reg-args=ax spill-args=unit_index save-regs=si locals="int16_t pad_02, int16_t abs_dx, int16_t pad_06, int16_t neighbor_x, int16_t abs_dy, int16_t neighbor_y, int16_t pad_0e, int16_t target_distance, int16_t direction, int16_t origin_flags, int16_t local_path_failed, int16_t dest_x, int16_t best_direction, int16_t origin_feature, int16_t dest_y, int16_t random_tries, int16_t candidate_cost, int16_t sea_unit, int16_t ai_controlled, int16_t abs_target_dx, int16_t abs_target_dy, int16_t terrain, int16_t nation, int16_t show_step, int16_t delta_x, int16_t distance, int16_t current_x, int16_t delta_y, int16_t pad_3a, int16_t best_cost, int16_t current_y, int16_t pad_40, int16_t pad_42, int16_t pad_44, int16_t temp" label=ovl_19_thunk_2210 */
int16_t ovl19_compute_unit_movement_step(int16_t unit_index) {
  /* @casm frame=enter */
  int16_t abs_dx;
  int16_t neighbor_x;
  int16_t abs_dy;
  int16_t neighbor_y;
  int16_t target_distance;
  int16_t direction;
  int16_t origin_flags;
  int16_t local_path_failed;
  int16_t dest_x;
  int16_t best_direction;
  int16_t origin_feature;
  int16_t dest_y;
  int16_t random_tries;
  int16_t candidate_cost;
  int16_t sea_unit;
  int16_t ai_controlled;
  int16_t abs_target_dx;
  int16_t abs_target_dy;
  int16_t terrain;
  int16_t nation;
  int16_t show_step;
  int16_t delta_x;
  int16_t distance;
  int16_t current_x;
  int16_t delta_y;
  int16_t best_cost;
  int16_t current_y;
  int16_t temp;
  /* @casm loc=ax */ int16_t value = unit_index;
  /* @casm loc=cx */ int16_t aux;
  /* @casm loc=dx */ int16_t other_value;
  /* @casm loc=si */ int16_t saved_unit_offset;
  /* @casm loc=bx */ int16_t unit_offset;
  /* @casm loc=bx */ int16_t index_offset;

  best_direction = -1;
  show_step = 0;
  if ((path_debug_flags & OVL19_DEBUG_FLAG_STEP) == 0) goto load_unit_state;
  if (path_show_all != 0) goto enable_step_debug;
  /* @casm form=imul */ unit_offset = value * UNIT_STRIDE;
  {
    /* @casm loc=al */ uint8_t owner = ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_OWNER)];
    owner &= NATION_INDEX_MASK;
    if (owner != view_nation) goto load_unit_state;
  }
enable_step_debug:
  show_step = 1;

load_unit_state:
  /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
  value = (uint8_t)ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_GOTO_X)];
  dest_x = value;
  value = (uint8_t)ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_GOTO_Y)];
  dest_y = value;
  value = (uint8_t)ovl19_unit_bytes[(uint16_t)(unit_offset)];
  current_x = value;
  value = (uint8_t)ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_Y)];
  current_y = value;
  value = (uint8_t)ovl19_unit_type[(uint16_t)unit_offset];
  aux = value;
  path_unit_type = value;
  {
    /* @casm loc=cl */ uint8_t unit_type = (uint8_t)aux;
    if (unit_type < (uint8_t)UNIT_TYPE_SHIP_MIN) goto land_movement;
    if (unit_type > (uint8_t)UNIT_TYPE_SHIP_MAX) goto land_movement;
  }
  sea_unit = 1;
  goto check_dest_bounds;
land_movement:
  sea_unit = 0;

check_dest_bounds:
  value = check_bounds_2d(dest_x, dest_y);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto commit_direction;
  value = current_x;
  if (/* @casm form=dir-rm */ dest_x != value) goto compute_delta;
  value = current_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ dest_y == value) goto commit_direction;

compute_delta:
  /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
  {
    /* @casm loc=al */ uint8_t owner = ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_OWNER)];
    value = (uint16_t)owner & NATION_INDEX_MASK;
  }
  nation = value;
  /* @casm form=imul */ unit_offset = value * PLAYER_STRIDE;
  value = (int16_t)(ovl19_nation_control_bytes[(uint16_t)(unit_offset)] < (uint8_t)1);
  ai_controlled = value;
  value = dest_x;
  value -= current_x;
  delta_x = value;
  aux = dest_y;
  aux -= current_y;
  delta_y = aux;
  if (/* @casm form=or */ value > 0) goto check_adjacent_x;
  value = ~value;
  /* @casm form=inc */ ++value;
check_adjacent_x:
  if (/* @casm form=imm16 */ value > 1) goto check_near_range;
  if (/* @casm form=or */ aux <= 0) goto abs_adjacent_y;
  value = aux;
  /* @casm branch=short */ goto check_adjacent_y;
abs_adjacent_y:
  value = aux;
  value = ~value;
  /* @casm form=inc */ ++value;
check_adjacent_y:
  if (/* @casm form=imm16 */ value > 1) goto check_near_range;
  value = delta_x;
  value = ovl19_call_direction(value, aux);
  best_direction = value;
  /* @casm branch=near pad=nop */ goto commit_direction;

check_near_range:
  local_path_failed = 0;
  value = dest_x;
  value -= current_x;
  if (/* @casm form=or */ value > 0) goto compare_near_x;
  value = dest_x;
  value -= current_x;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_near_x:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_NEAR_RANGE) goto try_coarse_path;
  value = dest_y;
  value -= current_y;
  temp = value;
  if (/* @casm form=or */ value > 0) goto compare_near_y;
  value = dest_y;
  value -= current_y;
  value = ~value;
  /* @casm form=inc */ ++value;
compare_near_y:
  if (/* @casm form=imm16 */ value >= OVL19_LOCAL_NEAR_RANGE) goto try_coarse_path;
  value = dest_x;
  path_cursor_x = value;
  {
    /* @casm loc=cx */ int16_t dest_y_val = dest_y;
    path_cursor_y = dest_y_val;
  }
  value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_NEAR);
  best_direction = value;
  if (/* @casm form=or */ value < 0) goto mark_local_failure;
  /* @casm branch=near */ if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_near, value, dest_x, dest_y));
  /* @casm branch=near pad=nop */ goto commit_direction;

mark_local_failure:
  local_path_failed = 1;

try_coarse_path:
  value = ovl19_call_coarse_path(current_x, current_y, dest_x, dest_y);
  if (/* @casm form=or */ value != 0) goto try_coarse_local_score;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ local_path_failed != value) goto check_european_fallback;
try_coarse_local_score:
  value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_COARSE);
  best_direction = value;
  if (/* @casm form=or */ value >= 0) goto check_coarse_local_result;
  value = coarse_ref_y;
  value <<= OVL19_COARSE_CELL_SHIFT;
  /* @casm form=inc */ ++value;
  path_cursor_y = value;
prepare_coarse_x:
  {
    /* @casm loc=dx */ int16_t py = value;
    /* @casm loc=ax */ int16_t px = coarse_ref_x;
    px <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++px;
    path_cursor_x = px;
    (/* @casm order=rtl form=lea */ ovl19_find_matching_tile(px, py, &path_cursor_x, sea_unit, &path_cursor_y));
  }
  value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_COARSE);
  best_direction = value;

check_coarse_local_result:
  if (/* @casm form=or */ value < 0) goto check_european_fallback;
  {
    /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
    if (ovl19_unit_moves_spent[(uint16_t)unit_offset] == 0) goto maybe_notify_coarse_step;
    if (ovl19_unit_order[(uint16_t)unit_offset] != OVL19_ORDER_AI_GOTO) goto maybe_notify_coarse_step;
    if (ovl19_unit_sprite[(uint16_t)unit_offset] == OVL19_SPRITE_NO_WANDER) goto maybe_notify_coarse_step;
    if ((int8_t)ovl19_unit_display_step[(uint16_t)unit_offset] < 0) goto maybe_notify_coarse_step;
    {
      /* @casm loc=ax */ int16_t rev = (int8_t)((uint8_t)(ovl19_unit_display_step[(uint16_t)unit_offset] ^ DIR_OPPOSITE_XOR));
      if (rev != best_direction) goto maybe_notify_coarse_step;
    }
  }
  {
    /* @casm loc=ax */ int16_t dx_val = dest_x;
    path_cursor_x = dx_val;
    {
      /* @casm loc=cx */ int16_t dy_val = dest_y;
      path_cursor_y = dy_val;
      if (show_step == 0) goto check_european_fallback;
      ovl19_notify_path_step(path_msg_three, best_direction, dx_val, dy_val);
    }
  }

check_european_fallback:
  /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
  {
    /* @casm loc=al */ uint8_t owner = ovl19_unit_bytes[(uint16_t)(unit_offset + OVL19_UNIT_OFF_OWNER)];
    owner &= NATION_INDEX_MASK;
    if (owner < (uint8_t)EUROPEAN_NATION_COUNT) goto compute_remaining_delta;
  }
  /* @casm branch=near */ goto commit_direction;

compute_remaining_delta:
  value = path_cursor_y;
  value -= current_y;
  delta_y = value;
  value = path_cursor_x;
  value -= current_x;
  delta_x = value;
  if (/* @casm form=or */ value <= 0) goto abs_remaining_x;
  goto store_abs_x;

maybe_notify_coarse_step:
  /* @casm branch=near */ if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_four, path_cursor_x, path_cursor_y, best_direction));
  /* @casm branch=near */ goto commit_direction;

abs_remaining_x:
  value = ~value;
  /* @casm form=inc */ ++value;
store_abs_x:
  abs_target_dx = value;
  if (delta_y <= 0) goto abs_remaining_y;
  value = delta_y;
  /* @casm pad=nop */ goto store_abs_y;
abs_remaining_y:
  value = delta_y;
  value = ~value;
  /* @casm form=inc */ ++value;
store_abs_y:
  abs_target_dy = value;
  if (value >= abs_target_dx) goto combine_distance;
  value = abs_target_dx;
combine_distance:
  value += abs_target_dy;
  value += abs_target_dx;
  target_distance = value;
  if (delta_x != 0) goto init_neighbor_choice;
  if (delta_y != 0) goto init_neighbor_choice;
  {
    /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
    ovl19_unit_order[(uint16_t)unit_offset] = OVL19_ORDER_NONE;
    if (ai_controlled != 0) goto reset_arrived_unit;
    if (ovl19_unit_type[(uint16_t)unit_offset] < (uint8_t)UNIT_TYPE_SHIP_MIN) goto reset_arrived_unit;
    if (ovl19_unit_type[(uint16_t)unit_offset] > (uint8_t)UNIT_TYPE_SHIP_MAX) goto reset_arrived_unit;
  }
  saved_unit_offset = unit_offset;
  (/* @casm order=rtl */ disband_excess_sea_units(unit_index));
  (/* @casm order=rtl */ move_and_continue_unit(unit_index, (uint8_t)ovl19_unit_bytes[(uint16_t)(saved_unit_offset + OVL19_UNIT_OFF_GOTO_X)], (uint8_t)ovl19_unit_bytes[(uint16_t)(saved_unit_offset + OVL19_UNIT_OFF_GOTO_Y)]));
reset_arrived_unit:
  value = update_unit_field_02(unit_index);
  /* @casm branch=near */ if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_five, path_cursor_x, path_cursor_y, best_direction));
  /* @casm branch=near */ goto commit_direction;

/* Greedy local step heuristic when BFS and coarse routing fail. */
init_neighbor_choice:
  best_cost = OVL19_STEP_COST_INFINITY;
  best_direction = DIR_NONE;
  value = path_tile_flags_word(current_x, current_y);
  /* @casm form=imm16 */ value &= TILE_FLAG_ROAD_OR_RIVER;
  origin_flags = value;
  value = ovl19_tile_data_word(current_x, current_y);
  /* @casm form=imm16 */ value &= TILE_FLAG_RIVER_MAJOR;
  origin_feature = value;
  value = check_entity_at_or_adjacent(current_x, current_y, nation);
  direction = 0;
  goto move_direction_loop;

abs_candidate_dx:
  value = aux;
  value = ~value;
  /* @casm form=inc */ ++value;
candidate_abs_x:
  abs_dx = value;
  if (/* @casm form=or */ other_value <= 0) goto abs_candidate_dy;
  value = other_value;
  /* @casm branch=short */ goto candidate_abs_y;
abs_candidate_dy:
  value = other_value;
  value = ~value;
  /* @casm form=inc */ ++value;
candidate_abs_y:
  abs_dy = value;
  if (value >= abs_dx) goto combine_candidate_distance;
  value = abs_dx;
combine_candidate_distance:
  value += abs_dy;
  value += abs_dx;
  distance = value;
  if (ai_controlled == 0) goto check_candidate_bounds;
  if (value <= target_distance) goto check_candidate_bounds;
next_move_direction:
  /* @casm form=inc */ ++direction;
move_direction_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto avoid_reverse_step;
  index_offset = direction;
  value = (int8_t)(x_offsets[(uint16_t)(index_offset)]);
  aux = value;
  value += current_x;
  neighbor_x = value;
  value = (int8_t)(y_offsets[(uint16_t)(index_offset)]);
  other_value = value;
  value += current_y;
  neighbor_y = value;
  aux -= delta_x;
  aux = -aux;
  other_value -= delta_y;
  other_value = -other_value;
  if (/* @casm form=or */ aux <= 0) goto abs_candidate_dx;
  value = aux;
  /* @casm branch=short pad=nop */ goto candidate_abs_x;

check_candidate_bounds:
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_move_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  value = check_tile_has_tribe(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value < 0) goto candidate_terrain;
  if (value != nation) goto candidate_native_owner;
candidate_terrain:
  if (terrain == TERRAIN_OCEAN) goto candidate_ocean;
  if (terrain != TERRAIN_HIGH_SEAS) goto candidate_land;
candidate_ocean:
  temp = 1;
  /* @casm pad=nop */ goto validate_candidate_terrain;
candidate_land:
  temp = 0;
validate_candidate_terrain:
  value = temp;
  if (/* @casm form=dir-rm */ sea_unit != value) goto candidate_native_owner;
  if (sea_unit == 0) goto candidate_check_route;
  {
    /* @casm loc=al */ uint8_t feature = (uint8_t)(/* @casm order=rtl */ screen_read_c_nibble(neighbor_x, neighbor_y));
    if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto candidate_check_route;
  }
candidate_native_owner:
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (value != nation) goto next_move_direction;
  value = neighbor_x;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ dest_x != value) goto next_move_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ dest_y != value) goto next_move_direction;

candidate_check_route:
  if (origin_flags == 0) goto candidate_check_feature;
  if (((uint8_t)path_tile_flags_word(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto candidate_check_feature;
candidate_cheap_step:
  candidate_cost = OVL19_CHEAP_STEP_COST;
  goto candidate_weighted_cost;
candidate_check_feature:
  if (origin_feature == 0) goto candidate_check_cost;
  value = ovl19_tile_data_word(neighbor_x, neighbor_y);
  if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) == 0) goto candidate_check_cost;
  value = neighbor_x;
  if (/* @casm form=dir-rm */ current_x == value) goto candidate_cheap_step;
candidate_check_cost:
  {
    value = neighbor_y;
    if (/* @casm form=dir-rm */ current_y == value) goto candidate_cheap_step;
    value = ovl19_combat_strength_word(unit_index);
    if ((uint8_t)((uint8_t)value) <= 1) goto candidate_fixed_cost;
    {
      index_offset = terrain;
      index_offset <<= TERRAIN_TABLE_SHIFT;
      value = (uint8_t)(terrain_movement_cost_table[(uint16_t)(index_offset)]);
    }
  }
  {
    aux = value;
    value <<= 1;
    value += aux;
    /* @casm branch=short pad=nop */ goto save_candidate_cost;
  }
candidate_fixed_cost:
  value = OVL19_FIXED_STEP_COST;
save_candidate_cost:
  candidate_cost = value;

candidate_weighted_cost:
  value = best_cost;
  aux = distance;
  aux <<= 2;
  aux += abs_dy;
  aux += abs_dx;
  candidate_cost += aux;
  if (candidate_cost < value) goto accept_best_move;
  /* @casm branch=near */ goto next_move_direction;
accept_best_move:
  value = direction;
  best_direction = value;
  value = candidate_cost;
  best_cost = value;
  /* @casm branch=near pad=nop */ goto next_move_direction;

avoid_reverse_step:
  /* @casm form=imul */ unit_offset = unit_index * UNIT_STRIDE;
  if ((int8_t)ovl19_unit_display_step[(uint16_t)unit_offset] >= 0) goto check_reverse_direction;
  /* @casm branch=near */ goto maybe_show_final_step;
check_reverse_direction:
  {
    /* @casm loc=ax */ int16_t rev = (int8_t)((uint8_t)(ovl19_unit_display_step[(uint16_t)unit_offset] ^ DIR_OPPOSITE_XOR));
    if (rev == best_direction) goto clear_reversed_step;
    /* @casm branch=near */ goto maybe_show_final_step;
  }
clear_reversed_step:
  best_direction = -1;
  if (ovl19_unit_order[(uint16_t)unit_offset] == OVL19_ORDER_AI_GOTO) goto check_reverse_sprite;
  /* @casm branch=near */ goto reset_if_no_direction;
check_reverse_sprite:
  if (ovl19_unit_sprite[(uint16_t)unit_offset] != OVL19_SPRITE_NO_WANDER) goto init_random_fallback;
  /* @casm branch=near */ goto reset_if_no_direction;

init_random_fallback:
  random_tries = 0;
  /* @casm branch=near */ goto random_exit_test;
random_fallback_loop:
  /* @casm branch=near */ if (random_tries >= DIR_COUNT) goto reset_if_no_direction;
  value = random_in_range(0, DIR_MAX);
  {
    index_offset = value;
    best_direction = index_offset;
    value = (int8_t)(x_offsets[(uint16_t)(index_offset)]);
    value += current_x;
    neighbor_x = value;
    aux = value;
    value = (int8_t)(y_offsets[(uint16_t)(index_offset)]);
    value += current_y;
    neighbor_y = value;
    value = check_tile_has_tribe(aux, value);
  }
  if (/* @casm form=or */ value < 0) goto validate_random_ocean;
  if (value != nation) goto reject_random_direction;
validate_random_ocean:
  value = check_tile_is_ocean(neighbor_x, neighbor_y);
  if (value != sea_unit) goto reject_random_direction;
  if (/* @casm form=or */ value == 0) goto validate_random_bounds;
  {
    /* @casm loc=al */ uint8_t feature = (uint8_t)(/* @casm order=rtl */ screen_read_c_nibble(neighbor_x, neighbor_y));
    if ((/* @casm form=dec */ --feature) != (uint8_t)0) goto reject_random_direction;
  }
validate_random_bounds:
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value != 0) goto next_random_try;
reject_random_direction:
  best_direction = -1;
next_random_try:
  /* @casm form=inc */ ++random_tries;
random_exit_test:
  /* @casm branch=near */ if (best_direction < 0) goto random_fallback_loop;

reset_if_no_direction:
  if (best_direction >= 0) goto maybe_show_final_step;
  value = update_unit_field_02(unit_index);
maybe_show_final_step:
  if (show_step == 0) goto handle_arrival;
  (/* @casm order=rtl */ ovl19_notify_path_step(path_msg_step, best_direction, (int8_t)PathUnitStep[unit_index].display_step, 0));
handle_arrival:
  if (best_direction != DIR_NONE) goto commit_direction;
  value = update_unit_field_02(unit_index);
  best_direction = -1;
  if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_seven, 0, 0, 0));
commit_direction:
  /* @casm form=sub-zero */ value = 0;
  show_local_scores = value;
  show_coarse_scores = value;
  {
    /* @casm loc=al */ uint8_t step_byte = (uint8_t)best_direction;
    PathUnitStep[unit_index].display_step = step_byte;
  }
  return best_direction;
}

/* @casm-thunk target=0x1a1f:0x27e label=loc_15B2 */
/* @casm-thunk target=0x1a1f:0x59c label=loc_15B7 */
/* @casm-thunk target=0x1a1f:0x5f0 label=loc_15BC */
/* @casm-thunk target=0x1a1f:0x7d0 label=loc_15C1 */
/* @casm-pad bytes=10 byte=0x00 */
