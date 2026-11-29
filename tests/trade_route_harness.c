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
#include "ovl_full_bridge.h"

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

/* Shared layout structs matching ovl_03.c (DS:0x8808, DS:0x5230, DS:0x8EA2) */
struct Ovl03NationTurnFields {
  uint8_t flags;
  int8_t tax_rate;
  uint8_t reserved_02[12];
  uint16_t liberty_bells_last_turn;
  uint8_t reserved_10[9];
  uint8_t strength_factor;
  uint8_t last_reported_strength;
  uint8_t reserved_1b[7];
  int32_t sales_tax_total;
  int32_t sales_net_total;
  int32_t gold;
  uint16_t crosses;
  uint8_t reserved_30[2];
  uint8_t arrival_x;
  uint8_t arrival_y;
  uint8_t reserved_34[20];
  uint8_t new_ship_count;
  uint8_t overflow_batches;
  int16_t overflow_goods;
  uint8_t reserved_4c[48];
  int32_t overflow_value[16];
  int32_t overflow_events[16];
  uint8_t reserved_fc[64];
};

struct Ovl03RouteStop {
  uint16_t colony;
};

struct Ovl03UnitTypeRecord {
  uint16_t name_index;
  uint8_t reserved_02[3];
  uint8_t refit_limit;
  uint8_t reserved_06[8];
};

struct Ovl03ProfessionRecord {
  uint16_t base_name_resource_index;
  uint16_t expert_plural_name_index;
  int16_t teaching_category;
  int16_t train_cost;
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
struct Nation Nation[4];
struct Nation nation_array[4];
struct Colony colony_array[DOS_MAX_COLONIES];
uint16_t trade_route_count = 0;
uint8_t wagon_train_limit_by_nation[4];

/* seg002.c shared globals & lookup tables (hydrated from snap->ds!) */
uint8_t colony_work_slot_count_by_tier[5];
int8_t occupation_building_chain_slot[9];
int16_t worker_assignment_best_yield = 0;
int16_t worker_assignment_best_score = 0;
int8_t building_type_table[19];
int8_t player_status_table[26];
int8_t player_status_table2[24];
int8_t signed_lookup_02ca[24];
int8_t building_cargo_map[16];
int8_t cargo_building_map[16];
int8_t profession_cargo_map[20];
int16_t prod_delta_table[20];
int16_t cap_table[20];
int16_t overflow_table[20];
int16_t unit_prod_table[20];
uint16_t census_alive_count = 0;
uint16_t census_flag_b = 0;
uint16_t census_flag_c = 0;
uint16_t colony_iteration_cursor = 0;
uint16_t census_threshold = 0;
int16_t nibble_table_base = 0; /* DS:0x8DC4, unified with ovl08 order_cargo_quantity */
struct SpriteResource *sprite_resource = 0;
uint8_t planning_food_baseline = 0;
uint8_t planning_bonus_accumulator = 0;
int8_t planning_best_cargo = -1;
int8_t planning_best_cargo_score = 0;
uint8_t field_fishing_yield = 0;
uint8_t resource_work_tally = 0;
int16_t production_query_colonist_slot = 0;
uint8_t tile_bonus_cache[25];
int8_t tile_owner_grid_a[25];
int8_t tile_owner_grid_b[25];

/* seg002 module-local DS data tables */
struct Seg002ColonyRow {
  uint8_t reserved_00[5];
  uint8_t trade_count;
};
struct Seg002UnitTypeRecord {
  uint16_t name_resource_index;
  uint8_t teacher_priest_prod_code;
  uint8_t reserved_03;
  uint8_t move_budget;
  uint8_t combat_defense_base;
  uint8_t combat_attack_base;
  uint8_t cargo_capacity;
  uint8_t reserved_08;
  uint8_t construction_hammer_base;
  uint8_t construction_tool_base;
  uint8_t reserved_0b[3];
};
uint16_t seg002_colony_dissolved_flag = 0;
uint8_t seg002_worker_assignment_scan_active = 0;
const uint8_t seg002_colony_lookup_error_msg[] = "COLONY LOOKUP ERR";
uint16_t seg002_recruitment_gate_flag = 0;
uint16_t seg002_assignment_food_gate = 0;
uint16_t seg002_default_construction_name_id = 0;
uint8_t seg002_terrain_penalty_table[32 * 16];
uint8_t seg002_terrain_prod_table[32 * 16];
struct Seg002UnitTypeRecord seg002_unit_type_records[28];
int16_t seg002_trade_active_nation_word = 0;
uint8_t seg002_ai_cargo_weights[4 * 16];
int16_t seg002_trade_selected_value = 0;
static struct Seg002ColonyRow seg002_colony_row_storage;
struct Seg002ColonyRow *seg002_current_colony_row = &seg002_colony_row_storage;
uint32_t seg002_map_random_base = 0;
uint16_t seg002_colony_tile_seed = 0;
uint8_t seg002_nation_power_rank[16];
uint8_t seg002_nation_aggression_a[16];
uint8_t seg002_nation_aggression_b[16];
uint8_t seg002_nation_diplomacy_a[16 * 16];
uint8_t seg002_nation_diplomacy_b[16 * 16];
uint8_t seg002_wagon_train_count_by_nation[4 * 19];

int16_t active_unit = -1;
int16_t adjacent_owner = -1;
uint16_t autumn = 0;
int16_t best_adjacent_x = 0;
int16_t best_adjacent_y = 0;
uint8_t colony_ship_type[16 * 78]; /* 78-byte stride tribe/nation table (DS:0x5970) */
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
uint16_t seg001_screen_a_segment = 1;
uint16_t seg001_screen_b_base_offset = 0;
uint16_t seg001_screen_b_segment = 2;
uint16_t seg001_screen_c_base_offset = 0;
uint16_t seg001_screen_c_segment = 3;
uint16_t seg001_screen_d_base_offset = 0;
uint16_t seg001_screen_d_segment = 4;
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
int16_t order_active_nation = 0;
int16_t order_view_nation = 0;
int16_t order_count_colonies = 0;
uint16_t order_debug_reveal = 0;
uint8_t order_difficulty = 0;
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
/* order_cargo_quantity unified with seg002 nibble_table_base (DS:0x8DC4) */
#define order_cargo_quantity nibble_table_base
uint8_t census_land_defense[4];
uint8_t ovl08_native_defense[16];
uint8_t census_region_land_defense[64];
uint8_t ovl08_native_region_defense[128];
uint8_t census_unit_type_counts[4][19];
uint8_t census_owned_colonies[8];
uint8_t census_unarmed_units[8];
uint8_t census_colony_population_clamped[8];
uint8_t census_colonist_count[8];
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

/* ovl_03 module globals (colony turn, coastal defense, endgame state) */
uint16_t ovl03_independence_pending = 0;
int16_t ovl03_refit_notice = 0;
int16_t ovl03_refit_event = -1;
uint8_t ovl03_message_choice = 0;
uint16_t ovl03_build_refresh = 0;
int16_t ovl03_last_building = -1;
uint8_t ovl03_nation_palette[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
uint8_t ovl03_message_game_key[8] = "GAME";
int16_t ovl03_ui_modal = 0;
uint8_t ovl03_key_nomorewarehouse[20] = "NOMOREWAREHOUSE";
uint8_t ovl03_key_nomorewagons[20] = "NOMOREWAGONS";
uint8_t ovl03_key_built[12] = "BUILT";
uint8_t ovl03_key_depletion[16] = "DEPLETION";
uint8_t ovl03_key_fortfire[16] = "FORTFIRE";
uint8_t ovl03_sales_tax_text[8] = " ";
uint8_t ovl03_key_rebelmajority[20] = "REBELMAJORITY";
uint8_t ovl03_key_rebelunanimous[20] = "REBELUNANIMOUS";
uint8_t ovl03_key_toryminority[20] = "TORYMINORITY";
uint8_t ovl03_key_torymajority[20] = "TORYMAJORITY";
uint8_t ovl03_key_sonsup[12] = "SONSUP";
uint8_t ovl03_key_sonsdown[12] = "SONSDOWN";
uint8_t ovl03_key_inefficient[16] = "INEFFICIENT";
uint8_t ovl03_key_efficient[16] = "EFFICIENT";
uint8_t ovl03_key_trainfail[16] = "TRAINFAIL";
uint8_t ovl03_key_traincriminal[20] = "TRAINCRIMINAL";
uint8_t ovl03_key_trainindentured[20] = "TRAININDENTURED";
uint8_t ovl03_key_trainprofession[20] = "TRAINPROFESSION";
uint8_t ovl03_key_trainprofession_0e1f[20] = "TRAINPROFESSION";
uint8_t ovl03_key_newcolonist[16] = "NEWCOLONIST";
uint8_t ovl03_key_food1[12] = "FOOD1";
uint8_t ovl03_key_food2[12] = "FOOD2";
uint8_t ovl03_key_vanish[12] = "VANISH";
uint8_t ovl03_key_starve1[12] = "STARVE1";
uint8_t ovl03_key_starve2[12] = "STARVE2";
uint8_t ovl03_key_foodlow[12] = "FOODLOW";
uint8_t ovl03_key_lumber[12] = "LUMBER";
uint8_t ovl03_key_cotton[12] = "COTTON";
uint8_t ovl03_key_tobacco[12] = "TOBACCO";
uint8_t ovl03_key_canesugar[16] = "CANESUGAR";
uint8_t ovl03_key_furs[12] = "FURS";
uint8_t ovl03_ore_notice_key[12] = "ORE";
uint8_t ovl03_key_tools[12] = "TOOLS";
uint8_t ovl03_key_alreadyhave[16] = "ALREADYHAVE";
uint8_t ovl03_key_needtools[16] = "NEEDTOOLS";
uint8_t ovl03_need_tools_suffix[8] = "0";
uint8_t ovl03_key_spoil1[12] = "SPOIL1";
uint8_t ovl03_key_spoil2[12] = "SPOIL2";
uint8_t ovl03_key_cargoready0[16] = "CARGOREADY0";
uint8_t ovl03_key_tutorial6[16] = "TUTORIAL6";
uint8_t ovl03_key_toomanycolonies[20] = "TOOMANYCOLONIES";
uint8_t ovl03_key_deadconverts[16] = "DEADCONVERTS";
uint8_t ovl03_key_refit[12] = "REFIT";
uint8_t ovl03_key_kingfrigate[16] = "KINGFRIGATE";
uint8_t ovl03_key_kingtax[12] = "KINGTAX";
uint8_t ovl03_key_losenocolonies[20] = "LOSENOCOLONIES";
uint8_t ovl03_key_winning[12] = "WINNING";
uint8_t ovl03_key_kinglose[12] = "KINGLOSE";
uint8_t ovl03_key_losing0[12] = "LOSING0";
uint8_t ovl03_key_kingwin[12] = "KINGWIN";
uint8_t ovl03_key_warn0[12] = "WARN0";
uint8_t ovl03_key_independent[16] = "INDEPENDENT";
uint8_t ovl03_key_names[12] = "NAMES";
uint8_t ovl03_key_othergranted[16] = "OTHERGRANTED";
uint8_t ovl03_key_othermight[16] = "OTHERMIGHT";
uint8_t ovl03_key_otherless[16] = "OTHERLESS";
uint8_t ovl03_key_soonretiring[16] = "SOONRETIRING";
uint8_t ovl03_key_retiring[16] = "RETIRING";
uint8_t ovl03_key_retiring2[16] = "RETIRING2";
uint8_t ovl03_key_scored[12] = "SCORED";
int16_t ovl03_message_selector = -1;
uint16_t ovl03_text_arg_1 = 0;
uint16_t ovl03_text_arg_2 = 0;
uint16_t ovl03_sales_text_first = 0;
uint16_t ovl03_sales_text_second = 0;
struct Ovl03UnitTypeRecord ovl03_unit_types[28];
uint8_t ovl03_defense_unit_type = 11;
uint16_t ovl03_defense_display = 0;
uint8_t ovl03_defense_action = 0;
uint8_t ovl03_defense_strength = 0;
uint8_t ovl03_notice_options = 0;
uint8_t ovl03_rebel_notice_flags = 0;
uint8_t ovl03_tutorial_flags = 0;
uint16_t ovl03_season_word = 0;
uint8_t ovl03_game_event_flags = 0;
uint16_t ovl03_viewer_nation = 0;
int16_t ovl03_show_all_nations = 0;
uint16_t ovl03_endgame_active = 1;
uint16_t ovl03_independence_year = 0;
#define ovl03_turn_prices cargo_price_bytes
#define ovl03_nation_turn_fields Nation
#define ovl03_turn_nation current_nation
#define ovl03_nation_unit_counts census_unit_type_counts
uint8_t ovl03_independence_country_name[32] = "United States";
uint16_t ovl03_nation_name_index[8];
uint16_t ovl03_difficulty_name_index[8];
uint16_t ovl03_random_seed = 1;
uint16_t ovl03_king_palette_index[8];
int16_t ovl03_production_words[2];
struct Ovl03ProfessionRecord ovl03_profession_records[32];
int16_t ovl03_defense_value_a = 1;
int16_t ovl03_defense_value_b = 2;
uint8_t ovl03_skill_training_flags[16];
uint16_t ovl03_cargo_name_index[16];
int32_t ovl03_report_number = 0;
uint8_t ovl03_report_cargo_name[32];
uint16_t ovl03_nation_selected = 0;
uint8_t *ovl03_route_record_ptr = 0;
struct Ovl03RouteStop *ovl03_route_selected_colony = 0;
uint8_t ovl03_turn_mode = 0;
uint8_t ovl03_depletion_rolls = 0;
uint8_t ovl03_notice_enabled = 0; /* 0 = headless (no blocking UI popups) */
uint8_t ovl03_notice_seen = 0;
uint8_t ovl03_king_event_count = 0;
uint8_t ovl03_king_event_flag = 0;

/* ovl_04 runtime shim sync hooks (real ovl_04.c owns boycott/price/market state!) */
extern void ovl04_shim_reset(const uint8_t *ds);
extern void ovl04_shim_set_price(uint8_t nation, int16_t cargo, uint8_t bid_price);
extern void ovl04_shim_set_boycott(uint8_t nation, int16_t cargo, int boycotted);
extern void ovl04_shim_set_treasury(uint8_t nation, int32_t gold);
extern void ovl04_shim_set_tax_rate(uint8_t nation, uint8_t tax_pct);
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
    ovl03_route_record_ptr = (uint8_t *)ovl18_selected_route;
  } else {
    ovl08_active_route = 0;
    ovl03_route_record_ptr = 0;
  }
  if (ovl18_selected_stop != 0) {
    ovl08_active_route_stop_dest = &ovl18_selected_stop->colony_index;
    ovl03_route_selected_colony = (struct Ovl03RouteStop *)&ovl18_selected_stop->colony_index;
  } else {
    ovl08_active_route_stop_dest = 0;
    ovl03_route_selected_colony = 0;
  }
}

/* ============================================================================
 * 4. Faithful seg004.c sort + real seg002.c callback bridges
 *    (Cargo holds, warehouse cap, and colony lookup now link REAL seg002.c!)
 * ============================================================================ */

/* Real seg002.c external callback bridges */
int16_t buildable_tile_is_ocean(uint8_t x, uint8_t y) { return check_tile_is_ocean(x, y); }
int16_t cargo_score_father_flag(uint8_t nation, uint8_t bit_idx) { return get_nation_bit_flag(nation, bit_idx); }
int16_t get_tile_data(uint8_t x, uint8_t y) { return screen_read_a(x, y); }
uint8_t get_tile_flags(uint8_t x, uint8_t y) { return screen_read_b(x, y); }
int16_t init_colony_iteration(uint8_t x, uint8_t y) { return find_unit_at_tile((int16_t)x, (int16_t)y); }
int16_t get_next_colony_index(int16_t u) { return get_unit_next_link(u); }
uint16_t get_terrain_type_index(uint8_t t) { return decode_packed_byte(t); }
int16_t get_nation_unit_type_simple(int16_t occ) {
  return (occ >= 0 && occ < 25) ? (int16_t)player_status_table[occ] : 0;
}
int16_t seg002_indoor_production_code(int16_t prof) { (void)prof; return 0; }
int16_t seg002_map_tile_lookup(uint32_t off) { (void)off; return 0; }
void seg002_report_error(const uint8_t *msg) { (void)msg; }
void append_treasury_value(uint8_t *buf, uint32_t v) { (void)buf; (void)v; }
void print_treasury_value(uint32_t v) { (void)v; }
void assign_refresh_unit_budget(int16_t u) {
  if (u >= 0 && u < (int16_t)unit_count) {
    Unit[u].moves_spent = (uint8_t)get_unit_combat_strength(u);
  }
}
void seed_random_tile(uint16_t s) { (void)s; }
void trade_overlay_update_tile_display(int16_t x, int16_t y, int16_t f, int16_t c) {
  extern int16_t find_nearest_tribe(int16_t x, int16_t y, int16_t nation_filter, int16_t colony_filter);
  extern int16_t ovl20_created_tribe_nation;
  int16_t t = find_nearest_tribe(x, y, f, c);
  if (t >= 0 && t < (int16_t)tribe_count && Tribe[t].nation >= 4U && Tribe[t].nation < 12U) {
    ovl20_created_tribe_nation = (int16_t)Tribe[t].nation;
  }
}
void update_recruited_unit_location(int16_t u) {
  if (u >= 0 && u < (int16_t)unit_count) {
    delete_unit_from_array(u);
  }
}
uint8_t *crt_memset_and_labs(uint8_t *dst, int16_t val, uint16_t count) {
  uint16_t i;
  for (i = 0; i < count; ++i) dst[i] = (uint8_t)val;
  return dst;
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

/* Faithful seg003.c:265 init_colony_state_full() — refreshes tile bonus cache,
 * worker grid, unassigned workers, unit census, and full AI/colony resource plan
 * using REAL seg002.c routines! */
extern void clear_colony_entity_grid(void);
extern void reassign_unassigned_workers(void);
int16_t init_colony_state_full(void) {
  build_tile_bonus_cache();
  clear_colony_entity_grid();
  reassign_unassigned_workers();
  colony_census();
  return calc_ai_colony_resource_plan();
}

/* ovl_03 -> ovl_08 / ovl_18 / ovl_04 / seg001 real bridges */
void ovl_08_thunk_1A74(int16_t nation) { rebuild_nation_census(nation); }
void ovl_08_thunk_1A82(void) { process_ocean_travel(); }
void ovl_08_thunk_1A9E(int16_t nation) { (void)nation; }
int16_t ovl_08_thunk_1AEE(int16_t u, int16_t x, int16_t y) {
  return choose_ocean_travel_duration(u, x, y);
}
void ovl_18_thunk_12CE(uint8_t route_idx) {
  ovl_18_thunk_12CE__far_191F_02CE(route_idx);
}
void ovl_18_thunk_1A3C(uint8_t stop_idx) {
  remove_trade_route_stop((int16_t)(int8_t)stop_idx);
  tr_sync_route_ptrs();
}
int16_t ovl03_clamp_value(int16_t value, int16_t min_val, int16_t max_val) {
  if (value < min_val) return min_val;
  if (value > max_val) return max_val;
  return value;
}
uint8_t *ovl03_tile_flags_ptr(int16_t x, int16_t y) {
  return &tr_live_snap.plane_b[(uint32_t)y * tr_live_snap.map_w + (uint32_t)x];
}
void ovl03_update_nation_treasury(uint16_t nation, int32_t delta) {
  if (nation < 4U) {
    ovl03_nation_turn_fields[nation].gold += delta;
    ovl08_nation_treasury_total[(nation * 0x13CU) / 4U] += delta;
  }
}
int16_t ovl_04_thunk_19EA(int16_t cargo) {
  return get_europe_discounted_commodity_price(cargo);
}
void ovl_04_thunk_1A2E(int16_t cargo, int16_t amount) {
  calculate_europe_trade_value(cargo, amount);
}
void ovl_04_thunk_1A90(int16_t nation) {
  handle_colonial_unrest(nation); /* REAL ovl_04: market drift + crosses + King tax hikes! */
}
void ovl_06_thunk_19F8(int16_t nation, int16_t bells) {
  accumulate_nation_liberty_bells(nation, bells); /* REAL ovl_06: Founding Fathers + Intervention! */
}
void ovl_06_thunk_1A66(int16_t nation) {
  update_independence_sentiment(nation); /* REAL ovl_06: REF growth + Tory uprisings + REF landings! */
}
void ovl_07_thunk_1A06(void) {
  remove_last_special_unit(); /* REAL ovl_07! */
}
int16_t ovl_07_thunk_1A20(uint16_t t, int16_t x, int16_t y, uint16_t n, uint16_t s) {
  return create_special_unit(t, x, y, n, s); /* REAL ovl_07! */
}
void ovl_16_thunk_1A14(int16_t u, int16_t x, int16_t y, int16_t v, int16_t m) {
  (void)ov16_resolve_attack(u, x, y, v, m); /* REAL ovl_16 combat (e.g. coastal Fort bombardment)! */
}

/* ovl_03 headless UI / audio / dialog stubs */
void advance_turn_inner_18764(void) {}
void advance_turn_inner_187EA(int16_t n, int16_t e) { (void)n; (void)e; }
int16_t call_draw_self_rect(uint8_t x, uint8_t y) { (void)x; (void)y; return 0; }
int16_t check_units_match_direction(uint8_t x, uint8_t y, uint8_t n) { (void)x; (void)y; (void)n; return 0; }
uint8_t *crt_copy_far_string(uint8_t *dst, uint8_t *src) {
  uint8_t *out = dst;
  while ((*dst++ = *src++) != 0) {}
  return out;
}
int16_t dispatch_music_track(uint8_t track) { (void)track; return 0; }
void draw_display_viewport_inner_18606(uint16_t slot, uint8_t *text) { (void)slot; (void)text; }
int16_t draw_display_viewport_inner_18612(uint8_t *a, uint8_t *b, int16_t n) { (void)a; (void)b; (void)n; return 0; }
void draw_related_18628(uint16_t slot, uint16_t id) { (void)slot; (void)id; }
void ovl_02_thunk_0608(int16_t col) { (void)col; }
int16_t ovl_02_thunk_154C(int16_t slot, int16_t mode) { (void)slot; (void)mode; return 0; }
int16_t ovl_02_thunk_15E8(void) { return 0; }
int16_t ovl_02_thunk_17B0(int16_t a, int16_t b, int16_t c) { (void)a; (void)b; (void)c; return 0; }
int16_t ovl_02_thunk_17D4(int16_t a) { (void)a; return 0; }
struct Ovl23Dialog *ovl_23_thunk_1182(uint8_t *k, uint16_t a, uint8_t *g) { (void)k; (void)a; (void)g; return 0; }
int16_t ovl_23_thunk_1AD4(uint8_t *k) { (void)k; return 0; }
void ovl_26_thunk_1ABA(int16_t a, int16_t b, uint8_t *k) { (void)a; (void)b; (void)k; }
uint16_t ovl_27_thunk_1AAC(void) { return 0; }
struct Ovl23Choice *ovl03_add_notice_choice(struct Ovl23Dialog *d, uint8_t *t, int16_t id) { (void)d; (void)t; (void)id; return 0; }
int16_t ovl03_show_notice(struct Ovl23Dialog *d) { (void)d; return 0; }
void ovl03_free_notice(struct Ovl23Dialog *d) { (void)d; }
uint8_t *ovl03_get_unit_name(int16_t id) { static uint8_t nm[16] = "BUILDING"; (void)id; return nm; }
void ovl03_turn_overlay_status_text(uint8_t *t, int16_t m) { (void)t; (void)m; }
void ovl03_append_far_text(uint8_t *t) { (void)t; }
int16_t ovl03_append_text_resource(uint16_t id) { (void)id; return 0; }
void ovl03_trigger_king_tax_event(uint8_t *k, int16_t amt) { (void)k; (void)amt; }
int16_t runtime_thunk_far_call(uint8_t *k) { (void)k; return 0; }
void truncate_overlay_string_tail(void) {}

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

/* ovl_08 -> REAL ovl_04.c boycott check (is_commodity_boycotted) */
int16_t order_cargo_trade_restricted(int16_t cargo) {
  return (int16_t)is_commodity_boycotted(cargo);
}

int16_t order_cargo_trade_override(int16_t cargo) {
  (void)cargo;
  return (int16_t)tr_spies.boycott_override_response;
}

/* ovl_08 -> REAL ovl_04.c select_europe_nation */
void advance_turn_inner_18772(int16_t nation) {
  select_europe_nation(nation);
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
  sorted_list_reindex(unit_id, (uint8_t)hold_idx);
  current_colony->stock[cargo_id] = (int16_t)(current_colony->stock[cargo_id] + unload_qty);
  order_cargo_quantity = unload_qty;
  ++tr_spies.colony_unloads;
  return 0;
}

/* Faithful ovl_02.c:3520 ovl02_show_colony_slot_score (ovl_02_thunk_17F8).
 * Delegates actual hold transfer directly to REAL seg002.c::transfer_cargo_to_unit()! */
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
  if (calc_colony_slot_score(unit_id, (uint8_t)cargo_id, &space) == 0) {
    return 1;
  }
  if (space > 100) space = 100;
  if (current_colony->stock[cargo_id] < space) {
    space = current_colony->stock[cargo_id];
  }
  if (space <= 0) {
    return 1;
  }
  transfer_cargo_to_unit((uint8_t)unit_id, (uint8_t)cargo_id, (uint8_t)space);
  ++tr_spies.colony_loads;
  return 0;
}

/* REAL ovl_04.c::europe_routine_23c4 (sell hold in Europe, ovl_04_thunk_1D02) */
void ovl_04_thunk_1D02__far_191F_0D02(int16_t unit_idx, int16_t commodity, int16_t ask_amount) {
  if (europe_routine_23c4(unit_idx, commodity, ask_amount) == 0) {
    ++tr_spies.europe_sells;
  }
}

/* REAL ovl_04.c::europe_routine_1fa2 (buy in Europe, ovl_04_thunk_1B42) */
void ovl_04_thunk_1B42(int16_t unit_idx, int16_t commodity, int16_t execute_trade, int16_t ask_amount) {
  if (europe_routine_1fa2(unit_idx, commodity, execute_trade, ask_amount) == 0 && execute_trade != 0) {
    ++tr_spies.europe_buys;
  }
}

/* REAL ovl_19_pathfinding.c::ovl19_compute_unit_movement_step (respects test spy override) */
int16_t order_choose_goto_direction(int16_t unit_index) {
  if (tr_spies.force_goto_dir >= -1) {
    return (int16_t)tr_spies.force_goto_dir;
  }
  return ovl19_compute_unit_movement_step(unit_index);
}

/* REAL ovl_07_unit_movement.c::move_active_unit_with_feedback (ovl_07_thunk_144E) */
int16_t ovl_07_thunk_144E__far_191F_044E(int16_t dx, int16_t dy) {
  int16_t res = move_active_unit_with_feedback(dx, dy);
  if (res == 0) ++tr_spies.goto_moves;
  return res;
}

/* REAL ovl_07_unit_movement.c::execute_unit_movement (ovl_07_thunk_2142) */
void ovl_07_thunk_2142__far_1A1F_0142(int16_t unit_index, int16_t nx, int16_t ny) {
  execute_unit_movement(unit_index, nx, ny);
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
/* find_colony_at_coords_validated is now linked directly from real seg002.c! */

int16_t unit_order_status_message(uint8_t *key, int16_t mode) {
  tr_spies.last_status_mode = (int)mode;
  if (key == &route_loop_status_key || key == (g_dos_ds + 0x1476U)) {
    ++tr_spies.loop_warnings;
    return 0;
  }
  if (key == warehouse_full_key || key == (g_dos_ds + 0x1480U)) {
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

int16_t random_in_range(int16_t lo, int16_t hi) {
  extern int16_t ovl16_random_in_range(int16_t low, int16_t high);
  return ovl16_random_in_range(lo, hi);
}

int16_t get_nation_bit_flag(uint8_t nation, uint8_t bit_idx) {
  /* DOS checks the signed byte before nation validation and returns the mask,
   * not a normalized boolean. Index the packed record as bytes, as DOS does. */
  if ((int8_t)bit_idx < 0) return 1;
  if (nation >= 4U) return 0;
  const uint8_t *record = (const uint8_t *)&Nation[nation];
  return record[offsetof(struct Nation, father_flag_bytes) + (bit_idx >> 3)] &
         (1U << (bit_idx & 7U));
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
int16_t advance_turn_inner_18842(uint8_t *a, int16_t b) {
  extern uint8_t ovl06_intervention_announce_key[];
  if (a == ovl06_intervention_announce_key) {
    ++ovl_bridge_stats.foreign_interventions;
  }
  return unit_order_status_message(a, b);
}
void advance_turn_inner_18B9E(uint16_t a, uint32_t b) { (void)a; (void)b; }
void append_int_to_buf(uint8_t *b, int16_t v) { (void)b; (void)v; }
void append_route_colony_name(uint8_t *s) { (void)s; }
void append_unit_type_format(uint8_t *b, uint16_t id) { (void)b; (void)id; }
void assign_colonist_inner_18F5C(int16_t a, int16_t b, int16_t c, int16_t d) { (void)a; (void)b; (void)c; (void)d; }
int16_t call_chain_0062_020E(uint8_t id) { (void)id; return 0; }
void call_palette_update(uint16_t a) { (void)a; }
int16_t check_viewport_scroll(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; return 0; }
void copy_screen_to_vga(uint8_t a) { (void)a; }
void (*g_dos_sound_hook)(uint16_t sound_id) = NULL;
int16_t decode_sound_flags(uint16_t a) {
  if (g_dos_sound_hook) g_dos_sound_hook(a);
  return 0;
}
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
  crt_strcpy(g_dos_ds + 0x9820U, founding_dialog_name);
  return 0;
}
int16_t get_cursor_position(int16_t *x, int16_t *y) { if (x) *x = 0; if (y) *y = 0; return 0; }
uint32_t get_timer_count_indirect(void) { return 0; }
int16_t init_display_and_redraw(void) { return 0; }
int16_t keyboard_buffer_has_key(void) { return 0; }
void notify_flag_mirror(uint16_t c, int16_t a, int16_t b, int16_t m) { (void)c; (void)a; (void)b; (void)m; }
void notify_tile_event(int16_t id) { (void)id; }
void notify_tile_visitor(uint16_t c, int16_t n, int16_t x, int16_t y) { (void)c; (void)n; (void)x; (void)y; }
int16_t order_create_colony(int16_t n, int16_t x, int16_t y, int16_t u) {
  /* Delegates directly to REAL ovl_03.c::ovl03_found_colony()!
   * Sets up map owner nibble, invokes real founding (which grants free Town
   * Hall + Carpenter's House, assigns the founding unit to the best tile via
   * real seg002.c, detects coastal ocean harbor bit 0x40, and picks initial
   * construction), and syncs harness counters. */
  int16_t col;
  uint32_t tidx;

  if (check_bounds_2d((uint8_t)x, (uint8_t)y) == 0) return -1;
  if (check_tile_is_ocean((uint8_t)x, (uint8_t)y) != 0) return -1;
  if (get_indian_nation_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -1;
  if (get_european_at_tile((uint8_t)x, (uint8_t)y) >= 0) return -1;
  if (colony_count >= DOS_MAX_COLONIES) return -1;

  col = ovl03_found_colony(n, x, y, u);
  if (col < 0) return -1;

  /* Stamp European owner nibble in plane_c while keeping landmass region nibble */
  tidx = (uint32_t)y * tr_live_snap.map_w + (uint32_t)x;
  tr_live_snap.plane_c[tidx] =
    (uint8_t)(((uint8_t)n << 4) | (tr_live_snap.plane_c[tidx] & 0x0FU));

  /* Copy founding_dialog_name (set by ovl_08.c) if present */
  if (founding_dialog_name[0] != 0) {
    crt_strcpy(Colony[col].name, founding_dialog_name);
  }
  /* Starter lumber so new colonies can immediately hammer out Docks / Stockade */
  if (Colony[col].stock[CARGO_LUMBER] < 16) {
    Colony[col].stock[CARGO_LUMBER] = 16;
  }
  select_colony((uint8_t)col);
  order_count_colonies = (int16_t)colony_count;
  colony_array[col] = Colony[col];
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
/* ovl_07_thunk_21CA is routed to REAL ovl_07::create_offmap_unit() in ovl_full_bridge.c */
void ovl_16_thunk_26EC(int16_t a) { (void)a; }
void ovl_21_thunk_09BA(int16_t x, int16_t y, int16_t w, int16_t h, int16_t p) { (void)x; (void)y; (void)w; (void)h; (void)p; }
void ovl_23_thunk_0416(uint16_t a, uint8_t *b) { (void)a; (void)b; }
void ovl_23_thunk_0438(uint16_t a, uint16_t b) { (void)a; (void)b; }
int16_t ovl_23_thunk_0998(uint8_t *f, uint16_t v, uint8_t *s) { (void)f; (void)v; (void)s; return 0; }
void ovl_23_thunk_1AC8(uint16_t a, uint16_t b, uint16_t c) { (void)a; (void)b; (void)c; }
static int ovl24_name_nation = 0;
static int ovl24_name_cursor = -1;
static const char *ovl24_colony_names[4][12] = {
  { "Jamestown", "Plymouth", "Roanoke", "Barbados", "Penobscot", "Boston",
    "Baltimore", "Providence", "Hartford", "New Haven", "New York", "Albany" },
  { "Quebec", "Montreal", "Guadeloupe", "Cayenne", "St. Louis", "Martinique",
    "Port Royal", "Port-au-Prince", "Trois Rivieres", "New Orleans", "Fort Caroline", "Fort Detroit" },
  { "Isabella", "Santo Domingo", "San Salvador", "Veracruz", "Havana", "Trinidad",
    "San Juan", "Panama", "Cartagena", "St. Augustine", "Lima", "Buenos Aires" },
  { "New Amsterdam", "Fort Orange", "Fort Nassau", "New Holland", "St. Maarten", "Curacao",
    "Recife", "Bahia", "Paramaribo", "Pernambuco", "St. Eustatius", "Essequibo" }
};
uint8_t *ovl_24_thunk_191C(void) {
  static uint8_t z[2] = "";
  ++ovl24_name_cursor;
  return z;
}
uint8_t *ovl_24_thunk_191C__far_191F_091C(void) { return ovl_24_thunk_191C(); }
int16_t ovl_24_thunk_1928(uint8_t *a, uint8_t *b) {
  (void)a;
  ovl24_name_cursor = -1;
  ovl24_name_nation = 0;
  if (b) {
    if (b[0] == 'E') ovl24_name_nation = 0;
    else if (b[0] == 'F') ovl24_name_nation = 1;
    else if (b[0] == 'S') ovl24_name_nation = 2;
    else if (b[0] == 'D') ovl24_name_nation = 3;
  }
  return 0;
}
int16_t ovl_24_thunk_1928__far_191F_0928(uint8_t *a, uint8_t *b) { return ovl_24_thunk_1928(a, b); }
void ovl_24_thunk_1FB8__far_191F_0FB8(void) {}
uint8_t *ovl_24_thunk_1FC4__far_191F_0FC4(void) {
  static uint8_t buf[32];
  if (ovl24_name_cursor >= 0 && ovl24_name_cursor < 12) {
    snprintf((char *)buf, sizeof(buf), "%s", ovl24_colony_names[ovl24_name_nation][ovl24_name_cursor]);
  } else {
    snprintf((char *)buf, sizeof(buf), "Colony %d", ovl24_name_cursor + 1);
  }
  return buf;
}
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
int16_t seg001_lookup_native_context(int16_t x, int16_t y) {
  int16_t i;
  for (i = 0; i < (int16_t)tribe_count && i < DOS_MAX_TRIBES; ++i) {
    if (Tribe[i].x == (uint8_t)x && Tribe[i].y == (uint8_t)y) return i;
  }
  return -1;
}
void seg001_present_display_rect(int16_t a, int16_t b, int16_t c, int16_t d, int16_t e, int16_t f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
void seg001_tile_visitor_event_position(uint16_t a, uint16_t b, uint16_t c, int32_t d, int32_t e) { (void)a; (void)b; (void)c; (void)d; (void)e; }
int16_t select_music_for_state(void) { return 0; }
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
void turn_overlay_nation_turn_handler(int16_t n) {
  if (n >= 0 && n < 4) {
    ovl03_turn_nation = &ovl03_nation_turn_fields[n];
    ovl03_nation_selected = (uint16_t)n;
  }
}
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
/* Faithful seg001/seg002 nearest-native-village lookup (was misnamed
 * update_trade_tile_display in auto-stubs): finds the nearest native village
 * in `region` (if >=0), sets `current_tribe` & `nearest_colony_distance`, and
 * returns the village index or -1 if none found. */
int16_t update_trade_tile_display(uint8_t x, uint8_t y, uint8_t nation_filter, uint8_t region) {
  int16_t best = -1;
  int16_t best_dist = 999;
  uint16_t i;
  int16_t filt = (int16_t)(int8_t)nation_filter;
  int16_t reg = (int16_t)(int8_t)region;

  for (i = 0; i < tribe_count; ++i) {
    int16_t d;
    if (filt >= 0 && (int16_t)Tribe[i].nation != filt) continue;
    if (reg >= 0 && find_colony_at_tile(Tribe[i].x, Tribe[i].y) != reg) continue;
    d = seg001_calc_tile_distance((int16_t)x - (int16_t)Tribe[i].x,
                                  (int16_t)y - (int16_t)Tribe[i].y);
    if (d < best_dist) {
      best_dist = d;
      best = (int16_t)i;
    }
  }
  nearest_colony_distance = best_dist;
  if (best >= 0) {
    current_tribe = &Tribe[best];
    ovl08_current_tribe_bytes = (uint8_t *)&Tribe[best];
  } else {
    current_tribe = 0;
  }
  return best;
}

/* ============================================================================
 * 8. Public Fixture Builder API
 * ============================================================================ */
static void tr_bind_live_snap(void) {
  const uint8_t *ds = tr_live_snap.ds;
  uint16_t i, j;

  tr_zero(Unit, sizeof(struct Unit) * DOS_MAX_UNITS);
  tr_zero(Colony, sizeof(struct Colony) * DOS_MAX_COLONIES);
  tr_zero(Tribe, sizeof(struct Tribe) * DOS_MAX_TRIBES);
  tr_zero(colony_array, sizeof(colony_array));
  tr_zero(nation_array, sizeof(nation_array));
  tr_zero(Player, sizeof(struct Player) * 4U);
  dos_snapshot_hydrate_globals(&tr_live_snap);
  {
    uint32_t k;
    for (k = 0; k < 65536UL; ++k) g_dos_ds[k] = ds[k];
  }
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
    /* DS:0x5230 stride 14: +0 name_id, +4 move_budget, +5 def, +6 atk, +7 cap, +9 ham, +10 tool */
    uint32_t base = 0x5230UL + (uint32_t)i * 14UL;
    for (j = 0; j < 14; ++j) {
      seg001_unit_type_raw[i][j] = ds[base + 4UL + j];
    }
    UnitTypeProps[i].move_budget              = ds[base + 0x04U];
    UnitTypeProps[i].combat_defense_base      = ds[base + 0x05U];
    UnitTypeProps[i].combat_attack_base       = ds[base + 0x06U];
    UnitTypeProps[i].cargo_capacity           = ds[base + 0x07U];
    UnitTypeProps[i].construction_hammer_base = ds[base + 0x09U];
    UnitTypeProps[i].construction_tool_base   = ds[base + 0x0AU];

    ovl03_unit_types[i].name_index            = rd_u16_t(ds, base + 0x00U);
    ovl03_unit_types[i].refit_limit           = ds[base + 0x05U];

    route_hold_capacity[i * 14]             = ds[base + 0x07U];
    ovl18_unit_type_capacity_bytes[i * 14]  = ds[base + 0x07U];
    ovl08_unit_defense_table[i * 14]        = ds[base + 0x05U];
    ovl08_unit_attack_table[i * 14]         = ds[base + 0x06U];
  }

  /* Hydrate all 42 authentic BuildingRecord entries from DS:0x8F82 (stride 12) */
  for (i = 0; i < 42; ++i) {
    uint32_t boff = 0x8F82UL + (uint32_t)i * 12UL;
    BuildingRecord[i].name_resource_index  = rd_u16_t(ds, boff + 0x00U);
    BuildingRecord[i].unclassified_code_02 = (int8_t)ds[boff + 0x02U];
    BuildingRecord[i].prerequisite_flag    = (int8_t)ds[boff + 0x03U];
    BuildingRecord[i].next_flag            = (int8_t)ds[boff + 0x04U];
    BuildingRecord[i].cargo_map_index      = (int8_t)ds[boff + 0x06U];
    BuildingRecord[i].tool_cost_base       = (int8_t)ds[boff + 0x07U];
    BuildingRecord[i].minimum_population   = (int8_t)ds[boff + 0x08U];
    BuildingRecord[i].hammer_cost          = rd_u16_t(ds, boff + 0x0AU);
  }

  for (i = 0; i < 64; ++i) {
    route_cargo_weights[i] = ds[0x84BCU + i];
    seg002_ai_cargo_weights[i] = ds[0x84BCU + i];
    ovl03_turn_prices[i >> 4][i & 15U] = ds[0x84BCU + i];
  }
  /* Hydrate seg002 colony production & profession lookup tables from DS */
  for (i = 0; i < 20; ++i) profession_cargo_map[i] = (int8_t)ds[0x02A2U + i];
  for (i = 0; i < 9;  ++i) occupation_building_chain_slot[i] = (int8_t)ds[0x02B6U + i];
  for (i = 0; i < 19; ++i) signed_lookup_02ca[i] = (int8_t)ds[0x02CAU + i];
  for (i = 0; i < 19; ++i) building_type_table[i] = (int8_t)ds[0x02F4U + i];
  for (i = 0; i < 25; ++i) player_status_table[i] = (int8_t)ds[0x02F5U + i];
  for (i = 0; i < 24; ++i) player_status_table2[i] = (int8_t)ds[0x030EU + i];
  for (i = 0; i < 5;  ++i) colony_work_slot_count_by_tier[i] = ds[0x0329U + i];
  for (i = 0; i < 16; ++i) cargo_building_map[i] = (int8_t)ds[0x8E82U + i];
  for (i = 0; i < 16; ++i) building_cargo_map[i] = (int8_t)ds[0x8E92U + i];
  for (i = 0; i < 29 * 16; ++i) {
    seg002_terrain_penalty_table[i] = ds[0x2F7AU + i];
    seg002_terrain_prod_table[i] = ds[0x2F7BU + i];
  }
  for (i = 0; i < 24; ++i) {
    uint32_t base = 0x5230UL + (uint32_t)i * 14UL;
    seg002_unit_type_records[i].move_budget              = ds[base + 0x04U];
    seg002_unit_type_records[i].combat_defense_base      = ds[base + 0x05U];
    seg002_unit_type_records[i].combat_attack_base       = ds[base + 0x06U];
    seg002_unit_type_records[i].cargo_capacity           = ds[base + 0x07U];
    seg002_unit_type_records[i].construction_hammer_base = ds[base + 0x09U];
    seg002_unit_type_records[i].construction_tool_base   = ds[base + 0x0AU];
  }
  seg002_trade_active_nation_word = (int16_t)active_nation;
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
  for (i = 0; i < 8 * 78; ++i) {
    colony_ship_type[i] = ds[0x5AD8UL + (uint32_t)i];
  }

  tr_zero(ovl18_trade_routes, sizeof(ovl18_trade_routes));
  trade_route_count = 0;
  ovl18_selected_route = 0;
  ovl18_selected_stop = 0;
  tr_sync_route_ptrs();

  tr_zero(ovl08_nation_tax_rate, sizeof(ovl08_nation_tax_rate));
  tr_zero(ovl08_nation_tax_total, sizeof(ovl08_nation_tax_total));
  tr_zero(ovl08_nation_revenue_total, sizeof(ovl08_nation_revenue_total));
  tr_zero(ovl08_nation_treasury_total, sizeof(ovl08_nation_treasury_total));
  tr_zero(ovl08_departure_x_by_offset, sizeof(ovl08_departure_x_by_offset));
  tr_zero(ovl08_departure_y_by_offset, sizeof(ovl08_departure_y_by_offset));
  tr_zero(founding_turn_by_offset, sizeof(founding_turn_by_offset));
  tr_zero(seg001_colony_flag_low_table, sizeof(seg001_colony_flag_low_table));
  tr_zero(seg001_colony_flag_high_table, sizeof(seg001_colony_flag_high_table));
  tr_zero(seg001_table_2d_words, sizeof(seg001_table_2d_words));
  tr_zero(seg001_cargo_price_accum, sizeof(seg001_cargo_price_accum));
  tr_zero(seg001_nation_price_state_buf, sizeof(seg001_nation_price_state_buf));
  tr_zero(seg001_nation_unit_counts, sizeof(seg001_nation_unit_counts));
  tr_zero(census_owned_units, sizeof(census_owned_units));
  tr_zero(census_land_defense, sizeof(census_land_defense));
  tr_zero(ovl08_native_defense, sizeof(ovl08_native_defense));
  tr_zero(census_region_land_defense, sizeof(census_region_land_defense));
  tr_zero(ovl08_native_region_defense, sizeof(ovl08_native_region_defense));
  tr_zero(census_unit_type_counts, sizeof(census_unit_type_counts));
  tr_zero(census_owned_colonies, sizeof(census_owned_colonies));
  tr_zero(census_unarmed_units, sizeof(census_unarmed_units));
  tr_zero(census_colony_population_clamped, sizeof(census_colony_population_clamped));
  tr_zero(census_colonist_count, sizeof(census_colonist_count));
  tr_zero(census_ship_capacity, sizeof(census_ship_capacity));
  tr_zero(census_ship_count, sizeof(census_ship_count));
  tr_zero(census_total_attack_words, sizeof(census_total_attack_words));
  tr_zero(census_armed_ship_count, sizeof(census_armed_ship_count));
  tr_zero(census_active_attack_strength, sizeof(census_active_attack_strength));
  tr_zero(ovl08_profession_counts, sizeof(ovl08_profession_counts));
  tr_zero(census_avg_colony_population, sizeof(census_avg_colony_population));
  tr_zero(census_transit_ship_count, sizeof(census_transit_ship_count));
  tr_zero(census_europe_land_count, sizeof(census_europe_land_count));
  tr_zero(census_region_tile_counts, sizeof(census_region_tile_counts));
  tr_zero(ovl08_native_region_villages, sizeof(ovl08_native_region_villages));
  tr_zero(census_region_owned_units, sizeof(census_region_owned_units));
  tr_zero(census_region_owned_colonies, sizeof(census_region_owned_colonies));
  tr_zero(census_region_colonists, sizeof(census_region_colonists));
  tr_zero(census_region_land_attack, sizeof(census_region_land_attack));
  tr_zero(census_region_active_attack, sizeof(census_region_active_attack));
  tr_zero(census_region_flags, sizeof(census_region_flags));
  tr_zero(ovl08_native_population, sizeof(ovl08_native_population));
  tr_zero(ovl08_native_village_count, sizeof(ovl08_native_village_count));
  tr_zero(ovl08_unit_home_colony_by_offset, sizeof(ovl08_unit_home_colony_by_offset));
  tr_zero(ovl08_unit_aux14_by_offset, sizeof(ovl08_unit_aux14_by_offset));
  tr_zero(ovl08_goto_field15_by_offset, sizeof(ovl08_goto_field15_by_offset));
  tr_zero(ovl08_goto_field16_by_offset, sizeof(ovl08_goto_field16_by_offset));
  tr_zero(ovl08_unit_ai_role_by_offset, sizeof(ovl08_unit_ai_role_by_offset));
  ovl24_name_nation = 0;
  ovl24_name_cursor = -1;
  seg001_trade_selected_value = 0;
  seg001_combat_native_context = 0;
  seg001_combat_target_colony = -1;
  travel_focus_pending = 0;
  travel_focus_unit = -1;
  order_word_83a6 = 1;
  census_no_colony_regions = 0;
  census_threat1_population = 0;
  census_threat2_population = 0;
  census_threat1_colonies = 0;
  census_threat2_colonies = 0;
  tr_zero(Nation, sizeof(struct Nation) * 4U);
  tr_zero(ovl03_nation_turn_fields, sizeof(ovl03_nation_turn_fields));
  tr_zero(ovl03_nation_unit_counts, sizeof(ovl03_nation_unit_counts));
  tr_zero(ovl03_skill_training_flags, sizeof(ovl03_skill_training_flags));
  tr_zero(seg002_nation_power_rank, sizeof(seg002_nation_power_rank));
  tr_zero(seg002_nation_aggression_a, sizeof(seg002_nation_aggression_a));
  tr_zero(seg002_nation_aggression_b, sizeof(seg002_nation_aggression_b));
  tr_zero(seg002_nation_diplomacy_a, sizeof(seg002_nation_diplomacy_a));
  tr_zero(seg002_nation_diplomacy_b, sizeof(seg002_nation_diplomacy_b));
  tr_zero(seg002_wagon_train_count_by_nation, sizeof(seg002_wagon_train_count_by_nation));
  tr_zero(wagon_train_limit_by_nation, sizeof(wagon_train_limit_by_nation));
  ovl03_turn_nation = &ovl03_nation_turn_fields[active_nation & 3U];
  ovl03_nation_selected = (uint16_t)(active_nation & 3U);
  ovl03_viewer_nation = (uint16_t)(active_nation & 3U);
  ovl03_endgame_active = 1;
  ovl03_independence_pending = 0;
  ovl03_independence_year = 0;
  ovl03_last_building = -1;
  ovl03_notice_seen = 0;
  game_options_low = 0;
  ovl03_king_nation_byte = 2;
  ovl03_independence_stat_a = 0;
  ovl03_independence_stat_b = 0;
  ovl03_independence_stat_c = 0;
  tile_bonus_cache_valid = 0;
  tr_zero(tile_bonus_cache, sizeof(tile_bonus_cache));
  tr_zero(tile_owner_grid_a, sizeof(tile_owner_grid_a));
  tr_zero(tile_owner_grid_b, sizeof(tile_owner_grid_b));
  tr_zero(&seg002_colony_row_storage, sizeof(seg002_colony_row_storage));
  nibble_table_base = 0;
  current_colony = &Colony[0];
  current_colony_id = 0;
  current_colony_flag_id = 0;
  ovl08_current_colony_row = 0;
  ovl08_current_tribe_bytes = 0;
  display_lookup_primary_index = (int16_t)(active_nation & 3U);
  display_lookup_secondary_index = 2;
  ovl04_shim_reset(ds);
  ovl_full_bridge_init(&tr_live_snap);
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
  select_europe_nation((int16_t)nation);
  ovl03_viewer_nation = (uint16_t)nation;
  ovl03_nation_selected = (uint16_t)(nation & 3U);
  ovl03_turn_nation = &ovl03_nation_turn_fields[nation & 3U];
  display_lookup_primary_index = (int16_t)(nation & 3U);
}

void tr_set_player_control(uint8_t nation, uint8_t control) {
  if (nation < 4) {
    Player[nation].control = control;
    player_array[nation].control = control;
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
    ovl03_turn_prices[nation][cargo] = price;
    cargo_price_bytes[nation][cargo] = price;
    Nation[nation].market_price[cargo] = (int8_t)price;
    ovl04_shim_set_price(nation, cargo, price);
  }
}

void tr_set_boycott(uint8_t nation, int16_t cargo, int boycotted) {
  ovl04_shim_set_boycott(nation, cargo, boycotted);
}

void tr_select_europe_nation(uint8_t nation) {
  select_europe_nation((int16_t)nation);
}

void tr_set_nation_treasury(uint8_t nation, int32_t gold) {
  if (nation < 4) {
    Nation[nation].gold = gold;
    ovl08_nation_treasury_total[(nation * 0x13C) / 4] = gold;
    ovl03_nation_turn_fields[nation].gold = gold;
    ovl04_shim_set_treasury(nation, gold);
  }
}

int32_t tr_get_nation_treasury(uint8_t nation) {
  if (nation >= 4) return 0;
  return Nation[nation].gold;
}

void tr_set_nation_tax_rate(uint8_t nation, uint8_t tax_pct) {
  if (nation < 4) {
    Nation[nation].tax_rate = (int8_t)tax_pct;
    ovl08_nation_tax_rate[nation * 0x13C] = tax_pct;
    ovl03_nation_turn_fields[nation].tax_rate = (int8_t)tax_pct;
    ovl04_shim_set_tax_rate(nation, tax_pct);
  }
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
    link_unit_at_tile(u, x, y);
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
    distribute_cargo_to_unit(unit_idx, (uint8_t)cargo, (uint8_t)chunk);
    amount = (int16_t)(amount - chunk);
  }
}

int16_t tr_unit_cargo_total(int16_t unit_idx, int16_t cargo) {
  int16_t total = 0;
  int16_t slot;
  for (slot = 0; slot < (int16_t)Unit[unit_idx].holds_occupied; ++slot) {
    if (get_sorted_pos(unit_idx, (uint8_t)slot) == cargo) {
      total = (int16_t)(total + (int16_t)get_nibble(unit_idx, (uint8_t)slot));
    }
  }
  return total;
}

int16_t tr_unit_total_all_cargo(int16_t unit_idx) {
  int16_t total = 0;
  int16_t slot;
  for (slot = 0; slot < (int16_t)Unit[unit_idx].holds_occupied; ++slot) {
    total = (int16_t)(total + (int16_t)get_nibble(unit_idx, (uint8_t)slot));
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
  ovl18_selected_route = (struct Ovl18TradeRouteRecord *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E16), CASM_DS_U16(0x9E14));
  stop_idx = (int16_t)ovl18_selected_route->stop_count;
  if (stop_idx >= 4) return -1;

  select_trade_route_stop(stop_idx);
  ovl18_selected_stop = (struct Ovl18TradeRouteStop *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E1A), CASM_DS_U16(0x9E18));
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
  set_unit_field15_lo(unit_idx, (uint8_t)route_idx);
  set_unit_field15_hi(unit_idx, (uint8_t)stop_idx);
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
  int16_t start_stop = get_unit_field15_hi(unit_idx);
  int step;
  active_unit = unit_idx;
  for (step = 0; step < max_steps; ++step) {
    Unit[unit_idx].moves_spent = 0; /* Fresh turn movement budget for real ovl_07/ovl_19! */
    advance_trade_route(unit_idx, (step == 0) ? 1 : 0);
    if (get_unit_field15_hi(unit_idx) != start_stop) {
      return step + 1;
    }
  }
  return -1;
}

uint8_t tr_census_owned_units(uint8_t nation) { return g_dos_ds[0x8CFCU + (nation & 3U)]; }
uint8_t tr_census_owned_colonies(uint8_t nation) { return census_owned_colonies[nation & 3U]; }
uint8_t tr_census_ship_count(uint8_t nation) { return census_ship_count[nation & 3U]; }
uint8_t tr_census_ship_capacity(uint8_t nation) { return census_ship_capacity[nation & 3U]; }
