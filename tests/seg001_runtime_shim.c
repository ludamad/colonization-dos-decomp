/* Runtime backing store & headless UI stubs to link src/resident/seg001.c
 * natively against a DOS MEMDUMP.BIN snapshot for game-logic testing. */
#include <stdio.h>
#include "dos_snapshot.h"

/* Core shared globals from overlay_stubs.h not yet in dos_snapshot.c */
struct BuildingRecord BuildingRecord[48];
struct UnitTypeProps UnitTypeProps[28];
struct UnitTypeTable UnitTypeTable[28];
struct NationDisplayLookup NationDisplayLookup[16];

int16_t active_unit = -1;
int16_t adjacent_owner = -1;
uint16_t autumn = 0;
int16_t best_adjacent_x = 0;
int16_t best_adjacent_y = 0;
uint8_t colony_ship_type[16 * 78]; /* 78-byte stride tribe/nation table (DS:0x5970) */
struct NativeNation NativeNation[8];
struct NativeNation *current_native_nation = &NativeNation[0];
uint16_t current_colony_flag_id = 0;
uint16_t current_colony_id_plus4 = 0;
uint16_t current_colony_id = 0;
uint16_t current_colony_row_ptr = 0;
struct Colony *current_colony = 0;
struct Tribe *current_tribe = 0;
int16_t display_lookup_a_primary = 0;
int16_t display_lookup_a_secondary = 0;
int16_t display_lookup_b_primary = 0;
int16_t display_lookup_b_secondary = 0;
int16_t display_lookup_primary_index = 0;
int16_t display_lookup_secondary_index = 0;
/* game_options / game_options_low / game_options_high live in g_dos_ds[0x5382..0x5383] */
int16_t nation_display_words[4];
int16_t nearest_colony_distance = 0;
int16_t ocean_event_flag = 0;
int16_t resource_seed = 0;
int16_t terrain_display_mode = 0;
int16_t terrain_resource_table[29];
uint8_t tile_bonus_cache_valid = 0;
uint16_t turn = 0;
uint8_t view_nation = 0;
int16_t viewport_bottom = 0;
int16_t viewport_left = 0;
int16_t viewport_right = 0;
int16_t viewport_target_x = 0;
int16_t viewport_target_y = 0;
int16_t viewport_top = 0;
uint16_t year = 1492;

/* Module-local seg001 DS globals */
uint16_t seg001_turn_independence_pending = 0;
uint8_t seg001_status_a_base_text[32];
uint8_t seg001_status_suffix_a[16];
uint8_t seg001_status_suffix_2606[16];
uint8_t seg001_status_suffix_exit[16];
uint8_t seg001_status_suffix_036c[16];
uint8_t seg001_status_b_base_text[32];
uint8_t seg001_status_b_suffix[16];
uint8_t seg001_status_b_suffix_2606[16];
uint8_t seg001_status_b_suffix_036c[16];
uint8_t seg001_dialog_key_scored[7] = "SCORED";
uint8_t seg001_dialog_key_timechange[11] = "TIMECHANGE";
int16_t seg001_turn_father_count = 0;

uint16_t seg001_screen_a_base_offset = 0;
uint16_t seg001_screen_a_segment = 0;
uint16_t seg001_screen_b_base_offset = 0;
uint16_t seg001_screen_b_segment = 0;
uint16_t seg001_screen_c_base_offset = 0;
uint16_t seg001_screen_c_segment = 0;
uint16_t seg001_screen_d_base_offset = 0;
uint16_t seg001_screen_d_segment = 0;
uint8_t *seg001_map_layer_a = 0;
uint8_t *seg001_map_layer_b = 0;
uint8_t *seg001_map_layer_c = 0;
uint8_t *seg001_map_layer_d = 0;

uint16_t seg001_turn_viewport_cache_x = 0;
uint16_t seg001_turn_viewport_cache_y = 0;
uint8_t seg001_missing_unit_section[16];
uint8_t seg001_unit_capacity_dialog_key[16];
int16_t seg001_sea_unit_processing_guard = 0;

uint16_t seg001_colony_dissolved_flag = 0;
uint16_t seg001_format_locale_mode = 0;
uint16_t seg001_turn_attack_pending = 0;
uint8_t seg001_turn_exit_flag = 0;
uint8_t seg001_turn_mode_flag = 0;
uint8_t seg001_turn_endgame_flag = 0;
uint8_t seg001_missing_unit_file[16];

int16_t seg001_combat_native_context = 0;
int16_t seg001_combat_target_colony = -1;
uint16_t seg001_status_mode_flag = 0;
uint16_t seg001_display_surface[4];
uint16_t seg001_unit_type_default_format = 0;
struct CombatTerrainCost seg001_combat_terrain_cost[29];
uint8_t seg001_unit_type_raw[28][14];

uint8_t seg001_turn_ai_render_flags = 0;
/* game_options_low / game_options_high live in g_dos_ds[0x5382..0x5383] */
int16_t seg001_turn_active_nation_word = 0;
int16_t seg001_turn_view_nation_word = 0;
uint16_t seg001_turn_show_all_nations_word = 0;
int16_t seg001_turn_forced_view_nation = -1;
uint16_t seg001_turn_game_active_word = 1;
uint16_t seg001_turn_display_word = 0;

uint8_t seg001_colony_flag_high_table[12 * 78];
uint16_t seg001_table_2d_words[16 * 39];
uint8_t seg001_cargo_price_accum[4][16];
static uint8_t seg001_nation_price_state_buf[64];
uint8_t *seg001_nation_price_state = seg001_nation_price_state_buf;
uint8_t seg001_status_suffix_extra[32];
struct PlayerFlagView *seg001_current_player_flag_view = 0;
uint8_t seg001_colony_flag_low_table[4 * 316];
int16_t seg001_nearest_unit_distance = 0;
uint8_t seg001_nation_unit_counts[4];
struct FirepowerSideFlags seg001_firepower_side_flags[2];
int16_t seg001_combat_deferred_terrain_cost = 0;
int16_t seg001_firepower_base_by_side[2];
uint16_t seg001_unit_type_format_ids[32];
int16_t seg001_trade_selected_value = 0;
uint8_t seg001_numeric_prefix_char_class[256];
uint8_t seg001_selected_colony_is_owned = 0;

int16_t seg001_reg_ax = 0;
int16_t seg001_reg_dx = 0;
int16_t seg001_reg_bx = 0;
int16_t seg001_reg_cx = 0;

static uint16_t rd_u16_s(const uint8_t *buf, uint32_t off) {
  return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off + 1U] << 8));
}

static int16_t rd_i16_s(const uint8_t *buf, uint32_t off) {
  return (int16_t)rd_u16_s(buf, off);
}

void seg001_bind_snapshot(DosSnapshot *snap) {
  const uint8_t *ds = snap->ds;
  uint16_t i, j;

  seg001_map_layer_a = snap->plane_a;
  seg001_map_layer_b = snap->plane_b;
  seg001_map_layer_c = snap->plane_c;
  seg001_map_layer_d = snap->plane_d;

  /* Hydrate UnitTypeProps (DS:0x5234, stride 14) and raw mirror */
  for (i = 0; i < 24; ++i) {
    uint32_t base = 0x5234UL + (uint32_t)i * 14UL;
    for (j = 0; j < 14; ++j) {
      seg001_unit_type_raw[i][j] = ds[base + j];
    }
    UnitTypeProps[i].move_budget              = ds[base + 0x05U];
    UnitTypeProps[i].combat_attack_base       = ds[base + 0x06U];
    UnitTypeProps[i].combat_defense_base      = ds[base + 0x07U];
    UnitTypeProps[i].cargo_capacity           = ds[base + 0x03U];
    UnitTypeProps[i].construction_hammer_base = ds[base + 0x0AU];
    UnitTypeProps[i].construction_tool_base   = ds[base + 0x0BU];
  }

  /* Hydrate BuildingRecord (DS:0x8F82, stride 12) */
  for (i = 0; i < 42; ++i) {
    uint32_t base = 0x8F82UL + (uint32_t)i * 12UL;
    BuildingRecord[i].name_resource_index  = rd_u16_s(ds, base + 0x00U);
    BuildingRecord[i].unclassified_code_02 = (int8_t)ds[base + 0x02U];
    BuildingRecord[i].prerequisite_flag    = (int8_t)ds[base + 0x03U];
    BuildingRecord[i].next_flag            = (int8_t)ds[base + 0x04U];
    BuildingRecord[i].cargo_map_index      = (int8_t)ds[base + 0x05U];
    BuildingRecord[i].tool_cost_base       = (int8_t)ds[base + 0x06U];
    BuildingRecord[i].minimum_population   = (int8_t)ds[base + 0x07U];
    BuildingRecord[i].hammer_cost          = rd_u16_s(ds, base + 0x08U);
  }

  /* Hydrate CombatTerrainCost (DS:0x2F77, 29 entries, stride 16) */
  for (i = 0; i < 29; ++i) {
    uint32_t base = 0x2F77UL + (uint32_t)i * 16UL;
    seg001_combat_terrain_cost[i].cost = ds[base + 0x00U];
  }

  /* Hydrate the packed nation records used by the DS bitmap helper. */
  for (i = 0; i < 4 * 316; ++i) g_dos_ds[0x8808U + i] = ds[0x8808U + i];

  /* Hydrate scalars & tables */
  resource_seed = rd_i16_s(ds, 0x0190U);
  year          = rd_u16_s(ds, 0x5376U);
  turn          = rd_u16_s(ds, 0x5378U);
  autumn        = rd_u16_s(ds, 0x537AU);
  view_nation   = ds[0x5396U];
  active_unit   = rd_i16_s(ds, 0x5398U);
  seg001_turn_active_nation_word = (int16_t)active_nation;
  seg001_turn_view_nation_word   = (int16_t)view_nation;
  for (i = 0; i < 4 * 316; ++i) seg001_colony_flag_low_table[i] = ds[0x883CU + i];
  for (i = 0; i < 12 * 78; ++i) seg001_colony_flag_high_table[i] = ds[0x59D8U + i];
  for (i = 0; i < 29; ++i)      terrain_resource_table[i] = rd_i16_s(ds, 0x035AU + (uint32_t)i * 2UL);
}

/* Minimal headless stubs for UI/CRT/overlay calls not exercised in pure logic tests */
int16_t seg001_calc_tile_distance(int16_t dx, int16_t dy) {
  int16_t ax = (dx < 0) ? (int16_t)-dx : dx;
  int16_t ay = (dy < 0) ? (int16_t)-dy : dy;
  return (ax > ay) ? ax : ay;
}

uint8_t *crt_strcpy(uint8_t *dst, uint8_t *src) {
  uint8_t *out = dst;
  while ((*dst++ = *src++) != 0) {}
  return out;
}

uint8_t *crt_strcat(uint8_t *dst, uint8_t *src) {
  uint8_t *out = dst;
  while (*dst != 0) ++dst;
  while ((*dst++ = *src++) != 0) {}
  return out;
}

void swap_word_ptrs(int16_t *a, int16_t *b) {
  int16_t t = *a;
  *a = *b;
  *b = t;
}

int16_t random_in_range(int16_t lo, int16_t hi) { (void)hi; return lo; }
void append_unit_type_format(uint8_t *buf, uint16_t id) { (void)buf; (void)id; }
int16_t check_viewport_scroll(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
int16_t dispatch_flag_action(uint8_t a) { (void)a; return 0; }
void drain_AE7_queue(void) {}
int16_t draw_fill_offscreen(uint8_t color) { (void)color; return 0; }
int16_t find_colony_at_coords_validated(uint8_t x, uint8_t y) { (void)x; (void)y; return -1; }
int16_t get_cursor_position(int16_t *ox, int16_t *oy) { if (ox) *ox = 0; if (oy) *oy = 0; return 0; }
int16_t get_nation_bit_flag(uint8_t nation, uint8_t bit_idx) {
  if ((int8_t)bit_idx < 0) return 1;
  if (nation >= 4U) return 0;
  return g_dos_ds[0x880F + 316U * nation + (bit_idx >> 3)] &
         (1U << (bit_idx & 7U));
}
uint32_t get_timer_count_indirect(void) { return 0; }
int16_t init_display_and_redraw(void) { return 0; }
void notify_flag_mirror(uint16_t c, int16_t a, int16_t b, int16_t m) { (void)c; (void)a; (void)b; (void)m; }
void notify_tile_event(int16_t id) { (void)id; }
void notify_tile_visitor(uint16_t c, int16_t n, int16_t x, int16_t y) { (void)c; (void)n; (void)x; (void)y; }
void ovl_21_thunk_09BA(int16_t x, int16_t y, int16_t w, int16_t h, int16_t p) { (void)x; (void)y; (void)w; (void)h; (void)p; }
int16_t ovl_23_thunk_0998(uint8_t *f, uint16_t v, uint8_t *s) { (void)f; (void)v; (void)s; return 0; }
uint8_t *ovl_dispatch_50(uint8_t *p) { return p; }
void report_tile_coordinate(int16_t f, int32_t c) { (void)f; (void)c; }
void report_tile_owner_value(int16_t f, int16_t v) { (void)f; (void)v; }
void reveal_tile_inner_189B8(uint8_t a, uint8_t b) { (void)a; (void)b; }
void seg001_append_formatted_text_id(uint8_t *buf, uint16_t id) { (void)buf; (void)id; }
void seg001_check_game_time(void) {}
void seg001_display_wrapped_text(uint8_t *text) { (void)text; }
void seg001_fill_display_surface(uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3, uint8_t c) { (void)s0; (void)s1; (void)s2; (void)s3; (void)c; }
int16_t seg001_lookup_native_context(int16_t x, int16_t y) {
  int16_t i;
  for (i = 0; i < (int16_t)tribe_count && i < DOS_MAX_TRIBES; ++i) {
    if (Tribe[i].x == (uint8_t)x && Tribe[i].y == (uint8_t)y) return i;
  }
  return -1;
}
void seg001_present_display_rect(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
void seg001_tile_visitor_event_position(uint16_t a, uint16_t b, uint16_t c, int32_t d, int32_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
int16_t turn_overlay_dialog(uint8_t *d) { (void)d; return 0; }
void turn_overlay_expeditionary_force(int16_t c) { (void)c; }
void turn_overlay_handle_independence_battle(int16_t n) { (void)n; }
void turn_overlay_init_display(int16_t a, int16_t b) { (void)a; (void)b; }
void turn_overlay_nation_turn_handler(int16_t n) { (void)n; }
void turn_overlay_process_end_of_turn_events(void) {}
void turn_overlay_process_independence_war(void) {}
void turn_overlay_process_nation_colonies(void) {}
void turn_overlay_refresh_map_display(void) {}
void turn_overlay_run_ai_turn(void) {}
void turn_overlay_select_display_page_A(void) {}
void turn_overlay_select_display_page_B(void) {}
void turn_overlay_set_nation_palette(int16_t m, int16_t c) { (void)m; (void)c; }
void turn_overlay_show_turn_message_10(int16_t m) { (void)m; }
void turn_overlay_show_turn_message_5(int16_t m) { (void)m; }
void turn_overlay_spawn_random_event(int16_t n, int16_t m) { (void)n; (void)m; }
void turn_overlay_status_text(uint16_t o, int16_t m) { (void)o; (void)m; }
void turn_overlay_update_map_view(void) {}
void turn_overlay_update_viewport(void) {}
void turn_prepare_independence(int16_t m) { (void)m; }
