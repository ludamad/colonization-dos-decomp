/* Resident segment 2 (seg002, CS 0x05EB, image 0x06286..0x09797) —
 * Colony economy, production, worker assignment, cargo holds, and construction rules.
 *
 * Portable 64-bit C99 standalone source covering all 89 routines included by
 * src/viceroy/seg002.casm; byte-verified CASM sources remain under src/routines/. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ── Module-local struct views for DS layouts not exposed in overlay_stubs.h ── */

/* Colony-row scratch descriptor pointed to by current_colony_row_ptr (DS:0x8D4E). */
struct Seg002ColonyRow {
    uint8_t reserved_00[5];
    uint8_t trade_count;
};

/* Packed colonist training-progress nibbles overlaid at current_colony (DS:0x8542). */
struct Seg002PackedColonyState {
    uint8_t reserved_00[0x1F];
    int8_t population;
    uint8_t reserved_20[0x40];
    uint8_t packed[16];
};

/* Extended 14-byte unit-type record starting at DS:0x5230 (4 bytes before UnitTypeProps). */
struct Seg002UnitTypeRecord {
    uint16_t name_resource_index;        /* DS:0x5230 + type*14 */
    uint8_t teacher_priest_prod_code;    /* DS:0x5232 + type*14 */
    uint8_t reserved_03;                 /* DS:0x5233 + type*14 */
    uint8_t move_budget;                 /* DS:0x5234 + type*14 */
    uint8_t combat_defense_base;         /* DS:0x5235 + type*14 */
    uint8_t combat_attack_base;          /* DS:0x5236 + type*14 */
    uint8_t cargo_capacity;              /* DS:0x5237 + type*14 */
    uint8_t reserved_08;                 /* DS:0x5238 + type*14 */
    uint8_t construction_hammer_base;    /* DS:0x5239 + type*14 */
    uint8_t construction_tool_base;      /* DS:0x523A + type*14 */
    uint8_t reserved_0b[3];              /* DS:0x523B..0x523D */
};

/* ── Module-local DS data symbols (original DS offsets noted in comments) ── */

extern uint16_t seg002_colony_dissolved_flag;                 /* DS:0x0348 */
extern uint8_t seg002_worker_assignment_scan_active;          /* DS:0x034D */
extern const uint8_t seg002_colony_lookup_error_msg[];        /* DS:0x0350 */
extern uint16_t seg002_recruitment_gate_flag;                 /* DS:0x035C */
extern uint16_t seg002_assignment_food_gate;                  /* DS:0x035E */
extern uint16_t seg002_default_construction_name_id;          /* DS:0x2DFA */
extern uint8_t seg002_terrain_penalty_table[];                /* DS:0x2F7A (stride 16) */
extern uint8_t seg002_terrain_prod_table[];                   /* DS:0x2F7B (terrain*16 + cargo) */
extern uint8_t seg002_unit_cargo_nibbles[];                   /* DS:0x3151 (Unit[].cargo_01..45, stride 28) */
extern uint8_t seg002_unit_cargo_amounts[];                   /* DS:0x3154 (Unit[].cargo_hold_0..5, stride 28) */
extern struct Seg002UnitTypeRecord seg002_unit_type_records[];/* DS:0x5230 (stride 14) */
extern int16_t seg002_trade_active_nation_word;               /* DS:0x5394 (word view of active_nation) */
extern uint8_t seg002_ai_cargo_weights[];                     /* DS:0x84BC (nation*16 + cargo) */
extern struct Seg002PackedColonyState *seg002_packed_colony;  /* DS:0x8542 (alias of current_colony) */
extern int16_t seg002_trade_selected_value;                   /* DS:0x8D4C */
extern struct Seg002ColonyRow *seg002_current_colony_row;     /* DS:0x8D4E (alias of current_colony_row_ptr) */
extern uint32_t seg002_map_random_base;                       /* DS:0x8D80..0x8D83 */
extern uint16_t seg002_colony_tile_seed;                      /* DS:0x917A */
extern uint8_t seg002_nation_power_rank[];                    /* DS:0x917C */
extern uint8_t seg002_nation_aggression_a[];                  /* DS:0x9180 */
extern uint8_t seg002_nation_aggression_b[];                  /* DS:0x9184 */
extern uint8_t seg002_nation_diplomacy_a[];                   /* DS:0x918C (nation*16 + owner) */
extern uint8_t seg002_nation_diplomacy_b[];                   /* DS:0x91CC (visitor*16 + owner) */
extern uint8_t seg002_wagon_train_count_by_nation[];          /* DS:0x9258 (nation*19) */

/* Cached pointer from last get_unit_name_ptr call for host callers. */
static uint8_t *seg002_last_unit_name_ptr = NULL;

/* ── External resident / overlay callees not declared in overlay_stubs.h ── */

extern int16_t get_nation_unit_type_simple(int16_t occupation);
extern int16_t seg002_indoor_production_code(int16_t profession);  /* 0x012B:0x0002 */
extern int16_t seg002_map_tile_lookup(uint32_t map_offset);        /* 0x09EF:0x001A */
extern void seg002_report_error(const uint8_t *message);           /* 0x181F:0x03FE */

/* ── Forward declarations for seg002-local routines not in overlay_stubs.h ── */

int16_t is_entity_at_tile(int16_t x, int16_t y);
int16_t find_colony_at_coords(int16_t x, int16_t y);
int16_t get_colony_tile_terrain_flag(int16_t x, int16_t y);
int16_t get_player_status(int16_t player_index);
void init_cargo_tracking(int16_t cargo_index, int16_t production, int16_t capacity, int16_t current_stock);
void update_cargo_tracking(int16_t cargo_index, int16_t capacity);
void adjust_cargo_for_building(int16_t cargo_index, int16_t building_type);
int16_t get_state_nibble_tier(int16_t index);
int16_t count_active_professionals(void);
int16_t get_colonist_cargo_type(int16_t slot);
int16_t find_colonist_by_cargo(int16_t slot);
int16_t get_colonist_chain_depth(int16_t slot_index);
int16_t get_field_slot_cargo(int16_t col, int16_t row, int16_t *out_cargo_ptr);
int16_t is_unit_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof);
int16_t count_units_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof);
int16_t is_tile_improvement_flag_set(int16_t col, int16_t row, uint8_t flag_mask);
int16_t count_tile_improvement_flags(int16_t col, int16_t row, int16_t flag_mask);
int16_t analyze_tile_for_colony(int16_t rel_col, int16_t rel_row);
void clear_colony_entity_grid(void);
void reassign_unassigned_workers(void);
int16_t count_scored_units_at_colony(void);
int16_t receive_cargo_from_unit(int16_t unit_idx, int16_t cargo_type);

/* Forward declarations for typed internal helpers (matching exact 16-bit semantics
 * where overlay_stubs.h carries auto-generated uint8_t placeholder signatures). */
static void seg002_update_nation_treasury_i32(int16_t nation_index, int32_t delta);
static void seg002_subtract_nation_treasury_i32(int16_t nation_index, int32_t amount);
static int16_t seg002_get_profession_surplus_ptr(int16_t profession_index, int16_t *out_unit_prod);
static int16_t seg002_find_tile_by_cargo_type_ptr(int16_t cargo, int16_t *out_row, int16_t *out_col);
int16_t seg002_calc_cargo_production_score_ptr(int16_t rank, int16_t *out_category);
static uint8_t *seg002_get_unit_name_str(int16_t construction_id);

/* ============================================================================
 * 1. Building Chain Traversal & Colony Production Tier (0x06286..0x063F3)
 * ============================================================================ */

/* [01] 0x06286: Count building flags set in a BuildingRecord.next_flag chain. */
int16_t count_chain_links(uint8_t start, uint8_t index) {
    int16_t count = 0;
    int16_t current = (int16_t)(int8_t)index;

    do {
        if (get_colony_flag_bit(start, (uint8_t)current) != 0) {
            ++count;
        }
        current = (int16_t)BuildingRecord[current].next_flag;
    } while (current >= 0);

    return count;
}

/* [02] 0x062C0: Follow BuildingRecord.next_flag links to the terminal record index. */
int16_t follow_chain_12stride(uint8_t index) {
    int16_t current = (int16_t)(int8_t)index;

    while (BuildingRecord[current].next_flag >= 0) {
        current = (int16_t)BuildingRecord[current].next_flag;
    }
    return current;
}

/* [03] 0x062E4: Return the last present building flag along a next_flag chain, or -1. */
int16_t find_chain_tail(uint8_t index) {
    int16_t current = (int16_t)(int8_t)index;
    int16_t result = -1;

    while (current >= 0) {
        if (get_colony_flag_bit_cur((uint8_t)current) == 0) {
            break;
        }
        result = current;
        current = (int16_t)BuildingRecord[current].next_flag;
    }
    return result;
}

/* [04] 0x06320: Return bounded work-area tier (2..4) from colony building chain 10. */
int16_t get_max_production_tier(void) {
    int16_t tier = count_colony_flag_chain(10);
    if (tier > 2) {
        tier = 2;
    }
    return (int16_t)(tier + 2);
}

/* [05] 0x06334: Convert production tier (1/2/3/other) to step size (4/8/12/32). */
int16_t get_tier_step_size(void) {
    switch (get_max_production_tier()) {
    case 1:
        return 4;
    case 2:
        return 8;
    case 3:
        return 12;
    default:
        return 32;
    }
}

/* [06] 0x06370: Test whether world tile (x, y) belongs to current_colony's work area. */
int16_t is_entity_at_tile(int16_t x, int16_t y) {
    int16_t max_slots;
    int16_t iter;

    if (check_bounds_2d((uint8_t)x, (uint8_t)y) == 0) {
        return 0;
    }

    max_slots = (int16_t)colony_work_slot_count_by_tier[get_max_production_tier()];
    if (current_colony->x == (uint8_t)x && current_colony->y == (uint8_t)y) {
        return 1;
    }

    for (iter = 0; iter < max_slots; ++iter) {
        uint8_t tile_x = (uint8_t)((int16_t)current_colony->x + (int16_t)colony_x_coords[iter]);
        uint8_t tile_y = (uint8_t)((int16_t)current_colony->y + (int16_t)colony_y_coords[iter]);
        if (tile_x == (uint8_t)x && tile_y == (uint8_t)y) {
            return 1;
        }
    }
    return 0;
}

/* ============================================================================
 * 2. Nation Treasury & Colony Field Coordinates (0x063F4..0x06795)
 * ============================================================================ */

/* [07] 0x063F4: Return the 32-bit treasury gold for a nation index. */
uint32_t get_colony_treasury(uint8_t colony_index) {
    return Nation[colony_index].gold;
}

/* Full 32-bit signed treasury update clamped to [0, 999999]. */
static void seg002_update_nation_treasury_i32(int16_t nation_index, int32_t delta) {
    int32_t updated = (int32_t)get_colony_treasury((uint8_t)nation_index) + delta;

    if (updated < 0) {
        updated = 0;
    } else if (updated > 999999L) {
        updated = 999999L;
    }
    Nation[nation_index].gold = (uint32_t)updated;
}

/* Full 32-bit signed treasury subtraction helper. */
static void seg002_subtract_nation_treasury_i32(int16_t nation_index, int32_t amount) {
    seg002_update_nation_treasury_i32(nation_index, -amount);
}

/* [08] 0x06406: Add signed 32-bit delta (lo/hi) to nation treasury, clamped to [0, 999999]. */
int16_t update_nation_treasury(uint8_t colony_index, uint8_t amount_lo, uint8_t amount_hi) {
    int32_t delta = (int32_t)casm_make32((uint16_t)amount_hi, (uint16_t)amount_lo);
    seg002_update_nation_treasury_i32((int16_t)colony_index, delta);
    return 0;
}

/* [09] 0x06446: Subtract 32-bit amount (lo/hi) from nation treasury via negation. */
int16_t colony_field_set_negated(uint8_t colony_id, uint8_t long_val_lo, uint8_t long_val_hi) {
    int32_t amount = (int32_t)casm_make32((uint16_t)long_val_hi, (uint16_t)long_val_lo);
    seg002_subtract_nation_treasury_i32((int16_t)colony_id, amount);
    return 0;
}

/* [10] 0x06462: Format a nation's treasury gold into a string buffer. */
void call_chain_63F4_01E8(uint8_t nation_index, uint8_t *buffer) {
    uint32_t treasury = get_colony_treasury(nation_index);
    append_treasury_value(buffer, treasury);
}

/* [11] 0x0647C: Print a nation's treasury gold via the UI overlay formatter. */
void call_chain_63F4_01FC(uint8_t nation_index) {
    uint32_t treasury = get_colony_treasury(nation_index);
    print_treasury_value(treasury);
}

/* [12] 0x06492: Map 5x5 colony-local coordinates (center 2,2) to field slot 0..19, or -1. */
int16_t find_colony_at_coords(int16_t x, int16_t y) {
    int8_t dx = (int8_t)(x - 2);
    int8_t dy = (int8_t)(y - 2);
    int16_t i;

    for (i = 0; i < 20; ++i) {
        if (colony_x_coords[i] == dx && colony_y_coords[i] == dy) {
            return i;
        }
    }
    return -1;
}

/* [13] 0x064D0: Read layer-B bit 4 (0x10) for a valid colony-local 5x5 tile. */
int16_t get_colony_tile_terrain_flag(int16_t x, int16_t y) {
    if (find_colony_at_coords(x, y) >= 0) {
        int16_t world_x = x + (int16_t)current_colony->x - 2;
        int16_t world_y = y + (int16_t)current_colony->y - 2;
        return (int16_t)(screen_read_b((uint8_t)world_x, (uint8_t)world_y) & 0x10u);
    }
    return 0;
}

/* [14] 0x06518: Set or clear layer-B bit 4 (0x10) for a valid colony-local 5x5 tile. */
int16_t set_colony_tile_terrain(uint8_t x, uint8_t y, uint8_t value) {
    int16_t lx = (int16_t)(int8_t)x;
    int16_t ly = (int16_t)(int8_t)y;

    if (find_colony_at_coords(lx, ly) >= 0) {
        int16_t world_x = lx + (int16_t)current_colony->x - 2;
        int16_t world_y = ly + (int16_t)current_colony->y - 2;
        set_map_layer_bit((uint8_t)world_x, (uint8_t)world_y, 16, value);
    }
    return 0;
}

/* [15] 0x06556: Return resident colonist slot assigned to 5x5 local tile, or -1. */
int8_t get_colony_field_70(uint8_t x, uint8_t y) {
    int16_t field = find_colony_at_coords((int16_t)(int8_t)x, (int16_t)(int8_t)y);
    if (field >= 0) {
        return current_colony->tiles[field];
    }
    return -1;
}

/* [16] 0x06582: Assign a colonist slot (or -1 to clear) to a 5x5 colony tile and
 * resolve Indian land purchase / fallback native production tension. */
void process_trade_at_colony(int16_t rel_col, int16_t rel_row, int16_t cargo_assign) {
    int16_t tile_slot = find_colony_at_coords(rel_col, rel_row);
    int16_t colony_idx = find_colony_at_tile(current_colony->x, current_colony->y);
    int16_t abs_col;
    int16_t abs_row;
    int16_t grid_idx;
    int16_t resource_type;
    int8_t assigned_worker;

    if (tile_slot < 0) {
        return;
    }

    assigned_worker = (int8_t)cargo_assign;
    current_colony->tiles[tile_slot] = assigned_worker;
    if (assigned_worker < 0) {
        return;
    }
    if (seg002_worker_assignment_scan_active != 0) {
        return;
    }

    abs_row = (int16_t)current_colony->y + rel_row - 2;
    abs_col = (int16_t)current_colony->x + rel_col - 2;

    if (get_colony_owner_at_tile((uint8_t)abs_col, (uint8_t)abs_row) < 0) {
        if (get_tribe_at_tile((uint8_t)abs_col, (uint8_t)abs_row) < 0) {
            set_tile_visitor_nibble((uint8_t)abs_col, (uint8_t)abs_row, current_colony->nation);
        }
    }

    grid_idx = (int16_t)(rel_col * 5 + rel_row);
    resource_type = (int16_t)tile_owner_grid_a[grid_idx];
    if (resource_type >= 0) {
        int16_t trade_amount = 0;
        uint8_t nation = current_colony->nation;

        trade_overlay_update_tile_display(abs_col, abs_row, -1, colony_idx);

        if (nation >= 4 || Player[nation].control != 0) {
            int32_t treasury;
            int32_t remaining;
            int32_t half_amount;

            trade_amount = trade_overlay_compute_amount(
                seg002_trade_selected_value,
                (int16_t)nation,
                abs_col,
                abs_row
            );
            treasury = (int32_t)get_colony_treasury(nation);
            remaining = treasury - (int32_t)trade_amount;
            half_amount = (int32_t)(trade_amount >> 1);

            if (remaining >= half_amount) {
                ++seg002_current_colony_row->trade_count;
                seg002_subtract_nation_treasury_i32((int16_t)nation, (int32_t)trade_amount);
            } else {
                trade_amount = 0;
            }
        }

        if (trade_amount == 0) {
            int16_t difficulty_bonus = 0;
            int16_t base_multiplier;
            int16_t scaled_multiplier;
            int16_t production_credit;

            if (seg002_trade_active_nation_word < 4 &&
                Player[seg002_trade_active_nation_word].control == 0) {
                difficulty_bonus = (int16_t)difficulty;
            }

            base_multiplier = (int16_t)(difficulty_bonus + 5);
            scaled_multiplier = base_multiplier;
            if (nearest_colony_distance <= 2) {
                scaled_multiplier <<= 1;
            }
            if (nearest_colony_distance <= 1) {
                scaled_multiplier = (int16_t)(scaled_multiplier + base_multiplier);
            }

            production_credit = scaled_multiplier;
            if (get_tile_resource_type((uint8_t)abs_col, (uint8_t)abs_row) != -1) {
                production_credit = (int16_t)(production_credit * 2);
            }

            trade_overlay_apply_credit(
                (int16_t)(resource_type - 4),
                (int16_t)current_colony->nation,
                production_credit,
                0
            );
        }

        tile_owner_grid_a[grid_idx] = -1;
    }

    set_colony_tile_terrain((uint8_t)rel_col, (uint8_t)rel_row, 1);
}

/* ============================================================================
 * 3. Colony Unit Chains, Census & Capacity (0x06796..0x0699B)
 * ============================================================================ */

/* [17] 0x06796: Return 1 if Unit[colony_index]'s type maps to a nonnegative status entry. */
int16_t colony_owner_is_alive(int16_t colony_index) {
    uint8_t unit_type = Unit[colony_index].type;
    return (player_status_table2[unit_type] >= 0) ? 1 : 0;
}

/* [18] 0x067B2: Return signed DS:0x030E table entry indexed by Unit[unit_index].type. */
int16_t get_colony_owner_status(int16_t unit_index) {
    uint8_t unit_type = Unit[unit_index].type;
    return (int16_t)player_status_table2[unit_type];
}

/* [19] 0x067C6: Return signed table entry from player_status_table (DS:0x02F5). */
int16_t get_player_status(int16_t player_index) {
    return (int16_t)player_status_table[player_index];
}

/* [20] 0x067D4: Return unit index of the Nth alive-owner unit in colony_iteration_cursor chain. */
int16_t find_nth_alive_colony_owner(uint8_t target_rank) {
    int16_t best_match = -1;
    int16_t owner_rank = -1;
    int16_t requested = (int16_t)(int8_t)target_rank;
    int16_t cursor = (int16_t)colony_iteration_cursor;

    while (cursor >= 0 && best_match < 0) {
        if (colony_owner_is_alive(cursor) != 0) {
            ++owner_rank;
            if (owner_rank == requested) {
                best_match = cursor;
            }
        }
        cursor = get_next_colony_index(cursor);
    }
    return best_match;
}

/* [21] 0x0681E: Return (current_colony->population + alive_rank) for unit matching target_rank. */
int16_t find_colony_by_player_rank(int16_t target_rank) {
    int16_t result = -1;
    int16_t alive_rank = -1;
    int16_t requested = target_rank;
    int16_t cursor = (int16_t)colony_iteration_cursor;

    while (cursor >= 0 && result < 0) {
        if (colony_owner_is_alive(cursor) != 0) {
            ++alive_rank;
            if (cursor == requested) {
                result = (int16_t)((int16_t)current_colony->population + alive_rank);
            }
        }
        cursor = get_unit_next_link(cursor);
    }
    return result;
}

/* [22] 0x06870: Scan units stationed at current_colony and update census globals. */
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

/* [23] 0x06900: Return current colony storage capacity: 100 * (storage_capacity_tier + 1). */
int16_t get_difficulty_multiplier(void) {
    if (current_colony->storage_capacity_tier != 0) {
        return (int16_t)(((int16_t)current_colony->storage_capacity_tier + 1) * 100);
    }
    return 100;
}

/* [24] 0x06926: Validate map tile (x, y) and find the matching Colony record index, or -1. */
int16_t find_colony_at_coords_validated(uint8_t x, uint8_t y) {
    int16_t result = -1;
    int16_t i;

    if (check_bounds_2d(x, y) == 0) {
        return -1;
    }
    if (get_indian_nation_at_tile(x, y) < 0) {
        return -1;
    }

    for (i = 0; i < (int16_t)colony_count && result < 0; ++i) {
        if (Colony[i].x == x && Colony[i].y == y) {
            result = i;
        }
    }

    if (result < 0) {
        seg002_report_error(seg002_colony_lookup_error_msg);
    }
    return result;
}

/* ============================================================================
 * 4. Cargo Planning Scratch Tables & Colonist State Nibbles (0x0699C..0x06D83)
 * ============================================================================ */

/* [25] 0x0699C: Map production slot (0..18) to starting building flag index, or -1. */
int16_t get_building_type(uint8_t slot_index) {
    int16_t slot = (int16_t)(int8_t)slot_index;
    if (slot < 19) {
        return (int16_t)building_type_table[slot];
    }
    return -1;
}

/* Full pointer-accepting implementation of get_profession_surplus. */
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

/* [26] 0x069BC: Return production surplus for a profession slot. */
int16_t get_profession_surplus(uint8_t profession_index, uint8_t out_unit_prod_unused) {
    (void)out_unit_prod_unused;
    return seg002_get_profession_surplus_ptr((int16_t)(int8_t)profession_index, NULL);
}

/* [27] 0x06A02: Initialize overflow, unit_prod headroom, and cap scratch tables for one cargo. */
void init_cargo_tracking(int16_t cargo_index, int16_t production, int16_t capacity, int16_t current_stock) {
    overflow_table[cargo_index] = 0;
    unit_prod_table[cargo_index] = 0;
    cap_table[cargo_index] = capacity;

    if (capacity > production) {
        overflow_table[cargo_index] = (int16_t)(capacity - production);
    }
    if ((int16_t)(current_stock + production) < capacity) {
        unit_prod_table[cargo_index] = (int16_t)(capacity - current_stock - production);
    }
}

/* [28] 0x06A46: Update cargo tracking for a cargo slot from current_colony stock & deltas. */
void update_cargo_tracking(int16_t cargo_index, int16_t capacity) {
    int16_t production = prod_delta_table[cargo_index];

    if (cargo_index == CARGO_TOOLS && unit_prod_table[CARGO_ORE] != 0) {
        production = (int16_t)(production - unit_prod_table[CARGO_ORE]);
    }
    init_cargo_tracking(cargo_index, production, capacity, current_colony->stock[cargo_index]);
}

/* [29] 0x06A84: Derive raw cargo demand target from finished building production & chain tier. */
void adjust_cargo_for_building(int16_t cargo_index, int16_t building_type) {
    int16_t full_capacity = prod_delta_table[building_type];
    int16_t adjusted_capacity = full_capacity;

    if (count_colony_flag_chain((uint8_t)get_building_type((uint8_t)building_type)) > 2) {
        adjusted_capacity = (int16_t)((adjusted_capacity * 2) / 3);
    }

    update_cargo_tracking(cargo_index, adjusted_capacity);

    if (unit_prod_table[cargo_index] != 0 && full_capacity != adjusted_capacity) {
        if (unit_prod_table[cargo_index] == adjusted_capacity) {
            unit_prod_table[cargo_index] = full_capacity;
        } else {
            int16_t tripled = (int16_t)(unit_prod_table[cargo_index] * 3);
            unit_prod_table[cargo_index] = (int16_t)(tripled / 2);
        }
    }
}

/* [30] 0x06B02: Return 1 if current stock + production exceeds target capacity for a cargo. */
int16_t check_resource_over_limit(uint8_t resource_index) {
    int16_t idx = (int16_t)resource_index;
    int16_t projected = (int16_t)(current_colony->stock[idx] + prod_delta_table[idx]);
    return (projected > cap_table[idx]) ? 1 : 0;
}

/* [31] 0x06B2A: Read 4-bit training progress nibble from colony+0x60 for a colonist slot. */
int16_t get_state_nibble(uint8_t index) {
    int16_t idx = (int16_t)(int8_t)index;
    uint8_t packed;

    if (current_colony == NULL || idx < 0 || (int16_t)current_colony->population <= idx) {
        return 0;
    }

    packed = current_colony->colonist_state_nibbles[idx >> 1];
    if ((idx & 1) != 0) {
        packed >>= 4;
    }
    return (int16_t)(packed & 0x0Fu);
}

/* [32] 0x06B6C: Write clamped 4-bit training progress nibble (0..15) into colony+0x60. */
int16_t set_state_nibble(uint8_t index, uint8_t value) {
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

/* [33] 0x06BB4: Remove colonist at slot, compacting occupation/profession/nibbles/tiles. */
int16_t copy_tile_assignments_forward(uint8_t slot) {
    int16_t s = (int16_t)(int8_t)slot;
    int16_t i;
    int16_t tile_j;

    for (i = s; i < (int16_t)current_colony->population - 1; ++i) {
        current_colony->occupation[i] = current_colony->occupation[i + 1];
        current_colony->profession[i] = current_colony->profession[i + 1];
        set_state_nibble((uint8_t)i, (uint8_t)get_state_nibble((uint8_t)(i + 1)));
    }

    for (tile_j = 0; tile_j < 20; ++tile_j) {
        int8_t assigned = current_colony->tiles[tile_j];
        if (assigned == (int8_t)s) {
            current_colony->tiles[tile_j] = -1;
        } else if (assigned > (int8_t)s) {
            --current_colony->tiles[tile_j];
        }
    }

    --current_colony->population;
    current_colony->rebel_divisor -= 100u;
    return 0;
}

/* [34] 0x06C3E: Fill table_ptr with required equipment cargo codes for assignment_slot. */
int16_t fill_production_slots(int16_t *table_ptr, enum WorkerAssignment assignment_slot) {
    int16_t slot_count = 0;

    switch (assignment_slot) {
    case ASSIGN_SOLDIER:
        table_ptr[slot_count++] = CARGO_MUSKETS;
        break;
    case ASSIGN_PIONEER:
        table_ptr[slot_count++] = CARGO_TOOLS;
        break;
    case ASSIGN_SCOUT:
        table_ptr[slot_count++] = CARGO_HORSES;
        break;
    case ASSIGN_DRAGOON:
        table_ptr[slot_count++] = CARGO_MUSKETS;
        table_ptr[slot_count++] = CARGO_HORSES;
        break;
    case ASSIGN_FREE_COLONIST:
    case ASSIGN_MISSIONARY:
    default:
        break;
    }
    return slot_count;
}

/* [35] 0x06CC8: Return resident colonist occupation or stationed unit status for overflow rank. */
int16_t get_colony_status_at_rank(uint8_t rank) {
    int16_t r = (int16_t)(int8_t)rank;
    int16_t population = (int16_t)current_colony->population;

    if (r < population) {
        return (int16_t)current_colony->occupation[r];
    }
#ifdef __CASM__
    return get_colony_owner_status(
        (uint8_t)find_nth_alive_colony_owner((uint8_t)(r - population))
    );
#else
    {
        int16_t unit_idx = find_nth_alive_colony_owner((uint8_t)(r - population));
        if (unit_idx < 0) {
            return 0;
        }
        return get_colony_owner_status(unit_idx);
    }
#endif
}

/* [36] 0x06D02: Return resident colonist profession or stationed unit profession for overflow rank. */
int16_t get_player_field_40(uint8_t player_index) {
    int16_t idx = (int16_t)(int8_t)player_index;
    int16_t population = (int16_t)current_colony->population;

    if (idx < population) {
        return (int16_t)current_colony->profession[idx];
    }
    {
        int16_t unit_idx = find_nth_alive_colony_owner((uint8_t)(idx - population));
#ifndef __CASM__
        if (unit_idx < 0) {
            return 0;
        }
#endif
        return (int16_t)(int8_t)Unit[unit_idx].profession;
    }
}

/* [37] 0x06D3C: Write resident colonist or stationed unit profession (normalizing 23 -> 21). */
int16_t set_player_field_40(uint8_t player_index, uint8_t value) {
    int16_t idx = (int16_t)(int8_t)player_index;
    int16_t prof = (int16_t)(int8_t)value;
    int16_t population = (int16_t)current_colony->population;

    if (prof == 23) {
        prof = 21;
    }

    if (idx < population) {
        current_colony->profession[idx] = (uint8_t)prof;
    } else {
        int16_t unit_idx = find_nth_alive_colony_owner((uint8_t)(idx - population));
#ifndef __CASM__
        if (unit_idx < 0) {
            return 0;
        }
#endif
        Unit[unit_idx].profession = (uint8_t)prof;
    }
    return 0;
}

/* ============================================================================
 * 5. Colonist Roles, Flag Bits & Worker Assignment (0x06D84..0x072D9)
 * ============================================================================ */

/* [38] 0x06D84: Convert training progress nibble to tier 0..3 (thresholds 4, 8, 15). */
int16_t get_state_nibble_tier(int16_t index) {
    int16_t value = get_state_nibble((uint8_t)index);

    if (value >= 15) {
        return 3;
    }
    if (value >= 8) {
        return 2;
    }
    if (value >= 4) {
        return 1;
    }
    return 0;
}

/* [39] 0x06DCC: Compute colonist sprite/production code from occupation, profession, and unit type. */
int16_t consume_food_for_unit(uint8_t colonist_slot) {
    int16_t slot = (int16_t)(int8_t)colonist_slot;
    int16_t occupation = get_colony_status_at_rank((uint8_t)slot);
    int16_t profession = get_player_field_40((uint8_t)slot);
    int16_t result;
    int16_t is_prof;

    if (occupation <= 19) {
        if (profession == PROF_FREE_COLONIST_ALT) {
            profession = PROF_FREE_COLONIST;
        }
        return seg002_indoor_production_code(profession);
    }

    result = (int16_t)(occupation + 82);
    is_prof = (profession == occupation) ? 1 : 0;
    if (profession == PROF_VETERAN_SOLDIER && occupation == ASSIGN_DRAGOON) {
        is_prof = 1;
    }
    if (is_prof == 0) {
        result = (int16_t)(occupation + 54);
    }

    if (occupation == ASSIGN_SOLDIER || occupation == ASSIGN_DRAGOON) {
        int16_t unit_idx = find_nth_alive_colony_owner(
            (uint8_t)(slot - (int16_t)current_colony->population)
        );
        uint8_t unit_type = Unit[unit_idx].type;
        if (unit_type == 9 || unit_type == 7) {
            result = (int16_t)seg002_unit_type_records[unit_type].teacher_priest_prod_code;
        }
    }
    return result;
}

/* [40] 0x06E9A: Classify transition category (0..3) from slot vs population and occupation >= 19. */
int16_t get_player_category(uint8_t player_index, uint8_t value) {
    int16_t idx = (int16_t)(int8_t)player_index;
    int16_t occ = (int16_t)(int8_t)value;

    if ((int16_t)current_colony->population > idx) {
        return (occ < 19) ? 0 : 2;
    }
    return (occ >= 19) ? 1 : 3;
}

/* [41] 0x06EE0: Set or clear a building flag bit in current_colony->buildings[]. */
int16_t set_game_flag_bit(uint8_t bit_index, uint8_t value) {
    uint8_t mask = (uint8_t)(1u << (bit_index & 7u));
    int16_t byte_index = (int16_t)(bit_index >> 3);

    if (value != 0) {
        current_colony->buildings[byte_index] |= mask;
    } else {
        current_colony->buildings[byte_index] &= (uint8_t)(~mask);
    }
    return 0;
}

/* [42] 0x06F18: Assign a colonist/unit to a colony occupation or field/map role,
 * crediting returned equipment, executing the role transition, and debiting new equipment. */
int16_t assign_colonist_to_slot(uint8_t colonist_slot, uint8_t building_type) {
    int16_t slot = (int16_t)(int8_t)colonist_slot;
    int16_t target_occ = (int16_t)(int8_t)building_type;
    int16_t prior_occupation;
    int16_t cargo_list[3];
    int16_t cargo_count;
    uint8_t building_buf[16];
    int16_t loop_idx;
    int16_t amount;
    int16_t action_type;
    int16_t return_val = 0;
    int16_t unit_index;
    int16_t tools_cap;

    prior_occupation = get_colony_status_at_rank((uint8_t)slot);
    cargo_count = fill_production_slots(cargo_list, (enum WorkerAssignment)prior_occupation);

    /* Phase 1: Credit equipment returned from the previous assignment to colony stock. */
    for (loop_idx = 0; loop_idx < cargo_count; ++loop_idx) {
        int16_t cargo_code = cargo_list[loop_idx];
        unit_index = find_nth_alive_colony_owner(
            (uint8_t)(slot - (int16_t)current_colony->population)
        );
        if (cargo_code == CARGO_TOOLS) {
            amount = (int16_t)Unit[unit_index].cargo_hold_5;
        } else if (cargo_code == CARGO_FOOD) {
            amount = 0;
        } else {
            amount = 50;
        }
        current_colony->stock[cargo_code] = (int16_t)(current_colony->stock[cargo_code] + amount);
    }

    /* Phase 2: Prepare per-cargo debit table and dispatch assignment category. */
    crt_memset_and_labs(building_buf, 0, 16);
    tools_cap = (int16_t)((current_colony->stock[CARGO_TOOLS] / 20) * 20);
    if (tools_cap > 100) {
        tools_cap = 100;
    }
    building_buf[CARGO_TOOLS] = (uint8_t)tools_cap;
    building_buf[CARGO_MUSKETS] = 50;
    building_buf[CARGO_HORSES] = 50;

    if (target_occ != prior_occupation) {
        set_state_nibble((uint8_t)slot, 0);
    }

    action_type = get_player_category((uint8_t)slot, (uint8_t)target_occ);
    switch (action_type) {
    case 0:
        /* Reassign an existing resident colonist to another colony occupation. */
        current_colony->occupation[slot] = (uint8_t)target_occ;
        return_val = slot;
        break;

    case 1:
        /* Re-equip an existing outside unit stationed at the colony. */
        unit_index = find_nth_alive_colony_owner(
            (uint8_t)(slot - (int16_t)current_colony->population)
        );
        Unit[unit_index].type = (uint8_t)get_nation_unit_type_simple(target_occ);
        Unit[unit_index].order = 0;
        if (target_occ == ASSIGN_PIONEER) {
            Unit[unit_index].cargo_hold_5 = building_buf[CARGO_TOOLS];
        }
        assign_refresh_unit_budget(unit_index);
        return_val = slot;
        colony_census();
        break;

    case 2: {
        /* Move a resident colonist out onto the map as a newly created unit. */
        int16_t new_unit = create_unit(
            (uint8_t)get_nation_unit_type_simple(target_occ),
            current_colony->nation,
            current_colony->x,
            current_colony->y
        );
        unit_index = new_unit;
        if (new_unit >= 0) {
            int16_t profession;
            update_unit_field_02(new_unit);
            profession = get_player_field_40((uint8_t)slot);
            Unit[unit_index].profession = (uint8_t)profession;
            if (target_occ == ASSIGN_PIONEER) {
                Unit[unit_index].cargo_hold_5 = building_buf[CARGO_TOOLS];
            }
            copy_tile_assignments_forward((uint8_t)slot);
            return_val = (int16_t)current_colony->population;
            colony_census();
        }
        break;
    }

    default:
        /* Case 3: Admit a stationed unit into the colony as a new resident colonist. */
        if ((int16_t)current_colony->population < 32) {
            int16_t colony_slot;
            unit_index = find_nth_alive_colony_owner(
                (uint8_t)(slot - (int16_t)current_colony->population)
            );
            current_colony->rebel_divisor += 100u;
            colony_slot = (int16_t)current_colony->population;
            ++current_colony->population;

            assign_colonist_to_slot((uint8_t)colony_slot, (uint8_t)target_occ);
            set_player_field_40((uint8_t)colony_slot, (uint8_t)(int8_t)Unit[unit_index].profession);
            update_recruited_unit_location(unit_index);
            return_val = colony_slot;

            if ((int16_t)current_colony->population >= 3 &&
                seg002_recruitment_gate_flag == 0 &&
                get_nation_bit_flag(current_colony->nation, 9) != 0) {
                set_game_flag_bit(0, 1);
            }
            colony_census();
        }
        break;
    }

    /* Phase 3: Debit equipment required by the new assignment from colony stock. */
    cargo_count = fill_production_slots(cargo_list, (enum WorkerAssignment)target_occ);
    for (loop_idx = 0; loop_idx < cargo_count; ++loop_idx) {
        int16_t cargo_code = cargo_list[loop_idx];
        int16_t updated_stock;
        amount = (int16_t)building_buf[cargo_code];
        updated_stock = (int16_t)(current_colony->stock[cargo_code] - amount);
        if (updated_stock < 0) {
            updated_stock = 0;
        }
        current_colony->stock[cargo_code] = updated_stock;
    }

    if (current_colony->population == 0) {
        seg002_colony_dissolved_flag = 1;
    }
    return return_val;
}

/* [43] 0x07226: Count resident colonists whose occupation equals occupation_type. */
int16_t count_colonists_by_occupation(uint8_t occupation_type) {
    int16_t target = (int16_t)(int8_t)occupation_type;
    int16_t count = 0;
    int16_t slot_idx;

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        if (get_colony_status_at_rank((uint8_t)slot_idx) == target) {
            ++count;
        }
    }
    return count;
}

/* [44] 0x0725C: Count resident colonists whose profession equals profession_type. */
int16_t count_colonists_by_profession(uint8_t profession_type) {
    int16_t target = (int16_t)(int8_t)profession_type;
    int16_t count = 0;
    int16_t slot_idx;

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        if (get_player_field_40((uint8_t)slot_idx) == target) {
            ++count;
        }
    }
    return count;
}

/* [45] 0x07292: Count resident colonists actively working in their trained profession (< 19). */
int16_t count_active_professionals(void) {
    int16_t count = 0;
    int16_t slot_idx;

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        int16_t profession = get_player_field_40((uint8_t)slot_idx);
        int16_t occupation = get_colony_status_at_rank((uint8_t)slot_idx);
        if (profession < 19 && profession == occupation) {
            ++count;
        }
    }
    return count;
}

/* ============================================================================
 * 6. Colonist Search, Random Tile, Chains & Slot Queries (0x072DA..0x076A9)
 * ============================================================================ */

/* [46] 0x072DA: Find the Nth (0-based) resident colonist with occupation_type, or -1. */
int16_t find_nth_colonist_by_occupation(uint8_t occupation_type, uint8_t n) {
    int16_t target_occ = (int16_t)occupation_type;
    int16_t target_match = (int16_t)(int8_t)n;
    int16_t match_count = -1;
    int16_t slot_idx;

    for (slot_idx = 0; slot_idx < (int16_t)current_colony->population; ++slot_idx) {
        if ((int16_t)current_colony->occupation[slot_idx] == target_occ) {
            ++match_count;
            if (match_count == target_match) {
                return slot_idx;
            }
        }
    }
    return -1;
}

/* [47] 0x07326: Seed tile RNG and look up a random tile offset near current_colony. */
int16_t get_colony_random_tile(void) {
    int32_t y_scaled = (int32_t)(int16_t)((uint16_t)current_colony->y << 8);
    uint32_t map_offset = (uint32_t)y_scaled + (uint32_t)current_colony->x + seg002_map_random_base;

    seed_random_tile(seg002_colony_tile_seed);
    return seg002_map_tile_lookup(map_offset);
}

/* [48] 0x0735A: Follow BuildingRecord.prerequisite_flag backwards to the chain root. */
int16_t follow_chain_to_end(uint8_t start_index) {
    int16_t current = (int16_t)(int8_t)start_index;

    if (current < 0) {
        return current;
    }
    while (BuildingRecord[current].prerequisite_flag >= 0) {
        current = (int16_t)BuildingRecord[current].prerequisite_flag;
    }
    return current;
}

/* [49] 0x07386: Return signed byte from signed_lookup_02ca (DS:0x02CA). */
int16_t get_byte_02CA(uint8_t index) {
    return (int16_t)signed_lookup_02ca[index];
}

/* [50] 0x07394: Resolve building slot to its chain root, verify presence, and return cargo type or -1. */
int16_t get_colonist_cargo_type(int16_t slot) {
    int16_t root_slot = follow_chain_to_end((uint8_t)slot);

    if (get_colony_flag_bit_cur((uint8_t)root_slot) != 0) {
        int16_t cargo_map_idx = (int16_t)BuildingRecord[root_slot].cargo_map_index;
        return (int16_t)building_cargo_map[cargo_map_idx];
    }
    return -1;
}

/* [51] 0x073D6: Verify building slot is present and is the canonical producer of its cargo, or -1. */
int16_t find_colonist_by_cargo(int16_t slot) {
    int16_t cargo_map_idx;
    int16_t cargo_index;

    if (get_colony_flag_bit_cur((uint8_t)slot) == 0) {
        return -1;
    }

    cargo_map_idx = (int16_t)BuildingRecord[slot].cargo_map_index;
    cargo_index = (int16_t)building_cargo_map[cargo_map_idx];
    if ((uint8_t)cargo_building_map[cargo_index] != (uint8_t)slot) {
        return -1;
    }
    return cargo_index;
}

/* [52] 0x07418: Return negated count of alive-owner units when chain root is 0, else worker count. */
int16_t count_colonies_with_alive_owners(uint8_t colony_group) {
    int16_t count = 0;

    if (follow_chain_to_end(colony_group) == 0) {
        int16_t cursor = (int16_t)colony_iteration_cursor;
        while (cursor >= 0) {
            if (colony_owner_is_alive(cursor) != 0) {
                ++count;
            }
            cursor = get_unit_next_link(cursor);
        }
        return (int16_t)(-count);
    }

    {
        int16_t occ = get_byte_02CA(colony_group);
        if (occ >= 0) {
            count = count_colonists_by_occupation((uint8_t)occ);
        }
    }
    return count;
}

/* [53] 0x07476: Return chain depth (0 = invalid/no building, 1 = single, 2 = has successor). */
int16_t get_colonist_chain_depth(int16_t slot_index) {
    int16_t depth = 0;

    if (slot_index >= 0) {
        int16_t flag = get_building_type((uint8_t)slot_index);
        if (flag >= 0) {
            depth = 1;
            if (BuildingRecord[flag].next_flag >= 0) {
                depth = 2;
            }
        }
    }
    return depth;
}

/* [54] 0x074B4: Return hard UI slot cap (200) and optionally write soft/step caps. */
int16_t get_colony_slot_limits(int16_t *out_soft, int16_t *out_hard) {
    const int16_t step = 20;
    const int16_t hard_cap = 200;

    if (out_hard != NULL) {
        *out_hard = step;
    }
    if (out_soft != NULL) {
        int16_t soft = (int16_t)(((sprite_resource->descriptor23_width + 1) * step) - 1);
        if (soft > 118) {
            soft = 118;
        }
        *out_soft = soft;
    }
    return hard_cap;
}

/* Full pointer-accepting 5x5 grid scan matching a worker slot index. */
static int16_t seg002_find_tile_by_cargo_type_ptr(int16_t cargo, int16_t *out_row, int16_t *out_col) {
    int16_t found = 0;
    int16_t col;
    int16_t row;

    for (col = 0; col < 5; ++col) {
        for (row = 0; row < 5; ++row) {
            if (get_colony_field_70((uint8_t)row, (uint8_t)col) == (int8_t)cargo) {
                if (out_row != NULL) {
                    *out_row = row;
                }
                if (out_col != NULL) {
                    *out_col = col;
                }
                found = 1;
            }
        }
    }
    return found;
}

/* [55] 0x074F6: Scan 5x5 colony grid for a tile matching cargo/slot. */
int16_t find_tile_by_cargo_type(uint8_t cargo, uint8_t out_row_unused, uint8_t out_col_unused) {
    int16_t row = 0;
    int16_t col = 0;
    (void)out_row_unused;
    (void)out_col_unused;
    return seg002_find_tile_by_cargo_type_ptr((int16_t)(int8_t)cargo, &row, &col);
}

/* [56] 0x0754C: Locate a tile assigned to cargo/slot and clear its assignment. */
int16_t clear_tile_for_cargo(uint8_t cargo) {
    int16_t row = 0;
    int16_t col = 0;

    if (seg002_find_tile_by_cargo_type_ptr((int16_t)(int8_t)cargo, &row, &col) != 0) {
        process_trade_at_colony(row, col, -1);
    }
    return 0;
}

/* [57] 0x07574: Resolve 5x5 grid position to worker occupation and write profession to *out_cargo_ptr. */
int16_t get_field_slot_cargo(int16_t col, int16_t row, int16_t *out_cargo_ptr) {
    int16_t slot_index = (int16_t)get_colony_field_70((uint8_t)col, (uint8_t)row);

    if (slot_index >= 0) {
        int16_t occupation = get_colony_status_at_rank((uint8_t)slot_index);
        if (out_cargo_ptr != NULL) {
            *out_cargo_ptr = get_player_field_40((uint8_t)slot_index);
        }
        return occupation;
    }
    return -1;
}

/* [58] 0x075AE: Check bounds and low 5 bits of tile data against [min_prof, max_prof]. */
int16_t is_unit_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof) {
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

/* [59] 0x075EE: Count how many of the 8 neighbors of (col, row) satisfy is_unit_in_prof_range. */
int16_t count_units_in_prof_range(int16_t col, int16_t row, uint8_t min_prof, uint8_t max_prof) {
    int16_t count = 0;
    int16_t idx;

    for (idx = 0; idx < 8; ++idx) {
        count = (int16_t)(count + is_unit_in_prof_range(
            (int16_t)(col + x_offsets[idx]),
            (int16_t)(row + y_offsets[idx]),
            min_prof,
            max_prof
        ));
    }
    return count;
}

/* [60] 0x07632: Return 1 if (col, row) is in bounds and map layer B matches flag_mask. */
int16_t is_tile_improvement_flag_set(int16_t col, int16_t row, uint8_t flag_mask) {
    if (check_bounds_2d((uint8_t)col, (uint8_t)row) != 0) {
        if ((screen_read_b((uint8_t)col, (uint8_t)row) & flag_mask) != 0) {
            return 1;
        }
    }
    return 0;
}

/* [61] 0x0766A: Count how many of the 8 neighbors of (col, row) have flag_mask set in layer B. */
int16_t count_tile_improvement_flags(int16_t col, int16_t row, int16_t flag_mask) {
    int16_t count = 0;
    int16_t idx;

    for (idx = 0; idx < 8; ++idx) {
        count = (int16_t)(count + is_tile_improvement_flag_set(
            (int16_t)(col + x_offsets[idx]),
            (int16_t)(row + y_offsets[idx]),
            (uint8_t)flag_mask
        ));
    }
    return count;
}

/* ============================================================================
 * 7. Field Production, Indoor Scoring & AI Colony Resource Plan (0x076AA..0x082A1)
 * ============================================================================ */

/* [62] 0x076AA: Compute special-resource yield adjustment (-1 signals base doubling). */
int16_t get_terrain_production_bonus(enum SpecialResource resource_type, enum FieldOccupation occupation) {
    int16_t bonus = 0;

    if (resource_type == RESOURCE_FOOD_FUR && occupation == OCC_FARMING) {
        bonus = 2;
    }
    if (resource_type == RESOURCE_FOOD_BONUS_A && occupation == OCC_FARMING) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_FOOD_BONUS_B && occupation == OCC_FARMING) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_FOOD_FUR && occupation == OCC_FUR_TRAPPING) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_FUR && occupation == OCC_FUR_TRAPPING) {
        bonus = (int16_t)(bonus + 3);
    }
    if (resource_type == RESOURCE_COTTON_SITE && occupation == OCC_COTTON_PLANTING) {
        bonus = -1;
    }
    if (resource_type == RESOURCE_TOBACCO_SITE && occupation == OCC_TOBACCO_PLANTING) {
        bonus = -1;
    }
    if (resource_type == RESOURCE_SUGAR_SITE && occupation == OCC_SUGAR_PLANTING) {
        bonus = -1;
    }
    if (resource_type == RESOURCE_TIMBER && occupation == OCC_LUMBERJACK) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_ORE_SILVER && occupation == OCC_ORE_MINING) {
        bonus = (int16_t)(bonus + 3);
    }
    if (resource_type == RESOURCE_ORE && occupation == OCC_ORE_MINING) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_ORE_SILVER && occupation == OCC_SILVER_MINING) {
        ++bonus;
    }
    if (resource_type == RESOURCE_SILVER && occupation == OCC_SILVER_MINING) {
        bonus = (int16_t)(bonus + 2);
    }
    if (resource_type == RESOURCE_FISH && occupation == OCC_FISHING) {
        bonus = (int16_t)(bonus + 3);
    }
    return bonus;
}

/* [63] 0x0779C: Compute per-turn yield for a single 5x5 colony field tile. */
int16_t compute_field_production(uint8_t col, uint8_t row, int16_t *out_cargo_ptr, uint8_t flag) {
    int16_t base_prod = 0;
    int16_t is_farming_or_fishing = 0;
    int16_t is_plowed = 0;
    int16_t local_cargo = 0;
    int16_t slot_cargo;
    enum FieldOccupation field_occupation;
    int16_t world_col;
    int16_t world_row;
    uint8_t tile_data;
    int16_t terrain_type;
    enum SpecialResource resource_type;
    int16_t slot_index_2;
    int16_t slot_profession;
    int16_t same_cargo;
    int16_t is_indian_convert;
    int16_t rebel_pct_raw;
    int16_t rebel_sentiment_factor;
    int16_t rebel_divisor;
    int16_t unit_bonus;
    int16_t terrain_modifier;
    uint8_t colony_nation;

    slot_cargo = get_field_slot_cargo((int16_t)(int8_t)col, (int16_t)(int8_t)row, &local_cargo);
    field_occupation = (enum FieldOccupation)slot_cargo;
    *out_cargo_ptr = slot_cargo;
    if (slot_cargo < 0) {
        return base_prod;
    }

    world_row = (int16_t)current_colony->y + (int16_t)(int8_t)row - 2;
    world_col = (int16_t)current_colony->x + (int16_t)(int8_t)col - 2;

    tile_data = (uint8_t)get_tile_data((uint8_t)world_col, (uint8_t)world_row);
    terrain_type = (int16_t)get_terrain_type_index(tile_data);
    resource_type = (enum SpecialResource)get_tile_resource_type((uint8_t)world_col, (uint8_t)world_row);

    base_prod = (int16_t)seg002_terrain_prod_table[(terrain_type << 4) + (int16_t)field_occupation];
    if (base_prod != 0) {
        if ((int16_t)field_occupation >= (int16_t)OCC_FISHING) {
            int16_t workers = count_units_in_prof_range(
                world_col,
                world_row,
                PROF_INDENTURED_SERVANT,
                PROF_PETTY_CRIMINAL
            );
            if (workers >= 8) {
                base_prod = (int16_t)(base_prod - 2);
            } else if (workers >= 6) {
                --base_prod;
            } else if (workers < 6) {
                ++base_prod;
            } else if (workers < 4) {
                base_prod = (int16_t)(base_prod + 2);
            } else if (workers < 3) {
                base_prod = (int16_t)(base_prod + 3);
            } else if (workers < 1) {
                base_prod = (int16_t)(base_prod + 4);
            }
        }

        if (field_occupation == OCC_FUR_TRAPPING) {
            if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x0Au) != 0) {
                ++base_prod;
            }
            if ((tile_data & 0x40u) != 0) {
                ++base_prod;
                if ((tile_data & 0x80u) != 0) {
                    ++base_prod;
                }
            }
        }
    }

    if (base_prod < 0) {
        base_prod = 0;
    }

    slot_index_2 = (int16_t)get_colony_field_70(col, row);
    slot_profession = get_player_field_40((uint8_t)slot_index_2);
    same_cargo = (slot_profession == (int16_t)field_occupation) ? 1 : 0;
    is_indian_convert = (slot_profession == PROF_INDIAN_CONVERT) ? 1 : 0;
    if (field_occupation == OCC_FARMING || field_occupation == OCC_FISHING) {
        is_farming_or_fishing = 1;
    }

    rebel_pct_raw = calc_colony_rebel_percent();
    rebel_sentiment_factor = (int16_t)(
        ((int16_t)current_colony->population * (100 - rebel_pct_raw) + 50) / 100
    );

    colony_nation = current_colony->nation;
    if (colony_nation < 4 && Player[colony_nation].control == 0) {
        rebel_divisor = (int16_t)(10 - (int16_t)difficulty);
    } else {
        rebel_divisor = 10;
        rebel_sentiment_factor = 0;
    }

    unit_bonus = (int16_t)(-(rebel_sentiment_factor / rebel_divisor));
    if ((current_colony->production_bonus_flags & 0x04u) != 0) {
        ++unit_bonus;
    }
    if ((current_colony->production_bonus_flags & 0x02u) != 0) {
        ++unit_bonus;
    }

    if (base_prod != 0 && unit_bonus > 0) {
        base_prod = (int16_t)(base_prod + unit_bonus);
    }

    if (same_cargo != 0 && base_prod != 0) {
        if (is_farming_or_fishing != 0) {
            base_prod = (int16_t)(base_prod + 2);
            if (unit_bonus > 0) {
                base_prod = (int16_t)(base_prod + unit_bonus);
            }
        } else {
            base_prod <<= 1;
        }
    }

    terrain_modifier = get_terrain_production_bonus(
        resource_type,
        (enum FieldOccupation)(*out_cargo_ptr)
    );
    if (resource_type == RESOURCE_FISH && base_prod <= 0) {
        terrain_modifier = 0;
    }
    if (terrain_modifier < 0) {
        base_prod <<= 1;
    } else {
        if (same_cargo != 0) {
            terrain_modifier <<= 1;
        }
        base_prod = (int16_t)(base_prod + terrain_modifier);
    }

    if (resource_type == RESOURCE_ORE_SILVER) {
        if (*out_cargo_ptr == (int16_t)OCC_ORE_MINING) {
            ++resource_work_tally;
        }
        if (*out_cargo_ptr == (int16_t)OCC_SILVER_MINING) {
            resource_work_tally = (uint8_t)(resource_work_tally + 2);
        }
    }
    if (resource_type == RESOURCE_SILVER && *out_cargo_ptr == (int16_t)OCC_SILVER_MINING) {
        ++resource_work_tally;
    }

    if (*out_cargo_ptr == (int16_t)OCC_SILVER_MINING) {
        if (resource_type == RESOURCE_NONE) {
            if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x04u) == 0) {
                is_plowed = 1;
            }
            if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x04u) == 0 &&
                base_prod != 0) {
                if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x0Au) != 0 ||
                    same_cargo != 0) {
                    base_prod = 1;
                } else {
                    base_prod = 0;
                }
            }
        }
    }

    if (field_occupation == OCC_LUMBERJACK) {
        base_prod = (int16_t)(base_prod * 2);
    }

    if (base_prod > 0 && is_plowed == 0) {
        int16_t prod_multiplier = 1;
        if ((same_cargo != 0 && is_farming_or_fishing == 0) || field_occupation == OCC_LUMBERJACK) {
            prod_multiplier = 2;
        }

        terrain_modifier = (field_occupation == OCC_FARMING) ? prod_multiplier : 0;
        if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x0Au) != 0 &&
            (int16_t)field_occupation > (int16_t)OCC_COTTON_PLANTING) {
            terrain_modifier = (int16_t)(terrain_modifier + prod_multiplier);
        }
        if ((get_tile_flags((uint8_t)world_col, (uint8_t)world_row) & 0x40u) != 0 &&
            (int16_t)field_occupation <= (int16_t)OCC_COTTON_PLANTING) {
            terrain_modifier = (int16_t)(terrain_modifier + prod_multiplier);
        }
        if ((tile_data & 0x40u) != 0) {
            terrain_modifier = (int16_t)(terrain_modifier + prod_multiplier);
            if ((tile_data & 0x80u) != 0 && terrain_modifier == prod_multiplier) {
                terrain_modifier = (int16_t)(terrain_modifier + prod_multiplier);
            }
        }
        base_prod = (int16_t)(base_prod + terrain_modifier);
    }

    if ((int16_t)field_occupation >= (int16_t)OCC_FISHING) {
        if (get_colony_flag_bit_cur(BUILDING_DOCKS) == 0) {
            base_prod = 0;
        }
    }

    if (field_occupation == OCC_FUR_TRAPPING) {
        if (get_nation_bit_flag(current_colony->nation, 8) != 0) {
            base_prod = (int16_t)(base_prod * 2);
        }
    }

    if (is_indian_convert != 0 && base_prod > 0) {
        if (field_occupation == OCC_FARMING ||
            field_occupation == OCC_TOBACCO_PLANTING ||
            field_occupation == OCC_COTTON_PLANTING ||
            field_occupation == OCC_SUGAR_PLANTING ||
            field_occupation == OCC_FUR_TRAPPING ||
            (int16_t)field_occupation >= (int16_t)OCC_FISHING) {
            ++base_prod;
        }
    }

    if (base_prod < 0) {
        base_prod = 0;
    }

    if (flag != 0 && (int16_t)field_occupation >= (int16_t)OCC_FISHING) {
        *out_cargo_ptr = CARGO_FOOD;
    }

    if (base_prod != 0 && unit_bonus < 0) {
        base_prod = (int16_t)(base_prod + unit_bonus);
        if (base_prod < 0) {
            base_prod = 0;
        }
    }

    return base_prod;
}

/* Full pointer-accepting implementation of calc_cargo_production_score (also used by ovl_14). */
int16_t seg002_calc_cargo_production_score_ptr(int16_t rank, int16_t *out_category) {
    int16_t status_rank = get_colony_status_at_rank((uint8_t)rank);
    int16_t player_field = get_player_field_40((uint8_t)rank);
    int16_t same_player = (player_field == status_rank) ? 1 : 0;
    int16_t rebel_pct = calc_colony_rebel_percent();
    int16_t rebel_factor = (int16_t)(
        ((int16_t)current_colony->population * (100 - rebel_pct) + 50) / 100
    );
    uint8_t colony_nation = current_colony->nation;
    int16_t divisor;
    int16_t flag_bonus;
    int16_t score;
    int16_t category = -1;
    int16_t building_type;
    int16_t base_tier;

    if (colony_nation < 4 && Player[colony_nation].control == 0) {
        divisor = (int16_t)(10 - (int16_t)difficulty);
    } else {
        divisor = 10;
        rebel_factor = 0;
    }

    flag_bonus = (int16_t)(-(rebel_factor / divisor));
    if ((current_colony->production_bonus_flags & 0x04u) != 0) {
        ++flag_bonus;
    }
    if ((current_colony->production_bonus_flags & 0x02u) != 0) {
        ++flag_bonus;
    }

    score = same_player ? 3 : 1;
    building_type = get_building_type((uint8_t)status_rank);
    (void)find_chain_tail((uint8_t)building_type);

    if (player_field == PROF_INDENTURED_SERVANT) {
        base_tier = 2;
    } else if (player_field == PROF_PETTY_CRIMINAL || player_field == PROF_INDIAN_CONVERT) {
        base_tier = 1;
    } else {
        base_tier = 3;
    }

    switch (status_rank) {
    case ASSIGN_RUM_DISTILLING:
    case ASSIGN_CIGAR_MAKING:
    case ASSIGN_WEAVING:
    case ASSIGN_FUR_TRADING:
    case ASSIGN_BLACKSMITHING:
    case ASSIGN_GUNSMITHING: {
        int16_t chain_count = count_colony_flag_chain((uint8_t)building_type);
        category = status_rank;
        score = (int16_t)(base_tier + flag_bonus);
        if (chain_count > 1) {
            score = (int16_t)(score + base_tier);
        }
        if (chain_count > 2) {
            score = (int16_t)(score + (score >> 1));
        }
        if (same_player != 0) {
            score <<= 1;
        }
        break;
    }

    case ASSIGN_CARPENTRY:
        category = 16;
        score = (int16_t)((same_player != 0 ? 6 : base_tier) + flag_bonus);
        if (get_colony_flag_bit_cur(BUILDING_LUMBER_MILL) != 0) {
            score <<= 1;
        }
        break;

    case ASSIGN_PREACHING:
        category = 17;
        score = (int16_t)((same_player != 0 ? 6 : base_tier) + flag_bonus);
        if (get_colony_flag_bit_cur(BUILDING_CATHEDRAL) != 0) {
            score <<= 1;
        }
        if (cargo_score_father_flag(current_colony->nation, 21) != 0) {
            score = (int16_t)(score + (score >> 1));
        }
        break;

    case ASSIGN_STATESMANSHIP:
        category = 18;
        score = (int16_t)(base_tier + flag_bonus);
        if (same_player != 0) {
            score <<= 1;
        }
        break;

    default:
        break;
    }

    if (out_category != NULL) {
        *out_category = category;
    }
    if (score < 0) {
        score = 0;
    }
    return score;
}

/* [64] 0x07BFC: Score indoor worker production value for colonist rank. */
int16_t calc_cargo_production_score(uint8_t rank, uint8_t out_category_unused) {
    (void)out_category_unused;
    return seg002_calc_cargo_production_score_ptr((int16_t)(int8_t)rank, NULL);
}

/* [65] 0x07E22: Evaluate colony biome, field yields, building outputs, founding fathers,
 * horse breeding, and populate AI cargo-planning scratch tables. */
int16_t calc_ai_colony_resource_plan(void) {
    int16_t biome_type;
    int16_t resource_type;
    int16_t fortification_level = 0;
    uint8_t tile_features;
    int16_t iterator;
    int16_t outer_row;
    int16_t inner_col;
    int16_t warehouse_count;
    int16_t warehouse_adj;
    int16_t pop_x2;
    int16_t food_demand;
    int16_t food_capacity;
    int16_t adjusted_count;

    field_fishing_yield = 0;
    resource_work_tally = 0;

    /* 1. Classify center tile biome into base food baseline. */
    biome_type = get_terrain_type_ex(current_colony->x, current_colony->y);
    if (biome_type == 24) {
        planning_food_baseline = 0;
    } else if (biome_type == 1 || biome_type == 17 || biome_type == 9) {
        planning_food_baseline = 1;
    } else if (biome_type == 27 || biome_type == 28 ||
               (biome_type >= 8 && biome_type < 24)) {
        planning_food_baseline = 2;
    } else {
        planning_food_baseline = 3;
    }

    if (difficulty == 0) {
        planning_food_baseline = (uint8_t)(planning_food_baseline + 2);
    }
    if (difficulty == 1) {
        ++planning_food_baseline;
    }
    if ((get_tile_flags(current_colony->x, current_colony->y) & 0x40u) != 0) {
        ++planning_food_baseline;
    }

    resource_type = get_tile_resource_type(current_colony->x, current_colony->y);
    tile_features = (uint8_t)get_tile_data(current_colony->x, current_colony->y);
    if ((tile_features & 0x40u) != 0) {
        fortification_level = 1;
        if ((tile_features & 0x80u) != 0) {
            fortification_level = 2;
        }
    }

    if (resource_type == RESOURCE_FOOD_BONUS_A ||
        resource_type == RESOURCE_FOOD_FUR ||
        resource_type == RESOURCE_FOOD_BONUS_B) {
        planning_food_baseline = (uint8_t)(planning_food_baseline + 2);
    }
    if ((current_colony->production_bonus_flags & 0x04u) != 0) {
        ++planning_food_baseline;
    }
    if ((current_colony->production_bonus_flags & 0x02u) != 0) {
        ++planning_food_baseline;
    }

    /* 2. Choose best raw cargo (1..7, excluding lumber=5) for center tile auto-production. */
    planning_best_cargo = -1;
    planning_best_cargo_score = 0;
    for (iterator = 1; iterator < 8; ++iterator) {
        int16_t cargo_score;
        int16_t cargo_modifier;

        if (iterator == CARGO_LUMBER) {
            continue;
        }
        cargo_score = (int16_t)seg002_terrain_prod_table[(biome_type << 4) + iterator];
        cargo_modifier = get_terrain_production_bonus(
            (enum SpecialResource)resource_type,
            (enum FieldOccupation)iterator
        );
        if (cargo_modifier < 0) {
            cargo_score <<= 1;
        } else {
            cargo_score = (int16_t)(cargo_score + cargo_modifier);
        }
        if ((int16_t)planning_best_cargo_score < cargo_score) {
            planning_best_cargo = (int8_t)iterator;
            planning_best_cargo_score = (int8_t)cargo_score;
        }
    }

    if (planning_best_cargo >= 0) {
        if (difficulty == 0) {
            ++planning_best_cargo_score;
        }
        planning_best_cargo_score = (int8_t)(planning_best_cargo_score + fortification_level);
        if ((current_colony->production_bonus_flags & 0x04u) != 0) {
            ++planning_best_cargo_score;
        }
        if ((current_colony->production_bonus_flags & 0x02u) != 0) {
            ++planning_best_cargo_score;
        }
    }

    for (iterator = 0; iterator < 20; ++iterator) {
        prod_delta_table[iterator] = 0;
    }

    prod_delta_table[CARGO_FOOD] = (int16_t)(prod_delta_table[CARGO_FOOD] + planning_food_baseline);
    if (planning_best_cargo >= 0) {
        prod_delta_table[planning_best_cargo] = (int16_t)(
            prod_delta_table[planning_best_cargo] + planning_best_cargo_score
        );
    }

    /* 3. Scan 5x5 tile grid for field production. */
    for (outer_row = 0; outer_row < 5; ++outer_row) {
        for (inner_col = 0; inner_col < 5; ++inner_col) {
            int16_t field_cargo = -1;
            int16_t field_production = compute_field_production(
                (uint8_t)inner_col,
                (uint8_t)outer_row,
                &field_cargo,
                1
            );
            if (field_cargo >= 0) {
                int16_t worker_slot = (int16_t)get_colony_field_70(
                    (uint8_t)inner_col,
                    (uint8_t)outer_row
                );
                if (current_colony->occupation[worker_slot] == OCC_FISHING) {
                    field_fishing_yield = (uint8_t)(field_fishing_yield + (uint8_t)field_production);
                }
                prod_delta_table[field_cargo] = (int16_t)(
                    prod_delta_table[field_cargo] + field_production
                );
            }
        }
    }

    /* 4. Scan resident colonists for indoor building production. */
    for (iterator = 0; iterator < (int16_t)current_colony->population; ++iterator) {
        int16_t profession_cargo = -1;
        int16_t output = seg002_calc_cargo_production_score_ptr(iterator, &profession_cargo);
        if (profession_cargo >= 0) {
            prod_delta_table[profession_cargo] = (int16_t)(
                prod_delta_table[profession_cargo] + output
            );
        }
    }

    /* 5. Crosses (slot 17) and Liberty Bells (slot 18) base + building/founding-father bonuses. */
    ++prod_delta_table[17];
    if (get_colony_flag_bit_cur(BUILDING_CHURCH) != 0) {
        ++prod_delta_table[17];
    }
    if (get_colony_flag_bit_cur(BUILDING_CATHEDRAL) != 0) {
        ++prod_delta_table[17];
    }

    planning_bonus_accumulator = 0;
    ++prod_delta_table[18];

    if (get_nation_bit_flag(current_colony->nation, 15) != 0) {
        prod_delta_table[18] = (int16_t)(
            prod_delta_table[18] + (int16_t)((uint16_t)prod_delta_table[18] >> 1)
        );
    }
    if (get_nation_bit_flag(current_colony->nation, 17) != 0) {
        uint16_t tax_factor = (uint16_t)(int16_t)(int8_t)Nation[current_colony->nation].tax_rate;
        uint16_t bell_product = (uint16_t)(tax_factor * (uint16_t)prod_delta_table[18]);
        prod_delta_table[18] = (int16_t)(prod_delta_table[18] + (int16_t)(bell_product / 100u));
    }
    if (get_nation_bit_flag(current_colony->nation, 18) != 0) {
        uint8_t nation = current_colony->nation;
        if (nation >= 4 || Player[nation].control != 0) {
            prod_delta_table[18] = (int16_t)(
                prod_delta_table[18] + (((int16_t)current_colony->population + 3) / 5)
            );
        }
    }

    prod_delta_table[18] = (int16_t)(prod_delta_table[18] + planning_bonus_accumulator);
    if (get_colony_flag_bit_cur(BUILDING_NEWSPAPER) != 0) {
        prod_delta_table[18] = (int16_t)(prod_delta_table[18] * 2);
    } else if (get_colony_flag_bit_cur(BUILDING_PRINTING_PRESS) != 0) {
        prod_delta_table[18] = (int16_t)(
            prod_delta_table[18] + (int16_t)((uint16_t)prod_delta_table[18] >> 1)
        );
    }

    /* 6. Horse breeding growth and food consumption adjustment. */
    if (current_colony->stock[CARGO_HORSES] >= 2) {
        int16_t growth_divisor = (get_colony_flag_bit_cur(BUILDING_STABLE) != 0) ? 25 : 50;
        warehouse_adj = (int16_t)(
            ((current_colony->stock[CARGO_HORSES] + growth_divisor - 1) / growth_divisor) << 1
        );
    } else {
        warehouse_adj = 0;
    }
    warehouse_count = warehouse_adj;

    pop_x2 = (int16_t)((int16_t)current_colony->population << 1);
    food_demand = (int16_t)(prod_delta_table[CARGO_FOOD] - pop_x2);
    if (food_demand < 0) {
        food_demand = 0;
    }
    {
        int16_t horse_food_cap = (int16_t)((food_demand + 1) >> 1);
        if (horse_food_cap > warehouse_count) {
            horse_food_cap = warehouse_count;
        }
        warehouse_adj = horse_food_cap;
    }

    food_capacity = get_difficulty_multiplier();
    {
        int16_t horse_space = (int16_t)(food_capacity - current_colony->stock[CARGO_HORSES]);
        if (horse_space < 0) {
            horse_space = 0;
        }
        if (horse_space > warehouse_adj) {
            horse_space = warehouse_adj;
        }
        adjusted_count = horse_space;
    }

    prod_delta_table[CARGO_HORSES] = (int16_t)(prod_delta_table[CARGO_HORSES] + warehouse_count);
    unit_prod_table[CARGO_HORSES] = (int16_t)(warehouse_count - adjusted_count);
    pop_x2 = (int16_t)(pop_x2 + adjusted_count);

    /* 7. Populate tracking tables for food, lumber, manufacturing chains, and tools. */
    update_cargo_tracking(CARGO_FOOD, pop_x2);
    update_cargo_tracking(CARGO_LUMBER, prod_delta_table[16]);
    adjust_cargo_for_building(CARGO_ORE, CARGO_TOOLS);
    adjust_cargo_for_building(CARGO_TOBACCO, CARGO_CIGARS);
    adjust_cargo_for_building(CARGO_COTTON, CARGO_CLOTH);
    adjust_cargo_for_building(CARGO_FURS, CARGO_COATS);
    adjust_cargo_for_building(CARGO_SUGAR, CARGO_RUM);
    update_cargo_tracking(CARGO_TOOLS, prod_delta_table[15]);
    return 0;
}

/* ============================================================================
 * 8. Tile Legality Cache, Ownership & AI Worker Optimizer (0x082A2..0x08DEB)
 * ============================================================================ */

/* [66] 0x082A2: Classify one 5x5 relative colony tile into an 8-bit status mask. */
int16_t analyze_tile_for_colony(int16_t rel_col, int16_t rel_row) {
    uint8_t flags = 0;
    int16_t world_col = (int16_t)current_colony->x + rel_col - 2;
    int16_t world_row = (int16_t)current_colony->y + rel_row - 2;
    int16_t dx_distance = (rel_col > 2) ? (int16_t)(rel_col - 2) : (int16_t)(2 - rel_col);
    int16_t dy_distance = (rel_row > 2) ? (int16_t)(rel_row - 2) : (int16_t)(2 - rel_row);
    int16_t tile_owner;
    int16_t scan_idx;

    if (check_bounds_2d((uint8_t)world_col, (uint8_t)world_row) == 0 ||
        check_tile_adjacency((uint8_t)dx_distance, (uint8_t)dy_distance, (uint8_t)get_max_production_tier()) == 0) {
        return 0x10;
    }

    if (current_colony->nation < 4) {
        uint8_t tile_vis = screen_read_d((uint8_t)world_col, (uint8_t)world_row);
        uint16_t nation_mask = (uint16_t)(0x10u << (current_colony->nation & 31u));
        if ((tile_vis & nation_mask) == 0) {
            return 0x10;
        }
    }

    tile_owner = get_colony_owner_at_tile((uint8_t)world_col, (uint8_t)world_row);
    if (tile_owner >= 0 &&
        tile_owner != (int16_t)current_colony->nation &&
        check_tile_is_ocean((uint8_t)world_col, (uint8_t)world_row) == 0 &&
        tile_owner < 4) {
        int16_t unit_idx = find_or_report_unit_at_tile((uint8_t)world_col, (uint8_t)world_row);
        while (unit_idx >= 0) {
            uint8_t utype = Unit[unit_idx].type;
            int16_t hostile_class = 0;

            if (UnitTypeProps[utype].combat_attack_base > 1) {
                hostile_class = 1;
            } else if (utype == 2) {
                uint8_t unit_nation = (uint8_t)(Unit[unit_idx].owner & 0x0Fu);
                if (unit_nation < 4 && Player[unit_nation].control == 0) {
                    hostile_class = 1;
                }
            }

            if (hostile_class != 0 &&
                (Unit[unit_idx].order == 5 || Unit[unit_idx].order == 6)) {
                flags |= 0x80u;
                set_unit_field1_hi(unit_idx, current_colony->nation);
            }
            unit_idx = get_unit_next_link(unit_idx);
        }
    }

    if (check_tile_has_rumor((uint8_t)world_col, (uint8_t)world_row) != 0) {
        flags |= 0x02u;
    }

    for (scan_idx = 0; scan_idx < (int16_t)tribe_count; ++scan_idx) {
        if (Tribe[scan_idx].x == (uint8_t)world_col && Tribe[scan_idx].y == (uint8_t)world_row) {
            flags |= 0x04u;
        }
    }

    for (scan_idx = 0; scan_idx < (int16_t)colony_count; ++scan_idx) {
        int16_t dist_x;
        int16_t dist_y;
        int16_t other_rel_x;
        int16_t other_rel_y;
        int16_t other_slot;

        if (scan_idx == (int16_t)current_colony_flag_id) {
            continue;
        }
        if (Colony[scan_idx].x == (uint8_t)world_col && Colony[scan_idx].y == (uint8_t)world_row) {
            flags |= 0x20u;
        }

        dist_x = (int16_t)Colony[scan_idx].x - world_col;
        if (dist_x < 0) {
            dist_x = (int16_t)(-dist_x);
        }
        if (dist_x > 2) {
            continue;
        }

        dist_y = (int16_t)Colony[scan_idx].y - world_row;
        if (dist_y < 0) {
            dist_y = (int16_t)(-dist_y);
        }
        if (dist_y > 2) {
            continue;
        }

        other_rel_x = (int16_t)current_colony->x - (int16_t)Colony[scan_idx].x + rel_col;
        other_rel_y = (int16_t)current_colony->y - (int16_t)Colony[scan_idx].y + rel_row;
        other_slot = find_colony_at_coords(other_rel_x, other_rel_y);
        if (other_slot >= 0 && Colony[scan_idx].tiles[other_slot] >= 0) {
            flags |= 0x40u;
        }
    }

    if (dx_distance == 0 && dy_distance == 0) {
        flags |= 0x08u;
    }

    return (int16_t)flags;
}

/* [67] 0x0853E: Build the 5x5 tile_bonus_cache if not already valid. */
int16_t build_tile_bonus_cache(void) {
    if (tile_bonus_cache_valid == 0) {
        int16_t row;
        int16_t col;
        for (row = 0; row < 5; ++row) {
            for (col = 0; col < 5; ++col) {
                tile_bonus_cache[col * 5 + row] = (uint8_t)analyze_tile_for_colony(col, row);
            }
        }
    }
    tile_bonus_cache_valid = 1;
    return 0;
}

/* [68] 0x08594: Populate tile_owner_grid_a/b for current_colony's 5x5 window and claim visitors. */
int16_t update_colony_tile_owners(void) {
    int16_t map_layer = find_colony_at_tile(current_colony->x, current_colony->y);
    int16_t row;
    int16_t col;

    build_tile_bonus_cache();

    for (row = 0; row < 5; ++row) {
        for (col = 0; col < 5; ++col) {
            int16_t owner = -1;
            int16_t abs_col = (int16_t)current_colony->x + col - 2;
            int16_t abs_row = (int16_t)current_colony->y + row - 2;
            int16_t grid_offset = (int16_t)(col * 5 + row);

            if (check_bounds_2d((uint8_t)abs_col, (uint8_t)abs_row) != 0 &&
                update_trade_tile_display((uint8_t)abs_col, (uint8_t)abs_row, (uint8_t)-1, (uint8_t)map_layer) >= 0) {
                int16_t reach = colony_ship_type_get((uint8_t)current_colony_id);
                if (nearest_colony_distance <= reach) {
                    owner = (int16_t)current_tribe->nation;
                }
            }

            if (get_colony_field_70((uint8_t)col, (uint8_t)row) >= 0) {
                owner = -1;
            }
            if (check_tile_is_ocean((uint8_t)abs_col, (uint8_t)abs_row) != 0) {
                owner = -1;
            }
            if (get_colony_tile_terrain_flag(col, row) != 0) {
                owner = -1;
            }
            if (owner >= 0 && (colony_flag_byte_get(current_colony->nation, (uint8_t)owner) & 0x20u) == 0) {
                owner = -1;
            }
            if (get_nation_bit_flag(current_colony->nation, 2) != 0) {
                owner = -1;
            }

            tile_owner_grid_a[grid_offset] = (int8_t)owner;
            tile_owner_grid_b[grid_offset] = (int8_t)owner;

            if (owner >= 0 &&
                tile_bonus_cache[grid_offset] == 0 &&
                get_colony_owner_at_tile((uint8_t)abs_col, (uint8_t)abs_row) < 0 &&
                get_tribe_at_tile((uint8_t)abs_col, (uint8_t)abs_row) < 0) {
                set_tile_visitor_nibble((uint8_t)abs_col, (uint8_t)abs_row, (uint8_t)owner);
            }
        }
    }
    return 0;
}

/* [69] 0x0872E: Clear tile assignments for all 5x5 cells flagged nonzero in tile_bonus_cache. */
void clear_colony_entity_grid(void) {
    int16_t col;
    int16_t row;

    for (col = 0; col < 5; ++col) {
        for (row = 0; row < 5; ++row) {
            if (tile_bonus_cache[row * 5 + col] != 0) {
                process_trade_at_colony(row, col, -1);
            }
        }
    }
}

/* [70] 0x08778: Evaluate available field tiles and occupations for colonist colony_index.
 * mode < 0 runs full AI scoring (-2 evaluates without committing); mode >= 0 restricts to one occupation.
 * Returns 0 if a valid assignment was found, 1 otherwise. */
int16_t reassign_colony_tiles(uint8_t colony_index, uint8_t mode_arg) {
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

/* [71] 0x08D50: Place field-role colonists lacking tile slots onto optimal tiles or carpentry. */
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

/* ============================================================================
 * 9. Stationed Cargo Units & Cargo Hold Management (0x08DEC..0x091A7)
 * ============================================================================ */

/* [72] 0x08DEC: Count cargo-capable units stationed at current_colony. */
int16_t count_scored_units_at_colony(void) {
    int16_t count = 0;
    int16_t unit_idx = init_colony_iteration(current_colony->x, current_colony->y);

    while (unit_idx >= 0) {
        if (UnitTypeProps[Unit[unit_idx].type].cargo_capacity != 0) {
            ++count;
        }
        unit_idx = get_next_colony_index(unit_idx);
    }
    return count;
}

/* [73] 0x08E3E: Return the Nth cargo-capable unit stationed at current_colony, or -1. */
int16_t find_nth_unit_at_colony(uint8_t rank) {
    int16_t requested = (int16_t)(int8_t)rank;
    int16_t matched_rank = -1;
    int16_t result = -1;
    int16_t unit_index = find_or_report_unit_at_tile(current_colony->x, current_colony->y);

    while (unit_index >= 0) {
        if (UnitTypeProps[Unit[unit_index].type].cargo_capacity != 0) {
            ++matched_rank;
            if (matched_rank == requested) {
                result = unit_index;
            }
        }
        unit_index = get_unit_next_link(unit_index);
    }
    return result;
}

/* Direct Unit[] cargo-hold byte accessors matching original DOS DS:0x3151..0x3159
 * so seg001/seg002/ovl_08/ovl_02 all share Unit[] as a single source of truth. */
static uint8_t *seg002_unit_cargo_nibble_byte(int16_t unit_idx, int16_t hold_idx) {
    switch (hold_idx >> 1) {
    case 0: return &Unit[unit_idx].cargo_01;
    case 1: return &Unit[unit_idx].cargo_23;
    default: return &Unit[unit_idx].cargo_45;
    }
}

/* [74] 0x08EA2: Read the 4-bit cargo type nibble for hold base_ptr of unit colony_index, or -1. */
int16_t get_sorted_pos(int16_t colony_index, uint8_t base_ptr) {
    int16_t hold_idx = (int16_t)(int8_t)base_ptr;
    uint8_t packed;

    if (hold_idx < 0 || (int16_t)Unit[colony_index].holds_occupied <= hold_idx) {
        return -1;
    }

    packed = *seg002_unit_cargo_nibble_byte(colony_index, hold_idx);
    if ((hold_idx & 1) != 0) {
        return (int16_t)(packed >> 4);
    }
    return (int16_t)(packed & 0x0Fu);
}

/* [75] 0x08EF0: Read cargo amount byte for hold base_ptr of unit colony_index. */
uint16_t get_nibble(int16_t colony_index, uint8_t base_ptr) {
    int16_t hold_idx = (int16_t)(int8_t)base_ptr;
    switch (hold_idx) {
    case 0: return (uint16_t)Unit[colony_index].cargo_hold_0;
    case 1: return (uint16_t)Unit[colony_index].cargo_hold_1;
    case 2: return (uint16_t)Unit[colony_index].cargo_hold_2;
    case 3: return (uint16_t)Unit[colony_index].cargo_hold_3;
    case 4: return (uint16_t)Unit[colony_index].cargo_hold_4;
    case 5: return (uint16_t)Unit[colony_index].cargo_hold_5;
    default: return 0u;
    }
}

/* [76] 0x08F04: Write cargo amount byte for hold base_ptr of unit colony_index. */
void set_nibble(int16_t colony_index, uint8_t base_ptr, uint8_t val) {
    int16_t hold_idx = (int16_t)(int8_t)base_ptr;
    switch (hold_idx) {
    case 0: Unit[colony_index].cargo_hold_0 = val; break;
    case 1: Unit[colony_index].cargo_hold_1 = val; break;
    case 2: Unit[colony_index].cargo_hold_2 = val; break;
    case 3: Unit[colony_index].cargo_hold_3 = val; break;
    case 4: Unit[colony_index].cargo_hold_4 = val; break;
    case 5: Unit[colony_index].cargo_hold_5 = val; break;
    default: break;
    }
}

/* [77] 0x08F1A: Write 4-bit cargo type nibble at hold idx of unit colony_index; return updated byte. */
int16_t set_nibble_pair(int16_t colony_index, uint8_t idx, uint8_t val) {
    int16_t hold_idx = (int16_t)(int8_t)idx;
    uint8_t *slot_ptr = seg002_unit_cargo_nibble_byte(colony_index, hold_idx);
    uint8_t cur_byte = *slot_ptr;
    uint8_t mask = 0xF0u;
    uint16_t shifted_val = (uint16_t)(val & 0x0Fu);

    if ((hold_idx & 1) != 0) {
        mask = 0x0Fu;
        shifted_val <<= 4;
    }

    cur_byte = (uint8_t)((cur_byte & mask) | (uint8_t)shifted_val);
    *slot_ptr = cur_byte;
    return (int16_t)cur_byte;
}

/* [78] 0x08F68: Load amount of cargo_type into unit_idx, topping off matching holds before adding a new one. */
int16_t distribute_cargo_to_unit(int16_t unit_idx, uint8_t cargo_type, uint8_t amount) {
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
        if (space == 0) {
            continue;
        }
        if (space > remaining) {
            space = remaining;
        }
        set_nibble(unit_idx, (uint8_t)slot_i, (uint8_t)(current_amt + space));
        remaining = (int16_t)(remaining - space);
    }

    if (remaining != 0) {
        last_slot = (int16_t)Unit[unit_idx].holds_occupied;
        if ((int16_t)UnitTypeProps[Unit[unit_idx].type].cargo_capacity > last_slot) {
            set_nibble_pair(unit_idx, (uint8_t)last_slot, cargo_type);
            set_nibble(unit_idx, (uint8_t)last_slot, (uint8_t)remaining);
            ++Unit[unit_idx].holds_occupied;
        }
    }

    return last_slot;
}

/* [79] 0x0902C: Remove hold base_ptr from unit colony_index, store its quantity in nibble_table_base,
 * compact remaining holds, and return the removed cargo type (or -1). */
int16_t sorted_list_reindex(int16_t colony_index, uint8_t base_ptr) {
    int16_t result = get_sorted_pos(colony_index, base_ptr);
    int16_t i;

    if (result < 0) {
        return result;
    }

    nibble_table_base = (int16_t)get_nibble(colony_index, base_ptr);
    for (i = (int16_t)(int8_t)base_ptr; i < (int16_t)Unit[colony_index].holds_occupied - 1; ++i) {
        int16_t next_cargo = get_sorted_pos(colony_index, (uint8_t)(i + 1));
        uint16_t next_amt = get_nibble(colony_index, (uint8_t)(i + 1));
        set_nibble_pair(colony_index, (uint8_t)i, (uint8_t)next_cargo);
        set_nibble(colony_index, (uint8_t)i, (uint8_t)next_amt);
    }

    --Unit[colony_index].holds_occupied;
    return result;
}

/* [80] 0x090B8: Compute available hold count and total remaining tons for cargo sorted_pos on unit colony_index. */
int16_t calc_colony_slot_score(int16_t colony_index, uint8_t sorted_pos, int16_t *out_score_ptr) {
    int16_t capacity = (int16_t)UnitTypeProps[Unit[colony_index].type].cargo_capacity;
    int16_t occupied = (int16_t)Unit[colony_index].holds_occupied;
    int16_t free_holds = (int16_t)(capacity - occupied);

    *out_score_ptr = (int16_t)(free_holds * 100);
    if (free_holds == 0) {
        int16_t slot;
        for (slot = 0; slot < (int16_t)Unit[colony_index].holds_occupied; ++slot) {
            if (get_sorted_pos(colony_index, (uint8_t)slot) == (int16_t)sorted_pos) {
                int16_t current_amt = (int16_t)get_nibble(colony_index, (uint8_t)slot);
                if (current_amt < 100) {
                    ++free_holds;
                    *out_score_ptr = (int16_t)(*out_score_ptr + (100 - current_amt));
                }
            }
        }
    }
    return free_holds;
}

/* [81] 0x09150: Find first hold on unit_idx carrying target_id; store its amount in nibble_table_base. */
int16_t find_scored_unit_by_id(int16_t unit_idx, uint8_t target_id) {
    int16_t result_rank = -1;
    int16_t rank;

    for (rank = 0; rank < (int16_t)Unit[unit_idx].holds_occupied && result_rank < 0; ++rank) {
        if (get_sorted_pos(unit_idx, (uint8_t)rank) == (int16_t)target_id) {
            result_rank = rank;
        }
    }

    if (result_rank >= 0) {
        nibble_table_base = (int16_t)get_nibble(unit_idx, (uint8_t)result_rank);
    }
    return result_rank;
}

/* ============================================================================
 * 10. Construction Classification, Costs, Transfers & Buildability (0x091A8..0x09797)
 * ============================================================================ */

/* [82] 0x091A8: Classify construction_id into building (0..41), buildable unit (42..48), or invalid. */
int16_t classify_unit_type(uint8_t construction_id, int16_t *out_index_ptr) {
    int16_t id = (int16_t)(int8_t)construction_id;
    enum ConstructionCategory category = CONSTRUCTION_INVALID;
    int16_t lookup_index = 0;

    if (id < 0) {
        category = CONSTRUCTION_INVALID;
        lookup_index = 0;
    } else if (id < 42) {
        category = CONSTRUCTION_BUILDING;
        lookup_index = id;
    } else {
        lookup_index = (int16_t)(id - 42);
        if (lookup_index < 7) {
            category = CONSTRUCTION_UNIT;
            lookup_index = (int16_t)(lookup_index + 11);
        }
    }

    if (out_index_ptr != NULL) {
        *out_index_ptr = lookup_index;
    }
    return (int16_t)category;
}

/* Full string-returning implementation of get_unit_name_ptr. */
static uint8_t *seg002_get_unit_name_str(int16_t construction_id) {
    int16_t lookup_index = 0;
    int16_t category = classify_unit_type((uint8_t)construction_id, &lookup_index);
    uint16_t resource_id;

    switch (category) {
    case CONSTRUCTION_BUILDING:
        resource_id = BuildingRecord[lookup_index].name_resource_index;
        break;
    case CONSTRUCTION_UNIT:
        resource_id = seg002_unit_type_records[lookup_index].name_resource_index;
        break;
    default:
        resource_id = seg002_default_construction_name_id;
        break;
    }
    return find_nth_string_in_buf(resource_id);
}

/* [83] 0x091FA: Look up construction name resource string for a building or buildable unit. */
int16_t get_unit_name_ptr(uint8_t construction_id) {
    uint8_t *name = seg002_get_unit_name_str((int16_t)(int8_t)construction_id);
    seg002_last_unit_name_ptr = name;
    return (name != NULL) ? 1 : 0;
}

/* [84] 0x0925A: Return construction hammer cost and optionally write scaled tool cost. */
int16_t get_unit_cost_and_moves(uint8_t construction_id, int16_t *out_tools) {
    int16_t lookup_index = 0;
    enum ConstructionCategory category;
    int16_t cost = 0;
    int16_t tool_cost = 0;

    category = (enum ConstructionCategory)classify_unit_type(construction_id, &lookup_index);
    if (category == CONSTRUCTION_BUILDING) {
        cost = (int16_t)BuildingRecord[lookup_index].hammer_cost;
        tool_cost = (int16_t)((int16_t)BuildingRecord[lookup_index].tool_cost_base * 10);
    } else if (category == CONSTRUCTION_UNIT) {
        cost = (int16_t)((int16_t)UnitTypeProps[lookup_index].construction_hammer_base * 32);
        if (cost < 40) {
            cost = 40;
        } else if (cost < 52) {
            cost = 52;
        }
        tool_cost = (int16_t)((int16_t)UnitTypeProps[lookup_index].construction_tool_base * 10);
    }

    if (out_tools != NULL) {
        *out_tools = tool_cost;
    }
    return cost;
}

/* [85] 0x09304: Check worker assignment eligibility (-2 available, -1 insufficient stock, 0 unavailable). */
int16_t check_can_produce(enum WorkerAssignment assignment_slot) {
    enum ProductionEligibility result = PRODUCTION_AVAILABLE;

    if ((int16_t)assignment_slot < 19) {
        int16_t required_building = get_building_type((uint8_t)assignment_slot);
        if (required_building >= 0 && get_colony_flag_bit_cur((uint8_t)required_building) == 0) {
            result = PRODUCTION_UNAVAILABLE;
        }

        if (assignment_slot == ASSIGN_STUDYING) {
            int16_t profession = get_player_field_40((uint8_t)production_query_colonist_slot);
            int16_t teaching_category;

            if (profession == PROF_FREE_COLONIST_ALT) {
                profession = PROF_INDENTURED_SERVANT;
            }
            teaching_category = UnitTypeTable[profession].teaching_category;
            if (teaching_category == 4) {
                result = PRODUCTION_UNAVAILABLE;
            }
            if (teaching_category == 3 && get_colony_flag_bit_cur(BUILDING_UNIVERSITY) == 0) {
                result = PRODUCTION_UNAVAILABLE;
            }
            if (teaching_category == 2 && get_colony_flag_bit_cur(BUILDING_COLLEGE) == 0) {
                result = PRODUCTION_UNAVAILABLE;
            }
        }
        return (int16_t)result;
    }

    {
        int16_t cargo_slots[2];
        int16_t cargo_count = fill_production_slots(cargo_slots, assignment_slot);
        int16_t profession = get_player_field_40((uint8_t)production_query_colonist_slot);
        int16_t slot_index;

        if ((int16_t)assignment_slot > 19 && profession == PROF_INDIAN_CONVERT) {
            return (int16_t)PRODUCTION_UNAVAILABLE;
        }

        if (assignment_slot == ASSIGN_FREE_COLONIST) {
            if (profession == PROF_JESUIT_MISSIONARY &&
                (int16_t)current_colony_flag_id < 4 &&
                Player[current_colony_flag_id].control == 0) {
                return (int16_t)PRODUCTION_UNAVAILABLE;
            }
        } else if (assignment_slot == ASSIGN_MISSIONARY) {
            if (get_colony_flag_bit_cur(BUILDING_CHURCH) == 0 &&
                profession != PROF_JESUIT_MISSIONARY) {
                return (int16_t)PRODUCTION_UNAVAILABLE;
            }
        }

        for (slot_index = 0; slot_index < cargo_count; ++slot_index) {
            int16_t cargo_code = cargo_slots[slot_index];
            int16_t minimum_stock;

            if (cargo_code == CARGO_TOOLS) {
                minimum_stock = 20;
            } else if (cargo_code == CARGO_FOOD) {
                minimum_stock = 0;
            } else {
                minimum_stock = 50;
            }

            if (current_colony->stock[cargo_code] < minimum_stock) {
                result = PRODUCTION_INSUFFICIENT_STOCK;
            }
        }
    }

    return (int16_t)result;
}

/* [86] 0x09480: Transfer up to min(colony stock, 100, max_amount) of cargo_type to unit_idx. */
int16_t transfer_cargo_to_unit(int16_t unit_idx, uint8_t cargo_type, uint8_t max_amount) {
    int16_t transferred = current_colony->stock[cargo_type];

    if (transferred > 100) {
        transferred = 100;
    }
    if (transferred > (int16_t)max_amount) {
        transferred = (int16_t)max_amount;
    }

    nibble_table_base = transferred;
    current_colony->stock[cargo_type] = (int16_t)(current_colony->stock[cargo_type] - transferred);

    distribute_cargo_to_unit(unit_idx, cargo_type, (uint8_t)nibble_table_base);
    if (Unit[unit_idx].order != 2) {
        Unit[unit_idx].order = 0;
    }
    return transferred;
}

/* [87] 0x094D0: Unload hold cargo_type from unit_idx into current_colony stock. */
int16_t receive_cargo_from_unit(int16_t unit_idx, int16_t cargo_type) {
    int16_t cargo_slot = sorted_list_reindex(unit_idx, (uint8_t)cargo_type);

    if (cargo_slot >= 0) {
        current_colony->stock[cargo_slot] = (int16_t)(
            current_colony->stock[cargo_slot] + nibble_table_base
        );
    }
    return cargo_slot;
}

/* [88] 0x09500: Check whether building (0..41), unit (42..48), or invalid construction_id is buildable. */
int16_t check_unit_buildable(uint8_t construction_id) {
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
                    buildable_tile_is_ocean((uint8_t)world_col, (uint8_t)world_row) != 0) {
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
            get_difficulty_multiplier() >= 300) {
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

/* [89] 0x0976A: Count buildable construction options across IDs -1..48. */
int16_t count_available_unit_types(void) {
    int16_t available_count = 0;
    int16_t construction_id;

    for (construction_id = -1; construction_id < 49; ++construction_id) {
        if (check_unit_buildable((uint8_t)construction_id) != 0) {
            ++available_count;
        }
    }
    return available_count;
}
