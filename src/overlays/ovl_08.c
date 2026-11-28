/* VROOMM module 08 — unit orders, pioneering, colony founding, trade routes, ocean travel, and nation census (9,248 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_08.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Overlay-local data structures. */
struct OrderPlayer {
    uint8_t reserved_00[49];
    uint8_t control;
    uint16_t name_cursor;
};

/* Shared selected colony pointer (DS:0x8542, unified with seg001 current_colony). */
#define pioneer_colony current_colony

struct Ovl08TradeRouteStop {
    int16_t destination;
    uint8_t reserved[8];
};

struct Ovl08TradeRoute {
    uint8_t name[33];
    uint8_t stop_count;
    struct Ovl08TradeRouteStop stops[4];
};

struct Ovl08NationFinance {
    uint8_t reserved_00[0x13C];
};

/* DS-resident tables and globals (original DS offsets noted in comments). */
extern int8_t ovl08_dx_table[];                        /* DS:0x00B4 */
extern int8_t ovl08_dy_table[];                        /* DS:0x00BE */
extern uint16_t travel_focus_pending;                  /* DS:0x014C */
extern int16_t travel_focus_unit;                      /* DS:0x014E */
extern uint8_t order_dialog_byte;                      /* DS:0x0337 */
extern uint16_t order_dialog_word;                     /* DS:0x034E */
extern uint8_t founding_game_section[];                /* DS:0x087C */
extern uint8_t colony_name_initial;                    /* DS:0x1434 */
extern uint8_t english_section_name[];                 /* DS:0x1436 */
extern uint8_t french_section_name[];                  /* DS:0x143E */
extern uint8_t spanish_section_name[];                 /* DS:0x1445 */
extern uint8_t dutch_section_name[];                   /* DS:0x144D */
extern uint8_t ovl08_data_1453[];                      /* DS:0x1453 */
extern uint8_t clearcut_status_key;                    /* DS:0x1466 */
extern uint8_t founding_colony_key[];                  /* DS:0x146F */
extern uint8_t route_loop_status_key;                  /* DS:0x1476 */
extern uint8_t warehouse_full_key[];                   /* DS:0x1480 */
extern uint8_t cash_loot_status_key;                   /* DS:0x148E */
extern int16_t order_context_owner;                    /* DS:0x1DD6 */
extern int16_t colony_dialog_mode;                     /* DS:0x1F5E */
extern uint8_t pioneer_work_table[];                   /* DS:0x2F78 */
extern uint8_t pioneer_yield_table[];                  /* DS:0x2F80 */
extern uint8_t route_ship_names[];                     /* DS:0x5230 */
extern uint8_t ovl08_unit_defense_table[];             /* DS:0x5235 */
extern uint8_t ovl08_unit_attack_table[];              /* DS:0x5236 */
extern uint8_t route_hold_capacity[];                  /* DS:0x5237 */
extern uint16_t pioneer_options;                       /* DS:0x5382 */
extern uint8_t game_options_low;                       /* DS:0x5382 */
extern int16_t order_active_nation;                    /* DS:0x5394 */
extern int16_t order_view_nation;                      /* DS:0x5396 */
extern int16_t order_count_colonies;                   /* DS:0x539E */
extern uint16_t order_debug_reveal;                    /* DS:0x53A2 */
extern uint8_t order_difficulty;                       /* DS:0x53A6 */
extern int16_t order_special_nation;                   /* DS:0x53D2 */
extern struct OrderPlayer OrderPlayer[];               /* DS:0x540E */
extern int16_t order_word_83a6;                        /* DS:0x83A6 */
extern uint16_t ovl08_nation_name_ids[];               /* DS:0x838C */
extern uint8_t route_cargo_weights[];                  /* DS:0x84BC */
extern int16_t order_map_width;                        /* DS:0x853A */
extern int16_t order_map_height;                       /* DS:0x853C */
/* pioneer_colony aliases current_colony (DS:0x8542) */
extern uint8_t ovl08_nation_tax_rate[];                /* DS:0x8809 (stride 0x13C) */
extern int32_t ovl08_nation_tax_total[];               /* DS:0x882A (stride 0x13C) */
extern int32_t ovl08_nation_revenue_total[];           /* DS:0x882E (stride 0x13C) */
extern int32_t ovl08_nation_treasury_total[];          /* DS:0x8832 (stride 0x13C) */
extern uint8_t ovl08_departure_x_by_offset[];          /* DS:0x883A (stride 0x13C) */
extern uint8_t ovl08_departure_y_by_offset[];          /* DS:0x883B (stride 0x13C) */
extern int16_t founding_turn_by_offset[];              /* DS:0x884E (stride 0x13C) */
extern uint8_t census_owned_units[];                   /* DS:0x8CFC */
extern uint8_t *ovl08_current_tribe_bytes;             /* DS:0x8D4A */
extern uint8_t *ovl08_current_colony_row;              /* DS:0x8D4E */
extern int16_t order_current_native;                   /* DS:0x8D52 */
/* DS:0x8DC4: unified with seg002 nibble_table_base (last hold quantity). */
#define order_cargo_quantity nibble_table_base
extern uint8_t census_land_defense[];                  /* DS:0x9180 */
extern uint8_t ovl08_native_defense[];                 /* DS:0x9184 */
extern uint8_t census_region_land_defense[];           /* DS:0x918C */
extern uint8_t ovl08_native_region_defense[];          /* DS:0x91CC */
extern uint8_t census_unit_type_counts[];              /* DS:0x924C */
extern uint8_t census_owned_colonies[];                /* DS:0x9298 */
extern uint8_t census_unarmed_units[];                 /* DS:0x9408 */
extern uint8_t census_colony_population_clamped[];     /* DS:0x940C */
extern uint8_t census_colonist_count[];                /* DS:0x9410 */
extern uint8_t census_ship_capacity[];                 /* DS:0x9414 */
extern uint8_t census_ship_count[];                    /* DS:0x9418 */
extern int16_t census_total_attack_words[];            /* DS:0x941C */
extern uint8_t census_armed_ship_count[];              /* DS:0x9424 */
extern uint8_t census_active_attack_strength[];        /* DS:0x942C */
extern uint8_t ovl08_profession_counts[];              /* DS:0x9430 */
extern int16_t census_avg_colony_population[];         /* DS:0x944E */
extern uint8_t census_transit_ship_count[];            /* DS:0x9456 */
extern uint8_t census_europe_land_count[];             /* DS:0x945A */
extern int16_t census_region_tile_counts[];            /* DS:0x945E */
extern uint8_t ovl08_native_region_villages[];         /* DS:0x947E */
extern uint8_t census_region_owned_units[];            /* DS:0x94A6 */
extern uint8_t census_region_owned_colonies[];         /* DS:0x94E6 */
extern uint8_t census_region_colonists[];              /* DS:0x9526 */
extern uint8_t census_region_land_attack[];            /* DS:0x9572 */
extern uint8_t census_region_active_attack[];          /* DS:0x95B2 */
extern uint8_t census_region_flags[];                  /* DS:0x95F2 */
extern uint8_t ovl08_native_population[];              /* DS:0x9622 */
extern uint8_t ovl08_native_village_count[];           /* DS:0x962A */
extern uint16_t census_no_colony_regions;              /* DS:0x9650 */
extern uint8_t route_cargo_names[];                    /* DS:0x97C0 */
extern uint8_t founding_dialog_name[];                 /* DS:0x9820 */
extern struct Ovl08TradeRoute *ovl08_active_route;     /* DS:0x9E14 */
extern int16_t *ovl08_active_route_stop_dest;          /* DS:0x9E18 */
extern int16_t census_threat2_population;              /* DS:0x9E52 */
extern int16_t census_threat1_population;              /* DS:0x9E54 */
extern uint8_t census_threat1_colonies;                /* DS:0xA89A */
extern uint8_t census_threat2_colonies;                /* DS:0xA89B */
extern uint8_t ovl08_unit_home_colony_by_offset[];     /* DS:0x314A */
extern uint8_t ovl08_unit_aux14_by_offset[];           /* DS:0x3154 */
extern uint8_t ovl08_goto_field15_by_offset[];         /* DS:0x3155 */
extern uint8_t ovl08_goto_field16_by_offset[];         /* DS:0x3156 */
extern uint8_t ovl08_unit_ai_role_by_offset[];         /* DS:0x314B */

/* External resident / cross-overlay helpers with typed signatures. */
extern int16_t unit_order_status_message(uint8_t *key, int16_t mode);
extern int16_t order_create_colony(int16_t nation, int16_t x, int16_t y, int16_t unit_index);
extern int16_t order_route_cargo_count(int16_t load_mode);
extern int16_t order_route_cargo_at(int16_t cargo_index);
extern int16_t order_cargo_trade_restricted(int16_t cargo);
extern int16_t order_cargo_trade_override(int16_t cargo);
extern int16_t order_report_number_words(int16_t slot, int16_t low_word, int16_t high_word);
extern int16_t order_choose_goto_direction(int16_t unit_index);
extern uint8_t *pioneer_terrain_at(int16_t x, int16_t y);
extern uint8_t *pioneer_flags_at(int16_t x, int16_t y);
extern int16_t founding_name_dialog(uint8_t *section, uint8_t *key, uint8_t *name, int16_t limit);
extern void sort_route_cargo(int16_t count, int16_t *scores, uint8_t *slots);
extern void append_route_colony_name(uint8_t *name);
extern int32_t ovl08_get_colony_treasury(int16_t nation);
extern void ovl08_report_number_i32(int16_t slot, int32_t value);
extern void ovl08_show_unit_info_b(int16_t unit_index);
extern int16_t ovl08_measure_sea_distance(int16_t tile_x, int16_t tile_y, int16_t col_x, int16_t col_y, int16_t a, int16_t b);
extern void ovl08_set_route_text_slot(int16_t slot, uint8_t *text);
extern void ovl08_set_route_word_slot(int16_t slot, uint16_t value);

/* Forward declarations for intra-overlay calls. */
void choose_next_colony_name(int16_t nation, uint8_t *name);
int16_t buy_tile_rights(int16_t seller, int16_t nation, int16_t x, int16_t y);
void consume_pioneer_tools(int16_t unit_index);
void advance_goto_order(int16_t unit_index);
int16_t unit_at_route_destination(int16_t unit_index, int16_t colony_index);
int16_t choose_ocean_travel_duration(int16_t unit_index, int16_t destination_x, int16_t destination_y);
void depart_for_europe(void);
void find_ocean_exit(int16_t unit_index);
void depart_from_europe(int16_t unit_index);
void tick_ocean_transit(int16_t source_offset, int16_t target_offset);
int16_t ship_can_enter_ocean_tile(int16_t unit_index, int16_t x, int16_t y);
void land_returning_ship(int16_t unit_index);
void land_arrived_ships(void);
void census_saturating_add(int16_t amount, uint8_t *counter);

static int16_t ovl08_should_show_tile(void) {
    if (order_active_nation == order_view_nation) {
        return 1;
    }
    if (order_debug_reveal == 0) {
        return 0;
    }
    if (order_active_nation < 4) {
        return (pioneer_options & 0x4000u) != 0;
    }
    return (pioneer_options & 0x8000u) != 0;
}

void choose_next_colony_name(int16_t nation, uint8_t *name) {
    uint8_t candidate[80];
    uint8_t section[20];
    int16_t name_index;

    section[0] = 0;
    crt_strcpy(name, &colony_name_initial);
    if (nation == 0) {
        crt_strcpy(section, english_section_name);
    } else if (nation == 1) {
        crt_strcpy(section, french_section_name);
    } else if (nation == 2) {
        crt_strcpy(section, spanish_section_name);
    } else if (nation == 3) {
        crt_strcpy(section, dutch_section_name);
    }

    if (ovl_24_thunk_1928__far_191F_0928(ovl08_data_1453, section) == 0) {
        name_index = 0;
        while ((int16_t)OrderPlayer[nation].name_cursor >= name_index) {
            ovl_24_thunk_191C__far_191F_091C();
            crt_strcpy(candidate, ovl_24_thunk_1FC4__far_191F_0FC4());
            if (candidate[0] == '@') {
                goto close_name_resource;
            }
            if (name_index == 0 || (int16_t)OrderPlayer[nation].name_cursor == name_index) {
                crt_strcpy(name, candidate);
            }
            ++name_index;
        }
        name[23] = 0;
        ++OrderPlayer[nation].name_cursor;
    }

close_name_resource:
    ovl_24_thunk_1FB8__far_191F_0FB8();
}

int16_t buy_tile_rights(int16_t seller, int16_t nation, int16_t x, int16_t y) {
    int16_t price;
    int32_t treasury;
    int32_t remaining;

    if (nation < 4 && OrderPlayer[nation].control == 0) {
        return 0;
    }
    price = trade_overlay_compute_amount(seller, nation, x, y);
    treasury = ovl08_get_colony_treasury(nation);
    remaining = treasury - (int32_t)price;
    if (remaining < (int32_t)(price >> 1)) {
        return 0;
    }
    colony_field_set_negated(nation, price, (int16_t)((int32_t)price >> 16));
    ++ovl08_current_colony_row[5];
    set_map_layer_bit(x, y, 16, 1);
    return 1;
}

void consume_pioneer_tools(int16_t unit_index) {
    uint8_t owner_flags;
    uint16_t nation;

    Unit[unit_index].cargo_hold_5 = (uint8_t)(Unit[unit_index].cargo_hold_5 - 20);
    if (Unit[unit_index].cargo_hold_5 >= 20) {
        return;
    }
    Unit[unit_index].cargo_hold_5 = 0;
    Unit[unit_index].type = 0;
    if (Unit[unit_index].profession == 24) {
        Unit[unit_index].type = 3;
    }
    owner_flags = (uint8_t)(Unit[unit_index].owner & 15);
    if (owner_flags >= 4) {
        return;
    }
    nation = owner_flags;
    if (OrderPlayer[nation].control != 0) {
        return;
    }
    turn_overlay_status_text(0x145a, 3);
}

void finish_clearcut_or_plow(int16_t unit_index) {
    int16_t tile_owner;
    int16_t region;
    int16_t plow;
    int16_t terrain;
    int16_t lumber;
    int16_t yield;
    int16_t expert;
    int16_t tile_x;
    int16_t tile_y;
    int16_t credit;
    int16_t credit_base;
    int16_t nation;
    int16_t work_turns;
    uint8_t *flags_ptr;
    uint8_t *terrain_ptr;
    int16_t value;

    tile_x = (int16_t)Unit[unit_index].x;
    tile_y = (int16_t)Unit[unit_index].y;
    region = find_colony_at_tile(tile_x, tile_y);
    terrain_ptr = pioneer_terrain_at(tile_x, tile_y);
    flags_ptr = pioneer_flags_at(tile_x, tile_y);
    terrain = get_terrain_type_ex(tile_x, tile_y);
    nation = (int16_t)(Unit[unit_index].owner & 15);

    if ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24)) {
        plow = 0;
    } else {
        if ((screen_read_b(tile_x, tile_y) & 64) != 0 || terrain == 25 || terrain == 26) {
            Unit[unit_index].order = 0;
            return;
        }
        plow = 1;
    }

    update_unit_field_02(unit_index);
    ++Unit[unit_index].aux_16;
    work_turns = (int16_t)pioneer_work_table[terrain << 4] + 2;
    expert = (Unit[unit_index].profession == 20) ? 1 : 0;
    if (expert != 0) {
        work_turns >>= 1;
    }
    if (Unit[unit_index].aux_16 < (uint8_t)work_turns) {
        return;
    }

    Unit[unit_index].aux_16 = 0;
    Unit[unit_index].order = 0;

    if (order_count_colonies != 0 && plow == 0) {
        value = find_nearest_colony(tile_x, tile_y, (int16_t)(Unit[unit_index].owner & 15), -1);
        if (value >= 0 && nearest_colony_distance <= 3) {
            int16_t max_lumber;
            yield = (int16_t)pioneer_yield_table[terrain << 4];
            if ((screen_read_b((int16_t)pioneer_colony->x, (int16_t)pioneer_colony->y) & 10) != 0) {
                ++yield;
            }
            if (get_colony_flag_bit_cur(36) == 0) {
                yield = 1;
            }
            value = get_difficulty_multiplier() - pioneer_colony->stock[5];
            max_lumber = (int16_t)((yield * 20) << expert);
            if (value > max_lumber) {
                value = max_lumber;
            }
            if (value < 0) {
                value = 0;
            }
            lumber = value;
            if (lumber != 0 && nation < 4 && OrderPlayer[nation].control == 0) {
                report_tile_coordinate(0, (int32_t)lumber);
                ovl_23_thunk_0416(0, pioneer_colony->name);
                unit_order_status_message(&clearcut_status_key, 5);
            }
            pioneer_colony->stock[5] = (int16_t)(pioneer_colony->stock[5] + lumber);
        }
    }

    if (ovl08_should_show_tile()) {
        check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
    }
    if (plow != 0) {
        *flags_ptr |= 64;
    } else {
        *terrain_ptr = (uint8_t)(*terrain_ptr - 8);
    }
    consume_pioneer_tools(unit_index);
    if (ovl08_should_show_tile()) {
        ovl_21_thunk_09BA((int16_t)(tile_x - 1), (int16_t)(tile_y - 1), 3, 3, 1);
    }

    if (plow != 0) {
        return;
    }
    tile_owner = update_trade_tile_display(tile_x, tile_y, -1, region);
    if (tile_owner < 0 || (screen_read_b(tile_x, tile_y) & 16) != 0) {
        return;
    }
    if (get_indian_nation_at_tile(tile_x, tile_y) >= 0) {
        return;
    }
    if (nearest_colony_distance > colony_ship_type_get(order_current_native)) {
        return;
    }
    if (get_nation_bit_flag(nation, 2) != 0) {
        return;
    }
    if (buy_tile_rights(tile_owner, nation, tile_x, tile_y) != 0) {
        return;
    }

    value = 0;
    if (order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        value = (int16_t)order_difficulty;
    }
    credit_base = (int16_t)(value + 5);
    credit = credit_base;
    if (nearest_colony_distance <= 2) {
        credit = (int16_t)(credit_base << 1);
    }
    if (nearest_colony_distance <= 1) {
        credit = (int16_t)(credit + credit_base);
    }
    assign_colonist_inner_18F5C(order_current_native, nation, credit, 2);
}

void finish_road_construction(int16_t unit_index) {
    int16_t tile_owner;
    int16_t region;
    int16_t terrain;
    int16_t native_reach;
    int16_t tile_x;
    int16_t tile_y;
    int16_t credit;
    int16_t credit_base;
    int16_t nation;
    int16_t work_turns;
    uint8_t *flags_ptr;
    int16_t value;

    tile_x = (int16_t)Unit[unit_index].x;
    tile_y = (int16_t)Unit[unit_index].y;
    region = find_colony_at_tile(tile_x, tile_y);
    flags_ptr = pioneer_flags_at(tile_x, tile_y);
    terrain = get_terrain_type_ex(tile_x, tile_y);
    nation = (int16_t)(Unit[unit_index].owner & 15);

    if ((*flags_ptr & 10) != 0) {
        Unit[unit_index].order = 0;
        return;
    }

    update_unit_field_02(unit_index);
    ++Unit[unit_index].aux_16;
    work_turns = (int16_t)pioneer_work_table[terrain << 4];
    if (Unit[unit_index].profession == 20) {
        work_turns >>= 1;
    }
    if (Unit[unit_index].aux_16 < (uint8_t)work_turns) {
        return;
    }

    Unit[unit_index].aux_16 = 0;
    Unit[unit_index].order = 0;

    if (order_count_colonies != 0) {
        find_nearest_colony(tile_x, tile_y, -1, -1);
        if ((Unit[unit_index].owner & 15) == pioneer_colony->nation) {
            pioneer_colony->road_bonus_word = (uint16_t)(pioneer_colony->road_bonus_word + 10);
        }
    }

    if (ovl08_should_show_tile()) {
        check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
    }
    *flags_ptr |= 8;
    consume_pioneer_tools(unit_index);
    if (ovl08_should_show_tile()) {
        ovl_21_thunk_09BA((int16_t)(tile_x - 1), (int16_t)(tile_y - 1), 3, 3, 1);
    }

    tile_owner = update_trade_tile_display(tile_x, tile_y, -1, region);
    if (tile_owner < 0 || (screen_read_b(tile_x, tile_y) & 16) != 0) {
        return;
    }
    if (get_indian_nation_at_tile(tile_x, tile_y) >= 0) {
        return;
    }
    native_reach = colony_ship_type_get(order_current_native);
    if (native_reach < nearest_colony_distance) {
        return;
    }
    if (buy_tile_rights(tile_owner, nation, tile_x, tile_y) != 0) {
        return;
    }
    if (get_nation_bit_flag(nation, 2) != 0) {
        return;
    }

    value = 0;
    if (order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        value = (int16_t)order_difficulty;
    }
    credit_base = (int16_t)(value + 3);
    credit = credit_base;
    if (nearest_colony_distance <= 2) {
        credit = (int16_t)(credit_base << 1);
    }
    if (nearest_colony_distance <= 1) {
        credit = (int16_t)(credit + credit_base);
    }
    assign_colonist_inner_18F5C(order_current_native, nation, credit, 1);
}

void found_colony(int16_t unit_index) {
    int16_t colony;
    uint8_t name[80];
    int16_t tile_x;
    int16_t tile_y;

    tile_x = (int16_t)Unit[unit_index].x;
    tile_y = (int16_t)Unit[unit_index].y;
    (void)pioneer_terrain_at(tile_x, tile_y);
    (void)get_terrain_type_ex(tile_x, tile_y);
    Unit[unit_index].aux_16 = 0;
    Unit[unit_index].order = 0;

    if (ovl08_should_show_tile()) {
        check_viewport_scroll(tile_x, tile_y, tile_x, tile_y, 1);
    }
    choose_next_colony_name(order_active_nation, name);
    if (order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        colony_dialog_mode = 5;
        if (founding_name_dialog(founding_game_section, founding_colony_key, name, 23) != 0) {
            return;
        }
        colony_dialog_mode = -1;
    }

    update_unit_field_02(unit_index);
    founding_turn_by_offset[(order_active_nation * 0x13C) / 2] = turn;
    colony = order_create_colony(order_active_nation, tile_x, tile_y, unit_index);
    if (colony < 0) {
        return;
    }
    if (order_active_nation >= 4 || OrderPlayer[order_active_nation].control != 0) {
        crt_strcpy(pioneer_colony->name, name);
    }

    set_game_flag_bit(32, 1);
    set_game_flag_bit(24, 1);
    set_game_flag_bit(21, 1);
    set_game_flag_bit(27, 1);
    set_game_flag_bit(39, 1);

    if (order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        crt_strcpy(pioneer_colony->name, founding_dialog_name);
    }
    if (ovl08_should_show_tile()) {
        set_related_1900C(1);
    }
    if (order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        decode_sound_flags(84);
        dispatch_flag_action(2);
        order_dialog_byte = 0;
        order_dialog_word = 0;
        advance_turn_inner_187F8(colony);
    }
}

void advance_goto_order(int16_t unit_index) {
    int16_t old_count;
    int16_t dir;
    uint8_t owner;

    if (Unit[unit_index].order == 12) {
        order_context_owner = -1;
    } else {
        order_context_owner = (int16_t)(Unit[unit_index].owner & 15);
    }

    dir = order_choose_goto_direction(unit_index);
    if (dir < 0 || dir >= 8) {
        if (!(dir == 8 && Unit[unit_index].order == 2)) {
            Unit[unit_index].order = 0;
        }
        order_context_owner = -1;
        return;
    }

    old_count = (int16_t)unit_count;
    owner = (uint8_t)(Unit[unit_index].owner & 15);
    if (owner < 4 && OrderPlayer[owner].control == 0) {
        if (ovl_07_thunk_144E__far_191F_044E((int16_t)ovl08_dx_table[dir], (int16_t)ovl08_dy_table[dir]) != 0) {
            Unit[unit_index].order = 0;
        }
    } else {
        ovl_07_thunk_2142__far_1A1F_0142(
            unit_index,
            (int16_t)Unit[unit_index].x + (int16_t)ovl08_dx_table[dir],
            (int16_t)Unit[unit_index].y + (int16_t)ovl08_dy_table[dir]
        );
    }

    if (old_count != (int16_t)unit_count) {
        order_context_owner = -1;
        return;
    }

    if (Unit[unit_index].goto_x != Unit[unit_index].x || Unit[unit_index].goto_y != Unit[unit_index].y) {
        order_context_owner = -1;
        return;
    }

    if (get_terrain_type_ex((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y) == 26 &&
        Unit[unit_index].order != 12) {
        int16_t can_depart = 1;
        if (order_active_nation >= 4 || OrderPlayer[order_active_nation].control != 0) {
            if (Unit[unit_index].sprite != 69) {
                can_depart = 0;
            }
        }
        if (can_depart != 0 && (game_options_low & 1) != 0) {
            if (order_active_nation != order_special_nation || Unit[unit_index].type != 18) {
                can_depart = 0;
            }
        }
        if (can_depart != 0) {
            active_unit = unit_index;
            depart_for_europe();
            if ((uint8_t)(Unit[unit_index].owner & 15) == (uint8_t)view_nation) {
                show_unit_info_a(active_unit);
            }
        }
    }

    if (Unit[unit_index].type == 2) {
        int16_t unit_off = (int16_t)(unit_index * 28);
        ovl08_goto_field15_by_offset[unit_off] = 0;
        ovl08_goto_field16_by_offset[unit_off] = 0xFF;
    }
    if (Unit[unit_index].order == 11) {
        update_unit_field_02(unit_index);
    }
    if (Unit[unit_index].order != 2 && Unit[unit_index].order != 12) {
        Unit[unit_index].order = 0;
    }
    order_context_owner = -1;
}

int16_t classify_special_terrain(int16_t x, int16_t y) {
    int16_t classification = 0;
    int16_t terrain = get_terrain_type_ex(x, y);

    if (terrain == 25 || terrain == 26) {
        ++classification;
        if (terrain != 26) {
            ++classification;
            if (get_tile_resource_type(x, y) + 1 != 0) {
                classification = (int16_t)(classification + 3);
            }
        }
    }
    return classification;
}

void set_unit_goto_order(int16_t unit_index) {
    Unit[unit_index].order = 6;
    update_unit_field_02(unit_index);
}

int16_t unit_at_route_destination(int16_t unit_index, int16_t colony_index) {
    if (colony_index == 0x3E7) {
        uint8_t diff = (uint8_t)((Unit[unit_index].owner & 15) - Unit[unit_index].x);
        return (diff == 20) ? 1 : 0;
    }
    if (Unit[unit_index].x == Colony[colony_index].x && Unit[unit_index].y == Colony[colony_index].y) {
        return 1;
    }
    return 0;
}

void advance_trade_route(int16_t unit_index, int16_t force_destination) {
    int16_t differs;
    int16_t stop;
    uint8_t cargo_order[16];
    int16_t redirect;
    int16_t destination;
    int16_t slot;
    int16_t load_more;
    int16_t cargo_index;
    int16_t cargo;
    int16_t scores[16];
    int16_t count;

    if (Unit[unit_index].order != 2) {
        Unit[unit_index].order = 0;
        return;
    }

    ovl_18_thunk_12CE__far_191F_02CE(get_unit_field15_lo(unit_index));
    stop = get_unit_field15_hi(unit_index);
    ovl_18_thunk_1A4A(stop);
    destination = *ovl08_active_route_stop_dest;

    if (unit_at_route_destination(unit_index, destination) == 0) {
        redirect = force_destination;
        if (check_bounds_2d((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y) != 0) {
            if (get_tribe_at_tile((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y) >= 0) {
                redirect |= 1;
            }
        } else {
            redirect |= unit_at_route_destination(unit_index, 0x3E7);
        }

        if (redirect != 0) {
            if (destination == 0x3E7) {
                find_ocean_exit(unit_index);
            } else {
                select_colony(destination);
                Unit[unit_index].goto_x = pioneer_colony->x;
                Unit[unit_index].goto_y = pioneer_colony->y;
            }
        }
        if (unit_at_route_destination(unit_index, 0x3E7) != 0) {
            depart_from_europe(unit_index);
        } else {
            advance_goto_order(unit_index);
        }
        return;
    }

    if (destination == 0x3E7) {
        advance_turn_inner_18772((int16_t)(Unit[unit_index].owner & 15));
        update_unit_field_02(unit_index);
    } else {
        select_colony(destination);
    }

    count = order_route_cargo_count(0);
    for (cargo_index = 0; cargo_index < count; ++cargo_index) {
        cargo = order_route_cargo_at(cargo_index);
        if (order_cargo_trade_restricted(cargo) != 0) {
            continue;
        }
        for (;;) {
            slot = find_scored_unit_by_id(unit_index, cargo);
            if (slot < 0) {
                break;
            }
            if (destination == 0x3E7) {
                ovl_04_thunk_1D02__far_191F_0D02(unit_index, cargo, 0);
            } else {
                ovl_02_thunk_1594(unit_index, cargo, 0);
            }
        }
    }

    if (destination == 0x3E7) {
        count = order_route_cargo_count(1);
        for (cargo_index = 0; cargo_index < count; ++cargo_index) {
            cargo = order_route_cargo_at((int16_t)(cargo_index + 6));
            ovl_04_thunk_1B42(unit_index, cargo, 1, 0);
        }
    } else {
        load_more = 1;
        while ((uint8_t)Unit[unit_index].holds_occupied != route_hold_capacity[Unit[unit_index].type * 14] && load_more != 0) {
            casm_memset_bytes(scores, 0, sizeof(scores));
            for (cargo_index = 0; cargo_index < 16; ++cargo_index) {
                cargo_order[cargo_index] = (uint8_t)cargo_index;
            }
            count = order_route_cargo_count(1);
            for (cargo_index = 0; cargo_index < count; ++cargo_index) {
                int16_t nation = (int16_t)(Unit[unit_index].owner & 15);
                uint8_t weight;
                cargo = order_route_cargo_at((int16_t)(cargo_index + 6));
                weight = route_cargo_weights[(nation << 4) + cargo];
                scores[cargo] = (int16_t)((int32_t)weight * (int32_t)pioneer_colony->stock[cargo]);
            }
            sort_route_cargo(16, scores, cargo_order);
            load_more = 0;
            if (scores[15] != 0) {
                cargo = (int16_t)cargo_order[15];
                load_more = (ovl_02_thunk_17F8__far_191F_07F8(unit_index, cargo, 1, 0) == 0) ? 1 : 0;
            }
        }
    }

    stop = (int16_t)((stop + 1) % (int16_t)ovl08_active_route->stop_count);
    set_unit_field15_hi(unit_index, stop);

    differs = 0;
    for (cargo_index = 1; cargo_index < (int16_t)ovl08_active_route->stop_count; ++cargo_index) {
        if (ovl08_active_route->stops[cargo_index].destination != ovl08_active_route->stops[0].destination) {
            differs = 1;
        }
    }
    if (differs == 0) {
        ovl08_set_route_text_slot(0, ovl08_active_route->name);
        unit_order_status_message(&route_loop_status_key, 0);
        update_unit_field_02(unit_index);
    }
}

int16_t unload_best_cargo(int16_t unit_index, int16_t europe) {
    uint8_t slots[6];
    int16_t capacity;
    int16_t result = 1;
    int16_t amount;
    int16_t count;
    int16_t weight;
    int16_t cargo_index;
    int16_t best = -1;
    int16_t cargo;
    int16_t scores[6];

    count = (int16_t)Unit[unit_index].holds_occupied;
    if (count < 1) {
        show_message_box(22, 3);
        return result;
    }

    for (cargo_index = 0; cargo_index < count; ++cargo_index) {
        int16_t owner = (int16_t)(Unit[unit_index].owner & 15);
        slots[cargo_index] = (uint8_t)cargo_index;
        cargo = get_sorted_pos(unit_index, cargo_index);
        amount = get_nibble(unit_index, cargo_index);
        weight = (int16_t)((uint16_t)route_cargo_weights[(owner << 4) + cargo] << 4);
        if (cargo == 15 || cargo == 14) {
            weight = 0;
        }
        if (cargo == 8) {
            weight = 1;
        }
        scores[cargo_index] = (int16_t)((int32_t)weight * amount);
    }

    sort_route_cargo(count, scores, slots);
    best = (int16_t)slots[0];
    if (best < 0) {
        show_message_box(20, 3);
        return result;
    }

    cargo = get_sorted_pos(unit_index, best);
    amount = get_nibble(unit_index, best);
    if (europe == 0) {
        capacity = get_difficulty_multiplier();
        if (pioneer_colony->stock[cargo] + amount > capacity && cargo != 0) {
            ovl_23_thunk_0416(0, pioneer_colony->name);
            ovl08_set_route_word_slot(1, (uint16_t)((uint16_t)route_cargo_names[cargo * 2] | ((uint16_t)route_cargo_names[cargo * 2 + 1] << 8)));
            advance_turn_inner_18B9E(0, (int32_t)pioneer_colony->stock[cargo]);
            report_tile_coordinate(1, (int32_t)capacity);
            report_tile_coordinate(2, (int32_t)amount);
            if (unit_order_status_message(warehouse_full_key, 5) != 2) {
                return result;
            }
        }
        cargo = sorted_list_reindex(unit_index, best);
        pioneer_colony->stock[cargo] = (int16_t)(pioneer_colony->stock[cargo] + order_cargo_quantity);
        display_and_wait(1);
        dispatch_table_2DBA(24);
        format_and_print_int(order_cargo_quantity);
        call_chain_0062_020E((int16_t)((uint16_t)route_cargo_names[cargo * 2] | ((uint16_t)route_cargo_names[cargo * 2 + 1] << 8)));
        dispatch_table_2DBA(26);
        append_route_colony_name(pioneer_colony->name);
        draw_text_and_wait(1, 120, 0);
        return 0;
    }

    if (order_cargo_trade_restricted(cargo) != 0 && order_cargo_trade_override(cargo) == 0) {
        return result;
    }
    ovl_04_thunk_1D02__far_191F_0D02(unit_index, cargo, 0);
    return 0;
}

int16_t load_best_colony_cargo(int16_t unit_index) {
    uint8_t slots[16];
    int16_t amount;
    int16_t weight;
    int16_t cargo_index;
    int16_t best = -1;
    int16_t cargo;
    int16_t scores[16];
    int16_t free_holds;

    free_holds = (int16_t)route_hold_capacity[Unit[unit_index].type * 14] - (int16_t)Unit[unit_index].holds_occupied;
    if (free_holds < 1) {
        show_message_box(21, 3);
        return 1;
    }

    for (cargo_index = 0; cargo_index < 16; ++cargo_index) {
        int16_t owner = (int16_t)(Unit[unit_index].owner & 15);
        int16_t avail;
        slots[cargo_index] = (uint8_t)cargo_index;
        weight = (int16_t)((uint16_t)route_cargo_weights[(owner << 4) + cargo_index] << 4);
        if (cargo_index == 15 || cargo_index == 14) {
            weight = 1;
        }
        if (cargo_index == 8 && pioneer_colony->stock[cargo_index] < 102) {
            weight = 0;
        }
        avail = pioneer_colony->stock[cargo_index];
        if (avail > 100) {
            avail = 100;
        }
        scores[cargo_index] = (int16_t)((int32_t)avail * weight);
    }

    sort_route_cargo(16, scores, slots);
    for (cargo_index = 15; cargo_index >= 0 && best < 0; --cargo_index) {
        cargo = (int16_t)slots[cargo_index];
        if (pioneer_colony->stock[cargo] > 0) {
            best = cargo;
        }
    }
    if (best < 0) {
        show_message_box(20, 3);
        return 1;
    }

    cargo = best;
    amount = pioneer_colony->stock[cargo];
    if (amount > 100) {
        amount = 100;
    }
    pioneer_colony->stock[cargo] = (int16_t)(pioneer_colony->stock[cargo] - amount);
    distribute_cargo_to_unit(unit_index, cargo, amount);
    display_and_wait(1);
    dispatch_table_2DBA(23);
    format_and_print_int(amount);
    call_chain_0062_020E((int16_t)((uint16_t)route_cargo_names[cargo * 2] | ((uint16_t)route_cargo_names[cargo * 2 + 1] << 8)));
    dispatch_table_2DBA(25);
    {
        int16_t ship_off = (int16_t)(Unit[unit_index].type * 14);
        call_chain_0062_020E((int16_t)((uint16_t)route_ship_names[ship_off] | ((uint16_t)route_ship_names[ship_off + 1] << 8)));
    }
    draw_text_and_wait(1, 120, 0);
    return 0;
}

int16_t choose_ocean_travel_duration(int16_t unit_index, int16_t destination_x, int16_t destination_y) {
    int16_t roll;
    int16_t duration = 1;
    int16_t nation;

    call_palette_update(order_word_83a6);
    roll = random_in_range(1, 100);
    nation = (int16_t)(Unit[unit_index].owner & 15);
    if (roll >= 90 && census_ship_count[nation] >= 3 && get_nation_bit_flag(nation, 5) == 0) {
        duration = 2;
    }
    if (destination_x <= 2) {
        (void)random_in_range(0, 1);
        (void)get_nation_bit_flag(nation, 5);
    }
    return duration;
}

void depart_for_europe(void) {
    int16_t tile_x = (int16_t)Unit[active_unit].x;
    int16_t tile_y = (int16_t)Unit[active_unit].y;
    int16_t nation = (int16_t)(Unit[active_unit].owner & 15);
    int16_t duration;
    int16_t cursor;

    ovl08_departure_x_by_offset[nation * 316] = (uint8_t)tile_x;
    ovl08_departure_y_by_offset[nation * 316] = (uint8_t)tile_y;
    assign_or_detach_unit(active_unit);
    duration = choose_ocean_travel_duration(active_unit, tile_x, tile_y);

    cursor = find_unit_chain_tail_a(active_unit);
    while (cursor >= 0) {
        if (cursor != active_unit) {
            Unit[cursor].order = 1;
        } else if (Unit[cursor].order != 2) {
            Unit[cursor].order = 0;
        }
        Unit[cursor].goto_x = (uint8_t)tile_x;
        Unit[cursor].goto_y = (uint8_t)tile_y;
        Unit[cursor].aux_16 = (uint8_t)duration;
        cursor = get_unit_next_link(cursor);
    }

    clear_chain_field1_hi(active_unit);
    {
        int16_t transit_coord = (int16_t)(order_active_nation - 12);
        move_and_continue_unit(active_unit, transit_coord, transit_coord);
    }
    mark_unit_chain_for_directions(active_unit);
    ovl_21_thunk_09BA(tile_x, tile_y, 1, 1, 1);
}

void find_ocean_exit(int16_t unit_index) {
    int16_t radius;
    int16_t center_x = (int16_t)Unit[unit_index].x;
    int16_t center_y = (int16_t)Unit[unit_index].y;
    int16_t destination_x = 0;
    int16_t destination_y = 0;
    int16_t tile_x;
    int16_t tile_y;
    int16_t found = 0;
    int16_t nation = (int16_t)(Unit[unit_index].owner & 15);

    for (radius = 1; found == 0 && radius < order_map_width; ++radius) {
        for (tile_x = (int16_t)(center_x - radius); found == 0 && tile_x < center_x + radius; ++tile_x) {
            for (tile_y = (int16_t)(center_y - radius); found == 0 && tile_y <= center_y + radius; tile_y = (int16_t)(tile_y + (radius << 1))) {
                if (get_terrain_type_ex(tile_x, tile_y) == 26) {
                    int16_t owner = get_colony_owner_at_tile(tile_x, tile_y);
                    if (owner < 0 || owner == nation) {
                        found = 1;
                        destination_x = tile_x;
                        destination_y = tile_y;
                    }
                }
            }
        }
        tile_x = (int16_t)(center_x + radius);
        for (tile_y = (int16_t)(center_y - radius); found == 0 && tile_y <= center_y + radius; ++tile_y) {
            if (get_terrain_type_ex(tile_x, tile_y) == 26) {
                int16_t owner = get_colony_owner_at_tile(tile_x, tile_y);
                if (owner < 0 || owner == nation) {
                    found = 1;
                    destination_x = tile_x;
                    destination_y = tile_y;
                }
            }
        }
        tile_x = (int16_t)(center_x - radius);
        for (tile_y = (int16_t)(center_y - radius); found == 0 && tile_y <= center_y + radius; ++tile_y) {
            if (get_terrain_type_ex(tile_x, tile_y) == 26) {
                int16_t owner = get_colony_owner_at_tile(tile_x, tile_y);
                if (owner < 0 || owner == nation) {
                    found = 1;
                    destination_x = tile_x;
                    destination_y = tile_y;
                }
            }
        }
    }

    if (found == 0) {
        return;
    }

    ++census_transit_ship_count[nation];
    if (Unit[unit_index].order != 2) {
        if (nation < 4 && OrderPlayer[nation].control == 0) {
            Unit[unit_index].order = 3;
        } else {
            Unit[unit_index].order = 11;
        }
    }
    Unit[unit_index].goto_x = (uint8_t)destination_x;
    Unit[unit_index].goto_y = (uint8_t)destination_y;
    Unit[unit_index].sprite = 69;
}

void depart_from_europe(int16_t unit_index) {
    int16_t cursor;
    int16_t duration;
    int16_t return_coord;

    disband_excess_sea_units(unit_index);
    duration = choose_ocean_travel_duration(unit_index, (int16_t)Unit[unit_index].goto_x, (int16_t)Unit[unit_index].goto_y);

    cursor = find_unit_chain_tail_a(unit_index);
    while (cursor >= 0) {
        if (Unit[cursor].type < 13 || Unit[cursor].type > 18) {
            --census_europe_land_count[Unit[cursor].owner & 15];
        }
        Unit[cursor].aux_16 = (uint8_t)duration;
        cursor = get_unit_next_link(cursor);
    }

    return_coord = (int16_t)((Unit[unit_index].owner & 15) - 24);
    move_and_continue_unit(unit_index, return_coord, return_coord);
}

void tick_ocean_transit(int16_t source_offset, int16_t target_offset) {
    int16_t src = (int16_t)(source_offset + order_active_nation);
    int16_t cursor = find_unit_at_tile(src, src);

    while (cursor >= 0) {
        int16_t next_unit = get_unit_next_link(cursor);
        if (Unit[cursor].aux_16 != 0) {
            --Unit[cursor].aux_16;
        }
        if (Unit[cursor].aux_16 == 0) {
            int16_t dst = (int16_t)(target_offset + order_active_nation);
            move_unit_to_tile(cursor, dst, dst);
            relink_unit_to_chain_head(cursor);
        }
        cursor = next_unit;
    }
}

int16_t ship_can_enter_ocean_tile(int16_t unit_index, int16_t x, int16_t y) {
    int16_t owner;

    if (check_bounds_2d(x, y) == 0) {
        return 0;
    }
    if (get_terrain_type_ex(x, y) != 26) {
        return 0;
    }
    owner = get_colony_owner_at_tile(x, y);
    if (owner >= 0 && owner != (int16_t)(Unit[unit_index].owner & 15)) {
        return 0;
    }
    return 1;
}

void land_returning_ship(int16_t unit_index) {
    int16_t center_x = (int16_t)Unit[unit_index].goto_x;
    int16_t center_y = (int16_t)Unit[unit_index].goto_y;
    int16_t destination_x = center_x;
    int16_t destination_y = center_y;
    int16_t found = 0;
    int16_t radius = 0;
    int16_t max_extent = order_map_height >= order_map_width ? order_map_height : order_map_width;

    do {
        int16_t tile_x;
        int16_t tile_y;
        int16_t side;

        for (tile_x = (int16_t)(center_x - radius); found == 0 && tile_x <= center_x + radius; ++tile_x) {
            for (side = -1; side <= 1; side += 2) {
                tile_y = (int16_t)(center_y + (side < 0 ? -radius : radius));
                if (ship_can_enter_ocean_tile(unit_index, tile_x, tile_y) != 0) {
                    found = 1;
                    destination_x = tile_x;
                    destination_y = tile_y;
                }
            }
        }
        for (tile_y = (int16_t)(center_y - radius); found == 0 && tile_y <= center_y + radius; ++tile_y) {
            for (side = -1; side <= 1; side += 2) {
                tile_x = (int16_t)(center_x + (side < 0 ? -radius : radius));
                if (ship_can_enter_ocean_tile(unit_index, tile_x, tile_y) != 0) {
                    found = 1;
                    destination_x = tile_x;
                    destination_y = tile_y;
                }
            }
        }
        ++radius;
    } while (found == 0 && radius < max_extent);

    if (found == 0) {
        remove_all_units_in_chain(find_or_report_unit_at_tile(destination_x, destination_y));
    }

    clear_chain_field1_hi(unit_index);
    move_and_continue_unit(unit_index, destination_x, destination_y);
    mark_unit_chain_for_directions(unit_index);
    calc_unit_explore_and_reveal(unit_index);

    if ((Unit[unit_index].owner & 15) == (uint8_t)view_nation) {
        if (check_viewport_scroll(destination_x, destination_y, destination_x, destination_y, 0) == 0) {
            ovl_21_thunk_09BA((int16_t)(destination_x - 3), (int16_t)(destination_y - 3), 7, 7, 1);
        }
        show_unit_info_c(unit_index);
    }
}

void land_arrived_ships(void) {
    int16_t restart = 1;
    int16_t cursor = -1;

    do {
        if (restart != 0) {
            int16_t coord = (int16_t)(order_active_nation - 32);
            cursor = find_unit_at_tile(coord, coord);
        }
        if (cursor >= 0) {
            if (Unit[cursor].type >= 13 && Unit[cursor].type <= 18) {
                disband_excess_sea_units(cursor);
                land_returning_ship(cursor);
                restart = 1;
            } else {
                cursor = get_unit_next_link(cursor);
                restart = 0;
            }
        }
    } while (cursor >= 0);
}

void process_ocean_travel(void) {
    int16_t focus = -1;
    int16_t focus_has_cargo = 0;
    int16_t cursor;
    int16_t europe_coord;
    int16_t cash_coord;

    tick_ocean_transit(-28, -32);
    tick_ocean_transit(-24, -28);

    europe_coord = (int16_t)(order_active_nation - 16);
    cursor = find_unit_at_tile(europe_coord, europe_coord);
    while (cursor >= 0) {
        if (Unit[cursor].type >= 13 && Unit[cursor].type <= 18 &&
            focus < 0 && order_active_nation == order_view_nation) {
            ovl08_show_unit_info_b(cursor);
            if (Unit[cursor].order != 2) {
                focus = cursor;
                if (Unit[cursor].holds_occupied != 0) {
                    focus_has_cargo = 1;
                }
            }
        }
        cursor = get_unit_next_link(cursor);
    }

    tick_ocean_transit(-16, -20);
    tick_ocean_transit(-12, -16);

    cash_coord = (int16_t)(order_active_nation - 20);
    cursor = find_unit_at_tile(cash_coord, cash_coord);
    while (cursor >= 0) {
        int16_t next_unit = get_unit_next_link(cursor);
        if (Unit[cursor].type == 10) {
            uint16_t cash = (uint16_t)(100u * (uint16_t)Unit[cursor].profession);
            int8_t raw_rate = (int8_t)ovl08_nation_tax_rate[order_active_nation * 0x13C];
            int32_t tax_rate = (raw_rate > 50) ? 50 : (int32_t)raw_rate;
            int32_t tax = ((int32_t)cash * tax_rate) / 100;
            int32_t net = (int32_t)(uint16_t)(cash - (uint16_t)tax);
            int16_t owner = (int16_t)(Unit[cursor].owner & 15);
            int16_t fin_idx = (int16_t)((order_active_nation * 0x13C) / 4);

            ovl08_report_number_i32(0, (int32_t)cash);
            ovl08_report_number_i32(1, tax_rate);
            ovl08_report_number_i32(2, net);
            ovl08_set_route_word_slot(0, (uint16_t)get_type_value_b_cached(owner));
            ovl08_set_route_word_slot(1, ovl08_nation_name_ids[owner]);

            ovl08_nation_treasury_total[fin_idx] += net;
            ovl08_nation_revenue_total[fin_idx] += net;
            ovl08_nation_tax_total[fin_idx] += tax;

            request_music_track(36);
            unit_order_status_message(&cash_loot_status_key, 2);
            delete_unit_from_array(cursor);
            if (next_unit > cursor) {
                --next_unit;
            }
            if (focus > cursor) {
                --focus;
            }
        }
        cursor = next_unit;
    }

    if (focus >= 0 && order_active_nation < 4 && OrderPlayer[order_active_nation].control == 0) {
        if (focus_has_cargo != 0) {
            dispatch_flag_action(9);
        }
        travel_focus_pending = 1;
        travel_focus_unit = focus;
    }

    land_arrived_ships();
}

void census_saturating_add(int16_t amount, uint8_t *counter) {
    int16_t total = (int16_t)(amount + (int16_t)*counter);
    if (total > 255) {
        total = 255;
    }
    *counter = (uint8_t)total;
}

void rebuild_nation_census(int16_t nation) {
    int16_t delta_x;
    int16_t delta_y;
    int16_t region;
    int16_t score;
    int16_t tile_x;
    int16_t tile_y;
    int16_t scan_index;
    int16_t owner;
    int16_t unit_index;

    census_total_attack_words[nation] = 0;
    census_owned_units[nation] = 0;
    census_owned_colonies[nation] = 0;
    census_unarmed_units[nation] = 0;
    census_colony_population_clamped[nation] = 0;
    census_colonist_count[nation] = 0;
    census_land_defense[nation] = 0;
    census_ship_capacity[nation] = 0;
    census_ship_count[nation] = 0;
    census_armed_ship_count[nation] = 0;
    census_active_attack_strength[nation] = 0;

    for (scan_index = 0; scan_index < 19; ++scan_index) {
        census_unit_type_counts[nation * 19 + scan_index] = 0;
    }
    census_transit_ship_count[nation] = 0;
    census_europe_land_count[nation] = 0;
    census_avg_colony_population[nation] = 0;

    for (scan_index = 0; scan_index < 16; ++scan_index) {
        int16_t reg_idx = (int16_t)((nation << 4) + scan_index);
        census_region_flags[scan_index] = 0;
        census_region_owned_units[reg_idx] = 0;
        census_region_owned_colonies[reg_idx] = 0;
        census_region_colonists[reg_idx] = 0;
        census_region_land_defense[reg_idx] = 0;
        census_region_land_attack[reg_idx] = 0;
        census_region_active_attack[reg_idx] = 0;
    }

    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        owner = (int16_t)(Unit[unit_index].owner & 15);
        region = get_unit_terrain_region(unit_index);
        if (owner != nation) {
            if (region >= 0 && owner < 4) {
                census_region_flags[region] |= 2;
            }
            continue;
        }

        if (Unit[unit_index].type < 19) {
            census_saturating_add(1, &census_unit_type_counts[nation * 19 + Unit[unit_index].type]);
        }

        if (Unit[unit_index].type >= 13 && Unit[unit_index].type <= 18) {
            uint8_t dx = (uint8_t)(Unit[unit_index].x - (uint8_t)nation);
            if (dx == 0xF4 || dx == 0xF0) {
                ++census_transit_ship_count[nation];
            }
            census_saturating_add((int16_t)route_hold_capacity[Unit[unit_index].type * 14], &census_ship_capacity[nation]);
            census_saturating_add(1, &census_ship_count[nation]);
            if (ovl08_unit_attack_table[Unit[unit_index].type * 14] != 0) {
                ++census_armed_ship_count[nation];
            }
        } else {
            if ((uint8_t)(Unit[unit_index].x - (uint8_t)nation) == 0xEC) {
                ++census_europe_land_count[nation];
            }
            if (ovl08_unit_defense_table[Unit[unit_index].type * 14] > 1 &&
                (Unit[unit_index].order == 5 || Unit[unit_index].order == 6)) {
                if (get_indian_nation_at_tile((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y) < 0 && region >= 0) {
                    census_region_flags[region] |= 8;
                }
            }
        }

        if ((int8_t)ovl08_unit_home_colony_by_offset[unit_index * 28] < 0) {
            ovl08_unit_home_colony_by_offset[unit_index * 28] =
                (uint8_t)find_colony_at_coords_validated((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y);
        }

        ++census_owned_units[nation];
        if (region >= 0) {
            ++census_region_owned_units[(nation << 4) + region];
        }
        if (Unit[unit_index].type == 0) {
            ++census_unarmed_units[nation];
        }
        if (get_colony_owner_status(unit_index) >= 0) {
            census_saturating_add(1, &census_colonist_count[nation]);
            if (region >= 0) {
                census_saturating_add(1, &census_region_colonists[(nation << 4) + region]);
            }
        }

        if (Unit[unit_index].type >= 13 && Unit[unit_index].type <= 18) {
            continue;
        }

        score = calc_unit_firepower(unit_index, 0);
        census_saturating_add(score, &census_land_defense[nation]);
        if (region >= 0) {
            census_saturating_add(score, &census_region_land_defense[(nation << 4) + region]);
        }

        score = calc_unit_firepower(unit_index, 1);
        census_total_attack_words[nation] = (int16_t)(census_total_attack_words[nation] + score);
        if (region >= 0) {
            census_saturating_add(score, &census_region_land_attack[(nation << 4) + region]);
        }

        if (get_tribe_at_tile((int16_t)Unit[unit_index].x, (int16_t)Unit[unit_index].y) >= 0) {
            if (nation < 4 && OrderPlayer[nation].control == 0) {
                continue;
            }
            if (ovl08_unit_ai_role_by_offset[unit_index * 28] == 65 ||
                ovl08_unit_ai_role_by_offset[unit_index * 28] == 71) {
                continue;
            }
        }
        census_saturating_add(score, &census_active_attack_strength[nation]);
        if (region >= 0) {
            census_saturating_add(score, &census_region_active_attack[(nation << 4) + region]);
        }
    }

    census_threat1_colonies = 0;
    census_threat2_colonies = 0;
    census_threat1_population = 0;
    census_threat2_population = 0;

    for (scan_index = 0; scan_index < order_count_colonies; ++scan_index) {
        select_colony(scan_index);
        owner = (int16_t)pioneer_colony->nation;
        region = find_colony_at_tile((int16_t)pioneer_colony->x, (int16_t)pioneer_colony->y);
        if (owner != nation) {
            if (region >= 0) {
                census_region_flags[region] |= 4;
            }
            continue;
        }

        ++census_owned_colonies[nation];
        census_avg_colony_population[nation] = (int16_t)(census_avg_colony_population[nation] + (int16_t)pioneer_colony->population);
        census_saturating_add((int16_t)pioneer_colony->population, &census_colonist_count[nation]);
        census_saturating_add((int16_t)pioneer_colony->population, &census_colony_population_clamped[nation]);
        if (region >= 0) {
            int16_t reg_idx = (int16_t)((nation << 4) + region);
            ++census_region_owned_colonies[reg_idx];
            census_saturating_add((int16_t)pioneer_colony->population, &census_region_colonists[reg_idx]);
        }

        pioneer_colony->threat_flags &= 0xFC;
        for (delta_y = -5; delta_y <= 5; ++delta_y) {
            for (delta_x = -5; delta_x <= 5; ++delta_x) {
                tile_y = (int16_t)((int16_t)pioneer_colony->y + delta_y);
                tile_x = (int16_t)((int16_t)pioneer_colony->x + delta_x);
                if (check_bounds_2d(tile_x, tile_y) == 0) {
                    continue;
                }
                unit_index = find_or_report_unit_at_tile(tile_x, tile_y);
                if (unit_index < 0 || (Unit[unit_index].owner & 15) == (uint8_t)nation) {
                    continue;
                }
                while (unit_index >= 0) {
                    if (Unit[unit_index].type >= 13 && Unit[unit_index].type <= 18 &&
                        ovl08_unit_attack_table[Unit[unit_index].type * 14] != 0) {
                        int16_t dist = ovl08_measure_sea_distance(
                            tile_x, tile_y,
                            (int16_t)pioneer_colony->x, (int16_t)pioneer_colony->y,
                            8, 1
                        );
                        if (dist >= 0 && dist <= 5) {
                            pioneer_colony->threat_flags |= (Unit[unit_index].type == 17) ? 2 : 1;
                        }
                    }
                    unit_index = get_unit_next_link(unit_index);
                }
            }
        }

        if ((pioneer_colony->threat_flags & 2) != 0) {
            ++census_threat2_colonies;
            census_threat2_population = (int16_t)(census_threat2_population + (int16_t)pioneer_colony->population);
        }
        if ((pioneer_colony->threat_flags & 1) != 0) {
            ++census_threat1_colonies;
            census_threat1_population = (int16_t)(census_threat1_population + (int16_t)pioneer_colony->population);
        }
    }

    for (scan_index = 0; scan_index < (int16_t)tribe_count; ++scan_index) {
        set_colony_by_route(scan_index);
        region = find_colony_at_tile((int16_t)current_tribe->x, (int16_t)current_tribe->y);
        if (region >= 0) {
            census_region_flags[region] |= 1;
        }
    }

    for (scan_index = 0; scan_index < 16; ++scan_index) {
        if (census_region_tile_counts[scan_index] >= 8 &&
            census_region_owned_colonies[(nation << 4) + scan_index] == 0) {
            ++census_no_colony_regions;
        }
    }

    if (census_owned_colonies[nation] != 0) {
        census_avg_colony_population[nation] = (int16_t)(census_avg_colony_population[nation] / (int16_t)census_owned_colonies[nation]);
    }
}

void count_nation_professions(int16_t nation) {
    int16_t worker;
    int16_t profession;
    int16_t unit_index;
    int16_t colony;

    for (profession = 0; profession < 29; ++profession) {
        ovl08_profession_counts[profession] = 0;
    }

    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        if ((Unit[unit_index].owner & 15) != (uint8_t)nation) {
            continue;
        }
        if (get_colony_owner_status(unit_index) < 0) {
            continue;
        }
        ++ovl08_profession_counts[(int8_t)Unit[unit_index].profession];
    }

    for (colony = 0; colony < order_count_colonies; ++colony) {
        select_colony(colony);
        if (pioneer_colony->nation != (uint8_t)nation) {
            continue;
        }
        for (worker = 0; worker < (int16_t)pioneer_colony->population; ++worker) {
            ++ovl08_profession_counts[get_player_field_40(worker)];
        }
    }
}

void rebuild_native_census(int16_t tribe_index) {
    int16_t score;
    int16_t scan_index;
    int16_t nation = (int16_t)(tribe_index + 4);

    ovl08_native_defense[tribe_index] = 0;
    ovl08_native_population[tribe_index] = 0;
    ovl08_native_village_count[tribe_index] = 0;

    for (scan_index = 0; scan_index < 16; ++scan_index) {
        ovl08_native_region_defense[(tribe_index << 4) + scan_index] = 0;
        ovl08_native_region_villages[scan_index] = 0;
    }

    for (scan_index = 0; scan_index < (int16_t)tribe_count; ++scan_index) {
        set_colony_by_route(scan_index);
        if (current_tribe->nation != (uint8_t)nation) {
            continue;
        }
        ++ovl08_native_village_count[tribe_index];
        ovl08_native_population[tribe_index] = (uint8_t)(ovl08_native_population[tribe_index] + current_tribe->population);
        {
            int16_t region = find_colony_at_tile((int16_t)current_tribe->x, (int16_t)current_tribe->y);
            ++ovl08_native_region_villages[region];
        }
    }

    for (scan_index = 0; scan_index < (int16_t)unit_count; ++scan_index) {
        int16_t region;
        if ((Unit[scan_index].owner & 15) != (uint8_t)nation) {
            continue;
        }
        score = calc_unit_firepower(scan_index, 1);
        census_saturating_add(score, &ovl08_native_defense[tribe_index]);
        region = get_unit_terrain_region(scan_index);
        if (region >= 0) {
            census_saturating_add(score, &ovl08_native_region_defense[(tribe_index << 4) + region]);
        }
    }
}
