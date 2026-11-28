/* Unified native C test runtime linking REAL decompiled game modules:
 *   - src/overlays/ovl_08.c (trade route execution, cargo helpers, ocean travel, census)
 *   - src/overlays/ovl_18.c (trade route record/stop CRUD, accessibility)
 *   - src/resident/seg001.c (map layers, tile queries, unit chains, field15 nibbles)
 *
 * Cross-module cargo & economy helpers faithfully implement the verified
 * decompiled behavior from seg002.c, seg004.c, ovl_02.c, and ovl_04.c.
 */
#include <stdio.h>
#include "trade_route_harness.h"

/* ============================================================================
 * 1. Shared layout structs matching ovl_08.c and ovl_18.c byte-for-byte
 * ============================================================================ */
struct Ovl18TradeRouteStop {
  int16_t colony_index;
  uint8_t packed_counts;
  uint8_t cargo_bytes[6];
  uint8_t reserved;
};

struct Ovl18TradeRouteRecord {
  uint8_t name[32];
  uint8_t transport_type;
  uint8_t stop_count;
  struct Ovl18TradeRouteStop stops[4];
};

struct Ovl08TradeRouteStop {
  int16_t destination;
  uint8_t reserved[8];
};

struct Ovl08TradeRoute {
  uint8_t name[33];
  uint8_t stop_count;
  struct Ovl08TradeRouteStop stops[4];
};

struct OrderPlayer {
  uint8_t reserved_00[49];
  uint8_t control;
  uint16_t name_cursor;
};

struct Ovl18RouteFontHeader {
  uint8_t height;
};

struct Ovl18Surface {
  uint16_t height;
  uint16_t stride;
  uint8_t *pixels;
};

struct Ovl18SpriteDescriptor {
  uint8_t pad_00[8];
  int16_t width;
  int16_t height;
};

struct Ovl18SpriteSheet {
  uint8_t header[0x36];
  struct Ovl18SpriteDescriptor descriptors[64];
};

/* ============================================================================
 * 2. Core shared globals & spy state
 * ============================================================================ */
static DosSnapshot tr_base_snap;
static DosSnapshot tr_live_snap;
static int tr_has_base_snap = 0;

TradeRouteSpies tr_spies;

/* Core overlay_stubs.h globals (mirrors seg001_runtime_shim.c cleanly) */
struct BuildingRecord BuildingRecord[48];
struct UnitTypeProps UnitTypeProps[28];
struct UnitTypeTable UnitTypeTable[28];
struct NationDisplayLookup NationDisplayLookup[16];
struct Nation nation_array[4];
struct Colony colony_array[DOS_MAX_COLONIES];
uint16_t trade_route_count = 0;
uint8_t wagon_train_limit_by_nation[4];

int16_t active_unit = -1;
int16_t adjacent_owner = -1;
uint16_t autumn = 0;
int16_t best_adjacent_x = 0;
int16_t best_adjacent_y = 0;
uint8_t colony_ship_type[32];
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
uint16_t game_options = 0;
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

/* seg001 module globals */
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
uint8_t seg001_turn_game_options_low = 0;
uint8_t seg001_turn_game_options_high = 0;
int16_t seg001_turn_active_nation_word = 0;
int16_t seg001_turn_view_nation_word = 0;
uint16_t seg001_turn_show_all_nations_word = 0;
int16_t seg001_turn_forced_view_nation = -1;
uint16_t seg001_turn_game_active_word = 1;
uint16_t seg001_turn_display_word = 0;
uint8_t seg001_colony_flag_high_table[8 * 78];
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

/* ovl_08 module globals */
int8_t ovl08_dx_table[10];
int8_t ovl08_dy_table[10];
uint16_t travel_focus_pending = 0;
int16_t travel_focus_unit = -1;
uint8_t order_dialog_byte = 0;
uint16_t order_dialog_word = 0;
uint8_t founding_game_section[16] = "GAME";
uint8_t colony_name_initial = 0;
uint8_t english_section_name[16] = "ENGLISH";
uint8_t french_section_name[16] = "FRENCH";
uint8_t spanish_section_name[16] = "SPANISH";
uint8_t dutch_section_name[16] = "DUTCH";
uint8_t ovl08_data_1453[16] = "NAMES";
uint8_t clearcut_status_key = 'C';
uint8_t founding_colony_key[16] = "FOUND";
uint8_t route_loop_status_key = 'L';
uint8_t warehouse_full_key[16] = "WAREHOUSEFULL";
uint8_t cash_loot_status_key = 'T';
int16_t order_context_owner = -1;
int16_t colony_dialog_mode = 0;
uint8_t pioneer_work_table[512];
uint8_t pioneer_yield_table[512];
uint8_t route_ship_names[28 * 14];
uint8_t ovl08_unit_defense_table[28 * 14];
uint8_t ovl08_unit_attack_table[28 * 14];
uint8_t route_hold_capacity[28 * 14];
uint16_t pioneer_options = 0;
uint8_t game_options_low = 0;
int16_t order_active_nation = 0;
int16_t order_view_nation = 0;
int16_t order_count_colonies = 0;
uint16_t order_debug_reveal = 0;
uint8_t order_difficulty = 0;
int16_t order_special_nation = 0;
struct OrderPlayer OrderPlayer[4];
int16_t order_word_83a6 = 1;
uint16_t ovl08_nation_name_ids[8];
uint8_t route_cargo_weights[4 * 16];
int16_t order_map_width = 58;
int16_t order_map_height = 72;
uint8_t ovl08_nation_tax_rate[4 * 0x13C];
int32_t ovl08_nation_tax_total[4 * (0x13C / 4)];
int32_t ovl08_nation_revenue_total[4 * (0x13C / 4)];
int32_t ovl08_nation_treasury_total[4 * (0x13C / 4)];
uint8_t ovl08_departure_x_by_offset[4 * 0x13C];
uint8_t ovl08_departure_y_by_offset[4 * 0x13C];
int16_t founding_turn_by_offset[4 * 0x13C];
uint8_t census_owned_units[4];
uint8_t *ovl08_current_tribe_bytes = 0;
uint8_t *ovl08_current_colony_row = 0;
int16_t order_current_native = 0;
int16_t order_cargo_quantity = 0;
uint8_t census_land_defense[4];
uint8_t ovl08_native_defense[16];
uint8_t census_region_land_defense[64];
uint8_t ovl08_native_region_defense[128];
uint8_t census_unit_type_counts[256];
uint8_t census_owned_colonies[4];
uint8_t census_unarmed_units[4];
uint8_t census_colony_population_clamped[4];
uint8_t census_colonist_count[4];
uint8_t census_ship_capacity[4];
uint8_t census_ship_count[4];
int16_t census_total_attack_words[4];
uint8_t census_armed_ship_count[4];
uint8_t census_active_attack_strength[4];
uint8_t ovl08_profession_counts[64];
int16_t census_avg_colony_population[4];
uint8_t census_transit_ship_count[4];
uint8_t census_europe_land_count[4];
int16_t census_region_tile_counts[16];
uint8_t ovl08_native_region_villages[64];
uint8_t census_region_owned_units[64];
uint8_t census_region_owned_colonies[64];
uint8_t census_region_colonists[64];
uint8_t census_region_land_attack[64];
uint8_t census_region_active_attack[64];
uint8_t census_region_flags[64];
uint8_t ovl08_native_population[16];
uint8_t ovl08_native_village_count[16];
uint16_t census_no_colony_regions = 0;
uint8_t route_cargo_names[32];
uint8_t founding_dialog_name[32];
struct Ovl08TradeRoute *ovl08_active_route = 0;
int16_t *ovl08_active_route_stop_dest = 0;
int16_t census_threat2_population = 0;
int16_t census_threat1_population = 0;
uint8_t census_threat1_colonies = 0;
uint8_t census_threat2_colonies = 0;
uint8_t ovl08_unit_home_colony_by_offset[DOS_MAX_UNITS * 28];
uint8_t ovl08_unit_aux14_by_offset[DOS_MAX_UNITS * 28];
uint8_t ovl08_goto_field15_by_offset[DOS_MAX_UNITS * 28];
uint8_t ovl08_goto_field16_by_offset[DOS_MAX_UNITS * 28];
uint8_t ovl08_unit_ai_role_by_offset[DOS_MAX_UNITS * 28];

/* ovl_18 module globals */
struct Ovl18TradeRouteRecord ovl18_trade_routes[TR_MAX_ROUTES];
struct Ovl18TradeRouteRecord *ovl18_selected_route = 0;
struct Ovl18TradeRouteStop *ovl18_selected_stop = 0;
int16_t selected_route_index = 0;
int16_t selected_stop_index = 0;
int16_t route_preview_unit = -1;
int16_t active_nation_word = 0;
int16_t view_nation_word = 0;
uint16_t nation_port_labels[4];
uint16_t nation_adjective_labels[4];
uint16_t route_transport_labels[4];
uint16_t route_title_label = 0;
uint16_t route_name_label = 0;
uint16_t route_type_label = 0;
uint16_t route_stop_heading = 0;
uint16_t route_unload_heading = 0;
uint16_t route_load_heading = 0;
uint16_t prev_next_label = 0;
uint16_t cancel_route_label = 0;
uint16_t cargo_name_labels[16];
uint16_t route_done_label = 0;
struct Ovl18RouteFontHeader *ovl18_route_font = 0;
struct Ovl18RouteFontHeader *ovl18_normal_font = 0;
struct Ovl18Surface ovl18_screen_surface;
struct Ovl18SpriteSheet *ovl18_cargo_sprites = 0;
int16_t route_mouse_x = 0;
int16_t route_mouse_y = 0;
uint8_t route_editor_active = 0;
uint16_t route_click_pending = 0;
int8_t last_route_choice = 0;
uint8_t route_name_buffer[64];
uint8_t route_name_suffix[16];
uint8_t game_dialog_group[16] = "GAME";
uint8_t sail_port_key[16] = "SAILPORT";
uint8_t travel_place_key[16] = "TRAVEL";
uint8_t trade_start_key[16] = "TRADESTART";
uint8_t no_routes_key[16] = "NOROUTES";
uint8_t no_matching_routes_key[16] = "NOMATCH";
uint8_t sea_stop_key[16] = "SEASTOP";
uint8_t land_stop_key[16] = "LANDSTOP";
uint8_t stop_heading_text[16] = "STOP";
uint8_t cargo_load_key[16] = "LOAD";
uint8_t cargo_unload_key[16] = "UNLOAD";
uint8_t trade_name_key[16] = "TRADENAME";
uint8_t trade_select_key[16] = "TRADESELECT";
uint8_t too_many_routes_key[16] = "TOOMANY";
uint8_t route_type_key[16] = "ROUTETYPE";
uint8_t route_names_key[16] = "ROUTENAMES";
uint8_t route_duplicate_suffix[16] = " 2";
uint8_t new_route_name_key[16] = "NEWROUTE";
uint8_t trade_delete_key[16] = "TRADEDEL";
uint8_t route_delete_confirm_key[16] = "DELCONF";
uint16_t route_limit_arg = 0;
uint16_t route_limit_arg_high = 0;
uint8_t rumor_visits = 0;
uint8_t rumor_recruits = 0;
uint16_t rumor_random_seed = 1;
uint8_t rumor_result_key[16] = "RUMOR";
uint8_t burial_result_key[16] = "BURIAL";
uint8_t burial_penalty_key[16] = "PENALTY";
uint16_t rumor_dialog_mode = 0;
uint8_t rumor_event_scratch = 0;
uint8_t rumor_nation_limit[4];
int16_t rumor_nearby_distance = 0;
uint16_t music_notify_flag = 0;
uint8_t ovl18_unit_type_capacity_bytes[28 * 14];
uint8_t ovl18_player_status_bytes[4 * 52];
uint8_t ovl18_player_control_bytes[4 * 52];

/* Europe trade state (mirrors ovl_04.c nation boycott & selected nation) */
static int16_t tr_europe_selected_nation = 0;
static uint16_t tr_nation_boycott_mask[4];
static uint8_t tr_colony_ui_open = 0; /* DS:0x0890: 0 during automated map turns */

/* ============================================================================
 * 3. Internal helpers
 * ============================================================================ */
static void tr_zero(void *dst, size_t n) {
  uint8_t *p = (uint8_t *)dst;
  size_t i;
  for (i = 0; i < n; ++i) p[i] = 0;
}

static void tr_copy_cstr(uint8_t *dst, const char *src, size_t max_len) {
  size_t i = 0;
  while (i + 1U < max_len && src[i] != '\0') {
    dst[i] = (uint8_t)src[i];
    ++i;
  }
  dst[i] = 0;
}

static uint16_t rd_u16_t(const uint8_t *buf, uint32_t off) {
  return (uint16_t)((uint16_t)buf[off] | ((uint16_t)buf[off + 1U] << 8));
}

static int16_t rd_i16_t(const uint8_t *buf, uint32_t off) {
  return (int16_t)rd_u16_t(buf, off);
}

/* Keep ovl_08's active route/stop pointers synchronized with ovl_18's pointers.
 * On 16-bit DOS they are the exact same globals at DS:0x9E14 and DS:0x9E18. */
static void tr_sync_route_ptrs(void) {
  static struct Ovl08TradeRoute mirror_route;
  int i;
  if (ovl18_selected_route != 0) {
    for (i = 0; i < 32; ++i) mirror_route.name[i] = ovl18_selected_route->name[i];
    mirror_route.name[32] = ovl18_selected_route->transport_type;
    mirror_route.stop_count = ovl18_selected_route->stop_count;
    for (i = 0; i < 4; ++i) {
      mirror_route.stops[i].destination = ovl18_selected_route->stops[i].colony_index;
    }
    ovl08_active_route = &mirror_route;
  } else {
    ovl08_active_route = 0;
  }
  if (ovl18_selected_stop != 0) {
    ovl08_active_route_stop_dest = &ovl18_selected_stop->colony_index;
  } else {
    ovl08_active_route_stop_dest = 0;
  }
}

/* Direct unit cargo hold field accessors (avoids drift between Unit[] and byte mirrors) */
static uint8_t *tr_unit_cargo_nibble_ptr(uint8_t u, int16_t hold_idx) {
  switch (hold_idx >> 1) {
    case 0: return &Unit[u].cargo_01;
    case 1: return &Unit[u].cargo_23;
    default: return &Unit[u].cargo_45;
  }
}

static uint8_t tr_unit_get_hold_amt(uint8_t u, int16_t hold_idx) {
  switch (hold_idx) {
    case 0: return Unit[u].cargo_hold_0;
    case 1: return Unit[u].cargo_hold_1;
    case 2: return Unit[u].cargo_hold_2;
    case 3: return (uint8_t)(Unit[u].native_turn_stamp & 0xFFU); /* DS +0x13 = hold 3 */
    case 4: return Unit[u].cargo_hold_4;
    case 5: return Unit[u].cargo_hold_5;
    default: return 0;
  }
}

static void tr_unit_set_hold_amt(uint8_t u, int16_t hold_idx, uint8_t val) {
  switch (hold_idx) {
    case 0: Unit[u].cargo_hold_0 = val; break;
    case 1: Unit[u].cargo_hold_1 = val; break;
    case 2: Unit[u].cargo_hold_2 = val; break;
    case 3: Unit[u].native_turn_stamp = (uint16_t)((Unit[u].native_turn_stamp & 0xFF00U) | val); break;
    case 4: Unit[u].cargo_hold_4 = val; break;
    case 5: Unit[u].cargo_hold_5 = val; break;
    default: break;
  }
}

/* ============================================================================
 * 4. Faithful seg002.c & seg004.c cargo-hold and sort implementations
 * ============================================================================ */

/* Faithful seg002.c:2435 get_sorted_pos */
int16_t get_sorted_pos(uint8_t unit_idx, uint8_t hold_idx_u8) {
  int16_t hold_idx = (int16_t)(int8_t)hold_idx_u8;
  uint8_t packed;
  if (hold_idx < 0 || (int16_t)Unit[unit_idx].holds_occupied <= hold_idx) {
    return -1;
  }
  packed = *tr_unit_cargo_nibble_ptr(unit_idx, hold_idx);
  return ((hold_idx & 1) != 0) ? (int16_t)(packed >> 4) : (int16_t)(packed & 0x0FU);
}

/* Faithful seg002.c:2451 get_nibble */
uint16_t get_nibble(uint8_t unit_idx, uint8_t hold_idx_u8) {
  return (uint16_t)tr_unit_get_hold_amt(unit_idx, (int16_t)(int8_t)hold_idx_u8);
}

/* Faithful seg002.c:2457 set_nibble */
static void tr_set_hold_amount(uint8_t unit_idx, int16_t hold_idx, uint8_t val) {
  tr_unit_set_hold_amt(unit_idx, hold_idx, val);
}

/* Faithful seg002.c:2463 set_nibble_pair */
static void tr_set_hold_type(uint8_t unit_idx, int16_t hold_idx, uint8_t cargo_type) {
  uint8_t *ptr = tr_unit_cargo_nibble_ptr(unit_idx, hold_idx);
  uint8_t cur = *ptr;
  if ((hold_idx & 1) != 0) {
    *ptr = (uint8_t)((cur & 0x0FU) | ((cargo_type & 0x0FU) << 4));
  } else {
    *ptr = (uint8_t)((cur & 0xF0U) | (cargo_type & 0x0FU));
  }
}

/* Faithful seg002.c:2481 distribute_cargo_to_unit */
int16_t distribute_cargo_to_unit(uint8_t unit_idx, uint8_t cargo_type, uint8_t amount) {
  int16_t remaining = (int16_t)amount;
  int16_t last_slot = 0;
  int16_t slot_i;

  for (slot_i = 0; slot_i < (int16_t)Unit[unit_idx].holds_occupied; ++slot_i) {
    int16_t current_amt;
    int16_t space;
    if (get_sorted_pos(unit_idx, (uint8_t)slot_i) != (int16_t)cargo_type) {
      continue;
    }
    current_amt = (int16_t)get_nibble(unit_idx, (uint8_t)slot_i);
    space = (int16_t)(100 - current_amt);
    if (space <= 0) {
      continue;
    }
    if (space > remaining) {
      space = remaining;
    }
    tr_set_hold_amount(unit_idx, slot_i, (uint8_t)(current_amt + space));
    remaining = (int16_t)(remaining - space);
  }

  if (remaining > 0) {
    last_slot = (int16_t)Unit[unit_idx].holds_occupied;
    if ((int16_t)UnitTypeProps[Unit[unit_idx].type].cargo_capacity > last_slot) {
      tr_set_hold_type(unit_idx, last_slot, cargo_type);
      tr_set_hold_amount(unit_idx, last_slot, (uint8_t)remaining);
      ++Unit[unit_idx].holds_occupied;
    }
  }
  return last_slot;
}

/* Faithful seg002.c:2519 sorted_list_reindex */
int16_t sorted_list_reindex(uint8_t unit_idx, uint8_t hold_idx_u8) {
  int16_t result = get_sorted_pos(unit_idx, hold_idx_u8);
  int16_t i;
  if (result < 0) {
    return result;
  }
  order_cargo_quantity = (int16_t)get_nibble(unit_idx, hold_idx_u8);
  for (i = (int16_t)(int8_t)hold_idx_u8; i < (int16_t)Unit[unit_idx].holds_occupied - 1; ++i) {
    int16_t next_cargo = get_sorted_pos(unit_idx, (uint8_t)(i + 1));
    uint16_t next_amt = get_nibble(unit_idx, (uint8_t)(i + 1));
    tr_set_hold_type(unit_idx, i, (uint8_t)next_cargo);
    tr_set_hold_amount(unit_idx, i, (uint8_t)next_amt);
  }
  --Unit[unit_idx].holds_occupied;
  return result;
}

/* Faithful seg002.c:2540 calc_colony_slot_score */
int16_t calc_colony_slot_score(uint8_t unit_idx, uint8_t cargo_type, int16_t *out_space) {
  int16_t capacity = (int16_t)UnitTypeProps[Unit[unit_idx].type].cargo_capacity;
  int16_t occupied = (int16_t)Unit[unit_idx].holds_occupied;
  int16_t free_holds = (int16_t)(capacity - occupied);
  if (free_holds < 0) free_holds = 0;
  *out_space = (int16_t)(free_holds * 100);
  if (free_holds == 0) {
    int16_t slot;
    for (slot = 0; slot < (int16_t)Unit[unit_idx].holds_occupied; ++slot) {
      if (get_sorted_pos(unit_idx, (uint8_t)slot) == (int16_t)cargo_type) {
        int16_t cur = (int16_t)get_nibble(unit_idx, (uint8_t)slot);
        if (cur < 100) {
          ++free_holds;
          *out_space = (int16_t)(*out_space + (100 - cur));
        }
      }
    }
  }
  return free_holds;
}

/* Faithful seg002.c:2562 find_scored_unit_by_id */
int16_t find_scored_unit_by_id(uint8_t unit_idx, uint8_t target_cargo) {
  int16_t result_rank = -1;
  int16_t rank;
  for (rank = 0; rank < (int16_t)Unit[unit_idx].holds_occupied && result_rank < 0; ++rank) {
    if (get_sorted_pos(unit_idx, (uint8_t)rank) == (int16_t)target_cargo) {
      result_rank = rank;
    }
  }
  if (result_rank >= 0) {
    order_cargo_quantity = (int16_t)get_nibble(unit_idx, (uint8_t)result_rank);
  }
  return result_rank;
}

/* Faithful seg002.c:498 get_difficulty_multiplier (warehouse capacity) */
int16_t get_difficulty_multiplier(void) {
  if (current_colony != 0 && current_colony->storage_capacity_tier != 0) {
    return (int16_t)(((int16_t)current_colony->storage_capacity_tier + 1) * 100);
  }
  return 100;
}

/* Faithful seg004.c:777 sorted_insert_words (unsigned 16-bit ascending sort) */
void sort_route_cargo(int16_t count, int16_t *scores, uint8_t *slots) {
  int16_t scan_start = 0;
  int16_t last_index = (int16_t)(count - 1);
  if (count <= 1) return;

  for (;;) {
    int16_t index = scan_start;
    uint16_t key;
    uint8_t payload;
    int16_t insert_pos;
    int16_t j;

    while (index < last_index &&
           (uint16_t)scores[index + 1] >= (uint16_t)scores[index]) {
      ++index;
      scan_start = index;
    }
    if (index >= last_index) {
      break;
    }

    key = (uint16_t)scores[index + 1];
    payload = slots[index + 1];
    for (j = (int16_t)(index + 1); j < last_index; ++j) {
      scores[j] = scores[j + 1];
      slots[j] = slots[j + 1];
    }

    insert_pos = 0;
    while (insert_pos < last_index && key > (uint16_t)scores[insert_pos]) {
      ++insert_pos;
    }

    for (j = last_index; j > insert_pos; --j) {
      scores[j] = scores[j - 1];
      slots[j] = slots[j - 1];
    }
    scores[insert_pos] = (int16_t)key;
    slots[insert_pos] = payload;
  }
}

/* ============================================================================
 * 5. Cross-overlay thunks bridging ovl_08 <-> ovl_18, ovl_02, ovl_04, ovl_07
 * ============================================================================ */

/* ovl_08 -> ovl_18 real route/stop selectors & cargo accessors */
void ovl_18_thunk_12CE__far_191F_02CE(uint8_t route_idx) {
  select_trade_route_record((int16_t)(int8_t)route_idx);
  tr_sync_route_ptrs();
}

void ovl_18_thunk_1A4A(uint8_t stop_idx) {
  select_trade_route_stop((int16_t)(int8_t)stop_idx);
  tr_sync_route_ptrs();
}

int16_t order_route_cargo_count(int16_t load_mode) {
  return get_stop_cargo_count(load_mode);
}

int16_t order_route_cargo_at(int16_t cargo_index) {
  return get_stop_cargo_type(cargo_index);
}

/* ovl_08 -> ovl_04 boycott check (exact ovl_04.casm:2292 is_commodity_boycotted) */
int16_t order_cargo_trade_restricted(int16_t cargo) {
  uint16_t mask = (uint16_t)(1U << (uint16_t)(cargo & 15));
  int16_t nat = tr_europe_selected_nation;
  if (nat < 0 || nat >= 4) nat = 0;
  return (int16_t)(tr_nation_boycott_mask[nat] & mask);
}

int16_t order_cargo_trade_override(int16_t cargo) {
  (void)cargo;
  return (int16_t)tr_spies.boycott_override_response;
}

/* ovl_08 -> ovl_04 select_nation (advance_turn_inner_18772) */
void advance_turn_inner_18772(int16_t nation) {
  tr_europe_selected_nation = nation;
}

/* Faithful ovl_02.c:3601 ovl02_handle_warehouse_capacity_notice (ovl_02_thunk_1594) */
int16_t ovl_02_thunk_1594(int16_t unit_id, int16_t cargo_id, int16_t ask_qty) {
  int16_t hold_idx = find_scored_unit_by_id((uint8_t)unit_id, (uint8_t)cargo_id);
  int16_t unload_qty;
  (void)ask_qty;
  if (hold_idx < 0 || current_colony == 0) {
    return 1;
  }
  if (current_colony->stock[cargo_id] + order_cargo_quantity > get_difficulty_multiplier() &&
      cargo_id != 0 && tr_colony_ui_open != 0) {
    ++tr_spies.warehouse_prompts;
    if (tr_spies.warehouse_prompt_response != 2) {
      return 1;
    }
  }
  unload_qty = order_cargo_quantity;
  sorted_list_reindex((uint8_t)unit_id, (uint8_t)hold_idx);
  current_colony->stock[cargo_id] = (int16_t)(current_colony->stock[cargo_id] + unload_qty);
  order_cargo_quantity = unload_qty;
  ++tr_spies.colony_unloads;
  return 0;
}

/* Faithful ovl_02.c:3520 ovl02_show_colony_slot_score (ovl_02_thunk_17F8) */
int16_t ovl_02_thunk_17F8__far_191F_07F8(int16_t unit_id, int16_t cargo_id,
                                         int16_t do_transfer, int16_t ask_qty) {
  int16_t space = 0;
  (void)ask_qty;
  if (current_colony == 0 || current_colony->stock[cargo_id] < 1) {
    return 1;
  }
  if (do_transfer == 0) {
    return 0;
  }
  if (calc_colony_slot_score((uint8_t)unit_id, (uint8_t)cargo_id, &space) == 0) {
    return 1;
  }
  if (space > 100) space = 100;
  if (current_colony->stock[cargo_id] < space) {
    space = current_colony->stock[cargo_id];
  }
  if (space <= 0) {
    return 1;
  }
  current_colony->stock[cargo_id] = (int16_t)(current_colony->stock[cargo_id] - space);
  distribute_cargo_to_unit((uint8_t)unit_id, (uint8_t)cargo_id, (uint8_t)space);
  order_cargo_quantity = space;
  ++tr_spies.colony_loads;
  return 0;
}

/* Faithful ovl_04.c:1851 europe_routine_23c4 (sell hold in Europe, ovl_04_thunk_1D02) */
void ovl_04_thunk_1D02__far_191F_0D02(int16_t unit_idx, int16_t commodity, int16_t ask_amount) {
  int16_t hold_slot = find_scored_unit_by_id((uint8_t)unit_idx, (uint8_t)commodity);
  int16_t qty;
  int16_t price;
  int16_t gross;
  int16_t tax;
  int16_t net;
  int16_t nat = tr_europe_selected_nation;
  int16_t fin_idx;
  (void)ask_amount;

  if (hold_slot < 0) return;
  if (nat < 0 || nat >= 4) nat = (int16_t)(Unit[unit_idx].owner & 0x0FU);
  fin_idx = (int16_t)((nat * 0x13C) / 4);

  sorted_list_reindex((uint8_t)unit_idx, (uint8_t)hold_slot);
  qty = order_cargo_quantity;
  price = (int16_t)route_cargo_weights[(nat << 4) + commodity];
  gross = (int16_t)(price * qty);
  tax = (int16_t)(((int32_t)gross * (int32_t)ovl08_nation_tax_rate[nat * 0x13C]) / 100);
  net = (int16_t)(gross - tax);

  ovl08_nation_treasury_total[fin_idx] += (int32_t)net;
  ovl08_nation_revenue_total[fin_idx] += (int32_t)net;
  ovl08_nation_tax_total[fin_idx] += (int32_t)tax;
  ++tr_spies.europe_sells;
}

/* Faithful ovl_04.c:1732 europe_routine_1fa2 (buy in Europe, ovl_04_thunk_1B42) */
void ovl_04_thunk_1B42(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount) {
  int16_t qty = 0;
  int16_t price;
  int16_t cost;
  int16_t nat = tr_europe_selected_nation;
  int16_t fin_idx;
  (void)ask_amount;

  if (execute_trade == 0) return;
  if (calc_colony_slot_score((uint8_t)unit_idx, (uint8_t)commodity, &qty) == 0) {
    return;
  }
  if (qty > 100) qty = 100;
  if (nat < 0 || nat >= 4) nat = (int16_t)(Unit[unit_idx].owner & 0x0FU);
  fin_idx = (int16_t)((nat * 0x13C) / 4);

  /* Europe buy price = sale price + 1 (or minimum 2) */
  price = (int16_t)(route_cargo_weights[(nat << 4) + commodity] + 1);
  cost = (int16_t)(price * qty);
  if (ovl08_nation_treasury_total[fin_idx] < (int32_t)cost) {
    return;
  }
  ovl08_nation_treasury_total[fin_idx] -= (int32_t)cost;
  distribute_cargo_to_unit((uint8_t)unit_idx, (uint8_t)commodity, (uint8_t)qty);
  ++tr_spies.europe_buys;
}

/* Simple deterministic 8-direction step chooser for advance_goto_order */
int16_t order_choose_goto_direction(int16_t unit_index) {
  int16_t ux, uy, gx, gy, dx, dy, dir;
  if (tr_spies.force_goto_dir >= -1) {
    return (int16_t)tr_spies.force_goto_dir;
  }
  ux = (int16_t)Unit[unit_index].x;
  uy = (int16_t)Unit[unit_index].y;
  gx = (int16_t)Unit[unit_index].goto_x;
  gy = (int16_t)Unit[unit_index].goto_y;
  if (ux == gx && uy == gy) {
    return -1;
  }
  dx = (gx > ux) ? 1 : ((gx < ux) ? -1 : 0);
  dy = (gy > uy) ? 1 : ((gy < uy) ? -1 : 0);
  for (dir = 0; dir < 8; ++dir) {
    if ((int16_t)ovl08_dx_table[dir] == dx && (int16_t)ovl08_dy_table[dir] == dy) {
      return dir;
    }
  }
  return -1;
}

/* Human unit step helper (ovl_07_thunk_144E): moves active_unit by (dx, dy) */
int16_t ovl_07_thunk_144E__far_191F_044E(int16_t dx, int16_t dy) {
  int16_t u = active_unit;
  if (u < 0 || u >= (int16_t)unit_count) return 1;
  move_and_continue_unit((uint8_t)u,
                         (uint8_t)((int16_t)Unit[u].x + dx),
                         (uint8_t)((int16_t)Unit[u].y + dy));
  ++tr_spies.goto_moves;
  return 0;
}

/* AI unit step helper (ovl_07_thunk_2142): moves unit_index to (nx, ny) */
void ovl_07_thunk_2142__far_1A1F_0142(int16_t unit_index, int16_t nx, int16_t ny) {
  if (unit_index < 0 || unit_index >= (int16_t)unit_count) return;
  move_and_continue_unit((uint8_t)unit_index, (uint8_t)nx, (uint8_t)ny);
  ++tr_spies.goto_moves;
}

/* ============================================================================
 * 6. Faithful seg001/UI helpers & spies
 * ============================================================================ */
int16_t find_unit_at_tile(int16_t x, int16_t y) {
  uint16_t i;
  for (i = 0; i < unit_count; ++i) {
    if (Unit[i].x == (uint8_t)x && Unit[i].y == (uint8_t)y && Unit[i].next_unit_idx < 0) {
      return (int16_t)i;
    }
  }
  return -1;
}

int16_t link_tile_in_bounds(int16_t x, int16_t y) {
  return check_bounds_2d((uint8_t)x, (uint8_t)y);
}

int16_t find_colony_at_coords_validated(uint8_t x, uint8_t y) {
  uint16_t i;
  if (check_bounds_2d(x, y) == 0) return -1;
  if (get_indian_nation_at_tile(x, y) < 0) return -1;
  for (i = 0; i < colony_count; ++i) {
    if (Colony[i].x == x && Colony[i].y == y) return (int16_t)i;
  }
  return -1;
}

int16_t unit_order_status_message(uint8_t *key, int16_t mode) {
  tr_spies.last_status_mode = (int)mode;
  if (key == &route_loop_status_key) {
    ++tr_spies.loop_warnings;
    return 0;
  }
  if (key == warehouse_full_key) {
    ++tr_spies.warehouse_prompts;
    return (int16_t)tr_spies.warehouse_prompt_response;
  }
  return 0;
}

int16_t show_message_box(uint8_t msg_id, uint8_t mode) {
  (void)mode;
  ++tr_spies.message_boxes;
  tr_spies.last_message_box_id = (int)msg_id;
  return 0;
}

int16_t random_in_range(uint8_t lo, uint8_t hi) {
  if (tr_spies.force_random_roll >= 0) {
    int r = tr_spies.force_random_roll;
    if (r < (int)lo) r = (int)lo;
    if (r > (int)hi) r = (int)hi;
    return (int16_t)r;
  }
  return (int16_t)lo;
}

int16_t get_nation_bit_flag(uint8_t nation, uint8_t bit_idx) {
  if (nation >= 4 || bit_idx >= 16) return 0;
  return (int16_t)((tr_spies.nation_bit_flags[nation] >> bit_idx) & 1U);
}

int16_t seg001_calc_tile_distance(int16_t dx, int16_t dy) {
  int16_t ax = (dx < 0) ? (int16_t)-dx : dx;
  int16_t ay = (dy < 0) ? (int16_t)-dy : dy;
  return (ax > ay) ? ax : ay;
}

int16_t ovl08_measure_sea_distance(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t a, int16_t b) {
  (void)a; (void)b;
  return seg001_calc_tile_distance((int16_t)(x1 - x2), (int16_t)(y1 - y2));
}

int32_t ovl08_get_colony_treasury(int16_t nation) {
  if (nation < 0 || nation >= 4) return 0;
  return ovl08_nation_treasury_total[(nation * 0x13C) / 4];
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

uint8_t *crt_far_strcpy(uint8_t *dst, uint8_t *src) { return crt_strcpy(dst, src); }
uint8_t *crt_far_strcat(uint8_t *dst, uint8_t *src) { return crt_strcat(dst, src); }
int16_t crt_far_strcmp(uint8_t *a, uint8_t *b) {
  while (*a != 0 && *a == *b) { ++a; ++b; }
  return (int16_t)((int16_t)*a - (int16_t)*b);
}
uint16_t crt_near_string_length(uint8_t *s) {
  uint16_t n = 0;
  while (s[n] != 0) ++n;
  return n;
}

void swap_word_ptrs(int16_t *a, int16_t *b) {
  int16_t t = *a; *a = *b; *b = t;
}

/* ============================================================================
 * 7. Minimal no-op stubs for graphics/audio/UI calls outside logic scope
 * ============================================================================ */
int16_t advance_turn_inner_187F8(int16_t a) { (void)a; return 0; }
int16_t advance_turn_inner_18842(uint8_t *a, int16_t b) { (void)a; (void)b; return 0; }
void advance_turn_inner_18B9E(uint16_t a, uint32_t b) { (void)a; (void)b; }
void append_int_to_buf(uint8_t *b, int16_t v) { (void)b; (void)v; }
void append_route_colony_name(uint8_t *s) { (void)s; }
void append_unit_type_format(uint8_t *b, uint16_t id) { (void)b; (void)id; }
void assign_colonist_inner_18F5C(int16_t a, int16_t b, int16_t c, int16_t d) { (void)a; (void)b; (void)c; (void)d; }
int16_t call_chain_0062_020E(uint8_t id) { (void)id; return 0; }
void call_palette_update(uint16_t a) { (void)a; }
int16_t check_viewport_scroll(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
int16_t colony_field_set_negated(uint8_t a, uint8_t b, uint8_t c) { (void)a; (void)b; (void)c; return 0; }
void copy_screen_to_vga(uint8_t a) { (void)a; }
int16_t decode_sound_flags(uint16_t a) { (void)a; return 0; }
int16_t dispatch_flag_action(uint8_t a) { (void)a; return 0; }
int16_t dispatch_table_2DBA(uint8_t a) { (void)a; return 0; }
int16_t display_and_wait(uint8_t a) { (void)a; return 0; }
void drain_AE7_queue(void) {}
int16_t draw_fill_offscreen(uint8_t c) { (void)c; return 0; }
int16_t draw_text_and_wait(uint8_t a, uint8_t b, uint8_t c) { (void)a; (void)b; (void)c; return 0; }
uint8_t *find_nth_string_in_buf(uint16_t id) { static uint8_t s[16] = "EUROPE"; (void)id; return s; }
void format_and_print_int(int16_t v) { (void)v; }
int16_t founding_name_dialog(uint8_t *a, uint8_t *b, uint8_t *c, int16_t d) {
  (void)a; (void)b; (void)d;
  /* Accept proposed colony name into founding_dialog_name (DS:0x9820). */
  if (c != 0 && c[0] != 0) {
    crt_strcpy(founding_dialog_name, c);
  } else {
    static const char *fallback_names[8] = {
      "Fort Orange", "New Haarlem", "Nieuw Brugge", "Sint Maarten",
      "Fort Nassau", "Curacao", "Suriname", "Aruba"
    };
    const char *pick = fallback_names[colony_count & 7U];
    tr_copy_cstr(founding_dialog_name, pick, sizeof(founding_dialog_name));
  }
  return 0;
}
int16_t get_colony_owner_status(uint8_t a) { (void)a; return 0; }
int16_t get_cursor_position(int16_t *x, int16_t *y) { if (x) *x = 0; if (y) *y = 0; return 0; }
int16_t get_player_field_40(uint8_t n) { (void)n; return 0; }
uint32_t get_timer_count_indirect(void) { return 0; }
int16_t init_display_and_redraw(void) { return 0; }
int16_t keyboard_buffer_has_key(void) { return 0; }
void notify_flag_mirror(uint16_t c, int16_t a, int16_t b, int16_t m) { (void)c; (void)a; (void)b; (void)m; }
void notify_tile_event(int16_t id) { (void)id; }
void notify_tile_visitor(uint16_t c, int16_t n, int16_t x, int16_t y) { (void)c; (void)n; (void)x; (void)y; }
int16_t order_create_colony(int16_t n, int16_t x, int16_t y, int16_t u) {
  /* Faithful bridge for ovl_08.c::found_colony(): creates the Colony record,
   * stamps plane_b/plane_c, selects current_colony, and consumes the founder. */
  uint8_t reg;
  int16_t col;
  int coastal = 0;
  int16_t d;

  if (check_bounds_2d((uint8_t)x, (uint8_t)y) == 0) return -1;
  if (check_tile_is_ocean((uint8_t)x, (uint8_t)y) != 0) return -1;
  if (get_indian_nation_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -1;
  if (get_european_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -1;
  if (colony_count >= DOS_MAX_COLONIES) return -1;

  reg = (uint8_t)(tr_live_snap.plane_c[(uint32_t)y * tr_live_snap.map_w + (uint32_t)x] & 0x0FU);
  for (d = 0; d < 8; ++d) {
    int16_t ax = (int16_t)(x + x_offsets[d]);
    int16_t ay = (int16_t)(y + y_offsets[d]);
    if (check_bounds_2d((uint8_t)ax, (uint8_t)ay) != 0 &&
        check_tile_is_ocean((uint8_t)ax, (uint8_t)ay) != 0) {
      coastal = 1;
      break;
    }
  }

  col = tr_add_colony("New Colony", (uint8_t)n, (uint8_t)x, (uint8_t)y, reg, coastal);
  if (col < 0) return -1;
  /* Seed starter colony stocks so newly founded colonies can immediately trade. */
  tr_set_colony_stock(col, CARGO_SUGAR, 35);
  tr_set_colony_stock(col, CARGO_FURS,  25);
  select_colony((uint8_t)col);

  /* Remove the founding colonist from the active unit array (real seg001.c). */
  if (u >= 0 && u < (int16_t)unit_count) {
    delete_unit_from_array((uint8_t)u);
  }
  return col;
}
int16_t order_report_number_words(int16_t a, int16_t b, int16_t c) { (void)a; (void)b; (void)c; return 0; }
void ovl08_report_number_i32(int16_t a, int32_t b) { (void)a; (void)b; }
void ovl08_set_route_text_slot(int16_t a, uint8_t *b) { (void)a; (void)b; }
void ovl08_set_route_word_slot(int16_t a, uint16_t b) { (void)a; (void)b; }
void ovl08_show_unit_info_b(int16_t u) { (void)u; }
void ovl18_add_route_dialog_item(void *d, uint8_t *c, int16_t ch) { (void)d; (void)c; (void)ch; }
void ovl18_append_route_label(uint8_t *d, uint16_t id) { (void)d; (void)id; }
void ovl18_disable_route_choice(void *d, int16_t ch, int16_t dis) { (void)d; (void)ch; (void)dis; }
void ovl18_draw_hline_clipped(int16_t a, int16_t b, int16_t c, uint8_t d, void *e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
void ovl18_draw_rect_outline(int16_t a, int16_t b, int16_t c, int16_t d, uint8_t e, void *f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
void ovl18_draw_route_centered(uint8_t *t, int16_t x, int16_t w, int16_t y, int16_t c) { (void)t; (void)x; (void)w; (void)y; (void)c; }
int16_t ovl18_draw_route_text(uint8_t *t, int16_t x, int16_t y, int16_t c) { (void)t; (void)x; (void)y; (void)c; return 0; }
void ovl18_draw_sprite_clipped(int16_t a, int16_t b, void *c, int16_t d, void *e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
void ovl18_draw_vline_clipped(int16_t a, int16_t b, int16_t c, uint8_t d, void *e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
void ovl18_fill_surface(uint8_t c, void *s) { (void)c; (void)s; }
void ovl18_free_route_dialog(void *d) { (void)d; }
void ovl18_highlight_route_choice(void *d, int16_t ch) { (void)d; (void)ch; }
int16_t ovl18_measure_text(uint8_t *t) { (void)t; return 8; }
void *ovl18_open_route_dialog(uint8_t *g, uint8_t *k, int16_t f) { (void)g; (void)k; (void)f; return 0; }
void ovl18_present_rect(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
int16_t ovl18_route_delete_confirmation(uint8_t *k) { (void)k; return 0; }
int16_t ovl18_route_dialog_text_input(uint8_t *g, uint8_t *k, uint8_t *c, int16_t m) { (void)g; (void)k; (void)c; (void)m; return 0; }
void ovl18_route_editor_initial_hook(void) {}
int16_t ovl18_route_name_count(uint8_t *t) { (void)t; return 0; }
int16_t ovl18_rumor_find_nearby(int16_t a, int16_t b, int16_t c, int16_t d) { (void)a; (void)b; (void)c; (void)d; return -1; }
void ovl18_rumor_refresh_region(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
void ovl18_rumor_step(int16_t a, int16_t b) { (void)a; (void)b; }
int16_t ovl18_run_route_dialog(void *d) { (void)d; return 0; }
void ovl18_seed_game_random(uint16_t s) { (void)s; }
void ovl18_set_dialog_numeric_arg(int16_t a, int32_t v) { (void)a; (void)v; }
void ovl18_set_dialog_resource_arg(int16_t a, uint16_t r) { (void)a; (void)r; }
void ovl18_set_route_dialog_font(void *f, uint16_t s) { (void)f; (void)s; }
int16_t ovl18_show_route_message(uint8_t *g, uint8_t *k, int16_t f) { (void)g; (void)k; (void)f; return 0; }
void ovl18_wait_for_mouse_release(int16_t a, int16_t b) { (void)a; (void)b; }
void ovl_04_thunk_0582(int16_t a) { (void)a; }
int16_t ovl_07_thunk_21CA(uint16_t a, int16_t b, int16_t c, uint16_t d) { (void)a; (void)b; (void)c; (void)d; return 0; }
void ovl_16_thunk_26EC(int16_t a) { (void)a; }
void ovl_21_thunk_09BA(int16_t x, int16_t y, int16_t w, int16_t h, int16_t p) { (void)x; (void)y; (void)w; (void)h; (void)p; }
void ovl_23_thunk_0416(uint16_t a, uint8_t *b) { (void)a; (void)b; }
void ovl_23_thunk_0438(uint16_t a, uint16_t b) { (void)a; (void)b; }
int16_t ovl_23_thunk_0998(uint8_t *f, uint16_t v, uint8_t *s) { (void)f; (void)v; (void)s; return 0; }
void ovl_23_thunk_1AC8(uint16_t a, uint16_t b, uint16_t c) { (void)a; (void)b; (void)c; }
uint8_t *ovl_24_thunk_191C(void) { static uint8_t z[2] = ""; return z; }
uint8_t *ovl_24_thunk_191C__far_191F_091C(void) { static uint8_t z[2] = ""; return z; }
int16_t ovl_24_thunk_1928(uint8_t *a, uint8_t *b) { (void)a; (void)b; return 1; }
int16_t ovl_24_thunk_1928__far_191F_0928(uint8_t *a, uint8_t *b) { (void)a; (void)b; return 1; }
void ovl_24_thunk_1FB8__far_191F_0FB8(void) {}
uint8_t *ovl_24_thunk_1FC4__far_191F_0FC4(void) { static uint8_t z[2] = "@"; return z; }
uint8_t *ovl_dispatch_50(uint8_t *p) { return p; }
uint8_t *ovl_dispatch_58(uint8_t *p) { return p; }
uint8_t *ovl_dispatch_5E(uint8_t *p) { return p; }
uint8_t *ovl_dispatch_60(uint8_t *p) { return p; }
uint8_t *pioneer_flags_at(int16_t x, int16_t y) {
  return &tr_live_snap.plane_b[(uint32_t)y * tr_live_snap.map_w + (uint32_t)x];
}
uint8_t *pioneer_terrain_at(int16_t x, int16_t y) {
  return &tr_live_snap.plane_a[(uint32_t)y * tr_live_snap.map_w + (uint32_t)x];
}
void poll_mouse_input_state(void) {}
int16_t read_key(void) { return 0; }
void report_tile_coordinate(int16_t f, int32_t c) { (void)f; (void)c; }
void report_tile_owner_value(int16_t f, int16_t v) { (void)f; (void)v; }
void request_music_track(int16_t t) { (void)t; }
void reveal_tile_inner_189B8(uint8_t a, uint8_t b) { (void)a; (void)b; }
void seg001_append_formatted_text_id(uint8_t *b, uint16_t id) { (void)b; (void)id; }
void seg001_check_game_time(void) {}
void seg001_display_wrapped_text(uint8_t *t) { (void)t; }
void seg001_fill_display_surface(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint8_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
int16_t seg001_lookup_native_context(int16_t x, int16_t y) { (void)x; (void)y; return -1; }
void seg001_present_display_rect(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
void seg001_tile_visitor_event_position(uint16_t a, uint16_t b, uint16_t c, int32_t d, int32_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
int16_t select_music_for_state(void) { return 0; }
int16_t set_game_flag_bit(uint8_t a, uint8_t b) { (void)a; (void)b; return 0; }
int16_t set_music_track_with_notify(uint8_t a) { (void)a; return 0; }
void set_related_1900C(int16_t a) { (void)a; }
int16_t set_word_009A(uint8_t a) { (void)a; return 0; }
int16_t show_unit_info_a(uint8_t u) { (void)u; return 0; }
void show_unit_info_c(uint8_t u) { (void)u; }
void trade_overlay_apply_credit(int16_t r, int16_t n, int16_t c, int16_t m) {
  (void)r; (void)m;
  if (n >= 0 && n < 4) ovl08_nation_treasury_total[(n * 0x13C) / 4] += c;
}
int16_t trade_overlay_compute_amount(int16_t a, int16_t b, int16_t c, int16_t d) { (void)a; (void)b; (void)c; (void)d; return 0; }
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
void turn_overlay_set_nation_palette(int16_t a, int16_t b) { (void)a; (void)b; }
void turn_overlay_show_turn_message_10(int16_t m) { (void)m; }
void turn_overlay_show_turn_message_5(int16_t m) { (void)m; }
void turn_overlay_spawn_random_event(int16_t a, int16_t b) { (void)a; (void)b; }
void turn_overlay_status_text(uint16_t a, int16_t b) { (void)a; (void)b; }
void turn_overlay_update_map_view(void) {}
void turn_overlay_update_viewport(void) {}
void turn_prepare_independence(int16_t m) { (void)m; }
int16_t update_trade_tile_display(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { (void)a; (void)b; (void)c; (void)d; return 0; }

/* ============================================================================
 * 8. Public Fixture Builder API
 * ============================================================================ */
static void tr_bind_live_snap(void) {
  const uint8_t *ds = tr_live_snap.ds;
  uint16_t i, j;

  dos_snapshot_hydrate_globals(&tr_live_snap);
  seg001_map_layer_a = tr_live_snap.plane_a;
  seg001_map_layer_b = tr_live_snap.plane_b;
  seg001_map_layer_c = tr_live_snap.plane_c;
  seg001_map_layer_d = tr_live_snap.plane_d;

  for (i = 0; i < 8; ++i) {
    ovl08_dx_table[i] = x_offsets[i];
    ovl08_dy_table[i] = y_offsets[i];
  }

  tr_zero(route_hold_capacity, sizeof(route_hold_capacity));
  tr_zero(ovl18_unit_type_capacity_bytes, sizeof(ovl18_unit_type_capacity_bytes));
  tr_zero(ovl08_unit_attack_table, sizeof(ovl08_unit_attack_table));
  tr_zero(ovl08_unit_defense_table, sizeof(ovl08_unit_defense_table));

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

    route_hold_capacity[i * 14]             = ds[base + 0x03U];
    ovl18_unit_type_capacity_bytes[i * 14]  = ds[base + 0x03U];
    ovl08_unit_defense_table[i * 14]        = ds[base + 0x07U];
    ovl08_unit_attack_table[i * 14]         = ds[base + 0x06U];
  }

  for (i = 0; i < 64; ++i) {
    route_cargo_weights[i] = ds[0x84BCU + i];
  }
  for (i = 0; i < 4; ++i) {
    OrderPlayer[i].control = Player[i].control;
    OrderPlayer[i].name_cursor = 0;
  }

  order_map_width = (int16_t)map_size_x;
  order_map_height = (int16_t)map_size_y;
  order_count_colonies = (int16_t)colony_count;
  order_difficulty = difficulty;
  order_active_nation = (int16_t)active_nation;
  order_view_nation = (int16_t)view_nation;
  active_nation_word = (int16_t)active_nation;
  view_nation_word = (int16_t)view_nation;
  seg001_turn_active_nation_word = (int16_t)active_nation;
  seg001_turn_view_nation_word = (int16_t)view_nation;
  resource_seed = rd_i16_t(ds, 0x0190U);
  year = rd_u16_t(ds, 0x5376U);
  turn = rd_u16_t(ds, 0x5378U);
  autumn = rd_u16_t(ds, 0x537AU);
  for (i = 0; i < 29; ++i) {
    terrain_resource_table[i] = rd_i16_t(ds, 0x035AU + (uint32_t)i * 2UL);
    seg001_combat_terrain_cost[i].cost = ds[0x2F77UL + (uint32_t)i * 16UL];
  }

  tr_zero(ovl18_trade_routes, sizeof(ovl18_trade_routes));
  trade_route_count = 0;
  ovl18_selected_route = 0;
  ovl18_selected_stop = 0;
  tr_sync_route_ptrs();

  tr_zero(tr_nation_boycott_mask, sizeof(tr_nation_boycott_mask));
  tr_zero(ovl08_nation_tax_rate, sizeof(ovl08_nation_tax_rate));
  tr_zero(ovl08_nation_tax_total, sizeof(ovl08_nation_tax_total));
  tr_zero(ovl08_nation_revenue_total, sizeof(ovl08_nation_revenue_total));
  tr_zero(ovl08_nation_treasury_total, sizeof(ovl08_nation_treasury_total));
  tr_europe_selected_nation = (int16_t)active_nation;
  tr_colony_ui_open = 0;
  for (i = 0; i < DOS_MAX_COLONIES; ++i) {
    colony_array[i] = Colony[i];
  }
}

int tr_init_from_snapshot(const char *dump_path) {
  int from_file = dos_snapshot_load_or_synthetic(dump_path, &tr_base_snap);
  tr_has_base_snap = 1;
  tr_reset();
  return from_file;
}

void tr_reset_spies(void) {
  tr_zero(&tr_spies, sizeof(tr_spies));
  tr_spies.warehouse_prompt_response = 2;
  tr_spies.boycott_override_response = 0;
  tr_spies.force_goto_dir = -2;
  tr_spies.force_random_roll = -1;
}

void tr_reset(void) {
  if (!tr_has_base_snap) {
    dos_snapshot_init_synthetic(&tr_base_snap);
    tr_has_base_snap = 1;
  }
  tr_live_snap = tr_base_snap;
  tr_bind_live_snap();
  tr_reset_spies();
}

void tr_set_active_nation(uint8_t nation) {
  active_nation = nation;
  view_nation = nation;
  order_active_nation = (int16_t)nation;
  order_view_nation = (int16_t)nation;
  active_nation_word = (int16_t)nation;
  view_nation_word = (int16_t)nation;
  seg001_turn_active_nation_word = (int16_t)nation;
  seg001_turn_view_nation_word = (int16_t)nation;
  tr_europe_selected_nation = (int16_t)nation;
}

void tr_set_player_control(uint8_t nation, uint8_t control) {
  if (nation < 4) {
    Player[nation].control = control;
    OrderPlayer[nation].control = control;
  }
}

int16_t tr_add_colony(const char *name, uint8_t nation, uint8_t x, uint8_t y,
                      uint8_t region, int coastal) {
  int16_t idx = (int16_t)colony_count;
  uint32_t tidx;
  if (idx >= DOS_MAX_COLONIES) return -1;

  tr_zero(&Colony[idx], sizeof(Colony[idx]));
  Colony[idx].x = x;
  Colony[idx].y = y;
  tr_copy_cstr(Colony[idx].name, name, sizeof(Colony[idx].name));
  Colony[idx].nation = nation;
  Colony[idx].population = 3;
  Colony[idx].storage_capacity_tier = 0;
  Colony[idx].stock[CARGO_FOOD] = 50;

  /* Stamp land tile + settlement bit (0x02) in plane_b + owner/region in plane_c */
  tidx = (uint32_t)y * tr_live_snap.map_w + (uint32_t)x;
  tr_live_snap.plane_a[tidx] = 2U; /* grassland */
  tr_live_snap.plane_b[tidx] |= 0x02U;
  tr_live_snap.plane_c[tidx] = (uint8_t)((nation << 4) | (region & 0x0FU));

  if (coastal) {
    /* Ensure (x-1, y+1) is coastal ocean in ocean region 1 */
    uint32_t oidx = (uint32_t)(y + 1U) * tr_live_snap.map_w + (uint32_t)(x - 1U);
    tr_live_snap.plane_a[oidx] = 25U;
    tr_live_snap.plane_b[oidx] &= (uint8_t)~0x02U;
    tr_live_snap.plane_c[oidx] = 1U;
  } else {
    /* Surround all 8 adjacent tiles with grassland in the same land region */
    int16_t d;
    for (d = 0; d < 8; ++d) {
      int16_t ax = (int16_t)x + x_offsets[d];
      int16_t ay = (int16_t)y + y_offsets[d];
      uint32_t aidx = (uint32_t)ay * tr_live_snap.map_w + (uint32_t)ax;
      tr_live_snap.plane_a[aidx] = 2U;
      tr_live_snap.plane_c[aidx] = (uint8_t)((tr_live_snap.plane_c[aidx] & 0xF0U) | (region & 0x0FU));
    }
  }

  colony_array[idx] = Colony[idx];
  ++colony_count;
  order_count_colonies = (int16_t)colony_count;
  return idx;
}

void tr_set_colony_stock(int16_t colony_idx, int16_t cargo, int16_t amount) {
  if (colony_idx >= 0 && colony_idx < (int16_t)colony_count && cargo >= 0 && cargo < 16) {
    Colony[colony_idx].stock[cargo] = amount;
    colony_array[colony_idx].stock[cargo] = amount;
  }
}

int16_t tr_get_colony_stock(int16_t colony_idx, int16_t cargo) {
  if (colony_idx < 0 || colony_idx >= (int16_t)colony_count || cargo < 0 || cargo >= 16) return 0;
  return Colony[colony_idx].stock[cargo];
}

void tr_set_colony_warehouse_tier(int16_t colony_idx, uint8_t tier) {
  if (colony_idx >= 0 && colony_idx < (int16_t)colony_count) {
    Colony[colony_idx].storage_capacity_tier = tier;
  }
}

void tr_set_cargo_price(uint8_t nation, int16_t cargo, uint8_t price) {
  if (nation < 4 && cargo >= 0 && cargo < 16) {
    route_cargo_weights[(nation << 4) + cargo] = price;
  }
}

void tr_set_boycott(uint8_t nation, int16_t cargo, int boycotted) {
  if (nation < 4 && cargo >= 0 && cargo < 16) {
    uint16_t bit = (uint16_t)(1U << (uint16_t)cargo);
    if (boycotted) tr_nation_boycott_mask[nation] |= bit;
    else tr_nation_boycott_mask[nation] &= (uint16_t)~bit;
  }
}

void tr_select_europe_nation(uint8_t nation) {
  tr_europe_selected_nation = (int16_t)nation;
}

void tr_set_nation_treasury(uint8_t nation, int32_t gold) {
  if (nation < 4) ovl08_nation_treasury_total[(nation * 0x13C) / 4] = gold;
}

int32_t tr_get_nation_treasury(uint8_t nation) {
  if (nation >= 4) return 0;
  return ovl08_nation_treasury_total[(nation * 0x13C) / 4];
}

void tr_set_nation_tax_rate(uint8_t nation, uint8_t tax_pct) {
  if (nation < 4) ovl08_nation_tax_rate[nation * 0x13C] = tax_pct;
}

int16_t tr_spawn_unit(uint8_t type, uint8_t nation, uint8_t x, uint8_t y) {
  int16_t u = (int16_t)unit_count;
  if (u >= DOS_MAX_UNITS) return -1;
  tr_zero(&Unit[u], sizeof(Unit[u]));
  Unit[u].x = 0xFFU;
  Unit[u].y = 0xFFU;
  Unit[u].type = type;
  Unit[u].owner = nation;
  Unit[u].next_unit_idx = -1;
  Unit[u].prev_unit_idx = -1;
  ++unit_count;
  if (check_bounds_2d(x, y) != 0) {
    link_unit_at_tile((uint8_t)u, x, y);
  } else {
    /* Off-map Europe / ocean transit slot: link as new chain tail so
     * get_unit_next_link (which walks prev_unit_idx) traverses all units! */
    int16_t old_tail = find_unit_at_tile((int16_t)(int8_t)x, (int16_t)(int8_t)y);
    Unit[u].x = x;
    Unit[u].y = y;
    if (old_tail >= 0 && old_tail != u) {
      Unit[old_tail].next_unit_idx = u;
      Unit[u].prev_unit_idx = old_tail;
    }
  }
  return u;
}

void tr_give_unit_cargo(int16_t unit_idx, int16_t cargo, int16_t amount) {
  while (amount > 0) {
    int16_t chunk = (amount > 100) ? 100 : amount;
    distribute_cargo_to_unit((uint8_t)unit_idx, (uint8_t)cargo, (uint8_t)chunk);
    amount = (int16_t)(amount - chunk);
  }
}

int16_t tr_unit_cargo_total(int16_t unit_idx, int16_t cargo) {
  int16_t total = 0;
  int16_t slot;
  for (slot = 0; slot < (int16_t)Unit[unit_idx].holds_occupied; ++slot) {
    if (get_sorted_pos((uint8_t)unit_idx, (uint8_t)slot) == cargo) {
      total = (int16_t)(total + (int16_t)get_nibble((uint8_t)unit_idx, (uint8_t)slot));
    }
  }
  return total;
}

int16_t tr_unit_total_all_cargo(int16_t unit_idx) {
  int16_t total = 0;
  int16_t slot;
  for (slot = 0; slot < (int16_t)Unit[unit_idx].holds_occupied; ++slot) {
    total = (int16_t)(total + (int16_t)get_nibble((uint8_t)unit_idx, (uint8_t)slot));
  }
  return total;
}

int16_t tr_create_route(const char *name, uint8_t transport_type) {
  int16_t idx = (int16_t)trade_route_count;
  if (idx >= TR_MAX_ROUTES) return -1;
  tr_zero(&ovl18_trade_routes[idx], sizeof(ovl18_trade_routes[idx]));
  tr_copy_cstr(ovl18_trade_routes[idx].name, name, sizeof(ovl18_trade_routes[idx].name));
  ovl18_trade_routes[idx].transport_type = transport_type;
  ovl18_trade_routes[idx].stop_count = 0;
  ++trade_route_count;
  select_trade_route_record(idx);
  tr_sync_route_ptrs();
  return idx;
}

int16_t tr_add_stop(int16_t route_idx, int16_t colony_dest,
                    const int16_t *unloads, int n_unloads,
                    const int16_t *loads, int n_loads) {
  int16_t stop_idx;
  int i;
  if (route_idx < 0 || route_idx >= (int16_t)trade_route_count) return -1;
  select_trade_route_record(route_idx);
  stop_idx = (int16_t)ovl18_selected_route->stop_count;
  if (stop_idx >= 4) return -1;

  select_trade_route_stop(stop_idx);
  set_stop_colony(colony_dest);
  set_stop_cargo_count(0, (int16_t)n_unloads);
  for (i = 0; i < n_unloads && i < 6; ++i) {
    set_stop_cargo_type((int16_t)i, unloads[i]);
  }
  set_stop_cargo_count(1, (int16_t)n_loads);
  for (i = 0; i < n_loads && i < 6; ++i) {
    set_stop_cargo_type((int16_t)(i + 6), loads[i]);
  }
  ++ovl18_selected_route->stop_count;
  tr_sync_route_ptrs();
  return stop_idx;
}

void tr_assign_unit_route(int16_t unit_idx, int16_t route_idx, int16_t stop_idx) {
  Unit[unit_idx].order = 2;
  set_unit_field15_lo((uint8_t)unit_idx, (uint8_t)route_idx);
  set_unit_field15_hi((uint8_t)unit_idx, (uint8_t)stop_idx);
}

int16_t tr_get_route_count(void) {
  return (int16_t)trade_route_count;
}

int16_t tr_get_route_stop_count(int16_t route_idx) {
  if (route_idx < 0 || route_idx >= TR_MAX_ROUTES) return -1;
  return (int16_t)ovl18_trade_routes[route_idx].stop_count;
}

int16_t tr_get_route_stop_dest(int16_t route_idx, int16_t stop_idx) {
  if (route_idx < 0 || route_idx >= TR_MAX_ROUTES || stop_idx < 0 || stop_idx >= 4) return -1;
  return ovl18_trade_routes[route_idx].stops[stop_idx].colony_index;
}

int tr_run_unit_until_stop_changes(int16_t unit_idx, int max_steps) {
  int16_t start_stop = get_unit_field15_hi((uint8_t)unit_idx);
  int step;
  active_unit = unit_idx;
  for (step = 0; step < max_steps; ++step) {
    advance_trade_route(unit_idx, (step == 0) ? 1 : 0);
    if (get_unit_field15_hi((uint8_t)unit_idx) != start_stop) {
      return step + 1;
    }
  }
  return -1;
}

uint8_t tr_census_owned_units(uint8_t nation) { return census_owned_units[nation & 3U]; }
uint8_t tr_census_owned_colonies(uint8_t nation) { return census_owned_colonies[nation & 3U]; }
uint8_t tr_census_ship_count(uint8_t nation) { return census_ship_count[nation & 3U]; }
uint8_t tr_census_ship_capacity(uint8_t nation) { return census_ship_capacity[nation & 3U]; }
