/* Map pathfinding and movement-cost search.
 * A cached 16x16 tile wavefront handles nearby destinations; a coarse grid
 * of 4x4 tile cells supplies waypoints for longer routes. A greedy step
 * search is the fallback. CASM annotations preserve the original DOS ABI,
 * register allocation and instruction encodings; remaining labels keep the
 * original non-structured block layout where necessary. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/col_patches.h"
/* CASM_SINGLE_SOURCE_NATIVE_V1 */
#ifndef __CASM__
extern int16_t ovl19_find_matching_tile(int16_t start_x, int16_t start_y, int16_t *out_x, int16_t ocean, int16_t *out_y);
extern int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y);
extern int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit);
extern int16_t ovl19_local_path_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y);
extern int16_t ovl19_find_connected_coarse_cell(int16_t tile_x, int16_t tile_y, int16_t ocean);
extern int16_t ovl19_find_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y);
extern int16_t ovl19_compute_unit_movement_step(int16_t unit_index);
#endif
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"
#include "../defs/ds_accessors.h"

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
  OVL19_SCORE_UNVISITED = 0,
  OVL19_SCORE_SEED = 1,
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
  OVL19_DEBUG_COLOR_TRANSPARENT = -1,
  OVL19_DEBUG_TEXT_X = 5,
  OVL19_DEBUG_TEXT_Y = 190,
  OVL19_ZOOM_MAX = 3,
  OVL19_KEY_ZOOM_IN = 88,
  OVL19_KEY_ZOOM_OUT = 90,
  OVL19_ORDER_NONE = 0,
  OVL19_ORDER_AI_GOTO = 11,
  OVL19_SPRITE_NO_WANDER = 57,
  OVL19_PATH_FAILED = -1,
  OVL19_ANY_NATION = -1
};

/* Pathfinding state, queues, and debug globals in DS.
 * Score grids are column-major: local x stride 16, coarse x stride 18.
 * Zero scores are unvisited; the seed is scored as one. */
#ifdef __CASM__
/* @casm-mem addr=0x0894 */
extern uint8_t path_debug_flags;
#else
#define path_debug_flags ((*(uint8_t *)(void *)(g_dos_ds + 0x0894)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x53A2 */
extern int16_t path_show_all;
#else
#define path_show_all debug_reveal
#endif
#ifdef __CASM__
/* @casm-mem addr=0x5396 */
extern int16_t path_view_nation_word;
#else
#define path_view_nation_word (view_nation)
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD2 */
extern int16_t path_unit_type;
#else
#define path_unit_type ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD4 */
extern int16_t path_cost_override;
#else
#define path_cost_override ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD6 */
extern int16_t path_nation_filter;
#else
#define path_nation_filter ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DD6))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DF2 */
extern int16_t show_local_scores;
#else
#define show_local_scores ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DF2))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DF4 */
extern int16_t show_coarse_scores;
#else
#define show_coarse_scores ((((casm_u_i16 *)(void *)(g_dos_ds + 0x1DF4))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA14E */
extern int16_t path_cursor_x;
#else
#define path_cursor_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA14E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA14C */
extern int16_t path_cursor_y;
#else
#define path_cursor_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA14C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA370 */
extern int16_t path_end_score;
#else
#define path_end_score ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA370))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D1A */
extern int16_t cached_cursor_x;
#else
#define cached_cursor_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2D1A))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D1C */
extern int16_t cached_cursor_y;
#else
#define cached_cursor_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0x2D1C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D16 */
extern uint16_t queue_write;
#else
#define queue_write ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2D16))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2D18 */
extern uint16_t queue_read;
#else
#define queue_read ((((casm_u_u16 *)(void *)(g_dos_ds + 0x2D18))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA572 */
extern int16_t coarse_ref_x;
#else
#define coarse_ref_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA572))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA574 */
extern int16_t coarse_ref_y;
#else
#define coarse_ref_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0xA574))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x0184 */
extern int16_t map_zoom;
#else
#define map_zoom ((((casm_u_i16 *)(void *)(g_dos_ds + 0x0184))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x017C */
extern int16_t debug_view_x;
#else
#define debug_view_x ((((casm_u_i16 *)(void *)(g_dos_ds + 0x017C))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x017E */
extern int16_t debug_view_y;
#else
#define debug_view_y ((((casm_u_i16 *)(void *)(g_dos_ds + 0x017E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA162 */
extern uint8_t coarse_scores[270];
#else
#define coarse_scores (((uint8_t *)(void *)(g_dos_ds + 0xA162)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA270 */
extern uint8_t local_scores[256];
#else
#define local_scores (((uint8_t *)(void *)(g_dos_ds + 0xA270)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA372 */
extern uint8_t path_queue_x[256];
#else
#define path_queue_x (((uint8_t *)(void *)(g_dos_ds + 0xA372)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0xA472 */
extern uint8_t path_queue_y[256];
#else
#define path_queue_y (((uint8_t *)(void *)(g_dos_ds + 0xA472)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x86F6 */
extern uint8_t coarse_sea_edges[270];
#else
#define coarse_sea_edges (((uint8_t *)(void *)(g_dos_ds + 0x86F6)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x85E8 */
extern uint8_t coarse_land_edges[270];
#else
#define coarse_land_edges (((uint8_t *)(void *)(g_dos_ds + 0x85E8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DD8 */
extern uint8_t local_debug_format[];
#else
#define local_debug_format (((uint8_t *)(void *)(g_dos_ds + 0x1DD8)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DF6 */
extern uint8_t coarse_debug_format[];
#else
#define coarse_debug_format (((uint8_t *)(void *)(g_dos_ds + 0x1DF6)))
#endif
/* Movement diagnostic strings; retain their literal names for the portable bridge. */
#ifdef __CASM__
/* @casm-mem addr=0x1E28 */
extern uint8_t path_msg_near[];
#else
#define path_msg_near (((uint8_t *)(void *)(g_dos_ds + 0x1E28)))
#endif
/* Waypoint reached. */
#ifdef __CASM__
/* @casm-mem addr=0x1E2C */
extern uint8_t path_msg_three[];
#else
#define path_msg_three (((uint8_t *)(void *)(g_dos_ds + 0x1E2C)))
#endif
/* Distant waypoint. */
#ifdef __CASM__
/* @casm-mem addr=0x1E32 */
extern uint8_t path_msg_four[];
#else
#define path_msg_four (((uint8_t *)(void *)(g_dos_ds + 0x1E32)))
#endif
/* No next step on arrival. */
#ifdef __CASM__
/* @casm-mem addr=0x1E37 */
extern uint8_t path_msg_five[];
#else
#define path_msg_five (((uint8_t *)(void *)(g_dos_ds + 0x1E37)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1E3C */
extern uint8_t path_msg_step[];
#else
#define path_msg_step (((uint8_t *)(void *)(g_dos_ds + 0x1E3C)))
#endif
/* Blocked or completed route. */
#ifdef __CASM__
/* @casm-mem addr=0x1E40 */
extern uint8_t path_msg_seven[];
#else
#define path_msg_seven (((uint8_t *)(void *)(g_dos_ds + 0x1E40)))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x1DCA */
extern uint8_t path_debug_surface[];
#else
#define path_debug_surface (((uint8_t *)(void *)(g_dos_ds + 0x1DCA)))
#endif
/* DOS calls through the overlay dispatch table; native C calls the routines directly. */
#ifdef __CASM__
/* @casm-stub addr=0x15B2 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl19_call_local_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y);
/* @casm-stub addr=0x15B7 seg=0x0000 cc=far-caller reg-args=ax,dx */
extern int16_t ovl19_call_direction(int16_t delta_x, int16_t delta_y);
/* @casm-stub addr=0x15BC seg=0x0000 cc=far-caller reg-args=ax,dx,bx */
extern int16_t ovl19_call_local_score(int16_t target_x, int16_t target_y, int16_t cost_limit);
/* @casm-stub addr=0x15C1 seg=0x0000 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl19_call_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y);
#else
int16_t ovl19_local_path_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y);
#define ovl19_call_local_distance ovl19_local_path_distance
int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y);
#define ovl19_call_direction ovl19_direction_from_delta
int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit);
#define ovl19_call_local_score ovl19_score_local_path
int16_t ovl19_find_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y);
#define ovl19_call_coarse_path ovl19_find_coarse_path
#endif
#ifdef __CASM__
/* @casm-mem addr=0x089E */
extern uint16_t path_debug_surface_offset;
#else
#define path_debug_surface_offset ((((casm_u_u16 *)(void *)(g_dos_ds + 0x089E))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x08A0 */
extern uint16_t path_debug_surface_segment;
#else
#define path_debug_surface_segment ((((casm_u_u16 *)(void *)(g_dos_ds + 0x08A0))->v))
#endif
#ifdef __CASM__
/* @casm-mem addr=0x2F76 */
extern uint8_t terrain_movement_cost_table[];
#else
#define terrain_movement_cost_table (((uint8_t *)(void *)(g_dos_ds + 0x2F76)))
#endif

/* The CASM Unit layout does not name the byte at offset 0x0B.
 * Keep a signed view of it for the direction sentinel; native C uses Unit. */
#ifdef __CASM__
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
#else
#define PathUnitStep Unit
#endif

/* Resident formatting and tile queries with overlay-specific DOS signatures. */
/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller */
extern int16_t ovl19_format_local_debug_message(uint8_t *buffer, uint8_t *format, int16_t origin_x, int16_t origin_y, int16_t target_x, int16_t target_y, int16_t limit, int16_t direction);
/* @casm-stub addr=0x0D1D:0x0B48 cc=far-caller */
extern int16_t ovl19_format_coarse_debug_message(uint8_t *buffer, uint8_t *format, int16_t direction, int16_t offset_x, int16_t offset_y, int16_t best_x, int16_t best_y, int16_t original_x, int16_t original_y, int16_t start_x, int16_t start_y);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=bx,ax,dx */
extern void ovl19_render_font_string(uint8_t *surface, int16_t x, int16_t y, int16_t flag, uint8_t __far *text, uint16_t surf_off, uint16_t surf_seg);
#ifdef __CASM__
/* @casm-stub addr=0x181F:0x077E cc=far-caller */
extern void ovl19_notify_path_step(uint8_t *label, int16_t arg1, int16_t arg2, int16_t arg3);
#else
#define ovl19_notify_path_step defense_helper_1896E
#endif
#ifdef __CASM__
/* @casm-stub addr=0x191F:0x012C cc=far-caller */
extern void ovl19_draw_debug_score(int16_t x, int16_t y, uint16_t score, int16_t color);
#else
extern void ovl30_draw_tile_label(int16_t tile_x, int16_t tile_y, int16_t label_value, int16_t text_color);
#define ovl19_draw_debug_score ovl30_draw_tile_label
#endif
/* Word-valued tile adapters retain the companion portable bridge ABI. */
/* @casm-stub addr=0x181F:0x0754 cc=far-caller */
extern uint16_t path_tile_flags_word(int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x072C cc=far-caller */
extern int16_t ovl19_tile_data_word(int16_t x, int16_t y);

/* Find the first compatible tile in the 2x2 neighborhood of a waypoint. */
/* @casm-func addr=0x0000 seg=0x0000 size=134 cc=near-callee reg-args=ax,dx,bx spill-args=out_x,start_y,start_x locals="int16_t column, int16_t row, int16_t found" label=find_matching_tile_entry */
int16_t ovl19_find_matching_tile(int16_t start_x, int16_t start_y, int16_t *out_x, int16_t ocean, int16_t *out_y) {
  int16_t column;
  int16_t row;
  int16_t found;
  int16_t value = start_x;

  found = 0;
  column = value;
  /* @casm pad=nop */ goto scan_column;

next_row:
  /* @casm form=inc */ ++row;

scan_row:
  if (found == 0) {
    value = start_y;
    /* @casm form=inc */ ++value;
    if (value >= row) {
      value = check_tile_is_ocean(column, row);
      if (value != ocean) goto next_row;
      if (/* @casm form=or */ value != 0) {
        uint8_t feature = (uint8_t)screen_read_c_nibble(column, row);
        if ((/* @casm form=dec */ --feature) != (uint8_t)0) goto next_row;
      }
      value = column;
      *out_x = value;
      value = row;
      *out_y = value;
      found = 1;
      goto next_row;
    }
  }
  /* @casm form=inc */ ++column;

scan_column:
  if (found == 0) {
    value = start_x;
    /* @casm form=inc */ ++value;
    if (value >= column) {
      value = start_y;
      row = value;
      goto scan_row;
    }
  }
  value = found;
  /* @casm pad=nop */ return value;
}

/* Normalize the coordinate deltas and look up their direction index. */
/* @casm-func addr=0x0086 seg=0x0000 size=108 cc=far-caller reg-args=ax,dx spill-args=delta_y,delta_x locals="int16_t direction, int16_t result" label=ovl_19_thunk_259C */
int16_t ovl19_direction_from_delta(int16_t delta_x, int16_t delta_y) {
  int16_t direction;
  int16_t result;
  int16_t candidate_direction;
  int16_t sign = delta_x;

  result = DIR_NONE;
  if (/* @casm form=or */ sign > 0) {
    sign = 1;
  } else {
    if (/* @casm form=or */ sign >= 0) {
      /* @casm form=sub-zero */ sign = 0;
      goto store_x_sign;
    }
    sign = -1;
  }
store_x_sign:
  delta_x = sign;

  if (delta_y <= 0) goto clamp_y_nonpositive;
  sign = 1;
  /* @casm pad=nop */ goto store_y_sign;
clamp_y_nonpositive:
  if (delta_y >= 0) {
    /* @casm form=sub-zero */ sign = 0;
  } else {
    sign = -1;
  }
store_y_sign:
  delta_y = sign;

  direction = 0;
  do {
    candidate_direction = direction;
    sign = (int8_t)x_offsets[(uint16_t)candidate_direction];
    if (sign == delta_x) {
      sign = (int8_t)y_offsets[(uint16_t)candidate_direction];
      if (sign == delta_y) {
        result = candidate_direction;
      }
    }
    /* @casm form=inc */ ++direction;
  } while (direction < DIR_COUNT);
  sign = result;
  /* @casm pad=nop */ return sign;
}

/* Flood the local window outward from the cursor using movement costs.
 * Return the cheapest step from the target back toward that cursor. */
/* @casm-func addr=0x00F2 seg=0x0000 size=2068 cc=far-caller reg-args=ax,dx,bx spill-args=cost_limit,target_y,target_x save-regs=si locals="int16_t target_score, int16_t neighbor_x, int16_t neighbor_y, int16_t window_x, int16_t window_y, int16_t current_score, int16_t direction, int16_t fixed_cost, int16_t terrain, int16_t tile_flags, int16_t best_direction, int16_t tile_feature, int16_t queue_x, int16_t step_cost, int16_t sea_unit, int16_t queue_y, int16_t candidate_score, int16_t show_scores, int16_t tile_unit, int16_t candidate_cost, int16_t tile_owner[1], int16_t old_score, int16_t best_score, int16_t debug_key, int16_t delta_y, int16_t delta_x, uint8_t debug_message[80]" label=ovl_19_thunk_25F0 */
int16_t ovl19_score_local_path(int16_t target_x, int16_t target_y, int16_t cost_limit) {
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
  int16_t entry_target_y = target_y;
  int16_t value;
  int16_t column;
  int16_t grid_offset;

  value = show_local_scores;
  show_scores = value;
  if (/* @casm form=or */ value == 0) {
    if ((path_debug_flags & OVL19_DEBUG_FLAG_LOCAL) != 0) {
      if (/* @casm form=dir-rm */ path_show_all == value) {
        value = path_view_nation_word;
        if (/* @casm form=dir-rm */ path_nation_filter != value) goto start_window;
      }
      show_scores = 1;
    }
  }
start_window:
  value = path_cursor_x - OVL19_LOCAL_WINDOW_HALF;
  window_x = value;
  value = path_cursor_y - OVL19_LOCAL_WINDOW_HALF;
  window_y = value;
  if (path_unit_type >= UNIT_TYPE_SHIP_MIN) {
    if (path_unit_type <= UNIT_TYPE_SHIP_MAX) {
      sea_unit = 1;
      goto classify_cost;
    }
  }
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
  if (ds_unit_type_move_budget_get((uint16_t)column) <= OVL19_FIXED_COST_CLASS_MAX) {
    value = 1;
    /* @casm pad=nop */ goto store_cost_class;
  }
  /* @casm form=sub-zero */ value = 0;
store_cost_class:
  fixed_cost = value;
  path_end_score = 0;

  /* Reuse cached 16x16 BFS wavefront if cursor matches and target was reached. */
  value = path_cursor_x;
  if (/* @casm form=dir-rm */ cached_cursor_x == value) {
    value = path_cursor_y;
    if (/* @casm form=dir-rm */ cached_cursor_y == value) {
      grid_offset = target_x - window_x;
      grid_offset = ds_shl4_i16(grid_offset);
      grid_offset -= window_y;
      column = entry_target_y;
      if (ds_local_scores_get((uint16_t)(column + grid_offset)) != 0) {
        /* @casm branch=near */ goto initialize_best;
      }
    }
  }
  value = path_cursor_x;
  cached_cursor_x = value;
  value = path_cursor_y;
  cached_cursor_y = value;
  crt_memset_and_labs(local_scores, OVL19_SCORE_UNVISITED, OVL19_LOCAL_SCORES_BYTES);
  queue_read = 0;
  {
    uint8_t seed = (uint8_t)path_cursor_x;
    path_queue_x[0] = seed;
    seed = (uint8_t)path_cursor_y;
    path_queue_y[0] = seed;
  }
  queue_write = 1;
  grid_offset = path_cursor_x;
  grid_offset -= window_x;
  grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  grid_offset -= window_y;
  column = path_cursor_y;
  local_scores[(uint16_t)(column + grid_offset)] = OVL19_SCORE_SEED;
  value = cost_limit;
  path_end_score = value;

pop_local_queue:
  column = queue_read;
  value = (uint8_t)path_queue_x[(uint16_t)column];
  queue_x = value;
  value = (uint8_t)path_queue_y[(uint16_t)column];
  queue_y = value;
  /* @casm form=inc */ ++queue_read;
  grid_offset = queue_x - window_x;
  grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  grid_offset -= window_y;
  column = value;
  value = (uint8_t)local_scores[(uint16_t)(column + grid_offset)];
  current_score = value;
  if (value <= path_end_score) {
    value = queue_x;
    /* @casm branch=near */ if (target_x != value) goto expand_queued_tile;
    value = column;
    if (target_y != value) goto expand_queued_tile;
    value = current_score;
    path_end_score = value;
  }
advance_wavefront:
  value = queue_read;
  if (/* @casm form=dir-rm */ queue_write != value) {
    if (value < OVL19_LOCAL_QUEUE_LIMIT) goto pop_local_queue;
  }
initialize_best:
  best_direction = OVL19_PATH_FAILED;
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
  grid_offset = target_x - window_x;
  grid_offset = ds_shl4_i16(grid_offset);
  grid_offset -= window_y;
  column = target_y;
  value = ((uint16_t)ds_local_scores_get((uint16_t)(column + grid_offset)));
  target_score = value;
  direction = 0;
  /* @casm pad=nop2 */ goto target_neighbor_loop;

/* Relax the eight neighbors of the queued tile. */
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
  value = neighbor_x - path_cursor_x;
  /* @casm form=not-inc */ value = -value;
check_expansion_x:
  if (value < OVL19_LOCAL_WINDOW_HALF) goto expansion_check_y;
next_expansion_direction:
  /* @casm form=inc */ ++direction;
expansion_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto advance_wavefront;
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column] + queue_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column] + queue_x;
  neighbor_x = value;
  value -= path_cursor_x;
  delta_x = value;
  if (/* @casm form=or */ value <= 0) goto abs_expansion_dx;
  /* @casm pad=nop */ goto check_expansion_x;

expansion_check_y:
  value = neighbor_y - path_cursor_y;
  delta_y = value;
  if (/* @casm form=or */ value <= 0) {
    value = neighbor_y - path_cursor_y;
    /* @casm form=not-inc */ value = -value;
  }
  if (value >= OVL19_LOCAL_WINDOW_HALF) goto next_expansion_direction;
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_expansion_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  if (value != TERRAIN_OCEAN) {
    if (value != TERRAIN_HIGH_SEAS) goto expansion_land;
  }
  delta_x = 1;
  /* @casm pad=nop */ goto validate_expansion_terrain;
expansion_land:
  delta_x = 0;

validate_expansion_terrain:
  value = sea_unit;
  if (delta_x == value) {
    if (/* @casm form=or */ value == 0) goto expansion_rumor_check;
    {
      uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
      if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto expansion_rumor_check;
    }
  }
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_expansion_direction;
  value = neighbor_x;
  if (target_x == value) {
    value = neighbor_y;
    if (target_y == value) goto expansion_rumor_check;
  }
  value = neighbor_x;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_x != value) goto next_expansion_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_y != value) goto next_expansion_direction;

expansion_rumor_check:
  if (path_unit_type >= UNIT_TYPE_NATIVE_MIN) {
    value = check_tile_has_rumor(neighbor_x, neighbor_y);
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_expansion_direction;
  }
  value = current_score;
  candidate_cost = value;
  if (path_nation_filter >= 0) {
    value = check_tile_has_tribe(neighbor_x, neighbor_y);
    tile_owner[0] = value;
    if (/* @casm form=or */ value >= 0) {
      /* @casm branch=near */ if (value != path_nation_filter) goto next_expansion_direction;
    }
    value = get_nation_diplomacy_target(neighbor_x, neighbor_y, path_nation_filter);
    if (/* @casm form=or */ value >= 0) {
      /* @casm branch=near */ if (path_nation_filter >= EUROPEAN_NATION_COUNT) goto next_expansion_direction;
      if (Player[path_nation_filter].control != PLAYER_CONTROL_HUMAN) {
        /* @casm branch=near */ goto next_expansion_direction;
      }
      candidate_cost += OVL19_FOREIGN_TILE_PENALTY;
    }
  }
  if (path_nation_filter >= 0) {
    value = tile_owner[0];
    if (/* @casm form=dir-rm */ path_nation_filter == value) {
      if (value < EUROPEAN_NATION_COUNT) {
        if (Player[value].control == PLAYER_CONTROL_HUMAN) goto expansion_check_route;
      }
      value = get_tribe_at_tile(neighbor_x, neighbor_y);
      if (/* @casm form=or */ value < 0) {
        value = find_or_report_unit_at_tile(neighbor_x, neighbor_y);
        tile_unit = value;
      }
    }
  }
expansion_check_route:
  if (tile_flags != 0) {
    if (((uint8_t)screen_read_b(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) != 0) goto expansion_cheap_step;
  }
  if (path_cost_override == 0) goto expansion_check_feature;
expansion_cheap_step:
  /* @casm form=inc */ ++candidate_cost;
  /* @casm pad=nop */ goto expansion_previous_score;

expansion_check_feature:
  if (tile_feature != 0) {
    value = screen_read_a(neighbor_x, neighbor_y);
    if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) != 0) {
      value = queue_x;
      if (neighbor_x == value) goto expansion_cheap_step;
      value = queue_y;
      if (neighbor_y == value) goto expansion_cheap_step;
    }
  }
  if (fixed_cost != 0) {
    candidate_cost += OVL19_FIXED_STEP_COST;
  } else {
    column = terrain;
    column <<= TERRAIN_TABLE_SHIFT;
    value = (uint8_t)terrain_movement_cost_table[(uint16_t)column];
    {
      /* @casm loc=cx */ int16_t base_cost = value;
      value <<= 1;
      value += base_cost;
    }
    candidate_cost += value;
  }
expansion_previous_score:
  grid_offset = neighbor_x - window_x;
  grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  grid_offset -= window_y;
  column = neighbor_y;
  value = ((uint16_t)local_scores[(uint16_t)(column + grid_offset)]);
  old_score = value;
  if (/* @casm form=or */ value != 0) {
    /* @casm branch=near */ if (value <= candidate_cost) goto next_expansion_direction;
  }
  {
    uint8_t new_score = (uint8_t)candidate_cost;
    grid_offset = neighbor_x - window_x;
    grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
    grid_offset -= window_y;
    local_scores[(uint16_t)(column + grid_offset)] = new_score;
    new_score = (uint8_t)neighbor_x;
    grid_offset = queue_write;
    path_queue_x[(uint16_t)grid_offset] = new_score;
  }
  {
    /* @casm loc=bl */ uint8_t col_lo = (uint8_t)column;
    path_queue_y[(uint16_t)grid_offset] = col_lo;
  }
  value = grid_offset;
  {
    uint8_t next_write = (uint8_t)value;
    /* @casm form=inc */ ++next_write;
    value = (uint16_t)next_write;
  }
  queue_write = value;
  /* @casm pad=nop */ goto next_expansion_direction;

/* Backtrack from target tile to choose lowest-cost neighboring step. */
target_abs_dx:
  value = neighbor_x - path_cursor_x;
  /* @casm form=not-inc */ value = -value;
target_check_x:
  if (value < OVL19_LOCAL_WINDOW_HALF) goto target_check_y;
next_target_direction:
  /* @casm form=inc */ ++direction;
target_neighbor_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto restore_cursor_if_failed;
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column] + target_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column] + target_x;
  neighbor_x = value;
  value -= path_cursor_x;
  delta_y = value;
  if (/* @casm form=or */ value <= 0) goto target_abs_dx;
  /* @casm pad=nop */ goto target_check_x;

target_check_y:
  value = neighbor_y - path_cursor_y;
  delta_y = value;
  if (/* @casm form=or */ value <= 0) {
    value = neighbor_y - path_cursor_y;
    /* @casm form=not-inc */ value = -value;
  }
  if (value >= OVL19_LOCAL_WINDOW_HALF) goto next_target_direction;
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_target_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  if (value != TERRAIN_OCEAN) {
    if (value != TERRAIN_HIGH_SEAS) goto target_land;
  }
  delta_x = 1;
  /* @casm pad=nop */ goto target_validate_terrain;
target_land:
  delta_x = 0;

target_validate_terrain:
  value = sea_unit;
  if (delta_x == value) {
    if (/* @casm form=or */ value == 0) goto target_rumor_check;
    {
      uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
      if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto target_rumor_check;
    }
  }
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_target_direction;
  value = neighbor_x;
  if (target_x == value) {
    value = neighbor_y;
    if (target_y == value) goto target_rumor_check;
  }
  value = neighbor_x;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_x != value) goto next_target_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (/* @casm form=dir-rm */ cached_cursor_y != value) goto next_target_direction;

target_rumor_check:
  if (path_unit_type >= UNIT_TYPE_NATIVE_MIN) {
    value = check_tile_has_rumor(neighbor_x, neighbor_y);
    /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto next_target_direction;
  }
  grid_offset = neighbor_x - window_x;
  grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
  grid_offset -= window_y;
  column = neighbor_y;
  value = ((uint16_t)local_scores[(uint16_t)(column + grid_offset)]);
  candidate_score = value;
  if (path_nation_filter >= 0) {
    value = check_tile_has_tribe(neighbor_x, column);
    tile_owner[0] = value;
    if (/* @casm form=or */ value >= 0) {
      /* @casm branch=near */ if (value != path_nation_filter) goto next_target_direction;
    }
    value = get_nation_diplomacy_target(neighbor_x, neighbor_y, path_nation_filter);
    if (/* @casm form=or */ value >= 0) {
      /* @casm branch=near */ if (path_nation_filter >= EUROPEAN_NATION_COUNT) goto next_target_direction;
      if (Player[path_nation_filter].control != PLAYER_CONTROL_HUMAN) {
        /* @casm branch=near */ goto next_target_direction;
      }
      candidate_score += OVL19_FOREIGN_TILE_PENALTY;
    }
  }
  /* @casm branch=near */ if (candidate_score == 0) goto next_target_direction;
  value = candidate_score;
  /* @casm branch=near */ if (target_score <= value) goto next_target_direction;
  if (tile_flags == 0 || ((uint8_t)screen_read_b(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto target_check_feature;
target_cheap_step:
  step_cost = OVL19_CHEAP_STEP_COST;
  /* @casm pad=nop */ goto target_total_score;

target_check_feature:
  if (tile_feature != 0) {
    value = screen_read_a(neighbor_x, neighbor_y);
    if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) != 0) {
      value = neighbor_x;
      if (target_x == value) goto target_cheap_step;
      value = neighbor_y;
      if (target_y == value) goto target_cheap_step;
    }
  }
  if (fixed_cost != 0) {
    step_cost = OVL19_FIXED_STEP_COST;
    /* @casm pad=nop */ goto target_total_score;
  }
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
  if (candidate_score > value) {
    /* @casm branch=near */ goto next_target_direction;
  }
  value = find_or_report_unit_at_tile(neighbor_x, neighbor_y);
  tile_unit = value;
  value = calc_weighted_distance_a(path_cursor_x, path_cursor_y, neighbor_x, neighbor_y);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_PATHFINDING_PREFER_STRAIGHT)
  /* Among equal-cost shortest paths, prefer straight cardinal steps (even dirs 0=N,2=E,4=S,6=W)
   * over diagonal steps (odd dirs 1=NE,3=SE,5=SW,7=NW) without ever adding movement cost/turns. */
  if ((direction & 1) != 0) {
    value += 256;
  }
#endif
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
  /* @casm pad=nop */ goto next_target_direction;
compare_tiebreak:
  value = current_score;
  /* @casm branch=near */ if (candidate_cost >= value) goto next_target_direction;
  /* @casm pad=nop */ goto select_direction;

restore_cursor_if_failed:
  if (best_direction < 0) {
    value = cached_cursor_x;
    path_cursor_x = value;
    value = cached_cursor_y;
    path_cursor_y = value;
  }
  /* @casm branch=near */ if (show_scores == 0) goto return_local_direction;

/* Optional overlay of the local score grid and zoom controls. */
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
  if (queue_y < OVL19_LOCAL_WINDOW_SIZE) {
    value = window_y + queue_y;
    delta_y = value;
    grid_offset = queue_x;
    grid_offset <<= OVL19_LOCAL_WINDOW_SHIFT;
    column = queue_y;
    if (local_scores[(uint16_t)(column + grid_offset)] == 0) goto next_debug_column;
    {
      /* @casm loc=cx */ uint16_t score_val = (uint16_t)local_scores[(uint16_t)(column + grid_offset)];
      (/* @casm order=rtl */ ovl19_draw_debug_score(delta_x, value, score_val, OVL19_DEBUG_SCORE_COLOR));
    }
    /* @casm pad=nop */ goto next_debug_column;
  }
  /* @casm form=inc */ ++queue_x;
debug_row_loop:
  if (queue_x < OVL19_LOCAL_WINDOW_SIZE) {
    value = window_x + queue_x;
    delta_x = value;
    queue_y = 0;
    /* @casm pad=nop */ goto debug_column_loop;
  }
  ovl19_format_local_debug_message(debug_message, local_debug_format,
                                   path_cursor_x, path_cursor_y,
                                   target_x, target_y, cost_limit, best_direction);
  set_font_colors(OVL19_DEBUG_COLOR_TRANSPARENT, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR);
  (/* @casm form=lea */ ovl19_render_font_string(path_debug_surface, OVL19_DEBUG_TEXT_X, OVL19_DEBUG_TEXT_Y, 0, debug_message, path_debug_surface_offset, path_debug_surface_segment));
  value = read_key();
  debug_key = value;
  value = crt_toupper_check(value);
  debug_key = value;
  /* @casm pad=nop */ goto dispatch_local_key;

zoom_out_local:
  value = map_zoom;
  /* @casm form=dec */ --value;
  if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
save_local_zoom:
  map_zoom = value;
  goto render_local_scores;

zoom_in_local:
  value = map_zoom;
  /* @casm form=inc */ ++value;
  if (value <= OVL19_ZOOM_MAX) goto save_local_zoom;
  value = OVL19_ZOOM_MAX;
  goto save_local_zoom;

disable_debug:
  /* @casm form=sub-zero */ value = 0;
  show_local_scores = value;
  show_coarse_scores = value;
  goto redraw_local_view;

dispatch_local_key:
  if ((uint16_t)value == OVL19_KEY_ZOOM_OUT) goto zoom_out_local;
  if ((uint16_t)value <= OVL19_KEY_ZOOM_OUT) {
    /* @casm switch=dec-chain */ switch ((uint8_t)value) {
      case KEY_ESCAPE: goto disable_debug;
      case OVL19_KEY_ZOOM_IN: goto zoom_in_local;
    }
  }
redraw_local_view:
  value = ovl_21_thunk_0E1C(1);

return_local_direction:
  value = best_direction;
  /* @casm pad=nop */ return value;
}

/* Probe a local route between two tiles without nation-specific restrictions. */
/* @casm-func addr=0x0906 seg=0x0000 size=168 cc=far-callee reg-args=ax,dx,bx spill-args=target_x locals="int16_t saved_nation, int16_t result, int16_t pad_06, int16_t pad_08, int16_t pad_0a, int16_t pad_0c" label=ovl_19_thunk_227E */
int16_t ovl19_local_path_distance(int16_t target_x, int16_t target_y, int16_t origin_x, int16_t cost_limit, int16_t ocean, int16_t origin_y) {
  int16_t saved_nation;
  int16_t result;
  int16_t value = target_x;

  result = OVL19_PATH_FAILED;
  value -= origin_x;
  if (/* @casm form=or */ value <= 0) {
    value = target_x - origin_x;
    /* @casm form=not-inc */ value = -value;
  }
  if (/* @casm form=or */ value == 0) {
    value = target_y - origin_y;
    if (/* @casm form=or */ value <= 0) {
      value = target_y - origin_y;
      /* @casm form=not-inc */ value = -value;
    }
    if (/* @casm form=or */ value == 0) goto save_distance;
  }
  value = target_x - origin_x;
  if (/* @casm form=or */ value <= 0) {
    value = target_x - origin_x;
    /* @casm form=not-inc */ value = -value;
  }
  if (value >= OVL19_LOCAL_WINDOW_HALF) goto return_distance;
  value = target_y - origin_y;
  if (/* @casm form=or */ value <= 0) {
    value = target_y - origin_y;
    /* @casm form=not-inc */ value = -value;
  }
  if (value >= OVL19_LOCAL_WINDOW_HALF) goto return_distance;

  value = branchless_select_if_zero_imm8_i16((uint16_t)ocean, OVL19_LAND_PROBE_UNIT_DELTA, UNIT_TYPE_SHIP_MIN);
  path_unit_type = value;
  value = origin_x;
  path_cursor_x = value;
  value = origin_y;
  path_cursor_y = value;
  value = path_nation_filter;
  saved_nation = value;
  path_nation_filter = OVL19_ANY_NATION;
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

/* Find a coarse cell whose representative tile is locally reachable. */
/* @casm-func addr=0x09AE seg=0x0000 size=416 cc=near-caller reg-args=ax,dx,bx spill-args=ocean,tile_y,tile_x save-regs=si locals="int16_t candidate_x, int16_t coarse_x, int16_t candidate_y, int16_t coarse_y, int16_t distance, int16_t direction, int16_t best_direction, int16_t base_x, int16_t base_y, int16_t best_distance" label=find_connected_coarse_cell_entry */
int16_t ovl19_find_connected_coarse_cell(int16_t tile_x, int16_t tile_y, int16_t ocean) {
  int16_t candidate_x;
  int16_t coarse_x;
  int16_t candidate_y;
  int16_t coarse_y;
  int16_t distance;
  int16_t direction;
  int16_t best_direction;
  int16_t base_x;
  int16_t base_y;
  int16_t best_distance;
  int16_t value = tile_x;
  int16_t coord_y = tile_y;
  int16_t column = ocean;

  best_direction = OVL19_PATH_FAILED;
  value >>= OVL19_COARSE_CELL_SHIFT;
  base_x = value;
  coord_y >>= OVL19_COARSE_CELL_SHIFT;
  base_y = coord_y;
  if (/* @casm form=or */ column != 0) {
    int16_t grid_offset = value * OVL19_COARSE_HEIGHT;
    column = coord_y;
    /* @casm form=share-tail */ if (coarse_sea_edges[(uint16_t)(column + grid_offset)] == 0) goto try_base_cell;
    /* @casm pad=nop */ goto set_base_dir;
  }
  {
    int16_t grid_offset = value * OVL19_COARSE_HEIGHT;
    column = coord_y;
    if (coarse_land_edges[(uint16_t)(column + grid_offset)] == 0) goto try_base_cell;
  }
set_base_dir:
  best_direction = DIR_NONE;

try_base_cell:
  if (best_direction == DIR_NONE) {
    {
      int16_t sx = base_x;
      sx <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++sx;
      int16_t sy = base_y;
      sy <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++sy;
      value = ovl19_find_matching_tile(sx, sy, &candidate_x, ocean, &candidate_y);
    }
    if (/* @casm form=or */ value != 0) {
      value = ovl19_call_local_distance(candidate_x, candidate_y, tile_x, OVL19_COARSE_LINK_LIMIT, ocean, tile_y);
      if (/* @casm form=or */ value >= 0) goto check_coarse_result;
    }
    best_direction = OVL19_PATH_FAILED;
  }
check_coarse_result:
  /* @casm branch=near */ if (best_direction >= 0) goto publish_coarse_cursor;
  best_distance = OVL19_SCORE_INFINITY;
  direction = 0;
  /* @casm pad=nop */ goto coarse_scan_loop;

check_coarse_y:
  if (coarse_y >= 0) {
    if (coarse_y < OVL19_COARSE_HEIGHT) goto check_sea_edge;
  }
next_coarse_dir:
  /* @casm form=inc */ ++direction;
coarse_scan_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto publish_coarse_cursor;
  column = direction;
  value = (int8_t)(y_offsets[(uint16_t)column]) + base_y;
  coarse_y = value;
  value = (int8_t)(x_offsets[(uint16_t)column]) + base_x;
  coarse_x = value;
  if (/* @casm form=or */ value < 0) goto next_coarse_dir;
  if (value < OVL19_COARSE_WIDTH) goto check_coarse_y;
  goto next_coarse_dir;

check_sea_edge:
  if (ocean != 0) {
    int16_t grid_offset = value * OVL19_COARSE_HEIGHT;
    column = coarse_y;
    if (coarse_sea_edges[(uint16_t)(column + grid_offset)] != 0) goto candidate_pixel;
  }
  if (ocean != 0) goto next_coarse_dir;
  {
    int16_t grid_offset = value * OVL19_COARSE_HEIGHT;
    column = coarse_y;
    if (coarse_land_edges[(uint16_t)(column + grid_offset)] == 0) goto next_coarse_dir;
  }

candidate_pixel:
  {
    int16_t dx = coarse_x;
    dx <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++dx;
    candidate_x = dx;
    dx -= tile_x;
    dx = -dx;
    int16_t dy = column;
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
    int16_t sy = candidate_y;
    int16_t sx = candidate_x;
    value = ovl19_find_matching_tile(sx, sy, &candidate_x, ocean, out_y_ptr);
  }
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto next_coarse_dir;
  value = ovl19_call_local_distance(candidate_x, candidate_y, tile_x, OVL19_COARSE_LINK_LIMIT, ocean, tile_y);
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_coarse_dir;
  value = distance;
  best_distance = value;
  value = direction;
  best_direction = value;
  /* @casm pad=nop */ goto next_coarse_dir;

publish_coarse_cursor:
  if (best_direction >= 0) {
    column = best_direction;
    value = (int8_t)(x_offsets[(uint16_t)column]) + base_x;
    path_cursor_x = value;
    value = (int8_t)(y_offsets[(uint16_t)column]) + base_y;
    path_cursor_y = value;
  }
  if (best_direction >= 0) {
    value = 1;
    /* @casm pad=nop */ return value;
  }
  /* @casm form=sub-zero */ value = 0;
  /* @casm pad=nop */ return value;
}

/* Flood the coarse connectivity grid from the destination and choose a waypoint. */
/* @casm-func addr=0x0B4E seg=0x0000 size=1062 cc=far-callee reg-args=ax,dx,bx spill-args=dest_x,start_y,start_x save-regs=si locals="int16_t neighbor_x, int16_t connected, uint8_t debug_message[80], int16_t neighbor_y, int16_t distance_score, int16_t best_pixel_x[1], int16_t direction, int16_t best_pixel_y, int16_t best_found, int16_t best_direction, int16_t queue_x, int16_t queue_y, int16_t sea_unit, int16_t neighbor_score, int16_t show_scores, int16_t original_pixel_x, int16_t adjacency_mask, int16_t original_pixel_y, int16_t distance, int16_t min_score, int16_t debug_key, int16_t grid_index" label=ovl_19_thunk_27D0 */
int16_t ovl19_find_coarse_path(int16_t start_x, int16_t start_y, int16_t dest_x, int16_t dest_y) {
  int16_t neighbor_x;
  int16_t connected;
  uint8_t debug_message[80];
  int16_t neighbor_y;
  /* @casm init=uninit */ int16_t distance_score;
  int16_t best_pixel_x[1];
  int16_t direction;
  /* @casm init=uninit */ int16_t best_pixel_y;
  int16_t best_found;
  /* @casm init=uninit */ int16_t best_direction;
  int16_t queue_x;
  int16_t queue_y;
  int16_t sea_unit;
  int16_t neighbor_score;
  int16_t show_scores;
  /* @casm init=uninit */ int16_t original_pixel_x;
  int16_t adjacency_mask;
  /* @casm init=uninit */ int16_t original_pixel_y;
  int16_t distance;
  int16_t min_score;
  int16_t debug_key;
  int16_t grid_index;
  int16_t entry_y = start_y;
  uint16_t column = (uint16_t)dest_x;
  int16_t value;
  /* @casm loc=cx */ int16_t score;
  uint8_t mask;
  int16_t grid_offset;

  connected = 0;
  value = show_coarse_scores;
  show_scores = value;
  if (/* @casm form=or */ value == 0) {
    if ((path_debug_flags & OVL19_DEBUG_FLAG_COARSE) != 0) {
      if (/* @casm form=dir-rm */ path_show_all == value) {
        value = path_view_nation_word;
        if (/* @casm form=dir-rm */ path_nation_filter != value) goto set_coarse_target;
      }
      show_scores = 1;
    }
  }
set_coarse_target:
  value = column;
  path_cursor_x = value;
  value = dest_y;
  path_cursor_y = value;
  if (path_unit_type >= UNIT_TYPE_SHIP_MIN) {
    if (path_unit_type <= UNIT_TYPE_SHIP_MAX) {
      sea_unit = 1;
      goto check_start_cell;
    }
  }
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
  crt_memset_and_labs(coarse_scores, OVL19_SCORE_UNVISITED, OVL19_COARSE_SCORES_BYTES);
  queue_read = 0;
  {
    uint8_t seed_x = (uint8_t)path_cursor_x;
    path_queue_x[0] = seed_x;
  }
  {
    uint8_t seed_y = (uint8_t)path_cursor_y;
    path_queue_y[0] = seed_y;
  }
  queue_write = 1;
  grid_offset = path_cursor_x * OVL19_COARSE_HEIGHT;
  column = path_cursor_y;
  ds_coarse_scores_set((uint16_t)(column + grid_offset), OVL19_SCORE_SEED);

pop_coarse_queue:
  column = queue_read;
  value = (uint8_t)path_queue_x[(uint16_t)column];
  queue_x = value;
  value = (uint8_t)path_queue_y[(uint16_t)column];
  queue_y = value;
  {
    /* @casm loc=bl */ uint8_t next = (uint8_t)column;
    /* @casm form=inc */ ++next;
    column = (uint16_t)next;
    queue_read = column;
  }
  value = queue_x;
  if (start_x != value) goto read_coarse_score;
  value = queue_y;
  if (start_y != value) goto read_coarse_score;
  connected = 1;
  /* @casm pad=nop */ goto finish_coarse_search;

restore_dest_cursor:
  value = dest_x;
  path_cursor_x = value;
  value = dest_y;
  path_cursor_y = value;
  /* @casm pad=nop */ goto preserve_local_debug_flag;

read_coarse_score:
  column = queue_x * OVL19_COARSE_HEIGHT;
  column += queue_y;
  value = (uint8_t)ds_coarse_scores_get((uint16_t)column);
  distance_score = value;
  grid_index = column;
  if (sea_unit != 0) {
    mask = ds_coarse_sea_edges_get((uint16_t)column);
    /* @casm pad=nop */ goto store_coarse_mask;
  }
  grid_offset = queue_x * OVL19_COARSE_HEIGHT;
  column = queue_y;
  mask = ds_coarse_land_edges_get((uint16_t)(column + grid_offset));
store_coarse_mask:
  value = (/* @casm form=sub-zero */ (int16_t)mask);
  adjacency_mask = value;
  direction = 0;

coarse_flood_loop:
  {
    /* @casm loc=cl */ uint8_t shift = (uint8_t)direction;
    int16_t bit = 1;
    bit <<= shift;
    if ((adjacency_mask & bit) == 0) goto next_coarse_direction;
  }
  column = direction;
  value = (int8_t)y_offsets[(uint16_t)column] + queue_y;
  neighbor_y = value;
  value = (int8_t)x_offsets[(uint16_t)column] + queue_x;
  neighbor_x = value;
  grid_offset = value * OVL19_COARSE_HEIGHT;
  column = neighbor_y;
  if (coarse_scores[(uint16_t)(column + grid_offset)] == OVL19_SCORE_UNVISITED) {
    {
      /* @casm loc=cl */ uint8_t next_score = (uint8_t)distance_score;
      /* @casm form=inc */ ++next_score;
      coarse_scores[(uint16_t)(column + grid_offset)] = next_score;
    }
    grid_offset = queue_write;
    path_queue_x[(uint16_t)grid_offset] = (uint8_t)value;
    {
      /* @casm loc=bl */ uint8_t y_byte = (uint8_t)column;
      path_queue_y[(uint16_t)grid_offset] = y_byte;
    }
    value = grid_offset;
    {
      uint8_t next_write = (uint8_t)value;
      /* @casm form=inc */ ++next_write;
      value = (uint16_t)next_write;
      queue_write = value;
    }
  }
next_coarse_direction:
  /* @casm form=inc */ ++direction;
  if (direction < DIR_COUNT) goto coarse_flood_loop;
  if (connected == 0) {
    value = queue_read;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ queue_write != value) goto pop_coarse_queue;
  }
finish_coarse_search:
  best_found = 0;
  /* @casm branch=near */ if (connected == 0) goto select_cursor;
  min_score = OVL19_SCORE_INFINITY;
  best_direction = OVL19_PATH_FAILED;
  if (sea_unit != 0) {
    grid_offset = start_x * OVL19_COARSE_HEIGHT;
    column = start_y;
    mask = coarse_sea_edges[(uint16_t)(column + grid_offset)];
  } else {
    grid_offset = start_x * OVL19_COARSE_HEIGHT;
    column = start_y;
    mask = coarse_land_edges[(uint16_t)(column + grid_offset)];
  }
  value = ((int16_t)mask);
  adjacency_mask = value;
  direction = 0;
  /* @casm pad=nop */ goto best_coarse_loop;

compare_equal_coarse_score:
  value = min_score;
  if (score != value) goto next_best_coarse_dir;
  {
    int16_t pixel_x;
    int16_t pixel_y;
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
  if (direction < DIR_COUNT) {
    {
      /* @casm loc=cl */ uint8_t shift = (uint8_t)direction;
      int16_t bit = 1;
      bit <<= shift;
      if ((adjacency_mask & bit) == 0) goto next_best_coarse_dir;
    }
    column = direction;
    value = (int8_t)y_offsets[(uint16_t)column] + start_y;
    neighbor_y = value;
    value = (int8_t)x_offsets[(uint16_t)column] + start_x;
    neighbor_x = value;
    grid_offset = value * OVL19_COARSE_HEIGHT;
    column = neighbor_y;
    score = (uint8_t)coarse_scores[(uint16_t)(column + grid_offset)];
    neighbor_score = score;
    if (/* @casm form=or */ score == 0) goto next_best_coarse_dir;
    if (score >= min_score) goto compare_equal_coarse_score;
    min_score = score;
    score = direction;
    best_direction = score;
    {
      int16_t pixel_x = value;
      pixel_x <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++pixel_x;
      /* @casm loc=bx */ int16_t pixel_y = column;
      pixel_y <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++pixel_y;
      value = (/* @casm order=rtl */ calc_weighted_distance_a(dest_x, dest_y, pixel_x, pixel_y));
    }
    /* @casm pad=nop */ goto save_tiebreak;
  }
  if (best_direction >= 0) {
    column = best_direction;
    value = (int8_t)y_offsets[(uint16_t)column] + start_y;
    value <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++value;
    best_pixel_y = value;
    score = value;
    value = (int8_t)x_offsets[(uint16_t)column] + start_x;
    value <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++value;
    best_pixel_x[0] = value;
    original_pixel_x = value;
    original_pixel_y = score;
    best_found = 1;
    {
      int16_t *out_y = &best_pixel_y;
      value = ovl19_find_matching_tile(value, score, best_pixel_x, sea_unit, out_y);
    }
  }
select_cursor:
  if (best_found != 0) {
    value = best_pixel_x[0];
    path_cursor_x = value;
    value = best_pixel_y;
  } else {
    value = dest_x;
    path_cursor_x = value;
    value = dest_y;
  }
  path_cursor_y = value;
  /* @casm branch=near */ if (show_scores == 0) goto preserve_local_debug_flag;

/* Optional overlay of the coarse score grid and zoom controls. */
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
  if (queue_x < OVL19_COARSE_WIDTH) {
    grid_offset = queue_x * OVL19_COARSE_HEIGHT;
    column = queue_y;
    if (coarse_scores[(uint16_t)(column + grid_offset)] == OVL19_SCORE_UNVISITED) goto next_debug_x;
    {
      int16_t pixel_x;
      /* @casm loc=bx */ int16_t pixel_y;
      uint16_t score_val;
      pixel_x = queue_x;
      pixel_x <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++pixel_x;
      pixel_y = column;
      pixel_y <<= OVL19_COARSE_CELL_SHIFT;
      /* @casm form=inc */ ++pixel_y;
      score_val = (uint16_t)coarse_scores[(uint16_t)(column + grid_offset)];
      (/* @casm order=rtl */ ovl19_draw_debug_score(pixel_x, pixel_y, score_val, OVL19_DEBUG_SCORE_COLOR));
    }
    /* @casm pad=nop */ goto next_debug_x;
  }
  /* @casm form=inc */ ++queue_y;
coarse_debug_y_loop:
  if (queue_y < OVL19_COARSE_HEIGHT) {
    queue_x = 0;
    goto coarse_debug_x_loop;
  }
  (ovl19_format_coarse_debug_message(debug_message, coarse_debug_format,
      best_direction, (int8_t)x_offsets[(uint16_t)best_direction], (int8_t)y_offsets[(uint16_t)best_direction],
      best_pixel_x[0], best_pixel_y, original_pixel_x, original_pixel_y, start_x << OVL19_COARSE_CELL_SHIFT, start_y << OVL19_COARSE_CELL_SHIFT));
  set_font_colors(OVL19_DEBUG_COLOR_TRANSPARENT, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR, OVL19_DEBUG_TEXT_COLOR);
  (/* @casm form=lea */ ovl19_render_font_string(path_debug_surface, OVL19_DEBUG_TEXT_X, OVL19_DEBUG_TEXT_Y, 0, debug_message, path_debug_surface_offset, path_debug_surface_segment));
  value = read_key();
  debug_key = value;
  value = crt_toupper_check(value);
  debug_key = value;
  goto dispatch_coarse_key;

zoom_out_coarse:
  value = map_zoom;
  /* @casm form=dec */ --value;
  if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
save_coarse_zoom:
  map_zoom = value;
  goto render_coarse_scores;
zoom_in_coarse:
  value = map_zoom;
  /* @casm form=inc */ ++value;
  if (value <= OVL19_ZOOM_MAX) goto save_coarse_zoom;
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
  if ((uint16_t)value <= OVL19_KEY_ZOOM_OUT) {
    uint8_t key = (uint8_t)value;
    /* @casm switch=dec-chain */ switch (key) {
      case KEY_ESCAPE: goto disable_coarse_debug;
      case OVL19_KEY_ZOOM_IN: goto zoom_in_coarse;
    }
  }
redraw_coarse_view:
  value = ovl_21_thunk_0E1C(1);
preserve_local_debug_flag:
  if (show_scores != 0) {
    show_local_scores = 1;
  }
  value = connected;
  /* @casm pad=nop */ return value;
}

/* Select the next unit step: direct neighbor, local route, coarse waypoint,
 * then a weighted greedy fallback with reverse-step avoidance. */
/* @casm-func addr=0x0F74 seg=0x0000 size=1598 cc=far-caller reg-args=ax spill-args=unit_index save-regs=si locals="int16_t pad_02, int16_t abs_dx, int16_t pad_06, int16_t neighbor_x, int16_t abs_dy, int16_t neighbor_y, int16_t pad_0e, int16_t target_distance, int16_t direction, int16_t origin_flags, int16_t local_path_failed, int16_t dest_x, int16_t best_direction, int16_t origin_feature, int16_t dest_y, int16_t random_tries, int16_t candidate_cost, int16_t sea_unit, int16_t ai_controlled, int16_t abs_target_dx, int16_t abs_target_dy, int16_t terrain, int16_t nation, int16_t show_step, int16_t delta_x, int16_t distance, int16_t current_x, int16_t delta_y, int16_t pad_3a, int16_t best_cost, int16_t current_y, int16_t pad_40, int16_t pad_42, int16_t pad_44, int16_t temp" label=ovl_19_thunk_2210 */
int16_t ovl19_compute_unit_movement_step(int16_t unit_index) {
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
  int16_t value = unit_index;
  /* @casm loc=cx */ int16_t aux;
  int16_t other_value;
  int16_t saved_unit_offset;
  int16_t unit_offset;
  int16_t index_offset;

  best_direction = OVL19_PATH_FAILED;
  show_step = 0;
  if ((path_debug_flags & OVL19_DEBUG_FLAG_STEP) != 0) {
    if (path_show_all == 0) {
      unit_offset = value * UNIT_STRIDE;
      {
        uint8_t owner = ds_unit_owner_get((uint16_t)unit_offset);
        owner &= NATION_INDEX_MASK;
        if (owner != view_nation) goto load_unit_state;
      }
    }
    show_step = 1;
  }
load_unit_state:
  unit_offset = unit_index * UNIT_STRIDE;
  value = (uint8_t)ds_unit_goto_x_get((uint16_t)unit_offset);
  dest_x = value;
  value = (uint8_t)ds_unit_goto_y_get((uint16_t)unit_offset);
  dest_y = value;
  value = (uint8_t)ds_unit_x_get((uint16_t)unit_offset);
  current_x = value;
  value = (uint8_t)ds_unit_y_get((uint16_t)unit_offset);
  current_y = value;
  value = (uint8_t)ds_unit_type_get((uint16_t)unit_offset);
  aux = value;
  path_unit_type = value;
  {
    /* @casm loc=cl */ uint8_t unit_type = (uint8_t)aux;
    if (unit_type < (uint8_t)UNIT_TYPE_SHIP_MIN || unit_type > (uint8_t)UNIT_TYPE_SHIP_MAX) goto land_movement;
  }
  sea_unit = 1;
  goto check_dest_bounds;
land_movement:
  sea_unit = 0;

check_dest_bounds:
  value = check_bounds_2d(dest_x, dest_y);
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto commit_direction;
  value = current_x;
  if (dest_x == value) {
    value = current_y;
    /* @casm branch=near */ if (dest_y == value) goto commit_direction;
  }
  unit_offset = unit_index * UNIT_STRIDE;
  {
    uint8_t owner = ds_unit_owner_get((uint16_t)unit_offset);
    value = (uint16_t)owner & NATION_INDEX_MASK;
  }
  nation = value;
  unit_offset = value * PLAYER_STRIDE;
  value = (int16_t)(ds_player_control_get((uint16_t)unit_offset) < (uint8_t)1);
  ai_controlled = value;
  value = dest_x - current_x;
  delta_x = value;
  aux = dest_y - current_y;
  delta_y = aux;
  if (/* @casm form=or */ value <= 0) {
    /* @casm form=not-inc */ value = -value;
  }
  if (value <= 1) {
    if (/* @casm form=or */ aux > 0) {
      value = aux;
    } else {
      value = aux;
      /* @casm form=not-inc */ value = -value;
    }
    if (value <= 1) {
      value = delta_x;
      value = ovl19_call_direction(value, aux);
      best_direction = value;
      /* @casm pad=nop */ goto commit_direction;
    }
  }
  /* Nearby destinations can be handled entirely by the local flood. */
  local_path_failed = 0;
  value = dest_x - current_x;
  if (/* @casm form=or */ value <= 0) {
    value = dest_x - current_x;
    /* @casm form=not-inc */ value = -value;
  }
  if (value < OVL19_LOCAL_NEAR_RANGE) {
    value = dest_y - current_y;
    temp = value;
    if (/* @casm form=or */ value <= 0) {
      value = dest_y - current_y;
      /* @casm form=not-inc */ value = -value;
    }
    if (value < OVL19_LOCAL_NEAR_RANGE) {
      value = dest_x;
      path_cursor_x = value;
      {
        /* @casm loc=cx */ int16_t dest_y_val = dest_y;
        path_cursor_y = dest_y_val;
      }
      value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_NEAR);
      best_direction = value;
      if (/* @casm form=or */ value >= 0) {
        /* @casm branch=near */ if (show_step == 0) goto commit_direction;
        (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_near, value, dest_x, dest_y));
        /* @casm pad=nop */ goto commit_direction;
      }
      local_path_failed = 1;
    }
  }
  value = ovl19_call_coarse_path(current_x, current_y, dest_x, dest_y);
  if (/* @casm form=or */ value == 0) {
    /* @casm branch=near */ if (local_path_failed != value) goto check_european_fallback;
  }
  value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_COARSE);
  best_direction = value;
  if (/* @casm form=or */ value >= 0) goto check_coarse_local_result;
  value = coarse_ref_y;
  value <<= OVL19_COARSE_CELL_SHIFT;
  /* @casm form=inc */ ++value;
  path_cursor_y = value;
prepare_coarse_x:
  {
    int16_t py = value;
    int16_t px = coarse_ref_x;
    px <<= OVL19_COARSE_CELL_SHIFT;
    /* @casm form=inc */ ++px;
    path_cursor_x = px;
    (/* @casm form=lea */ ovl19_find_matching_tile(px, py, &path_cursor_x, sea_unit, &path_cursor_y));
  }
  value = ovl19_call_local_score(current_x, current_y, OVL19_LOCAL_SCORE_LIMIT_COARSE);
  best_direction = value;

check_coarse_local_result:
  if (/* @casm form=or */ value >= 0) {
    {
      unit_offset = unit_index * UNIT_STRIDE;
      if (ds_unit_moves_get((uint16_t)unit_offset) == 0 ||
          ds_unit_order_get((uint16_t)unit_offset) != OVL19_ORDER_AI_GOTO ||
          ds_unit_sprite_get((uint16_t)unit_offset) == OVL19_SPRITE_NO_WANDER ||
          (int8_t)ds_unit_display_step_get((uint16_t)unit_offset) < 0) goto maybe_notify_coarse_step;
      {
        int16_t rev = (int8_t)((uint8_t)ds_unit_display_step_get((uint16_t)unit_offset) ^ DIR_OPPOSITE_XOR);
        if (rev != best_direction) goto maybe_notify_coarse_step;
      }
    }
    {
      int16_t dx_val = dest_x;
      path_cursor_x = dx_val;
      {
        /* @casm loc=cx */ int16_t dy_val = dest_y;
        path_cursor_y = dy_val;
        if (show_step != 0) {
          ovl19_notify_path_step(path_msg_three, best_direction, dx_val, dy_val);
        }
      }
    }
  }
/* Only European units use the greedy fallback. */
check_european_fallback:
  unit_offset = unit_index * UNIT_STRIDE;
  {
    uint8_t owner = ds_unit_owner_get((uint16_t)unit_offset);
    owner &= NATION_INDEX_MASK;
    if (owner < (uint8_t)EUROPEAN_NATION_COUNT) goto compute_remaining_delta;
  }
  /* @casm branch=near */ goto commit_direction;

compute_remaining_delta:
  value = path_cursor_y - current_y;
  delta_y = value;
  value = path_cursor_x - current_x;
  delta_x = value;
  if (/* @casm form=or */ value <= 0) goto abs_remaining_x;
  goto store_abs_x;

maybe_notify_coarse_step:
  /* @casm branch=near */ if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_four, path_cursor_x, path_cursor_y, best_direction));
  goto commit_direction;

abs_remaining_x:
  /* @casm form=not-inc */ value = -value;
store_abs_x:
  abs_target_dx = value;
  if (delta_y > 0) {
    value = delta_y;
    /* @casm pad=nop */ goto store_abs_y;
  }
  value = delta_y;
  /* @casm form=not-inc */ value = -value;
store_abs_y:
  abs_target_dy = value;
  if (value < abs_target_dx) {
    value = abs_target_dx;
  }
  value += abs_target_dy;
  value += abs_target_dx;
  target_distance = value;
  if (delta_x != 0 || delta_y != 0) goto init_neighbor_choice;
  {
    unit_offset = unit_index * UNIT_STRIDE;
    ds_unit_order_set((uint16_t)unit_offset, OVL19_ORDER_NONE);
    if (ai_controlled != 0 ||
        ds_unit_type_get((uint16_t)unit_offset) < (uint8_t)UNIT_TYPE_SHIP_MIN ||
        ds_unit_type_get((uint16_t)unit_offset) > (uint8_t)UNIT_TYPE_SHIP_MAX) goto reset_arrived_unit;
  }
  saved_unit_offset = unit_offset;
  (/* @casm order=rtl */ disband_excess_sea_units(unit_index));
  move_and_continue_unit(unit_index, (uint8_t)ds_unit_goto_x_get((uint16_t)saved_unit_offset), (uint8_t)ds_unit_goto_y_get((uint16_t)saved_unit_offset));
reset_arrived_unit:
  value = update_unit_field_02(unit_index);
  /* @casm branch=near */ if (show_step == 0) goto commit_direction;
  (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_five, path_cursor_x, path_cursor_y, best_direction));
  goto commit_direction;

/* Greedy local step heuristic when BFS and coarse routing fail. */
init_neighbor_choice:
  best_cost = OVL19_STEP_COST_INFINITY;
  best_direction = DIR_NONE;
  value = path_tile_flags_word(current_x, current_y);
  value &= TILE_FLAG_ROAD_OR_RIVER;
  origin_flags = value;
  value = ovl19_tile_data_word(current_x, current_y);
  value &= TILE_FLAG_RIVER_MAJOR;
  origin_feature = value;
  value = check_entity_at_or_adjacent(current_x, current_y, nation);
  direction = 0;
  goto move_direction_loop;

abs_candidate_dx:
  value = aux;
  /* @casm form=not-inc */ value = -value;
candidate_abs_x:
  abs_dx = value;
  if (/* @casm form=or */ other_value > 0) {
    value = other_value;
  } else {
    value = other_value;
    /* @casm form=not-inc */ value = -value;
  }
  abs_dy = value;
  if (value < abs_dx) {
    value = abs_dx;
  }
  value += abs_dy;
  value += abs_dx;
  distance = value;
  if (ai_controlled == 0 || value <= target_distance) goto check_candidate_bounds;
next_move_direction:
  /* @casm form=inc */ ++direction;
move_direction_loop:
  /* @casm branch=near */ if (direction >= DIR_COUNT) goto avoid_reverse_step;
  index_offset = direction;
  value = (int8_t)(x_offsets[(uint16_t)index_offset]);
  aux = value;
  value += current_x;
  neighbor_x = value;
  value = (int8_t)(y_offsets[(uint16_t)index_offset]);
  other_value = value;
  value += current_y;
  neighbor_y = value;
  aux -= delta_x;
  aux = -aux;
  other_value -= delta_y;
  other_value = -other_value;
  if (/* @casm form=or */ aux <= 0) goto abs_candidate_dx;
  value = aux;
  /* @casm pad=nop */ goto candidate_abs_x;

check_candidate_bounds:
  value = check_bounds_2d(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value == 0) goto next_move_direction;
  value = get_terrain_type_ex(neighbor_x, neighbor_y);
  terrain = value;
  value = check_tile_has_tribe(neighbor_x, neighbor_y);
  if (/* @casm form=or */ value >= 0) {
    if (value != nation) goto candidate_native_owner;
  }
  if (terrain != TERRAIN_OCEAN) {
    if (terrain != TERRAIN_HIGH_SEAS) goto candidate_land;
  }
  temp = 1;
  /* @casm pad=nop */ goto validate_candidate_terrain;
candidate_land:
  temp = 0;
validate_candidate_terrain:
  value = temp;
  if (sea_unit == value) {
    if (sea_unit == 0) goto candidate_check_route;
    {
      uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
      if ((/* @casm form=dec */ --feature) == (uint8_t)0) goto candidate_check_route;
    }
  }
candidate_native_owner:
  value = get_indian_nation_at_tile(neighbor_x, neighbor_y);
  /* @casm branch=near */ if (value != nation) goto next_move_direction;
  value = neighbor_x;
  /* @casm branch=near */ if (dest_x != value) goto next_move_direction;
  value = neighbor_y;
  /* @casm branch=near */ if (dest_y != value) goto next_move_direction;

candidate_check_route:
  if (origin_flags == 0 ||
      ((uint8_t)path_tile_flags_word(neighbor_x, neighbor_y) & TILE_FLAG_ROAD_OR_RIVER) == 0) goto candidate_check_feature;
candidate_cheap_step:
  candidate_cost = OVL19_CHEAP_STEP_COST;
  goto candidate_weighted_cost;
candidate_check_feature:
  if (origin_feature != 0) {
    value = ovl19_tile_data_word(neighbor_x, neighbor_y);
    if (((uint8_t)value & TILE_FLAG_RIVER_MAJOR) != 0) {
      value = neighbor_x;
      if (current_x == value) goto candidate_cheap_step;
    }
  }
  {
    value = neighbor_y;
    if (current_y == value) goto candidate_cheap_step;
    value = get_unit_combat_strength(unit_index);
    if ((uint8_t)value <= 1) goto candidate_fixed_cost;
    {
      index_offset = terrain;
      index_offset <<= TERRAIN_TABLE_SHIFT;
      value = (uint8_t)(terrain_movement_cost_table[(uint16_t)index_offset]);
    }
  }
  {
    aux = value;
    value <<= 1;
    value += aux;
    /* @casm pad=nop */ goto save_candidate_cost;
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
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_PATHFINDING_PREFER_STRAIGHT)
  /* Greedy fallback tie-breaker: +6 favors straight over diagonal when total turns tie (diff=5),
   * while keeping true diagonal shortcuts cheaper than 2-step L-paths (diff=9). */
  if ((direction & 1) != 0) {
    candidate_cost += 6;
  }
#endif
  if (candidate_cost >= value) {
    /* @casm branch=near */ goto next_move_direction;
  }
  value = direction;
  best_direction = value;
  value = candidate_cost;
  best_cost = value;
  /* @casm pad=nop */ goto next_move_direction;

avoid_reverse_step:
  unit_offset = unit_index * UNIT_STRIDE;
  if ((int8_t)ds_unit_display_step_get((uint16_t)unit_offset) < 0) {
    /* @casm branch=near */ goto maybe_show_final_step;
  }
  {
    int16_t rev = (int8_t)((uint8_t)ds_unit_display_step_get((uint16_t)unit_offset) ^ DIR_OPPOSITE_XOR);
    if (rev != best_direction) {
      /* @casm branch=near */ goto maybe_show_final_step;
    }
  }
  best_direction = OVL19_PATH_FAILED;
  if (ds_unit_order_get((uint16_t)unit_offset) != OVL19_ORDER_AI_GOTO) {
    /* @casm branch=near */ goto reset_if_no_direction;
  }
  if (ds_unit_sprite_get((uint16_t)unit_offset) == OVL19_SPRITE_NO_WANDER) {
    /* @casm branch=near */ goto reset_if_no_direction;
  }
  random_tries = 0;
  goto random_exit_test;
random_fallback_loop:
  /* @casm branch=near */ if (random_tries >= DIR_COUNT) goto reset_if_no_direction;
  value = random_in_range(0, DIR_MAX);
  {
    index_offset = value;
    best_direction = index_offset;
    value = (int8_t)(x_offsets[(uint16_t)index_offset]) + current_x;
    neighbor_x = value;
    aux = value;
    value = (int8_t)(y_offsets[(uint16_t)index_offset]) + current_y;
    neighbor_y = value;
    value = check_tile_has_tribe(aux, value);
  }
  if (/* @casm form=or */ value >= 0) {
    if (value != nation) goto reject_random_direction;
  }
  value = check_tile_is_ocean(neighbor_x, neighbor_y);
  if (value == sea_unit) {
    if (/* @casm form=or */ value != 0) {
      uint8_t feature = (uint8_t)screen_read_c_nibble(neighbor_x, neighbor_y);
      if ((/* @casm form=dec */ --feature) != (uint8_t)0) goto reject_random_direction;
    }
    value = check_bounds_2d(neighbor_x, neighbor_y);
    if (/* @casm form=or */ value != 0) goto next_random_try;
  }
reject_random_direction:
  best_direction = OVL19_PATH_FAILED;
next_random_try:
  /* @casm form=inc */ ++random_tries;
random_exit_test:
  /* @casm branch=near */ if (best_direction < 0) goto random_fallback_loop;

reset_if_no_direction:
  if (best_direction < 0) {
    value = update_unit_field_02(unit_index);
  }
maybe_show_final_step:
  if (show_step != 0) {
    (/* @casm order=rtl */ ovl19_notify_path_step(path_msg_step, best_direction, (int8_t)PathUnitStep[unit_index].display_step, 0));
  }
  if (best_direction == DIR_NONE) {
    value = update_unit_field_02(unit_index);
    best_direction = OVL19_PATH_FAILED;
    if (show_step != 0) {
      (/* @casm order=rtl form=shared-call */ ovl19_notify_path_step(path_msg_seven, 0, 0, 0));
    }
  }
commit_direction:
  /* @casm form=sub-zero */ value = 0;
  show_local_scores = value;
  show_coarse_scores = value;
  {
    uint8_t step_byte = (uint8_t)best_direction;
    PathUnitStep[unit_index].display_step = step_byte;
  }
  return best_direction;
}

/* @casm-thunk target=0x1a1f:0x27e label=local_distance_dispatch */
/* @casm-thunk target=0x1a1f:0x59c label=direction_dispatch */
/* @casm-thunk target=0x1a1f:0x5f0 label=local_score_dispatch */
/* @casm-thunk target=0x1a1f:0x7d0 label=coarse_path_dispatch */
/* @casm-pad bytes=10 byte=0x00 */
