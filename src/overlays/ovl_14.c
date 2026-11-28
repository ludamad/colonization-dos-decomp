/* Portable C89/C99 source for Sid Meier's Colonization VROOMM overlay 14
 * (AI colony turn planning, construction selection, and unit dispatch). */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ── Module-local structures for DS tables and AI-specific record fields ── */

/* DS:0x0864 — Production-group descriptors, 4 bytes per group (6 entries). */
struct Ovl14AiProductionGroup {
    uint8_t building_flag;
    uint8_t profession;
    uint8_t cargo;
    uint8_t reserved_03;
};

/* DS:0x8542 — Selected colony's AI-only control bytes (aliases current_colony). */
struct Ovl14ColonyAiState {
    uint8_t reserved_00[27];
    uint8_t status_flags_1b;    /* +0x1B */
    uint8_t reserved_1c;        /* +0x1C */
    uint8_t status_flags_1d;    /* +0x1D */
    uint8_t state_byte_1e;      /* +0x1E */
    uint8_t reserved_1f[107];
    uint16_t aux_flags_8a;      /* +0x8A */
    int8_t dispatch_counter;    /* +0x8C */
    uint8_t import_cargo;       /* +0x8D */
    uint8_t state_byte_8e;      /* +0x8E */
    int8_t planning_counter;    /* +0x8F */
    uint8_t reserved_90[6];
    uint8_t school_tier;        /* +0x96 */
    uint8_t reserved_97[51];
};

/* DS:0x2F78 — Terrain attributes table, 16-byte stride. */
struct Ovl14TerrainRecord {
    uint8_t dispatch_cost;      /* +0x00 (DS:0x2F78) */
    uint8_t base_score;         /* +0x01 (DS:0x2F79) */
    uint8_t reserved_02;        /* +0x02 */
    uint8_t food_yield;         /* +0x03 (DS:0x2F7B) */
    uint8_t reserved_04[12];
};

/* DS:0x5230 — Unit-type properties table, 14-byte stride. */
struct Ovl14UnitTypeRecord {
    uint16_t name_index;        /* +0x00 (DS:0x5230) */
    uint8_t reserved_02[3];
    uint8_t refit_limit;        /* +0x05 (DS:0x5235) */
    uint8_t combat_power;       /* +0x06 (DS:0x5236) */
    uint8_t transport_flag;     /* +0x07 (DS:0x5237) */
    uint8_t reserved_08[6];
};

/* DS:0x8EA2 — Profession descriptors, 8-byte stride. */
struct Ovl14ProfessionRecord {
    uint16_t base_name_index;   /* +0x00 (DS:0x8EA2) */
    uint16_t plural_name_index; /* +0x02 (DS:0x8EA4) */
    int16_t teaching_category;  /* +0x04 (DS:0x8EA6) */
    int16_t train_cost;         /* +0x06 (DS:0x8EA8) */
};

/* DS:0x84FC — Current nation turn state record (316 bytes). */
struct Ovl14NationState {
    uint8_t flags;              /* +0x00 */
    int8_t tax_rate;            /* +0x01 */
    uint8_t reserved_02[40];
    int32_t gold;               /* +0x2A */
    uint8_t reserved_2e[27];
    uint8_t overflow_batches;   /* +0x49 */
    uint8_t reserved_4a[242];
};

/* DS:0x540E — Player record (52-byte stride, control flag at +0x31 = DS:0x543F). */
struct Ovl14PlayerRecord {
    uint8_t name[24];           /* +0x00 */
    uint8_t country[24];        /* +0x18 */
    uint8_t reserved_30;        /* +0x30 */
    uint8_t ai_control;         /* +0x31 (DS:0x543F) */
    uint8_t reserved_32[2];
};

/* DS:0x8F82 — Building records, 12-byte stride (prerequisite_flag at +0x03 = DS:0x8F85). */
struct Ovl14BuildingRecord {
    uint16_t name_resource_index;
    int8_t unclassified_code_02;
    int8_t prerequisite_flag;   /* +0x03 (DS:0x8F85) */
    int8_t next_flag;
    int8_t cargo_map_index;
    int8_t tool_cost_base;
    int8_t minimum_population;
    uint16_t hammer_cost;
    uint16_t reserved_0a;
};

/* ── External DS symbols (typed, no raw address casts) ── */

/* DS:0x02B6 */ extern int8_t ovl14_assignment_input_cargo[19];
/* DS:0x035E */ extern uint16_t ovl14_ai_colony_active_flag;
/* DS:0x0864 */ extern struct Ovl14AiProductionGroup ovl14_production_groups[6];
/* DS:0x17E0 */ extern uint8_t ovl14_key_kingtax[];
/* DS:0x1DD2 */ extern uint16_t ovl14_route_search_mode;
/* DS:0x1DD4 */ extern uint16_t ovl14_route_search_active;
/* DS:0x1DD6 */ extern int16_t ovl14_route_search_index;
/* DS:0x2F78 */ extern struct Ovl14TerrainRecord ovl14_terrain_records[];
/* DS:0x5230 */ extern struct Ovl14UnitTypeRecord ovl14_unit_types[];
/* DS:0x524E */ extern uint8_t ovl14_dispatch_unit_type;
/* DS:0x540E */ extern struct Ovl14PlayerRecord ovl14_players[4];
/* DS:0x54F6 */ extern int16_t ovl14_tribe_attitude_table[][9];
/* DS:0x84BC */ extern uint8_t ovl14_market_prices[4][16];
/* DS:0x84FC */ extern struct Ovl14NationState *ovl14_current_nation;
/* DS:0x8542 */ extern struct Ovl14ColonyAiState *ovl14_current_colony_ai;
/* DS:0x8DC2 */ extern int16_t ovl14_best_assignment_profession;
/* DS:0x8EA2 */ extern struct Ovl14ProfessionRecord ovl14_profession_records[];
/* DS:0x8F82 */ extern struct Ovl14BuildingRecord ovl14_building_records[];
/* DS:0x917C */ extern uint8_t ovl14_nation_rebel_metric[4];
/* DS:0x9184 */ extern uint8_t ovl14_tribe_strength[];
/* DS:0x91CC */ extern uint8_t ovl14_tribe_region_presence[][16];
/* DS:0x924C */ extern uint8_t ovl14_nation_unit_counts[4][19];
/* DS:0x9410 */ extern uint8_t ovl14_nation_military_score[4];
/* DS:0x9414 */ extern uint8_t ovl14_nation_ship_target[4];
/* DS:0x941C */ extern int16_t ovl14_nation_war_capacity[4];
/* DS:0x9424 */ extern uint8_t ovl14_nation_ship_metric[4];
/* DS:0x94E6 */ extern uint8_t ovl14_nation_colony_availability[];
/* DS:0x9566 */ extern int8_t ovl14_nation_ai_profile[4][3];
/* DS:0x95B2 */ extern uint8_t ovl14_region_military_by_nation[4][16];
/* DS:0x95F2 */ extern uint8_t ovl14_region_flags[];
/* DS:0x97B2 */ extern uint8_t ovl14_resource_bonus_score[];
/* DS:0x9870 */ extern uint8_t ovl14_region_priority_by_nation[4][16];
/* DS:0xA14C */ extern int16_t ovl14_route_target_y;
/* DS:0xA14E */ extern int16_t ovl14_route_target_x;

/* ── External routines with portable signatures ── */

/* 181F:0D84 — trade_overlay_update_tile_display returning result in AX. */
extern int16_t ovl14_trade_overlay_update_tile_display(int16_t x, int16_t y, int16_t flags, int16_t colony);
/* 181F:035C — clamp_value(value, min_val, max_val) with signed 16-bit args. */
extern int16_t ovl14_clamp_value(int16_t value, int16_t min_val, int16_t max_val);
/* 181F:0CD6 — calc_cargo_production_score(worker_index, &out_cargo). */
extern int16_t ovl14_calc_cargo_production_score(int16_t worker_index, int16_t *out_cargo);
/* 191F:0AE0 — ovl_04_thunk_1AE0(key, amount). */
extern void ovl14_trigger_king_tax_event(uint8_t *key, int16_t amount);

/* ── Forward declarations for module-internal functions ── */

int16_t try_dispatch_colony_unit(void);
int16_t choose_colony_construction(int16_t building_code);
int16_t needs_production_workers(int16_t production_group);
uint8_t encode_colony_order(uint16_t order_code);
void select_colony_import(int16_t cargo_type, int16_t enabled);
void plan_ai_colony_turn(int16_t colony_index_arg);

/* Module 14 @ 0x0000 (size 531) */
int16_t try_dispatch_colony_unit(void) {
    int16_t random_limit;
    int16_t created;
    int16_t searching;
    int16_t origin_colony;
    int16_t target_x;
    int16_t target_y;
    int16_t search_x;
    int16_t search_y;
    int16_t nation;
    int16_t candidate_colony;
    int16_t acc;
    uint16_t target_y_reg;

    created = 0;
    search_x = (int16_t)current_colony->x;
    search_y = (int16_t)current_colony->y;
    origin_colony = find_colony_at_tile((uint8_t)search_x, (uint8_t)search_y);

    nation = (int16_t)current_colony->nation;
    if (ovl14_nation_colony_availability[origin_colony + (nation << 4)] < (uint8_t)2) {
        goto loc_020D;
    }

    random_limit = (int16_t)(ovl14_nation_colony_availability[origin_colony + (nation << 4)] - 2);
    candidate_colony = 0;
    goto loc_0085;

loc_005E:
    acc = (int16_t)(-(target_x - search_x));
loc_0067:
    if (acc < 7) goto loc_00C6;
    acc = (int16_t)target_y_reg - search_y;
    if (acc > 0) goto loc_007D;
    acc = (int16_t)(-((int16_t)target_y_reg - search_y));
loc_007D:
    if (acc < 7) goto loc_00C6;
loc_0082:
    ++candidate_colony;
loc_0085:
    if ((int16_t)colony_count <= candidate_colony) goto loc_020D;
    if (colony_array[candidate_colony].nation != (uint8_t)nation) goto loc_0082;
    if ((int16_t)current_colony_flag_id == candidate_colony) goto loc_0082;
    target_x = (int16_t)colony_array[candidate_colony].x;
    target_y_reg = colony_array[candidate_colony].y;
    target_y = (int16_t)target_y_reg;
    acc = target_x - search_x;
    if (acc <= 0) goto loc_005E;
    goto loc_0067;

loc_00C6:
    acc = find_colony_at_tile((uint8_t)target_x, (uint8_t)target_y_reg);
    if (acc != origin_colony) goto loc_0082;
    acc = random_in_range(0, (uint8_t)random_limit);
    if (acc != 0) goto loc_0082;

    ovl14_route_search_index = -1;
    ovl14_route_target_x = target_x;
    ovl14_route_target_y = target_y;
    ovl14_route_search_active = 1;
    ovl14_route_search_mode = 1;
    searching = 1;

loc_0106:
    {
        int16_t direction = ovl_19_thunk_25F0(search_x, search_y, 99);
        if (direction < 0 || direction == 8) goto loc_016E;
        search_y += (int16_t)y_offsets[direction];
        search_x += (int16_t)x_offsets[direction];
    }
    if (search_x == target_x && search_y == target_y) goto loc_016E;
    acc = get_tribe_at_tile((uint8_t)search_x, (uint8_t)search_y);
    if (acc >= 0) goto loc_0168;
    if ((screen_read_b((uint8_t)search_x, (uint8_t)search_y) & 10) != 0) goto loc_0168;
    searching = 0;
loc_0168:
    if (searching != 0) goto loc_0106;

loc_016E:
    ovl14_route_search_active = 0;
    if (searching != 0) goto loc_0082;
    acc = check_tile_has_tribe((uint8_t)search_x, (uint8_t)search_y);
    if (acc >= 0 && acc != nation) goto loc_0082;
    acc = get_nation_diplomacy_target((uint8_t)search_x, (uint8_t)search_y, (uint8_t)nation);
    if (acc >= 0 && acc != nation) goto loc_0082;

    {
        int16_t terrain = get_terrain_type_ex((uint8_t)search_x, (uint8_t)search_y);
        uint16_t cost = (uint16_t)ovl14_terrain_records[terrain].dispatch_cost + 2;
        if ((int8_t)cost > ovl14_current_colony_ai->dispatch_counter) goto loc_020D;
    }
    {
        int16_t unit_index = ovl_07_thunk_1A20(ovl14_dispatch_unit_type, search_x, search_y, (uint16_t)nation, 0);
        Unit[unit_index].aux_16 = 99;
        ovl_08_thunk_1216(unit_index);
        ovl_07_thunk_1A06();
    }
    created = 1;

loc_020D:
    return created;
}

/* Module 14 @ 0x0214 (size 107) */
int16_t choose_colony_construction(int16_t building_code) {
    int16_t rejected = 1;
    int16_t result;
    int16_t prerequisite;

    if (building_code < 0) goto check_rejection;
    result = get_colony_flag_bit_cur((uint8_t)building_code);
    if (result != 0) goto check_rejection;
    rejected = 0;
    result = check_unit_buildable((uint8_t)building_code);
    if (result != 0) {
        current_colony->building_in_production = (uint8_t)building_code;
        goto check_rejection;
    }

    prerequisite = ovl14_building_records[building_code].prerequisite_flag;
    if (choose_colony_construction(prerequisite) != 0) {
        rejected = 1;
    }

check_rejection:
    if (rejected == 0) {
        current_colony->production_bonus_flags &= 0x7F;
    }
    return rejected;
}

/* Module 14 @ 0x0280 (size 115) */
int16_t needs_production_workers(int16_t production_group) {
    int16_t worker_count;
    int16_t cargo_type;
    int16_t required_workers = 0;
    uint8_t flag;

    cargo_type = (int16_t)ovl14_production_groups[production_group].cargo;
    flag = ovl14_production_groups[production_group].building_flag;
    worker_count = count_colony_flag_chain(flag);

    if ((uint16_t)prod_delta_table[cargo_type] >= 3) {
        required_workers = 2;
    }
    if ((uint16_t)prod_delta_table[cargo_type] >= 8) {
        required_workers = 3;
    }
    if (current_colony->stock[cargo_type] >= 100) {
        required_workers = 3;
    }

    if (worker_count < required_workers) {
        return 1;
    }
    return 0;
}

/* Module 14 @ 0x02F4 (size 18) */
uint8_t encode_colony_order(uint16_t order_code) {
    current_colony->production_bonus_flags &= 0x7F;
    return (uint8_t)((uint8_t)order_code + 31);
}

/* Module 14 @ 0x0306 (size 87) */
void select_colony_import(int16_t cargo_type, int16_t enabled) {
    int16_t limit = get_difficulty_multiplier();

    if (current_colony->stock[cargo_type] >= limit) {
        enabled = 0;
    }
    if (prod_delta_table[cargo_type] != 0) {
        enabled = 0;
    }
    if (enabled != 0) {
        ovl14_current_colony_ai->import_cargo = (uint8_t)cargo_type;
        return;
    }
    if (ovl14_current_colony_ai->import_cargo == (uint8_t)cargo_type) {
        ovl14_current_colony_ai->import_cargo = 255;
    }
}

/* Module 14 @ 0x035E (size 9999) */
void plan_ai_colony_turn(int16_t colony_index_arg) {
    int16_t special_location;
    int16_t slot_04;
    int16_t slot_06;
    int16_t slot_08;
    int16_t slot_0A;
    int16_t slot_0C;
    int16_t slot_0E;
    int16_t tile_x;
    int16_t slot_12;
    int16_t stock_threshold_met;
    int16_t profession;
    int16_t slot_18;
    int16_t slot_1A;
    int16_t stock_shortage;
    int16_t candidate_count;
    int16_t nearby_threats;
    int16_t slot_22;
    int16_t slot_24;
    int16_t tile_y;
    int16_t colony_priority;
    int16_t slot_2A;
    int16_t slot_2C;
    int16_t selected_worker;
    int16_t workers_reassigned;
    int16_t candidate_occupation;
    int16_t storage_limit;
    int16_t profession_counts[25];
    int16_t slot_68;
    int16_t colony_index;
    int16_t slot_6C;
    int16_t tier_index;
    int16_t random_candidate;
    int16_t slot_72;
    int16_t slot_74;
    int16_t slot_76;
    int16_t slot_78;
    int16_t loyalist_count;
    int16_t needs_food;
    int16_t low_population;
    int16_t slot_80;
    int16_t slot_82;
    int16_t slot_84;
    int16_t slot_86;
    int16_t preferred_profession;
    int16_t slot_8A;
    int16_t slot_8C;
    int16_t slot_8E;
    int16_t slot_90;
    int16_t slot_92;
    int16_t slot_94;
    int16_t threat_score;
    int16_t weighted_threat;
    int16_t slot_9A;
    int16_t slot_9C;
    int16_t needs_population;
    int16_t target_population;
    int16_t scan_dx;
    int16_t colony_x;
    int16_t slot_A6;
    int16_t slot_A8;
    int16_t worker_index;
    int16_t colony_y;
    int16_t rebel_percent;
    int16_t slot_B0;
    int16_t occupation_counts[25];
    int16_t slot_E4;
    int16_t nearby_route;
    int16_t slot_E8;
    int16_t trained_worker_count;
    int16_t occupation;
    int16_t worker_professions[32];
    int16_t scan_dy;
    int16_t slot_130;
    int16_t slot_132;
    int16_t slot_134;
    int16_t slot_136;
    int16_t slot_138;
    int16_t unit_departed;
    int16_t unit_index;
    int16_t slot_13E;
    int16_t slot_140;
    int16_t slot_142;
    int16_t production_available[19];
    int16_t slot_16A;
    int16_t slot_16C;
    int16_t worker_assigned[32];
    int16_t colony_nation;
    int16_t slot_1B0;
    int16_t slot_1B2;
    int16_t relation_value;
    int16_t slot_1B6;
    int16_t slot_1B8;
    int16_t slot_1BA;
    int16_t slot_1BC;
    int16_t worker_count;
    int16_t construction_group;

    slot_22 = 0;
    slot_8A = 0;
    slot_80 = 0;
    slot_90 = 0;
    select_colony((uint8_t)colony_index_arg);

    if (current_colony->x == 46 && current_colony->y == 20) {
        special_location = 1;
    } else {
        special_location = 0;
    }

    crt_memset_and_labs((uint8_t *)&ovl14_current_colony_ai->aux_flags_8a, 0, 2);
    update_colony_tile_owners();
    init_colony_state_full();
    storage_limit = get_difficulty_multiplier();
    tier_index = get_max_production_tier();
    target_population = (int16_t)colony_work_slot_count_by_tier[tier_index];

    if (ovl14_current_colony_ai->dispatch_counter < 127) {
        ++ovl14_current_colony_ai->dispatch_counter;
    }
    if (ovl14_current_colony_ai->planning_counter < 127) {
        ++ovl14_current_colony_ai->planning_counter;
    }

    stock_threshold_met = (current_colony->stock[14] >= 20) ? 1 : 0;
    colony_x = (int16_t)current_colony->x;
    colony_y = (int16_t)current_colony->y;
    colony_nation = (int16_t)current_colony->nation;
    colony_index = find_colony_at_tile((uint8_t)colony_x, (uint8_t)colony_y);
    colony_priority = (int16_t)ovl14_region_priority_by_nation[colony_nation][colony_index];

    slot_74 = 0;
    weighted_threat = 0;
    nearby_threats = 0;

    rebel_percent = calc_colony_rebel_percent();
    loyalist_count = (int16_t)((((int16_t)((int8_t)current_colony->population) * (100 - rebel_percent)) + 50) / 100);
    if (((uint8_t)game_options & 1) != 0) {
        loyalist_count = 0;
    }

    nearby_route = ovl14_trade_overlay_update_tile_display(colony_x, colony_y, -1, colony_index);
    slot_B0 = nearest_colony_distance;
    if (nearby_route >= 0) {
        relation_value = (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)colony_nation);
    }

    /* Scan 11x11 neighborhood around the colony for military threats. */
    for (scan_dy = -5; scan_dy <= 5; ++scan_dy) {
        for (scan_dx = -5; scan_dx <= 5; ++scan_dx) {
            tile_y = scan_dy + colony_y;
            tile_x = scan_dx + colony_x;
            if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) == 0) {
                continue;
            }
            unit_index = find_or_report_unit_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
            if (unit_index < 0) {
                continue;
            }
            if ((Unit[unit_index].owner & 0x0F) == (uint8_t)colony_nation) {
                continue;
            }
            while (unit_index >= 0) {
                uint8_t u_type;
                uint8_t u_owner;
                threat_score = calc_unit_firepower((uint8_t)unit_index, 1);
                u_type = Unit[unit_index].type;
                if (u_type >= 13 && u_type <= 18) {
                    unit_index = get_unit_next_link((uint8_t)unit_index);
                    continue;
                }
                u_owner = (uint8_t)(Unit[unit_index].owner & 0x0F);
                if (u_owner < 4) {
                    if (threat_score <= 1) {
                        threat_score = 0;
                    }
                    if (ovl14_players[u_owner].ai_control == 0) {
                        threat_score += (threat_score >> 1);
                    }
                    if (threat_score != 0) {
                        int16_t abs_dx = (scan_dx > 0) ? scan_dx : (int16_t)(-scan_dx);
                        int16_t abs_dy = (scan_dy > 0) ? scan_dy : (int16_t)(-scan_dy);
                        if (abs_dx <= 1 && abs_dy <= 1) {
                            ++nearby_threats;
                        }
                    }
                } else {
                    int16_t tribe_idx = (int16_t)(u_owner - 4);
                    relation_value = (int16_t)get_2d_table_word((uint8_t)tribe_idx, (uint8_t)colony_nation);
                    if (relation_value < 25) {
                        threat_score = 0;
                    }
                    if (ovl14_tribe_attitude_table[(int8_t)Unit[unit_index].colony_id][colony_nation] < 128) {
                        threat_score = 0;
                    }
                }
                if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) {
                    threat_score >>= 1;
                }
                {
                    int16_t dist_w = (int16_t)(-(weighted_distance_components((uint8_t)scan_dx, (uint8_t)scan_dy) - 8));
                    threat_score = (int16_t)((dist_w * threat_score) >> 3);
                    weighted_threat += threat_score;
                }
                unit_index = get_unit_next_link((uint8_t)unit_index);
            }
        }
    }

    slot_1A = (weighted_threat <= 16) ? weighted_threat : 16;
    {
        int16_t fort_divisor = count_colony_flag_chain(0) + 1;
        weighted_threat = (int16_t)(weighted_threat / fort_divisor);
        if (weighted_threat < slot_1A) {
            weighted_threat = slot_1A;
        }
    }

    {
        int16_t threat_tier = (int16_t)(weighted_threat >> 3);
        int16_t total_pop = (int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count;
        int16_t max_garrison = (int16_t)(total_pop >> 1);
        int16_t min_garrison = (int16_t)((total_pop - 1) / 2);
        int16_t garrison;
        ovl14_current_colony_ai->state_byte_1e = (uint8_t)threat_tier;
        garrison = (min_garrison >= threat_tier) ? min_garrison : threat_tier;
        if (garrison > max_garrison) {
            garrison = max_garrison;
        }
        slot_74 = garrison;
        if (((uint8_t)game_options & 1) != 0) {
            slot_74 = garrison + 1;
        }
    }

    if (nearby_threats != 0) {
        if ((int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count > 1) {
            if (slot_74 < 1) {
                slot_74 = 1;
            }
        }
    }
    ovl14_current_colony_ai->state_byte_8e = (uint8_t)slot_74;

    /* Count existing garrison units stationed on the colony tile. */
    unit_index = find_or_report_unit_at_tile((uint8_t)colony_x, (uint8_t)colony_y);
    while (unit_index >= 0) {
        uint8_t u_type = Unit[unit_index].type;
        if (u_type < 13 || u_type > 18) {
            if ((int8_t)Unit[unit_index].colony_id < 0) {
                Unit[unit_index].colony_id = (uint8_t)current_colony_flag_id;
            }
            if (ovl14_unit_types[u_type].combat_power > 1 && slot_74 != 0) {
                --slot_74;
            }
        }
        unit_index = get_unit_next_link((uint8_t)unit_index);
    }

    /* Count all field military units belonging to this colony. */
    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        uint8_t u_type;
        if ((Unit[unit_index].owner & 0x0F) != (uint8_t)colony_nation) {
            continue;
        }
        if (Unit[unit_index].colony_id != (uint8_t)current_colony_flag_id) {
            continue;
        }
        u_type = Unit[unit_index].type;
        if (u_type >= 13 && u_type <= 18) {
            continue;
        }
        if (ovl14_unit_types[u_type].combat_power > 1) {
            ++slot_80;
        }
    }
    slot_80 += (int16_t)(slot_74 - (int8_t)ovl14_current_colony_ai->state_byte_8e);

    /* Survey workable surrounding tiles for terrain/improvement needs. */
    slot_142 = 0;
    slot_140 = 0;
    slot_18 = 0;
    slot_1B8 = 0;
    slot_A8 = 0;
    slot_132 = 0;
    slot_6C = 0;
    slot_0C = 0;
    slot_0A = 0;
    slot_24 = 0;
    slot_13E = 0;

    for (worker_index = 0; worker_index < target_population; ++worker_index) {
        colony_y = (int16_t)colony_y_coords[worker_index] + (int16_t)current_colony->y;
        colony_x = (int16_t)colony_x_coords[worker_index] + (int16_t)current_colony->x;
        if (check_bounds_2d((uint8_t)colony_x, (uint8_t)colony_y) == 0) {
            ++slot_140;
            ++slot_142;
            continue;
        }
        slot_E8 = get_terrain_type_ex((uint8_t)colony_x, (uint8_t)colony_y);
        if (slot_E8 == 25 || slot_E8 == 26) {
            ++slot_142;
            ++slot_18;
            ++slot_140;
            ++slot_0C;
        }
        if ((slot_E8 >= 8 && slot_E8 < 16) || (slot_E8 >= 16 && slot_E8 < 24)) {
            ++slot_132;
            ++slot_142;
            if (ovl14_terrain_records[slot_E8 & 7].food_yield >= 3) {
                ++slot_0A;
            }
        } else if (ovl14_terrain_records[slot_E8].food_yield >= 3) {
            ++slot_0C;
        } else if (ovl14_terrain_records[slot_E8].food_yield < 2) {
            ++slot_142;
        }

        slot_84 = (int16_t)(screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 0x0A);
        if (current_colony->tiles[worker_index] >= 0) {
            ++slot_1B8;
            if (slot_84 == 0) {
                ++slot_6C;
            }
            if (slot_84 != 0) {
                ++slot_A8;
            }
            if (slot_E8 <= 7) {
                if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 64) != 0) {
                    ++slot_24;
                } else {
                    ++slot_13E;
                }
            }
        }
    }

    if (get_colony_flag_bit_cur(6) != 0) {
        slot_140 = 0;
    }

    ovl14_current_colony_ai->status_flags_1b &= 7;
    if ((current_colony->production_bonus_flags & 16) != 0 && current_colony->population < 32) {
        ovl14_current_colony_ai->status_flags_1b |= 16;
        current_colony->production_bonus_flags &= 239;
    }
    if (slot_74 > 0) {
        ovl14_current_colony_ai->status_flags_1b |= 64;
    }

    /* Evaluate military/expansion posture for the colony's region. */
    {
        int16_t total_pop = (int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count;
        int16_t scaled_pop = (int16_t)((total_pop * 3) >> 1);
        int16_t profile = (int16_t)ovl14_nation_ai_profile[colony_nation][2];
        slot_82 = (int16_t)(scaled_pop - profile - ((int16_t)turn >> 7));
        slot_1BA = profile + 5;
        if (slot_74 != 0) {
            ++slot_1BA;
        }
        if (colony_priority == 4) {
            --slot_1BA;
        }
        if (colony_priority == 0) {
            slot_82 += 2;
        }
        if (colony_priority == 3) {
            ++slot_82;
        }
        slot_72 = (int16_t)(slot_82 / slot_1BA);
    }

    if (ovl14_region_flags[colony_index] == 0 && colony_priority != 0) {
        slot_72 = 0;
    }
    if ((ovl14_region_flags[colony_index] & 1) != 0) {
        if ((ovl14_region_flags[colony_index] & 6) != 0 && colony_nation != 2) {
            if (slot_72 > 1) {
                slot_72 = 1;
            }
        } else if (ovl14_region_military_by_nation[colony_nation][colony_index] >= 2) {
            slot_82 = (int16_t)(ovl14_nation_war_capacity[colony_nation] << 1);
            if (colony_nation == 2) {
                slot_82 <<= 1;
            }
            slot_9A = (int16_t)((uint16_t)ovl14_region_military_by_nation[colony_nation][colony_index] << 2);
            if (colony_nation == 2) {
                slot_9A <<= 1;
            }
            if ((int16_t)ovl14_tribe_strength[current_colony_id] <= slot_82
                && (int16_t)ovl14_tribe_region_presence[current_colony_id][colony_index] < slot_9A) {
                int16_t rel = (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)colony_nation);
                if (rel > 25 || colony_nation == 2) {
                    colony_flag_or_set((uint8_t)colony_nation, (uint8_t)current_colony_id_plus4, 2);
                }
            }
        }
    }

    if (slot_72 > slot_80) {
        ovl14_current_colony_ai->status_flags_1b |= 8;
    }
    if (slot_72 + (slot_72 > 1 ? 1 : 0) < slot_80) {
        ovl14_current_colony_ai->status_flags_1b |= 4;
    }
    if ((target_population - 1) <= slot_142 && slot_132 > 1) {
        ovl14_current_colony_ai->status_flags_1b |= 160;
    }
    if ((((int16_t)((int8_t)current_colony->population) + 3) >> 2) > slot_0C && slot_0A != 0 && slot_132 > 1) {
        ovl14_current_colony_ai->status_flags_1b |= 160;
    }
    if (slot_6C != 0 || slot_13E != 0) {
        ovl14_current_colony_ai->status_flags_1b |= 128;
    }

    slot_0E = ovl_13_thunk_2494((int16_t)current_colony->nation);
    if ((int8_t)current_colony->population < 32) {
        int16_t step = get_tier_step_size();
        if ((int8_t)((uint8_t)step + (uint8_t)(tier_index << 1)) > current_colony->population
            && ((int16_t)((int8_t)current_colony->population) - (tier_index << 1)) < (target_population - slot_140)) {
            ovl14_current_colony_ai->status_flags_1b |= 0x10;
        }
    }

    crt_memset_and_labs((uint8_t *)profession_counts, 0, 50);
    crt_memset_and_labs((uint8_t *)occupation_counts, 0, 50);
    for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
        profession = get_player_field_40((uint8_t)worker_index);
        if (unit_type_check_c((uint8_t)profession) == 0) {
            profession = 19;
        }
        ++profession_counts[profession];
    }

    /* Pull outdoor units into colony workforce if colony wants population. */
    colony_census();
    if (census_alive_count != 0 && (ovl14_current_colony_ai->status_flags_1b & 16) != 0) {
        do {
            workers_reassigned = 0;
            worker_index = (int16_t)((int8_t)current_colony->population);
            while (workers_reassigned == 0
                   && ((int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count) > worker_index
                   && current_colony->population < 32) {
                occupation = get_colony_status_at_rank((uint8_t)worker_index);
                profession = get_player_field_40((uint8_t)worker_index);
                if (occupation == 21 || occupation == 23) {
                    int16_t pull_in = 0;
                    if (slot_74 < 0 && (ovl14_current_colony_ai->status_flags_1b & 8) == 0) {
                        pull_in = 1;
                    } else if (unit_type_check_c((uint8_t)profession) != 0
                               && profession != 21
                               && (profession_counts[19] != 0 || profession_counts[21] != 0)) {
                        pull_in = 1;
                    } else if ((ovl14_current_colony_ai->status_flags_1b & 4) != 0) {
                        pull_in = 1;
                    }
                    if (pull_in != 0) {
                        assign_colonist_to_slot((uint8_t)worker_index, 18);
                        ++slot_74;
                        workers_reassigned = 1;
                        ovl14_current_colony_ai->status_flags_1b &= 251;
                        if (profession_counts[21] != 0) {
                            --profession_counts[21];
                        } else if (profession_counts[19] != 0) {
                            --profession_counts[19];
                        }
                    }
                }
                if (occupation == 20) {
                    if (((ovl14_current_colony_ai->status_flags_1b & 128) != 0 && stock_threshold_met == 0)
                        || colony_priority == 0) {
                        assign_colonist_to_slot((uint8_t)worker_index, 18);
                        stock_threshold_met = 1;
                        workers_reassigned = 1;
                    }
                }
                if (occupation == 22) {
                    if (colony_priority == 0 || current_colony->stock[8] < 52) {
                        assign_colonist_to_slot((uint8_t)worker_index, 18);
                        workers_reassigned = 1;
                    }
                }
                if (occupation == 19) {
                    assign_colonist_to_slot((uint8_t)worker_index, 18);
                    workers_reassigned = 1;
                }
                ++worker_index;
            }
        } while (workers_reassigned != 0);
    }

    /* Detach a colonist as scout, pioneer, soldier, or dragoon if warranted. */
    if ((int8_t)current_colony->population > 1) {
        slot_8C = 19;
        slot_134 = 0;
        if (current_colony->stock[8] >= 102
            && ((int8_t)current_colony->population >= 10
                || (int8_t)get_tier_step_size() <= (int8_t)current_colony->population)
            && (ovl14_current_colony_ai->status_flags_1b & 16) == 0) {
            slot_8C = 22;
            slot_134 = 1;
        }
        if (colony_priority == 0
            && (int8_t)current_colony->population > 10
            && random_in_range(0, 3) == 0
            && (ovl14_current_colony_ai->status_flags_1b & 16) == 0) {
            slot_8E = 1;
        } else {
            slot_8E = 0;
        }
        if (slot_8E != 0
            && ovl14_nation_unit_counts[colony_nation][2] == 0
            && slot_0E != 0
            && current_colony->stock[14] >= 20) {
            slot_8C = 20;
            slot_134 = 1;
        }
        if ((ovl14_current_colony_ai->status_flags_1b & 72) != 0 || slot_8E != 0) {
            if (current_colony->stock[15] >= 50) {
                slot_8C = 21;
                if (current_colony->stock[8] >= 52) {
                    slot_8C = 23;
                }
                slot_134 = 1;
            }
        }
        if (slot_134 != 0) {
            slot_1B2 = (slot_8C == 23) ? 21 : slot_8C;
            slot_16C = -1;
            candidate_occupation = -1;
            for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
                slot_142 = 0;
                profession = get_player_field_40((uint8_t)worker_index);
                if (profession == slot_1B2) {
                    slot_142 = 4;
                } else if (unit_type_check_c((uint8_t)profession) == 0) {
                    ++slot_142;
                } else if (slot_1B2 == 21 && (ovl14_current_colony_ai->status_flags_1b & 64) == 0) {
                    slot_142 = -99;
                }
                if (profession == 25) {
                    ++slot_142;
                }
                if (profession == 26) {
                    slot_142 += 2;
                }
                if (profession == 27) {
                    continue;
                }
                if (slot_142 >= slot_16C) {
                    slot_16C = slot_142;
                    candidate_occupation = worker_index;
                }
            }
            if (candidate_occupation >= 0) {
                if (unit_type_check_c((uint8_t)profession) != 0 && slot_1B2 != profession) {
                    set_player_field_40((uint8_t)candidate_occupation, 28);
                }
                assign_colonist_to_slot((uint8_t)candidate_occupation, (uint8_t)slot_8C);
            }
        }
    }

    /* Select colony cargo import priorities (muskets, trade goods, horses, tools). */
    colony_census();
    {
        int16_t musket_target = (int16_t)((int16_t)(ovl14_nation_ai_profile[colony_nation][0] + 2) * 50);
        select_colony_import(15, (musket_target > current_colony->stock[15]) ? 1 : 0);
    }
    slot_94 = (ovl14_current_colony_ai->import_cargo == 15) ? 1 : 0;

    if (current_colony->stock[13] < 100
        && ovl14_market_prices[colony_nation][13] <= 3
        && (current_colony->production_bonus_flags & 32) != 0) {
        worker_count = 1;
    } else {
        worker_count = 0;
    }
    select_colony_import(13, worker_count);
    select_colony_import(8, (current_colony->stock[8] < 50) ? 1 : 0);

    if (stock_threshold_met == 0 && (ovl14_current_colony_ai->status_flags_1b & 128) != 0) {
        slot_1BC = 1;
    } else {
        slot_1BC = 0;
    }
    select_colony_import(14, slot_1BC);

    if ((slot_74 > 0 && current_colony->stock[15] < 50)
        || (ovl14_current_colony_ai->state_byte_8e == 1 && current_colony->stock[15] < 50 && ovl14_current_colony_ai->import_cargo != 14)
        || ((ovl14_current_colony_ai->status_flags_1b & 8) != 0 && current_colony->stock[15] < 50 && ovl14_current_colony_ai->import_cargo != 14)
        || (slot_94 != 0 && ovl14_current_colony_ai->import_cargo == 15)) {
        construction_group = 1;
    } else {
        construction_group = 0;
    }
    select_colony_import(15, construction_group);

    if (slot_74 == 0 && current_colony->stock[15] >= 200 && ovl14_current_nation->overflow_batches < 20) {
        ++ovl14_current_nation->overflow_batches;
        current_colony->stock[15] -= 50;
    }

    /* Purchase tools if needed and dispatch pioneer work (roads / plowing / clearing). */
    tile_bonus_cache_valid = 0;
    build_tile_bonus_cache();
    if (((ovl14_current_colony_ai->status_flags_1b & 128) != 0 || ((int16_t)turn % 10) == 0)
        && stock_threshold_met == 0) {
        int16_t cost = (int16_t)(20U * (uint16_t)ovl14_market_prices[current_colony->nation][14]);
        slot_A6 = cost;
        if (ovl14_current_nation->gold >= (int32_t)cost) {
            ovl14_current_nation->gold -= (int32_t)cost;
            ovl_04_thunk_1C14(14, 20);
            current_colony->stock[14] += 20;
            stock_threshold_met = 1;
        }
    }

    unit_departed = 0;
    if (stock_threshold_met != 0 && ((int16_t)turn % 7) == 0) {
        if (try_dispatch_colony_unit() != 0) {
            int16_t spent = (current_colony->stock[14] <= 20) ? current_colony->stock[14] : 20;
            current_colony->stock[14] -= spent;
            ovl14_current_colony_ai->dispatch_counter = 0;
            unit_departed = 1;
        }
    }

    if ((ovl14_current_colony_ai->status_flags_1b & 128) != 0
        && stock_threshold_met != 0
        && ((int16_t)turn % 7) != 0) {
        candidate_occupation = -1;
        slot_16C = -1;
        for (slot_78 = 0; slot_78 < target_population; ++slot_78) {
            int16_t dx = (int16_t)colony_x_coords[slot_78];
            int16_t dy = (int16_t)colony_y_coords[slot_78];
            colony_y = dy + (int16_t)current_colony->y;
            colony_x = dx + (int16_t)current_colony->x;
            tile_x = dx + 2;
            tile_y = dy + 2;
            if (check_bounds_2d((uint8_t)colony_x, (uint8_t)colony_y) == 0) {
                continue;
            }
            if (check_tile_is_ocean((uint8_t)colony_x, (uint8_t)colony_y) != 0) {
                continue;
            }
            if (tile_bonus_cache[tile_x * 5 + tile_y] != 0) {
                continue;
            }
            slot_E8 = get_terrain_type_ex((uint8_t)colony_x, (uint8_t)colony_y);
            slot_9C = get_tile_resource_type((uint8_t)colony_x, (uint8_t)colony_y);
            slot_130 = (int16_t)ovl14_terrain_records[slot_E8].base_score;
            if (slot_9C != -1) {
                slot_130 = (int16_t)ovl14_resource_bonus_score[slot_9C];
            }
            if ((ovl14_current_colony_ai->status_flags_1b & 32) != 0 && slot_E8 >= 8 && slot_E8 < 24) {
                slot_130 <<= 1;
            } else {
                if (current_colony->tiles[slot_78] >= 0) {
                    occupation = get_colony_status_at_rank((uint8_t)current_colony->tiles[slot_78]);
                    if (occupation < 4) {
                        if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 64) == 0) {
                            slot_130 <<= 1;
                        }
                    } else {
                        if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 10) == 0) {
                            slot_130 <<= 1;
                        }
                    }
                }
                if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 10) != 0
                    && (screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 64) != 0) {
                    continue;
                }
            }
            slot_04 = (int16_t)tile_owner_grid_a[tile_x * 5 + tile_y];
            if (slot_04 >= 0) {
                relation_value = (int16_t)(4 - (int16_t)get_2d_table_word((uint8_t)slot_04, (uint8_t)colony_nation));
                if (slot_9C != -1) {
                    relation_value <<= 1;
                }
                if ((ovl14_region_flags[colony_index] & 1) != 0
                    && (current_colony->production_bonus_flags & 32) == 0) {
                    if ((ovl14_current_colony_ai->status_flags_1b & 32) == 0) {
                        continue;
                    }
                    relation_value <<= 1;
                }
                if (ovl14_current_nation->gold < 2000) {
                    slot_130 -= (relation_value << 1);
                } else {
                    slot_130 -= (relation_value >> 1);
                }
            }
            if (slot_130 > slot_16C) {
                slot_16C = slot_130;
                candidate_occupation = slot_78;
            }
        }

        if (candidate_occupation >= 0) {
            colony_x = (int16_t)colony_x_coords[candidate_occupation] + (int16_t)current_colony->x;
            colony_y = (int16_t)colony_y_coords[candidate_occupation] + (int16_t)current_colony->y;
            slot_06 = 1;
            for (slot_78 = 0; slot_78 < 8; ++slot_78) {
                tile_y = (int16_t)y_offsets[slot_78] + colony_y;
                tile_x = (int16_t)x_offsets[slot_78] + colony_x;
                colony_nation = check_tile_has_tribe((uint8_t)tile_x, (uint8_t)tile_y);
                if (colony_nation >= 0 && colony_nation < 4 && ovl14_players[colony_nation].ai_control == 0) {
                    slot_06 = 0;
                }
            }
            if (check_tile_has_tribe((uint8_t)colony_x, (uint8_t)colony_y) == (int16_t)current_colony->nation) {
                slot_06 = 1;
            }
            if (slot_06 != 0) {
                slot_E8 = get_terrain_type_ex((uint8_t)colony_x, (uint8_t)colony_y);
                slot_142 = (int16_t)ovl14_terrain_records[slot_E8].dispatch_cost + 2;
                if (((slot_E8 >= 8 && slot_E8 < 16) || (slot_E8 >= 16 && slot_E8 < 24))
                    && (ovl14_current_colony_ai->status_flags_1b & 32) != 0) {
                    slot_2C = 1;
                } else {
                    slot_2C = 0;
                }
                if (slot_2C != 0) {
                    slot_142 += 2;
                }
                if (ovl14_current_colony_ai->dispatch_counter >= (int8_t)slot_142) {
                    unit_index = ovl_07_thunk_1A20(ovl14_dispatch_unit_type, colony_x, colony_y, current_colony->nation, 0);
                    Unit[unit_index].aux_16 = 99;
                    if (slot_2C != 0) {
                        ovl_08_thunk_11C2(unit_index);
                        unit_departed = 1;
                    } else {
                        occupation = -1;
                        if (current_colony->tiles[candidate_occupation] >= 0) {
                            occupation = get_colony_status_at_rank((uint8_t)current_colony->tiles[candidate_occupation]);
                        }
                        if (occupation >= 0 && occupation < 4 && (screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 64) == 0) {
                            ovl_08_thunk_11C2(unit_index);
                            unit_departed = 1;
                        } else if (occupation >= 4 && (screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 10) == 0) {
                            ovl_08_thunk_1216(unit_index);
                            unit_departed = 1;
                        } else if (slot_E8 >= 2 && slot_E8 <= 7) {
                            if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 64) == 0) {
                                ovl_08_thunk_11C2(unit_index);
                                unit_departed = 1;
                            }
                        } else if ((screen_read_b((uint8_t)colony_x, (uint8_t)colony_y) & 10) == 0) {
                            ovl_08_thunk_1216(unit_index);
                            unit_departed = 1;
                        }
                    }
                    ovl_07_thunk_1A06();
                    if (unit_departed != 0) {
                        int16_t spent = (current_colony->stock[14] <= 20) ? current_colony->stock[14] : 20;
                        current_colony->stock[14] -= spent;
                        ovl14_current_colony_ai->dispatch_counter = 0;
                    }
                }
            }
        }
    }

    /* Reset worker assignments and plan full colony labor allocation. */
    for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
        worker_professions[worker_index] = get_player_field_40((uint8_t)worker_index);
        worker_assigned[worker_index] = 0;
        set_state_nibble((uint8_t)worker_index, 0);
        assign_colonist_to_slot((uint8_t)worker_index, 18);
    }
    for (worker_index = 0; worker_index < 20; ++worker_index) {
        current_colony->tiles[worker_index] = -1;
    }
    for (worker_index = 0; worker_index < 19; ++worker_index) {
        production_available[worker_index] = check_can_produce((enum WorkerAssignment)worker_index);
    }
    crt_memset_and_labs((uint8_t *)current_colony->tiles, -1, 20);
    calc_ai_colony_resource_plan();

    low_population = ((int16_t)((int8_t)current_colony->population) < (target_population << 1)) ? 1 : 0;
    stock_shortage = (current_colony->stock[8] > 1 && current_colony->stock[8] < storage_limit) ? 1 : 0;
    needs_food = (low_population != 0 || stock_shortage != 0) ? 1 : 0;

    /* Phase 1: Assign food producers (farmers / fishermen) if needed. */
    if (needs_food != 0 || current_colony->stock[0] < 75) {
        for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
            if (low_population == 0 && prod_delta_table[0] > cap_table[0] && stock_shortage == 0) {
                break;
            }
            if (worker_assigned[worker_index] != 0) {
                continue;
            }
            if (worker_professions[worker_index] != 0) {
                if (worker_professions[worker_index] != 8 || get_colony_flag_bit_cur(6) == 0) {
                    continue;
                }
            }
            if (reassign_colony_tiles((uint8_t)worker_index, (uint8_t)worker_professions[worker_index]) != 0) {
                continue;
            }
            if (worker_assignment_best_yield >= 3) {
                worker_assigned[worker_index] = 1;
                calc_ai_colony_resource_plan();
            } else {
                clear_tile_for_cargo((uint8_t)worker_index);
                assign_colonist_to_slot((uint8_t)worker_index, 18);
                goto loc_17A9;
            }
        }

        for (slot_E4 = 0; slot_E4 < 2; ++slot_E4) {
            for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
                if ((overflow_table[0] == 0 || current_colony->stock[0] > (overflow_table[0] << 4))
                    && needs_food == 0) {
                    break;
                }
                if (worker_assigned[worker_index] != 0) {
                    continue;
                }
                slot_82 = (current_colony->stock[0] > (overflow_table[0] << 4)) ? 1 : 0;
                if (unit_type_check_c((uint8_t)worker_professions[worker_index]) != 0) {
                    if (slot_82 != 0 || slot_E4 == 0) {
                        continue;
                    }
                }
                if (slot_82 != 0 && slot_E4 == 0 && worker_professions[worker_index] != 27) {
                    continue;
                }
                if (reassign_colony_tiles((uint8_t)worker_index, (uint8_t)(int8_t)-1) != 0) {
                    continue;
                }
                if (worker_assignment_best_yield < 3 || (slot_82 != 0 && worker_assignment_best_yield < 5)) {
                    clear_tile_for_cargo((uint8_t)worker_index);
                    assign_colonist_to_slot((uint8_t)worker_index, 18);
                    goto loc_17A9;
                }
                worker_assigned[worker_index] = 1;
                calc_ai_colony_resource_plan();
            }
        }
    }

loc_17A9:
    /* Phase 2: Try to assign a high-value bonus tile worker if space permits. */
    ovl14_ai_colony_active_flag = 1;
    if ((slot_140 == 0 || (target_population - slot_140) > (int16_t)((int8_t)current_colony->population))
        && (int8_t)get_tier_step_size() > (int8_t)current_colony->population) {
        slot_16C = -1;
        candidate_occupation = -1;
        for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
            if (worker_assigned[worker_index] != 0) {
                continue;
            }
            if (reassign_colony_tiles((uint8_t)worker_index, (uint8_t)(int8_t)-2) != 0) {
                continue;
            }
            worker_assignment_best_score <<= 2;
            if (unit_type_check_c((uint8_t)worker_professions[worker_index]) == 0) {
                ++worker_assignment_best_score;
            }
            if (worker_professions[worker_index] == ovl14_best_assignment_profession) {
                worker_assignment_best_score += 2;
            }
            if (worker_assignment_best_score > slot_16C && worker_assignment_best_yield >= 2) {
                slot_16C = worker_assignment_best_score;
                candidate_occupation = worker_index;
            }
        }
        if (candidate_occupation >= 0
            && reassign_colony_tiles((uint8_t)candidate_occupation, (uint8_t)(int8_t)-1) == 0) {
            worker_assigned[candidate_occupation] = 1;
            calc_ai_colony_resource_plan();
            if (get_colony_status_at_rank((uint8_t)candidate_occupation) == 5) {
                slot_8A = 1;
            }
        }
    }

    /* Phase 3: Ensure lumberjack and carpenter coverage if constructing. */
    slot_12 = 0;
    if ((ovl14_current_colony_ai->status_flags_1d & 128) == 0) {
        slot_12 = 1;
        if (slot_8A == 0 && current_colony->stock[5] < 10) {
            for (slot_E4 = 0; slot_E4 < 3; ++slot_E4) {
                for (worker_index = 0;
                     worker_index < (int16_t)((int8_t)current_colony->population) && prod_delta_table[5] == 0;
                     ++worker_index) {
                    if (worker_assigned[worker_index] != 0) {
                        continue;
                    }
                    if (slot_E4 == 0) {
                        if (worker_professions[worker_index] != 5) {
                            continue;
                        }
                    } else if (slot_E4 == 1) {
                        if (unit_type_check_c((uint8_t)worker_professions[worker_index]) != 0) {
                            continue;
                        }
                    }
                    if (reassign_colony_tiles((uint8_t)worker_index, 5) == 0) {
                        worker_assigned[worker_index] = 1;
                        slot_8A = 1;
                        calc_ai_colony_resource_plan();
                    }
                }
            }
        }

        if (slot_8A == 0 && current_colony->stock[5] < 2 && ((uint8_t)turn & 7) == 0) {
            current_colony->stock[5] += 100;
            if (ovl14_current_nation->gold >= 200) {
                ovl14_current_nation->gold -= 200;
            }
        }

        slot_68 = current_colony->stock[5] + prod_delta_table[5];
        if (slot_68 >= 2) {
            for (slot_E4 = 0; slot_E4 < 4; ++slot_E4) {
                for (worker_index = 0;
                     worker_index < (int16_t)((int8_t)current_colony->population) && prod_delta_table[16] == 0;
                     ++worker_index) {
                    if (worker_assigned[worker_index] != 0) {
                        continue;
                    }
                    if (slot_E4 == 0 && worker_professions[worker_index] != 13) {
                        continue;
                    }
                    if (slot_E4 == 1 && worker_professions[worker_index] != 28) {
                        continue;
                    }
                    if (slot_E4 == 2 && worker_professions[worker_index] != 25) {
                        continue;
                    }
                    if (worker_professions[worker_index] == 26 || worker_professions[worker_index] == 25) {
                        set_player_field_40((uint8_t)worker_index, 28);
                    }
                    if (unit_type_check_c((uint8_t)worker_professions[worker_index]) == 0
                        && profession_counts[13] == 0
                        && (int8_t)current_colony->population >= 6
                        && random_in_range(0, (uint8_t)(16 - difficulty)) == 0) {
                        set_player_field_40((uint8_t)worker_index, 13);
                    }
                    assign_colonist_to_slot((uint8_t)worker_index, 13);
                    ++occupation_counts[13];
                    worker_assigned[worker_index] = 1;
                    calc_ai_colony_resource_plan();
                }
            }
        }
    }

    /* Phase 4: Assign outdoor specialists to their matching resource tiles. */
    for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
        int16_t prof;
        if (worker_assigned[worker_index] != 0) {
            continue;
        }
        prof = worker_professions[worker_index];
        if (unit_type_check_c((uint8_t)prof) == 0 || prof >= 9) {
            continue;
        }
        if (prof == 0 || prof == 8) {
            continue;
        }
        if (prof == 5) {
            if (slot_12 == 0) {
                slot_12 = 1;
            } else if ((ovl14_current_colony_ai->status_flags_1b & 32) == 0 && unit_prod_table[5] == 0) {
                continue;
            }
        }
        if (current_colony->stock[prof] > storage_limit) {
            continue;
        }
        if (reassign_colony_tiles((uint8_t)worker_index, (uint8_t)prof) == 0) {
            worker_assigned[worker_index] = 1;
            calc_ai_colony_resource_plan();
        }
    }

    /* Phase 5: Assign indoor specialists (professions 9..18) to their buildings. */
    for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
        int16_t prof;
        if (worker_assigned[worker_index] != 0) {
            continue;
        }
        prof = worker_professions[worker_index];
        if (unit_type_check_c((uint8_t)prof) == 0 || prof < 9 || prof >= 19) {
            continue;
        }
        if (production_available[prof] == 0 || occupation_counts[prof] >= 3) {
            continue;
        }
        slot_86 = 0;
        switch (prof) {
            case 9:
            case 10:
            case 11:
            case 12:
            case 14:
            case 15:
                slot_82 = (int16_t)profession_cargo_map[prof];
                if (unit_prod_table[slot_82] == 0
                    && (current_colony->stock[slot_82] > 0 || prod_delta_table[slot_82] != 0)) {
                    slot_86 = 1;
                }
                break;
            case 13:
                if ((ovl14_current_colony_ai->status_flags_1d & 128) != 0 && profession_counts[13] > 1) {
                    worker_professions[worker_index] = 28;
                    set_player_field_40((uint8_t)worker_index, 28);
                    --profession_counts[13];
                    continue;
                }
                if (unit_prod_table[5] == 0 && (current_colony->stock[5] + prod_delta_table[5]) != 0) {
                    slot_86 = 1;
                }
                break;
            case 16:
                slot_86 = (((uint8_t)game_options & 1) == 0) ? 1 : 0;
                if (((uint8_t)game_options & 1) != 0) {
                    worker_professions[worker_index] = 28;
                    set_player_field_40((uint8_t)worker_index, 28);
                    --profession_counts[16];
                    continue;
                }
                break;
            case 17:
                slot_86 = (((uint8_t)game_options & 1) == 0) ? 1 : 0;
                break;
            default:
                break;
        }
        if (slot_86 != 0) {
            assign_colonist_to_slot((uint8_t)worker_index, (uint8_t)prof);
            ++occupation_counts[prof];
            worker_assigned[worker_index] = 1;
            calc_ai_colony_resource_plan();
        }
    }

    /* Phase 6: Assign remaining workers to highest-scoring indoor or outdoor job. */
    for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
        if (worker_assigned[worker_index] != 0) {
            continue;
        }
        reassign_colony_tiles((uint8_t)worker_index, (uint8_t)(int8_t)-2);
        slot_16C = 0;
        occupation = 13;
        for (slot_78 = 9; slot_78 < 19; ++slot_78) {
            if (production_available[slot_78] == 0 || slot_78 == 18 || occupation_counts[slot_78] >= 3) {
                continue;
            }
            assign_colonist_to_slot((uint8_t)worker_index, (uint8_t)slot_78);
            slot_138 = (int16_t)ovl14_assignment_input_cargo[slot_78];
            if (slot_78 == 15) {
                slot_138 = 14;
            }
            if (slot_78 == 13) {
                slot_138 = 5;
            }
            if (slot_138 >= 0) {
                int16_t stock_balance = current_colony->stock[slot_138] - cap_table[slot_138] + prod_delta_table[slot_138];
                slot_76 = stock_balance;
                if (stock_balance < 0) {
                    continue;
                }
                if (stock_balance == 0) {
                    ++slot_76;
                }
            }
            slot_142 = ovl14_calc_cargo_production_score(worker_index, &candidate_occupation);
            if (slot_142 > slot_76) {
                slot_142 = slot_76;
            }
            if (candidate_occupation < 16) {
                slot_1BA = (int16_t)ovl14_market_prices[current_colony->nation][candidate_occupation];
                if (candidate_occupation != 15 && candidate_occupation != 14) {
                    slot_1BA -= (int16_t)ovl14_market_prices[current_colony->nation][candidate_occupation - 8];
                }
                if (candidate_occupation == 14 || candidate_occupation == 15) {
                    slot_1BA += 4;
                    if ((int16_t)turn >= 50
                        && ovl14_nation_rebel_metric[display_lookup_primary_index] <= ovl14_nation_rebel_metric[colony_nation]) {
                        slot_1BA <<= 1;
                    }
                }
            } else {
                slot_1BA = 3;
                if (slot_78 == 17) {
                    slot_1BA = (int16_t)((count_colony_flag_chain(19) << 2) + loyalist_count + 7);
                    slot_1BA += (int16_t)((uint16_t)ovl14_current_colony_ai->school_tier << 2);
                    if (loyalist_count >= 10) {
                        slot_1BA <<= 1;
                    }
                    if (get_nation_bit_flag(current_colony->nation, 15) != 0) {
                        slot_1BA <<= 1;
                    }
                    if ((int16_t)year < 1540) {
                        slot_1BA = 0;
                    }
                    if ((int16_t)year > 1600) {
                        slot_1BA <<= 1;
                    }
                    if ((int16_t)year > 1700) {
                        slot_1BA <<= 1;
                    }
                    if (((uint8_t)game_options & 1) != 0) {
                        slot_1BA = 0;
                    }
                    if ((int8_t)current_colony->population <= 3) {
                        slot_1BA >>= 1;
                    }
                    if ((int8_t)current_colony->population < 6) {
                        slot_1BA >>= 1;
                    }
                    if (ovl14_nation_rebel_metric[display_lookup_primary_index] < ovl14_nation_rebel_metric[colony_nation]) {
                        slot_1BA >>= 1;
                    }
                    if (ovl14_nation_rebel_metric[display_lookup_primary_index] > ovl14_nation_rebel_metric[colony_nation]) {
                        slot_1BA <<= 1;
                    }
                    if ((ovl14_current_nation->flags & 4) != 0) {
                        slot_1BA >>= 1;
                    }
                    slot_1BA -= prod_delta_table[candidate_occupation];
                    slot_1BA = ovl14_clamp_value(slot_1BA, 1, 100);
                }
                if (slot_78 == 13) {
                    slot_1BA = (int16_t)(5 - (int16_t)((uint16_t)prod_delta_table[candidate_occupation] / 3U));
                    if ((ovl14_current_colony_ai->status_flags_1d & 128) != 0) {
                        slot_1BA >>= 1;
                    }
                    if (slot_1BA < 1) {
                        slot_1BA = 1;
                    }
                }
                if (slot_78 == 16) {
                    int16_t decay = (int16_t)(((uint16_t)prod_delta_table[candidate_occupation] >> 1)
                                              + ((int16_t)turn / 100) - 6);
                    slot_1BA -= decay;
                    if (slot_1BA < 1) {
                        slot_1BA = 1;
                    }
                }
            }

            slot_142 = (int16_t)(((slot_142 << 3) + 5) * slot_1BA);
            if (slot_142 > slot_16C) {
                slot_16C = slot_142;
                occupation = slot_78;
            }
        }

        assign_colonist_to_slot((uint8_t)worker_index, 18);
        if (worker_assignment_best_score >= slot_16C) {
            reassign_colony_tiles((uint8_t)worker_index, (uint8_t)(int8_t)-1);
            if (worker_assignment_best_yield != 0) {
                calc_ai_colony_resource_plan();
                continue;
            }
            if (get_colony_flag_bit_cur(37) != 0
                && check_resource_over_limit(5) != 0
                && occupation_counts[16] < 3) {
                occupation = 16;
            } else {
                occupation = 13;
            }
        }
        assign_colonist_to_slot((uint8_t)worker_index, (uint8_t)occupation);
        ++occupation_counts[occupation];
        calc_ai_colony_resource_plan();
    }

    /* Phase 7: Choose colony construction target (buildings, artillery, ships, wagons). */
    slot_1B6 = count_colonists_by_occupation(0) + count_colonists_by_occupation(8);
    slot_08 = count_colonists_by_profession(0) + count_colonists_by_profession(8);
    ovl14_current_colony_ai->status_flags_1d &= 127;
    current_colony->building_in_production = 255;

    needs_population = 0;
    trained_worker_count = 0;
    slot_136 = 0;
    for (worker_index = 0;
         worker_index < (int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count;
         ++worker_index) {
        if (worker_index < (int16_t)((int8_t)current_colony->population)) {
            profession = worker_professions[worker_index];
        } else {
            profession = get_player_field_40((uint8_t)worker_index);
        }
        if (unit_type_check_c((uint8_t)profession) != 0) {
            int16_t cat_mod;
            ++trained_worker_count;
            cat_mod = (int16_t)(ovl14_profession_records[profession].teaching_category % 4);
            if (cat_mod > slot_136) {
                slot_136 = cat_mod;
            }
        }
    }

    if (((int8_t)current_colony->population >> 1) < slot_1B6 && slot_1B6 > 1) {
        needs_population = 1;
    }
    if (unit_prod_table[0] != 0) {
        needs_population = 1;
    }

    if ((target_population - slot_140) <= (int16_t)((int8_t)current_colony->population)
        || (slot_140 != 0 && needs_population != 0)) {
        if (choose_colony_construction(6) == 0) {
            needs_population = 0;
            goto loc_274B;
        }
    }
    if (choose_colony_construction(0) == 0) {
        goto loc_274B;
    }
    if (current_colony->stock[8] >= 2 && choose_colony_construction(17) == 0) {
        goto loc_274B;
    }
    if ((int8_t)current_colony->population < 4) {
        goto loc_2747;
    }

    slot_16A = (int16_t)(int8_t)((int8_t)current_colony->population / 6);
    if ((uint8_t)slot_16A > current_colony->storage_capacity_tier
        && current_colony->storage_capacity_tier < 1
        && choose_colony_construction(16) == 0) {
        goto loc_274B;
    }

    if ((int8_t)current_colony->population >= 6) {
        if ((ovl14_current_colony_ai->status_flags_1b & 3) != 0
            || ((int16_t)ovl14_nation_ship_metric[display_lookup_primary_index] - 2) > (int16_t)ovl14_nation_ship_metric[colony_nation]
            || (int8_t)current_colony->population >= 12) {
            if (choose_colony_construction(18) == 0) {
                goto loc_274B;
            }
        }
    }

    if ((current_colony->production_bonus_flags & 32) == 0
        && (int16_t)year < 1600
        && (ovl14_region_flags[colony_index] & 1) != 0
        && (int16_t)get_2d_table_word((uint8_t)current_colony_id, (uint8_t)colony_nation) < 50
        && nearby_threats == 0) {
        current_colony->building_in_production = encode_colony_order(12);
        goto loc_274B;
    }

    if (slot_136 >= 1
        && ((int16_t)((int8_t)current_colony->population) + trained_worker_count) >= 4
        && choose_colony_construction(12) == 0) {
        goto loc_274B;
    }

    if ((int8_t)current_colony->population < 6) {
        ovl14_current_colony_ai->status_flags_1d |= 128;
    }

    if (((int16_t)ovl14_market_prices[colony_nation][15] + (int16_t)(difficulty >> 1) >= 4
         || (int16_t)turn > 80)
        && (int8_t)current_colony->population >= 6
        && (current_colony->stock[14] >= 40 || prod_delta_table[14] != 0)) {
        if (choose_colony_construction(3) == 0) {
            goto loc_274B;
        }
    } else if (profession_counts[15] != 0 && choose_colony_construction(3) == 0) {
        goto loc_274B;
    }

    if (profession_counts[16] != 0 && choose_colony_construction(37) == 0) {
        goto loc_274B;
    }
    if (choose_colony_construction(36) == 0) {
        goto loc_274B;
    }
    if (choose_colony_construction(1) == 0) {
        goto loc_274B;
    }
    if (ovl14_market_prices[colony_nation][15] >= 4
        && (int8_t)current_colony->population >= 4
        && (current_colony->stock[6] >= 40 || prod_delta_table[6] != 0)
        && choose_colony_construction(40) == 0) {
        goto loc_274B;
    }
    if (current_colony->storage_capacity_tier < (uint8_t)slot_16A
        && choose_colony_construction(16) == 0) {
        goto loc_274B;
    }
    if ((uint16_t)prod_delta_table[18] >= 24 && choose_colony_construction(20) == 0) {
        goto loc_274B;
    }
    if ((uint16_t)prod_delta_table[18] >= 4 && choose_colony_construction(20) == 0) {
        goto loc_274B;
    }
    if (slot_136 >= 2
        && ((int16_t)((int8_t)current_colony->population) + trained_worker_count) >= 10
        && choose_colony_construction(13) == 0) {
        goto loc_274B;
    }
    if ((int8_t)current_colony->population < 8) {
        goto loc_2747;
    }
    if (slot_136 >= 3
        && ((int16_t)((int8_t)current_colony->population) + trained_worker_count) >= 16
        && choose_colony_construction(14) == 0) {
        goto loc_274B;
    }
    if (choose_colony_construction(37) == 0) {
        goto loc_274B;
    }
    if ((int8_t)current_colony->population >= 10 && choose_colony_construction(2) == 0) {
        goto loc_274B;
    }

    slot_2A = 0;
    for (worker_index = 5; worker_index >= 0; --worker_index) {
        if (count_colony_flag_chain(ovl14_production_groups[worker_index].building_flag) == 3) {
            slot_2A = 1;
        }
    }

    if (slot_2A != 0 && (current_colony->production_bonus_flags & 64) != 0) {
        if (choose_colony_construction(8) == 0) {
            goto loc_274B;
        }
        if (get_colony_flag_bit_cur(8) != 0) {
            int16_t ship_need = (int16_t)(ovl14_nation_military_score[colony_nation] >> 1)
                                + (int16_t)wagon_train_limit_by_nation[colony_nation];
            if (ship_need >= (int16_t)ovl14_nation_ship_target[colony_nation]) {
                current_colony->building_in_production = encode_colony_order(15);
                goto loc_274B;
            }
            if ((ovl14_nation_unit_counts[colony_nation][17] != 0 || ovl14_nation_ship_metric[colony_nation] == 0)
                && ovl14_nation_ship_metric[colony_nation] < 4) {
                current_colony->building_in_production = encode_colony_order(16);
                goto loc_274B;
            }
            if (ovl14_nation_unit_counts[colony_nation][17] < 1) {
                current_colony->building_in_production = encode_colony_order(17);
                goto loc_274B;
            }
        }
    }

    /* Count artillery stationed on the colony tile. */
    slot_90 = 0;
    unit_index = find_or_report_unit_at_tile((uint8_t)colony_x, (uint8_t)colony_y);
    while (unit_index >= 0) {
        if (Unit[unit_index].type == 11) {
            ++slot_90;
        }
        unit_index = get_unit_next_link((uint8_t)unit_index);
    }

    if (slot_2A != 0 && (slot_90 == 0 || slot_74 == 0)) {
        if (current_colony->stock[14] != 0 && choose_colony_construction(3) == 0) {
            goto loc_274B;
        }
        current_colony->building_in_production = encode_colony_order(11);
        goto loc_274B;
    }

    for (worker_index = 5; worker_index >= 0; --worker_index) {
        if (needs_production_workers(worker_index) != 0) {
            int16_t next_bldg = follow_chain_12stride(ovl14_production_groups[worker_index].building_flag);
            if (choose_colony_construction(next_bldg) == 0) {
                goto loc_274B;
            }
        }
    }

    if (choose_colony_construction(38) == 0) {
        goto loc_274B;
    }
    if (get_colony_flag_bit_cur(8) != 0) {
        uint8_t metric = ovl14_nation_ship_metric[colony_nation];
        uint8_t ship_cap = (metric < 8) ? metric : 8;
        if (ovl14_nation_unit_counts[colony_nation][15] < ship_cap) {
            current_colony->building_in_production = encode_colony_order(15);
            goto loc_274B;
        }
        if (metric < 8) {
            current_colony->building_in_production = encode_colony_order(17);
            goto loc_274B;
        }
    }

    if ((int8_t)current_colony->population < 10) {
        current_colony->production_bonus_flags |= 16;
    }
    if (slot_90 < 3) {
        if (choose_colony_construction(3) == 0) {
            goto loc_274B;
        }
        if (prod_delta_table[15] == 0) {
            current_colony->building_in_production = encode_colony_order(11);
            goto loc_274B;
        }
        if (choose_colony_construction(5) == 0) {
            goto loc_274B;
        }
        current_colony->building_in_production = encode_colony_order(11);
        goto loc_274B;
    }

    current_colony->building_in_production = 255;
loc_2747:
    ovl14_current_colony_ai->status_flags_1d |= 0x80;

loc_274B:
    /* Phase 8: Schoolhouse / College / University AI specialist training. */
    slot_92 = count_colony_flag_chain(12);
    slot_1B0 = (int16_t)((slot_92 + (slot_92 == 3 ? 1 : 0)) << 2);
    if (slot_92 != 0 && (int8_t)slot_1B0 <= ovl14_current_colony_ai->dispatch_counter) {
        preferred_profession = -1;
        if ((int8_t)current_colony->population < 10 && slot_08 <= slot_1B6) {
            if (count_colonists_by_profession(8) < slot_18) {
                preferred_profession = 8;
            } else {
                preferred_profession = 0;
            }
        }
        for (worker_index = 0; worker_index < 6; ++worker_index) {
            uint8_t grp_flag = ovl14_production_groups[worker_index].building_flag;
            int16_t needed_tier;
            construction_group = (int16_t)grp_flag;
            worker_count = count_colony_flag_chain(grp_flag);
            needed_tier = (grp_flag == 3) ? 1 : 2;
            if (needed_tier <= worker_count
                && prod_delta_table[ovl14_production_groups[worker_index].cargo] != 0
                && profession_counts[ovl14_production_groups[worker_index].profession] == 0) {
                preferred_profession = worker_index;
            }
        }
        candidate_count = 0;
        for (worker_index = 0;
             worker_index < (int16_t)((int8_t)current_colony->population) + (int16_t)census_alive_count;
             ++worker_index) {
            occupation = get_colony_status_at_rank((uint8_t)worker_index);
            profession = get_player_field_40((uint8_t)worker_index);
            if (unit_type_check_c((uint8_t)profession) != 0) {
                if (profession == occupation || occupation == 19) {
                    continue;
                }
            }
            if (profession == 27 || candidate_count >= 25) {
                continue;
            }
            profession_counts[candidate_count] = worker_index;
            ++candidate_count;
        }
        if (candidate_count != 0) {
            random_candidate = random_in_range(0, (uint8_t)(candidate_count - 1));
            selected_worker = profession_counts[random_candidate];
            if (preferred_profession >= 0) {
                occupation = preferred_profession;
            } else {
                occupation = get_colony_status_at_rank((uint8_t)selected_worker);
            }
            set_player_field_40((uint8_t)selected_worker, (uint8_t)occupation);
            ovl14_current_colony_ai->dispatch_counter = 0;
        }
    }

    /* Phase 9: Recruit food specialist with treasury gold if food-constrained. */
    if (needs_population != 0
        && ovl14_current_nation->tax_rate <= 25
        && ovl14_current_nation->gold >= (int32_t)ovl14_profession_records[0].train_cost) {
        selected_worker = -1;
        trained_worker_count = 0;
        for (worker_index = 0; worker_index < (int16_t)((int8_t)current_colony->population); ++worker_index) {
            occupation = get_player_field_40((uint8_t)worker_index);
            if (occupation == 0) {
                trained_worker_count |= 1;
            }
            if (occupation == 8) {
                trained_worker_count |= 2;
            }
            if (unit_type_check_c((uint8_t)occupation) == 0 && occupation != 27) {
                selected_worker = worker_index;
            }
        }
        occupation = 28;
        if (selected_worker >= 0) {
            if ((trained_worker_count & 2) == 0 && get_colony_flag_bit_cur(6) != 0) {
                occupation = 8;
            } else if ((trained_worker_count & 1) == 0) {
                occupation = 0;
            }
        }
        if (occupation != 28) {
            set_player_field_40((uint8_t)selected_worker, (uint8_t)occupation);
            ovl14_current_nation->gold -= (int32_t)ovl14_profession_records[selected_worker].train_cost;
            ovl14_trigger_king_tax_event(ovl14_key_kingtax, 1);
        }
    }

    /* Phase 10: Seed initial horses if a transport ship is present and treasury permits. */
    if (current_colony->stock[8] < 2 && (int16_t)turn >= 40) {
        unit_index = find_or_report_unit_at_tile(current_colony->x, current_colony->y);
        if (unit_index >= 0
            && ovl14_unit_types[Unit[unit_index].type].transport_flag != 0
            && ovl14_current_nation->gold >= 10) {
            ovl14_current_nation->gold -= 10;
            current_colony->stock[8] = 2;
        }
    }

    ovl14_ai_colony_active_flag = 0;
}
