/* VROOMM module 13 — European AI strategic planning, unit turn evaluation,
 * purchase policy, and turn execution (29,520 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_13.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Overlay-local data structures matching original DS layouts. */
struct Ovl13AiPriority {
    uint8_t x;
    uint8_t y;
    uint8_t category;
    int8_t priority;
};

struct Ovl13AiCandidate {
    int16_t key;
    int16_t priority;
    int8_t holds_needed;
    uint8_t has_military;
};

struct Ovl13PurchaseOption {
    uint8_t type;
    uint8_t pad_01[2];
    int16_t price;
    uint8_t pad_05;
};

struct Ovl13Unit {
    uint8_t x;
    uint8_t y;
    uint8_t type;
    uint8_t owner;
    uint8_t flags;
    uint8_t moves_spent;
    uint8_t colony_id;
    uint8_t sprite;
    uint8_t order;
    uint8_t goto_x;
    uint8_t goto_y;
    int8_t last_direction;
    uint8_t holds_occupied;
    uint8_t cargo_types[3];
    uint8_t cargo_hold_0;
    uint8_t cargo_hold_1;
    uint8_t cargo_hold_2;
    uint8_t cargo_hold_3;
    uint8_t cargo_hold_4;
    uint8_t cargo_hold_5;
    uint8_t aux_16;
    uint8_t profession;
    int16_t next_unit_idx;
    int16_t prev_unit_idx;
};

struct Ovl13UnitType {
    uint8_t move_budget;
    uint8_t combat_defense_base;
    uint8_t combat_attack_base;
    uint8_t cargo_capacity;
    uint8_t transport_slots;
    uint8_t cost_weight;
    uint8_t reserved_06[3];
    uint8_t ai_flags;
    uint8_t reserved_0a[4];
};

struct Ovl13Terrain {
    uint8_t reserved_00[6];
    uint8_t move_cost;
    uint8_t defense_bonus;
    uint8_t reserved_08;
    uint8_t food_yield;
    uint8_t reserved_0a[6];
};

struct Ovl13Player {
    uint8_t name[24];
    uint8_t country[24];
    uint8_t reserved_30;
    uint8_t control;
    uint8_t founded_colonies;
    uint8_t diplomacy;
};

struct Ovl13Colony {
    uint8_t x;
    uint8_t y;
    uint8_t name[24];
    uint8_t nation;
    uint8_t threat_flags;
    uint8_t production_bonus_flags;
    uint8_t reserved_1d;
    uint8_t defense_extra;
    int8_t population;
    uint8_t reserved_20[109];
    int8_t needed_cargo;
    int8_t garrison_deficit;
    int8_t supply_priority;
    uint16_t export_mask;
    uint8_t reserved_92[8];
    int16_t stock[16];
    uint8_t reserved_ba[16];
};

struct Ovl13Tribe {
    uint8_t x;
    uint8_t y;
    uint8_t nation;
    uint8_t state;
    uint8_t population;
    int8_t mission;
    uint8_t reserved_06[4];
    int16_t nation_alarm[4];
};

struct Ovl13Nation {
    uint8_t flags;
    uint8_t tax_rate;
    uint8_t recruit[3];
    uint8_t reserved_05;
    uint8_t recruit_count;
    uint8_t reserved_07[35];
    int32_t gold;
    int16_t crosses;
    int16_t crosses_needed;
    uint8_t departure_x;
    uint8_t departure_y;
    uint8_t policy_flags[12];
    uint8_t relationship_timers[4];
    uint8_t reserved_44[2];
    int16_t founding_turn;
    uint8_t free_artillery_count;
    uint8_t spare_muskets_50;
    uint16_t spare_horses;
    uint8_t reserved_4c[48];
    int32_t commodity_revenue[16];
    int32_t commodity_volume[16];
    uint8_t reserved_fc[64];
};

/* DS-resident tables and globals (original DS offsets noted in comments). */
extern int8_t ovl13_neighbor_dx[];                     /* DS:0x00B4 */
extern int8_t ovl13_neighbor_dy[];                     /* DS:0x00BE */
extern int16_t ovl13_turn_attack_pending;              /* DS:0x0826 */
extern uint8_t ovl13_turn_exit_flag;                   /* DS:0x0828 */
extern uint8_t ovl13_turn_endgame_flag;                /* DS:0x082B */
extern uint8_t ovl13_nation_palette_colors[];          /* DS:0x0848 */
extern int16_t ovl13_cargo_demand_counter[4];          /* DS:0x1734 */
extern uint16_t ovl13_invasion_region_mask;            /* DS:0x173C */
extern uint16_t ovl13_settlement_region_mask;          /* DS:0x173E */
extern int16_t ovl13_diplomatic_pause_flag;            /* DS:0x1740 */
extern int16_t ovl13_last_processed_unit;              /* DS:0x2D12 */
extern int16_t ovl13_unit_repeat_counter;              /* DS:0x2D14 */
extern struct Ovl13Terrain ovl13_terrain_table[];      /* DS:0x2F70 */
extern struct Ovl13Unit ovl13_units[];                 /* DS:0x3144 */
extern struct Ovl13UnitType ovl13_unit_types[];        /* DS:0x5234 */
extern uint8_t ovl13_game_options_low;                 /* DS:0x5382 */
extern int16_t ovl13_turn_word;                        /* DS:0x538E */
extern int16_t ovl13_cursor_game_mode;                 /* DS:0x5390 */
extern int16_t ovl13_active_nation_word;               /* DS:0x5394 */
extern int16_t ovl13_view_nation_word;                 /* DS:0x5396 */
extern int16_t ovl13_human_nation_word;                /* DS:0x5398 */
extern int16_t ovl13_show_all_nations_word;            /* DS:0x53A2 */
extern int16_t ovl13_game_active_word;                 /* DS:0x53C2 */
extern int16_t ovl13_royal_regulars;                   /* DS:0x53DA */
extern int16_t ovl13_royal_dragoons;                   /* DS:0x53DC */
extern int16_t ovl13_royal_warships;                   /* DS:0x53DE */
extern int16_t ovl13_royal_artillery;                  /* DS:0x53E0 */
extern struct Ovl13Player ovl13_players[4];            /* DS:0x540E */
extern int16_t ovl13_tribe_alarm_table[];              /* DS:0x54F6 */
extern struct Ovl13Colony ovl13_colonies[];            /* DS:0x5D46 */
extern uint16_t ovl13_nation_name_ids[4];              /* DS:0x838C */
extern uint16_t ovl13_random_seed;                     /* DS:0x83A6 */
extern uint8_t ovl13_cargo_prices[4][16];              /* DS:0x84BC */
extern struct Ovl13Nation *ovl13_selected_nation;      /* DS:0x84FC */
extern struct Ovl13Colony *ovl13_selected_colony;      /* DS:0x8542 */
extern int16_t ovl13_region_sizes[16];                 /* DS:0x85C8 */
extern struct Ovl13Nation ovl13_nations[4];            /* DS:0x8808 */
extern uint8_t ovl13_census_owned_units[4];            /* DS:0x8CFC */
extern struct Ovl13Tribe *ovl13_selected_tribe;        /* DS:0x8D4A */
extern int16_t ovl13_selected_tribe_index;             /* DS:0x8D4C */
extern uint8_t *ovl13_current_native_row;              /* DS:0x8D4E */
extern int16_t ovl13_current_native_nation_plus4;      /* DS:0x8D50 */
extern int16_t ovl13_current_native_nation;            /* DS:0x8D52 */
extern int16_t ovl13_cargo_transfer_qty;               /* DS:0x8DC4 */
extern int16_t ovl13_current_colony_index;             /* DS:0x8DC6 */
extern uint8_t ovl13_nation_mission_counts[4];         /* DS:0x917C */
extern uint8_t ovl13_region_land_defense[4][16];       /* DS:0x918C */
extern uint8_t ovl13_native_region_defense[8][16];     /* DS:0x91CC */
extern uint8_t ovl13_unit_type_counts[4][19];          /* DS:0x924C */
extern uint8_t ovl13_census_owned_colonies[4];         /* DS:0x9298 */
extern uint8_t ovl13_census_unarmed_units[4];          /* DS:0x9408 */
extern uint8_t ovl13_census_colony_pop_clamped[4];     /* DS:0x940C */
extern uint8_t ovl13_census_colonist_count[4];         /* DS:0x9410 */
extern uint8_t ovl13_census_ship_capacity[4];          /* DS:0x9414 */
extern uint8_t ovl13_census_ship_count[4];             /* DS:0x9418 */
extern uint8_t ovl13_census_armed_ship_count[4];       /* DS:0x9424 */
extern uint8_t ovl13_census_veteran_count[4];          /* DS:0x9428 */
extern int16_t ovl13_census_avg_colony_pop[4];         /* DS:0x944E */
extern uint8_t ovl13_census_transit_ship_count[4];     /* DS:0x9456 */
extern uint8_t ovl13_census_europe_land_count[4];      /* DS:0x945A */
extern int16_t ovl13_region_tile_counts[16];           /* DS:0x945E */
extern uint8_t ovl13_native_region_villages[16];       /* DS:0x947E */
extern uint8_t ovl13_region_owned_units[4][16];        /* DS:0x94A6 */
extern uint8_t ovl13_region_owned_colonies[4][16];     /* DS:0x94E6 */
extern uint8_t ovl13_region_colonists[4][16];          /* DS:0x9526 */
extern int8_t ovl13_nation_personality[];              /* DS:0x9567 (stride 3) */
extern uint8_t ovl13_region_land_attack[4][16];        /* DS:0x9572 */
extern uint8_t ovl13_region_flags[16];                 /* DS:0x95F2 */
extern uint16_t ovl13_census_no_colony_regions;        /* DS:0x9650 */
extern struct Ovl13PurchaseOption ovl13_purchase_table[]; /* DS:0x978D */
extern int16_t ovl13_price_caravel;                    /* DS:0x9796 */
extern int16_t ovl13_price_frigate;                    /* DS:0x97A8 */
extern int16_t ovl13_price_man_o_war;                  /* DS:0x97AE */
extern uint8_t ovl13_region_posture[4][16];            /* DS:0x9870 */
extern struct Ovl13AiPriority ovl13_priority_table[4][64]; /* DS:0x98B0 */
extern int16_t ovl13_europe_nation_index;              /* DS:0x9E12 */
extern int16_t ovl13_threat2_population;               /* DS:0x9E52 */
extern int16_t ovl13_threat1_population;               /* DS:0x9E54 */
extern uint8_t ovl13_region_enemy_pressure[16];        /* DS:0x9E98 */
extern int16_t ovl13_tile_cached_score;                /* DS:0x9EA8 */
extern struct Ovl13AiPriority ovl13_local_priority_table[4][16]; /* DS:0x9EAA */
extern uint8_t ovl13_coarse_occupied[270];             /* DS:0x9FAA */
extern uint8_t ovl13_nation_growth_colonies[4];        /* DS:0xA0B8 */
extern int8_t ovl13_cargo_need_snapshot[16];           /* DS:0xA0BC */
extern int8_t ovl13_cargo_need_counts[16];             /* DS:0xA0CC */
extern uint8_t ovl13_colonies_needing_horses;          /* DS:0xA0D4 */
extern uint8_t ovl13_colonies_needing_tools;           /* DS:0xA0DA */
extern uint8_t ovl13_colonies_needing_muskets;         /* DS:0xA0DB */
extern struct Ovl13AiCandidate ovl13_candidates[16];   /* DS:0xA0DC */
extern uint8_t ovl13_region_founder_quota[16];         /* DS:0xA13C */
extern uint8_t ovl13_threat1_colonies;                 /* DS:0xA89A */
extern uint8_t ovl13_threat2_colonies;                 /* DS:0xA89B */
extern uint8_t ovl13_contested_region_count;           /* DS:0xA89C */

/* Debug trace and message strings in DS. */
extern uint8_t ovl13_str_ai1[];                        /* DS:0x1742 */
extern uint8_t ovl13_str_ai2[];                        /* DS:0x1746 */
extern uint8_t ovl13_str_ai3[];                        /* DS:0x174A */
extern uint8_t ovl13_str_ai4[];                        /* DS:0x174E */
extern uint8_t ovl13_str_ai5[];                        /* DS:0x1752 */
extern uint8_t ovl13_str_ai6[];                        /* DS:0x1756 */
extern uint8_t ovl13_str_ai7[];                        /* DS:0x175A */
extern uint8_t ovl13_str_ai8[];                        /* DS:0x175E */
extern uint8_t ovl13_str_s1[];                         /* DS:0x1762 */
extern uint8_t ovl13_str_s2[];                         /* DS:0x1764 */
extern uint8_t ovl13_str_s3[];                         /* DS:0x1766 */
extern uint8_t ovl13_str_s4[];                         /* DS:0x1768 */
extern uint8_t ovl13_str_s5[];                         /* DS:0x176A */
extern uint8_t ovl13_str_s6[];                         /* DS:0x176C */
extern uint8_t ovl13_str_s7[];                         /* DS:0x176E */
extern uint8_t ovl13_str_s8[];                         /* DS:0x1770 */
extern uint8_t ovl13_str_s9[];                         /* DS:0x1772 */
extern uint8_t ovl13_str_s10[];                        /* DS:0x1774 */
extern uint8_t ovl13_str_s11[];                        /* DS:0x1776 */
extern uint8_t ovl13_str_ai9[];                        /* DS:0x1778 */
extern uint8_t ovl13_str_ai10[];                       /* DS:0x177C */
extern uint8_t ovl13_str_ai11[];                       /* DS:0x1781 */
extern uint8_t ovl13_str_lootforeign[];                /* DS:0x1786 */
extern uint8_t ovl13_str_ai12[];                       /* DS:0x1792 */
extern uint8_t ovl13_str_ai13[];                       /* DS:0x1797 */
extern uint8_t ovl13_str_ai14[];                       /* DS:0x179C */
extern uint8_t ovl13_str_ai15[];                       /* DS:0x17A1 */
extern uint8_t ovl13_str_ai16[];                       /* DS:0x17A6 */
extern uint8_t ovl13_str_ai17[];                       /* DS:0x17AB */
extern uint8_t ovl13_str_ai18[];                       /* DS:0x17B0 */
extern uint8_t ovl13_str_ai19[];                       /* DS:0x17B5 */
extern uint8_t ovl13_str_pass_unit_special[];          /* DS:0x17BA */
extern uint8_t ovl13_str_class_locxy[];                /* DS:0x17CE */

/* Typed extern wrappers for resident/cross-overlay entries whose generated
 * overlay_stubs.h prototypes omit register args or return values. */
extern void ovl13_refresh_colony_overlay14(int16_t colony_index);
extern int16_t ovl13_check_unit_has_moves(int16_t unit_index);
extern int16_t ovl13_find_nearest_unit_of_nation(int16_t nation, int16_t exclude_unit, int16_t x, int16_t y);
extern int16_t ovl13_recruit_from_dock(int16_t profession);
extern uint8_t ovl13_roll_dock_recruit(int16_t mode);
extern int16_t ovl13_evaluate_combat_odds(int16_t attacker, int16_t target_x, int16_t target_y, int16_t redraw, int16_t spend_moves);
extern void ovl13_move_unit_direction(int16_t unit_index, int16_t direction);
extern void ovl13_show_status_message(uint8_t *key, int16_t mode);
extern void ovl13_update_nation_treasury(int16_t nation, int32_t delta);

/* Forward declarations for all 29 module-13 functions. */
void clear_ai_priority_entry(int16_t nation, int16_t entry_index);
void clear_nearby_ai_local_entries(int16_t nation, int16_t category, int16_t x, int16_t y, int16_t radius);
void shift_ai_priority_entries(int16_t nation, int16_t insert_at);
void shift_ai_local_entries(int16_t nation, int16_t insert_at);
void shift_ai_candidates(int16_t insert_at);
int16_t highest_matching_ai_priority(int16_t nation, int16_t x, int16_t y, int16_t category);
void insert_ai_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
void insert_ai_local_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority);
void insert_ai_candidate(int16_t key, int16_t priority, int16_t attribute_4, int16_t attribute_5);
void reset_ai_candidates(void);
void rebuild_ai_priority_entries(int16_t nation);
void clear_ai_local_priority_entries(int16_t nation);
int16_t score_ai_nation(int16_t nation);
int16_t score_ai_nation_relationship(int16_t nation, int16_t other_nation);
int16_t score_ai_tile(int16_t nation, int16_t unit_index, int16_t region_id);
int16_t score_ai_colony_tile(int16_t nation, int16_t unit_index);
int16_t select_ai_priority_entry(int16_t unit_index);
int16_t score_ai_neighbor_tiles(int16_t nation, int16_t origin_x, int16_t origin_y, int16_t include_land_value, int16_t is_artillery);
int16_t score_ai_table_entry(int16_t nation, int16_t other_nation, int16_t check_hostility, int16_t unit_index);
int16_t evaluate_ai_tile(int16_t x, int16_t y, int16_t nation, int16_t check_hostility);
void plan_ai_nation_turn(int16_t nation);
void assign_unit_order_destination(int16_t unit_index, int16_t sprite, int16_t target_x, int16_t target_y);
int16_t plan_ai_unit_turn(int16_t unit_index);
void dispatch_ai_unit_order(int16_t unit_index);
uint16_t ovl_13_constant_one(void);
int16_t purchase_ai_unit(int16_t candidate_index, int16_t chance_weight);
void refresh_ai_colony(int16_t colony_index);
void plan_ai_nation_strategy(int16_t nation);
void run_ai_nation_turn(int16_t nation);

static int16_t ovl13_abs16(int16_t value) {
    return (value < 0) ? (int16_t)(-value) : value;
}

static int16_t ovl13_is_ship_type(uint8_t unit_type) {
    return (unit_type >= 13 && unit_type <= 18) ? 1 : 0;
}

/* 1. Clear a single entry in a nation's 64-slot AI priority table. */
void clear_ai_priority_entry(int16_t nation, int16_t entry_index) {
    ovl13_priority_table[nation][entry_index].category = 255;
    ovl13_priority_table[nation][entry_index].priority = 0;
}

/* 2. Clear local priority entries of `category` within `radius` of `(x, y)`. */
void clear_nearby_ai_local_entries(int16_t nation, int16_t category, int16_t x, int16_t y, int16_t radius) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        struct Ovl13AiPriority *entry = &ovl13_local_priority_table[nation][entry_index];
        if (entry->category != (uint8_t)category) {
            continue;
        }
        if (calc_weighted_distance_a((uint8_t)x, (uint8_t)y, (uint8_t)(int8_t)entry->x, (uint8_t)(int8_t)entry->y) <= radius) {
            entry->category = 255;
            entry->priority = 0;
        }
    }
}

/* 3. Shift entries [insert_at..62] down by one slot in a nation's global priority list. */
void shift_ai_priority_entries(int16_t nation, int16_t insert_at) {
    int16_t entry_index;

    for (entry_index = 62; entry_index >= insert_at; --entry_index) {
        ovl13_priority_table[nation][entry_index + 1] = ovl13_priority_table[nation][entry_index];
    }
}

/* 4. Shift entries [insert_at..14] down by one slot in a nation's local priority list. */
void shift_ai_local_entries(int16_t nation, int16_t insert_at) {
    int16_t entry_index;

    for (entry_index = 14; entry_index >= insert_at; --entry_index) {
        ovl13_local_priority_table[nation][entry_index + 1] = ovl13_local_priority_table[nation][entry_index];
    }
}

/* 5. Shift entries [insert_at..14] down by one slot in the 16-entry candidate table. */
void shift_ai_candidates(int16_t insert_at) {
    int16_t entry_index;

    for (entry_index = 14; entry_index >= insert_at; --entry_index) {
        ovl13_candidates[entry_index + 1] = ovl13_candidates[entry_index];
    }
}

/* 6. Return the highest recorded priority for `(x, y, category)` in `nation`'s table. */
int16_t highest_matching_ai_priority(int16_t nation, int16_t x, int16_t y, int16_t category) {
    int16_t highest_priority = 0;
    int16_t entry_index;

    for (entry_index = 0; entry_index < 64; ++entry_index) {
        const struct Ovl13AiPriority *entry = &ovl13_priority_table[nation][entry_index];
        if (entry->x != (uint8_t)x || entry->y != (uint8_t)y || entry->category != (uint8_t)category) {
            continue;
        }
        if (entry->priority >= (int8_t)highest_priority) {
            highest_priority = entry->priority;
        }
    }
    return highest_priority;
}

/* 7. Insert a priority target into `nation`'s 64-entry sorted table unless already outranked. */
void insert_ai_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 64; ++entry_index) {
        const struct Ovl13AiPriority *entry = &ovl13_priority_table[nation][entry_index];
        if (entry->x == (uint8_t)x &&
            entry->y == (uint8_t)y &&
            entry->category == (uint8_t)category &&
            entry->priority >= (int8_t)priority) {
            return;
        }
    }

    for (entry_index = 0; entry_index < 64; ++entry_index) {
        struct Ovl13AiPriority *entry = &ovl13_priority_table[nation][entry_index];
        if (entry->priority < (int8_t)priority || entry->category == 255) {
            shift_ai_priority_entries(nation, entry_index);
            entry->x = (uint8_t)x;
            entry->y = (uint8_t)y;
            entry->category = (uint8_t)category;
            entry->priority = (int8_t)priority;
            return;
        }
    }
}

/* 8. Insert a priority target into `nation`'s 16-entry persistent local table. */
void insert_ai_local_priority_entry(int16_t nation, int16_t x, int16_t y, int16_t category, int16_t priority) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        const struct Ovl13AiPriority *entry = &ovl13_local_priority_table[nation][entry_index];
        if (entry->x == (uint8_t)x &&
            entry->y == (uint8_t)y &&
            entry->category == (uint8_t)category &&
            entry->priority >= (int8_t)priority) {
            return;
        }
    }

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        struct Ovl13AiPriority *entry = &ovl13_local_priority_table[nation][entry_index];
        if (entry->priority < (int8_t)priority || entry->category == 255) {
            shift_ai_local_entries(nation, entry_index);
            entry->x = (uint8_t)x;
            entry->y = (uint8_t)y;
            entry->category = (uint8_t)category;
            entry->priority = (int8_t)priority;
            return;
        }
    }
}

/* 9. Insert a scored shipping/transport candidate into the 16-entry sorted list. */
void insert_ai_candidate(int16_t key, int16_t priority, int16_t attribute_4, int16_t attribute_5) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        struct Ovl13AiCandidate *entry = &ovl13_candidates[entry_index];
        if (entry->priority < priority || entry->key < 0) {
            shift_ai_candidates(entry_index);
            entry->key = key;
            entry->priority = priority;
            entry->holds_needed = (int8_t)attribute_4;
            entry->has_military = (uint8_t)attribute_5;
            return;
        }
    }
}

/* 10. Mark all 16 AI candidate slots empty (`key = -1`). */
void reset_ai_candidates(void) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        ovl13_candidates[entry_index].key = -1;
    }
}

/* 11. Rebuild a nation's 64-entry priority table from its 16-entry local list. */
void rebuild_ai_priority_entries(int16_t nation) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 64; ++entry_index) {
        clear_ai_priority_entry(nation, entry_index);
    }
    for (entry_index = 0; entry_index < 16; ++entry_index) {
        const struct Ovl13AiPriority *entry = &ovl13_local_priority_table[nation][entry_index];
        if ((int8_t)entry->category >= 0) {
            insert_ai_priority_entry(
                nation,
                (int8_t)entry->x,
                (int8_t)entry->y,
                (int8_t)entry->category,
                entry->priority
            );
        }
    }
}

/* 12. Clear all 16 entries in a nation's persistent local priority table. */
void clear_ai_local_priority_entries(int16_t nation) {
    int16_t entry_index;

    for (entry_index = 0; entry_index < 16; ++entry_index) {
        ovl13_local_priority_table[nation][entry_index].category = 255;
        ovl13_local_priority_table[nation][entry_index].priority = 0;
    }
}

/* 13. Score a nation's desire to found additional colonies. */
int16_t score_ai_nation(int16_t nation) {
    int16_t colonists = ovl13_census_colonist_count[nation];
    int16_t colonies = ovl13_census_owned_colonies[nation];
    int16_t personality;
    int16_t score;
    int16_t half_ship_capacity;
    int16_t target_avg_pop;

    if ((int16_t)colony_count >= 48) {
        return 0;
    }
    if (colonies < 1 || ovl13_nation_growth_colonies[nation] == 0) {
        return 8;
    }

    personality = ovl13_nation_personality[nation * 3];
    score = (int16_t)((colonists - colonies) / (4 - personality));

    half_ship_capacity = (int16_t)(ovl13_census_ship_capacity[nation] >> 1);
    if (score > half_ship_capacity) {
        score = (int16_t)(score - ((score - half_ship_capacity + 1) >> 1));
    } else if (half_ship_capacity > score) {
        score = (int16_t)(score + ((half_ship_capacity - score + 1) >> 1));
    }

    target_avg_pop = (int16_t)(7 - personality * 3);
    if (target_avg_pop > ovl13_census_avg_colony_pop[nation]) {
        int16_t deficit = (int16_t)(target_avg_pop - ovl13_census_avg_colony_pop[nation]);
        score = (int16_t)(score + (-1 - deficit) * colonies);
    }

    if (score < 0) {
        score = 0;
    }
    return score;
}

/* 14. Score how attractive region `other_nation` is for expansion by `nation`. */
int16_t score_ai_nation_relationship(int16_t nation, int16_t other_nation) {
    int16_t score = 0;
    int16_t target_count;
    int16_t actual_count;
    int16_t nation_index;

    if (other_nation < 0) {
        return 0;
    }

    target_count = (int16_t)(ovl13_region_sizes[other_nation] / 12);
    actual_count = ovl13_native_region_villages[other_nation];
    for (nation_index = 0; nation_index < 4; ++nation_index) {
        actual_count = (int16_t)(actual_count + ovl13_region_owned_colonies[nation_index][other_nation]);
    }

    if (target_count > actual_count) {
        score += 1;
    } else if (target_count < actual_count) {
        score -= 1;
    }

    if ((int16_t)ovl13_native_region_villages[other_nation] == actual_count) {
        score += 2;
    }
    if (ovl13_region_owned_colonies[nation][other_nation] < 1) {
        score += 4;
    }
    return score;
}

/* 15. Score a unit's suitability/urgency to found a colony in `region_id`. */
int16_t score_ai_tile(int16_t nation, int16_t unit_index, int16_t region_id) {
    const struct Ovl13Unit *u = &ovl13_units[unit_index];
    int16_t score = 0;

    if (ovl13_census_owned_colonies[nation] != 0) {
        if (find_nearest_colony(u->x, u->y, (uint8_t)nation, (uint8_t)region_id) >= 0) {
            score = (int16_t)(nearest_colony_distance / 5 - 1);
        } else {
            score = 2;
        }
    }

    if (u->type == 2) {
        score += 2;
    }
    if (u->type == 1) {
        score -= 2;
    }
    if (u->type == 4) {
        score -= 3;
    }
    if (u->type == 0) {
        score -= 2;
        if (unit_type_check_c((uint8_t)(int8_t)u->profession) != 0) {
            score -= 2;
        }
        if (u->profession == 27) {
            score -= 20;
        }
    }

    if (score_ai_nation(nation) != 0) {
        score = (int16_t)(score + ((int16_t)(turn - ovl13_nations[nation].founding_turn) >> 4));
    }
    if (score > 0) {
        score = 0;
    }
    return score;
}

/* 16. Combine nation, region, and unit scores to decide colony-founding desire. */
int16_t score_ai_colony_tile(int16_t nation, int16_t unit_index) {
    const struct Ovl13Unit *u = &ovl13_units[unit_index];
    int16_t region_id = find_colony_at_tile(u->x, u->y);
    int16_t total;

    total = (int16_t)(
        score_ai_tile(nation, unit_index, region_id) +
        score_ai_nation_relationship(nation, region_id) +
        score_ai_nation(nation)
    );
    return (total < 0) ? 0 : total;
}

/* 17. Select the highest-type embarkable unit (flag 0x40) in the chain starting at `unit_index`. */
int16_t select_ai_priority_entry(int16_t unit_index) {
    int16_t best_unit = -1;

    while (unit_index >= 0) {
        uint8_t u_type = ovl13_units[unit_index].type;
        if ((ovl13_unit_types[u_type].ai_flags & 0x40) != 0) {
            if (best_unit < 0 || ovl13_units[best_unit].type < u_type) {
                best_unit = unit_index;
            }
        }
        unit_index = get_unit_next_link((uint8_t)unit_index);
    }
    return best_unit;
}

/* 18. Pick the best disembark/landing direction (0..8, 8 = stay) around `(origin_x, origin_y)`. */
int16_t score_ai_neighbor_tiles(
    int16_t nation,
    int16_t origin_x,
    int16_t origin_y,
    int16_t include_land_value,
    int16_t is_artillery
) {
    int16_t best_score = -1;
    int16_t best_dir = 8;
    int16_t dir;

    for (dir = 0; dir < 9; ++dir) {
        int16_t tile_x = (int16_t)(origin_x + ovl13_neighbor_dx[dir]);
        int16_t tile_y = (int16_t)(origin_y + ovl13_neighbor_dy[dir]);
        int16_t can_enter = 0;
        int16_t tile_owner = check_tile_has_tribe((uint8_t)tile_x, (uint8_t)tile_y);
        int16_t score;
        int16_t terrain;
        int16_t neighbor_dir;

        if (tile_owner < 0) {
            can_enter = 1;
        } else if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) < 0 && tile_owner == nation) {
            int16_t occupant = find_or_report_unit_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
            if (get_unit_type_capability((uint8_t)occupant, CHAIN_QUERY_COUNT_ALL) == 1) {
                int16_t occupant_is_artillery = (ovl13_units[occupant].type == 11) ? 1 : 0;
                if (occupant_is_artillery != is_artillery) {
                    can_enter = 1;
                }
            }
        }

        if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) == 0) {
            continue;
        }
        if (check_tile_is_ocean((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
            continue;
        }
        if (dir != 8 && can_enter == 0) {
            continue;
        }

        terrain = get_terrain_type_ex((uint8_t)tile_x, (uint8_t)tile_y);
        score = ovl13_terrain_table[terrain].defense_bonus;

        for (neighbor_dir = 0; neighbor_dir < 8; ++neighbor_dir) {
            int16_t nx = (int16_t)(tile_x + ovl13_neighbor_dx[neighbor_dir]);
            int16_t ny = (int16_t)(tile_y + ovl13_neighbor_dy[neighbor_dir]);
            int16_t visitor;

            if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) == 0) {
                continue;
            }
            if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0) {
                continue;
            }
            if (get_colony_owner_at_tile((uint8_t)nx, (uint8_t)ny) >= 0) {
                continue;
            }
            visitor = (int8_t)read_visitor_nibble_hi((uint8_t)nx, (uint8_t)ny);
            if (visitor >= 0 && visitor < 4 && ovl13_players[visitor].control == 0) {
                if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)visitor) & 0x40) != 0) {
                    continue;
                }
            }
            if (include_land_value != 0) {
                int16_t region_id = find_colony_at_tile((uint8_t)tile_x, (uint8_t)tile_y);
                int16_t rel_bonus = (int16_t)(score_ai_nation_relationship(nation, region_id) << 4);
                int16_t tile_val = (int16_t)(screen_read_d((uint8_t)nx, (uint8_t)ny) & 0x0F);
                score = (int16_t)(score + rel_bonus + tile_val);
            }
        }

        if (score > best_score) {
            best_score = score;
            best_dir = dir;
        }
    }

    return best_dir;
}

/* 19. Check whether `other_nation` is a valid hostile/contact target for `nation`. */
int16_t score_ai_table_entry(int16_t nation, int16_t other_nation, int16_t check_hostility, int16_t unit_index) {
    int16_t hostile;

    if (other_nation < 4) {
        return other_nation;
    }
    if (check_hostility == 0) {
        return -1;
    }

    hostile = (get_2d_table_word((uint8_t)(other_nation - 4), (uint8_t)nation) >= 75) ? 1 : 0;
    if (unit_index >= 0) {
        int16_t home_village = (int8_t)ovl13_units[unit_index].colony_id;
        if (ovl13_tribe_alarm_table[home_village * 9 + nation] >= 128) {
            hostile = 1;
        }
    }
    return (hostile != 0) ? other_nation : -1;
}

/* 20. Scan the 8 neighbors of `(x, y)` for an adjacent enemy unit or settlement. */
int16_t evaluate_ai_tile(int16_t x, int16_t y, int16_t nation, int16_t check_hostility) {
    int16_t tile_is_ocean = check_tile_is_ocean((uint8_t)x, (uint8_t)y);
    int16_t found_enemy = -1;
    int16_t dir;

    ovl13_tile_cached_score = -1;

    for (dir = 0; dir < 8 && found_enemy < 0; ++dir) {
        int16_t nx = (int16_t)(x + ovl13_neighbor_dx[dir]);
        int16_t ny = (int16_t)(y + ovl13_neighbor_dy[dir]);
        int16_t owner;

        if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != tile_is_ocean) {
            continue;
        }

        owner = get_colony_owner_at_tile((uint8_t)nx, (uint8_t)ny);
        if (owner >= 0 && owner != nation) {
            int16_t unit_idx = (owner < 4) ? -1 : find_or_report_unit_at_tile((uint8_t)nx, (uint8_t)ny);
            found_enemy = score_ai_table_entry(nation, owner, check_hostility, unit_idx);
            if (found_enemy >= 0 && tile_is_ocean != 0) {
                int16_t has_armed_ship = 0;
                int16_t scan = find_or_report_unit_at_tile((uint8_t)nx, (uint8_t)ny);
                while (scan >= 0) {
                    uint8_t u_type = ovl13_units[scan].type;
                    if (ovl13_is_ship_type(u_type) && ovl13_unit_types[u_type].combat_attack_base != 0) {
                        has_armed_ship = 1;
                    }
                    scan = get_unit_next_link((uint8_t)scan);
                }
                if (has_armed_ship == 0) {
                    found_enemy = -1;
                }
            }
        }

        owner = get_tribe_at_tile((uint8_t)nx, (uint8_t)ny);
        if (owner >= 0 && owner != nation) {
            found_enemy = score_ai_table_entry(nation, owner, check_hostility, -1);
            if (found_enemy < 4 && ovl13_tile_cached_score < 0) {
                ovl13_tile_cached_score = found_enemy;
            }
        }
    }

    return found_enemy;
}

/* 21. Nation-level AI turn planner: classify units, score colonies/tribes/regions,
 * build priority targets, and assign idle units to priority destinations. */
void plan_ai_nation_turn(int16_t nation) {
    int16_t priority_weights[64];
    int16_t tribe_region_pop[8][16];
    int16_t base_weight;
    int16_t assigned_explorer_ship = 0;
    int16_t unit_index;
    int16_t entry_index;
    int16_t region_index;
    int16_t i;

    turn_overlay_nation_turn_handler(nation);
    casm_memset_bytes(ovl13_coarse_occupied, 0, 270);
    casm_memset_bytes(ovl13_region_founder_quota, 0, 16);
    casm_memset_bytes(ovl13_region_enemy_pressure, 0, 16);
    casm_memset_bytes(tribe_region_pop, 0, (uint16_t)sizeof(tribe_region_pop));

    base_weight = clamp_value((uint8_t)(ovl13_census_owned_units[nation] >> 3), 3, 99);
    for (entry_index = 0; entry_index < 64; ++entry_index) {
        priority_weights[entry_index] = base_weight;
    }

    /* Pass 1: classify own units, mark coarse occupancy, and flag enemy ships. */
    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        struct Ovl13Unit *u = &ovl13_units[unit_index];

        if ((int16_t)(u->owner & 0x0F) == nation) {
            int16_t ux = u->x;
            int16_t uy = u->y;
            int16_t has_military_cargo;
            int16_t has_founder_cargo;

            if (u->sprite == 65) {
                u->sprite = 71;
            }
            u->flags = (uint8_t)(u->flags & 0xD1);
            if (u->order == 5 || u->order == 6) {
                u->flags = (uint8_t)(u->flags | 2);
            }

            if (get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_COMBAT_CLASS) > 1 ||
                get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_VETERAN_WEIGHTED_COUNT) != 0) {
                has_military_cargo = 1;
            } else {
                has_military_cargo = 0;
            }
            has_founder_cargo = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_TYPE_2);

            if (has_military_cargo != 0 || has_founder_cargo != 0) {
                int16_t mark_transport = 1;

                if (ovl13_is_ship_type(u->type)) {
                    if (u->holds_occupied != ovl13_unit_types[u->type].cargo_capacity) {
                        mark_transport = 0;
                    }
                    if (mark_transport != 0) {
                        int16_t scan = find_unit_chain_tail_a((uint8_t)unit_index);
                        while (mark_transport != 0 && scan >= 0) {
                            uint8_t scan_type = ovl13_units[scan].type;
                            if (ovl13_is_ship_type(scan_type) &&
                                ovl13_units[scan].holds_occupied != ovl13_unit_types[scan_type].cargo_capacity &&
                                scan < unit_index) {
                                mark_transport = 0;
                            }
                            scan = get_unit_next_link((uint8_t)scan);
                        }
                    }
                }

                if (mark_transport != 0) {
                    if (has_military_cargo != 0) {
                        u->flags = (uint8_t)(u->flags | 12);
                    }
                    if (has_founder_cargo != 0) {
                        u->flags = (uint8_t)(u->flags | 4);
                    }
                }
            }

            if (assigned_explorer_ship == 0 && ovl13_is_ship_type(u->type) && (u->flags & 12) == 0) {
                uint8_t merchantmen = ovl13_unit_type_counts[nation][14];
                int16_t transports = (int16_t)merchantmen + (int16_t)ovl13_unit_type_counts[nation][15];
                int16_t pick_this_ship = 0;

                if (transports >= 2 && merchantmen != 0) {
                    if (u->type == 14) {
                        pick_this_ship = 1;
                    }
                } else if (u->type == 13 && ovl13_unit_type_counts[nation][13] > 1) {
                    pick_this_ship = 1;
                }
                if (pick_this_ship != 0) {
                    u->flags = (uint8_t)(u->flags | 32);
                    assigned_explorer_ship = 1;
                }
            }

            if (check_bounds_2d((uint8_t)ux, (uint8_t)uy) == 0) {
                u->order = 1;
            } else {
                uint8_t coarse_flag = (colony_owner_is_alive((uint8_t)unit_index) != 0) ? 5 : 1;
                ovl13_coarse_occupied[(ux >> 2) * 18 + (uy >> 2)] |= coarse_flag;

                if (u->order == 3 || u->order == 2 || u->order == 1 ||
                    (u->order >= 10 && u->sprite != 49)) {
                    u->order = 0;
                }
                if (evaluate_ai_tile(ux, uy, nation, 1) >= 0) {
                    u->order = 10;
                }
                if (check_tile_is_ocean((uint8_t)ux, (uint8_t)uy) != 0 && !ovl13_is_ship_type(u->type)) {
                    u->order = 1;
                }
            }
        } else {
            if (!ovl13_is_ship_type(u->type)) {
                continue;
            }
            if (u->type == 17 && (ovl13_game_options_low & 1) == 0) {
                continue;
            }
            if (((uint16_t)u->owner & (uint16_t)(16u << nation)) == 0) {
                continue;
            }
            if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)(u->owner & 0x0F)) & 96) == 32 ||
                u->type == 16) {
                insert_ai_priority_entry(nation, u->x, u->y, 0, 3);
            }
        }
    }

    reset_ai_candidates();
    ovl13_invasion_region_mask = 0;
    ovl13_settlement_region_mask = 0;

    /* Pass 2: evaluate foreign colonies (targets/blockades) and own colonies (exports/garrisons). */
    for (entry_index = 0; entry_index < (int16_t)colony_count; ++entry_index) {
        struct Ovl13Colony *col;

        select_colony((uint8_t)entry_index);
        col = ovl13_selected_colony;

        if ((int16_t)col->nation != nation) {
            int16_t col_region = find_colony_at_tile(col->x, col->y);
            int16_t skip_hostile_checks = 0;

            if ((int16_t)difficulty * ovl13_turn_word <= 180 && nation < 4) {
                if ((screen_read_d(col->x, col->y) & (uint8_t)(16u << nation)) == 0 &&
                    col->nation < 4 && ovl13_players[col->nation].control == 0) {
                    skip_hostile_checks = 1;
                }
            }

            if (skip_hostile_checks == 0) {
                int16_t at_peace = ((colony_flag_byte_get((uint8_t)nation, col->nation) & 72) == 64) ? 1 : 0;

                if ((ovl13_region_owned_colonies[nation][col_region] +
                     ovl13_region_owned_units[nation][col_region]) != 0 &&
                    (((uint8_t)entry_index + (uint8_t)ovl13_turn_word) & 3) != 0) {
                    int16_t stack_head = find_or_report_unit_at_tile(col->x, col->y);
                    int16_t strength = (int16_t)(get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_COUNT_ALL) + col->population);
                    if (strength > (int16_t)((int16_t)turn / -50) + 6) {
                        insert_ai_priority_entry(nation, col->x, col->y, 4, at_peace ? 3 : 5);
                    }
                }

                if (at_peace != 0) {
                    continue;
                }

                {
                    int16_t stack_head = find_or_report_unit_at_tile(col->x, col->y);
                    if ((col->production_bonus_flags & 64) != 0) {
                        if (((stack_head + (int16_t)turn) % 4) != 0 ||
                            get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_SUM_SHIP_CARGO) != 0) {
                            int16_t best_ocean_adj = 0;
                            int16_t best_x = 0;
                            int16_t best_y = 0;
                            int16_t dy;
                            int16_t dx;

                            (void)get_colony_flag_bit_cur(1);
                            for (dy = -2; dy <= 2; ++dy) {
                                for (dx = -2; dx <= 2; ++dx) {
                                    int16_t tx;
                                    int16_t ty;
                                    int16_t ocean_adj = 0;
                                    int16_t d;

                                    if (dx == 0 && dy == 0) {
                                        continue;
                                    }
                                    if (ovl13_abs16(dx) != 2 && ovl13_abs16(dy) != 2) {
                                        continue;
                                    }
                                    tx = (int16_t)(col->x + dx);
                                    ty = (int16_t)(col->y + dy);
                                    if (check_bounds_2d((uint8_t)tx, (uint8_t)ty) == 0 ||
                                        check_tile_is_ocean((uint8_t)tx, (uint8_t)ty) == 0 ||
                                        screen_read_c_nibble((uint8_t)tx, (uint8_t)ty) != 1) {
                                        continue;
                                    }
                                    for (d = 0; d < 8; ++d) {
                                        int16_t nx = (int16_t)(tx + ovl13_neighbor_dx[d]);
                                        int16_t ny = (int16_t)(ty + ovl13_neighbor_dy[d]);
                                        if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) != 0 &&
                                            check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) != 0 &&
                                            screen_read_c_nibble((uint8_t)nx, (uint8_t)ny) == 1 &&
                                            ovl13_abs16((int16_t)(nx - col->x)) <= 1 &&
                                            ovl13_abs16((int16_t)(ny - col->y)) <= 1) {
                                            ++ocean_adj;
                                        }
                                    }
                                    if (ocean_adj > best_ocean_adj) {
                                        best_ocean_adj = ocean_adj;
                                        best_x = tx;
                                        best_y = ty;
                                    }
                                }
                            }
                            if (best_ocean_adj > 0) {
                                int16_t prio = (int16_t)((col->population + 4) >> 3);
                                if (prio > 2) {
                                    prio = 2;
                                }
                                insert_ai_priority_entry(nation, best_x, best_y, 0, (int16_t)(prio + 2));
                            }
                        }
                    }
                }
            }

            /* Amphibious invasion / overseas settlement scoring for this foreign colony's region. */
            if ((int16_t)difficulty * ovl13_turn_word <= 200 && nation < 4) {
                if ((screen_read_d(col->x, col->y) & (uint8_t)(16u << nation)) == 0) {
                    continue;
                }
            }

            {
                int16_t want_invasion = 0;
                int16_t want_settle = 0;

                if (ovl13_region_owned_colonies[col->nation][col_region] > ovl13_region_owned_colonies[nation][col_region] &&
                    ovl13_region_colonists[col->nation][col_region] >= 8) {
                    want_invasion = 1;
                }
                if (ovl13_region_owned_colonies[nation][col_region] == 0 &&
                    ovl13_region_colonists[col->nation][col_region] < 8) {
                    want_settle = 1;
                }
                if (want_invasion == 0 && want_settle == 0) {
                    continue;
                }

                {
                    int16_t best_score = -99;
                    int16_t best_x = col->x;
                    int16_t best_y = col->y;
                    int16_t dx;
                    int16_t dy;

                    for (dx = -3; dx <= 3; ++dx) {
                        for (dy = -3; dy <= 3; ++dy) {
                            int16_t tx = (int16_t)(col->x + dx);
                            int16_t ty = (int16_t)(col->y + dy);
                            int16_t land_adj = 0;
                            int16_t d;

                            if (check_tile_is_ocean((uint8_t)tx, (uint8_t)ty) == 0 ||
                                screen_read_c_nibble((uint8_t)tx, (uint8_t)ty) != 1) {
                                continue;
                            }
                            for (d = 0; d < 8; ++d) {
                                int16_t nx = (int16_t)(tx + ovl13_neighbor_dx[d]);
                                int16_t ny = (int16_t)(ty + ovl13_neighbor_dy[d]);
                                if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) == 0 &&
                                    find_colony_at_tile((uint8_t)nx, (uint8_t)ny) == col_region) {
                                    ++land_adj;
                                }
                            }
                            if (land_adj != 0) {
                                int16_t score = (int16_t)((ovl13_abs16(dx) + ovl13_abs16(dy) + land_adj) << 1);
                                if (score >= best_score) {
                                    best_score = score;
                                    best_x = tx;
                                    best_y = ty;
                                }
                            }
                        }
                    }

                    if (best_score <= 0 || get_colony_owner_at_tile((uint8_t)best_x, (uint8_t)best_y) >= 0) {
                        continue;
                    }

                    if (want_invasion != 0) {
                        ovl13_invasion_region_mask = (uint16_t)(ovl13_invasion_region_mask | (uint16_t)(1u << col_region));
                    } else {
                        ovl13_settlement_region_mask = (uint16_t)(ovl13_settlement_region_mask | (uint16_t)(1u << col_region));
                    }

                    {
                        int16_t prio = want_invasion ? 3 : 2;
                        int16_t total_cols = (int16_t)(
                            ovl13_region_owned_colonies[0][col_region] +
                            ovl13_region_owned_colonies[1][col_region] +
                            ovl13_region_owned_colonies[2][col_region] +
                            ovl13_region_owned_colonies[3][col_region]
                        );
                        int16_t stack_head;
                        int16_t strength;

                        if (col->nation < 4 && ovl13_players[col->nation].control == 0) {
                            ++prio;
                            if (total_cols == (int16_t)ovl13_region_owned_colonies[col->nation][col_region]) {
                                if (ovl13_region_sizes[col_region] >= 16) {
                                    ++prio;
                                }
                                if (ovl13_region_sizes[col_region] >= 64) {
                                    ++prio;
                                }
                            }
                        }
                        if ((total_cols << 4) > ovl13_region_sizes[col_region]) {
                            --prio;
                        }
                        if ((colony_flag_byte_get((uint8_t)nation, col->nation) & 96) == 32) {
                            ++prio;
                        }
                        if ((int16_t)turn < 150) {
                            prio <<= 1;
                        }

                        stack_head = find_or_report_unit_at_tile(col->x, col->y);
                        strength = (int16_t)(get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_COUNT_ALL) + col->population);
                        if (strength <= (int16_t)((int16_t)turn / -50) + 6) {
                            want_invasion = 0;
                            want_settle = 0;
                        }

                        if (want_invasion != 0 || want_settle != 0) {
                            insert_ai_priority_entry(nation, best_x, best_y, want_invasion ? 7 : 1, prio);
                        }
                    }
                }
            }
        } else {
            /* Own colony: update coarse map, coastal export candidate, and garrison requests. */
            int32_t export_value = 0;
            int16_t holds_needed = 0;
            int16_t has_military_pickup = 0;
            int16_t has_export = 0;
            int16_t diff_mult;
            int16_t col_region;
            int16_t stack_head;
            int16_t scan_unit;
            int16_t cargo;

            ovl13_coarse_occupied[(col->x >> 2) * 18 + (col->y >> 2)] |= 2;
            if ((ovl13_colonies[entry_index].production_bonus_flags & 64) == 0) {
                continue;
            }

            if ((col->threat_flags & 3) != 0) {
                insert_ai_priority_entry(nation, col->x, col->y, 0, (col->threat_flags & 2) ? 8 : 5);
            }

            diff_mult = get_difficulty_multiplier();
            col_region = find_colony_at_tile(col->x, col->y);
            stack_head = find_or_report_unit_at_tile(col->x, col->y);

            for (scan_unit = stack_head; scan_unit >= 0; scan_unit = get_unit_next_link((uint8_t)scan_unit)) {
                const struct Ovl13Unit *su = &ovl13_units[scan_unit];
                if (su->type == 2 && (col->threat_flags & 0x80) == 0) {
                    ++holds_needed;
                    has_export = 1;
                    export_value += 800;
                }
                if (ovl13_region_posture[nation][col_region] == 0 &&
                    !ovl13_is_ship_type(su->type) &&
                    ovl13_unit_types[su->type].combat_attack_base > 1 &&
                    su->sprite != 71 && su->sprite != 65) {
                    has_military_pickup = 1;
                    has_export = 1;
                    export_value += 1500;
                    ++holds_needed;
                }
            }

            for (cargo = 0; cargo < 16; ++cargo) {
                int16_t qty = col->stock[cargo];
                int16_t clamped;
                int16_t cargo_holds;

                if (qty >= diff_mult) {
                    qty <<= 1;
                } else if (cargo == CARGO_HORSES) {
                    qty = (int16_t)(qty + (25 - diff_mult));
                    if (qty < 0) {
                        qty = 0;
                    }
                }
                clamped = (qty > diff_mult) ? diff_mult : qty;
                cargo_holds = (int16_t)((clamped + 25) / 100);

                if (cargo == CARGO_FOOD || cargo == CARGO_LUMBER || cargo == CARGO_GOODS) {
                    continue;
                }
                if (cargo == CARGO_TOOLS || cargo == CARGO_MUSKETS) {
                    if ((col->export_mask & (uint16_t)(1u << cargo)) == 0) {
                        continue;
                    }
                    qty = (int16_t)(qty - 100);
                }
                if (qty >= 75) {
                    has_export = 1;
                }
                if (qty >= 0) {
                    export_value += (int32_t)ovl13_cargo_prices[nation][cargo] * (int32_t)qty;
                    holds_needed = (int16_t)(holds_needed + cargo_holds);
                }
            }

            if (has_export != 0) {
                ++ovl13_cargo_demand_counter[nation];
                export_value += (int32_t)((int16_t)col->supply_priority << 3);
                if (export_value > 32767) {
                    export_value = 32767;
                }
                insert_ai_candidate(entry_index, (int16_t)export_value, holds_needed, has_military_pickup);
            }

            if (col->garrison_deficit > 0) {
                int16_t defenders = get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_NONSHIP_ATTACK_COUNT);
                int16_t pass;

                if ((int16_t)col->garrison_deficit > defenders) {
                    int16_t prio = ((int16_t)col->nation == nation)
                        ? (int16_t)(col->garrison_deficit - defenders + 2)
                        : 2;
                    insert_ai_priority_entry(nation, col->x, col->y, 3, prio);
                }

                for (pass = 0; pass < 5 && col->garrison_deficit > 0; ++pass) {
                    for (scan_unit = stack_head; scan_unit >= 0 && col->garrison_deficit > 0; scan_unit = get_unit_next_link((uint8_t)scan_unit)) {
                        struct Ovl13Unit *su = &ovl13_units[scan_unit];
                        int16_t match = 0;
                        if (pass == 0 && su->type == 11) {
                            match = 1;
                        } else if (pass == 1 && su->type == 1 && su->profession != PROF_VETERAN_SOLDIER) {
                            match = 1;
                        } else if (pass == 2 && su->type == 1 && su->profession == PROF_VETERAN_SOLDIER) {
                            match = 1;
                        } else if (pass == 3 && su->type == 4 && su->profession != PROF_VETERAN_SOLDIER) {
                            match = 1;
                        } else if (pass == 4 && su->type == 4 && su->profession == PROF_VETERAN_SOLDIER) {
                            match = 1;
                        }
                        if (match != 0) {
                            --col->garrison_deficit;
                            if (col->defense_extra != 0) {
                                --col->defense_extra;
                            }
                            su->sprite = 65;
                        }
                    }
                }
            }
        }
    }

    /* Pass 3: evaluate Indian villages for hostility targets and overseas landings. */
    for (entry_index = 0; entry_index < (int16_t)tribe_count; ++entry_index) {
        struct Ovl13Tribe *tr;
        int16_t tr_region;
        int16_t alarm;

        set_colony_by_route((uint8_t)entry_index);
        tr = ovl13_selected_tribe;
        tr_region = find_colony_at_tile(tr->x, tr->y);
        alarm = (int16_t)get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)nation);
        tribe_region_pop[ovl13_current_native_nation][tr_region] =
            (int16_t)(tribe_region_pop[ovl13_current_native_nation][tr_region] + tr->population);

        if ((ovl13_region_owned_colonies[nation][tr_region] +
             ovl13_region_owned_units[nation][tr_region]) != 0) {
            if (alarm >= 75 || (colony_flag_byte_get((uint8_t)nation, (uint8_t)ovl13_current_native_nation_plus4) & 2) != 0) {
                insert_ai_priority_entry(nation, tr->x, tr->y, 4, (tr->mission < 0) ? 2 : 4);
            }
        }

        if ((ovl13_invasion_region_mask & (uint16_t)(1u << tr_region)) == 0 &&
            (ovl13_settlement_region_mask & (uint16_t)(1u << tr_region)) == 0 &&
            ovl13_region_owned_colonies[nation][tr_region] == 0) {
            int16_t best_x = -1;
            int16_t best_y = -1;
            int16_t best_land = -1;
            int16_t d1;

            for (d1 = 0; d1 < 8; ++d1) {
                int16_t tx = (int16_t)(tr->x + ovl13_neighbor_dx[d1]);
                int16_t ty = (int16_t)(tr->y + ovl13_neighbor_dy[d1]);
                int16_t land_adj = 0;
                int16_t d2;

                if (check_tile_is_ocean((uint8_t)tx, (uint8_t)ty) == 0 ||
                    screen_read_c_nibble((uint8_t)tx, (uint8_t)ty) != 1) {
                    continue;
                }
                for (d2 = 0; d2 < 8; ++d2) {
                    int16_t nx = (int16_t)(tx + ovl13_neighbor_dx[d2]);
                    int16_t ny = (int16_t)(ty + ovl13_neighbor_dy[d2]);
                    if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) == 0 &&
                        find_colony_at_tile((uint8_t)nx, (uint8_t)ny) == tr_region) {
                        ++land_adj;
                    }
                }
                if (land_adj > best_land) {
                    best_land = land_adj;
                    best_x = tx;
                    best_y = ty;
                }
            }

            if (best_x > 0) {
                insert_ai_priority_entry(nation, best_x, best_y, 1, 2);
                ovl13_settlement_region_mask = (uint16_t)(ovl13_settlement_region_mask | (uint16_t)(1u << tr_region));
            }
        }
    }

    /* Pass 4: compute per-region strategic posture and foreign enemy pressure. */
    for (region_index = 0; region_index < 16; ++region_index) {
        int16_t threat_high = 0;
        int16_t threat_low = 0;
        int16_t total_pop = 0;
        int16_t total_cols = 0;
        int16_t other;
        int16_t enemy_units;

        for (other = 0; other < 4; ++other) {
            uint8_t cols = ovl13_region_owned_colonies[other][region_index];
            total_pop = (int16_t)(total_pop + ovl13_region_colonists[other][region_index]);
            total_cols = (int16_t)(total_cols + cols);

            if (other == nation) {
                continue;
            }
            if (cols == 0 && ovl13_region_owned_units[other][region_index] == 0) {
                continue;
            }
            if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)other) & 96) != 32 &&
                (colony_flag_byte_get((uint8_t)nation, (uint8_t)other) & 72) == 64) {
                continue;
            }
            if (ovl13_region_land_defense[nation][region_index] <= ovl13_region_land_defense[other][region_index] &&
                ovl13_region_owned_colonies[nation][region_index] != 0) {
                ++threat_high;
            } else {
                ++threat_low;
            }
        }

        for (other = 4; other < 12; ++other) {
            int16_t pop;
            colony_set_current((uint8_t)(other - 4));
            pop = tribe_region_pop[ovl13_current_native_nation][region_index];
            total_pop = (int16_t)(total_pop + (pop << 1));

            if (ovl13_native_region_defense[ovl13_current_native_nation][region_index] == 0 && pop == 0) {
                continue;
            }
            if (get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)nation) < 75 &&
                (colony_flag_byte_get((uint8_t)nation, (uint8_t)other) & 2) == 0) {
                continue;
            }
            if (ovl13_region_land_defense[nation][region_index] <= ovl13_native_region_defense[ovl13_current_native_nation][region_index] &&
                ovl13_region_owned_colonies[nation][region_index] != 0) {
                ++threat_high;
            } else {
                ++threat_low;
            }
        }

        if (((int16_t)ovl13_region_owned_colonies[nation][region_index] + total_cols) * 20 > ovl13_region_sizes[region_index]) {
            ovl13_region_posture[nation][region_index] = 0;
        } else {
            ovl13_region_posture[nation][region_index] = 6;
        }
        if (threat_low != 0) {
            ovl13_region_posture[nation][region_index] = 4;
        }
        if (threat_high != 0) {
            ovl13_region_posture[nation][region_index] = 3;
        }
        if (ovl13_region_owned_units[nation][region_index] == 0 &&
            ovl13_region_owned_colonies[nation][region_index] == 0) {
            ovl13_region_posture[nation][region_index] = 4;
        }

        for (i = 0; i < (int16_t)colony_count; ++i) {
            struct Ovl13Colony *col;
            select_colony((uint8_t)i);
            col = ovl13_selected_colony;
            if ((int16_t)col->nation == nation) {
                continue;
            }
            if (find_colony_at_tile(col->x, col->y) == region_index) {
                if ((int16_t)ovl13_region_enemy_pressure[region_index] < (int16_t)col->population) {
                    ovl13_region_enemy_pressure[region_index] = (uint8_t)col->population;
                }
            }
        }

        enemy_units = 0;
        for (other = 0; other < 4; ++other) {
            if (other != nation) {
                enemy_units = (int16_t)(enemy_units + ovl13_region_owned_units[other][region_index]);
            }
        }
        if (enemy_units > 4) {
            enemy_units = 4;
        }
        if ((int16_t)ovl13_region_enemy_pressure[region_index] < enemy_units) {
            ovl13_region_enemy_pressure[region_index] = (uint8_t)enemy_units;
        }
    }

    /* Pass 5: assign idle/garrisoned units to highest-value reachable priority targets. */
    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        struct Ovl13Unit *u = &ovl13_units[unit_index];
        int16_t ux;
        int16_t uy;
        int16_t unit_region;
        int16_t best_cost = 9999;
        int16_t best_entry = -1;

        if ((int16_t)(u->owner & 0x0F) != nation || u->sprite == 65) {
            continue;
        }
        if (u->order < 10) {
            u->sprite = 63;
        }
        if (u->order != 0 && u->order != 5 && u->order != 6) {
            continue;
        }
        if (u->sprite == 116 || u->sprite == 105) {
            u->sprite = 63;
        }

        ux = u->x;
        uy = u->y;
        unit_region = find_colony_at_tile((uint8_t)ux, (uint8_t)uy);

        if (u->type == 1 || u->type == 4) {
            uint8_t local_units = ovl13_region_owned_units[nation][unit_region];
            if (local_units < 2) {
                continue;
            }
            if (local_units < 3 && ovl13_region_owned_colonies[nation][unit_region] == 0) {
                continue;
            }
        }

        for (entry_index = 0; entry_index < 64; ++entry_index) {
            const struct Ovl13AiPriority *pe = &ovl13_priority_table[nation][entry_index];
            int16_t target_region;
            int16_t dist;
            int16_t cost;

            if (pe->category == 255) {
                continue;
            }
            if ((ovl13_unit_types[u->type].ai_flags & (uint8_t)(1u << pe->category)) == 0) {
                continue;
            }
            target_region = find_colony_at_tile((uint8_t)(int8_t)pe->x, (uint8_t)(int8_t)pe->y);
            if (target_region != unit_region && !ovl13_is_ship_type(u->type)) {
                continue;
            }
            if (pe->category == 1 && (u->flags & 4) == 0) {
                continue;
            }
            if (pe->category == 7 && (u->flags & 8) == 0) {
                continue;
            }

            dist = calc_weighted_distance_a((uint8_t)ux, (uint8_t)uy, (uint8_t)(int8_t)pe->x, (uint8_t)(int8_t)pe->y);
            cost = (int16_t)((priority_weights[entry_index] * dist) / (pe->priority + 1));

            if ((u->order == 5 || u->order == 6) && !ovl13_is_ship_type(u->type)) {
                if (get_indian_nation_at_tile((uint8_t)ux, (uint8_t)uy) >= 0) {
                    continue;
                }
                if (pe->priority <= 2) {
                    continue;
                }
                if (pe->priority * base_weight < cost && priority_weights[entry_index] != base_weight) {
                    continue;
                }
            }

            if (cost < best_cost && ((pe->priority * 3) >> 1) >= (cost / base_weight)) {
                best_cost = cost;
                best_entry = entry_index;
            }
        }

        if (best_entry >= 0) {
            const struct Ovl13AiPriority *chosen = &ovl13_priority_table[nation][best_entry];
            u->sprite = 49;
            if (chosen->category == 1) {
                u->sprite = 116;
            } else if (chosen->category == 7) {
                u->sprite = 105;
            }
            u->order = 11;
            u->goto_x = chosen->x;
            u->goto_y = chosen->y;
            if (chosen->category != 4) {
                ++priority_weights[best_entry];
            }
        }
    }
}

/* 22. Assign goto order (11), AI role tag `sprite`, and destination `(target_x, target_y)`. */
void assign_unit_order_destination(int16_t unit_index, int16_t sprite, int16_t target_x, int16_t target_y) {
    struct Ovl13Unit *u = &ovl13_units[unit_index];

    u->sprite = (uint8_t)sprite;
    u->order = 11;
    u->goto_x = (uint8_t)target_x;
    u->goto_y = (uint8_t)target_y;
}

/* 23. Per-unit AI decision engine: garrisoning, scouting, colony founding,
 * cargo/passenger transport, treasure/missionary handling, and tactical moves. */
int16_t plan_ai_unit_turn(int16_t unit_index) {
    struct Ovl13Unit *u = &ovl13_units[unit_index];
    int16_t nation = (int16_t)(u->owner & 0x0F);
    int16_t keep_in_garrison = 0;
    int16_t search_age = 0;
    int16_t trace_enabled = 0;
    int16_t unit_x;
    int16_t unit_y;
    int16_t next_direction = 8;
    int16_t unit_type;
    int16_t special_sprite_flag;
    int16_t nearest_colony;
    int16_t nearest_colony_range;
    int16_t own_colony;
    int16_t own_colony_range;
    int16_t own_colony_region;
    int16_t nearest_tribe;
    int16_t nearest_tribe_range;
    int16_t percent_tier;
    int16_t tribe_alarm_for_nation;
    int16_t is_ship;
    int16_t terrain_type;
    int16_t on_water_terrain;
    int16_t tile_flag_river;
    int16_t tile_flag_road;
    int16_t unit_region;
    int16_t region_posture;
    int16_t colony_desire;
    int16_t want_found_colony;
    int16_t can_trade_cargo;
    int16_t can_carry_units;
    int16_t matching_priority;
    int16_t total_pax = 0;
    int16_t founder_pax = 0;
    int16_t combat_pax = 0;
    int16_t vet_pax = 0;
    int16_t scout_pax = 0;
    int16_t other_pax = 0;
    int16_t disembark_mask = 0;
    int16_t best_is_attack = 0;
    int16_t any_combat_candidate = 0;
    int16_t direction_index;
    int16_t d;

    if (u->order != 0 && u->order != 5 && u->order != 6 && u->order < 10) {
        goto finalize_order;
    }

    unit_x = u->x;
    unit_y = u->y;
    unit_type = u->type;

    if (check_bounds_2d((uint8_t)unit_x, (uint8_t)unit_y) == 0) {
        u->sprite = 64;
        goto finalize_order;
    }

    special_sprite_flag = (u->sprite == 116 || u->sprite == 105) ? 1 : 0;
    (void)check_entity_at_or_adjacent((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)nation);

    nearest_colony = find_nearest_colony((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)-1, (uint8_t)-1);
    nearest_colony_range = nearest_colony_distance;
    (void)find_colony_at_tile(ovl13_selected_colony->x, ovl13_selected_colony->y);

    own_colony = find_nearest_colony((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)nation, (uint8_t)-1);
    own_colony_range = nearest_colony_distance;
    if (own_colony >= 0) {
        own_colony_region = find_colony_at_tile(ovl13_selected_colony->x, ovl13_selected_colony->y);
    } else {
        own_colony_region = -2;
    }

    nearest_tribe = assign_related(unit_x, unit_y, -1, -1);
    nearest_tribe_range = nearest_colony_distance;
    (void)find_colony_at_tile(ovl13_selected_tribe->x, ovl13_selected_tribe->y);
    percent_tier = get_percent_tier((uint8_t)get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)nation));
    tribe_alarm_for_nation = ovl13_selected_tribe->nation_alarm[nation];

    (void)find_nearest_colony((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)nation, (uint8_t)-2);

    is_ship = ovl13_is_ship_type((uint8_t)unit_type);
    terrain_type = get_terrain_type_ex((uint8_t)unit_x, (uint8_t)unit_y);
    on_water_terrain = (terrain_type == 25 || terrain_type == 26) ? 1 : 0;
    tile_flag_river = (int16_t)(screen_read_a((uint8_t)unit_x, (uint8_t)unit_y) & 64);
    tile_flag_road = (int16_t)(screen_read_b((uint8_t)unit_x, (uint8_t)unit_y) & 10);

    unit_region = find_colony_at_tile((uint8_t)unit_x, (uint8_t)unit_y);
    region_posture = (unit_region >= 0) ? (int16_t)ovl13_region_posture[nation][unit_region] : 5;
    (void)get_tile_resource_type((uint8_t)unit_x, (uint8_t)unit_y);
    colony_desire = score_ai_colony_tile(nation, unit_index);

    /* Determine whether this unit should consider founding a colony. */
    want_found_colony = (u->type == 2 || u->type == 0) ? 1 : 0;
    if (u->profession == PROF_INDIAN_CONVERT) {
        want_found_colony = 0;
    }

    if (u->type == 1 || u->type == 4) {
        if (u->order == 0) {
            want_found_colony = 1;
        }
        if (u->order == 11 &&
            calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, u->goto_x, u->goto_y) > 12) {
            want_found_colony = 1;
        }
        if (score_ai_nation_relationship(nation, unit_region) > 2) {
            want_found_colony = 1;
        }
        if (evaluate_ai_tile(unit_x, unit_y, nation, 0) >= 0) {
            want_found_colony = 0;
        }
        if (u->profession == PROF_VETERAN_SOLDIER) {
            want_found_colony = 0;
        }
        if (ovl13_region_owned_colonies[nation][unit_region] == 0 &&
            ovl13_region_land_attack[nation][unit_region] < 8) {
            want_found_colony = 1;
        }
        if (u->type == 4 && (ovl13_region_flags[unit_region] & 4) != 0) {
            want_found_colony = 0;
        }
    }

    if (u->type == 5) {
        if (u->sprite == 50) {
            want_found_colony = 1;
        }
        if (region_posture == 0) {
            want_found_colony = 0;
        }
        if (ovl13_region_owned_colonies[nation][unit_region] == 0 && ((int16_t)turn % 15) == 0) {
            want_found_colony = 1;
        }
        if (own_colony_range > 12 && nearest_colony_range > 2) {
            want_found_colony = 1;
        }
        if (evaluate_ai_tile(unit_x, unit_y, nation, 0) >= 0 || (int16_t)year > 1650) {
            want_found_colony = 0;
        }
    }

    if (!is_ship &&
        ovl13_unit_types[u->type].combat_attack_base > 1 &&
        (int8_t)u->colony_id < 0 &&
        own_colony_range <= 8 &&
        own_colony_region == unit_region) {
        u->colony_id = (uint8_t)own_colony;
    }

    want_found_colony = (want_found_colony != 0 && colony_desire != 0) ? 1 : 0;
    if (u->type == 0 && own_colony_range == 0) {
        select_colony((uint8_t)own_colony);
        if ((ovl13_selected_colony->threat_flags & 16) != 0) {
            want_found_colony = 0;
        }
    }
    if (want_found_colony != 0 && unit_region >= 0) {
        int16_t quota_limit = (u->type == 0) ? 2 : 3;
        ++ovl13_region_founder_quota[unit_region];
        if (quota_limit < (int16_t)ovl13_region_founder_quota[unit_region]) {
            want_found_colony = 0;
        }
    }
    if ((ovl13_game_options_low & 1) != 0) {
        want_found_colony = 0;
    }

    /* Classify ship trade vs military-transport roles. */
    can_trade_cargo = 1;
    if (u->type == 18) {
        can_trade_cargo = 0;
    }
    if (u->type == 17) {
        int16_t civil_capacity = (int16_t)(
            (int16_t)ovl13_census_ship_capacity[nation] -
            (int16_t)ovl13_unit_type_counts[nation][17] * 3 -
            (int16_t)ovl13_unit_type_counts[nation][16]
        );
        if (civil_capacity >= 4 || find_adjacent_colony_owner((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)nation) != 0) {
            can_trade_cargo = 0;
        }
    }
    if (u->type == 16) {
        can_trade_cargo = (ovl13_threat2_colonies > 1 || ovl13_threat2_population > 6) ? 1 : 0;
    }
    can_carry_units = can_trade_cargo;
    if (u->type == 18 && ((unit_index & 1) != 0 || ovl13_unit_type_counts[nation][18] == 1)) {
        can_carry_units = 1;
    }

    /* AI1: Garrison duty for land combat units standing inside an own colony. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai1, 0, 0, 0);
    }
    if (!is_ship &&
        ovl13_unit_types[u->type].combat_attack_base > 1 &&
        u->type != 4 &&
        u->type != 8 &&
        own_colony_range == 0) {
        select_colony((uint8_t)own_colony);
        if (ovl13_selected_colony->garrison_deficit > 0 || u->sprite == 65) {
            int16_t defenders = 0;
            int16_t scan = find_unit_chain_tail_a((uint8_t)unit_index);
            while (scan >= 0) {
                uint8_t st = ovl13_units[scan].type;
                if (!ovl13_is_ship_type(st) &&
                    ovl13_unit_types[st].combat_attack_base > 1 &&
                    st != 4 && st != 8) {
                    ++defenders;
                }
                scan = get_unit_next_link((uint8_t)scan);
            }
            if (u->sprite == 65) {
                goto stay_here;
            }
            if (defenders <= 1) {
                goto lock_garrison_and_stay;
            }
            keep_in_garrison = 1;
            goto evaluate_tactical_moves;
        }
    }

    /* AI2: Recall pioneers/combat units to own colony when region is fully developed. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai2, 0, 0, 0);
    }
    if (region_posture == 0 &&
        special_sprite_flag == 0 &&
        !is_ship &&
        (u->type == 2 || ovl13_unit_types[u->type].combat_attack_base > 1) &&
        own_colony_region == unit_region) {
        if (own_colony_range != 0) {
            select_colony((uint8_t)own_colony);
            assign_unit_order_destination(unit_index, 86, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
        u->sprite = 86;
        goto stay_here;
    }

    /* AI3: Scout enters adjacent unvisited peaceful Indian village. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai3, 0, 0, 0);
    }
    if (u->type == 5 &&
        nearest_tribe_range == 1 &&
        (ovl13_selected_tribe->state & 8) == 0 &&
        percent_tier < 25 &&
        tribe_alarm_for_nation == 0) {
        next_direction = ovl_19_thunk_259C(
            (int16_t)(ovl13_selected_tribe->x - unit_x),
            (int16_t)(ovl13_selected_tribe->y - unit_y)
        );
        u->sprite = 76;
        goto apply_direction;
    }

    /* AI4: Free colonist / indentured servant trains at adjacent Indian village. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai4, 0, 0, 0);
    }
    if (colony_owner_is_alive((uint8_t)unit_index) != 0 &&
        ovl13_unit_types[u->type].combat_attack_base <= 1 &&
        u->type != 5 &&
        u->type != 3 &&
        (u->profession == PROF_FREE_COLONIST_ALT || u->profession == PROF_INDENTURED_SERVANT) &&
        nearest_tribe_range == 1 &&
        (ovl13_selected_tribe->state & 2) == 0 &&
        percent_tier < 25 &&
        tribe_alarm_for_nation < 64) {
        next_direction = ovl_19_thunk_259C(
            (int16_t)(ovl13_selected_tribe->x - unit_x),
            (int16_t)(ovl13_selected_tribe->y - unit_y)
        );
        u->sprite = 76;
        goto apply_direction;
    }

    /* AI5: Colony site evaluation for prospective founders. */
    matching_priority = highest_matching_ai_priority(nation, unit_x, unit_y, 6);
    if (want_found_colony != 0) {
        clear_nearby_ai_local_entries(nation, 6, unit_x, unit_y, 0);
    }

search_colony_site:
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai5, 0, 0, 0);
    }
    if (want_found_colony != 0) {
        if (u->cargo_hold_1 != 0) {
            --u->cargo_hold_1;
            goto after_colony_site_search;
        }
        u->cargo_hold_2 = 255;
        if (colony_desire != 0 && u->cargo_hold_0 < 127) {
            ++u->cargo_hold_0;
        }
        search_age = (int16_t)((ovl13_region_enemy_pressure[unit_region] << 3) + u->cargo_hold_0);
    }

    if (want_found_colony != 0) {
        int16_t best_site_score = -999;
        int16_t best_raw_yield = 0;
        int16_t best_site_x = 0;
        int16_t best_site_y = 0;
        int16_t age_shift = 3;
        int16_t radius = 3;
        int16_t cy;
        int16_t cx;

        next_direction = 8;
        if (ovl13_region_tile_counts[unit_region] <= 8) {
            age_shift = 0;
        } else if (ovl13_region_tile_counts[unit_region] <= 24) {
            age_shift = 1;
        } else if (ovl13_region_tile_counts[unit_region] <= 48) {
            age_shift = 2;
        }

        if (search_age >= 32) {
            radius = 2;
        }
        if (search_age >= 64) {
            radius = 1;
        }

        for (cy = (int16_t)(unit_y - radius); cy <= (int16_t)(unit_y + radius); ++cy) {
            for (cx = (int16_t)(unit_x - radius); cx <= (int16_t)(unit_x + radius); ++cx) {
                int16_t tile_owner;
                int16_t raw_yield;
                int16_t score;
                int16_t has_ocean;
                int16_t clear_of_founders;
                int16_t k;

                if (check_bounds_2d((uint8_t)cx, (uint8_t)cy) == 0) {
                    continue;
                }
                tile_owner = check_tile_has_tribe((uint8_t)cx, (uint8_t)cy);
                if (tile_owner >= 0 && tile_owner != nation) {
                    continue;
                }
                if (find_colony_at_tile((uint8_t)cx, (uint8_t)cy) != unit_region) {
                    continue;
                }

                raw_yield = (int16_t)(screen_read_d((uint8_t)cx, (uint8_t)cy) & 0x0F);
                score = (int16_t)(raw_yield << 2);
                if (cx == 0 && cy == 0) {
                    score = (int16_t)(score + 16);
                }
                if (get_terrain_type_ex((uint8_t)cx, (uint8_t)cy) == 27) {
                    continue;
                }

                has_ocean = find_best_adjacent_terrain((uint8_t)cx, (uint8_t)cy);
                if (has_ocean != 0 &&
                    screen_read_c_nibble((uint8_t)best_adjacent_x, (uint8_t)best_adjacent_y) != 1) {
                    has_ocean = 0;
                }
                if (has_ocean == 0) {
                    continue;
                }

                (void)find_nearest_colony((uint8_t)cx, (uint8_t)cy, (uint8_t)-1, (uint8_t)unit_region);
                if (ovl13_current_colony_index >= 0) {
                    if (nearest_colony_distance <= 1) {
                        continue;
                    }
                    if ((int16_t)ovl13_selected_colony->nation == nation) {
                        if (nearest_colony_distance == 2) {
                            continue;
                        }
                        if (nearest_colony_distance < 9) {
                            int16_t gap = (int16_t)(9 - nearest_colony_distance);
                            score = (int16_t)(score - gap * gap);
                        }
                    } else {
                        int16_t min_sep = (ovl13_region_owned_colonies[nation][unit_region] >= 1) ? 7 : 5;
                        if (nearest_colony_distance == 2) {
                            score = (int16_t)(score - 20);
                        }
                        if (nearest_colony_distance < min_sep) {
                            int16_t gap = (int16_t)(min_sep - nearest_colony_distance);
                            score = (int16_t)(score - gap * gap);
                        }
                    }
                }

                select_colony((uint8_t)nearest_colony);
                clear_of_founders = 1;
                for (k = 0; k < 9 && clear_of_founders != 0; ++k) {
                    int16_t sx = (int16_t)(cx + x_offsets[k]);
                    int16_t sy = (int16_t)(cy + y_offsets[k]);
                    int16_t scan = find_or_report_unit_at_tile((uint8_t)sx, (uint8_t)sy);
                    while (scan >= 0) {
                        if (ovl13_units[scan].order == 7 && scan != unit_index) {
                            clear_of_founders = 0;
                        }
                        scan = get_unit_next_link((uint8_t)scan);
                    }
                }
                if (clear_of_founders == 0) {
                    continue;
                }

                (void)assign_related(cx, cy, -1, -1);
                if (ovl13_selected_tribe_index >= 0) {
                    int16_t tr_region = find_colony_at_tile(ovl13_selected_tribe->x, ovl13_selected_tribe->y);
                    int16_t tr_dist = nearest_colony_distance;
                    if (ovl13_region_owned_colonies[nation][tr_region] == 0) {
                        ++tr_dist;
                    }
                    if (tr_dist < 6) {
                        int16_t tr_tier = get_percent_tier(
                            (uint8_t)get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)nation)
                        );
                        int16_t base_pen = (int16_t)((ovl13_current_native_row[2] + tr_tier + 3) << 1);
                        int16_t pen;
                        if (tr_region != unit_region) {
                            base_pen >>= 1;
                        }
                        pen = (int16_t)(base_pen >> 1);
                        if (tr_dist <= 4) {
                            pen = (int16_t)(pen + base_pen);
                        }
                        if (tr_dist <= 3) {
                            pen = (int16_t)(pen + (base_pen << 1));
                        }
                        if (tr_dist <= 2) {
                            pen = (int16_t)(pen + (base_pen << 2));
                        }
                        if (tr_dist <= 1) {
                            pen = (int16_t)(pen + (base_pen << 3));
                        }
                        if ((ovl13_selected_tribe->state & 4) != 0) {
                            pen <<= 1;
                        }
                        if (nation == 1) {
                            pen >>= 1;
                        }
                        if (get_nation_bit_flag((uint8_t)nation, 16) != 0) {
                            pen >>= 1;
                        }
                        if (nation == 2) {
                            pen >>= 2;
                        }
                        if (search_age > 40) {
                            pen >>= 1;
                        }
                        pen = (int16_t)(pen - ovl13_region_land_attack[nation][tr_region]);
                        if (pen < 0) {
                            pen = 0;
                        }
                        score = (int16_t)(score - pen);
                    }
                }
                set_colony_by_route((uint8_t)nearest_tribe);

                if (want_found_colony != 0 && raw_yield >= 4) {
                    if (ovl13_region_owned_colonies[nation][unit_region] == 0) {
                        score = (int16_t)(score + (score >> 1));
                    }
                    if (u->type == 0) {
                        score <<= 1;
                    }
                    score = (int16_t)(score + (search_age >> age_shift));
                    if (matching_priority != 0) {
                        score = (int16_t)(score + 16);
                    }
                }

                if (score >= best_site_score) {
                    best_site_score = score;
                    best_raw_yield = raw_yield;
                    best_site_x = cx;
                    best_site_y = cy;
                }
            }
        }

        if (best_raw_yield > 0) {
            if (want_found_colony != 0) {
                if (best_site_x == unit_x && best_site_y == unit_y) {
                    u->order = 7;
                    goto finalize_order;
                }
                assign_unit_order_destination(unit_index, 50, best_site_x, best_site_y);
                goto finalize_order;
            }
            insert_ai_local_priority_entry(
                nation,
                (int16_t)(unit_x + x_offsets[next_direction]),
                (int16_t)(unit_y + y_offsets[next_direction]),
                6,
                2
            );
        }
    }

after_colony_site_search:
    /* AI6: Free colonist joins an under-staffed colony in the same region. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai6, 0, 0, 0);
    }
    if (u->type == 0 && want_found_colony == 0) {
        int16_t best_col = -1;
        int16_t best_cost = 9999;
        int16_t ci;

        for (ci = 0; ci < (int16_t)colony_count; ++ci) {
            struct Ovl13Colony *col;
            int16_t cap_pop;
            int16_t dist_cost;
            int16_t slack;
            int16_t stack_head;
            int16_t total_pop;

            select_colony((uint8_t)ci);
            col = ovl13_selected_colony;
            if ((int16_t)col->nation != nation) {
                continue;
            }
            if (find_colony_at_tile(col->x, col->y) != unit_region) {
                continue;
            }
            if ((col->threat_flags & 16) == 0 && u->profession != PROF_INDIAN_CONVERT) {
                continue;
            }

            cap_pop = get_tier_step_size();
            if (cap_pop > 16) {
                cap_pop = 16;
            }
            dist_cost = (int16_t)(calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, col->x, col->y) >> 1);
            slack = (int16_t)(cap_pop - col->population);
            if (slack > 0) {
                dist_cost = (int16_t)(dist_cost * slack);
            }
            if (col->population >= (int8_t)cap_pop) {
                dist_cost <<= 1;
            }
            stack_head = find_or_report_unit_at_tile(col->x, col->y);
            total_pop = (int16_t)(get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_COUNT_ALL) + col->population);
            if (total_pop < cap_pop + 2 && dist_cost < best_cost) {
                best_cost = dist_cost;
                best_col = ci;
            }
        }

        if (best_col >= 0) {
            select_colony((uint8_t)best_col);
            if (u->x == ovl13_selected_colony->x && u->y == ovl13_selected_colony->y) {
                update_unit_field_02((uint8_t)unit_index);
                ovl_03_thunk_19A4__far_191F_09A4(best_col, unit_index);
                return 1;
            }
            assign_unit_order_destination(unit_index, 51, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }

        if (own_colony_range == 0) {
            u->sprite = 61;
            u->type = 2;
            u->cargo_hold_5 = 20;
            update_unit_field_02((uint8_t)unit_index);
            goto finalize_order;
        }
        if ((ovl13_game_options_low & 1) == 0) {
            want_found_colony = 1;
            goto search_colony_site;
        }
    }

    /* AI7: Cargo and passenger unloading/loading for ships and wagons at own colony. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai7, 0, 0, 0);
    }
    if (ovl13_unit_types[u->type].cargo_capacity != 0 &&
        own_colony_range == 0 &&
        (is_ship != 0 || (int16_t)u->colony_id == own_colony)) {
        int16_t scan = find_unit_chain_tail_a((uint8_t)unit_index);
        int16_t free_holds;

        while (scan >= 0) {
            if (ovl13_units[scan].order == 1) {
                ovl13_units[scan].order = 0;
            }
            scan = get_unit_next_link((uint8_t)scan);
        }

        select_colony((uint8_t)own_colony);
        turn_overlay_nation_turn_handler(nation);

        while (u->holds_occupied != 0) {
            int16_t unloaded_cargo = sorted_list_reindex((uint8_t)unit_index, 0);
            ovl13_selected_colony->stock[unloaded_cargo] =
                (int16_t)(ovl13_selected_colony->stock[unloaded_cargo] + nibble_table_base);
        }

        if (is_ship != 0) {
            u->colony_id = 255;
            ovl13_selected_colony->supply_priority = 0;
        }

        free_holds = (int16_t)(ovl13_unit_types[u->type].cargo_capacity - u->holds_occupied);
        if (u->type == 12 && free_holds > 1) {
            free_holds = 1;
        }

        if (is_ship != 0 && (ovl13_selected_colony->threat_flags & 2) != 0 && u->type < 15) {
            ++u->aux_16;
            if ((int16_t)u->aux_16 < 10 - (int16_t)ovl13_unit_types[u->type].cargo_capacity) {
                u->sprite = 67;
                goto stay_here;
            }
        }

        if (is_ship != 0 && can_carry_units != 0 && (u->flags & 32) == 0) {
            scan = find_unit_chain_tail_a((uint8_t)unit_index);
            while (scan >= 0 && ovl13_cargo_demand_counter[nation] < 25) {
                struct Ovl13Unit *su = &ovl13_units[scan];
                if (!ovl13_is_ship_type(su->type) &&
                    (int16_t)ovl13_unit_types[su->type].transport_slots <= free_holds) {
                    int16_t embark = 0;
                    if (ovl13_unit_types[su->type].combat_attack_base > 1 &&
                        su->sprite != 71 && su->sprite != 65 &&
                        region_posture == 0) {
                        embark = 1;
                    }
                    if (su->type == 2 && (colony_desire != 0 || region_posture == 0)) {
                        embark = 1;
                    }
                    if (embark != 0) {
                        su->order = 1;
                        free_holds = (int16_t)(free_holds - ovl13_unit_types[su->type].transport_slots);
                    }
                }
                scan = get_unit_next_link((uint8_t)scan);
            }
            ovl13_cargo_demand_counter[nation] = 0;
        }

        while (free_holds != 0 && can_trade_cargo != 0) {
            int16_t best_cargo = -1;
            int16_t best_cargo_score = -1;
            int16_t diff_mult = get_difficulty_multiplier();
            int16_t cargo;

            for (cargo = 0; cargo < 16; ++cargo) {
                int16_t qty = ovl13_selected_colony->stock[cargo];
                int16_t score;

                if (qty >= diff_mult && cargo != CARGO_FOOD) {
                    qty <<= 1;
                } else if (cargo == CARGO_HORSES) {
                    qty = (int16_t)(qty + (25 - diff_mult) - 2);
                    if (qty < 0) {
                        qty = 0;
                    }
                }
                if (cargo == CARGO_LUMBER) {
                    continue;
                }
                if (cargo == CARGO_TOOLS || cargo == CARGO_MUSKETS) {
                    if (is_ship == 0 || (ovl13_selected_colony->export_mask & (uint16_t)(1u << cargo)) == 0) {
                        continue;
                    }
                    qty = (int16_t)(qty - 100);
                }
                if (is_ship != 0 && (cargo == CARGO_GOODS || cargo == CARGO_FOOD)) {
                    continue;
                }
                if (qty == 0) {
                    continue;
                }

                if (is_ship != 0) {
                    score = (int16_t)(ovl13_cargo_prices[nation][cargo] * qty);
                } else {
                    int16_t price_rank = ovl13_cargo_prices[nation][cargo];
                    int16_t threshold = (cargo == CARGO_GOODS) ? 8 : 4;
                    while (price_rank >= 2 && random_in_range(0, 3) == 0) {
                        --price_rank;
                    }
                    if (threshold > price_rank) {
                        score = (int16_t)(qty * (threshold - price_rank) + (1 - price_rank) * 5);
                    } else {
                        score = -1;
                    }
                    if (qty < 50) {
                        score = -1;
                    }
                }

                if (score > best_cargo_score) {
                    best_cargo_score = score;
                    best_cargo = cargo;
                }
            }

            if (best_cargo < 0) {
                free_holds = 0;
            } else {
                int16_t raw_stock = ovl13_selected_colony->stock[best_cargo];
                int16_t load_qty = (raw_stock > 100) ? 100 : raw_stock;

                if (best_cargo == CARGO_FOOD && load_qty > 10 && raw_stock < 110) {
                    load_qty = (int16_t)(load_qty - 10);
                }
                if (best_cargo == CARGO_HORSES) {
                    load_qty = (int16_t)(ovl13_selected_colony->stock[CARGO_HORSES] - diff_mult + 25);
                }
                if (best_cargo == CARGO_TOOLS || best_cargo == CARGO_MUSKETS) {
                    int16_t excess = (int16_t)(ovl13_selected_colony->stock[best_cargo] - 100);
                    if (excess < load_qty) {
                        load_qty = excess;
                    }
                }
                if (ovl13_selected_colony->stock[best_cargo] > 100) {
                    load_qty = 100;
                } else {
                    load_qty = ovl13_selected_colony->stock[best_cargo];
                }

                ovl13_selected_colony->stock[best_cargo] =
                    (int16_t)(ovl13_selected_colony->stock[best_cargo] - load_qty);
                distribute_cargo_to_unit((uint8_t)unit_index, (uint8_t)best_cargo, (uint8_t)load_qty);
                --free_holds;

                if (is_ship != 0) {
                    u->colony_id = (uint8_t)own_colony;
                } else {
                    u->cargo_hold_4 = 1;
                }
            }
        }
    }

    /* AI8: Ship passenger disembarkation, inter-colony delivery, and Europe voyages. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai8, 0, 0, 0);
    }
    if (is_ship != 0) {
        int8_t cargo_tons[16];
        int16_t holds_count = u->holds_occupied;
        int16_t highest_strategic_cargo = -1;
        int16_t prio_invasion;
        int16_t prio_settle;
        int16_t lead_passenger;
        int16_t converted_other_to_founder = 0;
        int16_t hi;

        casm_memset_bytes(cargo_tons, 0, 16);
        for (hi = 0; hi < holds_count; ++hi) {
            int16_t ctype = get_sorted_pos((uint8_t)unit_index, (uint8_t)hi);
            if (ctype >= 13 || ctype == CARGO_HORSES) {
                if (ctype > highest_strategic_cargo) {
                    highest_strategic_cargo = ctype;
                }
                cargo_tons[ctype] = (int8_t)(cargo_tons[ctype] + (int8_t)get_nibble((uint8_t)unit_index, (uint8_t)hi));
            }
        }

        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_s1, 0, 0, 0);
        }
        assign_idle_units_to_work((uint8_t)unit_index);
        total_pax = (int16_t)(get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_ALL) - 1);
        founder_pax = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_TYPE_2);
        combat_pax = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_COMBAT_CLASS);
        vet_pax = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_VETERAN_WEIGHTED_COUNT);
        scout_pax = get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_TYPE_5);
        other_pax = (int16_t)(total_pax - scout_pax - combat_pax - founder_pax);
        {
            int16_t raw_founder_pax = founder_pax;

            if ((ovl13_game_options_low & 1) != 0) {
                combat_pax = (int16_t)(combat_pax + get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_TYPE_11));
            }
            move_and_continue_unit((uint8_t)unit_index, (uint8_t)unit_x, (uint8_t)unit_y);

            if (trace_enabled != 0) {
                ovl_30_thunk_077E(ovl13_str_s2, 0, 0, 0);
            }
            prio_invasion = highest_matching_ai_priority(nation, unit_x, unit_y, 7);
            prio_settle = highest_matching_ai_priority(nation, unit_x, unit_y, 1);
            lead_passenger = select_ai_priority_entry(unit_index);
            if (lead_passenger >= 0) {
                if (score_ai_tile(nation, lead_passenger, -1) + score_ai_nation(nation) > 0) {
                    converted_other_to_founder = other_pax;
                    founder_pax = (int16_t)(founder_pax + other_pax);
                    other_pax = 0;
                } else if (prio_settle == 0) {
                    other_pax = (int16_t)(other_pax + founder_pax);
                    founder_pax = 0;
                }
            }

            if (trace_enabled != 0) {
                ovl_30_thunk_077E(ovl13_str_s3, founder_pax, combat_pax, total_pax);
            }

            if (total_pax != 0) {
                disembark_mask = 0;
                if (founder_pax != 0 || combat_pax != 0 || scout_pax != 0) {
                    if (trace_enabled != 0) {
                        ovl_30_thunk_077E(ovl13_str_s4, 0, 0, 0);
                    }
                    for (direction_index = 0; direction_index < 8; ++direction_index) {
                        int16_t lx = (int16_t)(unit_x + x_offsets[direction_index]);
                        int16_t ly = (int16_t)(unit_y + y_offsets[direction_index]);
                        int16_t tile_owner;
                        int16_t land_region;

                        if (check_bounds_2d((uint8_t)lx, (uint8_t)ly) == 0 ||
                            check_tile_is_ocean((uint8_t)lx, (uint8_t)ly) != 0) {
                            continue;
                        }
                        tile_owner = check_tile_has_tribe((uint8_t)lx, (uint8_t)ly);
                        if (tile_owner >= 0 && tile_owner != nation) {
                            continue;
                        }
                        disembark_mask = 0;
                        land_region = find_colony_at_tile((uint8_t)lx, (uint8_t)ly);
                        if (ovl13_region_posture[nation][land_region] == 0) {
                            continue;
                        }
                        if (ly < 2 || ly > (int16_t)map_size_y - 3) {
                            continue;
                        }

                        if (u->order == 11 && find_colony_at_tile(u->goto_x, u->goto_y) == land_region) {
                            disembark_mask = -1;
                        }

                        if (scout_pax != 0 && ovl13_region_posture[nation][land_region] != 0) {
                            if ((ovl13_region_owned_colonies[nation][land_region] < 1 && ovl13_region_sizes[land_region] > 10) ||
                                (int16_t)ovl13_region_owned_units[nation][land_region] < (ovl13_region_sizes[land_region] >> 3)) {
                                disembark_mask |= 0x20;
                            }
                        }

                        if (founder_pax != 0) {
                            int16_t check_no_col_cap = 1;
                            if (score_ai_nation_relationship(nation, land_region) > 0) {
                                disembark_mask |= 0x40;
                            }
                            if (ovl13_region_owned_units[nation][land_region] == 0) {
                                disembark_mask |= 0x40;
                            }
                            if (own_colony >= 0 && own_colony_region == land_region) {
                                if (8 - (int16_t)ovl13_region_owned_colonies[nation][land_region] > own_colony_range) {
                                    disembark_mask &= ~0x40;
                                }
                                if (own_colony_range >= 12) {
                                    check_no_col_cap = 0;
                                }
                            }
                            if (check_no_col_cap != 0 && ovl13_census_no_colony_regions != 0) {
                                int16_t turn_budget = (int16_t)(turn >> 4);
                                int16_t presence = (int16_t)(
                                    (ovl13_region_owned_colonies[nation][land_region] << 2) +
                                    ovl13_region_owned_units[nation][land_region]
                                );
                                if (presence > turn_budget && ovl13_cargo_demand_counter[nation] < 20) {
                                    disembark_mask &= ~0x40;
                                }
                            }
                            if (converted_other_to_founder != 0 && ovl13_region_founder_quota[land_region] > 1) {
                                disembark_mask &= ~0x40;
                            }
                            if (prio_invasion != 0 || prio_settle != 0 ||
                                (ovl13_settlement_region_mask & (uint16_t)(1u << land_region)) != 0) {
                                disembark_mask |= 0x40;
                            }
                        }

                        if (combat_pax != 0 && (ovl13_game_options_low & 1) != 0) {
                            if (ovl13_region_owned_colonies[display_lookup_primary_index][land_region] != 0) {
                                disembark_mask |= 0x10;
                            }
                        }

                        if (combat_pax != 0 && (ovl13_game_options_low & 1) == 0) {
                            if (ovl13_region_posture[nation][land_region] == 4) {
                                disembark_mask |= 0x10;
                            }
                            if (vet_pax == 0 && ovl13_census_no_colony_regions != 0) {
                                int16_t turn_budget = (int16_t)(turn >> 4);
                                int16_t presence = (int16_t)(
                                    (ovl13_region_owned_colonies[nation][land_region] << 2) +
                                    ovl13_region_owned_units[nation][land_region]
                                );
                                if (presence > turn_budget && ovl13_cargo_demand_counter[nation] < 20) {
                                    disembark_mask &= ~0x10;
                                }
                            }
                            if (ovl13_region_owned_colonies[nation][land_region] == 0 &&
                                (ovl13_region_flags[land_region] & 4) != 0 &&
                                nearest_colony_range < 7) {
                                disembark_mask |= 0x10;
                            }
                            if ((ovl13_region_flags[land_region] & 8) != 0) {
                                disembark_mask |= 0x10;
                            }
                        }

                        if (combat_pax != 0) {
                            if (highest_matching_ai_priority(nation, unit_x, unit_y, 7) != 0 ||
                                highest_matching_ai_priority(nation, unit_x, unit_y, 1) != 0 ||
                                (ovl13_invasion_region_mask & (uint16_t)(1u << land_region)) != 0) {
                                disembark_mask |= 0x10;
                            }
                        }
                    }
                }

                if (trace_enabled != 0) {
                    ovl_30_thunk_077E(ovl13_str_s5, disembark_mask, ovl13_diplomatic_pause_flag, 0);
                }
                if (ovl13_diplomatic_pause_flag != 0) {
                    disembark_mask = 0;
                }

                if (disembark_mask != 0) {
                    int16_t unloaded_any = 0;
                    int16_t moved_this_pass;

                    if (prio_settle != 0 || prio_invasion != 0) {
                        special_sprite_flag = 0;
                    }

                    do {
                        int16_t scan;
                        if (trace_enabled != 0) {
                            ovl_30_thunk_077E(ovl13_str_s6, 0, 0, 0);
                        }
                        moved_this_pass = 0;
                        next_direction = -1;
                        scan = find_unit_chain_tail_a((uint8_t)unit_index);
                        while (next_direction != 8 && moved_this_pass == 0 && scan >= 0) {
                            struct Ovl13Unit *su = &ovl13_units[scan];
                            if (!ovl13_is_ship_type(su->type)) {
                                int16_t is_artillery = (su->type == 11) ? 1 : 0;
                                next_direction = score_ai_neighbor_tiles(
                                    nation,
                                    unit_x,
                                    unit_y,
                                    (int16_t)(disembark_mask & 0x40),
                                    is_artillery
                                );
                                if ((ovl13_unit_types[su->type].ai_flags & (uint8_t)disembark_mask) != 0 &&
                                    next_direction != 8) {
                                    unloaded_any = 1;
                                    su->moves_spent = 0;
                                    ovl13_move_unit_direction(scan, next_direction);
                                    assign_refresh_unit_budget(scan);
                                    if (su->x != (uint8_t)unit_x || su->y != (uint8_t)unit_y) {
                                        moved_this_pass = 1;
                                    }
                                }
                            }
                            scan = get_unit_next_link((uint8_t)scan);
                        }
                    } while (moved_this_pass != 0);

                    if (unloaded_any != 0) {
                        assign_refresh_unit_budget(unit_index);
                    }
                }

                if (trace_enabled != 0) {
                    ovl_30_thunk_077E(ovl13_str_s7, 0, 0, 0);
                }

                if (special_sprite_flag == 0 &&
                    (other_pax != 0 ||
                     ((founder_pax != total_pax || ovl13_cargo_demand_counter[nation] >= 25) && disembark_mask == 0))) {
                    int16_t dest_x = u->x;
                    int16_t dest_y = u->y;
                    int16_t best_col_score = -9999;
                    int16_t ci;
                    int16_t min_accept;

                    for (ci = 0; ci < (int16_t)colony_count; ++ci) {
                        struct Ovl13Colony *col;
                        int16_t col_region;
                        int16_t cap_pop;
                        int16_t score;
                        int16_t dist;

                        select_colony((uint8_t)ci);
                        col = ovl13_selected_colony;
                        if ((int16_t)col->nation != nation) {
                            continue;
                        }
                        if (u->x == col->x && u->y == col->y) {
                            continue;
                        }
                        col_region = find_colony_at_tile(col->x, col->y);
                        if (raw_founder_pax != 0 && ovl13_region_posture[nation][col_region] == 0) {
                            continue;
                        }
                        cap_pop = get_tier_step_size();
                        if (cap_pop > 12) {
                            cap_pop = 16;
                        }

                        if (combat_pax == 0) {
                            int16_t pop = (col->population > 16) ? 16 : (int16_t)col->population;
                            int16_t inv = (int16_t)(17 - pop);
                            score = (int16_t)(random_in_range(0, 8) + ((inv * inv + 2) << 2));
                            score = (int16_t)(score + ((cap_pop - col->population) << 1));
                            if (ovl13_region_owned_colonies[display_lookup_primary_index][col_region] != 0) {
                                score = (int16_t)(score + 20);
                            }
                            score = (int16_t)(score + ((col->threat_flags & 16) ? 25 : -25));
                        } else {
                            int16_t reg_idx;
                            if (ovl13_region_posture[nation][col_region] == 0) {
                                continue;
                            }
                            reg_idx = find_colony_at_tile(col->x, col->y);
                            score = (int16_t)((ovl13_region_flags[reg_idx] & 7) << 3);
                            if (ovl13_contested_region_count != 0 && combat_pax > 1) {
                                score = (int16_t)(score - (((int16_t)ovl13_contested_region_count * combat_pax) << 3));
                            }
                            if (ovl13_region_owned_colonies[display_lookup_primary_index][col_region] != 0) {
                                score = (int16_t)(score + 50);
                            }
                            if ((col->threat_flags & 64) != 0) {
                                score = (int16_t)(score + 60);
                            } else if (ovl13_census_no_colony_regions > 1 && ovl13_cargo_demand_counter[nation] < 20) {
                                score = (int16_t)(score - 45);
                            } else if ((col->threat_flags & 8) != 0) {
                                score = (int16_t)(score + 45);
                            } else {
                                score = (int16_t)(score - 15);
                            }
                        }

                        score = (int16_t)(score + col->supply_priority);
                        if ((col->threat_flags & 2) != 0) {
                            if (u->type != 17) {
                                score = (int16_t)(score - 50);
                            }
                        } else if ((col->threat_flags & 1) != 0 && u->type < 17) {
                            score = (int16_t)(score + (((int16_t)ovl13_unit_types[u->type].combat_defense_base - 10) << 1));
                        }

                        if ((ovl13_colonies[ovl13_current_colony_index].production_bonus_flags & 64) == 0) {
                            (void)find_nearest_colony(col->x, col->y, (uint8_t)nation, (uint8_t)-2);
                        }
                        if (ovl13_current_colony_index >= 0) {
                            int16_t px = ovl13_selected_colony->x;
                            int16_t py = ovl13_selected_colony->y;
                            dist = calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)px, (uint8_t)py);
                            score = (int16_t)(score - ((dist >> 1) + 1));
                            if (score >= best_col_score) {
                                best_col_score = score;
                                dest_x = px;
                                dest_y = py;
                            }
                        }
                    }

                    min_accept = (combat_pax == 0) ? -999 : 0;
                    if (best_col_score > min_accept) {
                        assign_unit_order_destination(unit_index, 52, dest_x, dest_y);
                        goto finalize_order;
                    }
                }
            }
        }

        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_s8, 0, 0, 0);
        }
        if ((ovl13_game_options_low & 1) != 0 &&
            u->type == 18 &&
            special_sprite_flag == 0 &&
            total_pax == 0 &&
            ovl13_royal_warships == 0 &&
            ovl13_census_transit_ship_count[nation] == 0 &&
            (ovl13_royal_regulars + ovl13_royal_dragoons + ovl13_royal_artillery) != 0) {
            ovl_08_thunk_12EA(unit_index);
            goto finalize_order;
        }

        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_s9, 0, 0, 0);
        }
        if (total_pax == 0 &&
            highest_strategic_cargo < 0 &&
            can_carry_units != 0 &&
            special_sprite_flag == 0 &&
            ovl13_census_europe_land_count[nation] > ovl13_census_transit_ship_count[nation]) {
            ovl_08_thunk_12EA(unit_index);
            goto finalize_order;
        }

        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_s10, 0, 0, 0);
        }
        if (holds_count != 0 && special_sprite_flag == 0) {
            if (highest_strategic_cargo >= 0) {
                int16_t best_col = -1;
                int16_t best_score = -1;
                int16_t ci;

                for (ci = 0; ci < (int16_t)colony_count; ++ci) {
                    struct Ovl13Colony *col;
                    int16_t col_region;
                    int16_t diff_mult;
                    int16_t acceptable = 1;
                    int16_t score = 0;
                    int16_t cg;
                    int16_t dist;

                    select_colony((uint8_t)ci);
                    col = ovl13_selected_colony;
                    if ((int16_t)col->nation != nation) {
                        continue;
                    }
                    if (ci == own_colony && own_colony_range == 0) {
                        continue;
                    }
                    if ((ovl13_colonies[ci].production_bonus_flags & 64) == 0) {
                        continue;
                    }
                    if ((int8_t)u->colony_id == ci) {
                        continue;
                    }
                    if (highest_strategic_cargo == CARGO_HORSES) {
                        if ((int16_t)cargo_tons[CARGO_HORSES] + col->stock[CARGO_HORSES] > get_difficulty_multiplier()) {
                            continue;
                        }
                    }

                    col_region = find_colony_at_tile(col->x, col->y);
                    diff_mult = get_difficulty_multiplier();

                    for (cg = 0; cg < 16; ++cg) {
                        if (cargo_tons[cg] == 0) {
                            continue;
                        }
                        if ((col->export_mask & (uint16_t)(1u << cg)) != 0 && col->stock[cg] >= 100) {
                            acceptable = 0;
                            break;
                        }
                        if ((int16_t)cargo_tons[cg] + col->stock[cg] >= diff_mult) {
                            int16_t overflow = (int16_t)(diff_mult - col->stock[cg] - cargo_tons[cg]);
                            score = (int16_t)(score + ((overflow * (int16_t)ovl13_cargo_prices[nation][cg]) << 2));
                        }
                        if ((int16_t)col->needed_cargo == cg) {
                            score = (int16_t)(score + (((int16_t)col->supply_priority + 8) << 2));
                        }
                        score = (int16_t)(score + (diff_mult - col->stock[cg] - 1));
                    }
                    if (acceptable == 0) {
                        continue;
                    }

                    if (highest_strategic_cargo == CARGO_MUSKETS) {
                        int16_t ring;
                        if (ovl13_region_owned_colonies[display_lookup_primary_index][col_region] != 0) {
                            score = (int16_t)(score + 16);
                        }
                        for (ring = 0; ring < 20; ++ring) {
                            int16_t rx = (int16_t)(col->x + colony_x_coords[ring]);
                            int16_t ry = (int16_t)(col->y + colony_y_coords[ring]);
                            int16_t owner;
                            if (check_bounds_2d((uint8_t)rx, (uint8_t)ry) == 0) {
                                continue;
                            }
                            owner = check_tile_has_tribe((uint8_t)rx, (uint8_t)ry);
                            if (owner < 4) {
                                score = (int16_t)(score + 24);
                            } else {
                                int16_t tier = get_percent_tier(
                                    (uint8_t)get_2d_table_word((uint8_t)(owner - 4), (uint8_t)nation)
                                );
                                score = (int16_t)(score + (tier << 4));
                            }
                        }
                    }

                    if ((col->threat_flags & 2) != 0) {
                        if (u->type < 16) {
                            score = (int16_t)(score + (((int16_t)ovl13_unit_types[u->type].combat_defense_base - 10) << 3));
                        }
                    } else if ((col->threat_flags & 1) != 0 && u->type < 16) {
                        score = (int16_t)(score + (((int16_t)ovl13_unit_types[u->type].combat_defense_base - 10) << 1));
                    }

                    dist = calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, col->x, col->y);
                    score = (int16_t)(score / ((dist >> 2) + 1));
                    if (score >= best_score) {
                        best_score = score;
                        best_col = ci;
                    }
                }

                if (best_col >= 0) {
                    select_colony((uint8_t)best_col);
                    assign_unit_order_destination(unit_index, 80, ovl13_selected_colony->x, ovl13_selected_colony->y);
                    goto finalize_order;
                }

                /* No colony needs this cargo: sell directly to Europe. */
                while (u->holds_occupied != 0) {
                    int16_t sold_cargo = sorted_list_reindex((uint8_t)unit_index, 0);
                    int32_t revenue;

                    ovl_04_thunk_1A2E(sold_cargo, ovl13_cargo_transfer_qty);
                    revenue = (int32_t)ovl13_cargo_prices[nation][sold_cargo] * (int32_t)ovl13_cargo_transfer_qty;
                    ovl13_selected_nation->gold += revenue;
                    ovl13_selected_nation->commodity_revenue[sold_cargo] += revenue;
                    ovl13_selected_nation->commodity_volume[sold_cargo] += (int32_t)nibble_table_base;
                }
                u->holds_occupied = 0;
            }

            if (u->holds_occupied == ovl13_unit_types[u->type].cargo_capacity || u->holds_occupied > 1) {
                ovl_08_thunk_12EA(unit_index);
                goto finalize_order;
            }
        }

        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_s11, 0, 0, 0);
        }
    }

    /* AI9: Dispatch idle ships to pick up export cargo/units from top colony candidate. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai9, 0, 0, 0);
    }
    if (is_ship != 0 &&
        (can_trade_cargo != 0 || can_carry_units != 0) &&
        total_pax == 0 &&
        special_sprite_flag == 0) {
        int16_t best_cand = -1;
        int16_t best_score = -1;
        int16_t ci;

        for (ci = 0; ci < 16; ++ci) {
            struct Ovl13AiCandidate *cand = &ovl13_candidates[ci];
            int16_t dist;
            int16_t score;

            if (cand->key < 0 || cand->holds_needed <= 0) {
                continue;
            }
            select_colony((uint8_t)cand->key);
            if ((int8_t)u->colony_id == ovl13_current_colony_index) {
                continue;
            }
            if ((ovl13_selected_colony->threat_flags & 2) != 0 && u->type < 16) {
                continue;
            }
            dist = calc_weighted_distance_a(u->x, u->y, ovl13_selected_colony->x, ovl13_selected_colony->y);
            score = (int16_t)(cand->priority / ((dist >> 2) + 1));
            if (score >= best_score && (can_trade_cargo != 0 || cand->has_military != 0)) {
                best_score = score;
                best_cand = ci;
            }
        }

        if (best_cand >= 0) {
            struct Ovl13AiCandidate *chosen = &ovl13_candidates[best_cand];
            int16_t orig_holds = chosen->holds_needed;
            int16_t free_space = (int16_t)(ovl13_unit_types[u->type].cargo_capacity - u->holds_occupied);
            int16_t rem_holds = (int16_t)(orig_holds - free_space);
            if (rem_holds < 0) {
                rem_holds = 0;
            }
            chosen->priority = (int16_t)((int32_t)rem_holds * (int32_t)chosen->priority / orig_holds);
            chosen->holds_needed = (int8_t)rem_holds;
            select_colony((uint8_t)chosen->key);
            if (rem_holds == 0) {
                chosen->key = -1;
            }
            if (trace_enabled != 0) {
                ovl_30_thunk_077E(ovl13_selected_colony->name, ovl13_selected_colony->x, ovl13_selected_colony->y, 0);
            }
            assign_unit_order_destination(unit_index, 53, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
    }

    if (special_sprite_flag != 0) {
        goto finalize_order;
    }

    if (is_ship != 0 &&
        total_pax == 0 &&
        can_carry_units != 0 &&
        special_sprite_flag == 0 &&
        ((u->flags & 32) != 0 || (((uint8_t)unit_index + (uint8_t)ovl13_turn_word) & 31) == 0)) {
        ovl_08_thunk_12EA(unit_index);
        goto finalize_order;
    }

    /* AI10: Wagon train trading between home colony and nearest Indian village. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai10, 0, 0, 0);
    }
    if (u->type == 12) {
        if (u->cargo_hold_4 != 0) {
            int16_t best_tr = -1;
            int16_t best_dist = 9999;
            int16_t ti;

            for (ti = 0; ti < (int16_t)tribe_count; ++ti) {
                int16_t dist;
                set_colony_by_route((uint8_t)ti);
                if (find_colony_at_tile(ovl13_selected_tribe->x, ovl13_selected_tribe->y) != unit_region) {
                    continue;
                }
                dist = calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, ovl13_selected_tribe->x, ovl13_selected_tribe->y);
                if ((ovl13_selected_tribe->state & 4) != 0) {
                    dist >>= 1;
                    if (dist < 1) {
                        dist = 1;
                    }
                }
                if (dist < best_dist) {
                    best_dist = dist;
                    best_tr = ti;
                }
            }
            if (best_tr >= 0) {
                set_colony_by_route((uint8_t)best_tr);
                assign_unit_order_destination(unit_index, 52, ovl13_selected_tribe->x, ovl13_selected_tribe->y);
                goto finalize_order;
            }
            delete_unit_from_array((uint8_t)unit_index);
            return 1;
        }

        if (own_colony_range == 0) {
            if ((int8_t)u->colony_id < 0) {
                u->colony_id = (uint8_t)own_colony;
            }
            if ((int16_t)u->colony_id == own_colony) {
                u->sprite = 85;
                goto stay_here;
            }
        }
        if ((int8_t)u->colony_id >= 0) {
            select_colony(u->colony_id);
            assign_unit_order_destination(unit_index, 53, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
        if (own_colony_region == unit_region) {
            u->colony_id = (uint8_t)own_colony;
            select_colony((uint8_t)own_colony);
            assign_unit_order_destination(unit_index, 53, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
        delete_unit_from_array((uint8_t)unit_index);
        return 1;
    }

    /* AI11: Treasure train escort / cash-in. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai11, 0, 0, 0);
    }
    if (u->type == 10) {
        if (own_colony_range == 0) {
            uint16_t treasure_gold = (uint16_t)((uint16_t)u->profession * 100u);
            ovl13_selected_nation->gold += (int32_t)treasure_gold;
            if ((ovl13_game_options_low & 1) == 0) {
                draw_related_18628(0, (uint16_t)get_type_value_b_cached((uint8_t)nation));
                draw_related_18628(1, ovl13_nation_name_ids[nation]);
                ovl_23_thunk_09AE(0, (int32_t)treasure_gold);
                ovl13_show_status_message(ovl13_str_lootforeign, 2);
            }
            delete_unit_from_array((uint8_t)unit_index);
            return 1;
        }
        if (own_colony_region == unit_region) {
            select_colony((uint8_t)own_colony);
            assign_unit_order_destination(unit_index, 53, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
        {
            int16_t escort = ovl13_find_nearest_unit_of_nation(nation, unit_index, unit_x, unit_y);
            if (escort >= 0 &&
                find_colony_at_tile(ovl13_units[escort].x, ovl13_units[escort].y) == unit_region) {
                assign_unit_order_destination(unit_index, 33, ovl13_units[escort].x, ovl13_units[escort].y);
                goto finalize_order;
            }
        }
        if (evaluate_ai_tile(unit_x, unit_y, nation, 0) == display_lookup_primary_index) {
            delete_unit_from_array((uint8_t)unit_index);
            return 1;
        }
    }

    /* AI12: Missionary selects best Indian village in the same region. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai12, 0, 0, 0);
    }
    if (u->type == 3) {
        int16_t best_tr = -1;
        int16_t best_score = -999;
        int16_t ti;

        for (ti = 0; ti < (int16_t)tribe_count; ++ti) {
            int16_t is_capital;
            int16_t village_score_out = 0;
            int16_t score;
            int16_t dist;

            set_colony_by_route((uint8_t)ti);
            if (find_colony_at_tile(ovl13_selected_tribe->x, ovl13_selected_tribe->y) != unit_region) {
                continue;
            }
            if ((int16_t)(ovl13_selected_tribe->mission & 0x0F) == nation) {
                if (ovl13_selected_nation->gold < 2500) {
                    continue;
                }
                if (get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)ovl13_human_nation_word) >= 75) {
                    continue;
                }
                if ((colony_flag_byte_get((uint8_t)ovl13_current_native_nation, (uint8_t)ovl13_human_nation_word) & 32) == 0) {
                    continue;
                }
                if (ovl13_nation_mission_counts[nation] >= ovl13_nation_mission_counts[display_lookup_primary_index]) {
                    continue;
                }
            }

            is_capital = (int16_t)(ovl13_selected_tribe->state & 4);
            (void)ovl_11_thunk_0316(ti, &village_score_out);
            score = (int16_t)(get_2d_table_word((uint8_t)ovl13_current_native_nation, (uint8_t)nation) << 3);
            dist = calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, ovl13_selected_tribe->x, ovl13_selected_tribe->y);
            score = (int16_t)(score / (dist + 1));
            if (is_capital != 0) {
                score = (int16_t)(score + (score >> 1));
            }
            if (score > best_score) {
                best_score = score;
                best_tr = ti;
            }
        }

        if (best_tr >= 0) {
            set_colony_by_route((uint8_t)best_tr);
            assign_unit_order_destination(unit_index, 74, ovl13_selected_tribe->x, ovl13_selected_tribe->y);
            goto finalize_order;
        }
        u->type = 0;
    }

    /* AI13: Scout/Pioneer returns to colony in fully developed region. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai13, 0, 0, 0);
    }
    if ((u->type == 5 || u->type == 2) && region_posture == 0 && own_colony_region == unit_region) {
        select_colony((uint8_t)own_colony);
        assign_unit_order_destination(unit_index, 78, ovl13_selected_colony->x, ovl13_selected_colony->y);
        goto finalize_order;
    }

    /* AI14: Founder picks a coarse-grid wander waypoint if no goto order yet. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai14, 0, 0, 0);
    }
    if (want_found_colony != 0) {
        int16_t ring_dir;
        int16_t wx;
        int16_t wy;

        if (u->order == 11) {
            goto finalize_order;
        }
        if ((int8_t)u->cargo_hold_2 < 0) {
            u->cargo_hold_2 = (uint8_t)(random_in_range(1, 20) - 1);
        }
        ring_dir = u->cargo_hold_2;
        if (u->sprite == 56 && u->cargo_hold_1 != 0) {
            wx = u->goto_x;
            wy = u->goto_y;
        } else {
            wx = (int16_t)(unit_x + ((int16_t)colony_x_coords[ring_dir] << 2));
            wy = (int16_t)(unit_y + ((int16_t)colony_y_coords[ring_dir] << 2));
        }

        if (check_bounds_2d((uint8_t)wx, (uint8_t)wy) != 0 &&
            (ovl13_coarse_occupied[(wx >> 2) * 18 + (wy >> 2)] & 6) == 0 &&
            find_colony_at_tile((uint8_t)wx, (uint8_t)wy) == unit_region &&
            check_tile_has_tribe((uint8_t)wx, (uint8_t)wy) < 0) {
            int16_t dx4 = (int16_t)((int16_t)colony_x_coords[ring_dir] << 2);
            int16_t dy4 = (int16_t)((int16_t)colony_y_coords[ring_dir] << 2);
            u->cargo_hold_1 = (uint8_t)((dx4 >= dy4) ? dx4 : dy4);
            if (u->cargo_hold_0 > 8) {
                u->cargo_hold_0 = (uint8_t)(u->cargo_hold_0 - 8);
            }
            assign_unit_order_destination(unit_index, 56, wx, wy);
            goto finalize_order;
        }
    }

    /* AI15: Land combat unit responds to distress flag on its home colony. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai15, 0, 0, 0);
    }
    if (!is_ship &&
        ovl13_unit_types[u->type].combat_attack_base > 1 &&
        (int8_t)u->colony_id >= 0) {
        select_colony(u->colony_id);
        if ((ovl13_selected_colony->threat_flags & 4) != 0 &&
            (ovl13_selected_colony->defense_extra != 0 || u->type != 4) &&
            find_colony_at_tile(ovl13_selected_colony->x, ovl13_selected_colony->y) == unit_region) {
            ovl13_selected_colony->threat_flags = (uint8_t)(ovl13_selected_colony->threat_flags & 0xFB);
            if (ovl13_selected_colony->defense_extra != 0) {
                --ovl13_selected_colony->defense_extra;
            }
            assign_unit_order_destination(unit_index, 87, ovl13_selected_colony->x, ovl13_selected_colony->y);
            goto finalize_order;
        }
    }

    /* AI16: Pioneer tile improvement order (road/plow). */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai16, 0, 0, 0);
    }
    if (u->type == 2 && want_found_colony == 0) {
        int16_t can_improve = 1;
        if (nearest_tribe >= 0) {
            set_colony_by_route((uint8_t)nearest_tribe);
            if (colony_ship_type_get((uint8_t)ovl13_current_native_nation) >= nearest_tribe_range &&
                percent_tier < 3) {
                can_improve = 0;
            }
        }
        if (nearest_colony >= 0) {
            select_colony((uint8_t)nearest_colony);
            if ((int16_t)ovl13_selected_colony->nation != nation && nearest_colony_range < 3) {
                can_improve = 0;
            }
        }
        if (can_improve != 0) {
            u->order = 9;
            u->sprite = 82;
            goto finalize_order;
        }
    }

    if (u->order != 0 && u->order != 10 && u->order != 5 && u->order != 6 &&
        !(u->order == 11 && u->goto_x == (uint8_t)unit_x && u->goto_y == (uint8_t)unit_y) &&
        find_adjacent_colony_owner((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)nation) == 0) {
        goto finalize_order;
    }

evaluate_tactical_moves:
    /* AI17: Exploration mode and random deep-ocean patrol waypoints. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai17, 0, 0, 0);
    }
    {
        int16_t can_explore = 0;
        if (evaluate_ai_tile(unit_x, unit_y, nation, 1) < 0 ||
            (!is_ship && ovl13_unit_types[u->type].combat_attack_base == 0)) {
            can_explore = 1;
        }
        if (is_ship != 0 && (ovl13_game_options_low & 1) != 0) {
            can_explore = 0;
        }

        if (is_ship != 0 &&
            can_explore != 0 &&
            (combat_pax + founder_pax) != 0 &&
            disembark_mask == 0 &&
            (ovl13_game_options_low & 1) == 0) {
            if ((u->flags & 16) != 0) {
                if (random_in_range(0, 48) == 0) {
                    u->flags = (uint8_t)(u->flags & 0xEF);
                }
            } else if (random_in_range(0, 16) == 0) {
                int16_t rx = random_in_range(2, (uint8_t)(map_size_x - 3));
                int16_t ry = random_in_range(2, (uint8_t)(map_size_y - 3));
                if (check_tile_is_ocean((uint8_t)rx, (uint8_t)ry) != 0 &&
                    screen_read_c_nibble((uint8_t)rx, (uint8_t)ry) == 1 &&
                    calc_weighted_distance_a((uint8_t)unit_x, (uint8_t)unit_y, (uint8_t)rx, (uint8_t)ry) >= 8) {
                    u->flags = (uint8_t)(u->flags | 16);
                    assign_unit_order_destination(unit_index, 68, rx, ry);
                    goto finalize_order;
                }
            }
        }

        /* AI18: Score each of the 8 adjacent directions for movement or attack. */
        if (trace_enabled != 0) {
            ovl_30_thunk_077E(ovl13_str_ai18, 0, 0, 0);
        }
        {
            int16_t best_dir_score = -999;
            next_direction = 8;

            for (direction_index = 0; direction_index < 8; ++direction_index) {
                int16_t cx = (int16_t)(unit_x + x_offsets[direction_index]);
                int16_t cy = (int16_t)(unit_y + y_offsets[direction_index]);
                int16_t c_terrain;
                int16_t neighbor_nation;
                int16_t occupant;
                int16_t dir_score;
                int16_t is_attack = 0;

                if (check_bounds_2d((uint8_t)cx, (uint8_t)cy) == 0) {
                    continue;
                }
                c_terrain = get_terrain_type_ex((uint8_t)cx, (uint8_t)cy);
                if (c_terrain == 25 || c_terrain == 26) {
                    if (is_ship == 0 || screen_read_c_nibble((uint8_t)cx, (uint8_t)cy) != 1) {
                        continue;
                    }
                }

                neighbor_nation = (int8_t)read_visitor_nibble_hi((uint8_t)cx, (uint8_t)cy);
                occupant = find_or_report_unit_at_tile((uint8_t)cx, (uint8_t)cy);
                if (on_water_terrain != 0 && is_ship == 0 && occupant >= 0 && neighbor_nation != nation) {
                    continue;
                }
                if (is_ship != 0 && c_terrain != 25 && c_terrain != 26) {
                    (void)get_indian_nation_at_tile((uint8_t)cx, (uint8_t)cy);
                    continue;
                }

                /* Base terrain movement score. */
                if (u->type == 5) {
                    dir_score = random_in_range(1, 8);
                    if (tile_flag_river != 0 &&
                        (screen_read_a((uint8_t)cx, (uint8_t)cy) & 64) != 0 &&
                        (direction_index & 1) == 0) {
                        dir_score = (int16_t)(dir_score + 2);
                    } else if (tile_flag_road != 0 && (screen_read_b((uint8_t)cx, (uint8_t)cy) & 10) != 0) {
                        ++dir_score;
                    } else {
                        dir_score = (int16_t)(dir_score - ovl13_terrain_table[c_terrain].move_cost * 3);
                    }
                } else if (want_found_colony != 0) {
                    dir_score = (int16_t)((random_in_range(1, 4) + (screen_read_d((uint8_t)cx, (uint8_t)cy) & 15)) >> 1);
                } else if ((u->owner & 0xF0) != 0 || on_water_terrain != 0) {
                    dir_score = random_in_range(1, 5);
                    if (occupant < 0 || neighbor_nation != nation) {
                        dir_score = (int16_t)(dir_score + ((int16_t)ovl13_terrain_table[c_terrain].defense_bonus << 2));
                    }
                } else if ((ovl13_unit_types[u->type].ai_flags & 0x30) != 0) {
                    dir_score = random_in_range(1, 3);
                    if (tile_flag_river != 0 &&
                        (screen_read_a((uint8_t)cx, (uint8_t)cy) & 64) != 0 &&
                        (direction_index & 1) == 0) {
                        ++dir_score;
                    } else if (tile_flag_road != 0 && (screen_read_b((uint8_t)cx, (uint8_t)cy) & 10) != 0) {
                        ++dir_score;
                    } else {
                        dir_score = (int16_t)(dir_score - ovl13_terrain_table[c_terrain].move_cost);
                    }
                } else {
                    dir_score = random_in_range(1, 3);
                    if ((ovl13_game_options_low & 1) != 0) {
                        dir_score = (int16_t)(dir_score - ovl13_terrain_table[c_terrain].defense_bonus);
                    } else {
                        dir_score = (int16_t)(dir_score + ovl13_terrain_table[c_terrain].defense_bonus);
                    }
                }

                if (c_terrain == 26) {
                    dir_score = (int16_t)(dir_score - 16);
                }

                if (!is_ship && ovl13_unit_types[u->type].combat_attack_base > 1 &&
                    get_indian_nation_at_tile((uint8_t)cx, (uint8_t)cy) >= 0) {
                    if (neighbor_nation == nation) {
                        select_colony((uint8_t)own_colony);
                        if ((ovl13_selected_colony->threat_flags & 64) != 0) {
                            dir_score = (int16_t)(dir_score + 10);
                        } else if ((ovl13_selected_colony->threat_flags & 4) != 0) {
                            dir_score = (int16_t)(dir_score + 6);
                        } else if ((ovl13_selected_colony->threat_flags & 16) != 0) {
                            dir_score = (int16_t)(dir_score + 3);
                        }
                    } else {
                        dir_score = (int16_t)(dir_score + 16);
                    }
                }

                /* Combat check if occupied by a foreign unit or settlement. */
                if ((occupant >= 0 || check_tile_has_tribe((uint8_t)cx, (uint8_t)cy) >= 0) &&
                    neighbor_nation != nation) {
                    int16_t odds;
                    int16_t def_count;
                    int16_t cost_div;
                    int16_t is_settlement = 0;

                    if (neighbor_nation >= 4) {
                        if (get_2d_table_word((uint8_t)(neighbor_nation - 4), (uint8_t)nation) < 75 &&
                            (colony_flag_byte_get((uint8_t)nation, (uint8_t)neighbor_nation) & 2) == 0) {
                            continue;
                        }
                        if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)neighbor_nation) & 2) != 0) {
                            dir_score <<= 1;
                        }
                        if (ovl13_region_owned_colonies[nation][unit_region] == 0) {
                            continue;
                        }
                    } else {
                        if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)neighbor_nation) & 64) != 0 &&
                            u->type != 16 &&
                            ovl13_units[occupant].type != 16) {
                            continue;
                        }
                        if ((ovl13_game_options_low & 1) != 0 &&
                            ovl13_players[neighbor_nation].control != 0) {
                            continue;
                        }
                    }

                    if (ovl13_unit_types[u->type].combat_attack_base == 0) {
                        continue;
                    }

                    is_attack = 1;
                    any_combat_candidate = 1;
                    odds = ovl13_evaluate_combat_odds(unit_index, cx, cy, 0, 0);
                    def_count = get_unit_type_capability((uint8_t)occupant, CHAIN_QUERY_COUNT_ALL);
                    if (def_count < 1) {
                        def_count = 1;
                    }
                    odds = (int16_t)(odds * ((get_unit_type_capability((uint8_t)occupant, CHAIN_QUERY_SUM_CONSTRUCTION_BASE) + 1) / def_count));
                    cost_div = ovl13_unit_types[u->type].cost_weight;
                    if (cost_div < 1) {
                        cost_div = 1;
                    }
                    odds = (int16_t)(odds / cost_div);

                    if (get_indian_nation_at_tile((uint8_t)cx, (uint8_t)cy) >= 0) {
                        odds = (int16_t)(odds * 3);
                        is_settlement = 1;
                    }
                    if (get_european_at_tile((uint8_t)cx, (uint8_t)cy) >= 0) {
                        odds <<= 1;
                        is_settlement = 1;
                    }
                    if (u->type == 11 && is_settlement == 0) {
                        odds = 0;
                    }
                    if (nation == display_lookup_secondary_index && is_settlement == 0 && own_colony_range == 0) {
                        odds >>= 1;
                    }
                    if ((ovl13_unit_types[u->type].ai_flags & 16) != 0 && region_posture == 4) {
                        odds = (int16_t)(odds * 3);
                    }

                    if ((u->type == 1 || u->type == 4) && get_indian_nation_at_tile((uint8_t)cx, (uint8_t)cy) >= 0) {
                        int16_t def_fp = get_unit_type_capability((uint8_t)occupant, CHAIN_QUERY_TERRAIN_MATCHED_FIREPOWER);
                        if (def_fp != 0) {
                            int16_t ally_fp = 0;
                            for (d = 0; d < 8; ++d) {
                                int16_t sx = (int16_t)(cx + x_offsets[d]);
                                int16_t sy = (int16_t)(cy + y_offsets[d]);
                                int16_t ally = find_or_report_unit_at_tile((uint8_t)sx, (uint8_t)sy);
                                if (ally >= 0 && (int16_t)(ovl13_units[ally].owner & 0x0F) == nation) {
                                    ally_fp = (int16_t)(ally_fp + get_unit_type_capability((uint8_t)ally, CHAIN_QUERY_TERRAIN_MATCHED_FIREPOWER));
                                }
                            }
                            if (def_fp >= ally_fp) {
                                continue;
                            }
                        }
                    }

                    if (odds >= 1000 || odds < 0) {
                        odds = 1000;
                    }
                    if (odds < 12 && !is_ship) {
                        dir_score = (int16_t)(dir_score - 999);
                    } else {
                        if (odds < 1) {
                            odds = 1;
                        }
                        dir_score = (int16_t)(dir_score + (odds << 2));
                    }
                }

                /* Direction-change inertia penalty. */
                if (u->last_direction >= 0 && u->last_direction < 8) {
                    int16_t turn_diff = ovl13_abs16((int16_t)(u->last_direction - direction_index));
                    if (turn_diff > 4) {
                        turn_diff = (int16_t)(8 - turn_diff);
                    }
                    dir_score = (int16_t)(dir_score - ((turn_diff * turn_diff) << 1));
                }

                /* Avoid enemies adjacent to the candidate tile (and enemy fortified ports for ships). */
                for (d = 0; d < 8; ++d) {
                    int16_t ax = (int16_t)(cx + x_offsets[d]);
                    int16_t ay = (int16_t)(cy + y_offsets[d]);
                    int16_t adj_owner = get_colony_owner_at_tile((uint8_t)ax, (uint8_t)ay);

                    if (adj_owner >= 0 && adj_owner != nation &&
                        (colony_flag_byte_get((uint8_t)nation, (uint8_t)adj_owner) & 96) == 32 &&
                        ovl13_unit_types[u->type].combat_attack_base == 0) {
                        int16_t scan = find_or_report_unit_at_tile((uint8_t)ax, (uint8_t)ay);
                        while (scan >= 0) {
                            if (ovl13_unit_types[ovl13_units[scan].type].combat_attack_base != 0) {
                                dir_score = (int16_t)(dir_score - 10);
                            }
                            scan = get_unit_next_link((uint8_t)scan);
                        }
                    }

                    if (is_ship != 0) {
                        int16_t adj_col = find_colony_at_coords_validated((uint8_t)ax, (uint8_t)ay);
                        if (adj_col >= 0 &&
                            (colony_flag_byte_get((uint8_t)nation, ovl13_colonies[adj_col].nation) & 96) == 32) {
                            int16_t fort_pen = 0;
                            int16_t scan;
                            if (get_colony_flag_bit((uint8_t)adj_col, 1) != 0) {
                                fort_pen = 20;
                            }
                            if (get_colony_flag_bit((uint8_t)adj_col, 2) != 0) {
                                fort_pen = 40;
                            }
                            scan = find_or_report_unit_at_tile((uint8_t)ax, (uint8_t)ay);
                            while (scan >= 0) {
                                if (ovl13_units[scan].type == 11) {
                                    fort_pen = (int16_t)(fort_pen + 30);
                                }
                                scan = get_unit_next_link((uint8_t)scan);
                            }
                            dir_score = (int16_t)(dir_score - fort_pen * (int16_t)u->holds_occupied);
                        }
                    }
                }

                /* Exploration bonuses when no immediate combat threat requires attention. */
                if (can_explore != 0) {
                    int16_t ex = (int16_t)(unit_x + ((int16_t)x_offsets[direction_index] << 2));
                    int16_t ey = (int16_t)(unit_y + ((int16_t)y_offsets[direction_index] << 2));

                    if (ovl13_coarse_occupied[(ex >> 2) * 18 + (ey >> 2)] == 0 &&
                        check_tile_is_ocean((uint8_t)ex, (uint8_t)ey) == 0 &&
                        check_bounds_2d((uint8_t)ex, (uint8_t)ey) != 0) {
                        dir_score = (int16_t)(dir_score + 8);
                    }
                    if (is_ship != 0 && direction_index >= 5 && direction_index <= 7 &&
                        unit_x > (int16_t)(map_size_x >> 1)) {
                        dir_score = (int16_t)(dir_score + 4);
                    }
                    for (d = 0; d < 8; ++d) {
                        int16_t nx = (int16_t)(ex + x_offsets[d]);
                        int16_t ny = (int16_t)(ey + y_offsets[d]);
                        if (check_bounds_2d((uint8_t)nx, (uint8_t)ny) == 0) {
                            continue;
                        }
                        if (nation < 4 && (screen_read_d((uint8_t)nx, (uint8_t)ny) & (uint8_t)(16u << nation)) == 0) {
                            if (check_tile_is_ocean((uint8_t)nx, (uint8_t)ny) == 0 || is_ship != 0) {
                                dir_score = (int16_t)(dir_score + 2);
                            }
                        }
                        if (get_colony_owner_at_tile((uint8_t)nx, (uint8_t)ny) >= 0) {
                            dir_score = (int16_t)(dir_score - 2);
                        }
                        if (want_found_colony != 0) {
                            int16_t nt = get_terrain_type_ex((uint8_t)nx, (uint8_t)ny);
                            dir_score = (int16_t)(dir_score + ovl13_terrain_table[nt].food_yield);
                        }
                    }
                }

                if (dir_score > best_dir_score) {
                    best_dir_score = dir_score;
                    next_direction = direction_index;
                    best_is_attack = is_attack;
                }
            }
        }
    }

    /* AI19: Apply chosen tactical direction, garrison lock, or hold-position orders. */
    if (trace_enabled != 0) {
        ovl_30_thunk_077E(ovl13_str_ai19, 0, 0, 0);
    }
    if (best_is_attack != 0) {
        int16_t moves_left = (int16_t)((uint8_t)get_unit_combat_strength((uint8_t)unit_index) - u->moves_spent);
        if (moves_left < 3) {
            next_direction = 8;
        }
        u->sprite = 57;
        goto apply_direction;
    }

    if (keep_in_garrison != 0) {
        select_colony((uint8_t)own_colony);
lock_garrison_and_stay:
        --ovl13_selected_colony->garrison_deficit;
        u->sprite = 71;
        goto stay_here;
    }

    if ((ovl13_unit_types[u->type].ai_flags & 1) != 0 && own_colony_range != 0) {
        int16_t blockade_prio = highest_matching_ai_priority(nation, unit_x, unit_y, 0);
        if (blockade_prio != 0 && blockade_prio <= 4 &&
            get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_ALL) < 2) {
            u->sprite = 66;
            goto stay_here;
        }
    }

    if ((ovl13_unit_types[u->type].ai_flags & 4) != 0 &&
        highest_matching_ai_priority(nation, unit_x, unit_y, 2) != 0 &&
        get_unit_type_capability((uint8_t)unit_index, CHAIN_QUERY_COUNT_ALL) < 2) {
        u->sprite = 101;
        goto stay_here;
    }

    if (!is_ship &&
        ovl13_unit_types[u->type].combat_attack_base > 1 &&
        any_combat_candidate != 0 &&
        find_unit_chain_tail_b((uint8_t)unit_index) == find_unit_chain_tail_a((uint8_t)unit_index)) {
        for (d = 0; d < 8; ++d) {
            int16_t vx = (int16_t)(unit_x + x_offsets[d]);
            int16_t vy = (int16_t)(unit_y + y_offsets[d]);
            int16_t vowner = get_indian_nation_at_tile((uint8_t)vx, (uint8_t)vy);
            if (vowner >= 0 && vowner != nation) {
                u->sprite = 70;
                goto stay_here;
            }
        }
    }
    u->sprite = 57;
    goto apply_direction;

stay_here:
    next_direction = 8;

apply_direction:
    u->last_direction = (int8_t)next_direction;
    if (next_direction == 8) {
        if (u->order != 5 && u->order != 6) {
            u->order = 5;
        }
        if ((u->flags & 2) != 0) {
            u->order = 6;
        }
    } else {
        unit_x = (int16_t)(unit_x + x_offsets[next_direction]);
        unit_y = (int16_t)(unit_y + y_offsets[next_direction]);
        if (check_bounds_2d((uint8_t)unit_x, (uint8_t)unit_y) != 0) {
            u->order = 12;
            u->goto_x = (uint8_t)unit_x;
            u->goto_y = (uint8_t)unit_y;
        }
    }

finalize_order:
    if (u->order == 10 || u->order == 0) {
        u->sprite = 48;
        u->order = 5;
    }
    if (u->order == 5) {
        unit_x = u->x;
        unit_y = u->y;
        for (d = 0; d < 8; ++d) {
            int16_t vx = (int16_t)(unit_x + x_offsets[d]);
            int16_t vy = (int16_t)(unit_y + y_offsets[d]);
            int16_t vowner = get_indian_nation_at_tile((uint8_t)vx, (uint8_t)vy);
            if (vowner >= 0 && vowner != nation &&
                (colony_flag_byte_get((uint8_t)nation, (uint8_t)vowner) & 64) != 0) {
                u->order = 0;
                break;
            }
        }
    }
    if (u->order == 11 && u->goto_x == u->x && u->goto_y == u->y) {
        if (ovl13_is_ship_type(u->type) && u->sprite == 49) {
            u->sprite = 66;
        }
        update_unit_field_02((uint8_t)unit_index);
    }
    return 0;
}

/* 24. Plan (if needed) and execute the current order for an AI unit. */
void dispatch_ai_unit_order(int16_t unit_index) {
    struct Ovl13Unit *u = &ovl13_units[unit_index];
    int16_t need_replan = 1;

    if (u->moves_spent != 0 && u->order == 11) {
        if ((ovl13_unit_types[u->type].ai_flags & 1) == 0) {
            need_replan = 0;
        } else if (find_adjacent_colony_owner(u->x, u->y, (uint8_t)(u->owner & 0x0F)) == 0) {
            need_replan = 0;
        } else if (u->sprite == 69) {
            --ovl13_census_transit_ship_count[u->owner & 0x0F];
        }
    }

    if (need_replan != 0) {
        if (plan_ai_unit_turn(unit_index) != 0) {
            return;
        }
    }

    switch (u->order) {
    case 7:
        ovl_08_thunk_11FA__far_191F_01FA(unit_index);
        break;
    case 8:
        ovl_08_thunk_11C2__far_191F_01C2(unit_index);
        break;
    case 9:
        ovl_08_thunk_1216__far_191F_0216(unit_index);
        break;
    case 11:
    case 12:
        ovl_08_thunk_14BA__far_191F_04BA(unit_index);
        break;
    case 10:
    default:
        assign_refresh_unit_budget(unit_index);
        break;
    }
}

/* 25. Constant stub returning 1 (purchase eligibility gate). */
uint16_t ovl_13_constant_one(void) {
    return 1;
}

/* 26. Purchase a ship/artillery candidate in Europe if the nation can afford it. */
int16_t purchase_ai_unit(int16_t candidate_index, int16_t chance_weight) {
    int16_t price;
    int16_t new_unit;
    int16_t dock_coord;

    (void)chance_weight;
    if (ovl_13_constant_one() == 0) {
        return 0;
    }

    price = ovl13_purchase_table[candidate_index].price;
    if ((int32_t)price > ovl13_selected_nation->gold) {
        return 0;
    }

    dock_coord = (int16_t)(ovl13_active_nation_word - 20);
    new_unit = create_unit(
        ovl13_purchase_table[candidate_index].type,
        (uint8_t)ovl13_active_nation_word,
        (uint8_t)dock_coord,
        (uint8_t)dock_coord
    );
    if (new_unit < 0) {
        return 0;
    }

    ovl13_units[new_unit].goto_x = ovl13_selected_nation->departure_x;
    ovl13_units[new_unit].goto_y = ovl13_selected_nation->departure_y;
    ovl13_units[new_unit].order = ovl13_is_ship_type(ovl13_units[new_unit].type) ? 0 : 1;
    ovl13_selected_nation->gold -= (int32_t)price;
    return 1;
}

/* 27. Refresh colony production/state via overlay 14. */
void refresh_ai_colony(int16_t colony_index) {
    ovl13_refresh_colony_overlay14(colony_index);
}

/* 28. Europe-side AI strategy: income, ship buying, immigration rush-buy,
 * outfitting soldiers/dragoons/pioneers/missionaries, and Europe trade voyages. */
void plan_ai_nation_strategy(int16_t nation) {
    int16_t dock_coord = (int16_t)(nation - 20);
    int16_t pioneer_armed_flag = 0;
    int16_t has_land_unit_on_dock = 0;
    int16_t outfitted_any = 0;
    int16_t has_veteran_building = 0;
    int16_t artillery_on_dock = 0;
    int16_t need_more_transport = 0;
    int16_t recruited_emergency = 0;
    int16_t skip_recruit_this_turn = 0;
    int16_t income_base;
    int16_t income_grant;
    int16_t need_any_ship;
    int16_t foreign_war_power;
    int16_t want_man_o_war;
    int16_t want_frigate;
    int16_t max_armed_ships;
    int16_t max_armed_ties;
    int16_t need_armed_parity;
    int16_t bought_ship = 0;
    int16_t dock_head;
    int16_t colony_desire;
    int16_t military_on_dock;
    int16_t max_ship_cap = 0;
    int16_t cargo_threshold;
    int16_t dispatched_any;
    int16_t i;

    turn_overlay_nation_turn_handler(nation);

    /* Periodic AI treasury grant scaled by year, colony count, and difficulty. */
    income_base = (int16_t)(ovl13_census_owned_colonies[nation] + ((int16_t)year - 1500) / 50);
    if ((int16_t)turn < 20) {
        income_base = 0;
    }
    if ((int16_t)year >= 1700) {
        income_base <<= 1;
    }
    income_grant = (int16_t)((int16_t)difficulty * income_base);
    if (difficulty == 3) {
        income_grant = (int16_t)(income_grant + (income_grant >> 1));
    }
    if (difficulty == 4) {
        income_grant <<= 1;
    }
    income_grant <<= 2;
    ovl13_selected_nation->gold += (int32_t)income_grant;

    for (i = 0; i < (int16_t)colony_count && has_veteran_building == 0; ++i) {
        select_colony((uint8_t)i);
        if ((int16_t)ovl13_selected_colony->nation == nation && get_colony_flag_bit_cur(13) != 0) {
            has_veteran_building = 1;
        }
    }

    if ((ovl13_game_options_low & 1) != 0) {
        int16_t scan = find_or_report_unit_at_tile((uint8_t)dock_coord, (uint8_t)dock_coord);
        while (scan >= 0) {
            int16_t next_u = get_unit_next_link((uint8_t)scan);
            if ((int16_t)(ovl13_units[scan].owner & 0x0F) == nation && ovl13_units[scan].type == 18) {
                delete_unit_from_array((uint8_t)scan);
                ++ovl13_royal_warships;
            }
            scan = next_u;
        }
    }

    /* Evaluate naval threat and ship purchasing needs. */
    need_any_ship = (ovl13_census_ship_count[nation] < 1) ? 1 : 0;
    foreign_war_power = 0;
    for (i = 0; i < 4; ++i) {
        if (i != nation) {
            foreign_war_power = (int16_t)(
                foreign_war_power +
                ovl13_unit_type_counts[i][16] +
                ((int16_t)ovl13_unit_type_counts[i][17] << 2)
            );
        }
    }
    foreign_war_power >>= 2;
    if ((ovl13_game_options_low & 1) != 0) {
        foreign_war_power = 0;
    }

    want_man_o_war = 0;
    if ((ovl13_threat2_colonies != 0 || ovl13_threat1_colonies != 0) && foreign_war_power != 0) {
        int16_t behind_threat = (
            (ovl13_census_owned_colonies[nation] >> 1) <= ovl13_threat2_colonies ||
            (int16_t)(ovl13_census_colony_pop_clamped[nation] >> 1) <= ovl13_threat2_population ||
            ((int16_t)turn > 200 && ovl13_selected_nation->gold >= 2000)
        );
        if (behind_threat != 0 &&
            ovl13_unit_type_counts[nation][17] == 0 &&
            ovl13_unit_type_counts[ovl13_human_nation_word][17] != 0) {
            want_man_o_war = 1;
        }
    }

    want_frigate = 0;
    if ((ovl13_threat2_colonies != 0 || ovl13_threat1_colonies != 0) &&
        foreign_war_power != 0 && want_man_o_war == 0) {
        int16_t behind_threat = (
            (ovl13_census_owned_colonies[nation] >> 1) <= ovl13_threat1_colonies ||
            (int16_t)(ovl13_census_colony_pop_clamped[nation] >> 1) <= ovl13_threat1_population ||
            ((int16_t)turn > 100 && ovl13_selected_nation->gold >= 1000)
        );
        if (behind_threat != 0 &&
            ovl13_unit_type_counts[nation][16] < 2 &&
            ovl13_unit_type_counts[ovl13_human_nation_word][16] != 0) {
            want_frigate = 1;
        }
    }

    if (need_any_ship != 0 && ovl13_selected_nation->gold < (int32_t)ovl13_price_caravel) {
        ovl13_selected_nation->gold = (int32_t)ovl13_price_caravel;
    }
    if (want_frigate != 0 && ovl13_selected_nation->gold < (int32_t)ovl13_price_frigate) {
        ovl13_selected_nation->gold = (int32_t)ovl13_price_frigate;
    }
    if (want_man_o_war != 0 && ovl13_selected_nation->gold < (int32_t)ovl13_price_man_o_war) {
        ovl13_selected_nation->gold = (int32_t)ovl13_price_man_o_war;
    }

    max_armed_ships = 0;
    for (i = 0; i < 4; ++i) {
        if ((int16_t)ovl13_census_armed_ship_count[i] > max_armed_ships) {
            max_armed_ships = ovl13_census_armed_ship_count[i];
        }
    }
    max_armed_ties = 0;
    for (i = 0; i < 4; ++i) {
        if ((int16_t)ovl13_census_armed_ship_count[i] == max_armed_ships) {
            ++max_armed_ties;
        }
    }
    need_armed_parity = (
        want_man_o_war != 0 ||
        (int16_t)ovl13_census_armed_ship_count[nation] < max_armed_ships ||
        max_armed_ties > 1
    ) ? 1 : 0;

    if (((((int16_t)(ovl13_census_colonist_count[nation] >> 1) +
           ((int16_t)ovl13_census_owned_colonies[nation] << 1)) >> 1) >=
         (int16_t)ovl13_census_ship_capacity[nation]) &&
        (ovl13_game_options_low & 1) == 0) {
        need_more_transport = 1;
    }

    if ((ovl13_game_options_low & 1) == 0 &&
        (int16_t)(ovl13_census_colonist_count[nation] >> 1) + (int16_t)ovl13_census_owned_colonies[nation] >=
        (int16_t)ovl13_census_ship_capacity[nation]) {
        bought_ship = 0;
        if (want_man_o_war != 0) {
            bought_ship = purchase_ai_unit(5, 100);
            if (bought_ship == 0) {
                return;
            }
        }
        if (want_frigate != 0) {
            bought_ship = purchase_ai_unit(4, 100);
            if (bought_ship == 0) {
                return;
            }
        }
        if (bought_ship == 0 && ovl13_census_armed_ship_count[nation] < 8 &&
            random_in_range(0, 1) != 0 && need_armed_parity != 0) {
            bought_ship = purchase_ai_unit(5, 35);
        }
        if (bought_ship == 0 && random_in_range(0, 3) != 0) {
            bought_ship = purchase_ai_unit(3, 50);
        }
        if (bought_ship == 0 && random_in_range(0, 1) == 0 && ovl13_census_ship_capacity[nation] < 12) {
            bought_ship = purchase_ai_unit(2, 20);
        }
        if (bought_ship == 0 && ovl13_census_ship_capacity[nation] <= 2) {
            bought_ship = purchase_ai_unit(1, 20);
        }
        if (bought_ship == 0 && ovl13_census_armed_ship_count[nation] < 4 &&
            random_in_range(0, 3) == 0 && need_armed_parity != 0 && need_more_transport == 0) {
            bought_ship = purchase_ai_unit(4, 30);
        }
    }

    if (bought_ship == 0 && need_any_ship != 0) {
        return;
    }

    /* Check artillery on dock; purchase one if colonies need muskets/defense. */
    dock_head = find_or_report_unit_at_tile((uint8_t)dock_coord, (uint8_t)dock_coord);
    artillery_on_dock = get_unit_type_capability((uint8_t)dock_head, CHAIN_QUERY_COUNT_TYPE_11);
    if (artillery_on_dock == 0 &&
        (ovl13_game_options_low & 1) == 0 &&
        (int8_t)ovl13_colonies_needing_muskets > 0 &&
        random_in_range(0, 3) == 0 &&
        need_more_transport == 0 &&
        ovl13_census_ship_capacity[nation] > 4) {
        (void)purchase_ai_unit(0, 20);
        dock_head = find_or_report_unit_at_tile((uint8_t)dock_coord, (uint8_t)dock_coord);
        artillery_on_dock = get_unit_type_capability((uint8_t)dock_head, CHAIN_QUERY_COUNT_TYPE_11);
    }

    colony_desire = score_ai_nation(nation);
    {
        int16_t scan = dock_head;
        while (scan >= 0) {
            if (!ovl13_is_ship_type(ovl13_units[scan].type)) {
                has_land_unit_on_dock = 1;
            }
            scan = get_unit_next_link((uint8_t)scan);
        }
    }

    if (((int16_t)turn % 3) == 0) {
        skip_recruit_this_turn = 1;
    }
    if (ovl13_census_owned_colonies[nation] == 0) {
        skip_recruit_this_turn = 0;
    }

    /* Rush-buy an immigrant from the Europe dock when conditions allow. */
    if ((ovl13_game_options_low & 1) == 0 &&
        has_land_unit_on_dock == 0 &&
        need_more_transport == 0 &&
        skip_recruit_this_turn == 0 &&
        (int16_t)(int8_t)ovl13_nation_growth_colonies[nation] - (int16_t)ovl13_census_unarmed_units[nation] >=
        (int16_t)(ovl13_census_owned_colonies[nation] >> 1)) {
        int16_t base_cost = (int16_t)((ovl13_selected_nation->recruit_count - difficulty + 7) * 20);
        int16_t discount = (int16_t)crt_signed_long_divide(
            (int32_t)base_cost * (int32_t)ovl13_selected_nation->crosses,
            -1 - (int32_t)ovl13_selected_nation->crosses_needed
        );
        int16_t rush_cost = (int16_t)(base_cost + discount);
        int16_t reserve = (int16_t)(((int16_t)(30 * (int16_t)ovl13_census_colonist_count[nation]) - (int16_t)turn) << 1);
        if (reserve < 0) {
            reserve = 0;
        }
        if (ovl13_selected_nation->gold >= (int32_t)(rush_cost + reserve)) {
            int16_t slot;
            int16_t recruited;

            ovl13_selected_nation->gold -= (int32_t)rush_cost;
            slot = random_in_range(0, 2);
            recruited = ovl13_recruit_from_dock(ovl13_selected_nation->recruit[slot]);
            if (recruited >= 0) {
                dock_head = recruited;
                ovl13_selected_nation->recruit[slot] = ovl13_roll_dock_recruit(0);
            }
        }
    }

    /* Two passes over dock units: arm soldiers/dragoons, equip pioneers, or ordain missionaries. */
    for (i = 0; i < 2; ++i) {
        int16_t u_idx = find_or_report_unit_at_tile((uint8_t)dock_coord, (uint8_t)dock_coord);
        dock_head = u_idx;
        for (; u_idx >= 0; u_idx = get_unit_next_link((uint8_t)u_idx)) {
            struct Ovl13Unit *du = &ovl13_units[u_idx];
            int16_t is_specialist;

            if ((ovl13_game_options_low & 1) != 0) {
                continue;
            }
            if (get_colony_owner_status((uint8_t)u_idx) < 0) {
                continue;
            }
            is_specialist = unit_type_check_c((uint8_t)(int8_t)du->profession);
            if ((is_specialist != 0 && i == 0) || (is_specialist == 0 && i != 0)) {
                continue;
            }

            if (du->type == 2) {
                pioneer_armed_flag |= colony_desire;
            }

            if (du->type == 0 && skip_recruit_this_turn == 0) {
                int16_t spec_bias = (unit_type_check_c((uint8_t)(int8_t)du->profession) != 0) ? 1 : 0;
                int16_t try_arm = 0;

                if ((int8_t)ovl13_colonies_needing_muskets > 0 && random_in_range(0, (uint8_t)(spec_bias + 1)) == 0) {
                    try_arm = 1;
                } else if (colony_desire != 0 &&
                           random_in_range(0, (uint8_t)(spec_bias + 2)) == 0 &&
                           (int16_t)turn >= 100) {
                    try_arm = 1;
                }

                if (try_arm != 0) {
                    int16_t musket_cost = (int16_t)(ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_MUSKETS) * 50);
                    if (ovl13_selected_nation->spare_muskets_50 != 0) {
                        musket_cost = 0;
                    }
                    if (ovl13_selected_nation->gold >= (int32_t)musket_cost && need_more_transport == 0) {
                        int16_t horse_cost;

                        if (ovl13_selected_nation->spare_muskets_50 != 0) {
                            --ovl13_selected_nation->spare_muskets_50;
                        } else {
                            ovl_04_thunk_1C14(CARGO_MUSKETS, 50);
                        }
                        ovl13_selected_nation->gold -= (int32_t)musket_cost;
                        du->type = 1;

                        if (unit_type_check_c((uint8_t)(int8_t)du->profession) != 0) {
                            int16_t swap_prof = PROF_FREE_COLONIST_ALT;
                            int16_t r;
                            for (r = 0; r < 3; ++r) {
                                if (unit_type_check_c(ovl13_selected_nation->recruit[r]) == 0) {
                                    swap_prof = ovl13_selected_nation->recruit[r];
                                    ovl13_selected_nation->recruit[r] = du->profession;
                                    break;
                                }
                            }
                            du->profession = (uint8_t)swap_prof;
                        }

                        colony_desire = 0;
                        outfitted_any = 1;
                        --ovl13_colonies_needing_muskets;

                        if (has_veteran_building != 0) {
                            int16_t total_mil = (int16_t)(ovl13_unit_type_counts[nation][4] + ovl13_unit_type_counts[nation][1]);
                            if ((int16_t)ovl13_census_veteran_count[nation] >= random_in_range(0, (uint8_t)total_mil)) {
                                du->profession = PROF_VETERAN_SOLDIER;
                            }
                        }

                        horse_cost = (int16_t)(ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_HORSES) * 50);
                        if (ovl13_selected_nation->spare_horses >= 50) {
                            horse_cost = 0;
                        }
                        if (ovl13_selected_nation->gold >= (int32_t)horse_cost) {
                            ovl13_selected_nation->gold -= (int32_t)horse_cost;
                            du->type = 4;
                            if (ovl13_selected_nation->spare_horses >= 50) {
                                ovl13_selected_nation->spare_horses = (uint16_t)(ovl13_selected_nation->spare_horses - 50);
                            } else {
                                ovl_04_thunk_1C14(CARGO_HORSES, 50);
                            }
                        }
                        continue;
                    }
                }
            }

            if (du->type == 0 &&
                colony_desire - (int16_t)ovl13_unit_type_counts[nation][2] > 0 &&
                random_in_range(0, 2) == 0 &&
                pioneer_armed_flag == 0) {
                if ((int16_t)turn >= 100 &&
                    (int16_t)ovl13_unit_type_counts[nation][2] >= random_in_range(0, 2)) {
                    continue;
                }
                if (unit_type_check_c((uint8_t)(int8_t)du->profession) != 0 &&
                    random_in_range(0, 4) != 0) {
                    continue;
                }
                {
                    int16_t tools_cost = (int16_t)(ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_TOOLS) * 100);
                    if (ovl13_selected_nation->gold >= (int32_t)tools_cost) {
                        ovl13_selected_nation->gold -= (int32_t)tools_cost;
                        ovl_04_thunk_1C14(CARGO_TOOLS, 100);
                        du->type = 2;
                        pioneer_armed_flag |= colony_desire;
                        colony_desire = 0;
                        outfitted_any = 1;
                        --ovl13_colonies_needing_tools;
                        continue;
                    }
                }
            }

            if (du->type == 0 &&
                ovl13_unit_type_counts[nation][3] == 0 &&
                (int16_t)turn > 50 &&
                ((int16_t)turn < 200 || random_in_range(0, 3) == 0) &&
                ((int16_t)turn % 7) == 0) {
                if (unit_type_check_c((uint8_t)(int8_t)du->profession) == 0 ||
                    random_in_range(0, 7) == 0) {
                    du->type = 3;
                    ++ovl13_unit_type_counts[nation][3];
                }
            }
        }
    }

    /* Emergency military recruitment to fill waiting transport ships at dock. */
    military_on_dock = get_unit_type_capability((uint8_t)dock_head, CHAIN_QUERY_COUNT_COMBAT_CLASS);
    if ((ovl13_game_options_low & 1) != 0) {
        military_on_dock = (int16_t)(military_on_dock + get_unit_type_capability((uint8_t)dock_head, CHAIN_QUERY_COUNT_TYPE_11));
    }

    if (military_on_dock != 0 &&
        need_more_transport == 0 &&
        skip_recruit_this_turn == 0 &&
        (ovl13_game_options_low & 1) == 0) {
        int16_t free_slots;
        int16_t bought_more;

        max_ship_cap = get_unit_type_capability((uint8_t)dock_head, CHAIN_QUERY_MAX_ACTIVE_SHIP_CARGO);
        free_slots = (int16_t)(max_ship_cap - military_on_dock);

        if ((int16_t)turn > 80) {
            while ((uint16_t)(ovl13_selected_nation->spare_muskets_50 + 1u) < (uint16_t)(ovl13_selected_nation->spare_horses / 50u)) {
                ovl13_selected_nation->spare_horses = (uint16_t)(ovl13_selected_nation->spare_horses - 50u);
                ++ovl13_selected_nation->spare_muskets_50;
            }
            while ((uint16_t)(ovl13_selected_nation->spare_horses / 50u + 1u) < (uint16_t)ovl13_selected_nation->spare_muskets_50) {
                --ovl13_selected_nation->spare_muskets_50;
                ovl13_selected_nation->spare_horses = (uint16_t)(ovl13_selected_nation->spare_horses + 50u);
            }
        }

        if (artillery_on_dock == 0 && max_ship_cap >= 6) {
            int16_t art_cost = 0;
            if ((int16_t)turn >= 40) {
                art_cost = (int16_t)((10 - (int16_t)difficulty) * 100);
            }
            if (ovl13_selected_nation->free_artillery_count != 0) {
                --ovl13_selected_nation->free_artillery_count;
                art_cost = 0;
            }
            if (ovl13_selected_nation->gold >= (int32_t)art_cost) {
                int16_t art_unit = create_unit(11, (uint8_t)nation, (uint8_t)dock_coord, (uint8_t)dock_coord);
                if (art_unit >= 0) {
                    --free_slots;
                    ovl13_selected_nation->gold -= (int32_t)art_cost;
                }
            }
        }

        do {
            int16_t base_cost = (int16_t)((((ovl13_selected_nation->recruit_count + 7) << 1) - (difficulty & 0xFE)) * 10);
            int16_t total_cost = (int16_t)(
                base_cost +
                (int16_t)crt_signed_long_divide(
                    (int32_t)base_cost * (int32_t)ovl13_selected_nation->crosses,
                    -1 - (int32_t)ovl13_selected_nation->crosses_needed
                )
            );

            bought_more = 0;
            if (ovl13_selected_nation->spare_muskets_50 == 0) {
                total_cost = (int16_t)(total_cost + ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_MUSKETS) * 50);
            }
            if ((int16_t)turn >= 100) {
                total_cost = (int16_t)(total_cost + (int16_t)((int32_t)((int16_t)difficulty * total_cost * 10) / -100));
            }

            if (ovl13_selected_nation->gold >= (int32_t)total_cost) {
                int16_t slot = random_in_range(0, 2);
                int16_t new_u = ovl13_recruit_from_dock(ovl13_selected_nation->recruit[slot]);
                struct Ovl13Unit *nu;
                int16_t horse_cost;

                if (new_u < 0) {
                    break;
                }
                nu = &ovl13_units[new_u];

                if (nu->type == 1 || nu->type == 4) {
                    if (ovl13_selected_nation->spare_muskets_50 == 0) {
                        total_cost = (int16_t)(total_cost - ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_MUSKETS) * 50);
                        ovl_04_thunk_1A2E(CARGO_MUSKETS, 50);
                    } else {
                        ++ovl13_selected_nation->spare_muskets_50;
                    }
                } else if (nu->type == 2) {
                    total_cost = (int16_t)(total_cost - ovl_04_thunk_19EA__far_191F_09EA(CARGO_TOOLS) * 100);
                    ovl_04_thunk_1A2E(CARGO_TOOLS, 100);
                } else if (nu->type == 5) {
                    nu->type = 4;
                }

                if (nu->type != 4) {
                    nu->type = 1;
                    if (unit_type_check_c((uint8_t)(int8_t)nu->profession) != 0) {
                        int16_t swap_prof = PROF_FREE_COLONIST_ALT;
                        int16_t r;
                        for (r = 0; r < 3; ++r) {
                            if (unit_type_check_c(ovl13_selected_nation->recruit[r]) == 0) {
                                swap_prof = ovl13_selected_nation->recruit[r];
                                ovl13_selected_nation->recruit[r] = nu->profession;
                                break;
                            }
                        }
                        nu->profession = (uint8_t)swap_prof;
                    }
                }

                ovl13_selected_nation->gold -= (int32_t)total_cost;
                if (ovl13_selected_nation->spare_muskets_50 == 0) {
                    ovl_04_thunk_1C14(CARGO_MUSKETS, 50);
                } else {
                    --ovl13_selected_nation->spare_muskets_50;
                }

                if (has_veteran_building != 0 && nu->profession != PROF_VETERAN_SOLDIER) {
                    int16_t total_mil = (int16_t)(ovl13_unit_type_counts[nation][4] + ovl13_unit_type_counts[nation][1]);
                    if ((int16_t)ovl13_census_veteran_count[nation] >= random_in_range(0, (uint8_t)total_mil)) {
                        nu->profession = PROF_VETERAN_SOLDIER;
                    }
                }

                horse_cost = (int16_t)(ovl_04_thunk_1C3E__far_191F_0C3E(CARGO_HORSES) * 50);
                if ((int16_t)turn >= 100) {
                    horse_cost = (int16_t)(horse_cost + (int16_t)((int32_t)((int16_t)difficulty * horse_cost * 10) / -100));
                }
                if (ovl13_selected_nation->spare_horses >= 50) {
                    horse_cost = 0;
                }
                if (ovl13_selected_nation->gold >= (int32_t)horse_cost) {
                    ovl13_selected_nation->gold -= (int32_t)horse_cost;
                }
                nu->type = 4;
                if (ovl13_selected_nation->spare_horses >= 50) {
                    ovl13_selected_nation->spare_horses = (uint16_t)(ovl13_selected_nation->spare_horses - 50);
                } else {
                    ovl_04_thunk_1C14(CARGO_HORSES, 50);
                }

                ovl13_selected_nation->recruit[slot] = ovl13_roll_dock_recruit(0);
                recruited_emergency = 1;
                bought_more = 1;
                free_slots = (int16_t)(free_slots - ovl13_unit_types[nu->type].transport_slots);
            }
        } while (bought_more != 0 && free_slots > 0);
    }

    /* Unload arriving ships at Europe dock, buy needed colony supplies, and sail back. */
    cargo_threshold = (int16_t)(ovl13_census_europe_land_count[nation] + (ovl13_turn_word & 1));
    do {
        int16_t scan = find_or_report_unit_at_tile((uint8_t)dock_coord, (uint8_t)dock_coord);
        dispatched_any = 0;

        while (dispatched_any == 0 && scan >= 0) {
            struct Ovl13Unit *su = &ovl13_units[scan];
            int16_t cargo;

            if (((su->flags & 0x80) == 0 || su->type == 11) && ovl13_is_ship_type(su->type)) {
                su->colony_id = 255;

                while (su->holds_occupied != 0) {
                    int16_t ctype = get_sorted_pos((uint8_t)scan, 0);
                    if (ctype == CARGO_MUSKETS) {
                        int16_t qty = (int16_t)get_nibble((uint8_t)scan, 0);
                        int16_t packs = (int16_t)((qty + 49) / 50);
                        nibble_table_base = packs;
                        ovl13_selected_nation->spare_muskets_50 =
                            (uint8_t)(ovl13_selected_nation->spare_muskets_50 + (uint8_t)packs);
                        sorted_list_reindex((uint8_t)scan, 0);
                    } else if (ctype == CARGO_HORSES) {
                        sorted_list_reindex((uint8_t)scan, 0);
                        ovl13_selected_nation->spare_horses =
                            (uint16_t)(ovl13_selected_nation->spare_horses + (uint16_t)nibble_table_base);
                    } else {
                        int16_t proceeds = ovl_04_thunk_1DC6(scan, 0, 100);
                        ovl13_update_nation_treasury(ovl13_europe_nation_index, (int32_t)proceeds);
                    }
                }

                if (recruited_emergency != 0 &&
                    (int16_t)ovl13_unit_types[su->type].cargo_capacity == max_ship_cap) {
                    recruited_emergency = 0;
                    dispatched_any = 1;
                    ovl_08_thunk_1EC2(scan);
                } else {
                    for (cargo = 15; cargo >= 0; --cargo) {
                        if (su->holds_occupied == ovl13_unit_types[su->type].cargo_capacity ||
                            need_more_transport != 0 ||
                            ovl13_census_owned_colonies[nation] == 0) {
                            break;
                        }
                        if (ovl13_cargo_need_counts[cargo] < (int8_t)cargo_threshold &&
                            skip_recruit_this_turn == 0) {
                            continue;
                        }
                        if ((outfitted_any != 0 || pioneer_armed_flag != 0) &&
                            (int16_t)ovl13_unit_types[su->type].cargo_capacity - (int16_t)su->holds_occupied <= 2 &&
                            skip_recruit_this_turn == 0) {
                            continue;
                        }
                        {
                            int16_t buy_cost = (int16_t)(
                                ovl_04_thunk_1C3E__far_191F_0C3E(cargo) * ovl13_cargo_transfer_qty
                            );
                            if (ovl13_selected_nation->gold >= (int32_t)buy_cost) {
                                ovl_04_thunk_1D8E(scan, cargo, 100);
                                --ovl13_cargo_need_counts[cargo];
                            }
                        }
                    }
                    ovl_08_thunk_1EC2(scan);
                    dispatched_any = 1;
                }
            }
            scan = get_unit_next_link((uint8_t)scan);
        }
    } while (dispatched_any != 0);
}

/* 29. Top-level European AI turn driver for `nation`. */
void run_ai_nation_turn(int16_t nation) {
    int16_t trace_enabled = 0;
    int16_t banner_color;
    int16_t did_any_move;
    int16_t i;
    int16_t unit_index;

    ovl13_last_processed_unit = -1;
    ovl13_diplomatic_pause_flag = 0;
    seed_random_tile(ovl13_random_seed);
    ovl13_active_nation_word = nation;
    advance_turn_inner_18772(nation);
    draw_fill_offscreen(ovl13_nation_palette_colors[nation]);
    banner_color = (int16_t)(ovl13_nation_palette_colors[nation] - 8);

    casm_memset_bytes(ovl13_cargo_need_counts, 0, 16);
    ovl13_nation_growth_colonies[nation] = 0;
    ovl13_contested_region_count = 0;
    for (i = 0; i < 16; ++i) {
        if ((ovl13_region_flags[i] & 8) != 0) {
            ++ovl13_contested_region_count;
        }
    }

    draw_sprite_to_offscreen(0, (uint8_t)banner_color);

    /* Refresh every colony owned by `nation` and tally supply deficits. */
    for (i = 0; i < (int16_t)colony_count; ++i) {
        struct Ovl13Colony *col;
        if ((int16_t)ovl13_colonies[i].nation != nation) {
            continue;
        }
        refresh_ai_colony(i);
        col = ovl13_selected_colony;
        if (col->needed_cargo >= 0) {
            ++ovl13_cargo_need_counts[col->needed_cargo];
        }
        if (col->needed_cargo == CARGO_MUSKETS) {
            ++ovl13_colonies_needing_muskets;
        }
        if (col->stock[CARGO_MUSKETS] == 0) {
            ++ovl13_colonies_needing_muskets;
        }
        if (col->stock[CARGO_HORSES] == 0) {
            ++ovl13_colonies_needing_horses;
        }
        if (col->stock[CARGO_TOOLS] == 0) {
            ++ovl13_colonies_needing_tools;
        }
        if ((col->threat_flags & 16) != 0) {
            ++ovl13_nation_growth_colonies[nation];
        }
        col->production_bonus_flags = (uint8_t)(col->production_bonus_flags & 0xDF);
    }

    draw_sprite_to_offscreen(1, (uint8_t)banner_color);
    casm_memcpy_bytes(ovl13_cargo_need_snapshot, ovl13_cargo_need_counts, 16);

    /* Account for wagons already serving colonies and ships carrying supplies. */
    for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
        const struct Ovl13Unit *u = &ovl13_units[unit_index];
        if ((int16_t)(u->owner & 0x0F) != nation) {
            continue;
        }
        if (u->type == 12 && (int8_t)u->colony_id >= 0) {
            select_colony(u->colony_id);
            if ((int16_t)ovl13_selected_colony->nation == nation) {
                ovl13_selected_colony->production_bonus_flags =
                    (uint8_t)(ovl13_selected_colony->production_bonus_flags | 0x20);
            }
        }
        if (ovl13_is_ship_type(u->type)) {
            for (i = 0; i < (int16_t)u->holds_occupied; ++i) {
                int16_t ctype = get_sorted_pos((uint8_t)unit_index, (uint8_t)i);
                --ovl13_cargo_need_counts[ctype];
            }
        }
        if (u->type == 2) {
            --ovl13_colonies_needing_tools;
        }
    }

    /* Tick down diplomatic cooldowns / truce flags for all 4 European powers. */
    for (i = 0; i < 4; ++i) {
        if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)i) & 8) != 0 &&
            ovl13_nations[nation].relationship_timers[i] == 0 &&
            random_in_range(0, 3) == 0) {
            ovl13_nations[nation].policy_flags[i] =
                (uint8_t)((ovl13_nations[nation].policy_flags[i] & 0xB7) | 0x01);
        }
        if (ovl13_nations[nation].relationship_timers[i] != 0) {
            --ovl13_nations[nation].relationship_timers[i];
        }
    }

    draw_sprite_to_offscreen(2, (uint8_t)banner_color);
    select_music_for_state();
    plan_ai_nation_strategy(nation);

    draw_sprite_to_offscreen(3, (uint8_t)banner_color);
    select_music_for_state();
    rebuild_ai_priority_entries(nation);
    plan_ai_nation_turn(nation);

    draw_sprite_to_offscreen(4, (uint8_t)banner_color);
    select_music_for_state();
    set_music_driver();

    /* Execute unit moves in rounds until no unit of `nation` moves further. */
    do {
        int16_t pass;

        select_music_for_state();
        poll_mouse_input_state();
        if (ovl13_turn_exit_flag != 0 && (mouse_click_event != 0 || keyboard_buffer_has_key() != 0)) {
            int16_t key = crt_toupper_check((uint8_t)read_key());
            if (key == 'J') {
                ovl13_turn_endgame_flag = 1;
            } else {
                ovl_26_thunk_05B6(5);
                ovl13_game_active_word = 0;
            }
        }

        did_any_move = 0;
        for (pass = 0; pass < 2; ++pass) {
            did_any_move = 0;
            for (unit_index = (int16_t)unit_count - 1; did_any_move == 0 && unit_index >= 0; --unit_index) {
                const struct Ovl13Unit *u = &ovl13_units[unit_index];
                int16_t is_special = (u->type == 12 || u->type == 10 || u->type == 11) ? 1 : 0;
                int16_t eligible = (pass != 0 || is_special != 0) ? 1 : 0;

                while (ovl13_check_unit_has_moves(unit_index) != 0 && eligible != 0) {
                    int16_t prev_unit_count = (int16_t)unit_count;

                    if (unit_index == ovl13_last_processed_unit) {
                        ++ovl13_unit_repeat_counter;
                        if (ovl13_unit_repeat_counter > 20) {
                            assign_refresh_unit_budget(unit_index);
                        }
                    } else {
                        ovl13_last_processed_unit = unit_index;
                        ovl13_unit_repeat_counter = 0;
                    }

                    if (ovl13_turn_attack_pending != 0 &&
                        (nation == ovl13_view_nation_word || ovl13_show_all_nations_word != 0)) {
                        ovl13_cursor_game_mode = 0;
                        active_unit = unit_index;
                        if (check_bounds_2d(u->x, u->y) != 0) {
                            viewport_target_x = u->x;
                            viewport_target_y = u->y;
                        }
                        ovl_09_thunk_055E(1, 0);
                        prev_unit_count = (int16_t)unit_count;
                    }

                    if (trace_enabled != 0) {
                        ovl_30_thunk_077E(ovl13_str_pass_unit_special, pass, unit_index, (int8_t)u->profession);
                        ovl_30_thunk_077E(ovl13_str_class_locxy, u->type, u->x, u->y);
                    }

                    dispatch_ai_unit_order(unit_index);

                    if ((int16_t)unit_count == prev_unit_count && is_special != 0 &&
                        ovl13_check_unit_has_moves(unit_index) == 0) {
                        int16_t escort_prio;
                        if (u->type == 10) {
                            escort_prio = 2;
                        } else if (u->type == 11) {
                            escort_prio = 3;
                        } else {
                            escort_prio = 1;
                        }
                        insert_ai_priority_entry(nation, u->x, u->y, 2, escort_prio);
                    }

                    if (ovl13_turn_attack_pending != 0 &&
                        (nation == ovl13_view_nation_word || ovl13_show_all_nations_word != 0) &&
                        ((int16_t)unit_count != prev_unit_count || ovl13_check_unit_has_moves(unit_index) == 0)) {
                        uint32_t start_tick = get_timer_count_indirect();
                        while ((int32_t)(get_timer_count_indirect() - start_tick) < 30) {}
                    }

                    did_any_move = 1;
                    if (ovl13_turn_exit_flag != 0) {
                        ovl13_cursor_game_mode = 1;
                    }
                }
            }
        }

        wait_for_mouse_release((uint16_t)did_any_move);
    } while (did_any_move != 0);

    draw_sprite_to_offscreen(5, (uint8_t)banner_color);
}
