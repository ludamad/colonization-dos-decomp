/* Resident segment 2 (seg002, CS 0x05EB, image offsets 0x06286..0x09797)
 * of VICEROY.EXE (Sid Meier's Colonization, 1994, MicroProse).
 *
 * True single-source C99: compiled directly by CASM v2 into byte-identical
 * VICEROY.EXE AND by 64-bit Clang (-std=c99) for native/test targets. */

#ifndef __CASM__
#include "../overlays/portable_casm.h"
#include "../overlays/overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/col_patches.h"
#ifndef __CASM__
#include "../defs/ds_accessors.h"
#endif

#ifdef __CASM__

/* @casm-mem addr=0x8F86 type=int8[] */
extern int8_t follow_chain_12stride_link_bytes[];
/* @casm-stub addr=0x004B:0x01E8 cc=far-caller */
extern void append_treasury_value(uint8_t far *buffer, uint32_t treasury);
/* @casm-stub addr=0x0009:0x01FC cc=far-caller */
extern void print_treasury_value(uint32_t treasury);
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t player_control_table[];
/* @casm-mem addr=0x8D4C */
extern int16_t trade_selected_value;
/* @casm-mem addr=0x5394 */
extern int16_t trade_active_nation_word;
/* @casm-mem addr=0x8D4E */
extern uint8_t *trade_native_nation_ptr;
/* @casm-stub addr=0x181F:0x0D84 */
extern void trade_overlay_update_tile_display(int16_t x, int16_t y, int16_t flags, int16_t colony);
/* @casm-stub addr=0x181F:0x0D78 */
extern int16_t trade_overlay_compute_amount(int16_t value, int16_t nation, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0D6C */
extern void trade_overlay_apply_credit(int16_t resource, int16_t nation, int16_t credit, int16_t mode);
/* @casm-stub addr=0x0427:0x004A reg-args=ax */
extern int16_t get_next_colony_index_ax(int16_t colony_index);
/* @casm-mem addr=0x5D46 type=uint8[8080] */
extern uint8_t colony_x_bytes[8080];
/* @casm-mem addr=0x5D47 type=uint8[8080] */
extern uint8_t colony_y_bytes[8080];
/* @casm-mem addr=0x0350 type=uint8[16] */
extern uint8_t colony_missing_error_key[16];
/* @casm-stub addr=0x181F:0x03FE reg-args=bx */
extern void report_colony_missing_error(uint8_t *key);
/* @casm-mem addr=0x8E5A type=uint8[40] */
extern uint8_t unit_prod_table_bytes[40];
/* @casm-struct size=112 */
struct PackedColonyState {
  /* @casm-field offset=0x1F size=1 */
  int8_t population;
  /* @casm-field offset=0x60 size=16 */
  uint8_t packed[16];
};
/* @casm-mem addr=0x8542 type=PackedColonyState* */
extern struct PackedColonyState *packed_colony_state;
/* @casm-struct size=14 base=0x5232 */
struct UnitTypeProdCode {
  /* @casm-field offset=0x00 size=1 */
  uint8_t production_code;
};
/* @casm-mem addr=0x3146 type=uint8[8400] */
extern uint8_t consume_unit_type_bytes[8400];
/* @casm-stub addr=0x012B:0x0002 reg-args=ax */
extern int16_t indoor_production_code(int16_t profession);
/* @casm-mem addr=0x0348 */
extern uint16_t colony_dissolved_flag;
/* @casm-mem addr=0x035C */
extern uint16_t recruitment_gate_flag;
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t assign_unit_type[];
/* @casm-mem addr=0x314C type=uint8[] */
extern uint8_t assign_unit_order[];
/* @casm-mem addr=0x3159 type=uint8[] */
extern uint8_t assign_unit_tools[];
/* @casm-mem addr=0x315B type=int8[] */
extern int8_t assign_unit_prof[];
/* @casm-stub addr=0x0427:0x0824 cc=far-caller */
extern void update_recruited_unit_location(int16_t unit_index);
/* @casm-stub addr=0x0427:0x155E cc=far-caller */
extern void assign_refresh_unit_budget(int16_t unit_index);
/* @casm-stub addr=0x06F18 */
extern int16_t assign_colonist_to_slot_recurse(int16_t colonist_slot, int16_t building_type);
/* @casm-mem addr=0x917A */
extern uint16_t colony_tile_seed;
/* @casm-mem addr=0x8D80 */
extern uint32_t colony_tile_seed_base;
/* @casm-stub addr=0x09EF:0x002C cc=far-caller */
extern void seed_random_tile(uint16_t seed);
/* @casm-stub addr=0x09EF:0x001A cc=far-caller */
extern void map_tile_lookup_32(uint32_t offset);
/* @casm-mem addr=0x8F85 type=int8[] */
extern int8_t follow_chain_to_end_link_bytes[];
/* @casm-stub addr=0x0735A cc=far-caller */
extern int16_t alive_group_check(int16_t group);
/* @casm-mem addr=0x2F7B type=uint8[] */
extern uint8_t cfp_prod_table[];
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t cfp_player_ctrl[];
/* @casm-stub addr=0x037F:0x010E */
extern int16_t get_tile_data(int16_t col, int16_t row);
/* @casm-stub addr=0x03E4:0x000E */
extern int16_t get_terrain_type_index(int16_t tile_byte);
/* @casm-stub addr=0x037F:0x0142 */
extern int16_t get_tile_flags(int16_t col, int16_t row);
/* @casm-stub addr=0x0981:0x0000 */
extern int16_t cargo_score_father_flag(int16_t nation, int16_t father_id);
/* @casm-mem addr=0x2F7B type=uint8[512] */
extern uint8_t biome_production_table[512];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t atfc_unit_type[];
/* @casm-mem addr=0x3147 type=uint8[] */
extern uint8_t atfc_unit_owner[];
/* @casm-mem addr=0x314C type=uint8[] */
extern uint8_t atfc_unit_order[];
/* @casm-mem addr=0x5236 type=uint8[] */
extern uint8_t atfc_type_attack[];
/* @casm-mem addr=0x543F type=uint8[] */
extern uint8_t atfc_player_ctrl[];
/* @casm-mem addr=0x54EC type=uint8[] */
extern uint8_t atfc_tribe_x[];
/* @casm-mem addr=0x54ED type=uint8[] */
extern uint8_t atfc_tribe_y[];
/* @casm-mem addr=0x5D46 type=uint8[] */
extern uint8_t atfc_colony_x[];
/* @casm-mem addr=0x5D47 type=uint8[] */
extern uint8_t atfc_colony_y[];
/* @casm-mem addr=0x5DB6 type=int8[] */
extern int8_t atfc_colony_tiles[];
/* @casm-mem addr=0x3150 type=uint8[] */
extern uint8_t sorted_counts[];
/* @casm-mem addr=0x3151 type=uint8[] */
extern uint8_t sorted_nibbles[];
/* @casm-mem addr=0x3154 type=uint8[] */
extern uint8_t nibble_metadata_bytes[];
/* @casm-mem addr=0x3151 type=uint8[8400] */
extern uint8_t unit_cargo_nibbles[8400];
/* @casm-mem addr=0x3150 type=uint8[] */
extern uint8_t cargo_count_bytes[];
/* @casm-mem addr=0x3146 type=uint8[] */
extern uint8_t cargo_unit_type_bytes[];
/* @casm-mem addr=0x5237 type=uint8[] */
extern uint8_t cargo_unit_max_holds[];
/* @casm-struct size=14 base=0x5230 */
struct UnitTypeNameRecord {
  /* @casm-field offset=0x00 size=2 */
  uint16_t name_resource_index;
};
/* @casm-mem addr=0x2DFA */
extern uint16_t default_construction_name_id;

#else /* Host 64-bit C99 */

struct PackedColonyState {
  uint8_t pad_00[0x1F];
  int8_t population;
  uint8_t pad_20[0x60 - 0x20];
  uint8_t packed[16];
};
struct UnitTypeProdCode {
  uint8_t production_code;
};
struct UnitTypeNameRecord {
  uint16_t name_resource_index;
};

#define follow_chain_12stride_link_bytes ((int8_t *)casm_ds_u8_ptr(0x8F86))
#define player_control_table (((uint8_t *)(void *)Player) + 0x31)
#define trade_selected_value CASM_DS_I16(0x8D4C)
#define trade_active_nation_word CASM_DS_I16(0x5394)
#define trade_native_nation_ptr casm_ds_u8_ptr(0x8D4E)
#define colony_x_bytes (((uint8_t *)(void *)Colony) + 0x0)
#define colony_y_bytes (((uint8_t *)(void *)Colony) + 0x1)
#define colony_missing_error_key casm_ds_u8_ptr(0x0350)
#define unit_prod_table_bytes casm_ds_u8_ptr(0x8E5A)
#define packed_colony_state ((struct PackedColonyState *)(void *)current_colony)
#define consume_unit_type_bytes (((uint8_t *)(void *)Unit) + 0x2)
#define colony_dissolved_flag CASM_DS_U16(0x0348)
#define recruitment_gate_flag CASM_DS_U16(0x035C)
#define assign_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define assign_unit_order (((uint8_t *)(void *)Unit) + 0x8)
#define assign_unit_tools (((uint8_t *)(void *)Unit) + 0x15)
#define assign_unit_prof (((int8_t *)(void *)Unit) + 0x17)
#define colony_tile_seed CASM_DS_U16(0x917A)
#define colony_tile_seed_base CASM_DS_U32(0x8D80)
#define follow_chain_to_end_link_bytes ((int8_t *)casm_ds_u8_ptr(0x8F85))
#define cfp_prod_table casm_ds_u8_ptr(0x2F7B)
#define cfp_player_ctrl (((uint8_t *)(void *)Player) + 0x31)
#define biome_production_table casm_ds_u8_ptr(0x2F7B)
#define atfc_unit_type (((uint8_t *)(void *)Unit) + 0x2)
#define atfc_unit_owner (((uint8_t *)(void *)Unit) + 0x3)
#define atfc_unit_order (((uint8_t *)(void *)Unit) + 0x8)
#define atfc_type_attack casm_ds_u8_ptr(0x5236)
#define atfc_player_ctrl (((uint8_t *)(void *)Player) + 0x31)
#define atfc_tribe_x (((uint8_t *)(void *)Tribe) + 0x0)
#define atfc_tribe_y (((uint8_t *)(void *)Tribe) + 0x1)
#define atfc_colony_x (((uint8_t *)(void *)Colony) + 0x0)
#define atfc_colony_y (((uint8_t *)(void *)Colony) + 0x1)
#define atfc_colony_tiles (((int8_t *)(void *)Colony) + 0x70)
#define sorted_counts (((uint8_t *)(void *)Unit) + 0xc)
#define sorted_nibbles (((uint8_t *)(void *)Unit) + 0xd)
#define nibble_metadata_bytes (((uint8_t *)(void *)Unit) + 0x10)
#define unit_cargo_nibbles (((uint8_t *)(void *)Unit) + 0xd)
#define cargo_count_bytes (((uint8_t *)(void *)Unit) + 0xc)
#define cargo_unit_type_bytes (((uint8_t *)(void *)Unit) + 0x2)
#define cargo_unit_max_holds casm_ds_u8_ptr(0x5237)
#define default_construction_name_id CASM_DS_U16(0x2DFA)

struct Seg002ColonyRow {
  uint8_t reserved_00[5];
  uint8_t trade_count;
};
#define seg002_colony_dissolved_flag CASM_DS_U16(0x0348)
#define seg002_worker_assignment_scan_active CASM_DS_U8(0x034D)
#define seg002_recruitment_gate_flag CASM_DS_U16(0x035C)
#define seg002_assignment_food_gate CASM_DS_U16(0x035E)
#define seg002_terrain_penalty_table casm_ds_u8_ptr(0x2F7A)
#define seg002_terrain_prod_table casm_ds_u8_ptr(0x2F7B)
#define seg002_trade_active_nation_word CASM_DS_I16(0x5394)
#define seg002_ai_cargo_weights casm_ds_u8_ptr(0x84BC)
#define seg002_trade_selected_value CASM_DS_I16(0x8D4C)
#define seg002_current_colony_row ((struct Seg002ColonyRow *)(void *)casm_ds_u8_ptr(CASM_DS_U16(0x8D4E)))
#define seg002_nation_power_rank casm_ds_u8_ptr(0x917C)
#define seg002_nation_aggression_a casm_ds_u8_ptr(0x9180)
#define seg002_nation_aggression_b casm_ds_u8_ptr(0x9184)
#define seg002_nation_diplomacy_a casm_ds_u8_ptr(0x918C)
#define seg002_nation_diplomacy_b casm_ds_u8_ptr(0x91CC)
#define seg002_wagon_train_count_by_nation casm_ds_u8_ptr(0x9258)
#define UnitTypeProdCode ((struct UnitTypeProdCode *)(void *)casm_ds_u8_ptr(0x5232))
#define UnitTypeNameRecord ((struct UnitTypeNameRecord *)(void *)casm_ds_u8_ptr(0x5230))

extern int16_t get_nation_unit_type_simple(int16_t occupation);
extern int16_t seg002_indoor_production_code(int16_t profession);
extern int16_t seg002_map_tile_lookup(uint32_t map_offset);
extern void seg002_report_error(const uint8_t *message);
#define indoor_production_code(p) seg002_indoor_production_code(p)
#define map_tile_lookup_32(off) seg002_map_tile_lookup(off)
#define report_colony_missing_error(msg) seg002_report_error(msg)
#define worker_assignment_scan_active CASM_DS_U8(0x034D)
#define init_colony_iteration_xy(x, y) init_colony_iteration((x), (y))
#define alive_group_check(g) follow_chain_to_end(g)
#define get_next_colony_index_ax(idx) get_unit_next_link(idx)
#define append_treasury_value(a, b) (void)0
#define print_treasury_value(a) (void)0
#define trade_overlay_update_tile_display(a, b, c, d) update_trade_tile_display((a), (b), (c), (d))
#define trade_overlay_compute_amount(a, b, c, d) ovl_11_thunk_0D78((a), (b), (c), (d))
#define trade_overlay_apply_credit(a, b, c, d) ovl_11_thunk_0D6C((a), (b), (c), (d))
#define assign_colonist_to_slot_recurse(x, y) assign_colonist_to_slot((x), (y))
#define assign_colonist_to_tile(r, c, v) process_trade_at_colony((r), (c), (v))
#define cargo_score_father_flag(n, f) get_nation_bit_flag((n), (f))

int16_t count_chain_links(int16_t start, int16_t index);
int16_t follow_chain_12stride(int16_t index);
int16_t find_chain_tail(int16_t index);
int16_t get_max_production_tier(void);
int16_t get_tier_step_size(void);
int16_t is_entity_at_tile(int16_t x, int16_t y);
uint32_t get_colony_treasury(int16_t colony_index);
static int16_t seg002_update_nation_treasury_impl(int16_t colony_index, int32_t amount);
static int16_t seg002_colony_field_set_negated_impl(int16_t colony_id, int32_t amount);
void call_chain_63F4_01E8(int16_t a, uint8_t *buffer);
void call_chain_63F4_01FC(int16_t a);
int16_t find_colony_at_coords(int16_t x, int16_t y);
int16_t get_colony_tile_terrain_flag(int16_t x, int16_t y);
int16_t set_colony_tile_terrain(int16_t x, int16_t y, int16_t value);
int8_t get_colony_field_70(int16_t x, int16_t y);
void process_trade_at_colony(int16_t rel_col, int16_t rel_row, int16_t cargo_assign);
int16_t colony_owner_is_alive(int16_t colony_index);
int16_t get_colony_owner_status(int16_t unit_index);
int16_t get_player_status(int16_t player_index);
int16_t find_nth_alive_colony_owner(int16_t target_rank);
int16_t find_colony_by_player_rank(int16_t target_rank);
int16_t get_difficulty_multiplier(void);
int16_t find_colony_at_coords_validated(int16_t x, int16_t y);
int16_t get_building_type(int16_t slot_index);
int16_t init_cargo_tracking(int16_t cargo_index, int16_t production, int16_t capacity, int16_t current_stock);
int16_t update_cargo_tracking(int16_t cargo_index, int16_t capacity);
int16_t adjust_cargo_for_building(int16_t cargo_index, int16_t building_type);
int16_t check_resource_over_limit(int16_t resource_index);
int16_t get_state_nibble(int16_t index);
int16_t copy_tile_assignments_forward(int16_t slot);
int16_t fill_production_slots(int16_t *table_ptr, enum WorkerAssignment assignment_slot);
int16_t get_colony_status_at_rank(int16_t rank);
int16_t get_player_field_40(int16_t player_index);
int16_t set_player_field_40(int16_t player_index, int16_t value);
int16_t get_state_nibble_tier(int16_t index);
int16_t consume_food_for_unit(int16_t colonist_slot);
int16_t get_player_category(int16_t player_index, int16_t value);
int16_t assign_colonist_to_slot(int16_t colonist_slot, int16_t building_type);
int16_t count_colonists_by_occupation(int16_t occupation_type);
int16_t count_colonists_by_profession(int16_t profession_type);
int16_t count_active_professionals(void);
int16_t find_nth_colonist_by_occupation(int16_t occupation_type, int16_t n);
int16_t get_colony_random_tile(void);
int16_t follow_chain_to_end(int16_t start_index);
int16_t get_byte_02CA(int16_t index);
int16_t get_colonist_cargo_type(int16_t slot);
int16_t find_colonist_by_cargo(int16_t slot);
int16_t count_colonies_with_alive_owners(int16_t colony_group);
int16_t get_colonist_chain_depth(int16_t slot_index);
int16_t get_colony_slot_limits(int16_t *out_soft, int16_t *out_hard);
static int16_t seg002_find_tile_by_cargo_type_impl(int16_t cargo, int16_t *out_row, int16_t *out_col);
int16_t clear_tile_for_cargo(int16_t cargo);
int16_t get_field_slot_cargo(int16_t col, int16_t row, int16_t *out_cargo_ptr);
int16_t count_units_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof);
int16_t is_tile_improvement_flag_set(int16_t col, int16_t row, uint8_t flag_mask);
int16_t count_tile_improvement_flags(int16_t col, int16_t row, int16_t flag_mask);
int16_t get_terrain_production_bonus(enum SpecialResource resource_type, enum FieldOccupation occupation);
int16_t compute_field_production(int16_t col, int16_t row, int16_t *out_cargo_ptr, int16_t flag);
int16_t seg002_calc_cargo_production_score_ptr(int16_t rank, int16_t *out_category);
int16_t calc_ai_colony_resource_plan(void);
int16_t analyze_tile_for_colony(int16_t rel_col, int16_t rel_row);
int16_t build_tile_bonus_cache(void);
int16_t update_colony_tile_owners(void);
int16_t clear_colony_entity_grid(void);
int16_t count_scored_units_at_colony(void);
int16_t find_nth_unit_at_colony(int16_t rank);
int16_t get_sorted_pos(int16_t colony_index, int16_t base_ptr);
uint16_t get_nibble(int16_t colony_index, int16_t base_ptr);
void set_nibble(int16_t colony_index, int16_t base_ptr, int16_t val);
int16_t set_nibble_pair(int16_t colony_index, int16_t idx, int16_t val);
int16_t distribute_cargo_to_unit(int16_t unit_idx, int16_t cargo_type, int16_t amount);
int16_t sorted_list_reindex(int16_t colony_index, int16_t base_ptr);
int16_t calc_colony_slot_score(int16_t colony_index, int16_t sorted_pos, int16_t *out_score_ptr);
int16_t find_scored_unit_by_id(int16_t unit_idx, int16_t target_id);
int16_t classify_unit_type(int16_t construction_id, int16_t *out_index_ptr);
uint8_t far *get_unit_name_ptr(int16_t construction_id);
int16_t get_unit_cost_and_moves(int16_t construction_id, int16_t *out_tools);
int16_t check_can_produce(enum WorkerAssignment assignment_slot);
int16_t transfer_cargo_to_unit(int16_t unit_idx, int16_t cargo_type, int16_t max_amount);
int16_t receive_cargo_from_unit(int16_t unit_idx, int16_t cargo_type);
int16_t count_available_unit_types(void);

static int16_t seg002_get_profession_surplus_ptr(int16_t profession_index, int16_t *out_unit_prod);

int16_t colony_census(void) {
    int16_t cursor;

    census_alive_count = 0;
    census_flag_b = 0;
    census_flag_c = 0;

    cursor = init_colony_iteration(current_colony->x, current_colony->y);
    colony_iteration_cursor = (uint16_t)cursor;

    while (cursor >= 0) {
        uint8_t unit_type;

        if (colony_owner_is_alive(cursor) != 0) {
            ++census_alive_count;
        }
        unit_type = Unit[cursor].type;
        if (UnitTypeProps[unit_type].cargo_capacity == 0) {
            ++census_flag_c;
        }
        ++census_flag_b;
        cursor = get_unit_next_link(cursor);
    }

    if ((int16_t)census_alive_count > 50) {
        census_alive_count = 50;
    }
    if ((int16_t)census_flag_c != 0 && (int16_t)census_threshold >= (int16_t)census_flag_c) {
        census_threshold = 0;
    }
    return 0;
}
static int16_t seg002_get_profession_surplus_ptr(int16_t profession_index, int16_t *out_unit_prod) {
    int16_t surplus = (int16_t)(prod_delta_table[profession_index] - cap_table[profession_index]);
    int16_t cargo = (int16_t)profession_cargo_map[profession_index];

    if (cargo >= 0) {
        surplus = (int16_t)(surplus - unit_prod_table[cargo]);
        if (out_unit_prod != NULL) {
            *out_unit_prod = unit_prod_table[cargo];
        }
    }
    return surplus;
}
int16_t get_profession_surplus(int16_t profession_index, int16_t out_unit_prod_unused) {
    (void)out_unit_prod_unused;
    return seg002_get_profession_surplus_ptr((int16_t)(int8_t)profession_index, NULL);
}
int16_t set_state_nibble(int16_t index, int16_t value) {
    int16_t idx = (int16_t)(int8_t)index;
    int16_t clipped = (int16_t)value;
    uint8_t mask = 0xF0u;
    int16_t packed_idx;

    if (current_colony == NULL || idx < 0 || (int16_t)current_colony->population <= idx) {
        return 0;
    }

    if (clipped > 15) {
        clipped = 15;
    }
    if ((idx & 1) != 0) {
        mask = 0x0Fu;
        clipped <<= 4;
    }

    packed_idx = idx >> 1;
    current_colony->colonist_state_nibbles[packed_idx] &= mask;
    current_colony->colonist_state_nibbles[packed_idx] |= (uint8_t)clipped;
    return 0;
}
int16_t set_game_flag_bit(int16_t bit_index, int16_t value) {
    uint8_t mask = (uint8_t)(1u << (bit_index & 7u));
    int16_t byte_index = (int16_t)(bit_index >> 3);

    if (value != 0) {
        current_colony->buildings[byte_index] |= mask;
    } else {
        current_colony->buildings[byte_index] &= (uint8_t)(~mask);
    }
    return 0;
}
int16_t is_unit_in_prof_range(int16_t col, int16_t row, int16_t min_prof, int16_t max_prof) {
    uint8_t tile_low;

    if (check_bounds_2d((uint8_t)col, (uint8_t)row) == 0) {
        return 0;
    }
    tile_low = (uint8_t)((uint8_t)get_tile_data((uint8_t)col, (uint8_t)row) & 0x1Fu);
    if (tile_low < min_prof || tile_low > max_prof) {
        return 0;
    }
    return 1;
}
int16_t reassign_colony_tiles(int16_t colony_index, int16_t mode_arg) {
    int16_t mode = (int16_t)(int8_t)mode_arg;
    int16_t failure_status = 1;
    int16_t armed_unit_count = 0;
    int16_t center_owner = 0;
    int16_t nation = (int16_t)current_colony->nation;
    int16_t human_controlled = (nation < 4 && Player[nation].control == 0) ? 1 : 0;
    int16_t food_target = get_difficulty_multiplier();
    int16_t best_score = 0;
    int16_t best_yield = 0;
    int16_t best_cargo = -1;
    int16_t best_col = 0;
    int16_t best_row = 0;
    int16_t prior_occupation;
    int16_t food_priority;
    int16_t tile_limit;
    int16_t tile_index;
    int16_t candidate_terrain = 0;

    if (human_controlled == 0) {
        int16_t unit_cursor = init_colony_iteration(current_colony->x, current_colony->y);
        while (unit_cursor >= 0) {
            if (UnitTypeProps[Unit[unit_cursor].type].combat_defense_base > 1) {
                ++armed_unit_count;
            }
            unit_cursor = get_unit_next_link(unit_cursor);
        }
        center_owner = find_colony_at_tile(current_colony->x, current_colony->y);
    }

    prior_occupation = get_colony_status_at_rank(colony_index);
    assign_colonist_to_slot(colony_index, ASSIGN_STUDYING);
    calc_ai_colony_resource_plan();

    food_priority = (cap_table[CARGO_FOOD] > prod_delta_table[CARGO_FOOD]) ? 1 : 0;
    if (seg002_assignment_food_gate != 0) {
        food_priority = 0;
    }
    if (human_controlled == 0) {
        if (get_difficulty_multiplier() < current_colony->stock[CARGO_FOOD]) {
            food_priority = 0;
        }
        if ((int16_t)(overflow_table[CARGO_FOOD] << 4) < current_colony->stock[CARGO_FOOD]) {
            food_priority = 0;
        }
    }

    if (food_priority == 0 &&
        mode < 0 &&
        human_controlled != 0 &&
        count_colonists_by_occupation(ASSIGN_CARPENTRY) == 0 &&
        (int16_t)current_colony->population >= 3 &&
        (int8_t)current_colony->building_in_production >= 0) {
        assign_colonist_to_slot(colony_index, ASSIGN_CARPENTRY);
        failure_status = 0;
        worker_assignment_best_yield = best_yield;
        worker_assignment_best_score = best_score;
        return failure_status;
    }

    seg002_worker_assignment_scan_active = 1;
    tile_limit = (int16_t)colony_work_slot_count_by_tier[get_max_production_tier()];

    for (tile_index = 0; tile_index < tile_limit; ++tile_index) {
        int16_t candidate_row = (int16_t)colony_y_coords[tile_index] + 2;
        int16_t candidate_col = (int16_t)colony_x_coords[tile_index] + 2;
        int16_t grid_idx = (int16_t)(candidate_col * 5 + candidate_row);
        int16_t candidate_occupation;

        if (tile_bonus_cache[grid_idx] != 0) {
            continue;
        }
        if (human_controlled != 0 && tile_owner_grid_a[grid_idx] >= 0) {
            continue;
        }
        if (current_colony->tiles[tile_index] >= 0) {
            continue;
        }

        process_trade_at_colony(candidate_col, candidate_row, (int16_t)colony_index);

        for (candidate_occupation = 0; candidate_occupation < 9; ++candidate_occupation) {
            int16_t candidate_cargo = 0;
            int16_t candidate_yield;
            int16_t candidate_score;

            if (mode >= 0 && candidate_occupation != mode) {
                continue;
            }

            assign_colonist_to_slot(colony_index, (uint8_t)candidate_occupation);
            candidate_yield = compute_field_production(
                (uint8_t)candidate_col,
                (uint8_t)candidate_row,
                &candidate_cargo,
                0
            );
            candidate_score = candidate_yield;

            if (mode < 0) {
                int16_t stock_headroom = (int16_t)(food_target - current_colony->stock[candidate_cargo]);
                if (stock_headroom < 1) {
                    stock_headroom = 1;
                }
                if (stock_headroom < candidate_yield) {
                    candidate_score = stock_headroom;
                }
            }

            candidate_score <<= 3;
            if (candidate_score != 0) {
                int16_t col_dist = (candidate_col > 2) ? (int16_t)(candidate_col - 2) : (int16_t)(2 - candidate_col);
                int16_t row_dist = (candidate_row > 2) ? (int16_t)(candidate_row - 2) : (int16_t)(2 - candidate_row);
                candidate_score = (int16_t)(candidate_score + 7 - row_dist - col_dist);
            }

            if (mode < 0 && prior_occupation == candidate_occupation && human_controlled != 0) {
                candidate_score = (int16_t)(candidate_score * 2);
            }

            if (mode < 0) {
                if (food_priority != 0) {
                    if (candidate_occupation == OCC_FARMING || candidate_occupation == OCC_FISHING) {
                        if (candidate_occupation == OCC_FISHING && candidate_score != 0) {
                            candidate_score = (int16_t)(candidate_score + 8);
                        }
                        candidate_score <<= 5;
                        if (candidate_score != 0) {
                            int16_t terrain_penalty;
                            candidate_terrain = get_terrain_type_ex(
                                (uint8_t)((int16_t)current_colony->x + candidate_col - 2),
                                (uint8_t)((int16_t)current_colony->y + candidate_row - 2)
                            );
                            terrain_penalty = (int16_t)seg002_terrain_penalty_table[candidate_terrain << 4];
                            if (candidate_terrain >= 8 &&
                                candidate_terrain < 24 &&
                                current_colony->stock[CARGO_LUMBER] <= 10 &&
                                prod_delta_table[CARGO_LUMBER] == 0) {
                                terrain_penalty = (int16_t)(terrain_penalty + 24);
                            }
                            candidate_score = (int16_t)(candidate_score - terrain_penalty);
                            if (candidate_score < 1) {
                                candidate_score = 1;
                            }
                        }
                    }
                    if (tile_owner_grid_a[grid_idx] >= 0) {
                        candidate_score >>= 1;
                    }
                } else {
                    int16_t cargo_weight;
                    int16_t weight_multiplier;
                    int16_t tile_visitor;

                    if (candidate_occupation == OCC_FISHING || candidate_occupation == OCC_FARMING) {
                        if (current_colony->population < (int8_t)((uint8_t)tile_limit << 1) &&
                            seg002_assignment_food_gate != 0) {
                            cargo_weight = 4;
                        } else {
                            cargo_weight = 0;
                        }
                        if (human_controlled != 0 && cargo_weight < 1) {
                            cargo_weight = 1;
                        }
                    } else {
                        cargo_weight = (int16_t)seg002_ai_cargo_weights[(nation << 4) + candidate_cargo];
                        if (human_controlled == 0 &&
                            candidate_cargo == CARGO_ORE &&
                            (int16_t)current_colony->population >= 8 &&
                            (int16_t)turn >= 80) {
                            cargo_weight = (int16_t)(cargo_weight + 2);
                            if (seg002_nation_power_rank[nation] >=
                                seg002_nation_power_rank[display_lookup_primary_index]) {
                                cargo_weight = (int16_t)(
                                    cargo_weight + count_colony_flag_chain(BUILDING_BLACKSMITH_SHOP)
                                );
                                cargo_weight = (int16_t)(
                                    cargo_weight + (count_colony_flag_chain(BUILDING_ARMORY) * 2)
                                );
                            }
                        }
                    }

                    weight_multiplier = (int16_t)(cargo_weight + 1);
                    if (overflow_table[candidate_cargo] != 0 || unit_prod_table[candidate_cargo] != 0) {
                        ++weight_multiplier;
                        if (unit_prod_table[candidate_cargo] != 0) {
                            candidate_score <<= 1;
                        }
                    } else if (candidate_occupation == OCC_LUMBERJACK &&
                               (uint16_t)(current_colony->stock[CARGO_LUMBER] + prod_delta_table[CARGO_LUMBER]) >= 2u) {
                        --weight_multiplier;
                    }

                    weight_multiplier = (int16_t)(
                        weight_multiplier +
                        get_colonist_chain_depth((int16_t)occupation_building_chain_slot[candidate_occupation])
                    );

                    tile_visitor = (int16_t)tile_owner_grid_a[grid_idx];
                    if (tile_visitor >= 0) {
                        int16_t access_penalty = (int16_t)(
                            4 - (int16_t)get_2d_table_word((uint8_t)tile_visitor, (uint8_t)nation)
                        );
                        if (seg002_nation_diplomacy_a[(nation << 4) + center_owner] <
                            seg002_nation_diplomacy_b[(tile_visitor << 4) + center_owner]) {
                            access_penalty <<= 1;
                        }
                        if (seg002_nation_aggression_a[nation] < seg002_nation_aggression_b[tile_visitor]) {
                            access_penalty = (int16_t)((access_penalty * 3) >> 1);
                        }
                        access_penalty = (int16_t)(access_penalty - armed_unit_count);
                        if (access_penalty < 0) {
                            access_penalty = 0;
                        }
                        weight_multiplier = (int16_t)(weight_multiplier - access_penalty);
                    }

                    if (weight_multiplier < 0) {
                        weight_multiplier = 0;
                    }
                    candidate_score = (int16_t)((weight_multiplier + cargo_weight) * candidate_score);

                    if (candidate_cargo != CARGO_LUMBER &&
                        candidate_terrain >= 8 &&
                        candidate_terrain < 24 &&
                        current_colony->stock[CARGO_LUMBER] <= 10 &&
                        prod_delta_table[CARGO_LUMBER] == 0) {
                        candidate_score = (int16_t)(candidate_score - 10);
                    }
                }
            }

            if (candidate_score > best_score) {
                best_score = candidate_score;
                best_cargo = candidate_cargo;
                best_yield = candidate_yield;
                best_col = candidate_col;
                best_row = candidate_row;
            }
        }

        process_trade_at_colony(candidate_col, candidate_row, -1);
    }

    seg002_worker_assignment_scan_active = 0;
    if (best_cargo >= 0) {
        failure_status = 0;
    }

    if (best_cargo >= 0 && mode > -2) {
        process_trade_at_colony(best_col, best_row, (int16_t)colony_index);
        assign_colonist_to_slot(colony_index, (uint8_t)best_cargo);
    } else {
        assign_colonist_to_slot(colony_index, (uint8_t)prior_occupation);
        best_yield = 0;
    }

    worker_assignment_best_yield = best_yield;
    worker_assignment_best_score = best_score;
    return failure_status;
}
void reassign_unassigned_workers(void) {
    int8_t used[32];
    int16_t slot_idx;
    int16_t tile_idx;

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        used[slot_idx] = 0;
    }

    for (tile_idx = 0; tile_idx < 20; ++tile_idx) {
        int8_t worker = current_colony->tiles[tile_idx];
        if (worker >= 0) {
            used[worker] = 1;
        }
    }

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        if (used[slot_idx] != 0) {
            continue;
        }
        if (get_colony_status_at_rank((uint8_t)slot_idx) >= 9) {
            continue;
        }
        if (reassign_colony_tiles((uint8_t)slot_idx, (uint8_t)-1) == 0) {
            used[slot_idx] = 1;
        } else {
            assign_colonist_to_slot((uint8_t)slot_idx, ASSIGN_CARPENTRY);
        }
    }
}
int16_t check_unit_buildable(int16_t construction_id) {
    int16_t id = (int16_t)(int8_t)construction_id;
    int16_t lookup_index = 0;
    enum ConstructionCategory category;
    int16_t available = 1;

    category = (enum ConstructionCategory)classify_unit_type(construction_id, &lookup_index);
    if (category == CONSTRUCTION_INVALID) {
        return available;
    }

    if (category == CONSTRUCTION_BUILDING) {
        int16_t prerequisite_flag;

        available = 1;
        if (BuildingRecord[lookup_index].minimum_population > current_colony->population) {
            available = 0;
        }

        prerequisite_flag = (int16_t)BuildingRecord[lookup_index].prerequisite_flag;
        if (prerequisite_flag >= 0 && get_colony_flag_bit_cur((uint8_t)prerequisite_flag) == 0) {
            available = 0;
        }

        if (get_colony_flag_bit_cur((uint8_t)lookup_index) != 0) {
            available = 0;
        }

        if (lookup_index == BUILDING_DOCKS) {
            int16_t work_slot_count = (int16_t)colony_work_slot_count_by_tier[get_max_production_tier()];
            int16_t has_ocean = 0;
            int16_t slot_index;

            for (slot_index = 0; slot_index < work_slot_count && has_ocean == 0; ++slot_index) {
                int16_t world_row = (int16_t)current_colony->y + (int16_t)colony_y_coords[slot_index];
                int16_t world_col = (int16_t)current_colony->x + (int16_t)colony_x_coords[slot_index];
                if (check_bounds_2d((uint8_t)world_col, (uint8_t)world_row) != 0 &&
                    check_tile_is_ocean((uint8_t)world_col, (uint8_t)world_row) != 0) {
                    has_ocean = 1;
                }
            }
            if (has_ocean == 0) {
                available = 0;
            }
        }

        if (lookup_index == BUILDING_DRYDOCK &&
            (current_colony->production_bonus_flags & 0x40u) == 0) {
            available = 0;
        }
        if (lookup_index == BUILDING_CUSTOM_HOUSE &&
            get_nation_bit_flag(current_colony->nation, 3) == 0) {
            available = 0;
        }
        if (lookup_index == BUILDING_TOWN_HALL_2 ||
            lookup_index == BUILDING_TOWN_HALL_3 ||
            lookup_index == BUILDING_CAPITOL) {
            available = 0;
        }
        if (lookup_index == BUILDING_WAREHOUSE_EXPANSION &&
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_WAREHOUSE_TIERS)
            get_difficulty_multiplier() >= 600
#else
            get_difficulty_multiplier() >= 300
#endif
        ) {
            available = 0;
        }
        if ((lookup_index == BUILDING_TEXTILE_MILL ||
             lookup_index == BUILDING_CIGAR_FACTORY ||
             lookup_index == BUILDING_RUM_FACTORY ||
             lookup_index == BUILDING_FUR_FACTORY ||
             lookup_index == BUILDING_ARSENAL ||
             lookup_index == BUILDING_IRON_WORKS) &&
            get_nation_bit_flag(current_colony->nation, 0) == 0) {
            available = 0;
        }
    } else if (category == CONSTRUCTION_UNIT) {
        available = 1;
        if (lookup_index >= 13 && lookup_index <= 18) {
            if (get_colony_flag_bit_cur(BUILDING_SHIPYARD) == 0) {
                available = 0;
            }
        } else if (lookup_index == 12) {
            available = 1;
        } else if (lookup_index == 11) {
            available = get_colony_flag_bit_cur(BUILDING_ARMORY);
        } else {
            if (get_colony_flag_bit_cur(BUILDING_LUMBER_MILL) == 0) {
                available = 0;
            }
        }

        if (lookup_index == 12) {
            uint8_t nation = current_colony->nation;
            if (seg002_wagon_train_count_by_nation[(int16_t)nation * 19] >=
                wagon_train_limit_by_nation[nation]) {
                available = 0;
            }
        }
    }

    if (current_colony->building_in_production == (uint8_t)id) {
        if (Unit[id].type != 1 || get_colony_flag_bit_cur((uint8_t)lookup_index) == 0) {
            available = 1;
        }
    }
    return available;
}

#endif /* __CASM__ */

/* ── count_chain_links.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06286 size=58 locals=count returns=count */
int16_t count_chain_links(int16_t start, int16_t index) {
  int16_t count = 0;
  /* @casm loc=ax */
  int16_t next;

  do {
    /* @casm form=or */
    if (get_colony_flag_bit(start, index) != 0) {
      /* @casm form=inc */
      ++count;
    }

    /* @casm loc=bx */
    int16_t next_index = index;
    next = (/* @casm form=shift-add */ BuildingRecord[next_index]).next_flag;
    index = next;
  } while (/* @casm form=or */ next >= 0);
  return count;
}

/* ── follow_chain_12stride.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x062C0 size=36 */
int16_t follow_chain_12stride(int16_t index) {
  /* @casm loc=bx */
  int16_t record_offset;
  /* @casm loc=ax */
  int16_t current;
  /* @casm pad=nop */
  goto test_link;
follow:
  index = follow_chain_12stride_link_bytes[record_offset];
test_link:
  record_offset = index;
  current = record_offset;
  /* 12-byte record stride, retaining the unscaled index for the return. */
  record_offset <<= 1;
  record_offset += current;
  record_offset <<= 2;
  /* @casm polarity=fallthrough-else */
  if (follow_chain_12stride_link_bytes[record_offset] >= 0) goto follow;
  /* @casm pad=nop */
  return current;
}

/* ── find_chain_tail.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x062E4 size=60 locals="_pad, result" */
int16_t find_chain_tail(int16_t index) {
  /* @casm loc=stack */ int16_t result;
  result = -1;
  /* @casm pad=nop */ goto test_link;
visit:
  if (/* @casm form=or */ get_colony_flag_bit_cur(index) == 0) goto done;
  /* @casm loc=bx */ int16_t link_index = index;
  result = link_index;
  index = (/* @casm form=shift-add */ BuildingRecord[link_index]).next_flag;
test_link:
  if (index >= 0) goto visit;
done:
  return result;
}

/* ── get_max_production_tier.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06320 size=20 note="Returns a tier of 2–4 based on the current colony's flag chain at index 10." no-prologue */
int16_t get_max_production_tier(void) {
  /* @casm loc=ax */
  int16_t tier = count_colony_flag_chain(10);
  if (tier > 2) {
    tier = 2;
  }
  /* @casm form=inc */ return tier + 2;
}

/* ── get_tier_step_size.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06334 size=60 locals=step_size note="Converts tier from 0x6320 to step size: 1→4, 2→8, 3→12, else→32." */
int16_t get_tier_step_size(void) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t step_size;
  /* @casm loc=ax */ int16_t tier = get_max_production_tier();
  /* @casm form=dec */ --tier;
  if (tier == 0) goto tier1;
  /* @casm form=dec */ --tier;
  if (tier == 0) goto tier2;
  /* @casm form=dec */ --tier;
  if (tier == 0) goto tier3;
  /* @casm branch=short pad=nop */ goto other_tier;
tier1:
  step_size = 4;
  return step_size;
tier2:
  step_size = 8;
  return step_size;
tier3:
  step_size = 12;
  return step_size;
other_tier:
  step_size = 32;
  return step_size;
}

/* ── is_entity_at_tile.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06370 size=132 save-regs=si locals="found, iter, max_slots" note="Test current colony work area membership; does not inspect workers." */
int16_t is_entity_at_tile(int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t found;
  /* @casm loc=stack */ int16_t iter;
  /* @casm loc=stack */ int16_t max_slots;
  found = 0;
  if (/* @casm form=or */ (/* @casm form=far */ check_bounds_2d(x, y)) == 0) goto done;
  {
    /* @casm loc=bx */ int16_t tier = get_max_production_tier();
    max_slots = /* @casm form=sub-zero */ (uint16_t)colony_work_slot_count_by_tier[tier];
  }
  {
    /* @casm loc=al */ uint8_t tx = (uint8_t)x;
    /* @casm loc=bx */ struct Colony *col = current_colony;
    if (/* @casm form=dir-rm */ col->x == tx) {
      /* @casm loc=al */ uint8_t ty = (uint8_t)y;
      if (/* @casm form=dir-rm */ col->y == ty) {
        found = 1;
      }
    }
  }
  iter = 0;
  /* @casm loop=bottom-test */
  while (found == 0) {
    {
      /* @casm loc=ax */ int16_t limit = max_slots;
      if (/* @casm form=dir-rm */ iter >= limit) break;
    }
    {
      /* @casm loc=bx */ int16_t idx = iter;
      /* @casm loc=al */ uint8_t tx = (uint8_t)colony_x_coords[idx];
      /* @casm loc=si */ struct Colony *col = current_colony;
      tx += col->x;
      if (tx == (uint8_t)x &&
          (uint8_t)(colony_y_coords[idx] + col->y) == (uint8_t)y) {
        found = 1;
      }
    }
    /* @casm form=inc */ ++iter;
  }
done:
  return found;
}

/* ── get_colony_treasury.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x063F4 size=18 note="Returns 32-bit treasury (dx:ax) from colony record at index*316 + 0x8832. Max 999,999." */
uint32_t get_colony_treasury(int16_t colony_index) {
  return Nation[colony_index].gold;
}

/* ── update_nation_treasury.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06406 size=63 locals="_pad1, _pad2" pad-after=1 */
void update_nation_treasury(int16_t colony_index, int32_t amount)
#else
static int16_t seg002_update_nation_treasury_impl(int16_t colony_index, int32_t amount)
#endif
{
  /* @casm wide=dx:ax */ int32_t gold = (int32_t)get_colony_treasury(colony_index);
  gold += amount;
  {
    /* @casm loc=dx */ int16_t hi = (int16_t)(gold >> 16);
    /* @casm loc=ax */ uint16_t lo = (uint16_t)gold;
    if (/* @casm form=or */ hi > 0) goto check_ceiling;
    if (/* @casm flags=reuse */ hi >= 0) goto check_ceiling;
    /* @casm form=sub-zero */ hi = 0;
    /* @casm form=sub-zero */ lo = 0;
check_ceiling:
    if (hi < 15) goto store_gold;
    if (/* @casm flags=reuse */ hi > 15) goto clamp_max;
    if (lo <= 0x423Fu) goto store_gold;
clamp_max:
    hi = 15;
    lo = 0x423Fu;
store_gold:
    gold = (int32_t)casm_make32((uint16_t)hi, lo);
  }
  Nation[colony_index].gold = (uint32_t)gold;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#ifndef __CASM__
int16_t update_nation_treasury(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
  int32_t delta = (int32_t)((uint32_t)(uint16_t)arg_1 | ((uint32_t)(uint16_t)arg_2 << 16));
  return seg002_update_nation_treasury_impl(arg_0, delta);
}
#endif

/* ── colony_field_set_negated.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06446 size=27 note="Negates 32-bit value and calls 0x6406(colony_id, -value)." */
void colony_field_set_negated(int16_t colony_id, int32_t amount)
#else
static int16_t seg002_colony_field_set_negated_impl(int16_t colony_id, int32_t amount)
#endif
{
  /* @casm wide=dx:ax */ int32_t negated = amount;
  negated = -negated;
  #ifdef __CASM__
  (/* @casm form=reset-sp */ update_nation_treasury(colony_id, negated));
#else
  seg002_update_nation_treasury_impl(colony_id, negated);
#endif
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}
#ifndef __CASM__
int16_t colony_field_set_negated(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
  int32_t amount = (int32_t)((uint32_t)(uint16_t)arg_1 | ((uint32_t)(uint16_t)arg_2 << 16));
  return seg002_colony_field_set_negated_impl(arg_0, amount);
}
#endif

#ifdef __CASM__
    nop                                                  ; 0x06461
#endif

/* ── call_chain_63F4_01E8.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06462 size=26 */
void call_chain_63F4_01E8(int16_t a, uint8_t *buffer) {
  /* @casm wide=dx:ax */
  uint32_t treasury = (/* @casm form=reset-sp */ get_colony_treasury(a));
  append_treasury_value(buffer, treasury);
  /* @casm pad=nop */
  return;
}

/* ── call_chain_63F4_01FC.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0647C size=22 */
void call_chain_63F4_01FC(int16_t a) {
  /* @casm wide=dx:ax */
  uint32_t treasury = (/* @casm form=reset-sp */ get_colony_treasury(a));
  print_treasury_value(treasury);
  /* @casm pad=nop */
  return;
}

/* ── find_colony_at_coords.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06492 size=62 locals="result, i" returns=result note="Searches 20 field offset pairs; returns first slot or -1." */
int16_t find_colony_at_coords(int16_t x, int16_t y) {
  /* @casm loc=stack */
  int16_t result = -1;
  /* @casm form=imm8 */
  x -= 2;
  /* @casm form=imm8 */
  y -= 2;
  /* @casm loc=stack */
  int16_t i = 0;
  goto test_slot;
next_slot:
  /* @casm form=inc */
  ++i;
test_slot:
  /* @casm polarity=fallthrough-else */
  if (i >= 20) goto done;
  {
    /* @casm loc=al */
    int8_t tx = (int8_t)x;
    /* @casm loc=bx */
    int16_t slot = i;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=dir-rm */ colony_x_coords[slot] != tx) goto next_slot;
    /* @casm loc=al */
    int8_t ty = (int8_t)y;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=dir-rm */ colony_y_coords[slot] != ty) goto next_slot;
    result = slot;
  }
done:
  return result;
}

/* ── get_colony_tile_terrain_flag.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x064D0 size=72 locals="result, _pad" */
int16_t get_colony_tile_terrain_flag(int16_t x, int16_t y) {
  /* @casm loc=stack */
  int16_t result = 0;
  if (/* @casm form=or */ find_colony_at_coords(x, y) >= 0) {
    /* @casm loc=ax */
    int16_t masked = (/* @casm order=rtl */ screen_read_b(
      (x += (/* @casm form=dec */ (current_colony->x - 2))),
      (y += (/* @casm form=dec */ (current_colony->y - 2))))) & 16;
    result = masked;
  }
  /* @casm pad=nop */
  return result;
}

/* ── set_colony_tile_terrain.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06518 size=62 locals=_pad */
void set_colony_tile_terrain(int16_t x, int16_t y, int16_t value)
#else
int16_t set_colony_tile_terrain(int16_t x, int16_t y, int16_t value)
#endif
{
  if (/* @casm form=or */ find_colony_at_coords(x, y) >= 0) {
    (/* @casm order=rtl */ set_map_layer_bit(
      (x += (/* @casm form=dec */ (current_colony->x - 2))),
      (y += (/* @casm form=dec */ (current_colony->y - 2))), 16, value));
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_colony_field_70.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06556 size=44 save-regs=si locals="int8_t result, scratch" note="Returns current colony resident slot assigned to local field; -1 for invalid or unassigned." */
int8_t get_colony_field_70(int16_t x, int16_t y) {
  int8_t result = -1;
  /* @casm loc=ax */
  int16_t field = find_colony_at_coords(x, y);
  if (/* @casm form=or */ field >= 0) {
    /* @casm loc=bx */
    struct Colony *colony = current_colony;
    /* @casm loc=si */
    int16_t offset = field;
    result = colony->tiles[offset];
  }
  return result;
}

/* ── process_trade_at_colony.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06582 seg=0x05EB size=532 save-regs="di, si" locals="abs_col, abs_row, colony_idx, trade_amount, production_credit, tile_slot, scaled_multiplier, base_multiplier, resource_type, difficulty_bonus" compact=v2 note="Process trade/resource assignment at a colony tile position." */
void process_trade_at_colony(int16_t rel_col, int16_t rel_row, int16_t cargo_assign) {
  /* @casm loc=stack */ int16_t abs_col;
  /* @casm loc=stack */ int16_t abs_row;
  /* @casm loc=stack */ int16_t colony_idx;
  /* @casm loc=stack */ int16_t trade_amount;
  /* @casm loc=stack */ int16_t production_credit;
  /* @casm loc=stack */ int16_t tile_slot;
  /* @casm loc=stack */ int16_t scaled_multiplier;
  /* @casm loc=stack */ int16_t base_multiplier;
  /* @casm loc=stack */ int16_t resource_type;
  /* @casm loc=stack */ int16_t difficulty_bonus;
  tile_slot = find_colony_at_coords(rel_col, rel_row);
  colony_idx = find_colony_at_tile(current_colony->x, current_colony->y);
  /* @casm branch=near */ if (tile_slot < 0) goto trade_done;
  {
    /* @casm loc=al */ int8_t cargo = (int8_t)cargo_assign;
    /* @casm loc=bx */ struct Colony *colony = current_colony;
    /* @casm loc=si */ int16_t slot = tile_slot;
    colony->tiles[slot] = cargo;
    /* @casm branch=near */ if (/* @casm form=or */ cargo < 0) goto trade_done;
    /* @casm branch=near */ if (worker_assignment_scan_active != 0) goto trade_done;
    {
      if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_colony_owner_at_tile(
          (abs_col = (/* @casm form=dec */ (/* @casm form=dec */ ((/* @casm form=sub-zero */ (uint16_t)colony->x) + rel_col) - 1) - 1)),
          (abs_row = (/* @casm form=dec */ (/* @casm form=dec */ ((/* @casm form=sub-zero */ (uint16_t)colony->y) + rel_row) - 1) - 1)))) < 0) {
        if (/* @casm form=or */ (/* @casm form=far */ get_tribe_at_tile(abs_col, abs_row)) < 0) {
          (/* @casm form=far */ set_tile_visitor_nibble(abs_col, abs_row, current_colony->nation));
        }
      }
    }
  }
  {
    /* @casm loc=si */ int16_t roff = rel_col;
    /* @casm loc=ax */ int16_t r_orig = roff;
    roff <<= 2;
    roff += r_orig;
    {
      /* @casm loc=bx */ int16_t rrow = rel_row;
      /* @casm loc=ax */ int16_t rtype = tile_owner_grid_a[rrow + roff];
      resource_type = rtype;
      /* @casm branch=near */ if (/* @casm form=or */ rtype < 0) goto clear_tile;
    }
  }
  trade_overlay_update_tile_display(abs_col, abs_row, -1, colony_idx);
  trade_amount = 0;
  {
    /* @casm loc=bx */ struct Colony *colony = current_colony;
    if ((uint8_t)colony->nation >= 4) goto compute_trade_amount;
    {
      /* @casm loc=ax form=sub-zero */ uint16_t nation = colony->nation;
      /* @casm loc=bx form=imul */ uint16_t player_offset = nation * 52;
      /* @casm loc=ah */ uint8_t zero_hi = (uint8_t)(nation >> 8);
      if (/* @casm form=dir-rm */ player_control_table[player_offset] == zero_hi) goto check_trade_amount;
    }
  }
compute_trade_amount:
  trade_amount = (/* @casm order=rtl */ trade_overlay_compute_amount(trade_selected_value, current_colony->nation, abs_col, abs_row));
  {
    /* @casm wide=dx:ax */ int32_t treas = (int32_t)get_colony_treasury(current_colony->nation);
    /* @casm loc=cx */ uint16_t rem_lo = (uint16_t)treas;
    /* @casm loc=ax */ int16_t amt = trade_amount;
    /* @casm loc=bx */ int16_t rem_hi = (int16_t)(treas >> 16);
    /* @casm wide=dx:ax */ int32_t cost = (int32_t)amt;
    /* @casm wide=bx:cx */ int32_t rem = (int32_t)casm_make32((uint16_t)rem_hi, rem_lo);
    rem -= cost;
    {
      /* @casm loc=si */ int16_t cost_lo = (int16_t)cost;
      /* @casm loc=ax */ int16_t half_amt = (int16_t)cost >> 1;
      /* @casm loc=di */ int16_t cost_hi = (int16_t)(cost >> 16);
      /* @casm wide=dx:ax */ int32_t half32 = (int32_t)half_amt;
      if (rem < half32) goto cant_afford;
      /* @casm form=inc */ ++trade_native_nation_ptr[5];
      #ifdef __CASM__
      (/* @casm order=rtl */ colony_field_set_negated(current_colony->nation, (int32_t)casm_make32((uint16_t)cost_hi, (uint16_t)cost_lo)));
#else
      seg002_colony_field_set_negated_impl(current_colony->nation, (int32_t)casm_make32((uint16_t)cost_hi, (uint16_t)cost_lo));
#endif
      /* @casm pad=nop */ goto check_trade_amount;
    }
  }
cant_afford:
  trade_amount = 0;
check_trade_amount:
  /* @casm branch=near */ if (trade_amount != 0) goto trade_credit;
  if (trade_active_nation_word >= 4) goto no_bonus;
  if (Player[trade_active_nation_word].control != 0) goto no_bonus;
  difficulty_bonus = /* @casm form=sub-zero */ (uint16_t)difficulty;
  /* @casm pad=nop */ goto multiplier;
no_bonus:
  difficulty_bonus = 0;
multiplier:
  {
    /* @casm loc=ax */ int16_t initial_multiplier = difficulty_bonus;
    /* @casm form=imm16 */ initial_multiplier += 5;
    base_multiplier = initial_multiplier;
    scaled_multiplier = initial_multiplier;
    if (nearest_colony_distance <= 2) {
      initial_multiplier <<= 1;
      scaled_multiplier = initial_multiplier;
    }
    if (nearest_colony_distance <= 1) {
      scaled_multiplier += base_multiplier;
    }
    production_credit = scaled_multiplier;
  }
  {
    /* @casm loc=ax */ int16_t res = get_tile_resource_type(abs_col, abs_row);
    /* @casm form=inc */ ++res;
    if (res != 0) {
      /* @casm loc=ax */ int16_t pc = production_credit;
      pc <<= 1;
      production_credit = pc;
    }
  }
  (/* @casm order=rtl */ trade_overlay_apply_credit(/* @casm form=imm16 */ (resource_type - 4), current_colony->nation, production_credit, 0));
trade_credit:
  {
    /* @casm loc=si */ int16_t roff = rel_col;
    /* @casm loc=ax */ int16_t r_orig = roff;
    roff <<= 2;
    roff += r_orig;
    {
      /* @casm loc=bx */ int16_t rrow = rel_row;
      tile_owner_grid_a[rrow + roff] = -1;
    }
  }
clear_tile:
  set_colony_tile_terrain(rel_col, rel_row, 1);
trade_done:
  return;
}

/* ── colony_owner_is_alive.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06796 size=28 compact=v2 note="Tests signed lookup table entry indexed by Unit.type." */
int16_t colony_owner_is_alive(int16_t colony_index) {
  /* @casm loc=bl */
  uint8_t raw_type = Unit[colony_index].type;
  /* @casm loc=bx */
  uint16_t unit_type = raw_type;
  if (/* @casm form=dir-rm */ player_status_table2[unit_type] >= 0) {
      return 1;
  }
  return 0;
}

/* ── get_colony_owner_status.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x067B2 size=20 note="Returns the signed DS:0x030E table entry indexed by Unit.type (legacy owner-status name)." */
int16_t get_colony_owner_status(int16_t unit_index) {
  /* @casm loc=bl */
  uint8_t raw_type = Unit[unit_index].type;
  /* @casm loc=bx */
  int16_t unit_type = raw_type;
  return player_status_table2[unit_type];
}

/* ── get_player_status.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x067C6 size=13 note="Returns signed player status byte from table at 0x02F5." pad-after=1 */
int16_t get_player_status(int16_t player_index) {
  return player_status_table[player_index];
}

/* ── find_nth_alive_colony_owner.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x067D4 size=74 locals="current_colony_index, owner_rank, best_match" note="Returns colony index of the Nth colony with a living owner. -1 if not found." */
int16_t find_nth_alive_colony_owner(int16_t target_rank) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t current_colony_index;
  /* @casm loc=stack */ int16_t owner_rank;
  /* @casm loc=stack */ int16_t best_match;
  /* @casm loc=ax */ int16_t cursor = -1;
  best_match = cursor;
  owner_rank = cursor;
  cursor = (int16_t)colony_iteration_cursor;
  goto test;
scan:
  if (best_match >= 0) goto finish;
  if (/* @casm form=or */ (colony_owner_is_alive(cursor)) == 0) goto advance;
  cursor = target_rank;
  /* @casm form=inc */ ++owner_rank;
  if (/* @casm form=dir-rm */ owner_rank != cursor) goto advance;
  cursor = current_colony_index;
  best_match = cursor;
advance:
  cursor = get_next_colony_index_ax(current_colony_index);
test:
  if (/* @casm form=or */ (current_colony_index = cursor) >= 0) goto scan;
finish:
  /* @casm pad=nop */ return best_match;
}

/* ── find_colony_by_player_rank.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0681E size=81 locals="slot_02, slot_04, slot_06" note="Returns (current colony population + alive_rank) for colony matching target_rank. -1 if not found." pad-after=1 */
int16_t find_colony_by_player_rank(int16_t target_rank) {
  /* @casm loc=ax */
  int16_t invalid = -1;
  int16_t slot_06 = invalid;
  int16_t slot_04 = invalid;
  /* @casm loc=ax */
  int16_t cursor = (int16_t)colony_iteration_cursor;
  int16_t slot_02;
  /* @casm loop=bottom-test */
  while (/* @casm form=or */ (slot_02 = cursor) >= 0) {
    if (slot_06 >= 0) break;
    if (/* @casm form=or */ colony_owner_is_alive(cursor) != 0) {
      /* @casm loc=ax */
      int16_t requested;
      /* @casm form=inc */
      ++slot_04;
      requested = target_rank;
      if (/* @casm form=dir-rm */ slot_02 == requested) {
        cursor = current_colony->population;
        cursor += slot_04;
        slot_06 = cursor;
      }
    }
    cursor = /* @casm form=far */ get_unit_next_link(slot_02);
  }
  return slot_06;
}

#ifdef __CASM__
<include>../routines/colony_census.casm</include>
#endif

/* ── get_difficulty_multiplier.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06900 size=38 locals=result note="Current colony stock capacity, 100 per level plus base 100; legacy name." */
int16_t get_difficulty_multiplier(void) {
  /* @casm loc=stack */ int16_t result;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_WAREHOUSE_TIERS)
  /* 200 / 400 / 600 — exact 38-byte in-place replacement (0-byte DOS resident delta) */
  result = 200;
  if (current_colony->storage_capacity_tier != 0) {
    /* @casm loc=ax */
    int16_t capacity = current_colony->storage_capacity_tier;
    /* @casm form=inc */
    ++capacity;
    /* @casm form=imul */
    capacity *= 200;
    return capacity;
  }
  return result;
#else
  result = 100;
  if (current_colony->storage_capacity_tier != 0) {
    /* @casm loc=ax */
    int16_t capacity = current_colony->storage_capacity_tier;
    /* @casm form=inc */
    ++capacity;
    /* @casm form=imul */
    capacity *= 100;
    result = capacity;
  }
#endif
  return result;
}

/* ── find_colony_at_coords_validated.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06926 seg=0x05EB size=118 locals="i, result" */
int16_t find_colony_at_coords_validated(int16_t x, int16_t y) {
  /* @casm loc=stack */ int16_t i;
  int16_t result = -1;
  if (/* @casm form=or */ (/* @casm form=far */ check_bounds_2d(x, y)) == 0) goto found_or_invalid;
  if (/* @casm form=or */ (/* @casm form=far */ get_indian_nation_at_tile(x, y)) < 0) goto found_or_invalid;
  i = 0;
  /* @casm loop=bottom-test */
  while (result < 0) {
    if (/* @casm form=dir-rm */ i >= (int16_t)colony_count) break;
    {
      /* @casm loc=al */ uint8_t target_x = (uint8_t)x;
      /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)i * 202;
      if (/* @casm form=dir-rm */ colony_x_bytes[coff] == target_x) {
        /* @casm loc=al */ uint8_t target_y = (uint8_t)y;
        if (/* @casm form=dir-rm */ colony_y_bytes[coff] == target_y) {
          result = i;
        }
      }
    }
    /* @casm form=inc */ ++i;
  }
  if (result < 0) {
    (/* @casm form=far */ report_colony_missing_error(/* @casm form=lea */ colony_missing_error_key));
  }
found_or_invalid:
  return result;
}

/* ── get_building_type.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0699C size=31 locals=result returns=result pad-after=1 */
int16_t get_building_type(int16_t slot_index) {
  /* @casm loc=stack */
  int16_t result = (int16_t)0xffff;
  if (slot_index < 19) {
    result = building_type_table[slot_index];
  }
  return result;
}

#ifdef __CASM__
<include>../routines/get_profession_surplus.casm</include>
#endif

/* ── init_cargo_tracking.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06A02 size=68 note="Initialises production-tracking scratch tables (overflow, unit_prod, cap) for one cargo slot." */
void init_cargo_tracking(int16_t cargo_index, int16_t production, int16_t capacity, int16_t current_stock)
#else
int16_t init_cargo_tracking(int16_t cargo_index, int16_t production, int16_t capacity, int16_t current_stock)
#endif
{
  /* @casm loc=ax form=sub-zero */
  int16_t scratch = 0;
  overflow_table[cargo_index] = scratch;
  unit_prod_table[cargo_index] = scratch;
  scratch = capacity;
  cap_table[cargo_index] = scratch;
  if (scratch > production) {
    scratch = scratch - production;
    overflow_table[cargo_index] = scratch;
  }
  scratch = current_stock + production;
  if (scratch < capacity) {
    scratch = capacity - current_stock - production;
    unit_prod_table[cargo_index] = scratch;
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── update_cargo_tracking.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06A46 size=61 save-regs=si locals=2 note="Reads colony stock and production delta for a cargo slot, calls init_cargo_tracking." pad-after=1 force-fragment=1 */
void update_cargo_tracking(int16_t cargo_index, int16_t capacity)
#else
int16_t update_cargo_tracking(int16_t cargo_index, int16_t capacity)
#endif
{
  // @casm reg=ax
  int16_t production = prod_delta_table[cargo_index];
  if (cargo_index == CARGO_TOOLS) {
    if (unit_prod_table[CARGO_ORE] != 0) {
      production = production - unit_prod_table[CARGO_ORE];
    }
  }
  // @casm arg-memory=direct index-order=first
  init_cargo_tracking(cargo_index, production, capacity, current_colony->stock[cargo_index]);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── adjust_cargo_for_building.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06A84 size=126 locals="unused_word, adjusted_capacity, full_capacity" note="Derives raw cargo target from finished production and building flags; updates planning headroom." */
void adjust_cargo_for_building(int16_t cargo_index, int16_t building_type)
#else
int16_t adjust_cargo_for_building(int16_t cargo_index, int16_t building_type)
#endif
{
  /* @casm loc=stack */ int16_t adjusted_capacity;
  /* @casm loc=stack */ int16_t full_capacity;
  /* @casm loc=ax */ int16_t projected_output = prod_delta_table[building_type];
  full_capacity = projected_output;
  adjusted_capacity = projected_output;
  if (count_colony_flag_chain(get_building_type(building_type)) > 2) {
    /* @casm loc=ax */ int16_t doubled = adjusted_capacity;
    doubled <<= 1;
    adjusted_capacity = doubled / 3;
  }
  update_cargo_tracking(cargo_index, adjusted_capacity);
  {
    /* @casm loc=bx */ uint16_t ci = (uint16_t)cargo_index;
    ci <<= 1;
    if ((int16_t)dos_ds_load16(ci + 0x8E5A) == 0) goto done;
    {
      /* @casm loc=ax */ int16_t target = adjusted_capacity;
      if (/* @casm form=dir-rm */ full_capacity == target) goto done;
      if (/* @casm form=dir-rm */ (int16_t)dos_ds_load16(ci + 0x8E5A) == target) {
        target = full_capacity;
        /* @casm branch=short */ goto store_headroom;
      }
      {
        ci = (uint16_t)cargo_index;
        ci <<= 1;
        target = (int16_t)dos_ds_load16(ci + 0x8E5A);
        {
          /* @casm loc=cx */ int16_t orig = target;
          target <<= 1;
          target += orig;
          target = /* @casm form=shift */ target / 2;
        }
      }
store_headroom:
      *(int16_t *)(unit_prod_table_bytes + ci) = target;
    }
  }
done:
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── check_resource_over_limit.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06B02 size=39 save-regs=si returns=ax note="Returns 1 if resource amount + production > capacity, 0 otherwise." pad-after=1 */
int16_t check_resource_over_limit(int16_t resource_index) {
  /* @casm loc=si */ uint16_t idx = (uint16_t)resource_index;
  idx <<= 1;
  {
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    /* @casm loc=ax */ int16_t projected = ((struct Colony *)(col + idx))->stock[0];
    projected += (int16_t)dos_ds_load16(idx + 0x8DC8);
    if (projected > (int16_t)dos_ds_load16(idx + 0x8E0A)) {
      /* @casm pad=nop */ return 1;
    }
    /* @casm form=sub-zero */ return 0;
  }
}

/* ── get_state_nibble.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06B2A size=65 save-regs=si locals=slot_02 note="Reads nibble from game_state+0x60 packed array. Returns 0 if out of range." pad-after=1 */
int16_t get_state_nibble(int16_t index) {
  /* @casm loc=stack */ int16_t slot_02;
  /* @casm loc=bx */ struct PackedColonyState *colony = packed_colony_state;
  /* @casm loc=ax */ int16_t limit = colony->population;
  if (limit <= index) goto out_of_range;
  /* @casm loc=si */ int16_t packed_index = index;
  packed_index >>= 1;
  /* @casm loc=ax form=sub-zero */ int16_t packed = (uint8_t)colony->packed[packed_index];
  slot_02 = packed;
  if (((uint8_t)index & 1) == 0) goto mask_nibble;
  packed >>= 4;
  slot_02 = packed;
mask_nibble:
  slot_02 &= 15;
  /* @casm pad=nop */ return slot_02;
out_of_range:
  slot_02 = 0;
  return slot_02;
}

#ifdef __CASM__
<include>../routines/set_state_nibble.casm</include>
#endif

/* ── copy_tile_assignments_forward.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06BB4 size=138 save-regs=si locals="tile_j, i" note="Remove colonist from slot: shift arrays down, fix tiles, dec population." */
void copy_tile_assignments_forward(int16_t slot)
#else
int16_t copy_tile_assignments_forward(int16_t slot)
#endif
{
  /* @casm loc=stack */ int16_t tile_j;
  /* @casm loc=stack */ int16_t i;
  /* @casm loc=bx */ uint8_t *col;
  /* @casm loc=si */ int16_t tj;
  i = slot;
  /* @casm pad=nop */ goto test1;
shift_colonist:
  col += i;
  ((struct Colony *)col)->occupation[0] = ((struct Colony *)col)->occupation[1];
  ((struct Colony *)col)->profession[0] = ((struct Colony *)col)->profession[1];
  {
    /* @casm loc=ax */ int16_t next_i = i;
    /* @casm form=inc */ ++next_i;
    set_state_nibble(i, get_state_nibble(next_i));
  }
  /* @casm form=inc */ ++i;
test1:
  col = (uint8_t *)current_colony;
  {
    /* @casm loc=ax */ int16_t pop = (int8_t)((struct Colony *)col)->population;
    /* @casm form=dec */ --pop;
    if (pop > i) goto shift_colonist;
  }
  tile_j = 0;
  goto test2;
body2a:
  {
    /* @casm loc=al */ int8_t s = (int8_t)slot;
    if (/* @casm form=dir-rm */ ((struct Colony *)(col + tj))->tiles[0] > s) {
      /* @casm form=dec */ --((struct Colony *)(col + tj))->tiles[0];
    }
  }
skip2:
  /* @casm form=inc */ ++tile_j;
test2:
  if (tile_j >= 20) goto removed;
  {
    /* @casm loc=al */ int8_t s = (int8_t)slot;
    col = (uint8_t *)current_colony;
    tj = tile_j;
    if (/* @casm form=dir-rm */ ((struct Colony *)(col + tj))->tiles[0] != s) goto body2a;
    ((struct Colony *)(col + tj))->tiles[0] = -1;
  }
  /* @casm pad=nop */ goto skip2;
removed:
  {
    /* @casm loc=bx */ struct Colony *c = current_colony;
    /* @casm form=dec */ --c->population;
    c->rebel_divisor -= 100;
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── fill_production_slots.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06C3E seg=0x05EB size=138 save-regs=si locals=slot_count note="Fill required equipment cargo slots for a worker assignment via jump table dispatch." */
int16_t fill_production_slots(int16_t *table_ptr, enum WorkerAssignment assignment_slot) {
  /* @casm loc=stack */ int16_t slot_count;
  slot_count = 0;
  /* @casm switch=dense branch=short pad=nop */
  switch (assignment_slot) {
  case ASSIGN_SOLDIER: {
    /* @casm loc=bx */
    int16_t offset = slot_count;
    offset <<= 1;
    /* @casm loc=si */
    uint8_t *base = (uint8_t *)table_ptr;
    *(int16_t *)(base + offset) = CARGO_MUSKETS;
  increment_and_return:;
    /* @casm form=inc */
    ++slot_count;
    /* @casm pad=nop */
    return slot_count;
  }
  case ASSIGN_PIONEER: {
    /* @casm loc=bx */
    int16_t offset = slot_count;
    offset <<= 1;
    /* @casm loc=si */
    uint8_t *base = (uint8_t *)table_ptr;
    *(int16_t *)(base + offset) = CARGO_TOOLS;
    goto increment_and_return;
  }
  case ASSIGN_SCOUT: {
    /* @casm loc=bx */
    int16_t offset = slot_count;
    offset <<= 1;
    /* @casm loc=si */
    uint8_t *base = (uint8_t *)table_ptr;
    *(int16_t *)(base + offset) = CARGO_HORSES;
    goto increment_and_return;
  }
  case ASSIGN_DRAGOON: {
    /* @casm loc=bx */
    int16_t offset = slot_count;
    offset <<= 1;
    /* @casm loc=si */
    uint8_t *base = (uint8_t *)table_ptr;
    *(int16_t *)(base + offset) = CARGO_MUSKETS;
    /* @casm form=inc */
    ++slot_count;
    offset = slot_count;
    offset <<= 1;
    *(int16_t *)(base + offset) = CARGO_HORSES;
    /* @casm loc=ax form=inc */
    int16_t next_count = slot_count + 1;
    slot_count = next_count;
    /* @casm pad=nop */
    return slot_count;
  }
  case ASSIGN_FREE_COLONIST:
  case ASSIGN_MISSIONARY:
default:
    return slot_count;
  }
}

/* ── get_colony_status_at_rank.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06CC8 size=58 save-regs=si locals=2 note="Returns resident colonist occupation; overflow ranks use a linked unit lookup." */
int16_t get_colony_status_at_rank(int16_t rank) {
  /* @casm loc=bx */
  struct Colony *colony = current_colony;
  /* @casm loc=ax */
  int16_t population = (int8_t)colony->population;
  if (population > rank) {
    /* @casm loc=si */
    int16_t offset = rank;
    /* @casm pad=nop */
    return (uint8_t)colony->occupation[offset];
  }
  /* @casm loc=ax */
  int16_t overflow_rank = (int8_t)colony->population;
  overflow_rank -= rank;
  /* @casm form=neg */
  overflow_rank = -overflow_rank;
  overflow_rank = find_nth_alive_colony_owner(overflow_rank);
#ifndef __CASM__
  if (overflow_rank < 0) return 0;
#endif
  overflow_rank = get_colony_owner_status(overflow_rank);
  return overflow_rank;
}

/* ── get_player_field_40.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06D02 size=58 save-regs=si locals=2 note="Returns colonist profession; overflow ranks use a linked unit lookup." */
int16_t get_player_field_40(int16_t player_index) {
  /* @casm loc=bx */
  struct Colony *colony = current_colony;
  /* @casm loc=ax */
  int16_t population = (int8_t)colony->population;
  if (population > player_index) {
    /* @casm loc=si */
    int16_t offset = player_index;
    /* @casm pad=nop */
    return (uint8_t)colony->profession[offset];
  }
  /* @casm loc=ax */
  int16_t overflow_rank = (int8_t)colony->population;
  overflow_rank -= player_index;
  /* @casm form=neg */
  overflow_rank = -overflow_rank;
  overflow_rank = find_nth_alive_colony_owner(overflow_rank);
#ifndef __CASM__
  if (overflow_rank < 0) return 0;
#endif
  return (int8_t)(/* @casm form=imul loc=bx */ Unit[overflow_rank]).profession;
}

/* ── set_player_field_40.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x06D3C size=72 save-regs=si locals=slot_02 note="Writes resident colonist profession or overflow unit profession. Normalizes value 23 to 21." */
void set_player_field_40(int16_t player_index, int16_t value)
#else
int16_t set_player_field_40(int16_t player_index, int16_t value)
#endif
{
  if (value == 23) {
    value = 21;
  }
  /* @casm loc=bx */
  struct Colony *colony = current_colony;
  /* @casm loc=ax */
  int16_t population = (int8_t)colony->population;
  if (population > player_index) {
    /* @casm loc=al */
    uint8_t byte_value = (uint8_t)value;
    /* @casm loc=si */
    int16_t offset = player_index;
    colony->profession[offset] = byte_value;
    /* @casm pad=nop */
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
  }
  /* @casm loc=ax */
  int16_t unit_idx = (int8_t)colony->population;
  unit_idx -= player_index;
  /* @casm form=neg */
  unit_idx = -unit_idx;
  unit_idx = find_nth_alive_colony_owner(unit_idx);
  (/* @casm form=imul loc=bx */ Unit[unit_idx]).profession = (uint8_t)value;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_state_nibble_tier.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06D84 size=72 locals="_pad, result" returns=result note="Returns tier 0-3 from get_state_nibble result (thresholds 4,8,15)." */
int16_t get_state_nibble_tier(int16_t index) {
  /* @casm loc=stack */
  int16_t result;
  /* @casm loc=ax */
  int16_t value = get_state_nibble(index);
  if (value >= 15) {
    result = 3;
    /* @casm pad=nop */
    return result;
  }
  if (value >= 8) {
    result = 2;
    /* @casm pad=nop */
    return result;
  }
  if (value >= 4) {
    result = 1;
    /* @casm pad=nop */
    return result;
  }
  result = 0;
  return result;
}

/* ── consume_food_for_unit.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06DCC size=206 locals="is_prof, result, profession, occupation" note="Determine production code for a colonist based on occupation/profession." */
int16_t consume_food_for_unit(int16_t colonist_slot) {
  /* @casm loc=stack */ int16_t is_prof;
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=stack */ int16_t profession;
  /* @casm loc=stack */ int16_t occupation;
  occupation = get_colony_status_at_rank(colonist_slot);
  {
    /* @casm loc=ax */ int16_t role = get_player_field_40(colonist_slot);
    profession = role;
    if (occupation > 19) goto outdoor;
    if (role == 28) profession = 19;
  }
  {
    /* @casm loc=ax */ int16_t code = (/* @casm form=far */ indoor_production_code(profession));
    /* @casm branch=near pad=nop */ goto store_code;
outdoor:
    {
      /* @casm loc=ax */ int16_t tmp = occupation;
      /* @casm form=imm16 */ tmp += 82;
      result = tmp;
    }
    {
      /* @casm loc=ax */ int16_t role_matches = occupation;
      if (/* @casm form=dir-rm */ profession != role_matches) goto false_match;
      role_matches = 1;
      /* @casm branch=short */ goto save_match;
false_match:
      /* @casm form=sub-zero */ role_matches = 0;
save_match:
      is_prof = role_matches;
    }
    if (profession == 21 && occupation == 23) {
      is_prof = 1;
    }
    if (is_prof == 0) {
      /* @casm loc=ax */ int16_t tmp = occupation;
      /* @casm form=imm16 */ tmp += 54;
      result = tmp;
    }
    if (occupation != 21 && occupation != 23) goto done;
    {
      /* @casm loc=ax */ int16_t delta = (int8_t)current_colony->population;
      delta -= colonist_slot;
      delta = -delta;
      delta = find_nth_alive_colony_owner(delta);
      colonist_slot = delta;
      {
        /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)delta * 28;
        if (consume_unit_type_bytes[uoff] != 9 && consume_unit_type_bytes[uoff] != 7) goto done;
      }
      {
        /* @casm loc=bx form=sub-zero */ uint16_t utype = (/* @casm form=imul */ Unit[delta]).type;
        code = /* @casm form=sub-zero */ (uint16_t)(/* @casm form=shift-add */ UnitTypeProdCode[utype]).production_code;
      }
    }
store_code:
    result = code;
  }
done:
  /* @casm pad=nop */ return result;
}

/* ── get_player_category.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06E9A size=70 locals=result returns=result note="Returns 0-3 category based on colonist slot vs current colony population and value threshold 19." */
int16_t get_player_category(int16_t player_index, int16_t value) {
  /* @casm loc=stack */
  int16_t result;
  /* @casm polarity=fallthrough-else */
  if (current_colony->population <= player_index) goto overflow;
  /* @casm polarity=fallthrough-else */
  if (value >= 19) goto indoor_high;
  result = 0;
  /* @casm pad=nop */
  return result;
indoor_high:
  result = 2;
  return result;
overflow:
  if (value >= 19) {
    result = 1;
    return result;
  }
  result = 3;
  return result;
}

#ifdef __CASM__
<include>../routines/set_game_flag_bit.casm</include>
#endif

/* ── assign_colonist_to_slot.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x06F18 size=782 save-regs=si locals="profession, action_type, amount, uint8_t building_buf[16], unit_index, colony_slot, center_tile_flag, prior_occupation, loop_idx, cargo_count, int16_t cargo_list[3], return_val, adj_building_type" note="Assigns a colonist to a colony slot: credits new production, dispatches unit action, debits old production." */
int16_t assign_colonist_to_slot(int16_t colonist_slot, int16_t building_type) {
  /* @casm loc=stack */ int16_t profession;
  /* @casm loc=stack */ int16_t action_type;
  uint8_t building_buf[16];
  /* @casm loc=stack */ int16_t colony_slot;
  /* @casm loc=stack */ int16_t center_tile_flag;
  /* @casm loc=stack */ int16_t prior_occupation;
  /* @casm loc=stack */ int16_t loop_idx;
  /* @casm loc=stack */ int16_t cargo_count;
  int16_t cargo_list[3];
  /* @casm loc=stack */ int16_t adj_building_type;
  /* @casm loc=stack init=uninit */ int16_t return_val;
  /* @casm loc=stack init=uninit */ int16_t amount;
  /* @casm loc=stack init=uninit */ int16_t unit_index;
  center_tile_flag = 0;
  {
    /* @casm loc=ax */ int16_t requested_building = building_type;
    adj_building_type = requested_building;
    if (/* @casm form=imm16 */ requested_building == 23) {
      adj_building_type = 21;
    }
  }
  {
    /* @casm loc=ax */ int16_t old_status = get_colony_status_at_rank(colonist_slot);
    prior_occupation = old_status;
    cargo_count = fill_production_slots(cargo_list, old_status);
  }
  loop_idx = 0;
  /* @casm branch=short pad=nop */ goto phase1_cond;

phase1_tools:
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_index * 28;
    amount = (int16_t)(uint16_t)assign_unit_tools[uoff];
  }
phase1_add:
  {
    /* @casm loc=ax */ int16_t add_amt = amount;
    /* @casm loc=si */ uint16_t ci = (uint16_t)loop_idx;
    ci = (uint16_t)cargo_list[ci];
    ci <<= 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    ((struct Colony *)(col + ci))->stock[0] += add_amt;
  }
  /* @casm form=inc */ ++loop_idx;
phase1_cond:
  {
    /* @casm loc=ax */ int16_t count = cargo_count;
    if (/* @casm form=dir-rm */ loop_idx >= count) goto initialize_building_buffer;
    {
      /* @casm loc=ax */ int16_t neg_rank = (int8_t)current_colony->population;
      neg_rank -= colonist_slot;
      neg_rank = -neg_rank;
      unit_index = find_nth_alive_colony_owner(neg_rank);
    }
    {
      /* @casm loc=si */ uint16_t ci = (uint16_t)loop_idx;
      /* @casm loc=ax */ uint16_t cargo_code = (uint16_t)cargo_list[ci];
      if (/* @casm form=imm16 */ cargo_code == 14) goto phase1_tools;
      if (cargo_code > 14) goto phase1_50;
      {
        /* @casm loc=al */ uint8_t c8 = (uint8_t)cargo_code;
        if (/* @casm form=or */ c8 == 0) goto phase1_zero;
        c8 -= 8;
        (void)c8;
      }
phase1_50:
      amount = 50;
      /* @casm branch=short pad=nop */ goto phase1_add;
phase1_zero:
      amount = 0;
      /* @casm branch=short pad=nop */ goto phase1_add;
    }
  }

initialize_building_buffer:
  (/* @casm form=far order=rtl */ crt_memset_and_labs(building_buf, 0, 16));
  {
    /* @casm loc=ax */ int16_t tools_q = current_colony->stock[14];
    {
      /* @casm loc=cx */ int16_t twenty = 20;
      tools_q = tools_q / twenty;
    }
    amount = tools_q;
    /* @casm form=imul */ tools_q = tools_q * 20;
    if (/* @casm form=imm16 */ tools_q > 100) {
      tools_q = 100;
    }
    building_buf[14] = (uint8_t)tools_q;
    {
      /* @casm loc=al */ uint8_t fifty = 50;
      building_buf[15] = fifty;
      building_buf[8] = fifty;
    }
  }
  {
    /* @casm loc=ax */ int16_t old_occupation = prior_occupation;
    if (/* @casm form=dir-rm */ building_type != old_occupation) {
      set_state_nibble(colonist_slot, 0);
    }
  }
  {
    /* @casm loc=ax */ int16_t action = get_player_category(colonist_slot, building_type);
    action_type = action;
    /* @casm branch=near */ if (/* @casm form=or */ action == 0) goto assign_to_existing_slot;
    /* @casm form=dec */ --action;
    /* @casm branch=near */ if (action == 0) goto case_1_existing_unit;
    /* @casm form=dec */ --action;
    /* @casm branch=near */ if (action == 0) goto case_2_create_unit;
  }

  /* case 3: gate colony (recruit immigrant) */
  {
    /* @casm loc=bx init=uninit */ struct Colony *gate_col;
    gate_col = current_colony;
    /* @casm branch=near */ if ((int8_t)gate_col->population >= 32) goto gate_full;
    {
      /* @casm loc=ax */ int16_t neg_rank = (int8_t)gate_col->population;
      neg_rank -= colonist_slot;
      neg_rank = -neg_rank;
      unit_index = find_nth_alive_colony_owner(neg_rank);
    }
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      col->rebel_divisor += 100;
      colony_slot = (int8_t)col->population;
      /* @casm form=inc */ ++col->population;
    }
    assign_colonist_to_slot_recurse(colony_slot, building_type);
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_index * 28;
      set_player_field_40(colony_slot, assign_unit_prof[uoff]);
    }
    update_recruited_unit_location(unit_index);
    return_val = colony_slot;
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      /* @casm branch=near */ if ((int8_t)col->population < 3) goto refresh_colony_census;
      /* @casm branch=near */ if (recruitment_gate_flag != 0) goto refresh_colony_census;
      /* @casm branch=near */ if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(col->nation, 9)) == 0) goto refresh_colony_census;
    }
    set_game_flag_bit(0, 1);
    /* @casm branch=near pad=nop */ goto refresh_colony_census;

assign_to_existing_slot:
    {
      /* @casm loc=al */ uint8_t btype = (uint8_t)building_type;
      /* @casm loc=bx */ struct Colony *col = current_colony;
      /* @casm loc=si */ int16_t slot = colonist_slot;
      col->occupation[slot] = btype;
      return_val = slot;
    }

reload_cargo_list:
    cargo_count = fill_production_slots(cargo_list, building_type);
    loop_idx = 0;
    /* @casm branch=near pad=nop */ goto phase3_cond;

case_2_create_unit:
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      /* @casm loc=ax */ int16_t new_unit = (/* @casm form=far order=rtl */ create_unit(
        get_nation_unit_type_simple(building_type),
        (/* @casm form=reuse-zero */ (uint16_t)col->nation),
        (/* @casm form=reuse-zero */ (uint16_t)col->x),
        (uint16_t)col->y
      ));
      unit_index = new_unit;
      if (/* @casm form=or */ new_unit < 0) goto reload_cargo_list;
      (/* @casm form=far */ update_unit_field_02(new_unit));
    }
    profession = get_player_field_40(colonist_slot);
    {
      /* @casm loc=al */ uint8_t prof8 = (uint8_t)profession;
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_index * 28;
      assign_unit_prof[uoff] = (int8_t)prof8;
      if (building_type == 20) {
        assign_unit_tools[uoff] = building_buf[14];
      }
    }
    copy_tile_assignments_forward(colonist_slot);
    {
      /* @casm loc=ax */ int16_t shared_ret = (int8_t)current_colony->population;
store_shared_ret:
      return_val = shared_ret;
refresh_colony_census:
      colony_census();
      /* @casm branch=near pad=nop */ goto reload_cargo_list;

case_1_existing_unit:
      {
        /* @casm loc=ax */ int16_t neg_rank = (int8_t)current_colony->population;
        neg_rank -= colonist_slot;
        neg_rank = -neg_rank;
        unit_index = find_nth_alive_colony_owner(neg_rank);
      }
      {
        /* @casm loc=al */ uint8_t utype = (uint8_t)get_nation_unit_type_simple(building_type);
        /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_index * 28;
        assign_unit_type[uoff] = utype;
        assign_unit_order[uoff] = 0;
        if (building_type == 20) {
          assign_unit_tools[uoff] = building_buf[14];
        }
      }
      assign_refresh_unit_budget(unit_index);
      shared_ret = colonist_slot;
      /* @casm branch=short */ goto store_shared_ret;
    }

gate_full:
    {
      /* @casm loc=ax */ int16_t max_slot = (int8_t)gate_col->population;
      /* @casm form=dec */ --max_slot;
      colony_slot = max_slot;
    }
    /* @casm branch=near pad=nop */ goto reload_cargo_list;
  }

phase3_inc:
  /* @casm form=inc */ ++loop_idx;
phase3_cond:
  {
    /* @casm loc=ax */ int16_t count = cargo_count;
    if (/* @casm form=dir-rm */ loop_idx >= count) goto check_colony_dissolution;
  }
  {
    /* @casm loc=si */ uint16_t ci = (uint16_t)loop_idx;
    ci = (uint16_t)cargo_list[ci];
    amount = (int16_t)(uint16_t)building_buf[ci];
    if (/* @casm form=or */ ci == 0) {
      center_tile_flag = (int16_t)ci;
    }
  }
  {
    /* @casm loc=si */ uint16_t ci = (uint16_t)loop_idx;
    ci = (uint16_t)cargo_list[ci];
    ci <<= 1;
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    /* @casm loc=ax */ int16_t stock = ((struct Colony *)(col + ci))->stock[0];
    stock -= amount;
    if (stock < 0) {
      /* @casm form=sub-zero */ stock = 0;
    }
    ((struct Colony *)(col + ci))->stock[0] = stock;
  }
  /* @casm branch=short pad=nop */ goto phase3_inc;

check_colony_dissolution:
  if (current_colony->population == 0) {
    colony_dissolved_flag = 1;
  }
  return return_val;
}

/* ── count_colonists_by_occupation.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07226 size=53 locals="count, slot_idx" note="Count colonists whose occupation matches the given type." pad-after=1 */
int16_t count_colonists_by_occupation(int16_t occupation_type) {
  /* @casm loc=ax form=sub-zero */
  int16_t zero = 0;
  int16_t count = zero;
  int16_t slot_idx = zero;
  /* @casm loop=bottom-test */
  while (current_colony->population > slot_idx) {
    if (get_colony_status_at_rank(slot_idx) == occupation_type) {
      /* @casm form=inc */
      ++count;
    }
    /* @casm form=inc */
    ++slot_idx;
  }
  return count;
}

/* ── count_colonists_by_profession.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0725C size=53 locals="count, slot_idx" note="Count colonists whose profession matches the given type." pad-after=1 */
int16_t count_colonists_by_profession(int16_t profession_type) {
  /* @casm loc=ax form=sub-zero */
  int16_t zero = 0;
  int16_t count = zero;
  int16_t slot_idx = zero;
  /* @casm loop=bottom-test */
  while (current_colony->population > slot_idx) {
    if (get_player_field_40(slot_idx) == profession_type) {
      /* @casm form=inc */
      ++count;
    }
    /* @casm form=inc */
    ++slot_idx;
  }
  return count;
}

/* ── count_active_professionals.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07292 size=72 locals="count, slot_idx, _pad, profession" note="Count colonists actively working in their trained profession (prof < 19, prof == occ)." */
int16_t count_active_professionals(void) {
  /* @casm loc=stack */ int16_t profession;
  /* @casm loc=ax form=sub-zero */
  int16_t zero = 0;
  int16_t count = zero;
  int16_t slot_idx = zero;
  /* @casm loop=bottom-test */
  while (current_colony->population > slot_idx) {
    // Stack slot preserves trained profession across the occupation lookup.
    profession = get_player_field_40(slot_idx);
    /* @casm loc=ax */
    int16_t occupation = get_colony_status_at_rank(slot_idx);
    if (profession < 19) {
      if (profession == occupation) {
        /* @casm form=inc */
        ++count;
      }
    }
    /* @casm form=inc */
    ++slot_idx;
  }
  return count;
}

/* ── find_nth_colonist_by_occupation.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x072DA size=75 save-regs=si locals="slot_idx, match_count, result" note="Find the Nth colonist slot matching occupation_type, or -1 if not found." pad-after=1 */
int16_t find_nth_colonist_by_occupation(int16_t occupation_type, int16_t n) {
  /* @casm loc=stack */ int16_t slot_idx;
  /* @casm loc=stack */ int16_t match_count;
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=ax */ int16_t value = -1;
  /* @casm loc=bx */ struct Colony *colony;
  /* @casm loc=si */ int16_t slot;
  result = value;
  match_count = value;
  slot_idx = 0;
  /* @casm pad=nop */ goto test;
search:
  colony = current_colony;
  value = colony->population;
  if (value <= slot_idx) goto finish;
  {
    /* @casm loc=al */ uint8_t target = (uint8_t)occupation_type;
    slot = slot_idx;
    if (/* @casm form=dir-rm */ ((struct Colony *)((uint8_t *)colony + slot))->occupation[0] != target) goto next;
  }
  value = n;
  /* @casm form=inc */ ++match_count;
  if (match_count != value) goto next;
  result = slot;
next:
  /* @casm form=inc */ ++slot_idx;
test:
  if (result < 0) goto search;
finish:
  return result;
}

/* ── get_colony_random_tile.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x07326 size=52 locals="_pad, _pad2" note="Random tile near current colony." */
void get_colony_random_tile(void)
#else
int16_t get_colony_random_tile(void)
#endif
{
  seed_random_tile(colony_tile_seed);
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm loc=ax */ uint16_t y256;
    {
      /* @casm loc=ah */ uint8_t hi = col->y;
      /* @casm loc=al form=sub-zero */ uint8_t lo = 0;
      y256 = casm_make16(hi, lo);
    }
    {
      /* @casm wide=dx:ax */ uint32_t offset = (uint32_t)(int32_t)(int16_t)y256;
      /* @casm loc=cx form=sub-zero */ uint16_t xw = col->x;
      offset += (uint32_t)xw;
      offset += colony_tile_seed_base;
      (/* @casm form=reset-sp */ map_tile_lookup_32(offset));
    }
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── follow_chain_to_end.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0735A size=44 note="Follow stride-12 chain to end, return last index." */
int16_t follow_chain_to_end(int16_t start_index) {
  /* @casm loc=bx */
  int16_t record_offset;
  /* @casm polarity=fallthrough-else */
  if (start_index < 0) goto done;
  /* @casm pad=nop */
  goto test_link;
follow:
  start_index = follow_chain_to_end_link_bytes[record_offset];
test_link:
  record_offset = start_index;
  /* @casm form=shift-add */
  record_offset *= 12;
  /* @casm polarity=fallthrough-else */
  if (follow_chain_to_end_link_bytes[record_offset] >= 0) goto follow;
done:
  return start_index;
}

/* ── get_byte_02CA.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07386 size=14 locals=2 note="Returns sign-extended byte from DS:0x02CA+index." */
int16_t get_byte_02CA(int16_t index) {
  return signed_lookup_02ca[index];
}

/* ── get_colonist_cargo_type.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07394 size=66 locals=result note="Follow chain → flag bit check → 12-stride table → cargo type or -1." */
int16_t get_colonist_cargo_type(int16_t slot) {
  int16_t result = (int16_t)0xFFFF;
  /* @casm loc=ax */
  int16_t chain_tail = follow_chain_to_end(slot);
  slot = chain_tail;
  chain_tail = get_colony_flag_bit_cur(chain_tail);
  /* @casm form=or */
  if (chain_tail != 0) {
    /* @casm loc=bx */
    int16_t index = slot;
    chain_tail = (/* @casm form=shift-add */ BuildingRecord[index]).cargo_map_index;
    chain_tail = building_cargo_map[chain_tail];
    result = chain_tail;
  }
  return result;
}

/* ── find_colonist_by_cargo.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x073D6 size=66 locals="_pad, result" note="Flag bit check → 12-stride table → reverse-match against slot. Returns ptr or -1." */
int16_t find_colonist_by_cargo(int16_t slot) {
  /* @casm loc=stack */ int16_t result;
  result = -1;
  if (/* @casm form=or */ get_colony_flag_bit_cur(slot) == 0) goto finish;
  /* @casm loc=bx */ int16_t building_index = slot;
  /* @casm loc=ax */ int16_t cargo = (/* @casm form=shift-add */ BuildingRecord[building_index]).cargo_map_index;
  cargo = building_cargo_map[cargo];
  /* @casm loc=bx */ int16_t cargo_index = cargo;
  /* @casm loc=al */ uint8_t requested = (uint8_t)slot;
  if (/* @casm form=dir-rm */ (uint8_t)cargo_building_map[cargo_index] != requested) goto finish;
  result = cargo_index;
finish:
  return result;
}

/* ── count_colonies_with_alive_owners.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07418 size=94 locals="slot_02, slot_04, slot_06" note="Returns negated count of alive-owner colonies (primary path) or alternate lookup result." */
int16_t count_colonies_with_alive_owners(int16_t colony_group) {
    /* @casm frame=enter */
  /* @casm loc=stack */ int16_t slot_02;
  /* @casm loc=stack */ int16_t slot_06;
    /* @casm loc=ax */ int16_t cursor;
    slot_02 = 0;
    if (/* @casm form=or */ alive_group_check(colony_group) != 0) goto alternate;
    cursor = colony_iteration_cursor;
    goto test;
  count:;
    if (/* @casm form=or */ colony_owner_is_alive(cursor) == 0) goto advance;
    /* @casm form=inc */ ++slot_02;
  advance:;
    cursor = /* @casm form=far */ get_unit_next_link(slot_06);
  test:;
    slot_06 = cursor;
    if (/* @casm form=or */ cursor >= 0) goto count;
    /* @casm form=neg */ slot_02 = -slot_02;
    return slot_02;
  alternate:;
    cursor = get_byte_02CA(colony_group);
    if (/* @casm form=or */ cursor < 0) goto finish;
    #ifdef __CASM__
    slot_02 = count_workers_by_status(cursor);
#else
    slot_02 = count_colonists_by_occupation(cursor);
#endif
  finish:;
    /* @casm pad=nop */ return slot_02;
}

/* ── get_colonist_chain_depth.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07476 size=62 locals="_pad, depth" */
int16_t get_colonist_chain_depth(int16_t slot_index) {
  /* @casm loc=stack */
  int16_t depth = 0;
  if (slot_index >= 0) {
    /* @casm loc=ax */
    int16_t flag = get_building_type(slot_index);
    if (/* @casm form=or */ flag >= 0) {
      depth = 1;
      flag = (/* @casm form=shift-add */ BuildingRecord[flag]).next_flag;
      if (/* @casm form=or */ flag >= 0) {
        depth = 2;
      }
    }
  }
  return depth;
}

/* ── get_colony_slot_limits.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x074B4 size=65 locals="_pad, step, hard_cap" note="Return hard cap 200; optionally write soft/step caps via out-params." */
int16_t get_colony_slot_limits(int16_t *out_soft, int16_t *out_hard) {
  /* @casm loc=stack */ int16_t step;
  /* @casm loc=stack */ int16_t hard_cap;
  step = 20;
  hard_cap = 200;
  if (out_hard != 0) {
    out_hard[0] = 20;
  }
  if (out_soft != 0) {
    /* @casm loc=ax */
    int16_t soft = sprite_resource->descriptor23_width;
    /* @casm form=inc */
    ++soft;
    soft *= step;
    /* @casm form=dec */
    --soft;
    if (soft > 118) {
      soft = 118;
    }
    out_soft[0] = soft;
  }
  return hard_cap;
}

#ifdef __CASM__
    nop                                                  ; 0x074F5
#endif

/* ── find_tile_by_cargo_type.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x074F6 size=85 locals="row, col, found" note="Scan 5×5 colony grid for tile matching cargo type." */
int16_t find_tile_by_cargo_type(int16_t cargo, int16_t *out_row, int16_t *out_col)
#else
static int16_t seg002_find_tile_by_cargo_type_impl(int16_t cargo, int16_t *out_row, int16_t *out_col)
#endif
{
  /* @casm loc=stack */ int16_t row;
  /* @casm loc=stack */ int16_t col;
  /* @casm loc=stack */ int16_t found;
  /* @casm loc=ax form=sub-zero */ int16_t initial = 0;
  found = initial;
  col = initial;
  goto test_col;
inc_row:
  /* @casm form=inc */ ++row;
test_row:
  if (row >= 5) goto inc_col;
  /* @casm loc=al */ int8_t tile_cargo = get_colony_field_70(row, col);
  if (tile_cargo != (int8_t)cargo) goto inc_row;
  /* @casm loc=ax */ int16_t selected_row = row;
  *out_row = selected_row;
  /* @casm loc=ax */ int16_t selected_col = col;
  *out_col = selected_col;
  found = 1;
  goto inc_row;
inc_col:
  /* @casm form=inc */ ++col;
test_col:
  if (col >= 5) goto done;
  row = 0;
  goto test_row;
done:
  return found;
}
#ifndef __CASM__
int16_t find_tile_by_cargo_type(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
  int16_t row = 0, col = 0;
  (void)arg_1; (void)arg_2;
  return seg002_find_tile_by_cargo_type_impl(arg_0, &row, &col);
}
#endif

#ifdef __CASM__
    nop                                                  ; 0x0754B
#endif

/* ── clear_tile_for_cargo.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0754C size=40 locals="row, col" note="Find tile with cargo type and clear its assignment." */
void clear_tile_for_cargo(int16_t cargo)
#else
int16_t clear_tile_for_cargo(int16_t cargo)
#endif
{
  int16_t row;
  int16_t col;
  {
    /* @casm loc=ax */ int16_t *col_ptr = &col;
    /* @casm loc=cx */ int16_t *row_ptr = &row;
    if (/* @casm form=or */ (/* @casm order=rtl */ 
#ifdef __CASM__
      find_tile_by_cargo_type(cargo, row_ptr, col_ptr)
#else
      seg002_find_tile_by_cargo_type_impl(cargo, row_ptr, col_ptr)
#endif
) != 0) {
      (/* @casm form=reset-sp */ assign_colonist_to_tile(row, col, -1));
    }
  }
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── get_field_slot_cargo.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07574 size=58 locals="result, slot_index" note="Resolves a 5x5 grid position to cargo type; writes profession to *out_cargo_ptr. Returns -1 if no slot." */
int16_t get_field_slot_cargo(int16_t col, int16_t row, int16_t *out_cargo_ptr) {
  int16_t result = (int16_t)0xFFFF;
  int16_t slot_value = (int8_t)get_colony_field_70(col, row);
  int16_t slot_index = slot_value;
  /* @casm form=or */
  if (slot_value >= 0) {
    slot_value = get_colony_status_at_rank(slot_value);
    result = slot_value;
    slot_value = get_player_field_40(slot_index);
    *out_cargo_ptr = slot_value;
  }
  return result;
}

#ifdef __CASM__
<include>../routines/is_unit_in_prof_range.casm</include>
#endif

/* ── count_units_in_prof_range.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x075EE size=67 locals="count, idx" note="Sums is_unit_in_prof_range over 8 neighbour tiles. Returns total count." pad-after=1 */
int16_t count_units_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof) {
  /* @casm loc=stack */
  int16_t count;
  /* @casm loc=stack */
  int16_t idx;
  {
    /* @casm loc=ax form=sub-zero */
    int16_t initial = 0;
    count = initial;
    idx = initial;
  }
  /* @casm loop=bottom-test */
  while (idx < 8) {
    count += (/* @casm order=rtl */ is_unit_in_prof_range(
      x_offsets[idx] + col,
      y_offsets[idx] + row,
      min_prof, max_prof));
    /* @casm form=inc */
    ++idx;
  }
  return count;
}

/* ── is_tile_improvement_flag_set.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x07632 size=56 locals=result note="Checks tile improvement flags against mask. Returns 1 if coordinate valid and flag set." */
int16_t is_tile_improvement_flag_set(int16_t col, int16_t row, uint8_t flag_mask) {
  int16_t result = 0;
  /* @casm form=or */
  if (check_bounds_2d(col, row) != 0) {
    if (((uint8_t)screen_read_b(col, row) & (uint8_t)flag_mask) != 0) {
      result = 1;
    }
  }
  return result;
}

/* ── count_tile_improvement_flags.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0766A size=64 locals="count, idx" note="Sums is_tile_improvement_flag_set over 8 neighbour tiles." */
int16_t count_tile_improvement_flags(int16_t col, int16_t row, int16_t flag_mask) {
  /* @casm loc=stack */
  int16_t count;
  /* @casm loc=stack */
  int16_t idx;
  {
    /* @casm loc=ax form=sub-zero */
    int16_t initial = 0;
    count = initial;
    idx = initial;
  }
  /* @casm loop=bottom-test */
  while (idx < 8) {
    count += (/* @casm order=rtl */ is_tile_improvement_flag_set(
      x_offsets[idx] + col,
      y_offsets[idx] + row,
      (uint8_t)flag_mask));
    /* @casm form=inc */
    ++idx;
  }
  /* @casm pad=nop */
  return count;
}

/* ── get_terrain_production_bonus.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x076AA size=241 locals=bonus note="Special resource and occupation yield adjustment." pad-after=1 */
int16_t get_terrain_production_bonus(enum SpecialResource resource_type, enum FieldOccupation occupation) {
  int16_t bonus = 0;
  if (resource_type == RESOURCE_FOOD_FUR && occupation == OCC_FARMING) {
    bonus = 2;
  }
  if (resource_type == RESOURCE_FOOD_BONUS_A && occupation == OCC_FARMING) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_FOOD_BONUS_B && occupation == OCC_FARMING) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_FOOD_FUR && occupation == OCC_FUR_TRAPPING) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_FUR && occupation == OCC_FUR_TRAPPING) {
    /* @casm form=imm8 */
    bonus += 3;
  }
  if (resource_type == RESOURCE_COTTON_SITE && occupation == OCC_COTTON_PLANTING) {
    bonus = (int16_t)0xFFFF;
  }
  if (resource_type == RESOURCE_TOBACCO_SITE && occupation == OCC_TOBACCO_PLANTING) {
    bonus = (int16_t)0xFFFF;
  }
  if (resource_type == RESOURCE_SUGAR_SITE && occupation == OCC_SUGAR_PLANTING) {
    bonus = (int16_t)0xFFFF;
  }
  if (resource_type == RESOURCE_TIMBER && occupation == OCC_LUMBERJACK) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_ORE_SILVER && occupation == OCC_ORE_MINING) {
    /* @casm form=imm8 */
    bonus += 3;
  }
  if (resource_type == RESOURCE_ORE && occupation == OCC_ORE_MINING) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_ORE_SILVER && occupation == OCC_SILVER_MINING) {
    /* @casm form=inc */
    ++bonus;
  }
  if (resource_type == RESOURCE_SILVER && occupation == OCC_SILVER_MINING) {
    /* @casm form=imm8 */
    bonus += 2;
  }
  if (resource_type == RESOURCE_FISH && occupation == OCC_FISHING) {
    /* @casm form=imm8 */
    bonus += 3;
  }
  return bonus;
}

/* ── compute_field_production.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0779C size=1120 save-regs=si locals="worker_count, world_col, world_row, is_indian_convert, prod_multiplier, rebel_sentiment_pct, rebel_divisor, terrain_modifier, enum FieldOccupation field_occupation, is_farming_or_fishing, same_cargo, enum SpecialResource resource_type, unit_bonus, rebel_pct_raw, terrain_type, slot_profession, slot_index_2, base_prod, uint8_t tile_data @bp-0x26, is_plowed, local_cargo" note="Full tile production calculation: terrain × cargo × rebel sentiment × bonuses." */
int16_t compute_field_production(int16_t col, int16_t row, int16_t *out_cargo_ptr, int16_t flag) {
  /* @casm loc=stack */ int16_t worker_count;
  /* @casm loc=stack */ int16_t world_col;
  /* @casm loc=stack */ int16_t world_row;
  /* @casm loc=stack */ int16_t is_indian_convert;
  /* @casm loc=stack */ int16_t prod_multiplier;
  /* @casm loc=stack */ int16_t rebel_sentiment_pct;
  /* @casm loc=stack */ int16_t rebel_divisor;
  /* @casm loc=stack */ int16_t terrain_modifier;
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t field_occupation;
#else
  enum FieldOccupation field_occupation;
#endif
  /* @casm loc=stack */ int16_t is_farming_or_fishing;
  /* @casm loc=stack */ int16_t same_cargo;
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t resource_type;
#else
  enum SpecialResource resource_type;
#endif
  /* @casm loc=stack */ int16_t unit_bonus;
  /* @casm loc=stack */ int16_t rebel_pct_raw;
  /* @casm loc=stack */ int16_t terrain_type;
  /* @casm loc=stack */ int16_t slot_profession;
  /* @casm loc=stack */ int16_t slot_index_2;
  /* @casm loc=stack */ int16_t base_prod;
  /* @casm loc=stack */ uint8_t tile_data;
  /* @casm loc=stack */ int16_t is_plowed;
  /* @casm loc=stack */ int16_t local_cargo;
  {
    /* @casm loc=ax form=sub-zero */ int16_t initial = 0;
    base_prod = initial;
    is_farming_or_fishing = initial;
    is_plowed = initial;
  }
  {
    /* @casm loc=ax */ int16_t slot_cargo = get_field_slot_cargo(col, row, &local_cargo);
    field_occupation = slot_cargo;
    *out_cargo_ptr = slot_cargo;
    /* @casm branch=near */ if (/* @casm form=or */ slot_cargo < 0) goto return_yield;
  }
  {
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    /* @casm loc=ax init=uninit */ int16_t coord_x;
    /* @casm loc=ax init=uninit */ int16_t coord_y;
    /* @casm loc=al */ uint8_t raw_tile = (uint8_t)(/* @casm order=rtl */ get_tile_data(
      (world_col = (coord_x = (/* @casm form=dec */ ((/* @casm form=dec */ ((int16_t)((uint16_t)col_ptr->x + (uint16_t)col) - 1)) - 1)))),
      (world_row = (coord_y = (/* @casm form=dec */ ((/* @casm form=dec */ ((int16_t)((uint16_t)col_ptr->y + (uint16_t)row) - 1)) - 1))))
    ));
    tile_data = raw_tile;
    terrain_type = get_terrain_type_index((uint16_t)raw_tile);
  }
  resource_type = (/* @casm form=far */ get_tile_resource_type(world_col, world_row));
  {
    /* @casm loc=si */ uint16_t terrain_offset = (uint16_t)terrain_type;
    terrain_offset <<= 4;
    /* @casm loc=bx */ int16_t cargo_index = field_occupation;
    /* @casm loc=ax */ int16_t prod = cfp_prod_table[(uint16_t)cargo_index + terrain_offset];
    base_prod = prod;
    /* @casm branch=near */ if (/* @casm form=or */ prod == 0) goto clamp_base_prod;
    if (cargo_index < 8) goto check_fur_bonus;
  }
  {
    /* @casm loc=ax */ int16_t workers = count_units_in_prof_range(world_col, world_row, PROF_INDENTURED_SERVANT, PROF_PETTY_CRIMINAL);
    worker_count = workers;
    if (/* @casm form=imm16 */ workers < 8) goto fewer_than_eight;
    base_prod -= 2;
    /* @casm branch=short */ goto check_fur_bonus;
fewer_than_eight:
    if (/* @casm form=imm16 */ workers < 6) goto fewer_than_six;
    /* @casm form=dec */ --base_prod;
    /* @casm branch=short */ goto check_fur_bonus;
fewer_than_six:
    if (/* @casm form=imm16 */ workers >= 6) goto fewer_than_four;
    /* @casm form=inc */ ++base_prod;
    /* @casm branch=short */ goto check_fur_bonus;
fewer_than_four:
    if (/* @casm form=imm16 */ workers >= 4) goto fewer_than_three;
    base_prod += 2;
    /* @casm branch=short pad=nop */ goto check_fur_bonus;
fewer_than_three:
    if (/* @casm form=imm16 */ workers >= 3) goto fewer_than_one;
    base_prod += 3;
    /* @casm branch=short pad=nop */ goto check_fur_bonus;
fewer_than_one:
    if (/* @casm form=imm16 */ workers >= 1) goto check_fur_bonus;
    base_prod += 4;
  }
check_fur_bonus:
  if (field_occupation == OCC_FUR_TRAPPING) {
    if (((uint8_t)get_tile_flags(world_col, world_row) & 0x0A) != 0) {
      /* @casm form=inc */ ++base_prod;
    }
    if ((tile_data & 0x40) != 0) {
      /* @casm form=inc */ ++base_prod;
      if ((tile_data & 0x80) != 0) {
        /* @casm form=inc */ ++base_prod;
      }
    }
  }
clamp_base_prod:
  {
    /* @casm loc=ax */ int16_t checked_prod = base_prod;
    if (/* @casm form=or */ checked_prod < 0) {
      /* @casm form=sub-zero */ checked_prod = 0;
    }
    base_prod = checked_prod;
  }
  {
    /* @casm loc=ax */ int16_t slot_value = (int8_t)get_colony_field_70(col, row);
    slot_index_2 = slot_value;
    slot_value = get_player_field_40(slot_value);
    slot_profession = slot_value;
    if (slot_value == field_occupation) {
      slot_value = 1;
    } else {
      /* @casm form=sub-zero */ slot_value = 0;
    }
    same_cargo = slot_value;
  }
  {
    /* @casm loc=ax */ int16_t converted;
    if (slot_profession != 27) goto not_convert;
    converted = 1;
    /* @casm branch=short */ goto save_convert_flag;
not_convert:
    /* @casm form=sub-zero */ converted = 0;
save_convert_flag:
    is_indian_convert = converted;
  }
  if (field_occupation == OCC_FARMING || field_occupation == OCC_FISHING) {
    is_farming_or_fishing = 1;
  } else {
    is_farming_or_fishing = 0;
  }
  {
    /* @casm loc=ax */ int16_t rebel_percent = calc_colony_rebel_percent();
    rebel_pct_raw = rebel_percent;
    /* @casm loc=cx */ int16_t non_rebel = 100;
    non_rebel -= rebel_percent;
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    /* @casm loc=ax */ int16_t population = (int8_t)col_ptr->population;
    population = population * non_rebel;
    /* @casm form=imm16 */ population += 50;
    {
      /* @casm loc=cx */ int16_t hundred = 100;
      population = population / hundred;
    }
    rebel_sentiment_pct = population;
    if (col_ptr->nation >= 4) goto ai_divisor;
    {
      /* @casm loc=ax */ uint16_t nat = col_ptr->nation;
      /* @casm loc=bx form=imul */ uint16_t poff = nat * 52;
      if (/* @casm form=dir-rm */ cfp_player_ctrl[poff] != (uint8_t)0) goto ai_divisor;
    }
    {
      /* @casm loc=ax form=reuse-zero */ int16_t inf = difficulty;
      /* @casm form=imm16 */ inf -= 10;
      inf = -inf;
      rebel_divisor = inf;
      /* @casm branch=short */ goto check_rebel_clear;
    }
ai_divisor:
    rebel_divisor = 10;
  }
check_rebel_clear:
  {
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    if (col_ptr->nation >= 4) goto clear_rebel_sentiment;
    /* @casm loc=ax */ uint16_t nat = col_ptr->nation;
    /* @casm loc=bx form=imul */ uint16_t poff = nat * 52;
    if (/* @casm form=dir-rm */ cfp_player_ctrl[poff] == (uint8_t)0) goto apply_rebel_bonus;
  }
clear_rebel_sentiment:
  rebel_sentiment_pct = 0;
apply_rebel_bonus:
  {
    /* @casm loc=ax */ int16_t applied_bonus = -(rebel_sentiment_pct / rebel_divisor);
    unit_bonus = applied_bonus;
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    if ((col_ptr->production_bonus_flags & 4) != 0) {
      /* @casm form=inc */ ++applied_bonus;
      unit_bonus = applied_bonus;
    }
    if ((col_ptr->production_bonus_flags & 2) != 0) {
      /* @casm form=inc */ ++unit_bonus;
    }
  }
  if (base_prod != 0) {
    if (unit_bonus > 0) {
      base_prod += unit_bonus;
    }
  }
  if (same_cargo == 0) goto apply_terrain_modifier;
  if (base_prod == 0) goto apply_terrain_modifier;
  if (is_farming_or_fishing == 0) goto double_expert_yield;
  base_prod += 2;
  if (unit_bonus <= 0) goto apply_terrain_modifier;
  base_prod += unit_bonus;
  /* @casm branch=short pad=nop */ goto apply_terrain_modifier;
double_expert_yield:
  base_prod <<= 1;
apply_terrain_modifier:
  {
    /* @casm loc=bx */ int16_t *ocp = out_cargo_ptr;
    terrain_modifier = (/* @casm order=rtl */ get_terrain_production_bonus(resource_type, *ocp));
  }
  if (resource_type == RESOURCE_FISH) {
    if (base_prod <= 0) {
      terrain_modifier = 0;
    }
  }
  if (terrain_modifier >= 0) goto add_terrain_modifier;
  base_prod <<= 1;
  /* @casm branch=short pad=nop */ goto terrain_modifier_done;
add_terrain_modifier:
  if (same_cargo != 0) {
    terrain_modifier <<= 1;
  }
  base_prod += terrain_modifier;
terrain_modifier_done:
  if (resource_type == RESOURCE_ORE_SILVER) {
    /* @casm loc=bx */ int16_t *ocp = out_cargo_ptr;
    if (*ocp == OCC_ORE_MINING) {
      /* @casm form=inc */ ++resource_work_tally;
    }
    if (*ocp == OCC_SILVER_MINING) {
      resource_work_tally += 2;
    }
  }
  if (resource_type == RESOURCE_SILVER) {
    /* @casm loc=bx */ int16_t *ocp = out_cargo_ptr;
    if (*ocp == OCC_SILVER_MINING) {
      /* @casm form=inc */ ++resource_work_tally;
    }
  }
  {
    /* @casm loc=bx */ int16_t *ocp = out_cargo_ptr;
    if (*ocp != 7) goto apply_lumber_bonus;
  }
  if (resource_type != -1) goto apply_lumber_bonus;
  if (((uint8_t)get_tile_flags(world_col, world_row) & 0x04) != 0) goto silver_recheck;
  is_plowed = 1;
silver_recheck:
  {
    /* @casm loc=bx */ int16_t *ocp = out_cargo_ptr;
    if (*ocp != 7) goto apply_lumber_bonus;
  }
  if (((uint8_t)get_tile_flags(world_col, world_row) & 0x04) != 0) goto apply_lumber_bonus;
  if (base_prod == 0) goto apply_lumber_bonus;
  if (((uint8_t)get_tile_flags(world_col, world_row) & 0x0A) != 0) goto silver_skip;
  if (same_cargo == 0) goto clear_silver_yield;
silver_skip:
  base_prod = 1;
  /* @casm branch=short pad=nop */ goto apply_lumber_bonus;
clear_silver_yield:
  base_prod = 0;
apply_lumber_bonus:
  if (field_occupation == OCC_LUMBERJACK) {
    base_prod <<= 1;
  }
  /* @casm branch=near */ if (base_prod <= 0) goto apply_colony_flag_bonus;
  /* @casm branch=near */ if (is_plowed != 0) goto apply_colony_flag_bonus;
  prod_multiplier = 1;
  if ((same_cargo != 0 && is_farming_or_fishing == 0) || field_occupation == OCC_LUMBERJACK) {
    prod_multiplier = 2;
  }
  terrain_modifier = 0;
  if (field_occupation == OCC_FARMING) {
    terrain_modifier = prod_multiplier;
  }
  if (((uint8_t)get_tile_flags(world_col, world_row) & 0x0A) != 0) {
    if (field_occupation > OCC_COTTON_PLANTING) {
      terrain_modifier += prod_multiplier;
    }
  }
  if (((uint8_t)get_tile_flags(world_col, world_row) & 0x40) != 0) {
    if (field_occupation <= OCC_COTTON_PLANTING) {
      terrain_modifier += prod_multiplier;
    }
  }
  if ((tile_data & 0x40) != 0) {
    /* @casm loc=ax */ int16_t bonus_multiplier = prod_multiplier;
    terrain_modifier += bonus_multiplier;
    if ((tile_data & 0x80) != 0 && terrain_modifier == bonus_multiplier) {
      terrain_modifier += bonus_multiplier;
    }
  }
  base_prod += terrain_modifier;
apply_colony_flag_bonus:
  if (field_occupation >= OCC_FISHING) {
    /* @casm loc=ax */ int16_t colony_flag = get_colony_flag_bit_cur(6);
    if (/* @casm form=or */ colony_flag == 0) {
      base_prod = colony_flag;
    }
  }
  if (field_occupation == OCC_FUR_TRAPPING) {
    if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(current_colony->nation, 8)) != 0) {
      base_prod <<= 1;
    }
  }
  if (is_indian_convert != 0 && base_prod > 0) {
    if (field_occupation == OCC_FARMING || field_occupation == OCC_TOBACCO_PLANTING || field_occupation == OCC_COTTON_PLANTING ||
    field_occupation == OCC_SUGAR_PLANTING || field_occupation == OCC_FUR_TRAPPING || field_occupation >= OCC_FISHING) {
      /* @casm form=inc */ ++base_prod;
    }
  }
  {
    /* @casm loc=ax */ int16_t clamped = base_prod;
    if (/* @casm form=or */ clamped < 0) {
      /* @casm form=sub-zero */ clamped = 0;
    }
    base_prod = clamped;
  }
  if (flag != 0) {
    if (field_occupation >= OCC_FISHING) {
      *out_cargo_ptr = 0;
    }
  }
  if (base_prod != 0 && unit_bonus < 0) {
    base_prod += unit_bonus;
    {
      /* @casm loc=ax */ int16_t clamped_prod = base_prod;
      if (/* @casm form=or */ clamped_prod < 0) {
        /* @casm form=sub-zero */ clamped_prod = 0;
      }
      base_prod = clamped_prod;
    }
  }
return_yield:
  return base_prod;
}

/* ── calc_cargo_production_score.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x07BFC size=550 locals="building_type, _pad04, score, rebel_factor, divisor, building_chain_count, flag_bonus, _pad10, base_tier, player_field, status_rank, category, _pad1A, same_player" note="Score cargo for production decisions; factors in rebels, buildings, founding fathers." */
int16_t calc_cargo_production_score(int16_t rank, int16_t *out_category)
#else
int16_t seg002_calc_cargo_production_score_ptr(int16_t rank, int16_t *out_category)
#endif
{
  /* @casm loc=stack */ int16_t building_type;
  /* @casm loc=stack */ int16_t score;
  /* @casm loc=stack */ int16_t rebel_factor;
  /* @casm loc=stack */ int16_t divisor;
  /* @casm loc=stack */ int16_t building_chain_count;
  /* @casm loc=stack */ int16_t flag_bonus;
  /* @casm loc=stack */ int16_t base_tier;
  /* @casm loc=stack */ int16_t player_field;
  /* @casm loc=stack */ int16_t status_rank;
  /* @casm loc=stack */ int16_t category;
  /* @casm loc=stack */ int16_t same_player;
  status_rank = get_colony_status_at_rank(rank);
  {
    /* @casm loc=ax */ int16_t pf = get_player_field_40(rank);
    player_field = pf;
    if (pf != status_rank) goto not_same;
    pf = 1;
    /* @casm branch=short */ goto store_same;
not_same:
    /* @casm form=sub-zero */ pf = 0;
store_same:
    same_player = pf;
  }
  {
    /* @casm loc=ax */ int16_t rebel_pct = calc_colony_rebel_percent();
    /* @casm loc=cx */ int16_t loyal_pct = 100;
    loyal_pct -= rebel_pct;
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      /* @casm loc=ax */ int16_t prod = (int16_t)(int8_t)col->population * loyal_pct;
      /* @casm form=imm16 */ prod += 50;
      rebel_factor = prod / 100;
      if (col->nation >= 4) goto default_divisor;
      {
        /* @casm loc=ax form=sub-zero */ uint16_t nation = col->nation;
        /* @casm loc=bx form=imul */ uint16_t poff = nation * 52;
        /* @casm loc=ah */ uint8_t zero_hi = (uint8_t)(nation >> 8);
        if (/* @casm form=dir-rm */ player_control_table[poff] != zero_hi) goto default_divisor;
        {
          /* @casm loc=al */ uint8_t d = difficulty;
          /* @casm loc=ax */ int16_t diff_val = (int16_t)casm_make16(zero_hi, d);
          /* @casm form=imm16 */ diff_val -= 10;
          diff_val = -diff_val;
          divisor = diff_val;
        }
        /* @casm pad=nop */ goto check_ai_rebel;
      }
    }
  }
default_divisor:
  divisor = 10;
check_ai_rebel:
  {
    /* @casm loc=bx */ struct Colony *colony = current_colony;
    if (colony->nation >= 4) goto zero_rebel;
    {
      /* @casm loc=ax form=sub-zero */ uint16_t nation = colony->nation;
      /* @casm loc=bx form=imul */ uint16_t poff = nation * 52;
      /* @casm loc=ah */ uint8_t zero_hi = (uint8_t)(nation >> 8);
      if (/* @casm form=dir-rm */ player_control_table[poff] == zero_hi) goto keep_rebel;
    }
  }
zero_rebel:
  rebel_factor = 0;
keep_rebel:
  {
    /* @casm loc=ax */ int16_t bonus = -(rebel_factor / divisor);
    flag_bonus = bonus;
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      if ((col->production_bonus_flags & 4) != 0) {
        /* @casm form=inc */ ++bonus;
        flag_bonus = bonus;
      }
      if ((col->production_bonus_flags & 2) != 0) {
        /* @casm form=inc */ ++flag_bonus;
      }
    }
  }
  {
    /* @casm loc=ax */ int16_t base_s = (-(int16_t)((uint16_t)same_player < 1u) & -2) + 3;
    score = base_s;
  }
  category = -1;
  {
    /* @casm loc=ax */ int16_t resolved_building = get_building_type(status_rank);
    building_type = resolved_building;
    find_chain_tail(resolved_building);
  }
  /* @casm loc=ax */ int16_t switch_rank;
  {
    /* @casm loc=ax */ int16_t tier = player_field;
    /* @casm form=imm16 */ tier -= 25;
    if (tier == 0) goto tier_2;
    /* @casm form=dec */ --tier;
    if (/* @casm flags=reuse */ tier < 0) goto tier_3;
    /* @casm form=dec */ --tier;
    if (/* @casm flags=reuse */ tier <= 0) goto tier_1;
  }
tier_3:
  base_tier = 3;
  /* @casm branch=short */ goto dispatch_status;
tier_1:
  base_tier = 1;
dispatch_status:
  switch_rank = status_rank;
  /* @casm branch=near pad=nop */ goto status_switch;
tier_2:
  base_tier = 2;
  /* @casm branch=short pad=nop */ goto dispatch_status;

case_13:
  category = 16;
  {
    /* @casm loc=ax */ int16_t chosen;
    if (same_player != 0) {
      chosen = 6;
    } else {
      chosen = base_tier;
    }
    score = chosen;
  }
  score += flag_bonus;
  if (/* @casm form=or */ get_colony_flag_bit_cur(36) != 0) goto double_score;
  /* @casm branch=near */ goto loc_7e06;
double_score:
  score <<= 1;
  /* @casm branch=near */ goto loc_7e06;

case_16:
  {
    /* @casm loc=ax */ int16_t chosen;
    if (same_player == 0) goto base_preaching;
    chosen = 6;
    /* @casm branch=short pad=nop */ goto store_preaching_score;
base_preaching:
    chosen = base_tier;
store_preaching_score:
    score = chosen;
  }
  category = 17;
  score += flag_bonus;
  if (/* @casm form=or */ get_colony_flag_bit_cur(38) != 0) {
    score <<= 1;
  }
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm order=rtl */ cargo_score_father_flag(current_colony->nation, 21)) == 0) goto loc_7e06;
  score += score >> 1;
  /* @casm branch=near pad=nop3 */ goto loc_7e06;

case_general:
  category = status_rank;
  {
    /* @casm loc=ax */ int16_t s = base_tier;
    s += flag_bonus;
    score = s;
  }
  {
    /* @casm loc=ax */ int16_t chain_count = count_colony_flag_chain(building_type);
    building_chain_count = chain_count;
    if (chain_count > 1) {
      /* @casm loc=ax */ int16_t s = score;
      s += base_tier;
      score = s;
    }
  }
  if (building_chain_count > 2) {
    score += score >> 1;
  }
  /* @casm form=share-tail anchor=first */
  if (same_player != 0) goto double_score;
  /* @casm branch=near pad=nop */ goto loc_7e06;

case_17:
  {
    /* @casm loc=ax */ int16_t initial_score = base_tier + flag_bonus;
    score = initial_score;
    category = 18;
    if (same_player == 0) goto loc_7e06;
    initial_score <<= 1;
    score = initial_score;
    /* @casm branch=short pad=nop */ goto loc_7e06;
  }

status_switch:
  /* @casm switch=dense form=switch-head */
  switch (switch_rank) {
    case 9: case 10: case 11: case 12: case 14: case 15: goto case_general;
    case 13: goto case_13;
    case 16: goto case_16;
    case 17: goto case_17;
    default: goto loc_7e06;
  }

loc_7e06:
  if (out_category != 0) {
    /* @casm loc=ax */ int16_t selected_category = category;
    *out_category = selected_category;
  }
  {
    /* @casm loc=ax */ int16_t clamped_score = score;
    if (/* @casm form=or */ clamped_score < 0) {
      /* @casm form=sub-zero */ clamped_score = 0;
    }
    score = clamped_score;
    return clamped_score;
  }
}
#ifndef __CASM__
int16_t calc_cargo_production_score(int16_t arg_0, int16_t arg_1) {
  int16_t cat = 0;
  (void)arg_1;
  return seg002_calc_cargo_production_score_ptr(arg_0, &cat);
}
#endif

/* ── calc_ai_colony_resource_plan.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x07E22 size=1152 save-regs=si locals="map_flags, pop_x2, cargo_score, food_demand, building_production, warehouse_count, cargo_modifier, field_production, fortification_level, resource_type, field_cargo, inner_col, outer_row, iterator, growth_divisor, adjusted_count, warehouse_adj, biome_type, profession_cargo, unused_28, food_capacity" note="Compute AI colony resource plan: biome, modifiers, production tables." */
void calc_ai_colony_resource_plan(void)
#else
int16_t calc_ai_colony_resource_plan(void)
#endif
{
  /* @casm loc=stack */ int16_t map_flags;
  /* @casm loc=stack */ int16_t pop_x2;
  /* @casm loc=stack */ int16_t cargo_score;
  /* @casm loc=stack */ int16_t food_demand;
  /* @casm loc=stack */ int16_t building_production;
  /* @casm loc=stack */ int16_t warehouse_count;
  /* @casm loc=stack */ int16_t cargo_modifier;
  /* @casm loc=stack */ int16_t field_production;
  /* @casm loc=stack */ int16_t fortification_level;
  /* @casm loc=stack */ int16_t resource_type;
  /* @casm loc=stack */ int16_t field_cargo;
  /* @casm loc=stack */ int16_t inner_col;
  /* @casm loc=stack */ int16_t outer_row;
  /* @casm loc=stack */ int16_t iterator;
  /* @casm loc=stack */ int16_t growth_divisor;
  /* @casm loc=stack */ int16_t adjusted_count;
  /* @casm loc=stack */ int16_t warehouse_adj;
  /* @casm loc=stack */ int16_t biome_type;
  /* @casm loc=stack */ int16_t profession_cargo;
  /* @casm loc=stack */ int16_t food_capacity;
  {
    /* @casm loc=al form=sub-zero */ uint8_t initial_yield = 0;
    field_fishing_yield = initial_yield;
    resource_work_tally = initial_yield;
  }
  {
    /* @casm loc=ax */ int16_t terrain = /* @casm form=far */ get_terrain_type_ex(current_colony->x, current_colony->y);
    biome_type = terrain;
    if (terrain != 24) goto check_fertile;
    planning_food_baseline = 0;
    /* @casm branch=short pad=nop */ goto adjust_difficulty;
check_fertile:
    if (terrain == 1) goto fertile;
    if (terrain == 17) goto fertile;
    if (terrain != 9) goto check_moderate;
fertile:
    planning_food_baseline = 1;
    /* @casm branch=short */ goto adjust_difficulty;
check_moderate:
    if (terrain == 27) goto moderate;
    if (terrain == 28) goto moderate;
    if (terrain < 8) goto check_high_biome;
    if (terrain < 16) goto moderate;
check_high_biome:
    if (terrain < 16) goto difficult;
    if (terrain >= 24) goto difficult;
moderate:
    planning_food_baseline = 2;
    /* @casm branch=short pad=nop */ goto adjust_difficulty;
difficult:
    planning_food_baseline = 3;
  }
adjust_difficulty:
  if (difficulty == 0) {
    planning_food_baseline += 2;
  }
  if (difficulty == 1) {
    /* @casm form=inc */ ++planning_food_baseline;
  }
  if (((uint8_t)get_tile_flags(current_colony->x, current_colony->y) & 0x40) != 0) {
    /* @casm form=inc */ ++planning_food_baseline;
  }
  resource_type = /* @casm form=far */ get_tile_resource_type(current_colony->x, current_colony->y);
  fortification_level = 0;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t tile_features = (uint8_t)(/* @casm form=far */ get_tile_data(current_colony->x, current_colony->y));
    map_flags = (int16_t)tile_features;
    if (((uint8_t)tile_features & 0x40) == 0) goto at_07f14;
    fortification_level = 1;
    if (((uint8_t)map_flags & 0x80) == 0) goto at_07f14;
    fortification_level = 2;
  }
at_07f14:
  if (resource_type == 1 || resource_type == 9 || resource_type == 2) {
    planning_food_baseline += 2;
  }
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    if ((col->production_bonus_flags & 4) != 0) {
      /* @casm form=inc */ ++planning_food_baseline;
    }
    if ((col->production_bonus_flags & 2) != 0) {
      /* @casm form=inc */ ++planning_food_baseline;
    }
  }
  planning_best_cargo = -1;
  planning_best_cargo_score = 0;
  iterator = 1;
  /* @casm branch=short */ goto check_cargo_iter;
add_cargo_mod:
  {
    /* @casm loc=ax init=uninit */ int16_t mod_val
#ifndef __CASM__
    = cargo_modifier
#endif
    ;
    cargo_score += mod_val;
check_best_cargo:
    if (planning_best_cargo_score < cargo_score) {
      planning_best_cargo = (int8_t)iterator;
      planning_best_cargo_score = (int8_t)cargo_score;
    }
at_07f6c:
    /* @casm form=inc */ ++iterator;
check_cargo_iter:
    if (iterator >= 8) goto done_cargo_scan;
    if (iterator == 5) goto at_07f6c;
    {
      /* @casm loc=si */ uint16_t boff = (uint16_t)biome_type;
      boff <<= 4;
      {
        /* @casm loc=bx */ uint16_t cidx = (uint16_t)iterator;
        cargo_score = /* @casm form=sub-zero */ (uint16_t)biome_production_table[cidx + boff];
        mod_val = get_terrain_production_bonus(resource_type, (int16_t)cidx);
      }
      cargo_modifier = mod_val;
      if (/* @casm form=or */ mod_val >= 0) goto add_cargo_mod;
      cargo_score <<= 1;
      /* @casm branch=short */ goto check_best_cargo;
    }
  }
done_cargo_scan:
  if (planning_best_cargo >= 0) {
    if (difficulty == 0) {
      /* @casm form=inc */ ++planning_best_cargo_score;
    }
    {
      /* @casm loc=al */ int8_t fort = (int8_t)fortification_level;
      planning_best_cargo_score += fort;
    }
    {
      /* @casm loc=bx */ struct Colony *col = current_colony;
      if ((col->production_bonus_flags & 4) != 0) {
        /* @casm form=inc */ ++planning_best_cargo_score;
      }
      if ((col->production_bonus_flags & 2) != 0) {
        /* @casm form=inc */ ++planning_best_cargo_score;
      }
    }
  }
  iterator = 0;
  do {
    prod_delta_table[iterator] = 0;
    /* @casm form=inc */ ++iterator;
  } while (iterator < 20);
  {
    /* @casm loc=ax form=sub-zero */ uint16_t base = planning_food_baseline;
    prod_delta_table[0] += (int16_t)base;
    /* @casm loc=ah */ int8_t zero_hi = (int8_t)(base >> 8);
    if (/* @casm form=dir-rm */ planning_best_cargo >= zero_hi) {
      /* @casm loc=bx */ uint16_t bc_off = (uint16_t)(int16_t)planning_best_cargo;
      bc_off <<= 1;
      {
        /* @casm loc=ax */ int16_t bs = planning_best_cargo_score;
        *(int16_t *)((uint8_t *)prod_delta_table + bc_off) += bs;
      }
    }
  }
  outer_row = 0;
  /* @casm branch=short */ goto check_field_row;
next_field_column:
  /* @casm form=inc */ ++inner_col;
check_field_col:
  if (inner_col >= 5) goto next_field_row;
  field_production = (/* @casm order=rtl */ compute_field_production(inner_col, outer_row, &field_cargo, 1));
  if (field_cargo < 0) goto next_field_column;
  {
    /* @casm loc=si */ int16_t worker_slot = (int8_t)get_colony_field_70(inner_col, outer_row);
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    if (((struct Colony *)(col + worker_slot))->occupation[0] == 8) {
      /* @casm loc=al */ uint8_t fp_b = (uint8_t)field_production;
      field_fishing_yield += fp_b;
    }
    {
      /* @casm loc=ax */ int16_t fp = field_production;
      prod_delta_table[field_cargo] += fp;
    }
  }
  /* @casm branch=short */ goto next_field_column;
next_field_row:
  /* @casm form=inc */ ++outer_row;
check_field_row:
  if (outer_row >= 5) goto scan_building_production;
  inner_col = 0;
  /* @casm branch=short */ goto check_field_col;
scan_building_production:
  iterator = 0;
  /* @casm branch=short pad=nop */ goto building_scan_condition;
building_scan_body:
  {
    /* @casm loc=ax */ int16_t output = 
#ifdef __CASM__
    calc_cargo_production_score(iterator, &profession_cargo)
#else
    seg002_calc_cargo_production_score_ptr(iterator, &profession_cargo)
#endif
;
    building_production = output;
    if (profession_cargo >= 0) {
      prod_delta_table[profession_cargo] += output;
    }
    /* @casm form=inc */ ++iterator;
  }
building_scan_condition:
  if (current_colony->population > iterator) goto building_scan_body;
  /* @casm form=inc */ ++prod_delta_table[17];
  if (/* @casm form=or */ get_colony_flag_bit_cur(37) != 0) {
    /* @casm form=inc */ ++prod_delta_table[17];
  }
  if (/* @casm form=or */ get_colony_flag_bit_cur(38) != 0) {
    /* @casm form=inc */ ++prod_delta_table[17];
  }
  planning_bonus_accumulator = 0;
  /* @casm form=inc */ ++prod_delta_table[18];
  if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(current_colony->nation, 15)) != 0) {
    /* @casm loc=ax */ uint16_t half = (uint16_t)prod_delta_table[18];
    half >>= 1;
    prod_delta_table[18] += (int16_t)half;
  }
  if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(current_colony->nation, 17)) != 0) {
    /* @casm loc=ax */ uint16_t tax = (uint16_t)(int16_t)(int8_t)(/* @casm form=imul */ Nation[/* @casm form=sub-zero */ (uint16_t)current_colony->nation]).tax_rate;
    /* @casm loc=ax */ uint16_t bonus = (uint16_t)(tax * (uint16_t)prod_delta_table[18]) / 100u;
    prod_delta_table[18] += (int16_t)bonus;
  }
  if (/* @casm form=or */ (/* @casm form=far order=rtl */ get_nation_bit_flag(current_colony->nation, 18)) != 0) {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    if (col->nation < 4) {
      /* @casm loc=ax form=sub-zero */ uint16_t nation = col->nation;
      /* @casm loc=bx form=imul */ uint16_t poff = nation * 52;
      /* @casm loc=ah */ uint8_t zero_hi = (uint8_t)(nation >> 8);
      if (/* @casm form=dir-rm */ player_control_table[poff] == zero_hi) goto apply_planning_bonus;
    }
    {
      /* @casm loc=ax */ int16_t bonus = (/* @casm form=imm16 */ ((int16_t)current_colony->population + 3)) / 5;
      prod_delta_table[18] += bonus;
    }
  }
apply_planning_bonus:
  {
    /* @casm loc=ax form=sub-zero */ uint16_t bonus = planning_bonus_accumulator;
    prod_delta_table[18] += (int16_t)bonus;
  }
  if (/* @casm form=or */ get_colony_flag_bit_cur(20) != 0) {
    prod_delta_table[18] <<= 1;
  } else if (/* @casm form=or */ get_colony_flag_bit_cur(19) != 0) {
    /* @casm loc=ax */ uint16_t half = (uint16_t)prod_delta_table[18];
    half >>= 1;
    prod_delta_table[18] += (int16_t)half;
  }
  {
    /* @casm loc=ax */ int16_t wh;
    /* @casm loc=bx */ struct Colony *col = current_colony;
    if (col->stock[8] < 2) goto zero_wh;
    growth_divisor = 25;
    if (/* @casm form=or */ get_colony_flag_bit_cur(17) == 0) {
      growth_divisor = 50;
    }
    col = current_colony;
    wh = col->stock[8];
    wh += growth_divisor;
    /* @casm form=dec */ --wh;
    wh = wh / growth_divisor;
    wh <<= 1;
    /* @casm branch=short */ goto store_wh;
zero_wh:
    /* @casm form=sub-zero */ wh = 0;
store_wh:
    warehouse_adj = wh;
    warehouse_count = wh;
    {
      /* @casm loc=ax */ int16_t px2 = (int16_t)(int8_t)col->population;
      px2 <<= 1;
      pop_x2 = px2;
      px2 -= prod_delta_table[0];
      px2 = -px2;
      if (/* @casm form=or */ px2 < 0) {
        /* @casm form=sub-zero */ px2 = 0;
      }
      food_demand = px2;
      /* @casm form=inc */ ++px2;
      px2 >>= 1;
      if (px2 > warehouse_count) {
        px2 = warehouse_count;
      }
      warehouse_adj = px2;
    }
  }
  {
    /* @casm loc=ax */ int16_t capacity = get_difficulty_multiplier();
    food_capacity = capacity;
    capacity -= current_colony->stock[8];
    if (capacity < 0) {
      /* @casm form=sub-zero */ capacity = 0;
    }
    if (capacity > warehouse_adj) {
      capacity = warehouse_adj;
    }
    adjusted_count = capacity;
    {
      /* @casm loc=cx */ int16_t wc = warehouse_count;
      prod_delta_table[8] += wc;
      wc -= capacity;
      unit_prod_table[8] = wc;
      pop_x2 += capacity;
    }
  }
  update_cargo_tracking(0, pop_x2);
  update_cargo_tracking(5, prod_delta_table[16]);
  adjust_cargo_for_building(6, 14);
  adjust_cargo_for_building(2, 10);
  adjust_cargo_for_building(3, 11);
  adjust_cargo_for_building(4, 12);
  adjust_cargo_for_building(1, 9);
  update_cargo_tracking(14, prod_delta_table[15]);
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── analyze_tile_for_colony.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x082A2 size=668 save-regs=si locals="world_col, world_row, flags, scratch08, scratch0a, scan_idx, scratch0e, dx_distance, unit_idx, dy_distance, tile_owner, scratch18, scratch1a, scratch1c, scratch1e" note="Tile analysis for colony assignment: returns flag bitmask." */
int16_t analyze_tile_for_colony(int16_t rel_col, int16_t rel_row) {
  /* @casm loc=stack */ int16_t world_col;
  /* @casm loc=stack */ int16_t world_row;
  /* @casm loc=stack */ int16_t flags;
  /* @casm loc=stack */ int16_t scan_idx;
  /* @casm loc=stack */ int16_t dx_distance;
  /* @casm loc=stack */ int16_t unit_idx;
  /* @casm loc=stack */ int16_t dy_distance;
  /* @casm loc=stack */ int16_t tile_owner;
  flags = 0;
  {
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    /* @casm loc=ax */ int16_t translated = (int16_t)((uint16_t)col_ptr->x + (uint16_t)rel_col);
    /* @casm form=dec */ --translated;
    /* @casm form=dec */ --translated;
    world_col = translated;
    translated = (int16_t)((uint16_t)col_ptr->y + (uint16_t)rel_row);
    /* @casm form=dec */ --translated;
    /* @casm form=dec */ --translated;
    world_row = translated;
    translated = rel_col;
    /* @casm form=dec */ --translated;
    /* @casm form=dec */ --translated;
    if (/* @casm form=or */ translated <= 0) {
      translated = rel_col;
      /* @casm form=dec */ --translated;
      /* @casm form=dec */ --translated;
      translated = ~translated;
      /* @casm form=inc */ ++translated;
    }
    dx_distance = translated;
    translated = rel_row;
    /* @casm form=dec */ --translated;
    /* @casm form=dec */ --translated;
    if (/* @casm form=or */ translated <= 0) {
      translated = rel_row;
      /* @casm form=dec */ --translated;
      /* @casm form=dec */ --translated;
      translated = ~translated;
      /* @casm form=inc */ ++translated;
    }
    dy_distance = translated;
  }
  if (/* @casm form=or */ (/* @casm form=far */ check_bounds_2d(world_col, world_row)) == 0) goto unusable;
  if (/* @casm form=or */ (/* @casm form=far */ check_tile_adjacency(dx_distance, dy_distance, get_max_production_tier())) != 0)
    goto check_visibility;
unusable:
  flags |= 16;
  return flags;
check_visibility:
  {
    /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
    if (col_ptr->nation < 4) {
      /* @casm loc=ax */ uint16_t tile_flags = (uint8_t)(/* @casm form=far */ screen_read_d(world_col, world_row));
      /* @casm loc=cl */ uint8_t shift = current_colony->nation;
      /* @casm loc=dx */ uint16_t nation_mask = (uint16_t)16 << shift;
      if ((nation_mask & tile_flags) == 0) goto unusable;
    }
  }
  {
    /* @casm loc=ax */ int16_t owner = (/* @casm form=far */ get_colony_owner_at_tile(world_col, world_row));
    tile_owner = owner;
    /* @casm branch=near */ if (/* @casm form=or */ owner < 0) goto loc_8419;
    {
      /* @casm loc=cx */ uint16_t colony_nation = current_colony->nation;
      /* @casm branch=near */ if (owner == (int16_t)colony_nation) goto loc_8419;
    }
  }
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm form=far */ check_tile_is_ocean(world_col, world_row)) != 0) goto loc_8419;
  /* @casm branch=near */ if (tile_owner >= 4) goto loc_8419;
  {
    /* @casm loc=ax */ int16_t cur_unit = (/* @casm form=far */ find_or_report_unit_at_tile(world_col, world_row));
    /* @casm branch=short pad=nop */ goto test_unit;
unit_loop:
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      /* @casm loc=ax */ uint16_t saved_uoff = uoff;
      /* @casm loc=bl */ uint8_t utype8 = atfc_unit_type[uoff];
      /* @casm loc=cl form=wide-copy */ uint8_t saved_type = utype8;
      /* @casm loc=bx */ uint16_t toff = utype8;
      /* @casm loc=dx */ uint16_t tcopy = toff;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      toff += tcopy;
      toff <<= 1;
      if (atfc_type_attack[toff] > 1) goto check_hostile_order;
      if (saved_type != 2) goto next_unit;
      {
        /* @casm loc=bx */ uint16_t uoff2 = saved_uoff;
        /* @casm loc=al */ uint8_t uowner = atfc_unit_owner[uoff2] & 15;
        if (uowner >= 4) goto next_unit;
        /* @casm loc=ax */ uint16_t uowner16 = uowner;
        /* @casm loc=bx form=imul */ uint16_t poff = uowner16 * 52;
        if (/* @casm form=dir-rm */ atfc_player_ctrl[poff] != (uint8_t)0) goto next_unit;
      }
    }
check_hostile_order:
    {
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
      if (atfc_unit_order[uoff] == 5 || atfc_unit_order[uoff] == 6) {
        flags |= 128;
        (/* @casm form=far */ set_unit_field1_hi(unit_idx, current_colony->nation));
      }
    }
next_unit:
    cur_unit = (/* @casm form=far */ get_unit_next_link(unit_idx));
test_unit:
    unit_idx = cur_unit;
    if (/* @casm form=or */ cur_unit >= 0) goto unit_loop;
  }
loc_8419:
  if (/* @casm form=or */ (/* @casm form=far */ check_tile_has_rumor(world_col, world_row)) != 0) {
    flags |= 2;
  }
  {
    scan_idx = 0;
    /* @casm branch=short */ goto test_tribe;
scan_tribe:
    {
      /* @casm loc=al */ uint8_t wc = (uint8_t)world_col;
      /* @casm loc=bx form=imul */ uint16_t troff = (uint16_t)scan_idx * 18;
      if (/* @casm form=dir-rm */ atfc_tribe_x[troff] == wc) {
        /* @casm loc=al */ uint8_t wr = (uint8_t)world_row;
        if (/* @casm form=dir-rm */ atfc_tribe_y[troff] == wr) {
          flags |= 4;
        }
      }
    }
    /* @casm form=inc */ ++scan_idx;
test_tribe:
    {
      /* @casm loc=ax */ int16_t count = (int16_t)tribe_count;
      if (/* @casm form=dir-rm */ scan_idx < count) goto scan_tribe;
    }
  }
  {
    /* @casm loc=ax init=uninit */ int16_t dist_x;
    scan_idx = 0;
    /* @casm branch=near pad=nop */ goto test_colony;
negate_west_dist:
    {
      /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)scan_idx * 202;
      dist_x = (int16_t)(uint16_t)atfc_colony_x[coff] - world_col;
      dist_x = ~dist_x;
      /* @casm form=inc */ ++dist_x;
    }
check_west_dist:
    if (/* @casm form=imm16 */ dist_x > 2) goto loc_84e2;
    {
      /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)scan_idx * 202;
      /* @casm loc=ax */ int16_t distance_y = (int16_t)(uint16_t)atfc_colony_y[coff] - world_row;
      if (/* @casm form=or */ distance_y <= 0) {
        /* @casm loc=bx form=imul */ uint16_t coff2 = (uint16_t)scan_idx * 202;
        distance_y = (int16_t)(uint16_t)atfc_colony_y[coff2] - world_row;
        distance_y = ~distance_y;
        /* @casm form=inc */ ++distance_y;
      }
      if (/* @casm form=imm16 */ distance_y > 2) goto loc_84e2;
    }
    {
      /* @casm loc=bx */ struct Colony *col_ptr = current_colony;
      /* @casm loc=ax */ uint16_t rel_x = col_ptr->x;
      /* @casm loc=si form=imul */ uint16_t coff = (uint16_t)scan_idx * 202;
      /* @casm loc=cx */ uint16_t other_x = atfc_colony_x[coff];
      rel_x -= other_x;
      rel_x += (uint16_t)rel_col;
      /* @casm loc=cx form=reuse-zero */ uint16_t rel_y = col_ptr->y;
      /* @casm loc=dx */ uint16_t other_y = atfc_colony_y[coff];
      rel_y -= other_y;
      rel_y += (uint16_t)rel_row;
      {
        /* @casm loc=ax */ int16_t slot = find_colony_at_coords((int16_t)rel_x, (int16_t)rel_y);
        if (/* @casm form=or */ slot < 0) goto loc_84e2;
        /* @casm loc=bx */ uint16_t slot_u = (uint16_t)slot;
        if (atfc_colony_tiles[slot_u + coff] >= 0) {
          flags |= 64;
        }
      }
    }
loc_84e2:
    /* @casm form=inc */ ++scan_idx;
test_colony:
    {
      /* @casm loc=ax */ int16_t count = (int16_t)colony_count;
      if (/* @casm form=dir-rm */ scan_idx >= count) goto loc_8528;
    }
    {
      /* @casm loc=ax */ int16_t selected = current_colony_flag_id;
      if (/* @casm form=dir-rm */ scan_idx == selected) goto loc_84e2;
    }
    {
      /* @casm loc=al */ uint8_t wc = (uint8_t)world_col;
      /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)scan_idx * 202;
      if (/* @casm form=dir-rm */ atfc_colony_x[coff] == wc) {
        /* @casm loc=al */ uint8_t wr = (uint8_t)world_row;
        if (/* @casm form=dir-rm */ atfc_colony_y[coff] == wr) {
          flags |= 32;
        }
      }
    }
    {
      /* @casm loc=bx form=imul */ uint16_t coff = (uint16_t)scan_idx * 202;
      dist_x = (int16_t)(uint16_t)atfc_colony_x[coff] - world_col;
      if (/* @casm form=or */ dist_x > 0) goto west_distance;
      /* @casm branch=near */ goto negate_west_dist;
west_distance:
      /* @casm branch=near */ goto check_west_dist;
    }
  }
loc_8528:
  if (dx_distance == 0 && dy_distance == 0) {
    flags |= 8;
  }
  return flags;
}

/* ── build_tile_bonus_cache.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0853E size=86 save-regs=si locals="col, row" note="Build per-tile bonus cache for 5×5 colony area; sets validity byte 0x034C." */
void build_tile_bonus_cache(void)
#else
int16_t build_tile_bonus_cache(void)
#endif
{
  /* @casm loc=stack */ int16_t col;
  /* @casm loc=stack */ int16_t row;
  if (tile_bonus_cache_valid != 0) goto done;
  row = 0;
  /* @casm pad=nop */ goto test_row;
next_col:
  /* @casm form=inc */ ++col;
test_col:
  if (col >= 5) goto next_row;
  {
    /* @casm loc=al */ uint8_t flags = (uint8_t)analyze_tile_for_colony(col, row);
    /* @casm loc=si */ int16_t column_offset = col;
    /* @casm loc=cx */ int16_t column_base = column_offset;
    column_offset <<= 2;
    column_offset += column_base;
    /* @casm loc=bx */ int16_t row_index = row;
    tile_bonus_cache[column_offset + row_index] = flags;
  }
  /* @casm pad=nop */ goto next_col;
next_row:
  /* @casm form=inc */ ++row;
test_row:
  if (row >= 5) goto done;
  col = 0;
  goto test_col;
done:
  tile_bonus_cache_valid = 1;
  #ifdef __CASM__
  return;
  #else
  return 0;
  #endif
}

/* ── update_colony_tile_owners.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x08594 size=410 locals="abs_col, abs_row, owner, map_layer, _pad2, col, row, _pad" note="Assigns candidate tribe owners to 5×5 colony-local tile grids and conditionally writes map visitor ownership." */
void update_colony_tile_owners(void)
#else
int16_t update_colony_tile_owners(void)
#endif
{
  /* @casm loc=stack */ int16_t abs_col;
  /* @casm loc=stack */ int16_t abs_row;
  /* @casm loc=stack */ int16_t owner;
  /* @casm loc=stack */ int16_t map_layer;
  /* @casm loc=stack */ int16_t col;
  /* @casm loc=stack */ int16_t row;
    map_layer = /* @casm order=rtl */ find_colony_at_tile(current_colony->x, current_colony->y);
    build_tile_bonus_cache();
    row = 0;
    /* @casm branch=near */
    goto test_row;
  next_col:;
    /* @casm form=inc */
    ++col;
  test_col:;
    /* @casm branch=near polarity=fallthrough-else */
    if (col >= 5) goto next_row;
    owner = -1;
    /* @casm loc=bx */
    struct Colony *colony = current_colony;
    /* @casm loc=al */
    uint8_t x_byte = colony->x;
    /* @casm loc=ax form=sub-zero */
    int16_t x_coord = x_byte;
    x_coord += col;
    /* @casm form=dec */
    x_coord -= 2;
    abs_col = x_coord;
    /* @casm loc=cl */
    uint8_t y_byte = colony->y;
    /* @casm loc=cx form=sub-zero */
    int16_t y_coord = y_byte;
    y_coord += row;
    /* @casm form=dec */
    y_coord -= 2;
    abs_row = y_coord;
    x_coord = check_bounds_2d(x_coord, y_coord);
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ x_coord == 0) goto terrain;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ update_trade_tile_display(abs_col, abs_row, -1, map_layer) < 0) goto terrain;
    /* @casm loc=ax */
    int16_t reach = colony_ship_type_get(current_colony_id);
    /* @casm polarity=fallthrough-else */
    if (nearest_colony_distance > reach) goto terrain;
    /* @casm loc=al */
    uint8_t tribe_nation = current_tribe->nation;
    /* @casm loc=ax form=sub-zero */
    int16_t tribe_owner = tribe_nation;
    owner = tribe_owner;
  terrain:;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ (int8_t)get_colony_field_70(col, row) < 0) goto ocean;
    owner = -1;
  ocean:;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ check_tile_is_ocean(abs_col, abs_row) == 0) goto field;
    owner = -1;
  field:;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ get_colony_tile_terrain_flag(col, row) == 0) goto check_owner;
    owner = -1;
  check_owner:;
    /* @casm polarity=fallthrough-else */
    if (owner < 0) goto nation_flag;
    /* @casm polarity=fallthrough-else */
    if (((uint8_t)(/* @casm order=rtl */ colony_flag_byte_get(current_colony->nation, owner)) & 32) != 0) goto nation_flag;
    owner = -1;
  nation_flag:;
    /* @casm polarity=fallthrough-else */
    if (/* @casm form=or */ (/* @casm order=rtl */ get_nation_bit_flag(current_colony->nation, 2)) == 0) goto save_grids;
    owner = -1;
  save_grids:;
    /* @casm loc=al */
    int8_t owner_byte = (int8_t)owner;
    /* @casm loc=bx */
    int16_t grid_offset = col;
    /* @casm loc=cx */
    int16_t original_col = grid_offset;
    grid_offset <<= 2;
    grid_offset += original_col;
    grid_offset += row;
    tile_owner_grid_a[grid_offset] = owner_byte;
    tile_owner_grid_b[grid_offset] = owner_byte;
    /* @casm branch=near polarity=fallthrough-else */
    if (owner < 0) goto next_col;
    /* @casm branch=near polarity=fallthrough-else */
    if (tile_bonus_cache[grid_offset] != 0) goto next_col;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ get_colony_owner_at_tile(abs_col, abs_row) >= 0) goto next_col;
    /* @casm branch=near polarity=fallthrough-else */
    if (/* @casm form=or */ get_tribe_at_tile(abs_col, abs_row) >= 0) goto next_col;
    set_tile_visitor_nibble(abs_col, abs_row, owner);
    /* @casm branch=near */
    goto next_col;
  next_row:;
    /* @casm form=inc */
    ++row;
  test_row:;
    /* @casm polarity=fallthrough-else */
    if (row >= 5) goto done;
    col = 0;
    /* @casm branch=near pad=nop */
    goto test_col;
  done:;
    #ifdef __CASM__
    return;
    #else
    return 0;
    #endif
}

/* ── clear_colony_entity_grid.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0872E size=74 save-regs=si locals="_pad, _pad2, row, outer_i, _pad3" note="Clear all nonzero tile assignments in 5×5 colony grid." */
void clear_colony_entity_grid(void)
#else
int16_t clear_colony_entity_grid(void)
#endif
{
  /* @casm loc=stack */ int16_t row;
  /* @casm loc=stack */ int16_t outer_i;
  outer_i = 0;
  goto test_col;
inc_row:
  /* @casm form=inc */ ++row;
test_row:
  if (row >= 5) goto inc_col;
  {
    /* @casm loc=si */ int16_t row_offset = row;
    /* @casm loc=ax */ int16_t row_arg = row_offset;
    row_offset <<= 2;
    /* @casm form=dir-r */ row_offset += row_arg;
    /* @casm loc=bx */ int16_t col = outer_i;
    if (tile_bonus_cache[col + row_offset] == 0) goto inc_row;
    assign_colonist_to_tile(row_arg, col, -1);
    goto inc_row;
  }
inc_col:
  /* @casm form=inc */ ++outer_i;
test_col:
  if (outer_i >= 5) goto finish;
  row = 0;
  goto test_row;
finish:
  #ifdef __CASM__
  /* @casm pad=nop */ return;
  #else
  /* @casm pad=nop */ return 0;
  #endif
}

#ifdef __CASM__
<include>../routines/reassign_colony_tiles.casm</include>
<include>../routines/reassign_unassigned_workers.casm</include>
#endif

/* ── count_scored_units_at_colony.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08DEC size=82 locals="count, unit_idx" note="Count units at colony whose unit-type score byte is nonzero." */
int16_t count_scored_units_at_colony(void) {
  /* @casm loc=stack */ int16_t count;
  /* @casm loc=stack */ int16_t unit_idx;
  count = 0;
  {
    /* @casm loc=bx */ struct Colony *col = current_colony;
    /* @casm loc=ax */ int16_t cursor = (/* @casm form=far */ init_colony_iteration_xy(
        /* @casm form=sub-zero */ (uint16_t)col->x,
        /* @casm form=sub-zero */ (uint16_t)col->y));
    /* @casm pad=nop */ goto test_unit;
scan_unit:
    {
      /* @casm loc=bx form=sub-zero */ uint16_t utype = (/* @casm form=imul */ Unit[unit_idx]).type;
      if ((/* @casm form=shift-add */ UnitTypeProps[utype]).cargo_capacity != 0) {
        /* @casm form=inc */ ++count;
      }
    }
    cursor = /* @casm form=far */ get_unit_next_link(unit_idx);
test_unit:
    unit_idx = cursor;
    if (/* @casm form=or */ cursor >= 0) goto scan_unit;
    return count;
  }
}

/* ── find_nth_unit_at_colony.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08E3E size=100 locals="result, matched_rank, unit_index" note="Find the Nth alive unit stationed at the current colony tile." */
int16_t find_nth_unit_at_colony(int16_t rank) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=stack */ int16_t matched_rank;
  /* @casm loc=stack */ int16_t unit_index;
  /* @casm loc=ax */ int16_t initial;
  /* @casm loc=bx */ struct Colony *colony;
  /* @casm loc=ax */ int16_t x;
  /* @casm loc=dx */ int16_t y;
  /* @casm loc=bx */ int16_t type;
  /* @casm loc=bl */ uint8_t unit_type;
  /* @casm loc=ax */ int16_t next;
  /* @casm loc=ax */ int16_t requested;

  initial = -1;
  matched_rank = initial;
  result = initial;
  colony = current_colony;
  x = colony->x;
  y = colony->y;
  next = (/* @casm form=far */ find_or_report_unit_at_tile(x, y));
  /* @casm pad=nop */ goto test_unit;

scan_unit:
  unit_type = Unit[unit_index].type;
  type = unit_type;
  if ((/* @casm form=shift-add loc=bx */ UnitTypeProps[type]).cargo_capacity == 0) goto next_unit;
  requested = rank;
  /* @casm form=inc */ ++matched_rank;
  if (/* @casm form=dir-rm */ matched_rank != requested) goto next_unit;
  result = unit_index;

next_unit:
  next = (/* @casm form=far */ get_unit_next_link(unit_index));
test_unit:
  unit_index = next;
  if (/* @casm form=or */ next >= 0) goto scan_unit;
  return result;
}

/* ── get_sorted_pos.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08EA2 size=78 save-regs=si locals="half_idx, result" returns=result note="Returns sorted-list position for a colony. -1 if not found. Reads packed nibble pairs." */
int16_t get_sorted_pos(int16_t colony_index, int16_t base_ptr) {
  int16_t half_idx;
  int16_t result;
  /* @casm loc=ax */
  int16_t count = sorted_counts[colony_index * 28];
  /* @casm loc=si */
  int16_t index;
  /* @casm loc=ax */
  int16_t packed;
  if (count <= base_ptr) {
    result = -1;
    /* @casm pad=nop */
    return result;
  }
  index = base_ptr;
  index >>= 1;
  packed = sorted_nibbles[colony_index * 28 + index];
  result = packed;
  if (((uint8_t)base_ptr & 1) != 0) {
    packed >>= 4;
    result = packed;
    return result;
  }
  result &= 15;
  return result;
}

/* ── get_nibble.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08EF0 size=20 save-regs=si note="Returns byte from nibble metadata array at colony_index*28 + base_ptr + 0x3154." */
uint16_t get_nibble(int16_t colony_index, int16_t base_ptr) {
  /* @casm loc=si form=imul */
  int16_t offset = colony_index * 28;
  /* @casm loc=bx */
  int16_t index = base_ptr;
  return (uint16_t)nibble_metadata_bytes[offset + index];
}

/* ── set_nibble.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08F04 size=22 save-regs=si note="Writes byte to nibble metadata array at colony_index*28 + base_ptr + 0x3154." */
void set_nibble(int16_t colony_index, int16_t base_ptr, int16_t val) {
  /* @casm loc=al */
  uint8_t byte_value = (uint8_t)val;
  /* @casm loc=si form=imul */
  int16_t offset = colony_index * 28;
  /* @casm loc=bx */
  int16_t index = base_ptr;
  nibble_metadata_bytes[offset + index] = byte_value;
  /* @casm pad=nop */
  return;
}

/* ── set_nibble_pair.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08F1A size=77 save-regs=si locals="half, mask, cur_byte" note="Sets one nibble (high/low by idx parity) in packed array at 0x3151. Returns updated byte." pad-after=1 */
int16_t set_nibble_pair(int16_t colony_index, int16_t idx, int16_t val) {
  /* @casm loc=stack */ int16_t half;
  /* @casm loc=stack */ int16_t mask;
  /* @casm loc=stack */ int16_t cur_byte;
  mask = 240;
  {
    /* @casm loc=ax */ int16_t h = idx >> 1;
    half = h;
    {
      /* @casm loc=si */ int16_t h_si = h;
      /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)colony_index * 28;
      cur_byte = /* @casm form=sub-zero */ (uint16_t)unit_cargo_nibbles[uoff + h_si];
    }
  }
  if (((uint8_t)idx & 1) != 0) {
    mask = 15;
    val <<= 4;
  }
  {
    /* @casm loc=ax */ int16_t merged = mask;
    merged &= cur_byte;
    merged |= val;
    cur_byte = merged;
    /* @casm loc=al */ uint8_t merged_b = (uint8_t)merged;
    {
      /* @casm loc=si form=imul */ uint16_t uoff = (uint16_t)colony_index * 28;
      /* @casm loc=bx */ uint16_t h_bx = (uint16_t)half;
      unit_cargo_nibbles[h_bx + uoff] = merged_b;
    }
  }
  return cur_byte;
}

/* ── distribute_cargo_to_unit.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x08F68 size=196 save-regs=si locals="last_slot, transfer, slot_i, current_amt, _pad" note="Load cargo into unit slots, filling existing matching slots first." */
int16_t distribute_cargo_to_unit(int16_t unit_idx, int16_t cargo_type, int16_t amount) {
  /* @casm loc=stack */ int16_t transfer;
  /* @casm loc=stack */ int16_t slot_i;
  /* @casm loc=stack */ int16_t current_amt;
  /* @casm loc=stack init=uninit */ int16_t last_slot
#ifndef __CASM__
  = 0
#endif
  ;
  slot_i = 0;
  goto test_slot;

loop_body:
  {
    /* @casm loc=ax */ int16_t hold_cargo = get_sorted_pos(unit_idx, slot_i);
    if (hold_cargo != cargo_type) goto next_slot;
  }
  {
    /* @casm loc=ax */ int16_t space = get_nibble(unit_idx, slot_i);
    current_amt = space;
    /* @casm form=imm16 */ space -= 100;
    space = -space;
    if (/* @casm form=or */ space == 0) goto next_slot;
    if (space > amount) {
      space = amount;
    }
    transfer = space;
    space += current_amt;
    set_nibble(unit_idx, slot_i, space);
    amount -= transfer;
  }
next_slot:
  /* @casm form=inc */ ++slot_i;
test_slot:
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    /* @casm loc=ax */ int16_t holds = cargo_count_bytes[uoff];
    if (holds > slot_i) goto loop_body;
  }
  if (amount == 0) goto finish;
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    /* @casm loc=ax form=reuse-zero */ int16_t cur_holds = cargo_count_bytes[uoff];
    last_slot = cur_holds;
    /* @casm loc=cx */ uint16_t saved_uoff = uoff;
    /* @casm loc=bx */ uint16_t utype = cargo_unit_type_bytes[uoff];
    /* @casm loc=dx */ uint16_t utype_copy = utype;
    utype <<= 1;
    utype += utype_copy;
    utype <<= 1;
    utype += utype_copy;
    utype <<= 1;
    /* @casm loc=dx */ int16_t max_holds = cargo_unit_max_holds[utype];
    if (max_holds <= cur_holds) goto finish;
    /* @casm loc=si */ uint16_t slot_record_offset = saved_uoff;
    (/* @casm stage=after-push */ set_nibble_pair(unit_idx, cur_holds, cargo_type));
    set_nibble(unit_idx, last_slot, amount);
    /* @casm form=inc */ ++cargo_count_bytes[slot_record_offset];
  }
finish:
  return last_slot;
}

/* ── sorted_list_reindex.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0902C size=139 save-regs=si locals="result, i" note="Removes a unit cargo hold and compacts subsequent cargo type nibbles and quantity bytes." pad-after=1 */
int16_t sorted_list_reindex(int16_t colony_index, int16_t base_ptr) {
  /* @casm loc=stack */ int16_t result;
  /* @casm loc=stack */ int16_t i;
  /* @casm loc=ax */ int16_t found = get_sorted_pos(colony_index, base_ptr);
  result = found;
  if (/* @casm form=or */ found < 0) goto end;
  nibble_table_base = get_nibble(colony_index, base_ptr);
  i = base_ptr;
  /* @casm pad=nop */ goto cond;
loop:
  {
    /* @casm loc=ax */ int16_t next_a = i;
    /* @casm form=inc */ ++next_a;
    /* @casm loc=si */ int16_t next_idx = next_a;
    set_nibble_pair(colony_index, i, (/* @casm order=rtl stage=after-push */ get_sorted_pos(colony_index, next_a)));
    set_nibble(colony_index, i, get_nibble(colony_index, next_idx));
  }
  /* @casm form=inc */ ++i;
cond:
  {
    /* @casm loc=ax form=sub-zero */ int16_t cnt = (/* @casm form=imul */ Unit[colony_index]).holds_occupied;
    /* @casm form=dec */ --cnt;
    if (cnt > i) goto loop;
  }
  /* @casm form=dec */ --(/* @casm form=imul */ Unit[colony_index]).holds_occupied;
end:
  return result;
}

/* ── calc_colony_slot_score.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x090B8 size=152 save-regs=si locals="local_0, local_1" returns=local_1 note="Computes display-list score for a colony slot. Uses nibble table and pop_score_table." */
int16_t calc_colony_slot_score(int16_t colony_index, int16_t sorted_pos, int16_t *out_score_ptr) {
  /* @casm loc=stack */ int16_t local_0;
  /* @casm loc=stack */ int16_t local_1;
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)colony_index * 28;
    /* @casm loc=ax */ uint16_t uoff_a = uoff;
    /* @casm loc=bl */ uint8_t utype_b = consume_unit_type_bytes[uoff];
    /* @casm loc=si */ uint16_t uoff2 = uoff_a;
    /* @casm loc=ax form=sub-zero */ int16_t holds = sorted_list_count[uoff2];
    /* @casm loc=bx form=sub-zero */ uint16_t utype = utype_b;
    /* @casm loc=cx */ uint16_t utype_c = utype;
    utype <<= 1;
    utype += utype_c;
    utype <<= 1;
    utype += utype_c;
    utype <<= 1;
    {
#ifdef __CASM__
      /* @casm loc=cx form=sub-zero */ int16_t free_holds = ((uint8_t *)UnitTypeProps + 3)[utype];
#else
      int16_t free_holds = UnitTypeProps[utype_b].cargo_capacity;
#endif
      free_holds -= holds;
      local_1 = free_holds;
      {
        /* @casm loc=ax form=imul */ int16_t cap_pts = free_holds * 100;
        /* @casm loc=bx */ int16_t *score = out_score_ptr;
        *score = cap_pts;
      }
      if (/* @casm form=or */ free_holds != 0) goto done;
      local_0 = free_holds;
    }
  }
  /* @casm pad=nop */ goto cond;
loop:
  if ((int16_t)get_sorted_pos(colony_index, local_0) == sorted_pos &&
      (int16_t)get_nibble(colony_index, local_0) < 100) {
    /* @casm form=inc */ ++local_1;
    {
      /* @casm loc=ax */ int16_t used = (int16_t)get_nibble(colony_index, local_0);
      /* @casm form=imm16 */ used -= 100;
      used = -used;
      /* @casm loc=bx */ int16_t *score = out_score_ptr;
      *score += used;
    }
  }
  /* @casm form=inc */ ++local_0;
cond:
  if ((int16_t)(/* @casm form=sub-zero */ (uint16_t)(/* @casm form=imul */ Unit[colony_index]).holds_occupied) > local_0) goto loop;
done:
  return local_1;
}

/* ── find_scored_unit_by_id.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x09150 size=88 locals="slot_02, result_rank, rank" note="Find the scored slot whose unit matches target_id, return rank." */
int16_t find_scored_unit_by_id(int16_t unit_idx, int16_t target_id) {
  int16_t slot_02;
  int16_t result_rank = -1;
  int16_t rank = 0;
  /* @casm loc=ax */ int16_t count;
  goto test_rank;
scan_rank:
  count = sorted_counts[unit_idx * 28];
  if (count <= rank) goto found;
  count = (/* @casm order=rtl */ get_sorted_pos(unit_idx, rank));
  if (count != target_id) goto next_rank;
  result_rank = rank;
next_rank:
  /* @casm form=inc */ ++rank;
test_rank:
  if (result_rank < 0) goto scan_rank;
found:
  if (result_rank < 0) goto done;
  nibble_table_base = (/* @casm order=rtl */ get_nibble(unit_idx, result_rank));
done:
  return result_rank;
}

/* ── classify_unit_type.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x091A8 size=82 locals="lookup_index, enum ConstructionCategory category" note="Classify construction ID into building, buildable-unit, or invalid category." */
int16_t classify_unit_type(int16_t construction_id, int16_t *out_index_ptr) {
  /* @casm loc=stack */ int16_t lookup_index;
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t category;
#else
  enum ConstructionCategory category;
#endif
    /* @casm loc=ax */
    int16_t candidate_index;
    category = CONSTRUCTION_INVALID;
    /* @casm polarity=fallthrough-else */
    if (construction_id >= 0) goto nonnegative;
    /* @casm form=sub-zero */
    candidate_index = 0;
    category = candidate_index;
    goto save_index;
  nonnegative:;
    /* @casm polarity=fallthrough-else */
    if (construction_id >= 42) goto unit_category;
    category = CONSTRUCTION_BUILDING;
    candidate_index = construction_id;
    goto save_index;
  unit_category:;
    candidate_index = construction_id - 42;
    lookup_index = candidate_index;
    /* @casm polarity=fallthrough-else */
    if (candidate_index >= 7) goto output;
    category = CONSTRUCTION_UNIT;
    candidate_index = candidate_index + 11;
  save_index:;
    lookup_index = candidate_index;
  output:;
    if (out_index_ptr != 0) {
      candidate_index = lookup_index;
      *out_index_ptr = candidate_index;
    }
    return category;
}

/* ── get_unit_name_ptr.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x091FA size=95 locals="int16_t category, int16_t lookup_index, uint8_t far *name" compact=v2 note="Get far pointer to building or buildable-unit construction name." pad-after=1 */
uint8_t far *get_unit_name_ptr(int16_t construction_id) {
  /* @casm loc=stack */ int16_t category;
  /* @casm loc=stack */ int16_t lookup_index;
  /* @casm wide=stack */ uint8_t far *name;
      /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
  #ifdef __CASM__
      (/* @casm order=rtl */ (name = (uint8_t far *)dos_make_far_ptr(zero, zero)));
  #else
      name = (uint8_t far *)0;
  #endif

      /* Classify construction ID, then dispatch on the category with a
         decrement chain; all three paths share one far string-lookup tail. */
      /* @casm loc=ax */ int16_t remaining = classify_unit_type(construction_id, &lookup_index);
      category = remaining;
      /* @casm form=dec */ --remaining;
      if (/* @casm flags=reuse */ remaining == 0) goto building_name;
      /* @casm form=dec */ --remaining;
      if (/* @casm flags=reuse */ remaining == 0) goto unit_name;
      /* @casm wide=dx:ax init=uninit */ uint8_t far *result;
      result = (name = /* @casm form=shared-call order=rtl */ find_nth_string_in_buf(default_construction_name_id));
      /* @casm pad=nop */
      goto done;
    building_name:;
      result = (name = /* @casm form=shared-call order=rtl */ find_nth_string_in_buf(
          (/* @casm form=shift-add */ BuildingRecord[lookup_index]).name_resource_index));
    done:;
      return result;
    unit_name:;
      result = (name = /* @casm form=shared-call order=rtl */ find_nth_string_in_buf(
          (/* @casm form=shift-add */ UnitTypeNameRecord[lookup_index]).name_resource_index));
      goto done;
}

/* ── get_unit_cost_and_moves.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0925A size=170 locals="enum ConstructionCategory category, cost, lookup_index, tool_cost" note="Query construction hammer cost and scaled tool cost (live colony UI confirmed)." force-fragment=1 */
int16_t get_unit_cost_and_moves(int16_t construction_id, int16_t *out_tools) {
#ifndef __CASM__
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t category;
#else
  enum ConstructionCategory category;
#endif
  /* @casm loc=stack */ int16_t cost;
  /* @casm loc=stack */ int16_t lookup_index;
  /* @casm loc=stack */ int16_t tool_cost;
#endif
    // @casm reg=ax
    int16_t computed_requirement;
    tool_cost = 0;
    category = classify_unit_type(construction_id, &lookup_index);
    // @casm cmp=dec
    if (category == CONSTRUCTION_BUILDING) goto building;
    // @casm cmp=dec
    if (category == CONSTRUCTION_UNIT) goto unit;
    goto invalid;
  building:;
    // @casm stride=shiftadd
    cost = BuildingRecord[lookup_index].hammer_cost;
    // @casm index=reuse
    computed_requirement = BuildingRecord[lookup_index].tool_cost_base;
  scale_secondary:;
    // @casm mul=shiftadd
    computed_requirement = computed_requirement * 10;
    tool_cost = computed_requirement;
    goto output;
  unit:;
    // @casm stride=shiftadd
    computed_requirement = UnitTypeProps[lookup_index].construction_hammer_base * 32;
    cost = computed_requirement;
    if (computed_requirement >= 40) goto at_least_40;
    cost = 40;
    // @casm pad=nop
    goto unit_secondary;
  at_least_40:;
    if (computed_requirement >= 52) goto unit_secondary;
    cost = 52;
  unit_secondary:;
    // @casm stride=shiftadd
    computed_requirement = UnitTypeProps[lookup_index].construction_tool_base;
    // @casm pad=nop
    goto scale_secondary;
  invalid:;
    cost = 0;
  output:;
    if (out_tools != 0) {
      // @casm ptr=near-word
      *out_tools = tool_cost;
    }
    return cost;
}

/* ── check_can_produce.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x09304 size=380 save-regs=si locals="enum ProductionEligibility result, minimum_stock, teaching_category, slot_index, cargo_count, _pad_0c, int16_t cargo_slots[2], enum Profession profession, required_building" note="Check worker assignment availability, building prerequisites and equipment stock." */
int16_t check_can_produce(enum WorkerAssignment assignment_slot) {
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t result;
#else
  enum ProductionEligibility result;
#endif
  /* @casm loc=stack */ int16_t minimum_stock;
  /* @casm loc=stack */ int16_t teaching_category;
  /* @casm loc=stack */ int16_t slot_index;
  /* @casm loc=stack */ int16_t cargo_count;
  int16_t cargo_slots[2];
  /* @casm loc=stack */ 
#ifdef __CASM__
  int16_t profession;
#else
  enum Profession profession;
#endif
  /* @casm loc=stack */ int16_t required_building;
  result = PRODUCTION_AVAILABLE;
  /* @casm branch=near */ if (assignment_slot >= 19) goto equipment_checks;
  {
    /* @casm loc=ax */ int16_t building = get_building_type(assignment_slot);
    required_building = building;
    if (/* @casm form=or */ building >= 0) {
      /* @casm loc=ax */ int16_t present = get_colony_flag_bit_cur(building);
      if (/* @casm form=or */ present == 0) {
        result = present;
      }
    }
  }
  /* @casm branch=near */ if (assignment_slot != 18) goto production_done;
  {
    /* @casm loc=ax */ int16_t classified_profession = get_player_field_40(production_query_colonist_slot);
    profession = classified_profession;
    if (classified_profession == PROF_FREE_COLONIST_ALT) {
      profession = PROF_INDENTURED_SERVANT;
    }
  }
  {
    /* @casm loc=ax */ int16_t category_value = (/* @casm form=shift */ UnitTypeTable[profession]).teaching_category;
    teaching_category = category_value;
    if (category_value == 4) {
      result = PRODUCTION_UNAVAILABLE;
    }
    if (category_value == 3) {
      /* @casm loc=ax */ int16_t university_present = get_colony_flag_bit_cur(14);
      if (/* @casm form=or */ university_present == 0) {
        result = university_present;
      }
    }
  }
  /* @casm branch=near */ if (teaching_category != 2) goto production_done;
  {
    /* @casm loc=ax */ int16_t college_present = get_colony_flag_bit_cur(13);
    if (/* @casm form=or */ college_present == 0) goto college_absent;
    /* @casm branch=near */ goto production_done;
college_absent:
    result = college_present;
    return result;
  }
equipment_checks:
  cargo_count = fill_production_slots(cargo_slots, assignment_slot);
  {
    /* @casm loc=ax */ int16_t classified_profession = get_player_field_40(production_query_colonist_slot);
    profession = classified_profession;
    if (assignment_slot <= 19) goto lift_93dc;
    if (/* @casm form=imm16 */ classified_profession != 27) goto lift_93dc;
  }
excluded_profession:
  result = PRODUCTION_UNAVAILABLE;
  /* @casm pad=nop */ return result;
lift_93dc:
  {
    /* @casm loc=ax */ int16_t category = assignment_slot;
    if ((category -= 19) == 0) goto lift_93ec;
    if ((category -= 5) == 0) goto lift_9414;
    /* @casm branch=short pad=nop */ goto cargo_loop_entry;
  }
lift_93ec:
  if (profession != 24) goto cargo_loop_entry;
  if ((int16_t)current_colony_flag_id >= 4) goto cargo_loop_entry;
  if ((/* @casm form=imul */ Player[current_colony_flag_id]).control == 0) goto excluded_profession;
cargo_loop_entry:
  if (cargo_count < 0) goto production_done;
  slot_index = 0;
  /* @casm branch=short pad=nop2 */ goto cargo_loop_test;
lift_9414:
  if (/* @casm form=or */ get_colony_flag_bit_cur(37) != 0) goto cargo_loop_entry;
  if (profession == 24) goto cargo_loop_entry;
  /* @casm branch=short pad=nop */ goto excluded_profession;
tools_requirement:
  minimum_stock = 20;
compare_stock:
  {
    /* @casm loc=ax */ int16_t required_stock = minimum_stock;
    /* @casm loc=si */ int16_t material_off = cargo_slots[slot_index];
    material_off <<= 1;
    /* @casm loc=bx */ uint8_t *colony_bytes = (uint8_t *)current_colony;
    /* @casm form=dir-rm */ if (((struct Colony *)(colony_bytes + material_off))->stock[0] < required_stock) {
      result = PRODUCTION_INSUFFICIENT_STOCK;
    }
  }
  /* @casm form=inc */ ++slot_index;
cargo_loop_test:
  {
    /* @casm loc=ax */ int16_t loaded_word = slot_index;
    if (/* @casm form=dir-rm */ cargo_count <= loaded_word) goto production_done;
    /* @casm loc=ax */ uint16_t cargo_val = (uint16_t)cargo_slots[loaded_word];
    if (cargo_val == 14) goto tools_requirement;
    if (cargo_val > 14) goto lift_946a;
    {
      /* @casm loc=al */ uint8_t low = (uint8_t)cargo_val;
      if (/* @casm form=or */ low == 0) goto lift_9472;
      low -= 8;
      (void)low;
    }
  }
lift_946a:
  minimum_stock = 50;
  /* @casm branch=short pad=nop */ goto compare_stock;
lift_9472:
  minimum_stock = 0;
  /* @casm branch=short pad=nop */ goto compare_stock;
production_done:
  return result;
}

/* ── transfer_cargo_to_unit.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x09480 size=80 save-regs=si locals=return_word note="Transfer cargo from colony stock to a unit, capped at 100." */
int16_t transfer_cargo_to_unit(int16_t unit_idx, int16_t cargo_type, int16_t max_amount) {
  /* @casm init=uninit */ int16_t return_word
#ifndef __CASM__
  = 0
#endif
  ;
  /* @casm loc=si */ int16_t ci = cargo_type;
  ci <<= 1;
  {
    /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
    /* @casm loc=ax */ int16_t transferred = ((struct Colony *)(col + ci))->stock[0];
    if (transferred > 100) {
      transferred = 100;
    }
    if (transferred > max_amount) {
      transferred = max_amount;
    }
    nibble_table_base = transferred;
    ((struct Colony *)(col + ci))->stock[0] -= transferred;
  }
  distribute_cargo_to_unit(unit_idx, cargo_type, nibble_table_base);
  {
    /* @casm loc=bx form=imul */ uint16_t uoff = (uint16_t)unit_idx * 28;
    if (((uint8_t *)Unit + 8)[uoff] != 2) {
      ((uint8_t *)Unit + 8)[uoff] = 0;
    }
  }
  return return_word;
}

/* ── receive_cargo_from_unit.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x094D0 size=47 save-regs=si locals="return_word, cargo_slot" note="Receive cargo from a unit and add to colony stock." pad-after=1 */
int16_t receive_cargo_from_unit(int16_t unit_idx, int16_t cargo_type) {
  /* @casm loc=stack */ int16_t cargo_slot;
  /* @casm init=uninit */ int16_t return_word
#ifndef __CASM__
  = 0
#endif
  ;
  /* @casm loc=ax */ int16_t slot = sorted_list_reindex(unit_idx, cargo_type);
  cargo_slot = slot;
  if (/* @casm form=or */ slot >= 0) {
    /* @casm loc=ax */ int16_t amt = nibble_table_base;
    /* @casm loc=si */ int16_t ci = cargo_slot;
    ci <<= 1;
    {
      /* @casm loc=bx */ uint8_t *col = (uint8_t *)current_colony;
      ((struct Colony *)(col + ci))->stock[0] += amt;
    }
  }
  return return_word;
}

#ifdef __CASM__
<include>../routines/check_unit_buildable.casm</include>
#endif

/* ── count_available_unit_types.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0976A size=45 locals="available_count, construction_id" note="Count how many unit types are available for the current colony." pad-after=1 */
int16_t count_available_unit_types(void) {
  int16_t available_count = 0;
  int16_t construction_id = (int16_t)0xFFFF;
  do {
    /* @casm form=or */
    if (check_unit_buildable(construction_id) != 0) {
      /* @casm form=inc */
      ++available_count;
    }
    /* @casm form=inc */
    ++construction_id;
  } while (construction_id < 49);
  return available_count;
}
