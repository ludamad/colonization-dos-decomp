/* Portable C89/C99 source for Sid Meier's Colonization VROOMM overlay 03
 * (colony turn processing, production/spoilage/starvation/rebel sentiment,
 * coastal defense, colony founding/removal, refits, and endgame checks). */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ── Module-local structures for DS records and turn-specific fields ── */

/* DS:0x5D46 / DS:0x8542 — Colony turn-specific fields (202-byte record). */
struct Ovl03ColonyTurnFields {
    uint8_t x;                          /* +0x00 */
    uint8_t y;                          /* +0x01 */
    uint8_t name[24];                   /* +0x02 */
    uint8_t nation;                     /* +0x1A */
    uint8_t condition_flags;            /* +0x1B */
    uint8_t production_bonus_flags;     /* +0x1C */
    uint8_t status_1d;                  /* +0x1D */
    uint8_t reserved_1e;                /* +0x1E */
    int8_t population;                  /* +0x1F */
    uint8_t occupation[32];             /* +0x20 */
    uint8_t profession[32];             /* +0x40 */
    uint8_t reserved_60[16];            /* +0x60 */
    int8_t tiles[20];                   /* +0x70 */
    uint8_t buildings[6];               /* +0x84 */
    uint16_t aux_flags_8a;              /* +0x8A */
    uint8_t aux_8c;                     /* +0x8C */
    uint8_t aux_8d;                     /* +0x8D */
    uint8_t aux_8e;                     /* +0x8E */
    uint8_t aux_8f;                     /* +0x8F */
    uint16_t export_mask;               /* +0x90 */
    uint16_t hammers;                   /* +0x92 */
    uint8_t building_in_production;     /* +0x94 */
    uint8_t storage_capacity_tier;      /* +0x95 */
    uint8_t school_tier;                /* +0x96 */
    uint8_t depletion_progress;         /* +0x97 */
    uint16_t aux_98;                    /* +0x98 */
    int16_t stock[16];                  /* +0x9A */
    uint8_t known_population[4];        /* +0xBA */
    uint8_t known_fortification[4];     /* +0xBE */
    int32_t rebel_dividend;             /* +0xC2 */
    int32_t rebel_divisor;              /* +0xC6 */
};

/* DS:0x8808 / DS:0x84FC — Nation turn-specific fields (316-byte record). */
struct Ovl03NationTurnFields {
    uint8_t flags;                      /* +0x00 */
    int8_t tax_rate;                    /* +0x01 */
    uint8_t reserved_02[12];
    uint16_t liberty_bells_last_turn;   /* +0x0E */
    uint8_t reserved_10[9];
    uint8_t strength_factor;            /* +0x19 */
    uint8_t last_reported_strength;     /* +0x1A */
    uint8_t reserved_1b[7];
    int32_t sales_tax_total;            /* +0x22 */
    int32_t sales_net_total;            /* +0x26 */
    int32_t gold;                       /* +0x2A */
    uint16_t crosses;                   /* +0x2E */
    uint8_t reserved_30[2];
    uint8_t arrival_x;                  /* +0x32 */
    uint8_t arrival_y;                  /* +0x33 */
    uint8_t reserved_34[20];
    uint8_t new_ship_count;             /* +0x48 */
    uint8_t overflow_batches;           /* +0x49 */
    int16_t overflow_goods;             /* +0x4A */
    uint8_t reserved_4c[48];
    int32_t overflow_value[16];         /* +0x7C */
    int32_t overflow_events[16];        /* +0xBC */
    uint8_t reserved_fc[64];
};

/* DS:0x9E18 — Active trade route stop record. */
struct Ovl03RouteStop {
    uint16_t colony;
};

/* DS:0x5230 — Unit type descriptor (14-byte stride). */
struct Ovl03UnitTypeRecord {
    uint16_t name_index;                /* +0x00 (DS:0x5230) */
    uint8_t reserved_02[3];
    uint8_t refit_limit;                /* +0x05 (DS:0x5235) */
    uint8_t reserved_06[8];
};

/* DS:0x8EA2 — Profession descriptor (8-byte stride). */
struct Ovl03ProfessionRecord {
    uint16_t base_name_resource_index;  /* +0x00 (DS:0x8EA2) */
    uint16_t expert_plural_name_index;  /* +0x02 (DS:0x8EA4) */
    int16_t teaching_category;          /* +0x04 (DS:0x8EA6) */
    int16_t train_cost;                 /* +0x06 (DS:0x8EA8) */
};

/* DS:0x540E — Player record (52-byte stride; control byte at +0x31 = DS:0x543F). */
struct Ovl03PlayerRecord {
    uint8_t name[24];                   /* +0x00 (DS:0x540E) */
    uint8_t country[24];                /* +0x18 (DS:0x5426) */
    uint8_t reserved_30;                /* +0x30 */
    uint8_t ai_control;                 /* +0x31 (DS:0x543F) */
    uint8_t reserved_32[2];
};

/* ── External DS symbols (typed, no raw address casts) ── */

/* DS:0x00B4 */ extern int8_t ovl03_adjacent_x[8];
/* DS:0x00BE */ extern int8_t ovl03_adjacent_y[8];
/* DS:0x0104 */ extern uint16_t ovl03_independence_pending;
/* DS:0x014C */ extern int16_t ovl03_refit_notice;
/* DS:0x014E */ extern int16_t ovl03_refit_event;
/* DS:0x0337 */ extern uint8_t ovl03_message_choice;
/* DS:0x0346 */ extern uint16_t ovl03_build_refresh;
/* DS:0x034A */ extern int16_t ovl03_last_building;
/* DS:0x0848 */ extern uint8_t ovl03_nation_palette[];
/* DS:0x087C */ extern uint8_t ovl03_message_game_key[];
/* DS:0x0890 */ extern int16_t ovl03_ui_modal;
/* DS:0x0D52 */ extern uint8_t ovl03_key_nomorewarehouse[];
/* DS:0x0D62 */ extern uint8_t ovl03_key_nomorewagons[];
/* DS:0x0D6F */ extern uint8_t ovl03_key_built[];
/* DS:0x0D75 */ extern uint8_t ovl03_key_depletion[];
/* DS:0x0D7F */ extern uint8_t ovl03_key_fortfire[];
/* DS:0x0D88 */ extern uint8_t ovl03_sales_tax_text[];
/* DS:0x0D8A */ extern uint8_t ovl03_key_rebelmajority[];
/* DS:0x0D98 */ extern uint8_t ovl03_key_rebelunanimous[];
/* DS:0x0DA7 */ extern uint8_t ovl03_key_toryminority[];
/* DS:0x0DB4 */ extern uint8_t ovl03_key_torymajority[];
/* DS:0x0DC1 */ extern uint8_t ovl03_key_sonsup[];
/* DS:0x0DC8 */ extern uint8_t ovl03_key_sonsdown[];
/* DS:0x0DD1 */ extern uint8_t ovl03_key_inefficient[];
/* DS:0x0DDD */ extern uint8_t ovl03_key_efficient[];
/* DS:0x0DE7 */ extern uint8_t ovl03_key_trainfail[];
/* DS:0x0DF1 */ extern uint8_t ovl03_key_traincriminal[];
/* DS:0x0DFF */ extern uint8_t ovl03_key_trainindentured[];
/* DS:0x0E0F */ extern uint8_t ovl03_key_trainprofession[];
/* DS:0x0E1F */ extern uint8_t ovl03_key_trainprofession_0e1f[];
/* DS:0x0E2F */ extern uint8_t ovl03_key_newcolonist[];
/* DS:0x0E3B */ extern uint8_t ovl03_key_food1[];
/* DS:0x0E41 */ extern uint8_t ovl03_key_food2[];
/* DS:0x0E47 */ extern uint8_t ovl03_key_vanish[];
/* DS:0x0E4E */ extern uint8_t ovl03_key_starve1[];
/* DS:0x0E56 */ extern uint8_t ovl03_key_starve2[];
/* DS:0x0E5E */ extern uint8_t ovl03_key_foodlow[];
/* DS:0x0E66 */ extern uint8_t ovl03_key_lumber[];
/* DS:0x0E6D */ extern uint8_t ovl03_key_cotton[];
/* DS:0x0E74 */ extern uint8_t ovl03_key_tobacco[];
/* DS:0x0E7C */ extern uint8_t ovl03_key_canesugar[];
/* DS:0x0E86 */ extern uint8_t ovl03_key_furs[];
/* DS:0x0E8B */ extern uint8_t ovl03_ore_notice_key[];
/* DS:0x0E8F */ extern uint8_t ovl03_key_tools[];
/* DS:0x0E95 */ extern uint8_t ovl03_key_alreadyhave[];
/* DS:0x0EA1 */ extern uint8_t ovl03_key_needtools[];
/* DS:0x0EAB */ extern uint8_t ovl03_need_tools_suffix[];
/* DS:0x0EAD */ extern uint8_t ovl03_key_spoil1[];
/* DS:0x0EB4 */ extern uint8_t ovl03_key_spoil2[];
/* DS:0x0EBB */ extern uint8_t ovl03_key_cargoready0[];
/* DS:0x0EC7 */ extern uint8_t ovl03_key_tutorial6[];
/* DS:0x0ED1 */ extern uint8_t ovl03_key_toomanycolonies[];
/* DS:0x0EE2 */ extern uint8_t ovl03_key_deadconverts[];
/* DS:0x0EEF */ extern uint8_t ovl03_key_refit[];
/* DS:0x0EF5 */ extern uint8_t ovl03_key_kingfrigate[];
/* DS:0x0F01 */ extern uint8_t ovl03_key_kingtax[];
/* DS:0x0F09 */ extern uint8_t ovl03_key_losenocolonies[];
/* DS:0x0F18 */ extern uint8_t ovl03_key_winning[];
/* DS:0x0F20 */ extern uint8_t ovl03_key_kinglose[];
/* DS:0x0F29 */ extern uint8_t ovl03_key_losing0[];
/* DS:0x0F31 */ extern uint8_t ovl03_key_kingwin[];
/* DS:0x0F39 */ extern uint8_t ovl03_key_warn0[];
/* DS:0x0F3F */ extern uint8_t ovl03_key_independent[];
/* DS:0x0F4B */ extern uint8_t ovl03_key_names[];
/* DS:0x0F51 */ extern uint8_t ovl03_key_othergranted[];
/* DS:0x0F5E */ extern uint8_t ovl03_key_othermight[];
/* DS:0x0F69 */ extern uint8_t ovl03_key_otherless[];
/* DS:0x0F73 */ extern uint8_t ovl03_key_soonretiring[];
/* DS:0x0F80 */ extern uint8_t ovl03_key_retiring[];
/* DS:0x0F89 */ extern uint8_t ovl03_key_retiring2[];
/* DS:0x0F93 */ extern uint8_t ovl03_key_scored[];
/* DS:0x1F5E */ extern int16_t ovl03_message_selector;
/* DS:0x2DFE */ extern uint16_t ovl03_text_arg_1;
/* DS:0x2E00 */ extern uint16_t ovl03_text_arg_2;
/* DS:0x2E18 */ extern uint16_t ovl03_sales_text_first;
/* DS:0x2E1A */ extern uint16_t ovl03_sales_text_second;
/* DS:0x5230 */ extern struct Ovl03UnitTypeRecord ovl03_unit_types[];
/* DS:0x52CC */ extern uint8_t ovl03_defense_unit_type;
/* DS:0x5372 */ extern uint16_t ovl03_defense_display;
/* DS:0x5376 */ extern uint8_t ovl03_defense_action;
/* DS:0x537D */ extern uint8_t ovl03_defense_strength;
/* DS:0x5382 */ extern uint8_t ovl03_game_flags;
/* DS:0x5384 */ extern uint8_t ovl03_notice_options;
/* DS:0x5385 */ extern uint8_t ovl03_rebel_notice_flags;
/* DS:0x5387 */ extern uint8_t ovl03_tutorial_flags;
/* DS:0x538C */ extern uint16_t ovl03_season_word;
/* DS:0x538E */ extern uint8_t ovl03_game_event_flags;
/* DS:0x5394 */ extern int16_t ovl03_active_nation;
/* DS:0x5396 */ extern uint16_t ovl03_viewer_nation;
/* DS:0x53A2 */ extern int16_t ovl03_show_all_nations;
/* DS:0x53C2 */ extern uint16_t ovl03_endgame_active;
/* DS:0x53D2 */ extern uint8_t ovl03_king_nation_byte;
/* DS:0x53D4 */ extern uint16_t ovl03_independence_year;
/* DS:0x53DA */ extern uint16_t ovl03_independence_stat_a;
/* DS:0x53DC */ extern uint16_t ovl03_independence_stat_b;
/* DS:0x53E0 */ extern uint16_t ovl03_independence_stat_c;
/* DS:0x540E */ extern struct Ovl03PlayerRecord ovl03_players[4];
/* DS:0x5D46 */ extern struct Ovl03ColonyTurnFields ovl03_colony_turn_fields[];
/* DS:0x833C */ extern uint8_t ovl03_independence_country_name[];
/* DS:0x838C */ extern uint16_t ovl03_nation_name_index[];
/* DS:0x8394 */ extern uint16_t ovl03_difficulty_name_index[];
/* DS:0x83A6 */ extern uint16_t ovl03_random_seed;
/* DS:0x84BC */ extern uint8_t ovl03_turn_prices[4][16];
/* DS:0x84FC */ extern struct Ovl03NationTurnFields *ovl03_turn_nation;
/* DS:0x8542 */ extern struct Ovl03ColonyTurnFields *ovl03_current_turn_colony;
/* DS:0x8808 */ extern struct Ovl03NationTurnFields ovl03_nation_turn_fields[4];
/* DS:0x8D42 */ extern uint16_t ovl03_king_palette_index[];
/* DS:0x8DBA */ extern int16_t ovl03_selected_adjacent_x;
/* DS:0x8DBC */ extern int16_t ovl03_selected_adjacent_y;
/* DS:0x8DC6 */ extern int16_t ovl03_current_colony_index;
/* DS:0x8DE4 */ extern int16_t ovl03_production_words[2];
/* DS:0x8EA2 */ extern struct Ovl03ProfessionRecord ovl03_profession_records[];
/* DS:0x8F8E */ extern int16_t ovl03_defense_value_a;
/* DS:0x8F9A */ extern int16_t ovl03_defense_value_b;
/* DS:0x924C */ extern uint8_t ovl03_nation_unit_counts[4][19];
/* DS:0x9298 */ extern uint8_t ovl03_nation_colony_counts[4];
/* DS:0x940C */ extern uint8_t ovl03_other_strength[];
/* DS:0x9410 */ extern uint8_t ovl03_nation_strength[];
/* DS:0x9430 */ extern uint8_t ovl03_skill_training_flags[];
/* DS:0x97C0 */ extern uint16_t ovl03_cargo_name_index[];
/* DS:0x9CB0 */ extern int32_t ovl03_report_number;
/* DS:0x9D12 */ extern uint8_t ovl03_report_cargo_name[];
/* DS:0x9E12 */ extern uint16_t ovl03_nation_selected;
/* DS:0x9E14 */ extern uint8_t *ovl03_route_record_ptr;
/* DS:0x9E18 */ extern struct Ovl03RouteStop *ovl03_route_selected_colony;
/* DS:0xA893 */ extern uint8_t ovl03_turn_mode;
/* DS:0xA896 */ extern uint8_t ovl03_depletion_rolls;
/* DS:0xA897 */ extern uint8_t ovl03_notice_enabled;
/* DS:0xA898 */ extern uint8_t ovl03_notice_seen;
/* DS:0xA89A */ extern uint8_t ovl03_king_event_count;
/* DS:0xA89B */ extern uint8_t ovl03_king_event_flag;

/* ── External routines with portable signatures ── */

/* 191F:0176 */ extern struct Ovl23Choice *ovl03_add_notice_choice(struct Ovl23Dialog *dialog, uint8_t *text, int16_t identifier);
/* 191F:016A */ extern int16_t ovl03_show_notice(struct Ovl23Dialog *dialog);
/* 191F:01A8 */ extern void ovl03_free_notice(struct Ovl23Dialog *dialog);
/* 181F:0D4E */ extern uint8_t *ovl03_get_unit_name(int16_t construction_id);
/* 181F:0652 */ extern void ovl03_turn_overlay_status_text(uint8_t *text, int16_t mode);
/* 181F:006A */ extern void ovl03_append_far_text(uint8_t *text);
/* 181F:0074 */ extern int16_t ovl03_append_text_resource(uint16_t text_id);
/* 181F:0ABA */ extern void ovl03_update_nation_treasury(uint16_t nation, int32_t delta);
/* 181F:035C */ extern int16_t ovl03_clamp_value(int16_t value, int16_t min_val, int16_t max_val);
/* 181F:075E */ extern uint8_t *ovl03_tile_flags_ptr(int16_t x, int16_t y);
/* 191F:0AE0 */ extern void ovl03_trigger_king_tax_event(uint8_t *key, int16_t amount);

/* ── Forward declarations for module-internal functions ── */

uint8_t ovl03_show_colony_notice(uint8_t *key, int16_t include_details, int16_t choice, int16_t tile_x, int16_t tile_y, int16_t selector, int16_t sound);
void ovl03_complete_colony_build(void);
void ovl03_mark_worked_resource_depletion(void);
void ovl03_process_colony_coastal_defense(void);
int16_t ovl03_can_export_cargo(int16_t cargo);
void ovl03_process_colony_turn(int16_t colony);
void ovl03_prepare_colony_rank_dialog(int16_t colony, int16_t rank);
void ovl03_prepare_colony_rank_assignment(int16_t colony, int16_t rank);
void ovl03_refresh_colony_intelligence(int16_t colony, int16_t viewer);
int16_t ovl03_colony_visible_to_nation(int16_t colony, int16_t viewer);
int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank);
void ovl03_remove_colony_and_reindex(int16_t colony);
int16_t ovl03_check_convert_survival(int16_t unit);
void ovl03_process_active_nation_colonies_and_refits(void);
void ovl03_process_endgame_state(void);

/* Module 03 @ 0x0000 (size 274) */
uint8_t ovl03_show_colony_notice(uint8_t *key, int16_t include_details, int16_t choice, int16_t tile_x, int16_t tile_y, int16_t selector, int16_t sound) {
    struct Ovl23Dialog *dialog = NULL;
    int16_t accepted = 0;

    if (ovl03_notice_enabled == 0) {
        goto finish_notice;
    }
    if (ovl03_ui_modal == 0) {
        if (tile_x == 0) {
            tile_x = (int16_t)ovl03_current_turn_colony->x;
            tile_y = (int16_t)ovl03_current_turn_colony->y;
        }
        check_viewport_scroll((uint8_t)tile_x, (uint8_t)tile_y, (uint8_t)tile_x, (uint8_t)tile_y, 0);
    }

    draw_display_viewport_inner_18606(0, ovl03_current_turn_colony->name);
    ovl03_message_selector = selector;
    dialog = ovl_23_thunk_1182(key, 0, ovl03_message_game_key);
    if (dialog == NULL) {
        goto finish_notice;
    }
    if (include_details != 0 && ovl03_ui_modal == 0) {
        ovl03_add_notice_choice(dialog, find_nth_string_in_buf(ovl03_text_arg_1), 1);
        ovl03_add_notice_choice(dialog, find_nth_string_in_buf(ovl03_text_arg_2), 2);
    }
    if (sound > 0) {
        decode_sound_flags((uint16_t)sound);
    }
    if (ovl03_show_notice(dialog) == 2) {
        accepted = 1;
        if (choice >= 0) {
            ovl03_message_choice = (uint8_t)choice;
        }
    }

finish_notice:
    ovl03_message_selector = -1;
    if (dialog != NULL) {
        ovl03_free_notice(dialog);
    }
    return (uint8_t)accepted;
}

/* Module 03 @ 0x0114 (size 549) */
void ovl03_complete_colony_build(void) {
    int16_t build_kind;
    int16_t new_unit;
    int16_t build_item;
    int16_t unit_type;

    build_kind = classify_unit_type(ovl03_current_turn_colony->building_in_production, &build_item);
    if (build_kind == 0) {
        return;
    }
    if (build_kind == 1) {
        if (get_colony_flag_bit_cur((uint8_t)build_item) != 0) {
            return;
        }
        if (build_item == 16 && ovl03_current_turn_colony->storage_capacity_tier >= 2) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_nomorewarehouse, (ovl03_notice_seen < 1) ? 1 : 0, 2, 0, 0, 5, 0);
            return;
        }
        if (build_item == 15 || build_item == 16) {
            ++ovl03_current_turn_colony->storage_capacity_tier;
            if (build_item == 16) {
                ovl03_current_turn_colony->production_bonus_flags |= 128;
                goto complete;
            }
        } else if (build_item == 30 || build_item == 31) {
            ++ovl03_current_turn_colony->school_tier;
            if (build_item == 31) {
                goto complete;
            }
        }
        set_game_flag_bit((uint8_t)build_item, 1);
        ovl03_current_turn_colony->production_bonus_flags |= 128;
    }

    if (build_kind == 2) {
        uint8_t nation = ovl03_current_turn_colony->nation;
        if (build_item == 12) {
            uint8_t limit = ovl03_nation_colony_counts[nation];
            if (ovl03_nation_unit_counts[nation][12] >= limit) {
                report_tile_coordinate(0, (int32_t)limit);
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_nomorewagons, (ovl03_notice_seen < 1) ? 1 : 0, 2, 0, 0, 5, 0);
                ovl03_current_turn_colony->production_bonus_flags |= 128;
                return;
            }
        }
        unit_type = build_item;
        new_unit = create_unit((uint8_t)unit_type, nation, ovl03_current_turn_colony->x, ovl03_current_turn_colony->y);
        (void)new_unit;
        nation = ovl03_current_turn_colony->nation;
        ++ovl03_nation_unit_counts[nation][unit_type];
        if (unit_type == 11) {
            if (nation >= 4 || ovl03_players[nation].ai_control != 0) {
                ++ovl03_nation_turn_fields[nation].new_ship_count;
            }
        }
    }

complete:
    ovl03_current_turn_colony->hammers = 0;
    draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)ovl03_current_turn_colony->building_in_production));
    if (ovl03_notice_enabled != 0) {
        if (build_kind == 1 && (build_item == 19 || build_item == 20 || build_item == 3 || build_item == 4)) {
            dispatch_music_track(3);
        } else {
            dispatch_music_track(2);
        }
    }
    ovl03_notice_seen |= ovl03_show_colony_notice(
        ovl03_key_built, (ovl03_notice_seen < 1) ? 1 : 0, 2, 0, 0, 5, 0);
    if (build_kind == 1 && build_item != 16 && build_item != 31) {
        ovl03_last_building = build_item;
    }
    if (ovl03_build_refresh != 0) {
        ovl_02_thunk_15E8();
    }
}

/* Module 03 @ 0x033A (size 188) */
void ovl03_mark_worked_resource_depletion(void) {
    int16_t tile_x;
    int16_t tile_y;
    int16_t column;
    int16_t row;

    for (row = 0; row < 5; ++row) {
        for (column = 0; column <= 5; ++column) {
            int16_t worker = (int16_t)get_colony_field_70((uint8_t)column, (uint8_t)row);
            int16_t occ;
            int16_t res;
            if (worker < 0) {
                continue;
            }
            occ = get_colony_status_at_rank((uint8_t)worker);
            if (occ != 7 && occ != 6) {
                continue;
            }
            tile_x = (int16_t)ovl03_current_turn_colony->x + column - 2;
            tile_y = (int16_t)ovl03_current_turn_colony->y + row - 2;
            res = get_tile_resource_type((uint8_t)tile_x, (uint8_t)tile_y);
            if (res == 12 || res == 6) {
                set_map_layer_bit((uint8_t)tile_x, (uint8_t)tile_y, 4, 1);
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_depletion, (ovl03_notice_seen < 1) ? 1 : 0, -1, tile_x, tile_y, 3, 0);
            }
        }
    }
}

/* Module 03 @ 0x03F6 (size 575) */
void ovl03_process_colony_coastal_defense(void) {
    int16_t target_owner;
    int16_t target_x;
    int16_t visible;
    int16_t target_y;
    int16_t fort_scale = 0;
    int16_t direction;
    int16_t strength;
    int16_t ships = 1;
    int16_t colony_x;
    int16_t colony_y;
    int16_t defense_value = 0;
    int16_t unit_index;
    int16_t nation;

    if (get_colony_flag_bit_cur(1) != 0) {
        fort_scale = 1;
        defense_value = ovl03_defense_value_a;
    }
    if (get_colony_flag_bit_cur(2) != 0) {
        ++fort_scale;
        defense_value = ovl03_defense_value_b;
    }

    colony_y = (int16_t)ovl03_current_turn_colony->y;
    nation = (int16_t)ovl03_current_turn_colony->nation;
    colony_x = (int16_t)ovl03_current_turn_colony->x;

    unit_index = find_unit_at_tile(colony_x, colony_y);
    while (unit_index >= 0) {
        if (Unit[unit_index].type == 11) {
            ++ships;
        }
        unit_index = get_unit_next_link((uint8_t)unit_index);
    }

    strength = (int16_t)((ships * fort_scale) << 2);
    if (strength == 0) {
        return;
    }

    for (direction = 0; direction < 8; ++direction) {
        uint8_t ship_type;
        target_x = (int16_t)ovl03_adjacent_x[direction] + colony_x;
        target_y = (int16_t)ovl03_adjacent_y[direction] + colony_y;
        if (check_tile_is_ocean((uint8_t)target_x, (uint8_t)target_y) == 0) {
            continue;
        }
        unit_index = find_unit_at_tile(target_x, target_y);
        while (unit_index >= 0) {
            ship_type = Unit[unit_index].type;
            if (ship_type >= 13 && ship_type <= 18) {
                break;
            }
            unit_index = get_unit_next_link((uint8_t)unit_index);
        }
        if (unit_index < 0) {
            continue;
        }
        target_owner = (int16_t)(Unit[unit_index].owner & 15);
        if (target_owner == nation) {
            continue;
        }
        if (((uint8_t)colony_flag_byte_get((uint8_t)nation, (uint8_t)target_owner) & 64) != 0
            && Unit[unit_index].type != 16) {
            continue;
        }

        draw_related_18628(3, ovl03_unit_types[Unit[unit_index].type].name_index);
        if (check_units_match_direction((uint8_t)colony_x, (uint8_t)colony_y, (uint8_t)ovl03_viewer_nation) != 0
            || (((16U << (uint8_t)ovl03_viewer_nation) & Unit[unit_index].owner) != 0)) {
            visible = 1;
        } else {
            visible = 0;
        }

        unit_index = ovl_07_thunk_1A20(ovl03_defense_unit_type, colony_x, colony_y, (uint16_t)nation, (uint16_t)strength);
        ovl03_defense_strength = (uint8_t)strength;
        ovl03_defense_display = (uint16_t)(uint8_t)defense_value;
        ovl03_defense_action = 8;
        Unit[unit_index].moves_spent = 0;

        if (visible != 0) {
            check_viewport_scroll((uint8_t)colony_x, (uint8_t)colony_y, (uint8_t)colony_x, (uint8_t)colony_y, 0);
            draw_related_18628(0, (uint16_t)defense_value);
            draw_display_viewport_inner_18606(1, ovl03_current_turn_colony->name);
            draw_related_18628(2, (uint16_t)get_type_value_b_cached((uint8_t)target_owner));
            advance_turn_inner_18842(ovl03_key_fortfire, 0);
        }
        ovl_16_thunk_1A14(unit_index, target_x, target_y, visible, 1);
        ovl_07_thunk_1A06();
    }
}

/* Module 03 @ 0x0636 (size 81) */
int16_t ovl03_can_export_cargo(int16_t cargo) {
    if (cargo == 0 || cargo == 5 || cargo == 8 || cargo == 14 || cargo == 15) {
        return 0;
    }
    if (cargo == 6) {
        if (get_colony_flag_bit_cur(3) != 0
            || ovl03_production_words[0] != 0
            || prod_delta_table[15] != 0) {
            return 0;
        }
    }
    return 1;
}

/* Module 03 @ 0x0688 (size 5220) */
void ovl03_process_colony_turn(int16_t colony) {
    int16_t sale_amount;
    int16_t pupil;
    int16_t spoiled_cargo = 0;
    int16_t export_allowed;
    int16_t work_bonus;
    int16_t tools_needed;
    int16_t profession;
    uint8_t message[80];
    int16_t training_chance;
    int16_t growth_cost;
    int16_t sale_value;
    int16_t student_choice;
    int16_t storage_capacity;
    int16_t old_food;
    int16_t lesson_count;
    int16_t build_item;
    int16_t spoil_count;
    int16_t spoiled_amount = 0;
    int16_t overflow_sale;
    int16_t removed_worker;
    int16_t lessons[3];
    int16_t training_age;
    int16_t loyalists;
    int16_t build_kind;
    int16_t production_delta;
    int16_t new_unit;
    int16_t loyalist_threshold;
    int16_t lesson_category;
    int16_t old_rebels;
    int16_t initial_stock[16];
    int16_t rebel_notice_enabled;
    int16_t early_season;
    int16_t required_age;
    int16_t cargo_or_slot;
    int16_t rebels;
    int16_t bells;
    int16_t overflow_amount;
    int16_t worker_profession;
    int16_t worker_occupation;
    int16_t student_count;
    int16_t overflow[16];
    int16_t students[33];
    int16_t sale_net;
    int16_t sale_tax;
    int16_t nation;
    int16_t deaths;

    ovl03_notice_seen = 0;
    select_colony((uint8_t)colony);
    nation = (int16_t)ovl03_current_turn_colony->nation;
    turn_overlay_nation_turn_handler(nation);
    ovl03_process_colony_coastal_defense();
    update_colony_tile_owners();
    init_colony_state_full();

    bells = get_profession_surplus(18, 0);
    ovl_06_thunk_19F8(nation, bells);
    storage_capacity = get_difficulty_multiplier();
    old_food = ovl03_current_turn_colony->stock[0];
    ovl03_current_turn_colony->export_mask = 0;
    student_count = 0;
    lesson_count = 0;

    /* 1. Per-commodity production, custom-house exports, and overflow tracking. */
    for (cargo_or_slot = 0; cargo_or_slot < 16; ++cargo_or_slot) {
        initial_stock[cargo_or_slot] = ovl03_current_turn_colony->stock[cargo_or_slot];
        production_delta = get_profession_surplus((uint8_t)cargo_or_slot, 0);
        if (nation >= 4 || ovl03_players[nation].ai_control != 0) {
            production_delta = prod_delta_table[cargo_or_slot] - cap_table[cargo_or_slot];
            if (cargo_or_slot == 0) {
                production_delta += (int16_t)(difficulty >> 1);
            }
        }
        ovl03_current_turn_colony->stock[cargo_or_slot] += production_delta;
        if (ovl03_current_turn_colony->stock[cargo_or_slot] < 0) {
            ovl03_current_turn_colony->stock[cargo_or_slot] = 0;
        }

        /* Custom House automatic sales. */
        if (get_colony_flag_bit_cur(18) != 0) {
            int16_t blocked = ((ovl03_current_turn_colony->condition_flags & 3) != 0
                               && nation < 4
                               && ovl03_players[nation].ai_control == 0);
            if (!blocked) {
                if (nation >= 4 || ovl03_players[nation].ai_control != 0) {
                    export_allowed = ovl03_can_export_cargo(cargo_or_slot);
                } else {
                    export_allowed = get_player_flag_bit((uint8_t)cargo_or_slot);
                }
                if (export_allowed != 0 && ovl03_current_turn_colony->stock[cargo_or_slot] >= 100) {
                    sale_amount = ovl03_current_turn_colony->stock[cargo_or_slot] - 50;
                    ovl03_current_turn_colony->stock[cargo_or_slot] -= sale_amount;
                    production_delta -= sale_amount;
                    sale_value = (int16_t)(ovl_04_thunk_19EA(cargo_or_slot) * sale_amount);
                    if ((ovl03_game_flags & 1) == 0) {
                        sale_tax = (int16_t)(((int32_t)ovl03_turn_nation->tax_rate * (int32_t)sale_value) / 100);
                        sale_net = sale_value - sale_tax;
                    } else {
                        sale_tax = 0;
                        sale_net = sale_value;
                    }
                    ovl03_update_nation_treasury(ovl03_nation_selected, (int32_t)sale_net);
                    ovl_04_thunk_1A2E(cargo_or_slot, sale_amount);
                    ovl03_turn_nation->sales_tax_total += (int32_t)sale_tax;
                    ovl03_turn_nation->sales_net_total += (int32_t)sale_net;

                    if (nation < 4 && ovl03_players[nation].ai_control == 0) {
                        display_and_wait(1);
                        ovl03_append_far_text(ovl03_current_turn_colony->name);
                        ovl03_append_text_resource(ovl03_sales_text_first);
                        format_and_print_int(sale_amount);
                        ovl03_append_text_resource(ovl03_cargo_name_index[cargo_or_slot]);
                        ovl03_append_text_resource(ovl03_sales_text_second);
                        format_and_print_int(sale_value);
                        truncate_overlay_string_tail();
                        ovl03_append_far_text(ovl03_sales_tax_text);
                        if ((ovl03_game_flags & 1) == 0) {
                            format_and_print_int((int16_t)ovl03_turn_nation->tax_rate);
                            truncate_overlay_string_tail();
                            ovl_02_thunk_17D4(17);
                            format_and_print_int(sale_tax);
                            truncate_overlay_string_tail();
                            ovl_02_thunk_17D4(18);
                            format_and_print_int(sale_net);
                        }
                        if (ovl03_notice_enabled != 0) {
                            ovl_02_thunk_17B0(1, 120, 0);
                        }
                    }
                }
            }
        }

        if (cargo_or_slot != 0) {
            overflow[cargo_or_slot] = ovl03_clamp_value(
                ovl03_current_turn_colony->stock[cargo_or_slot] - storage_capacity,
                0,
                production_delta);
        } else {
            overflow[cargo_or_slot] = 0;
        }
        if (prod_delta_table[cargo_or_slot] != 0
            && (production_delta > 0 || (production_delta == 0 && overflow[cargo_or_slot] != 0))) {
            ovl03_current_turn_colony->export_mask |= (uint16_t)(1U << (uint8_t)cargo_or_slot);
        }
    }

    /* 2. Rebel sentiment & Sons of Liberty updates + milestone notices. */
    old_rebels = calc_colony_rebel_percent();
    if ((ovl03_game_flags & 1) != 0 && ovl03_current_turn_colony->nation == ovl03_king_nation_byte) {
        bells = (int16_t)(-(bells >> 1));
    } else if ((int16_t)ovl03_current_turn_colony->population > bells) {
        bells += (int16_t)(old_rebels / -20);
    }

    {
        int32_t div_val = ovl03_current_turn_colony->rebel_divisor;
        int32_t num_val = ovl03_current_turn_colony->rebel_dividend;
        div_val -= (div_val >> 6);
        if (div_val < 1) {
            div_val = 1;
        }
        div_val += (int32_t)((int16_t)ovl03_current_turn_colony->population << 1);
        ovl03_current_turn_colony->rebel_divisor = div_val;

        num_val += (int32_t)bells - (num_val >> 6);
        if (num_val < 0) {
            num_val = 0;
        }
        if (num_val > div_val) {
            num_val = div_val;
        }
        ovl03_current_turn_colony->rebel_dividend = num_val;
    }

    rebels = calc_colony_rebel_percent();
    report_tile_coordinate(0, (int32_t)rebels);
    rebel_notice_enabled = ((ovl03_rebel_notice_flags & 2) == 0) ? 1 : 0;
    message[0] = 0;
    append_unit_type_string((uint16_t)nation, 0, message);
    draw_display_viewport_inner_18606(1, message);

    if (rebels >= 50 && (ovl03_current_turn_colony->production_bonus_flags & 4) == 0) {
        if (rebel_notice_enabled != 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_rebelmajority, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags |= 4;
    } else if (rebels >= 100 && (ovl03_current_turn_colony->production_bonus_flags & 2) == 0) {
        if (rebel_notice_enabled != 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_rebelunanimous, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags |= 2;
    } else if (rebels < 95 && (ovl03_current_turn_colony->production_bonus_flags & 2) != 0) {
        if (rebel_notice_enabled != 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_toryminority, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags &= 253;
    } else if (rebels < 50 && (ovl03_current_turn_colony->production_bonus_flags & 4) != 0) {
        if (rebel_notice_enabled != 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_torymajority, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags &= 251;
    } else if ((old_rebels / 10) < (rebels / 10)) {
        if ((ovl03_rebel_notice_flags & 1) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_sonsup, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
    } else if (((rebels + 4) / 10) < (old_rebels / 10)) {
        if ((ovl03_rebel_notice_flags & 1) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_sonsdown, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 1, 0);
        }
    }

    /* 3. Tory inefficiency check. */
    loyalist_threshold = (int16_t)(10 - (int16_t)difficulty);
    loyalists = (int16_t)(((int16_t)ovl03_current_turn_colony->population * (100 - rebels)) / 100);
    if (loyalists >= loyalist_threshold) {
        if ((ovl03_current_turn_colony->production_bonus_flags & 8) == 0
            && (ovl03_notice_options & 8) == 0) {
            report_tile_coordinate(0, (int32_t)loyalist_threshold);
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_inefficient, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 5, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags |= 8;
    } else {
        if ((ovl03_current_turn_colony->production_bonus_flags & 8) != 0
            && (ovl03_notice_options & 8) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_efficient, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 5, 0);
        }
        ovl03_current_turn_colony->production_bonus_flags &= 247;
    }

    /* 4. Clamp per-commodity overflow against current stock above capacity. */
    for (cargo_or_slot = 0; cargo_or_slot < 16; ++cargo_or_slot) {
        if (cargo_or_slot != 0) {
            int16_t excess = ovl03_current_turn_colony->stock[cargo_or_slot] - storage_capacity;
            if (excess > overflow[cargo_or_slot]) {
                excess = overflow[cargo_or_slot];
            }
            if (excess < 0) {
                excess = 0;
            }
            overflow[cargo_or_slot] = excess;
        }
    }

    /* 5. Schoolhouse / College / University teaching progress. */
    for (cargo_or_slot = 0; cargo_or_slot < (int16_t)ovl03_current_turn_colony->population; ++cargo_or_slot) {
        training_age = get_state_nibble((uint8_t)cargo_or_slot);
        worker_occupation = get_colony_status_at_rank((uint8_t)cargo_or_slot);
        ++training_age;
        profession = get_player_field_40((uint8_t)cargo_or_slot);
        if (profession == 26 || profession == 25 || profession == 28 || profession == 19) {
            students[student_count] = cargo_or_slot;
            ++student_count;
        }
        if (worker_occupation == 18 && lesson_count < 3) {
            if (profession == 28) {
                profession = 25;
            }
            lesson_category = ovl03_profession_records[profession].teaching_category;
            if (lesson_category < 4) {
                if (lesson_category == 1) {
                    required_age = 4;
                } else if (lesson_category == 2) {
                    required_age = 6;
                } else {
                    required_age = 8;
                }
                if (training_age >= required_age) {
                    lessons[lesson_count] = profession;
                    ++lesson_count;
                    training_age = 0;
                }
            }
        }
        set_state_nibble((uint8_t)cargo_or_slot, (uint8_t)training_age);
    }

    for (cargo_or_slot = 0; cargo_or_slot < lesson_count; ++cargo_or_slot) {
        if (student_count == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_trainfail, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 2, (int16_t)0x8025);
            break;
        }
        if (ovl03_notice_enabled != 0) {
            set_word_009A(2);
        }
        student_choice = random_in_range(0, (uint8_t)(student_count - 1));
        pupil = students[student_choice];
        draw_display_viewport_inner_18606(0, ovl03_current_turn_colony->name);
        profession = get_player_field_40((uint8_t)pupil);
        if (profession == 26) {
            set_player_field_40((uint8_t)pupil, 25);
            if ((ovl03_notice_options & 0x80) == 0) {
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_traincriminal, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 2, (int16_t)0x8025);
            }
        } else if (profession == 25) {
            set_player_field_40((uint8_t)pupil, 28);
            if ((ovl03_notice_options & 0x80) == 0) {
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_trainindentured, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 2, (int16_t)0x8025);
            }
        } else {
            set_player_field_40((uint8_t)pupil, (uint8_t)lessons[cargo_or_slot]);
            draw_related_18628(1, ovl03_profession_records[lessons[cargo_or_slot]].base_name_resource_index);
            if ((ovl03_notice_options & 0x80) == 0) {
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_trainprofession, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 2, (int16_t)0x8025);
            }
        }
        for (pupil = student_choice; pupil < student_count - 1; ++pupil) {
            students[pupil] = students[pupil + 1];
        }
        --student_count;
    }

    /* 6. On-the-job learning for field workers (occupations 1..4). */
    for (cargo_or_slot = 0; cargo_or_slot < (int16_t)ovl03_current_turn_colony->population; ++cargo_or_slot) {
        worker_occupation = get_colony_status_at_rank((uint8_t)cargo_or_slot);
        worker_profession = get_player_field_40((uint8_t)cargo_or_slot);
        if (worker_profession == 27 || unit_type_check_c((uint8_t)worker_profession) != 0) {
            continue;
        }
        if (worker_occupation < 1 || worker_occupation > 4) {
            continue;
        }
        if (ovl03_skill_training_flags[worker_occupation] != 0) {
            continue;
        }
        training_chance = 99;
        if (worker_profession == 25) {
            training_chance = 199;
        }
        if (worker_profession == 26) {
            training_chance += 200;
        }
        if (random_in_range(0, (uint8_t)training_chance) == 0) {
            ++ovl03_skill_training_flags[worker_occupation];
            set_player_field_40((uint8_t)cargo_or_slot, (uint8_t)worker_occupation);
            draw_related_18628(1, ovl03_profession_records[worker_occupation].base_name_resource_index);
            if ((ovl03_notice_options & 0x80) == 0) {
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_key_trainprofession_0e1f, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 2, (int16_t)0x8025);
            }
        }
    }

    /* 7. Population growth from food surplus. */
    growth_cost = get_colony_slot_limits(NULL, NULL);
    if (ovl03_current_turn_colony->stock[0] >= growth_cost) {
        ovl03_current_turn_colony->stock[0] -= growth_cost;
        new_unit = create_unit(0, (uint8_t)nation, ovl03_current_turn_colony->x, ovl03_current_turn_colony->y);
        (void)new_unit;
        ovl03_notice_seen |= ovl03_show_colony_notice(
            ovl03_key_newcolonist, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 4, 0);
    }

    /* 8. Starvation and low-food warnings. */
    if ((nation >= 4 || ovl03_players[nation].ai_control != 0) && unit_prod_table[0] < 3) {
        unit_prod_table[0] = 0;
    }
    if (unit_prod_table[0] != 0) {
        seed_random_tile(ovl03_random_seed);
        early_season = (ovl03_season_word < 1) ? 1 : 0;
        deaths = (old_food == 0) ? 1 : 0;
        if (difficulty <= 1) {
            if ((int16_t)year < 1520 || random_in_range(0, (uint8_t)(2 - difficulty)) != 0) {
                deaths = 0;
            }
        }
        if (deaths == 0) {
            if (ovl03_notice_enabled != 0) {
                dispatch_music_track(1);
            }
            ovl03_notice_seen |= ovl03_show_colony_notice(
                (early_season != 0) ? ovl03_key_food1 : ovl03_key_food2,
                (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        } else if ((int16_t)ovl03_current_turn_colony->population == deaths) {
            if (ovl03_notice_enabled != 0) {
                set_music_track_with_notify(1);
            }
            ovl03_notice_seen |= ovl03_show_colony_notice(ovl03_key_vanish, 0, -1, 0, 0, 5, 0);
        } else {
            if (ovl03_notice_enabled != 0) {
                set_music_track_with_notify(1);
            }
            ovl03_notice_seen |= ovl03_show_colony_notice(
                (early_season != 0) ? ovl03_key_starve1 : ovl03_key_starve2,
                (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        for (cargo_or_slot = 0; cargo_or_slot < deaths; ++cargo_or_slot) {
            removed_worker = random_in_range(0, (uint8_t)(ovl03_current_turn_colony->population - 1));
            copy_tile_assignments_forward((uint8_t)removed_worker);
        }
        if (ovl03_current_turn_colony->population == 0) {
            ovl03_remove_colony_and_reindex(ovl03_current_colony_index);
            ovl03_last_building = -1;
            return;
        }
    } else if (overflow_table[0] != 0
               && (overflow_table[0] << 2) > ovl03_current_turn_colony->stock[0]
               && (ovl03_notice_options & 64) == 0) {
        if (ovl03_notice_enabled != 0) {
            set_word_009A(1);
        }
        report_tile_coordinate(0, (int32_t)ovl03_current_turn_colony->stock[0]);
        ovl03_notice_seen |= ovl03_show_colony_notice(
            ovl03_key_foodlow, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 5, 0);
    }

    /* 9. Raw-material shortage notices for idle manufacturing buildings. */
    if ((ovl03_notice_options & 32) == 0) {
        if (unit_prod_table[5] != 0 && get_profession_surplus(16, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_lumber, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        if (unit_prod_table[3] != 0 && get_profession_surplus(11, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_cotton, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        if (unit_prod_table[2] != 0 && get_profession_surplus(10, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_tobacco, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        if (unit_prod_table[1] != 0 && get_profession_surplus(9, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_canesugar, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        if (unit_prod_table[4] != 0 && get_profession_surplus(12, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_furs, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
        if (unit_prod_table[6] != 0) {
            int16_t gunsmith_surplus = get_profession_surplus(15, 0);
            if (get_profession_surplus(14, 0) == gunsmith_surplus) {
                ovl03_notice_seen |= ovl03_show_colony_notice(
                    ovl03_ore_notice_key, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
            }
        }
        if (unit_prod_table[14] != 0 && get_profession_surplus(15, 0) == 0) {
            ovl03_notice_seen |= ovl03_show_colony_notice(
                ovl03_key_tools, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
        }
    }

    /* 10. Hammer accumulation & building/unit completion. */
    {
        int16_t hammers_delta = get_profession_surplus(16, 0);
        int16_t new_hammers = (int16_t)((int16_t)ovl03_current_turn_colony->hammers + hammers_delta);
        int16_t hammer_cost;
        if (new_hammers < 0) {
            new_hammers = 0;
        }
        ovl03_current_turn_colony->hammers = (uint16_t)new_hammers;
        hammer_cost = get_unit_cost_and_moves(ovl03_current_turn_colony->building_in_production, &tools_needed);
        if (hammer_cost <= new_hammers && (int8_t)ovl03_current_turn_colony->building_in_production >= 0) {
            build_kind = classify_unit_type(ovl03_current_turn_colony->building_in_production, &build_item);
            if (build_kind == 1 && get_colony_flag_bit_cur((uint8_t)build_item) != 0) {
                ovl03_current_turn_colony->production_bonus_flags |= 128;
                if (nation < 4 && ovl03_players[nation].ai_control == 0) {
                    draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)ovl03_current_turn_colony->building_in_production));
                    ovl03_notice_seen |= ovl03_show_colony_notice(
                        ovl03_key_alreadyhave, (ovl03_notice_seen < 1) ? 1 : 0, 2, 0, 0, 5, 0);
                }
                goto after_construction;
            }
            if (ovl03_current_turn_colony->stock[14] < tools_needed) {
                if (nation >= 4 || ovl03_players[nation].ai_control != 0) {
                    ovl03_current_turn_colony->stock[14] = tools_needed;
                } else if ((ovl03_notice_options & 16) == 0) {
                    draw_display_viewport_inner_18606(1, ovl03_get_unit_name((int16_t)(int8_t)ovl03_current_turn_colony->building_in_production));
                    report_tile_coordinate(0, (int32_t)tools_needed);
                    report_tile_coordinate(1, (int32_t)ovl03_current_turn_colony->stock[14]);
                    crt_strcpy(message, ovl03_key_needtools);
                    if (ovl03_current_turn_colony->stock[14] == 0) {
                        crt_strcat(message, ovl03_need_tools_suffix);
                    }
                    ovl03_notice_seen |= ovl03_show_colony_notice(
                        message, (ovl03_notice_seen < 1) ? 1 : 0, 2, 0, 0, 5, 0);
                }
            }
            if (ovl03_current_turn_colony->stock[14] >= tools_needed) {
                ovl03_current_turn_colony->stock[14] -= tools_needed;
                ovl03_complete_colony_build();
            }
        }
        storage_capacity = get_difficulty_multiplier();
    }

after_construction:
    /* 11. Crosses, lumberjack bonus, and warehouse spoilage / AI overflow sales. */
    ovl03_nation_turn_fields[nation].crosses += (uint16_t)prod_delta_table[17];
    {
        int16_t base = (ovl03_turn_mode == 5 ? 1 : 0) + (count_colonists_by_occupation(5) << 1);
        work_bonus = (int16_t)((base * 5) >> 1);
    }
    if (ovl03_current_turn_colony->stock[5] > storage_capacity) {
        overflow_amount = ovl03_current_turn_colony->stock[5] - storage_capacity;
        work_bonus -= (overflow_amount > overflow[5]) ? overflow[5] : overflow_amount;
        if (work_bonus < 0) {
            work_bonus = 0;
        }
    }

    spoil_count = 0;
    for (cargo_or_slot = 0; cargo_or_slot < 16; ++cargo_or_slot) {
        if (cargo_or_slot == 0) {
            continue;
        }
        overflow_amount = ovl03_current_turn_colony->stock[cargo_or_slot] - storage_capacity;
        if (overflow_amount <= 0) {
            continue;
        }
        if (ovl03_current_turn_colony->nation >= 4
            || ovl03_players[ovl03_current_turn_colony->nation].ai_control != 0) {
            uint8_t col_nat = ovl03_current_turn_colony->nation;
            overflow_sale = overflow_amount;
            if (cargo_or_slot == 15) {
                while (overflow_sale >= 50) {
                    overflow_sale -= 50;
                    ++ovl03_nation_turn_fields[col_nat].overflow_batches;
                }
            }
            if (cargo_or_slot == 8) {
                ovl03_nation_turn_fields[col_nat].overflow_goods += overflow_sale;
                overflow_sale = 0;
            }
            ovl_04_thunk_1A2E(cargo_or_slot, overflow_sale);
            ovl03_turn_nation->overflow_events[cargo_or_slot] += (int32_t)cargo_or_slot;
            sale_value = (int16_t)((uint16_t)ovl03_turn_prices[col_nat][cargo_or_slot] * (uint16_t)overflow_sale);
            ovl03_turn_nation->overflow_value[cargo_or_slot] += (int32_t)sale_value;
            ovl03_turn_nation->gold += (int32_t)sale_value;
        }
        if (overflow[cargo_or_slot] >= overflow_amount) {
            ovl03_current_turn_colony->stock[cargo_or_slot] = storage_capacity;
        } else {
            overflow_amount -= overflow[cargo_or_slot];
            ovl03_current_turn_colony->stock[cargo_or_slot] -= overflow[cargo_or_slot];
            spoiled_amount = ovl03_current_turn_colony->stock[cargo_or_slot];
            if (spoiled_amount > overflow_amount) {
                spoiled_amount = overflow_amount;
            }
            if (spoiled_amount < 2) {
                spoiled_amount = 0;
            }
            if (spoiled_amount != 0) {
                ++spoil_count;
                spoiled_cargo = cargo_or_slot;
            }
            ovl03_current_turn_colony->stock[cargo_or_slot] -= spoiled_amount;
        }
    }

    if (spoil_count != 0) {
        if (spoil_count == 1) {
            ovl03_report_number = (int32_t)spoiled_amount;
            crt_copy_far_string(ovl03_report_cargo_name, find_nth_string_in_buf(ovl03_cargo_name_index[spoiled_cargo]));
            crt_strcpy(message, ovl03_key_spoil1);
        } else {
            crt_strcpy(message, ovl03_key_spoil2);
        }
        if (ovl03_current_turn_colony->storage_capacity_tier >= 2) {
            message[5] += 2;
        }
        ovl03_notice_seen |= ovl03_show_colony_notice(
            message, (ovl03_notice_seen < 1) ? 1 : 0, 0, 0, 0, 5, 0);
    }

    /* 12. Cargo-ready notices (100-ton thresholds) & tutorial 6. */
    if (ovl03_notice_enabled != 0 && (ovl03_notice_options & 4) == 0) {
        for (cargo_or_slot = 0; cargo_or_slot < 16; ++cargo_or_slot) {
            if ((ovl03_current_turn_colony->stock[cargo_or_slot] / 100) <= (initial_stock[cargo_or_slot] / 100)) {
                continue;
            }
            if (cargo_or_slot == 0) {
                continue;
            }
            set_word_009A(2);
            draw_related_18628(1, ovl03_cargo_name_index[cargo_or_slot]);
            ovl03_report_number = (int32_t)storage_capacity;
            crt_strcpy(message, ovl03_key_cargoready0);
            if (ovl03_current_turn_colony->stock[cargo_or_slot] == storage_capacity) {
                message[10] = '1';
                if (ovl03_current_turn_colony->storage_capacity_tier >= 2) {
                    message[10] = '2';
                }
            }
            ovl03_notice_seen |= ovl03_show_colony_notice(
                message, (ovl03_notice_seen < 1) ? 1 : 0, -1, 0, 0, 5, 0);

            if (ovl03_current_turn_colony->nation < 4
                && ovl03_players[ovl03_current_turn_colony->nation].ai_control == 0
                && (ovl03_game_flags & 0x80) != 0
                && (ovl03_tutorial_flags & 2) == 0
                && (ovl03_colony_turn_fields[current_colony_flag_id].production_bonus_flags & 64) != 0) {
                report_tile_coordinate(0, (int32_t)ovl03_current_turn_colony->stock[cargo_or_slot]);
                draw_related_18628(0, ovl03_cargo_name_index[cargo_or_slot]);
                draw_display_viewport_inner_18606(1, ovl03_current_turn_colony->name);
                draw_related_18628(2, ovl03_nation_name_index[ovl03_current_turn_colony->nation]);
                ovl03_turn_overlay_status_text(ovl03_key_tutorial6, 0);
                ovl03_tutorial_flags |= 2;
            }
        }
    }

    /* 13. Ore/silver mineral depletion rolls. */
    while (ovl03_depletion_rolls != 0) {
        if (random_in_range(0, (uint8_t)(difficulty + 1)) != 0) {
            ++ovl03_current_turn_colony->depletion_progress;
            if (ovl03_current_turn_colony->depletion_progress >= 50) {
                ovl03_current_turn_colony->depletion_progress -= 50;
                ovl03_mark_worked_resource_depletion();
            }
        }
        --ovl03_depletion_rolls;
    }

    if (ovl03_notice_seen != 0) {
        ovl_02_thunk_0608(ovl03_current_colony_index);
    }
    ovl03_last_building = -1;
}

/* Module 03 @ 0x1AEC (size 46) */
void ovl03_prepare_colony_rank_dialog(int16_t colony, int16_t rank) {
    select_colony((uint8_t)colony);
    update_colony_tile_owners();
    init_colony_state_full();
    ovl_02_thunk_154C(find_colony_by_player_rank((uint8_t)rank), 0);
}

/* Module 03 @ 0x1B1A (size 49) */
void ovl03_prepare_colony_rank_assignment(int16_t colony, int16_t rank) {
    select_colony((uint8_t)colony);
    update_colony_tile_owners();
    init_colony_state_full();
    assign_colonist_to_slot((uint8_t)find_colony_by_player_rank((uint8_t)rank), 0);
}

/* Module 03 @ 0x1B4C (size 42) */
void ovl03_refresh_colony_intelligence(int16_t colony, int16_t viewer) {
    ovl03_colony_turn_fields[colony].known_population[viewer] =
        (uint8_t)ovl03_colony_turn_fields[colony].population;
    ovl03_colony_turn_fields[colony].known_fortification[viewer] =
        (uint8_t)count_chain_links((uint8_t)colony, 0);
}

/* Module 03 @ 0x1B76 (size 49) */
int16_t ovl03_colony_visible_to_nation(int16_t colony, int16_t viewer) {
    if (ovl03_colony_turn_fields[colony].nation == (uint8_t)viewer
        || ovl03_show_all_nations != 0
        || ovl03_colony_turn_fields[colony].known_population[viewer] != 0) {
        return 1;
    }
    return 0;
}

/* Module 03 @ 0x1BA8 (size 699) */
int16_t ovl03_found_colony(int16_t nation, int16_t tile_x, int16_t tile_y, int16_t founder_rank) {
    int16_t new_colony = -1;
    int16_t viewer;

    if ((int16_t)colony_count >= 48) {
        if (nation < 4 && ovl03_players[nation].ai_control == 0) {
            runtime_thunk_far_call(ovl03_key_toomanycolonies);
        }
        return new_colony;
    }

    ++ovl03_nation_colony_counts[nation];
    new_colony = (int16_t)colony_count;
    ++colony_count;
    select_colony((uint8_t)new_colony);

    *ovl03_tile_flags_ptr(tile_x, tile_y) |= 2;

    ovl03_current_turn_colony->nation = (uint8_t)nation;
    ovl03_current_turn_colony->x = (uint8_t)tile_x;
    ovl03_current_turn_colony->y = (uint8_t)tile_y;
    ovl03_current_turn_colony->condition_flags = 0;
    ovl03_current_turn_colony->production_bonus_flags = 0;
    ovl03_current_turn_colony->status_1d = 0;
    ovl03_current_turn_colony->storage_capacity_tier = 0;
    ovl03_current_turn_colony->school_tier = 0;
    ovl03_current_turn_colony->depletion_progress = 0;
    ovl03_current_turn_colony->export_mask = 0;
    ovl03_current_turn_colony->aux_8d = 0xFF;
    ovl03_current_turn_colony->population = 0;
    ovl03_current_turn_colony->aux_8c = 0;
    ovl03_current_turn_colony->aux_8e = 0;
    ovl03_current_turn_colony->aux_8f = 0;
    ovl03_current_turn_colony->rebel_divisor = 100;
    ovl03_current_turn_colony->rebel_dividend = 0;
    ovl03_current_turn_colony->hammers = 0;
    ovl03_current_turn_colony->aux_98 = 0;
    crt_memset_and_labs((uint8_t *)&ovl03_current_turn_colony->aux_flags_8a, 0, 2);

    set_player_flag_bit(1, 1);
    set_player_flag_bit(2, 1);
    set_player_flag_bit(3, 1);
    set_player_flag_bit(4, 1);
    set_player_flag_bit(6, 1);
    set_player_flag_bit(7, 1);
    set_player_flag_bit(9, 1);
    set_player_flag_bit(10, 1);
    set_player_flag_bit(11, 1);
    set_player_flag_bit(12, 1);

    crt_memset_and_labs(ovl03_current_turn_colony->buildings, 0, 6);
    set_game_flag_bit(35, 1);
    set_game_flag_bit(9, 1);
    init_colony_state_full();
    crt_memset_and_labs((uint8_t *)ovl03_current_turn_colony->stock, 0, 32);
    crt_memset_and_labs((uint8_t *)ovl03_current_turn_colony->tiles, -1, 20);

    if (founder_rank >= 0) {
        int16_t found_slot = find_colony_by_player_rank((uint8_t)founder_rank);
        if (found_slot >= 0) {
            assign_colonist_to_slot((uint8_t)found_slot, 0);
        } else {
            ovl03_colony_turn_fields[new_colony].population = 1;
            assign_colonist_to_slot(0, 0);
            set_player_field_40(0, 28);
        }
    }

    update_colony_tile_owners();
    init_colony_state_full();

    for (viewer = 0; viewer < 4; ++viewer) {
        ovl03_current_turn_colony->known_population[viewer] = 1;
        ovl03_current_turn_colony->known_fortification[viewer] = 0;
        if (((16U << (uint8_t)viewer) & screen_read_d((uint8_t)tile_x, (uint8_t)tile_y)) != 0) {
            ovl03_current_turn_colony->known_population[viewer] = 1;
        }
    }

    if (find_best_adjacent_terrain((uint8_t)tile_x, (uint8_t)tile_y) != 0) {
        uint8_t nib = screen_read_c_nibble((uint8_t)ovl03_selected_adjacent_x, (uint8_t)ovl03_selected_adjacent_y);
        if (nib == 1) {
            ovl03_colony_turn_fields[new_colony].production_bonus_flags |= 64;
        }
    }

    ovl03_current_turn_colony->building_in_production =
        ((ovl03_current_turn_colony->production_bonus_flags & 64) != 0) ? 6 : 15;

    for (viewer = 0; viewer < 4; ++viewer) {
        if (get_nation_bit_flag((uint8_t)viewer, 6) != 0) {
            set_colony_visibility_area((uint8_t)ovl03_current_colony_index, (uint8_t)viewer);
        }
    }

    return new_colony;
}

/* Module 03 @ 0x1E64 (size 274) */
void ovl03_remove_colony_and_reindex(int16_t colony) {
    int16_t route_stop;
    int16_t index;
    int16_t removed_colony;
    uint8_t nation = ovl03_colony_turn_fields[colony].nation;

    --ovl03_nation_colony_counts[nation];
    set_map_layer_bit(
        ovl03_colony_turn_fields[colony].x,
        ovl03_colony_turn_fields[colony].y,
        2, 0);

    for (index = colony; index < (int16_t)colony_count - 1; ++index) {
        ovl03_colony_turn_fields[index] = ovl03_colony_turn_fields[index + 1];
    }
    --colony_count;

    for (index = 0; index < (int16_t)trade_route_count; ++index) {
        ovl_18_thunk_12CE((uint8_t)index);
        for (route_stop = (int16_t)ovl03_route_record_ptr[33] - 1; route_stop >= 0; --route_stop) {
            ovl_18_thunk_1A4A((uint8_t)route_stop);
            if (ovl03_route_selected_colony->colony == 0x3E7) {
                continue;
            }
            if ((int16_t)ovl03_route_selected_colony->colony == colony) {
                ovl_18_thunk_1A3C((uint8_t)route_stop);
            } else if ((int16_t)ovl03_route_selected_colony->colony > colony) {
                --ovl03_route_selected_colony->colony;
            }
        }
    }

    removed_colony = colony;
    for (index = (int16_t)unit_count - 1; index >= 0; --index) {
        if ((Unit[index].owner & 15) >= 4) {
            continue;
        }
        if (Unit[index].colony_id == (uint8_t)removed_colony) {
            Unit[index].colony_id = 0xFF;
        } else if ((int8_t)Unit[index].colony_id > (int8_t)removed_colony) {
            --Unit[index].colony_id;
        }
    }
}

/* Module 03 @ 0x1F94 (size 236) */
int16_t ovl03_check_convert_survival(int16_t unit) {
    int16_t tile_x = (int16_t)Unit[unit].x;
    int16_t tile_y = (int16_t)Unit[unit].y;
    int16_t survives = 1;
    int16_t nation;

    if (check_bounds_2d((uint8_t)tile_x, (uint8_t)tile_y) == 0) {
        return survives;
    }
    if (Unit[unit].type != 0 || Unit[unit].profession != 27) {
        return survives;
    }
    if (get_tribe_at_tile((uint8_t)tile_x, (uint8_t)tile_y) >= 0) {
        return survives;
    }
    if (get_unit_type_capability((uint8_t)unit, CHAIN_QUERY_COUNT_ALL) >= 2) {
        return survives;
    }
    ++Unit[unit].aux_16;
    if (Unit[unit].aux_16 <= 8) {
        return survives;
    }

    nation = (int16_t)(Unit[unit].owner & 15);
    if (nation < 4 && ovl03_players[nation].ai_control == 0) {
        call_draw_self_rect((uint8_t)tile_x, (uint8_t)tile_y);
    }
    delete_unit_from_array((uint8_t)unit);
    survives = 0;
    if (nation < 4 && ovl03_players[nation].ai_control == 0) {
        ovl_21_thunk_09BA(tile_x, tile_y, 1, 1, 1);
        ovl03_turn_overlay_status_text(ovl03_key_deadconverts, 4);
    }
    return survives;
}

/* Module 03 @ 0x2082 (size 847) */
void ovl03_process_active_nation_colonies_and_refits(void) {
    int16_t choice;
    int16_t unit_index;
    int16_t nation;
    int16_t colony;

    nation = ovl03_active_nation;
    draw_fill_offscreen(ovl03_nation_palette[nation]);
    ovl03_refit_notice = 0;
    ovl03_refit_event = -1;

    for (unit_index = (int16_t)unit_count - 1; unit_index >= 0; --unit_index) {
        uint8_t u_type;
        if ((Unit[unit_index].owner & 15) != (uint8_t)nation) {
            continue;
        }
        calc_unit_explore_and_reveal((uint8_t)unit_index);
        if (ovl03_check_convert_survival(unit_index) == 0) {
            continue;
        }
        u_type = Unit[unit_index].type;
        if (u_type < 13 || u_type > 18) {
            continue;
        }
        if ((Unit[unit_index].flags & 128) == 0 || u_type == 11) {
            continue;
        }
        ++Unit[unit_index].aux_16;
        if (check_bounds_2d(Unit[unit_index].x, Unit[unit_index].y) != 0) {
            ++Unit[unit_index].aux_16;
        }
        if ((int16_t)ovl03_unit_types[u_type].refit_limit - (int16_t)Unit[unit_index].aux_16 > 0) {
            continue;
        }
        Unit[unit_index].flags &= 127;
        if (nation >= 4 || ovl03_players[nation].ai_control != 0) {
            continue;
        }
        draw_related_18628(0, ovl03_unit_types[u_type].name_index);
        if (check_bounds_2d(Unit[unit_index].x, Unit[unit_index].y) != 0) {
            colony = find_colony_at_coords_validated(Unit[unit_index].x, Unit[unit_index].y);
            if (colony >= 0) {
                draw_display_viewport_inner_18606(1, ovl03_colony_turn_fields[colony].name);
            }
        } else {
            draw_related_18628(1, ovl03_nation_name_index[nation]);
        }
        decode_sound_flags(84);
        advance_turn_inner_18842(ovl03_key_refit, 0);
        if (check_bounds_2d(Unit[unit_index].x, Unit[unit_index].y) == 0) {
            ovl03_refit_notice = 1;
        }
    }

    ovl_08_thunk_1A9E(nation);
    ovl_04_thunk_1A90(nation);
    ovl_08_thunk_1A82();
    if (ovl03_refit_notice != 0) {
        advance_turn_inner_187EA(nation, ovl03_refit_event);
    }

    ovl03_turn_nation->liberty_bells_last_turn = 0;
    for (colony = (int16_t)colony_count - 1; colony >= 0; --colony) {
        if (ovl03_colony_turn_fields[colony].nation == (uint8_t)nation) {
            ovl03_process_colony_turn(colony);
        }
    }

    ovl_08_thunk_1A74(nation);
    ovl_06_thunk_1A66(nation);

    if ((ovl03_king_event_flag != 0 || ovl03_king_event_count > 3)
        && ovl03_nation_unit_counts[nation][17] == 0
        && (ovl03_game_flags & 1) == 0
        && (ovl03_game_event_flags & 7) == 0) {
        if (nation < 4 && ovl03_players[nation].ai_control == 0) {
            draw_related_18628(0, ovl03_difficulty_name_index[difficulty]);
            draw_display_viewport_inner_18606(1, ovl03_players[nation].name);
            draw_related_18628(2, (uint16_t)get_type_value_b_cached((uint8_t)nation));
            request_music_track(62);
            choice = runtime_thunk_far_call(ovl03_key_kingfrigate);
        } else {
            choice = 1;
        }
        if (choice == 1) {
            uint8_t spawn_coord = (uint8_t)(nation - 24);
            unit_index = create_unit(17, (uint8_t)nation, spawn_coord, spawn_coord);
            if (unit_index >= 0) {
                uint8_t arrival_x = ovl03_turn_nation->arrival_x;
                uint8_t arrival_y = ovl03_turn_nation->arrival_y;
                Unit[unit_index].order = 0;
                Unit[unit_index].goto_x = arrival_x;
                Unit[unit_index].goto_y = arrival_y;
                Unit[unit_index].aux_16 = (uint8_t)ovl_08_thunk_1AEE(unit_index, (int16_t)arrival_x, (int16_t)arrival_y);
                Unit[unit_index].flags |= 64;
                if (nation < 4 && ovl03_players[nation].ai_control == 0) {
                    ovl03_trigger_king_tax_event(ovl03_key_kingtax, 10);
                }
            }
        }
    }
}

/* Module 03 @ 0x23D2 (size 1863) */
void ovl03_process_endgame_state(void) {
    int16_t other_nation;
    int16_t strength_threshold;
    int16_t relative_strength;
    uint8_t message[80];
    int16_t opposing_units;
    int16_t dialog_result;
    int16_t loss;
    int16_t show_score = 1;
    int16_t unit_type;
    int16_t strength;
    int16_t warning;
    int16_t independent_colonies;
    int16_t human_strength;
    int16_t largest_colony;
    int16_t unit_index;
    int16_t nation;
    int16_t largest_population;
    int16_t opposing_strength;
    int16_t colony_index;

    if ((ovl03_game_flags & 1) != 0) {
        ovl_08_thunk_1A74(display_lookup_secondary_index);
    }
    ovl_08_thunk_1A74(display_lookup_primary_index);
    ovl03_nation_colony_counts[display_lookup_primary_index] = 0;

    for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
        if (ovl03_colony_turn_fields[colony_index].nation == (uint8_t)display_lookup_primary_index) {
            ++ovl03_nation_colony_counts[display_lookup_primary_index];
        }
    }

    if ((int16_t)year >= 1600
        && ovl03_nation_colony_counts[display_lookup_primary_index] == 0
        && (ovl03_game_flags & 1) == 0) {
        draw_related_18628(0, ovl03_difficulty_name_index[difficulty]);
        draw_display_viewport_inner_18606(1, ovl03_players[display_lookup_primary_index].name);
        ovl_23_thunk_1AD4(ovl03_key_losenocolonies);
endgame_loss_cleanup:
        if ((ovl03_game_flags & 16) == 0) {
            advance_turn_inner_18764();
        }
        ovl03_endgame_active = 0;
        show_score = 0;
        goto check_score_screen;
    }

    /* Check War of Independence victory / defeat / warnings. */
    if ((ovl03_game_flags & 1) != 0 && (ovl03_game_flags & 8) == 0) {
        if (ovl03_nation_colony_counts[display_lookup_secondary_index] == 0
            || (ovl03_game_flags & 32) != 0) {
            int16_t unit_limit;
            int16_t total_ref;
            opposing_units = 0;
            for (unit_index = 0; unit_index < (int16_t)unit_count; ++unit_index) {
                if ((Unit[unit_index].owner & 15) != ovl03_king_nation_byte) {
                    continue;
                }
                unit_type = (int16_t)Unit[unit_index].type;
                if (unit_type == 6 || unit_type == 8 || unit_type == 11) {
                    ++opposing_units;
                }
            }
            unit_limit = ((ovl03_game_flags & 0x40) != 0) ? 8 : 1;
            total_ref = (int16_t)(ovl03_independence_stat_c >= 1)
                        + (int16_t)(ovl03_independence_stat_b >= 1)
                        + (int16_t)ovl03_independence_stat_a;
            if ((opposing_units < unit_limit || (ovl03_game_flags & 32) != 0)
                && (total_ref < 4 || (ovl03_game_flags & 32) != 0)) {
                draw_display_viewport_inner_18606(0, ovl03_players[display_lookup_primary_index].name);
                draw_display_viewport_inner_18606(1, ovl03_players[display_lookup_primary_index].country);
                set_music_track_with_notify(3);
                runtime_thunk_far_call(ovl03_key_winning);
                ovl_26_thunk_1ABA(1, 2, ovl03_key_kinglose);
                ovl03_game_flags |= 8;
                ovl03_independence_pending = 1;
                goto check_score_screen;
            }
        }

        independent_colonies = 0;
        for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
            select_colony((uint8_t)colony_index);
            if (ovl03_current_turn_colony->nation == (uint8_t)display_lookup_primary_index
                && (ovl03_current_turn_colony->production_bonus_flags & 64) != 0) {
                ++independent_colonies;
            }
        }
        loss = 0;
        warning = 0;
        if (independent_colonies < 3) {
            warning = 1;
        }
        if (independent_colonies == 0) {
            loss = 1;
        }

        opposing_strength = (int16_t)ovl03_other_strength[display_lookup_secondary_index] + 1;
        human_strength = (int16_t)ovl03_other_strength[display_lookup_primary_index] + 1;
        relative_strength = (int16_t)((opposing_strength * 100) / (human_strength + opposing_strength));
        if (relative_strength >= 80) {
            warning = 3;
        }
        if (relative_strength >= 90) {
            loss = 3;
        }
        if (ovl03_nation_colony_counts[display_lookup_primary_index] < 3) {
            warning = 2;
        }
        if (ovl03_nation_colony_counts[display_lookup_primary_index] == 0) {
            loss = 2;
        }

        if (loss != 0) {
            draw_display_viewport_inner_18606(0, ovl03_players[display_lookup_primary_index].country);
            draw_display_viewport_inner_18606(1, ovl03_players[display_lookup_primary_index].name);
            ovl_23_thunk_1AC8(2, 0, ovl03_independence_year);
            crt_strcpy(message, ovl03_key_losing0);
            message[6] += (uint8_t)loss;
            runtime_thunk_far_call(message);
            draw_related_18628(0, ovl03_king_palette_index[display_lookup_primary_index]);
            ovl_26_thunk_1ABA(2, 1, ovl03_key_kingwin);
            ovl_27_thunk_1AAC();
            goto endgame_loss_cleanup;
        }
        if (warning != 0) {
            crt_strcpy(message, ovl03_key_warn0);
            message[4] += (uint8_t)warning;
            draw_display_viewport_inner_18606(0, ovl03_players[display_lookup_primary_index].country);
            advance_turn_inner_18B9E(0, (uint32_t)independent_colonies);
            advance_turn_inner_18B9E(1, (uint32_t)ovl03_nation_colony_counts[display_lookup_primary_index]);
            advance_turn_inner_18B9E(2, (uint32_t)relative_strength);
            ovl03_turn_overlay_status_text(message, 1);
        }
    }

    /* Check AI European nations' independence progress. */
    if ((ovl03_game_flags & 1) == 0) {
        for (nation = 0; nation < 4; ++nation) {
            if (ovl03_players[nation].ai_control == 0) {
                continue;
            }
            turn_overlay_nation_turn_handler(nation);
            if ((ovl03_turn_nation->flags & 4) != 0) {
                continue;
            }
            strength = (int16_t)(((uint16_t)ovl03_turn_nation->strength_factor * (uint16_t)ovl03_nation_strength[nation]) / 100);
            if (strength > 100) {
                strength = 100;
            }
            strength_threshold = (int16_t)((8 - (int16_t)difficulty) * 10);
            if (strength >= strength_threshold) {
                ovl_23_thunk_1AC8(0, 0, (uint16_t)nation);
                draw_display_viewport_inner_18606(1, ovl03_players[nation].country);
                draw_display_viewport_inner_18606(2, ovl03_players[nation].name);
                draw_display_viewport_inner_18612(ovl03_key_names, ovl03_key_independent, nation);
                crt_strcpy(ovl03_players[nation].country, ovl03_independence_country_name);
                draw_display_viewport_inner_18606(3, ovl03_independence_country_name);
                runtime_thunk_far_call(ovl03_key_othergranted);
                ovl03_turn_nation->flags |= 4;
                for (other_nation = 0; other_nation < 4; ++other_nation) {
                    if (other_nation != nation) {
                        colony_flag_or_set((uint8_t)nation, (uint8_t)other_nation, 64);
                        colony_flag_and_clear((uint8_t)nation, (uint8_t)other_nation, 0xBB);
                    }
                }
            } else {
                if ((strength_threshold - 20) <= strength
                    && (int16_t)ovl03_turn_nation->last_reported_strength < strength) {
                    ovl_23_thunk_1AC8(0, 0, (uint16_t)nation);
                    advance_turn_inner_18B9E(0, (uint32_t)strength);
                    advance_turn_inner_18B9E(1, (uint32_t)ovl03_nation_strength[nation]);
                    advance_turn_inner_18B9E(2, (uint32_t)strength_threshold);
                    draw_related_18628(1, (uint16_t)get_type_value_b_cached((uint8_t)nation));
                    ovl03_turn_overlay_status_text(ovl03_key_othermight, 2);
                    ovl03_turn_nation->last_reported_strength = (uint8_t)strength;
                }
                if (((int16_t)ovl03_turn_nation->last_reported_strength - 5) > strength) {
                    ovl_23_thunk_1AC8(0, 0, (uint16_t)nation);
                    advance_turn_inner_18B9E(0, (uint32_t)strength);
                    advance_turn_inner_18B9E(1, (uint32_t)ovl03_nation_strength[nation]);
                    advance_turn_inner_18B9E(2, (uint32_t)strength_threshold);
                    draw_related_18628(1, (uint16_t)get_type_value_b_cached((uint8_t)nation));
                    ovl03_turn_overlay_status_text(ovl03_key_otherless, 2);
                    ovl03_turn_nation->last_reported_strength = (uint8_t)strength;
                }
            }
        }
    }

    /* Check mandatory retirement years (1790/1800 or 1840/1850). */
    if ((ovl03_game_flags & 16) == 0) {
        if (ovl03_season_word == 0
            && ((year == 1790 && (ovl03_game_flags & 1) == 0) || year == 1840)) {
            draw_related_18628(0, ovl03_difficulty_name_index[difficulty]);
            draw_display_viewport_inner_18606(1, ovl03_players[display_lookup_primary_index].name);
            crt_strcpy(message, ovl03_key_soonretiring);
            append_int_to_buf(message, (year == 1790) ? 0 : 1);
            ovl03_turn_overlay_status_text(message, 1);
        }
        if ((year == 1800 && (ovl03_game_flags & 1) == 0) || year == 1850) {
            largest_population = 0;
            largest_colony = 0;
            for (colony_index = 0; colony_index < (int16_t)colony_count; ++colony_index) {
                select_colony((uint8_t)colony_index);
                if (ovl03_current_turn_colony->nation == (uint8_t)display_lookup_primary_index
                    && ovl03_current_turn_colony->population >= (int8_t)largest_population) {
                    largest_population = (int16_t)ovl03_current_turn_colony->population;
                    largest_colony = colony_index;
                }
            }
            draw_related_18628(0, ovl03_difficulty_name_index[difficulty]);
            draw_display_viewport_inner_18606(1, ovl03_players[display_lookup_primary_index].name);
            draw_display_viewport_inner_18606(2, ovl03_colony_turn_fields[largest_colony].name);
            runtime_thunk_far_call(((ovl03_game_flags & 1) == 0) ? ovl03_key_retiring : ovl03_key_retiring2);
            advance_turn_inner_18764();
            ovl03_endgame_active = 0;
        }
    }

check_score_screen:
    if (ovl03_endgame_active != 0) {
        return;
    }
    if (show_score != 0) {
        if ((ovl03_game_flags & 8) != 0) {
            ovl03_show_all_nations = 1;
        }
        init_display_and_redraw();
        dialog_result = runtime_thunk_far_call(ovl03_key_scored);
        if (dialog_result == 2) {
            ovl03_endgame_active = 1;
        }
    }
    ovl03_game_flags |= 16;
}
