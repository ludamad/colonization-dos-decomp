/* Resident segment 1 (seg001) — Turn advancement, map layers, visibility, unit chains,
 * combat firepower/scoring, colony/nation lookup tables, and flag helpers.
 *
 * Portable 64-bit C99 source covering 100% of the 124 included routines (125 functions)
 * in src/viceroy/seg001.casm. Original byte-verified CASM disassembly remains in
 * src/routines/ (individual .casm files). */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ============================================================================
 * Module-local DS/memory symbols (original DS offsets noted in comments)
 * ============================================================================ */

/* Status string fragments and mode flags */
extern uint16_t seg001_turn_independence_pending;            /* DS:0x0104 */
extern uint8_t  seg001_status_a_base_text[];                 /* DS:0x0106 */
extern uint8_t  seg001_status_suffix_a[];                    /* DS:0x010F */
extern uint8_t  seg001_status_suffix_2606[];                 /* DS:0x0112 */
extern uint8_t  seg001_status_suffix_exit[];                 /* DS:0x0114 */
extern uint8_t  seg001_status_suffix_036c[];                 /* DS:0x0116 */
extern uint8_t  seg001_status_b_base_text[];                 /* DS:0x011B */
extern uint8_t  seg001_status_b_suffix[];                    /* DS:0x0124 */
extern uint8_t  seg001_status_b_suffix_2606[];               /* DS:0x0129 */
extern uint8_t  seg001_status_b_suffix_036c[];               /* DS:0x012B */
extern uint8_t  seg001_dialog_key_scored[7];                 /* DS:0x0130 ("SCORED") */
extern uint8_t  seg001_dialog_key_timechange[11];            /* DS:0x0141 ("TIMECHANGE") */
extern int16_t  seg001_turn_father_count;                    /* DS:0x0150 */

/* Map layer far segment/offset words and portable 64-bit layer buffers */
extern uint16_t seg001_screen_a_base_offset;                 /* DS:0x015C */
extern uint16_t seg001_screen_a_segment;                     /* DS:0x015E */
extern uint16_t seg001_screen_b_base_offset;                 /* DS:0x0160 */
extern uint16_t seg001_screen_b_segment;                     /* DS:0x0162 */
extern uint16_t seg001_screen_c_base_offset;                 /* DS:0x0164 */
extern uint16_t seg001_screen_c_segment;                     /* DS:0x0166 */
extern uint16_t seg001_screen_d_base_offset;                 /* DS:0x0168 */
extern uint16_t seg001_screen_d_segment;                     /* DS:0x016A */
extern uint8_t *seg001_map_layer_a;                          /* Terrain layer buffer (DS:0x015C/0x015E) */
extern uint8_t *seg001_map_layer_b;                          /* Tile flags/mask buffer (DS:0x0160/0x0162) */
extern uint8_t *seg001_map_layer_c;                          /* Visitor/pathfinding buffer (DS:0x0164/0x0166) */
extern uint8_t *seg001_map_layer_d;                          /* Visibility/fog buffer (DS:0x0168/0x016A) */

/* Viewport cache, diagnostic dialog keys, and reentrancy guard */
extern uint16_t seg001_turn_viewport_cache_x;                /* DS:0x017C */
extern uint16_t seg001_turn_viewport_cache_y;                /* DS:0x017E */
extern uint8_t  seg001_missing_unit_section[];               /* DS:0x01EA */
extern uint8_t  seg001_unit_capacity_dialog_key[];           /* DS:0x01F3 */
extern int16_t  seg001_sea_unit_processing_guard;            /* DS:0x0200 */

/* Colony cache / locale / turn flags */
extern uint16_t seg001_colony_dissolved_flag;                /* DS:0x0348 */
extern uint16_t seg001_format_locale_mode;                   /* DS:0x036C */
extern uint16_t seg001_turn_attack_pending;                  /* DS:0x0826 */
extern uint8_t  seg001_turn_exit_flag;                       /* DS:0x0828 */
extern uint8_t  seg001_turn_mode_flag;                       /* DS:0x0829 */
extern uint8_t  seg001_turn_endgame_flag;                    /* DS:0x082B */
extern uint8_t  seg001_missing_unit_file[];                  /* DS:0x087C */

/* Combat context & graphics surface state */
extern int16_t  seg001_combat_native_context;                /* DS:0x1B04 */
extern int16_t  seg001_combat_target_colony;                 /* DS:0x1B06 */
extern uint16_t seg001_status_mode_flag;                     /* DS:0x2606 */
extern uint16_t seg001_display_surface[4];                   /* DS:0x2DA8..0x2DAE */
extern uint16_t seg001_unit_type_default_format;             /* DS:0x2E02 */
extern struct CombatTerrainCost seg001_combat_terrain_cost[29]; /* DS:0x2F77 */

/* Unit type raw stride-14 table (byte +4 at DS:0x5238 = cargo slot weight / evacuation priority) */
extern uint8_t  seg001_unit_type_raw[][14];                  /* DS:0x5234 */

/* Head/turn control fields (DS:0x5370 base) */
extern uint8_t  seg001_turn_ai_render_flags;                 /* DS:0x5381 */
extern uint8_t  seg001_turn_game_options_low;                /* DS:0x5382 */
extern uint8_t  seg001_turn_game_options_high;               /* DS:0x5383 */
extern int16_t  seg001_turn_active_nation_word;              /* DS:0x5394 */
extern int16_t  seg001_turn_view_nation_word;                /* DS:0x5396 */
extern uint16_t seg001_turn_show_all_nations_word;           /* DS:0x53A2 */
extern int16_t  seg001_turn_forced_view_nation;              /* DS:0x53A4 */
extern uint16_t seg001_turn_game_active_word;                /* DS:0x53C2 */
extern uint16_t seg001_turn_display_word;                    /* DS:0x53C6 */

/* Dual-stride colony/nation flag tables and 2D word lookup table */
extern uint8_t  seg001_colony_flag_high_table[];             /* DS:0x59D8 (stride 78, ids >= 4) */
extern uint16_t seg001_table_2d_words[];                     /* DS:0x5B1C (39 cols per row) */
extern uint8_t  seg001_cargo_price_accum[4][16];             /* DS:0x84BC */
extern uint8_t *seg001_nation_price_state;                   /* DS:0x84FC */
extern uint8_t  seg001_status_suffix_extra[];                /* DS:0x84FE */
extern struct PlayerFlagView *seg001_current_player_flag_view; /* DS:0x8542 (alias of current_colony + 0x8A) */
extern uint8_t  seg001_colony_flag_low_table[];              /* DS:0x883C (stride 316, ids < 4) */
extern int16_t  seg001_nearest_unit_distance;                /* DS:0x8CF8 */
extern uint8_t  seg001_nation_unit_counts[4];                /* DS:0x8CFC */
extern struct FirepowerSideFlags seg001_firepower_side_flags[2]; /* DS:0x8D00..0x8D03 */
extern int16_t  seg001_combat_deferred_terrain_cost;         /* DS:0x8D04 */
extern int16_t  seg001_firepower_base_by_side[2];            /* DS:0x8D06 */
extern uint16_t seg001_unit_type_format_ids[];               /* DS:0x8D42 */
extern int16_t  seg001_trade_selected_value;                 /* DS:0x8D4C */
extern uint8_t  seg001_numeric_prefix_char_class[];          /* DS char class table */
extern uint8_t  seg001_selected_colony_is_owned;             /* DS:0xA897 */

/* Register-ABI parameter bridge for entry points declared (void) in overlay_stubs.h */
extern int16_t  seg001_reg_ax;
extern int16_t  seg001_reg_dx;
extern int16_t  seg001_reg_bx;
extern int16_t  seg001_reg_cx;

/* ============================================================================
 * External resident / overlay helper prototypes not in overlay_stubs.h
 * ============================================================================ */

extern void    seg001_display_wrapped_text(uint8_t *text);   /* 0x0009:0x30DA */
extern void    seg001_check_game_time(void);                 /* check_game_time */
extern void    seg001_fill_display_surface(uint16_t s0, uint16_t s1, uint16_t s2, uint16_t s3, uint8_t color); /* 0x0B8D:0x0004 */
extern void    seg001_present_display_rect(int16_t x, int16_t y, int16_t flag, int16_t height, int16_t width, int16_t mode); /* 0x0B70:0x003A */
extern void    seg001_tile_visitor_event_position(uint16_t operation, uint16_t mode, uint16_t event_id, int32_t y, int32_t x); /* 0x181F:0x0772 */
extern int16_t seg001_lookup_native_context(int16_t x, int16_t y); /* 0x181F:0x09F0 */
extern int16_t seg001_calc_tile_distance(int16_t dx, int16_t dy);  /* 0x024C:0x0040 */
extern void    seg001_append_formatted_text_id(uint8_t *buffer, uint16_t text_id); /* 0x0062:0x11B4 -> 0x0D1D:0x11B4 */

/* ============================================================================
 * Internal 16-bit helpers and forward declarations for seg001 cross-calls
 * ============================================================================ */

static int16_t seg001_decode_u8_unit(uint8_t raw) {
    return (raw == 0xFFu) ? (int16_t)-1 : (int16_t)raw;
}

static int16_t seg001_check_bounds_2d(int16_t x, int16_t y);
static int16_t seg001_check_tile_is_ocean(int16_t x, int16_t y);
static uint8_t seg001_screen_read_a(int16_t x, int16_t y);
static uint8_t seg001_screen_read_b(int16_t x, int16_t y);
static void    seg001_set_map_layer_bit(int16_t x, int16_t y, uint8_t mask, int16_t flag);
static uint8_t seg001_screen_read_c(int16_t x, int16_t y);
static uint8_t seg001_screen_read_c_nibble(int16_t x, int16_t y);
static int8_t  seg001_read_visitor_nibble_hi(int16_t x, int16_t y);
static void    seg001_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation);
static int16_t seg001_find_colony_at_tile(int16_t x, int16_t y);
static int16_t seg001_get_colony_owner_at_tile(int16_t x, int16_t y);
static int16_t seg001_get_indian_nation_at_tile(int16_t x, int16_t y);
static int16_t seg001_get_european_at_tile(int16_t x, int16_t y);
static int16_t seg001_get_tribe_at_tile(int16_t x, int16_t y);
static int16_t seg001_check_tile_has_rumor(int16_t x, int16_t y);
static int16_t seg001_get_terrain_type_ex(int16_t x, int16_t y);
static void    seg001_explore_unit_visibility_impl(int16_t unit_idx, int16_t radius);
static void    seg001_calc_unit_explore_and_reveal(int16_t unit_idx);
static int16_t seg001_find_unit_chain_tail_a(int16_t start_unit);
static int16_t seg001_find_unit_chain_tail_b(int16_t start_unit);
static int16_t seg001_get_unit_next_link(int16_t unit_idx);
static int16_t seg001_find_or_report_unit_at_tile(int16_t x, int16_t y);
static void    seg001_unlink_unit_from_chain_impl(int16_t unit_idx);
static void    seg001_link_unit_at_tile(int16_t unit_idx, int16_t x, int16_t y);
static void    seg001_move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y);
static void    seg001_move_and_continue_unit(int16_t chain_head, int16_t x, int16_t y);
static uint8_t seg001_get_unit_defense_rating(int16_t unit_idx);
static void    seg001_delete_unit_from_array(int16_t unit_idx);
static void    seg001_set_unit_field1_hi(int16_t unit_idx, int16_t shift_count);
static void    seg001_set_chain_field1_hi(int16_t chain_head, int16_t shift_count);
static int16_t seg001_check_nation_adjacent_to_tile(int16_t x, int16_t y, int16_t nation);
static void    seg001_disband_excess_sea_units(int16_t unit_idx);
static int16_t seg001_check_unit_can_be_damaged_impl(int16_t unit_idx);
static int16_t seg001_check_unit_is_vulnerable_impl(int16_t unit_idx);
static int16_t seg001_check_unit_is_attackable_impl(int16_t unit_idx);
static int16_t seg001_find_nearest_unit_of_nation_impl(int16_t nation, int16_t excluded_unit, int16_t tile_x, int16_t tile_y);
static int16_t seg001_calc_unit_firepower(int16_t unit_idx, int16_t attack_mode);
static uint16_t seg001_colony_flag_byte_get(int16_t colony_id, int16_t flag_byte_index);
static void    seg001_colony_set_current(int16_t colony_id);
static void    seg001_select_colony(int16_t colony_id);
static int16_t seg001_find_nearest_colony(int16_t tile_x, int16_t tile_y, int16_t nation_filter, int16_t region_filter);
static int16_t seg001_get_colony_flag_bit(int16_t colony_id, int16_t bit_index);

/* Forward declarations for module routines not in overlay_stubs.h */
void    build_status_string_a(void);
void    build_status_string_b(void);
uint8_t screen_read_c(int16_t x, int16_t y);
void    xor_visitor_nibble_lo(int16_t x, int16_t y, uint8_t value);
int16_t check_direction_in_range(int16_t x, int16_t y);
void    set_tile_flag_and_assign_unit(int16_t col, int16_t row, int16_t nation, int16_t flag);
void    explore_tiles_around_unit(int16_t center_col, int16_t center_row, int16_t nation, int16_t center_is_ocean, int16_t radius);
int16_t find_nth_unit_in_chain(int16_t start_unit, int16_t target_index);
int16_t count_units_in_chain(int16_t chain_head);
int16_t count_units_of_type_at_tile(int16_t chain_head, int16_t unit_type);
void    swap_units_in_chain(int16_t unit_a, int16_t unit_b);
int16_t promote_stack_and_find_tail(int16_t unit_index);
void    clear_unit_field1_hi(int16_t unit_index);
int16_t find_adjacent_tribe(int16_t x, int16_t y, int16_t nation);
int16_t find_adjacent_nation(int16_t x, int16_t y, int16_t nation);
int16_t assign_and_select_best_unit(int16_t chain_head);
int16_t colony_flag_byte_set(int16_t colony_id, int16_t flag_byte_index, int16_t new_value);
int16_t normalize_unit_type(int16_t unit_type);
int16_t colony_goto_xy(int16_t colony_id);

/* ============================================================================
 * 1-3. Status Strings and Main Turn Advancement (0x0326E - 0x037F9)
 * ============================================================================ */

/* 0x0326E: Builds status string buffer A with conditional suffix segments. */
void build_status_string_a(void) {
    uint8_t status_buffer[276];

    crt_strcpy(status_buffer, seg001_status_a_base_text);
    crt_strcat(status_buffer, seg001_status_suffix_a);
    if (seg001_status_mode_flag != 0) {
        crt_strcat(status_buffer, seg001_status_suffix_2606);
    }
    if (seg001_turn_exit_flag != 0) {
        crt_strcat(status_buffer, seg001_status_suffix_exit);
    }
    if (seg001_format_locale_mode != 0) {
        crt_strcat(status_buffer, seg001_status_suffix_036c);
        crt_strcat(status_buffer, seg001_status_suffix_extra);
    }
    seg001_display_wrapped_text(status_buffer);
}

/* 0x032F2: Builds status string buffer B with conditional suffix segments. */
void build_status_string_b(void) {
    uint8_t status_buffer[276];

    crt_strcpy(status_buffer, seg001_status_b_base_text);
    crt_strcat(status_buffer, seg001_status_b_suffix);
    if (seg001_status_mode_flag != 0) {
        crt_strcat(status_buffer, seg001_status_b_suffix_2606);
    }
    if (seg001_format_locale_mode != 0) {
        crt_strcat(status_buffer, seg001_status_b_suffix_036c);
        crt_strcat(status_buffer, seg001_status_suffix_extra);
    }
    seg001_display_wrapped_text(status_buffer);
}

/* 0x03360: Main end-of-turn processor: European powers, price accumulators,
 * independence declaration, AI turns, date/season advance, founding fathers,
 * expeditionary force growth, and victory/timer checks. */
int16_t advance_turn(void) {
    int16_t first_pass = 0;
    int16_t attack_out1 = 0;
    int16_t attack_out2 = 0;

    /* Prologue: overlay page setup and initial redraw. */
    turn_overlay_select_display_page_A();
    draw_fill_offscreen(4);
    turn_overlay_select_display_page_B();
    draw_fill_offscreen(5);
    init_display_and_redraw();

    /* Price accumulator loop when resuming/initializing turn mode. */
    if (seg001_turn_mode_flag != 0) {
        int16_t nation_idx;
        for (nation_idx = 0; nation_idx < 4; ++nation_idx) {
            int16_t cargo_idx;
            turn_overlay_nation_turn_handler(nation_idx);
            for (cargo_idx = 0; cargo_idx < 16; ++cargo_idx) {
                int16_t price = (int16_t)(int8_t)seg001_nation_price_state[0x4C + cargo_idx] - 1;
                if (price < 0) {
                    price = 0;
                }
                seg001_cargo_price_accum[nation_idx][cargo_idx] = (uint8_t)price;
            }
        }
    }

    /* Pending independence declaration confirmation gate. */
    if (seg001_turn_independence_pending != 0) {
        int16_t response;
        drain_AE7_queue();
        turn_prepare_independence(3);
        turn_overlay_process_independence_war();
        init_display_and_redraw();
        seg001_turn_game_active_word = 0;
        seg001_turn_show_all_nations_word = 1;
        response = turn_overlay_dialog(seg001_dialog_key_scored);
        if (response == 2) {
            seg001_turn_game_active_word = 1;
        }
        seg001_turn_game_options_low |= 0x10;
        seg001_turn_independence_pending = 0;
        if (seg001_turn_game_active_word == 0) {
            return 0;
        }
    }

    /* Main turn loop (runs while turn_game_active_word remains nonzero). */
    do {
        int16_t turn_updates = 0;
        int16_t nation_idx;

        if (seg001_turn_mode_flag == 0) {
            seg001_turn_display_word = 0;
        }
        if (first_pass == 0) {
            turn_overlay_init_display(1, 1);
            first_pass = 1;
        }

        if (seg001_turn_mode_flag == 0) {
            int16_t unit_idx;
            turn_overlay_refresh_map_display();
            for (unit_idx = 0; unit_idx < (int16_t)unit_count; ++unit_idx) {
                Unit[unit_idx].moves_spent = 0;
            }
            seg001_turn_view_nation_word = display_lookup_primary_index;
            if (seg001_turn_forced_view_nation >= 0) {
                seg001_turn_view_nation_word = seg001_turn_forced_view_nation;
            }
            turn_overlay_update_viewport();
        }

        /* Per-nation turn processing loop (4 European powers). */
        for (nation_idx = 0;
             seg001_turn_game_active_word != 0 && nation_idx < 4;
             ++nation_idx) {
            if (seg001_turn_mode_flag != 0 && display_lookup_primary_index > nation_idx) {
                continue;
            }

            seg001_turn_active_nation_word = nation_idx;
            if (Player[nation_idx].control == 0 && (seg001_turn_ai_render_flags & 0x80) != 0) {
                int16_t colony_result;
                seg001_fill_display_surface(
                    seg001_display_surface[0],
                    seg001_display_surface[1],
                    seg001_display_surface[2],
                    seg001_display_surface[3],
                    0
                );
                seg001_present_display_rect(0, 0, 0, 200, 320, 0);
                turn_overlay_set_nation_palette(0, get_type_value_b((uint8_t)nation_idx));
                turn_overlay_status_text(0x0137, 2);

                seg001_turn_view_nation_word = nation_idx;
                if (seg001_turn_forced_view_nation >= 0) {
                    seg001_turn_view_nation_word = seg001_turn_forced_view_nation;
                }
                colony_result = seg001_find_nearest_colony(
                    (int16_t)map_size_x >> 1,
                    (int16_t)map_size_y >> 1,
                    nation_idx,
                    -1
                );
                if (colony_result >= 0) {
                    uint16_t cx = current_colony->x;
                    uint16_t cy = current_colony->y;
                    viewport_target_x = (int16_t)cx;
                    seg001_turn_viewport_cache_x = cx;
                    viewport_target_y = (int16_t)cy;
                    seg001_turn_viewport_cache_y = cy;
                }
                init_display_and_redraw();
            }

            if (seg001_turn_mode_flag == 0 && Player[nation_idx].control != 2) {
                turn_overlay_run_ai_turn();
            }

            if (Player[nation_idx].control == 1) {
                /* Post-independence AI / REF battle phase. */
                if (seg001_turn_view_nation_word == nation_idx ||
                    seg001_turn_show_all_nations_word != 0) {
                    turn_overlay_init_display(1, 1);
                }
                if (seg001_turn_mode_flag == 0 &&
                    display_lookup_primary_index == nation_idx &&
                    (seg001_turn_game_options_high & 0x04) != 0) {
                    seg001_check_game_time();
                }
                turn_overlay_handle_independence_battle(nation_idx);
            } else if (Player[nation_idx].control == 0) {
                /* Active European nation colony/map turn. */
                seg001_turn_view_nation_word = nation_idx;
                if (seg001_turn_forced_view_nation >= 0) {
                    seg001_turn_view_nation_word = seg001_turn_forced_view_nation;
                }
                turn_overlay_init_display(1, 1);
                if (seg001_turn_mode_flag == 0 &&
                    (seg001_turn_game_options_high & 0x04) != 0) {
                    seg001_check_game_time();
                }
                turn_overlay_process_nation_colonies();
                turn_overlay_update_map_view();
                ++turn_updates;
            }

            seg001_turn_mode_flag = 0;
            seg001_turn_display_word = 0;
        }

        /* Post-loop attack event check. */
        if (seg001_turn_attack_pending != 0 &&
            seg001_turn_exit_flag == 0 &&
            get_cursor_position(&attack_out1, &attack_out2) != 0) {
            seg001_turn_attack_pending = 0;
        }

        /* Restore player viewport if no nation updated the display. */
        if (turn_updates == 0 &&
            seg001_turn_attack_pending == 0 &&
            seg001_turn_exit_flag == 0) {
            seg001_turn_view_nation_word = display_lookup_primary_index;
            if (seg001_turn_forced_view_nation >= 0) {
                seg001_turn_view_nation_word = seg001_turn_forced_view_nation;
            }
            turn_overlay_update_map_view();
        }

        /* Advance turn counter and calendar year/season. */
        if (seg001_turn_game_active_word != 0) {
            ++turn;
            if ((int16_t)year < 1600) {
                ++year;
            } else {
                if ((int16_t)year == 1600 && autumn == 0) {
                    turn_overlay_dialog(seg001_dialog_key_timechange);
                }
                ++autumn;
                if ((int16_t)autumn > 1) {
                    autumn = 0;
                    ++year;
                }
            }
        }

        /* End-of-turn production and events. */
        if (seg001_turn_exit_flag == 0 &&
            seg001_turn_attack_pending == 0 &&
            seg001_turn_game_active_word != 0) {
            turn_overlay_process_end_of_turn_events();
            if (seg001_turn_independence_pending != 0) {
                turn_overlay_show_turn_message_10(10);
                seg001_turn_game_active_word = 0;
                build_status_string_b();
            }
        }

        /* Demo/auto-play periodic events and victory/time-limit check. */
        if (seg001_turn_exit_flag != 0) {
            if (((int16_t)turn % 4) == 0) {
                int16_t mod3 = (int16_t)turn % 3;
                if (mod3 == 0) {
                    if (seg001_turn_father_count < 25) {
                        do {
                            int16_t father_result;
                            ++seg001_turn_father_count;
                            father_result = dispatch_flag_action((uint8_t)seg001_turn_father_count);
                            if (father_result == 0) {
                                break;
                            }
                        } while (seg001_turn_father_count < 25);
                    }
                } else if (mod3 == 1) {
                    int16_t rand_x = random_in_range(2, (uint8_t)((int16_t)map_size_x - 2));
                    int16_t rand_y = random_in_range(2, (uint8_t)((int16_t)map_size_y - 2));
                    int16_t found = seg001_find_nearest_colony(
                        rand_x,
                        rand_y,
                        display_lookup_primary_index,
                        -1
                    );
                    if (found >= 0) {
                        turn_overlay_expeditionary_force(found);
                    }
                } else {
                    turn_overlay_spawn_random_event(display_lookup_primary_index, -1);
                }
            }

            if ((seg001_turn_game_options_low & 0x01) != 0 || (int16_t)year > 1725) {
                seg001_turn_endgame_flag = 1;
            }
            if ((int32_t)get_timer_count_indirect() >= 0x3840 || seg001_turn_endgame_flag != 0) {
                turn_overlay_show_turn_message_5(5);
                seg001_turn_game_active_word = 0;
                build_status_string_a();
            }
        }
    } while (seg001_turn_game_active_word != 0);

    return 0;
}

/* ============================================================================
 * 4-33. Map Bounds, Layers A/B/C/D, Tile Queries, Terrain & Resources
 *       (0x037FA - 0x03F19)
 * ============================================================================ */

/* 0x037FA: Returns 1 if (x, y) lies strictly inside [1, map_size_x-1) x [1, map_size_y-1). */
static int16_t seg001_check_bounds_2d(int16_t x, int16_t y) {
    if (x < 1 || y < 1 ||
        x >= (int16_t)map_size_x - 1 ||
        y >= (int16_t)map_size_y - 1) {
        return 0;
    }
    return 1;
}

int16_t check_bounds_2d(uint8_t arg_0, uint8_t arg_1) {
    return seg001_check_bounds_2d((int16_t)(int8_t)arg_0, (int16_t)(int8_t)arg_1);
}

/* 0x0382C: Tests whether relative tile coordinates (dx, dy) belong to the requested
 * colony work-area tier (1: Manhattan<=1, 2: 3x3 square, 3: +Manhattan<=2, 4+: cross). */
int16_t check_tile_adjacency(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t dx = (int16_t)(int8_t)arg_0;
    int16_t dy = (int16_t)(int8_t)arg_1;
    int16_t mode = (int16_t)arg_2;
    int16_t accepted;

    if (dx <= 0) {
        dx = (int16_t)-dx;
    }
    if (dy <= 0) {
        dy = (int16_t)-dy;
    }

    accepted = ((dx + dy) <= 1) ? 1 : 0;
    if (mode == 1) {
        return accepted;
    }
    if (dx < 2 && dy < 2) {
        accepted |= 1;
    }
    if (mode == 2) {
        return accepted;
    }
    if ((dx + dy) <= 2) {
        accepted |= 1;
    }
    if (mode == 3) {
        return accepted;
    }
    if (dx < 2 || dy < 2) {
        accepted |= 1;
    }
    return accepted;
}

/* 0x038B0: Returns 1 if (x, y) lies within inclusive viewport bounds. */
int16_t check_bounds_viewport(uint8_t arg_0, uint8_t arg_1) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;

    if (x < viewport_left || x > viewport_right ||
        y < viewport_top || y > viewport_bottom) {
        return 0;
    }
    return 1;
}

/* 0x038E6: Computes packed far address (seg:off) into map layer A (terrain). */
uint32_t screen_ptr_a(uint8_t arg_0, uint8_t arg_1) {
    uint16_t offset = (uint16_t)((int16_t)arg_1 * (int16_t)map_size_x);
    offset = (uint16_t)(offset + seg001_screen_a_base_offset + (uint16_t)arg_0);
    return ((uint32_t)seg001_screen_a_segment << 16) | (uint32_t)offset;
}

/* 0x038FE: Reads a terrain byte from map layer A at (x, y). */
static uint8_t seg001_screen_read_a(int16_t x, int16_t y) {
    return seg001_map_layer_a[y * (int16_t)map_size_x + x];
}

int16_t screen_read_a(uint8_t arg_0, uint8_t arg_1) {
    return (int16_t)seg001_screen_read_a((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x0391A: Computes packed far address (seg:off) into map layer B (tile flags/mask). */
uint32_t screen_ptr_b(uint8_t arg_0, uint8_t arg_1) {
    uint16_t offset = (uint16_t)((int16_t)arg_1 * (int16_t)map_size_x);
    offset = (uint16_t)(offset + seg001_screen_b_base_offset + (uint16_t)arg_0);
    return ((uint32_t)seg001_screen_b_segment << 16) | (uint32_t)offset;
}

/* 0x03932: Reads a tile flags byte from map layer B at (x, y). */
static uint8_t seg001_screen_read_b(int16_t x, int16_t y) {
    return seg001_map_layer_b[y * (int16_t)map_size_x + x];
}

uint8_t screen_read_b(uint8_t arg_0, uint8_t arg_1) {
    return seg001_screen_read_b((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x0394E: Sets (flag != 0) or clears (flag == 0) bit mask in map layer B at (x, y). */
static void seg001_set_map_layer_bit(int16_t x, int16_t y, uint8_t mask, int16_t flag) {
    uint8_t *tile = &seg001_map_layer_b[y * (int16_t)map_size_x + x];
    if (flag != 0) {
        *tile |= mask;
    } else {
        *tile &= (uint8_t)~mask;
    }
}

int16_t set_map_layer_bit(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2, uint8_t arg_3) {
    seg001_set_map_layer_bit((int16_t)arg_0, (int16_t)arg_1, arg_2, (int16_t)arg_3);
    return 0;
}

/* 0x03984: Computes packed far address (seg:off) into map layer C (visitor/pathfinding). */
uint32_t screen_ptr_c(uint8_t arg_0, uint8_t arg_1) {
    uint16_t offset = (uint16_t)((int16_t)arg_1 * (int16_t)map_size_x);
    offset = (uint16_t)(offset + seg001_screen_c_base_offset + (uint16_t)arg_0);
    return ((uint32_t)seg001_screen_c_segment << 16) | (uint32_t)offset;
}

/* 0x0399C: Reads a visitor/pathfinding byte from map layer C at (x, y). */
static uint8_t seg001_screen_read_c(int16_t x, int16_t y) {
    return seg001_map_layer_c[y * (int16_t)map_size_x + x];
}

uint8_t screen_read_c(int16_t x, int16_t y) {
    return seg001_screen_read_c(x, y);
}

/* 0x039BA: Reads low nibble (bits 0-3) from map layer C at (x, y). */
static uint8_t seg001_screen_read_c_nibble(int16_t x, int16_t y) {
    return (uint8_t)(seg001_screen_read_c(x, y) & 0x0Fu);
}

uint8_t screen_read_c_nibble(uint8_t arg_0, uint8_t arg_1) {
    return seg001_screen_read_c_nibble((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x039CC: Replaces the low nibble of map layer C at (x, y) with value (preserving high nibble). */
void xor_visitor_nibble_lo(int16_t x, int16_t y, uint8_t value) {
    uint8_t *tile = &seg001_map_layer_c[y * (int16_t)map_size_x + x];
    uint8_t delta = (uint8_t)((*tile ^ value) & 0x0Fu);
    *tile ^= delta;
}

/* 0x039F0: Reads high nibble (bits 4-7) from map layer C; returns -1 if nibble is 0xF. */
static int8_t seg001_read_visitor_nibble_hi(int16_t x, int16_t y) {
    int16_t nibble = (int16_t)(seg001_screen_read_c(x, y) >> 4);
    if (nibble == 15) {
        return (int8_t)-1;
    }
    return (int8_t)nibble;
}

int8_t read_visitor_nibble_hi(uint8_t arg_0, uint8_t arg_1) {
    return seg001_read_visitor_nibble_hi((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03A18: Writes high nibble of map layer C at (x, y) to nation; triggers diplomacy
 * event if a European nation (< 4) discovers a native/foreign visitor tile. */
static void seg001_set_tile_visitor_nibble(int16_t x, int16_t y, int16_t nation) {
    uint8_t *tile;

    if (nation < 4 && seg001_get_european_at_tile(x, y) >= 0) {
        notify_tile_visitor(0x01CC, nation, x, y);
        notify_tile_event(5);
        seg001_tile_visitor_event_position(0xFFACu, 1u, 0x002Du, (int32_t)y, (int32_t)x);
    }

    tile = &seg001_map_layer_c[y * (int16_t)map_size_x + x];
    *tile = (uint8_t)((*tile & 0x0Fu) | ((uint8_t)nation << 4));
}

int16_t set_tile_visitor_nibble(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    seg001_set_tile_visitor_nibble((int16_t)arg_0, (int16_t)arg_1, (int16_t)(int8_t)arg_2);
    return 0;
}

/* 0x03A90: Returns visitor low nibble (continent/region ID) for in-bounds non-ocean tile, or -1. */
static int16_t seg001_find_colony_at_tile(int16_t x, int16_t y) {
    if (seg001_check_bounds_2d(x, y) != 0 && seg001_check_tile_is_ocean(x, y) == 0) {
        return (int16_t)seg001_screen_read_c_nibble(x, y);
    }
    return -1;
}

int16_t find_colony_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_find_colony_at_tile((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03AD0: Computes packed far address (seg:off) into map layer D (visibility/fog of war). */
uint32_t screen_ptr_d(uint8_t arg_0, uint8_t arg_1) {
    uint16_t offset = (uint16_t)((int16_t)arg_1 * (int16_t)map_size_x);
    offset = (uint16_t)(offset + seg001_screen_d_base_offset + (uint16_t)arg_0);
    return ((uint32_t)seg001_screen_d_segment << 16) | (uint32_t)offset;
}

/* 0x03AE8: Reads a visibility bitmask byte from map layer D at (x, y). */
uint8_t screen_read_d(uint8_t arg_0, uint8_t arg_1) {
    return seg001_map_layer_d[(int16_t)arg_1 * (int16_t)map_size_x + (int16_t)arg_0];
}

/* 0x03B04: Returns unit-presence owner index at (x, y) (layer B bit 0), or -1. */
static int16_t seg001_get_colony_owner_at_tile(int16_t x, int16_t y) {
    if (seg001_check_bounds_2d(x, y) == 0) {
        return -1;
    }
    if ((seg001_screen_read_b(x, y) & 0x01u) != 0) {
        return (int16_t)seg001_read_visitor_nibble_hi(x, y);
    }
    return -1;
}

int16_t get_colony_owner_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_colony_owner_at_tile((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03B48: Returns settlement owner index in [0..3] at (x, y) (layer B bit 1), or -1. */
static int16_t seg001_get_indian_nation_at_tile(int16_t x, int16_t y) {
    if ((seg001_screen_read_b(x, y) & 0x02u) != 0) {
        int16_t nation = (int16_t)seg001_read_visitor_nibble_hi(x, y);
        if (nation < 4) {
            return nation;
        }
    }
    return -1;
}

int16_t get_indian_nation_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_indian_nation_at_tile((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03B82: Returns visitor index in [4..14] at (x, y) (layer B bit 1), or -1 (legacy name). */
static int16_t seg001_get_european_at_tile(int16_t x, int16_t y) {
    if (seg001_check_bounds_2d(x, y) == 0) {
        return -1;
    }
    if ((seg001_screen_read_b(x, y) & 0x02u) != 0) {
        int16_t visitor = (int16_t)seg001_read_visitor_nibble_hi(x, y);
        if (visitor >= 4) {
            return visitor;
        }
    }
    return -1;
}

int16_t get_european_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_european_at_tile((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03BD4: Returns settlement/tribe visitor index at (x, y) (layer B bit 1), or -1. */
static int16_t seg001_get_tribe_at_tile(int16_t x, int16_t y) {
    if (seg001_check_bounds_2d(x, y) == 0) {
        return -1;
    }
    if ((seg001_screen_read_b(x, y) & 0x02u) != 0) {
        return (int16_t)seg001_read_visitor_nibble_hi(x, y);
    }
    return -1;
}

int16_t get_tribe_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_tribe_at_tile((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03C18: Returns settlement visitor or unit owner at (x, y), or -1. */
int16_t check_tile_has_tribe(uint8_t arg_0, uint8_t arg_1) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t owner = seg001_get_tribe_at_tile(x, y);
    if (owner < 0) {
        owner = seg001_get_colony_owner_at_tile(x, y);
    }
    return owner;
}

/* 0x03C3A: Returns valid diplomacy target nation (0..3) at (x, y) for nation, or -1. */
int16_t get_nation_diplomacy_target(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t nation = (int16_t)arg_2;
    int16_t visitor;

    if (seg001_check_bounds_2d(x, y) == 0) {
        return -1;
    }
    if ((seg001_screen_read_b(x, y) & 0x48u) == 0) {
        return -1;
    }
    visitor = (int16_t)seg001_read_visitor_nibble_hi(x, y);
    if (visitor < 0 || visitor >= 4 || visitor == nation) {
        return -1;
    }
    if ((seg001_colony_flag_low_table[nation * 316 + visitor] & 0x40u) != 0) {
        return visitor;
    }
    return -1;
}

/* 0x03CA0: Computes deterministic special resource type at tile (x, y), or RESOURCE_NONE (-1). */
int16_t get_tile_resource_type(uint8_t arg_0, uint8_t arg_1) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t terrain;
    int16_t terrain_class;
    int16_t local_pos;
    int16_t masked_hash;
    int16_t result;

    if (resource_seed == 0 || seg001_get_european_at_tile(x, y) >= 0) {
        return RESOURCE_NONE;
    }

    terrain = (int16_t)(seg001_screen_read_a(x, y) & 0x3Fu);
    terrain_class = (terrain >= 8 && terrain < 24) ? 1 : 0;

    local_pos = ((x & 3) << 2) + (y & 3);
    masked_hash = ((int16_t)((uint8_t)(((y >> 2) * 3) + (x >> 2) - terrain_class + resource_seed))) & 0x0F;
    if (masked_hash != local_pos && (masked_hash ^ 0x0A) != local_pos) {
        return RESOURCE_NONE;
    }

    result = terrain_resource_table[seg001_get_terrain_type_ex(x, y)];
    if (result == RESOURCE_TABLE_FALLBACK) {
        result = RESOURCE_ORE_SILVER;
    }
    if ((seg001_screen_read_b(x, y) & 0x04u) != 0) {
        if (result == RESOURCE_SILVER) {
            return RESOURCE_DEPLETED;
        }
        return RESOURCE_NONE;
    }
    return result;
}

/* 0x03D88: Returns 1 if tile (x, y) is a Lost City Rumor candidate, 0 otherwise. */
static int16_t seg001_check_tile_has_rumor(int16_t x, int16_t y) {
    int16_t terrain_type;
    int16_t hash;

    if (resource_seed == 0) {
        return 0;
    }
    terrain_type = seg001_get_terrain_type_ex(x, y);
    if (terrain_type == 24 || terrain_type == 25 || terrain_type == 26) {
        return 0;
    }
    if (seg001_read_visitor_nibble_hi(x, y) >= 0) {
        return 0;
    }

    hash = (((y >> 2) * 19 + (x >> 2) * 17 + resource_seed + 8) & 31) - ((x & 3) << 2);
    return (hash == (y & 3)) ? 1 : 0;
}

int16_t check_tile_has_rumor(uint8_t arg_0, uint8_t arg_1) {
    return seg001_check_tile_has_rumor((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03E04: Normalizes a 5-bit terrain/direction code according to terrain_display_mode. */
uint8_t normalize_direction_angle(uint8_t arg_0) {
    int16_t angle = (int16_t)(arg_0 & 0x1Fu);

    switch (terrain_display_mode) {
        case 2:
            if (angle >= 8 && angle < 24) {
                angle = (angle & 7) | 8;
            }
            break;
        case 3:
            if (angle < 24) {
                angle &= 7;
            }
            break;
        default:
            break;
    }
    return (uint8_t)angle;
}

/* 0x03E4E: Decodes packed terrain byte: bit 5 set -> 27 (bit 7 set) or 28 (bit 7 clear);
 * bit 5 clear -> low 5 bits (0..31). */
uint16_t decode_packed_byte(uint8_t arg_0) {
    if ((arg_0 & 0x20u) != 0) {
        return ((arg_0 & 0x80u) == 0) ? 28u : 27u;
    }
    return (uint16_t)(arg_0 & 0x1Fu);
}

/* 0x03E7A: Returns decoded terrain type at (x, y), or 25 (ocean) if out of bounds. */
static int16_t seg001_get_terrain_type_ex(int16_t x, int16_t y) {
    if (seg001_check_bounds_2d(x, y) != 0) {
        return (int16_t)decode_packed_byte(seg001_screen_read_a(x, y));
    }
    return 25;
}

int16_t get_terrain_type_ex(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_terrain_type_ex((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03EB4: Returns 1 if tile (x, y) is ocean (type 25 or 26), 0 otherwise. */
static int16_t seg001_check_tile_is_ocean(int16_t x, int16_t y) {
    int16_t terrain_type = (int16_t)(seg001_screen_read_a(x, y) & 0x1Fu);
    return (terrain_type == 25 || terrain_type == 26) ? 1 : 0;
}

int16_t check_tile_is_ocean(uint8_t arg_0, uint8_t arg_1) {
    return seg001_check_tile_is_ocean((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x03EE2: Returns 1 if base terrain type at (x, y) is in [8, 24) (forested), 0 otherwise. */
int16_t check_direction_in_range(int16_t x, int16_t y) {
    int16_t terrain_type = (int16_t)(seg001_screen_read_a(x, y) & 0x1Fu);
    return (terrain_type >= 8 && terrain_type < 24) ? 1 : 0;
}

/* ============================================================================
 * 34-38. Exploration & Fog-of-War Visibility (0x03F1A - 0x04271)
 * ============================================================================ */

/* 0x03F1A: Marks tile (col, row) explored for nation, updates visitor/unit visibility
 * flags, and reveals any colony located at that tile. */
void set_tile_flag_and_assign_unit(int16_t col, int16_t row, int16_t nation, int16_t flag) {
    int16_t unit;
    int16_t colony;

    seg001_map_layer_d[row * (int16_t)map_size_x + col] |= (uint8_t)(1u << (nation + 4));

    if (seg001_read_visitor_nibble_hi(col, row) < 0 &&
        seg001_check_tile_has_rumor(col, row) == 0) {
        seg001_set_tile_visitor_nibble(col, row, nation);
    }

    unit = seg001_find_or_report_unit_at_tile(col, row);
    if (unit >= 0 && (flag == 0 || (uint8_t)(Unit[unit].owner & 0x0Fu) < 4)) {
        seg001_set_chain_field1_hi(unit, nation);
    }

    colony = find_colony_at_coords_validated((uint8_t)col, (uint8_t)row);
    if (colony >= 0) {
        reveal_tile_inner_189B8((uint8_t)colony, (uint8_t)nation);
    }
}

/* 0x03FB6: Reveals an 11x11 area centered on Colony[colony_idx] for nation and
 * initializes cached population/fortification for any revealed colonies. */
int16_t set_colony_visibility_area(uint8_t arg_0, uint8_t arg_1) {
    int16_t colony_idx = (int16_t)arg_0;
    int16_t nation = (int16_t)arg_1;
    int16_t center_x = (int16_t)Colony[colony_idx].x;
    int16_t center_y = (int16_t)Colony[colony_idx].y;
    int16_t col;
    int16_t row;

    for (col = center_x - 5; col <= center_x + 5; ++col) {
        for (row = center_y - 5; row <= center_y + 5; ++row) {
            int16_t found;
            if (seg001_check_bounds_2d(col, row) == 0) {
                continue;
            }
            seg001_map_layer_d[row * (int16_t)map_size_x + col] |= (uint8_t)(1u << (nation + 4));
            found = find_colony_at_coords_validated((uint8_t)col, (uint8_t)row);
            if (found >= 0 && Colony[found].known_population[nation] == 0) {
                Colony[found].known_population[nation] = 1;
                Colony[found].known_fortification_level[nation] = 0;
            }
        }
    }
    return 0;
}

/* 0x04068: Reveals a (2*radius+1)x(2*radius+1) square around (center_col, center_row).
 * Extended tiles (distance > 1) require matching ocean/land domain and continent. */
void explore_tiles_around_unit(
    int16_t center_col,
    int16_t center_row,
    int16_t nation,
    int16_t center_is_ocean,
    int16_t radius
) {
    int16_t center_colony;
    int16_t row_delta;
    int16_t col_delta;

    if (seg001_check_bounds_2d(center_col, center_row) == 0 || nation >= 4) {
        return;
    }

    center_colony = seg001_find_colony_at_tile(center_col, center_row);
    for (row_delta = (int16_t)-radius; row_delta <= radius; ++row_delta) {
        int16_t tile_row = center_row + row_delta;
        int16_t abs_row = (row_delta > 0) ? row_delta : (int16_t)-row_delta;

        for (col_delta = (int16_t)-radius; col_delta <= radius; ++col_delta) {
            int16_t tile_col = center_col + col_delta;
            int16_t abs_col;
            int16_t is_extended;

            if (seg001_check_bounds_2d(tile_col, tile_row) == 0) {
                continue;
            }
            abs_col = (col_delta > 0) ? col_delta : (int16_t)-col_delta;
            is_extended = (abs_row > 1 || abs_col > 1) ? 1 : 0;

            if (is_extended != 0) {
                int16_t tile_ocean = seg001_check_tile_is_ocean(tile_col, tile_row);
                if (tile_ocean != center_is_ocean) {
                    continue;
                }
                if (tile_ocean == 0 &&
                    seg001_find_colony_at_tile(tile_col, tile_row) != center_colony) {
                    continue;
                }
            } else {
                /* Adjacent tile: check one-shot Pacific/ocean discovery event. */
                if (ocean_event_flag == 0 &&
                    nation < 4 &&
                    Player[nation].control == 0 &&
                    seg001_check_tile_is_ocean(tile_col, tile_row) != 0 &&
                    (seg001_screen_read_b(tile_col, tile_row) & 0x20u) != 0) {
                    ocean_event_flag = 1;
                    dispatch_flag_action(6);
                }
            }

            set_tile_flag_and_assign_unit(tile_col, tile_row, nation, is_extended);
        }
    }
}

/* 0x041C4: Reveals visibility around unit_idx with the given radius. */
static void seg001_explore_unit_visibility_impl(int16_t unit_idx, int16_t radius) {
    uint8_t type = Unit[unit_idx].type;
    int16_t is_ship = (type >= 13 && type <= 18) ? 1 : 0;
    explore_tiles_around_unit(
        (int16_t)Unit[unit_idx].x,
        (int16_t)Unit[unit_idx].y,
        (int16_t)(Unit[unit_idx].owner & 0x0Fu),
        is_ship,
        radius
    );
}

int16_t explore_unit_visibility(void) {
    seg001_explore_unit_visibility_impl(seg001_reg_ax, seg001_reg_dx);
    return 0;
}

/* 0x04208: Computes exploration radius for unit_idx (ships, Coronado/De Soto flag 7,
 * scout bonus) and reveals surrounding tiles. */
static void seg001_calc_unit_explore_and_reveal(int16_t unit_idx) {
    uint8_t type = Unit[unit_idx].type;
    int16_t radius = 1;

    if (type == 15 || type == 16 || type == 17) {
        radius = 2;
    }
    if (get_nation_bit_flag((uint8_t)(Unit[unit_idx].owner & 0x0Fu), 7) != 0) {
        if (type < 13 || type > 18) {
            radius = 2;
        }
    }
    if (type == 5) {
        ++radius;
    }
    seg001_explore_unit_visibility_impl(unit_idx, radius);
}

int16_t calc_unit_explore_and_reveal(uint8_t arg_0) {
    seg001_calc_unit_explore_and_reveal(seg001_decode_u8_unit(arg_0));
    return 0;
}

/* ============================================================================
 * 39-64. Unit Linked Lists, Movement, Evacuation, Creation, Deletion & Flags
 *        (0x04272 - 0x04C4B)
 * ============================================================================ */

/* 0x04272: Walks forward via next_unit_idx to find the chain tail. */
static int16_t seg001_find_unit_chain_tail_a(int16_t start_unit) {
    int16_t unit = start_unit;
    if (unit >= 0) {
        int16_t next = Unit[unit].next_unit_idx;
        while (next >= 0) {
            unit = next;
            next = Unit[unit].next_unit_idx;
        }
    }
    return unit;
}

int16_t find_unit_chain_tail_a(uint8_t arg_0) {
    return seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));
}

/* 0x04296: Walks backward via prev_unit_idx to find the chain head. */
static int16_t seg001_find_unit_chain_tail_b(int16_t start_unit) {
    int16_t unit = start_unit;
    if (unit >= 0) {
        int16_t prev = Unit[unit].prev_unit_idx;
        while (prev >= 0) {
            unit = prev;
            prev = Unit[unit].prev_unit_idx;
        }
    }
    return unit;
}

int16_t find_unit_chain_tail_b(uint8_t arg_0) {
    return seg001_find_unit_chain_tail_b(seg001_decode_u8_unit(arg_0));
}

/* 0x042BA: Returns prev_unit_idx of unit_idx, or unit_idx if negative. */
static int16_t seg001_get_unit_next_link(int16_t unit_idx) {
    if (unit_idx >= 0) {
        return Unit[unit_idx].prev_unit_idx;
    }
    return unit_idx;
}

int16_t get_unit_next_link(uint8_t arg_0) {
    return seg001_get_unit_next_link(seg001_decode_u8_unit(arg_0));
}

/* 0x042CC: Finds the tail unit at tile (x, y) by scanning the unit array;
 * reports a diagnostic dialog if the tile claims unit presence but none exists. */
static int16_t seg001_find_or_report_unit_at_tile(int16_t x, int16_t y) {
    int16_t result = -1;
    int16_t in_bounds = seg001_check_bounds_2d(x, y);
    int16_t i;

    if (in_bounds != 0 && seg001_get_colony_owner_at_tile(x, y) < 0) {
        return -1;
    }

    for (i = 0; i < (int16_t)unit_count && result < 0; ++i) {
        if (Unit[i].x == (uint8_t)x && Unit[i].y == (uint8_t)y) {
            result = i;
        }
    }

    result = seg001_find_unit_chain_tail_a(result);
    if (result < 0 && in_bounds != 0) {
        report_tile_coordinate(0, (int32_t)x);
        report_tile_coordinate(1, (int32_t)y);
        report_tile_owner_value(0, get_type_value_b_cached((uint8_t)seg001_get_colony_owner_at_tile(x, y)));
        ovl_23_thunk_0998(seg001_missing_unit_file, 0, seg001_missing_unit_section);
    }
    return result;
}

int16_t find_or_report_unit_at_tile(uint8_t arg_0, uint8_t arg_1) {
    return seg001_find_or_report_unit_at_tile((int16_t)(int8_t)arg_0, (int16_t)(int8_t)arg_1);
}

/* 0x0439E: Finds the Nth (0-based) unit in a tile chain walking from tail to head. */
int16_t find_nth_unit_in_chain(int16_t start_unit, int16_t target_index) {
    int16_t result = -1;
    int16_t counter = -1;
    int16_t unit = seg001_find_unit_chain_tail_a(start_unit);

    while (unit >= 0 && result < 0) {
        ++counter;
        if (counter == target_index) {
            result = unit;
        }
        unit = seg001_get_unit_next_link(unit);
    }
    return result;
}

/* 0x043D4: Counts successor units reachable via next_unit_idx (0 if tail, -1 if invalid). */
int16_t count_units_in_linked_list(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    int16_t count = -1;

    while (unit >= 0) {
        ++count;
        unit = Unit[unit].next_unit_idx;
    }
    return count;
}

/* 0x043F0: Finds the Nth (0-based) passenger/non-carrier unit (cargo_capacity == 0)
 * in a tile chain, walking from tail to head. */
int16_t find_nth_cargo_unit_in_chain(uint8_t arg_0, uint8_t arg_1) {
    int16_t start_unit = seg001_decode_u8_unit(arg_0);
    int16_t target_index = (int16_t)arg_1;
    int16_t counter = -1;
    int16_t result = -1;
    int16_t unit = seg001_find_unit_chain_tail_a(start_unit);

    while (unit >= 0 && result < 0) {
        if (UnitTypeProps[Unit[unit].type].cargo_capacity == 0) {
            ++counter;
            if (counter == target_index) {
                result = unit;
            }
        }
        unit = seg001_get_unit_next_link(unit);
    }
    return result;
}

/* 0x0444C: Counts all units in the tile chain containing chain_head. */
int16_t count_units_in_chain(int16_t chain_head) {
    int16_t count = 0;
    int16_t unit = seg001_find_unit_chain_tail_a(chain_head);

    while (unit >= 0) {
        ++count;
        unit = seg001_get_unit_next_link(unit);
    }
    return count;
}

/* 0x04474: Counts units of the requested unit_type in the chain containing chain_head. */
int16_t count_units_of_type_at_tile(int16_t chain_head, int16_t unit_type) {
    int16_t count = 0;
    int16_t unit = seg001_find_unit_chain_tail_a(chain_head);

    while (unit >= 0) {
        if (Unit[unit].type == (uint8_t)unit_type) {
            ++count;
        }
        unit = seg001_get_unit_next_link(unit);
    }
    return count;
}

/* 0x044AA: Splices unit_idx out of its tile's doubly-linked chain, clears map layer B
 * bit 0 if it was the last unit on that tile, and marks coordinates as (0xFF, 0xFF). */
static void seg001_unlink_unit_from_chain_impl(int16_t unit_idx) {
    int16_t had_neighbor = 0;
    int16_t next_idx = Unit[unit_idx].next_unit_idx;
    int16_t prev_idx = Unit[unit_idx].prev_unit_idx;

    if (next_idx >= 0) {
        Unit[next_idx].prev_unit_idx = prev_idx;
        had_neighbor = 1;
    }
    if (prev_idx >= 0) {
        Unit[prev_idx].next_unit_idx = next_idx;
        had_neighbor = 1;
    }
    if (had_neighbor == 0 && seg001_check_bounds_2d((int16_t)Unit[unit_idx].x, (int16_t)Unit[unit_idx].y) != 0) {
        seg001_set_map_layer_bit((int16_t)Unit[unit_idx].x, (int16_t)Unit[unit_idx].y, 0x01u, 0);
    }
    Unit[unit_idx].x = 0xFFu;
    Unit[unit_idx].y = 0xFFu;
}

int16_t unlink_unit_from_chain(void) {
    seg001_unlink_unit_from_chain_impl(seg001_reg_ax);
    return 0;
}

/* 0x0453A: Inserts unit_idx at the tail/top of the tile's chain at (x, y), updating
 * map presence and visitor ownership when placing the first unit on an in-bounds tile. */
static void seg001_link_unit_at_tile(int16_t unit_idx, int16_t x, int16_t y) {
    int16_t old_tail = seg001_find_or_report_unit_at_tile(x, y);

    Unit[unit_idx].x = (uint8_t)x;
    Unit[unit_idx].y = (uint8_t)y;
    Unit[unit_idx].next_unit_idx = -1;
    Unit[unit_idx].prev_unit_idx = old_tail;

    if (old_tail >= 0) {
        Unit[old_tail].next_unit_idx = unit_idx;
        return;
    }

    if (seg001_check_bounds_2d(x, y) == 0) {
        return;
    }

    seg001_set_map_layer_bit(x, y, 0x01u, 1);
    {
        uint8_t owner_nation = (uint8_t)(Unit[unit_idx].owner & 0x0Fu);
        if (owner_nation < 4 || seg001_check_tile_has_rumor(x, y) == 0) {
            seg001_set_tile_visitor_nibble(x, y, (int16_t)owner_nation);
        }
    }
}

int16_t link_unit_at_tile(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    seg001_link_unit_at_tile(seg001_decode_u8_unit(arg_0), (int16_t)(int8_t)arg_1, (int16_t)(int8_t)arg_2);
    return 0;
}

/* 0x045D2: Atomically unlinks unit_idx from its old tile and links it at (x, y). */
static void seg001_move_unit_to_tile(int16_t unit_idx, int16_t x, int16_t y) {
    seg001_unlink_unit_from_chain_impl(unit_idx);
    seg001_link_unit_at_tile(unit_idx, x, y);
}

int16_t move_unit_to_tile(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    seg001_move_unit_to_tile(seg001_decode_u8_unit(arg_0), (int16_t)(int8_t)arg_1, (int16_t)(int8_t)arg_2);
    return 0;
}

/* 0x045EE: Re-links unit_idx at its own stored (x, y) coordinates. */
int16_t place_unit_at_own_coords(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    seg001_move_unit_to_tile(unit, (int16_t)Unit[unit].x, (int16_t)Unit[unit].y);
    return 0;
}

/* 0x04610: Moves unit_idx to the bottom/head of its current tile chain (prev == -1). */
int16_t relink_unit_to_chain_head(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    uint8_t orig_x;
    uint8_t orig_y;
    int16_t ref_unit;
    int16_t head;

    if (Unit[unit].prev_unit_idx < 0) {
        return 0;
    }

    orig_x = Unit[unit].x;
    orig_y = Unit[unit].y;
    ref_unit = seg001_find_unit_chain_tail_a(unit);
    if (ref_unit == unit) {
        ref_unit = seg001_get_unit_next_link(unit);
    }

    seg001_unlink_unit_from_chain_impl(unit);
    head = seg001_find_unit_chain_tail_b(ref_unit);
    Unit[head].prev_unit_idx = unit;
    Unit[unit].next_unit_idx = head;
    Unit[unit].prev_unit_idx = -1;
    Unit[unit].x = orig_x;
    Unit[unit].y = orig_y;
    return 0;
}

/* 0x0467C: Moves every unit in chain_head's stack to tile (x, y), tail-to-head. */
static void seg001_move_and_continue_unit(int16_t chain_head, int16_t x, int16_t y) {
    int16_t unit = seg001_find_unit_chain_tail_a(chain_head);
    while (unit >= 0) {
        int16_t prev = seg001_get_unit_next_link(unit);
        seg001_move_unit_to_tile(unit, x, y);
        unit = prev;
    }
}

int16_t move_and_continue_unit(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    seg001_move_and_continue_unit(seg001_decode_u8_unit(arg_0), (int16_t)(int8_t)arg_1, (int16_t)(int8_t)arg_2);
    return 0;
}

/* 0x046AE: Swaps the linked-list positions of unit_a and unit_b in a tile chain. */
void swap_units_in_chain(int16_t unit_a, int16_t unit_b) {
    int16_t cursor = unit_b;

    while (cursor >= 0) {
        if (unit_a == cursor) {
            swap_word_ptrs(&unit_a, &unit_b);
            cursor = -1;
        }
        cursor = seg001_get_unit_next_link(cursor);
    }

    if (Unit[unit_a].prev_unit_idx == unit_b) {
        Unit[unit_a].prev_unit_idx = Unit[unit_b].prev_unit_idx;
        Unit[unit_b].next_unit_idx = Unit[unit_a].next_unit_idx;
        Unit[unit_b].prev_unit_idx = unit_a;
        Unit[unit_a].next_unit_idx = unit_b;
    } else {
        swap_word_ptrs(&Unit[unit_a].next_unit_idx, &Unit[unit_b].next_unit_idx);
        swap_word_ptrs(&Unit[unit_a].prev_unit_idx, &Unit[unit_b].prev_unit_idx);
    }
}

/* 0x04746: Sorts/promotes a tile's unit stack in priority order by temporarily moving
 * carriers, treasures, and priority classes 6..1 to limbo (-3, -3), then restoring them. */
int16_t evacuate_units_from_tile(int16_t start_unit, int16_t mode) {
    int16_t last_evacuated = -1;
    int16_t tile_x;
    int16_t tile_y;
    int16_t cursor;
    int16_t priority;

    if (start_unit < 0) {
        return 0;
    }

    tile_x = (int16_t)Unit[start_unit].x;
    tile_y = (int16_t)Unit[start_unit].y;

    /* Phase 1: Evacuate cargo-capable carriers (cargo_capacity != 0). */
    cursor = seg001_find_unit_chain_tail_a(start_unit);
    while (cursor >= 0) {
        int16_t prev = seg001_get_unit_next_link(cursor);
        if (UnitTypeProps[Unit[cursor].type].cargo_capacity != 0) {
            last_evacuated = cursor;
            seg001_move_unit_to_tile(cursor, -3, -3);
        }
        cursor = prev;
    }

    /* Phase 2: Evacuate treasure units (type 10). */
    cursor = seg001_find_or_report_unit_at_tile(tile_x, tile_y);
    while (cursor >= 0) {
        int16_t prev = seg001_get_unit_next_link(cursor);
        if (Unit[cursor].type == 10) {
            last_evacuated = cursor;
            seg001_move_unit_to_tile(cursor, -3, -3);
        }
        cursor = prev;
    }

    /* Phase 3: Evacuate remaining units by priority class 6 down to 1. */
    for (priority = 6; priority >= 1; --priority) {
        cursor = seg001_find_or_report_unit_at_tile(tile_x, tile_y);
        while (cursor >= 0) {
            int16_t prev = seg001_get_unit_next_link(cursor);
            uint8_t type = Unit[cursor].type;
            int16_t unit_class = (int16_t)seg001_unit_type_raw[type][4];

            if (mode != 0) {
                if (type == 4 || type == 5 || type == 7) {
                    unit_class = 2;
                }
                if (type == 11) {
                    unit_class = 3;
                }
            }

            if (unit_class == priority) {
                last_evacuated = cursor;
                seg001_move_unit_to_tile(cursor, -3, -3);
            }
            cursor = prev;
        }
    }

    /* Phase 4: Restore evacuated units from (-3, -3) back to (tile_x, tile_y). */
    if (last_evacuated >= 0) {
        cursor = seg001_find_unit_chain_tail_a(last_evacuated);
        while (cursor >= 0) {
            int16_t prev = seg001_get_unit_next_link(cursor);
            seg001_move_unit_to_tile(cursor, tile_x, tile_y);
            cursor = prev;
        }
    }
    return 0;
}

/* 0x048B4: Promotes unit_index's stack (mode 0) and returns the resulting chain tail. */
int16_t promote_stack_and_find_tail(int16_t unit_index) {
    evacuate_units_from_tile(unit_index, 0);
    return seg001_find_unit_chain_tail_a(unit_index);
}

/* 0x048CA: Returns unit movement allowance (move_budget + 3 for ships with Magellan flag 5). */
static uint8_t seg001_get_unit_defense_rating(int16_t unit_idx) {
    uint8_t type = Unit[unit_idx].type;
    uint8_t budget = UnitTypeProps[type].move_budget;

    if (get_nation_bit_flag((uint8_t)(Unit[unit_idx].owner & 0x0Fu), 5) != 0 &&
        type >= 13 && type <= 18) {
        budget = (uint8_t)(budget + 3u);
    }
    return budget;
}

uint8_t get_unit_defense_rating(uint8_t arg_0) {
    return seg001_get_unit_defense_rating(seg001_decode_u8_unit(arg_0));
}

/* 0x04924: Allocates, initializes, places, and reveals a new unit; returns unit index or -1. */
int16_t create_unit(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2, uint8_t arg_3) {
    uint8_t unit_type = arg_0;
    int16_t owner = (int16_t)arg_1;
    int16_t x = (int16_t)arg_2;
    int16_t y = (int16_t)arg_3;
    int16_t new_unit;
    int16_t colony_at_spawn;

    /* Native and AI nations cap at 292 total units; human European cap is 300 total / 200 own. */
    if (owner >= 4 || Player[owner].control != 0) {
        if ((int16_t)unit_count >= 292) {
            return -1;
        }
    }
    if ((int16_t)unit_count >= 300 ||
        (owner < 4 && seg001_nation_unit_counts[owner] > 200)) {
        if (owner < 4 && Player[owner].control == 0) {
            turn_overlay_dialog(seg001_unit_capacity_dialog_key);
        }
        return -1;
    }

    new_unit = (int16_t)unit_count;
    ++unit_count;

    Unit[new_unit].type = unit_type;
    Unit[new_unit].owner = (uint8_t)owner;
    Unit[new_unit].moves_spent = 0;
    Unit[new_unit].sprite = 0x58u;
    Unit[new_unit].flags = 0;
    Unit[new_unit].order = 0;
    Unit[new_unit].holds_occupied = 0;
    Unit[new_unit].aux_16 = 0;
    Unit[new_unit].cargo_hold_0 = 0;
    Unit[new_unit].cargo_hold_1 = 0;
    Unit[new_unit].cargo_hold_2 = 0xFFu;

    if (owner >= 4) {
        Unit[new_unit].native_turn_stamp = turn;
    }

    Unit[new_unit].colony_id = 0xFFu;
    colony_at_spawn = find_colony_at_coords_validated((uint8_t)x, (uint8_t)y);
    if (colony_at_spawn >= 0) {
        Unit[new_unit].colony_id = (uint8_t)colony_at_spawn;
    }

    if (UnitTypeProps[unit_type].cargo_capacity != 0) {
        Unit[new_unit].profession = 0;
        if (unit_type == 12) {
            Unit[new_unit].cargo_hold_4 = 0;
        }
    } else {
        Unit[new_unit].profession = PROF_FREE_COLONIST_ALT;
        if (unit_type == 7 || unit_type == 9) {
            Unit[new_unit].profession = PROF_VETERAN_SOLDIER;
        }
    }

    if (unit_type == 2) {
        Unit[new_unit].cargo_hold_5 = 100;
    }

    Unit[new_unit].next_unit_idx = -1;
    Unit[new_unit].prev_unit_idx = -1;
    Unit[new_unit].x = 0xFFu;
    Unit[new_unit].y = 0xFFu;

    seg001_link_unit_at_tile(new_unit, x, y);
    seg001_calc_unit_explore_and_reveal(new_unit);
    return new_unit;
}

/* 0x04A94: Unlinks unit_idx, updates nation/tribe bookkeeping, compacts the Unit array,
 * and adjusts all remaining next/prev chain links and active_unit. */
static void seg001_delete_unit_from_array(int16_t unit_idx) {
    int16_t owner;
    int16_t i;

    if (unit_idx < 0) {
        return;
    }

    owner = (int16_t)(Unit[unit_idx].owner & 0x0Fu);
    if (owner < 4) {
        if (seg001_nation_unit_counts[owner] != 0) {
            --seg001_nation_unit_counts[owner];
        }
    } else {
        int8_t home_tribe = (int8_t)Unit[unit_idx].colony_id;
        if (home_tribe >= 0) {
            Tribe[home_tribe].state |= 0x01u;
        }
    }

    seg001_unlink_unit_from_chain_impl(unit_idx);

    for (i = unit_idx; i < (int16_t)unit_count - 1; ++i) {
        Unit[i] = Unit[i + 1];
    }

    --unit_count;
    for (i = 0; i < (int16_t)unit_count; ++i) {
        if (Unit[i].next_unit_idx > unit_idx) {
            --Unit[i].next_unit_idx;
        }
        if (Unit[i].prev_unit_idx > unit_idx) {
            --Unit[i].prev_unit_idx;
        }
    }

    if (active_unit != 0 && unit_idx <= active_unit) {
        --active_unit;
    }
}

int16_t delete_unit_from_array(uint8_t arg_0) {
    seg001_delete_unit_from_array(seg001_decode_u8_unit(arg_0));
    return 0;
}

/* 0x04B5A: Re-links unit_idx at its current tile, updates fog of war, refreshes a 7x7
 * map region if the viewport did not scroll, and selects it as active_unit. */
int16_t recall_unit_to_tile(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);

    if (unit >= 0) {
        int16_t saved_x = (int16_t)Unit[unit].x;
        int16_t saved_y = (int16_t)Unit[unit].y;

        seg001_move_unit_to_tile(unit, saved_x, saved_y);
        seg001_calc_unit_explore_and_reveal(unit);
        if (check_viewport_scroll((uint8_t)saved_x, (uint8_t)saved_y, (uint8_t)saved_x, (uint8_t)saved_y, 0) == 0) {
            ovl_21_thunk_09BA((int16_t)(saved_x - 3), (int16_t)(saved_y - 3), 7, 7, 1);
        }
    }
    active_unit = unit;
    return 0;
}

/* 0x04BC4: Clears high visibility nibble (bits 4-7) of Unit[unit_index].owner. */
void clear_unit_field1_hi(int16_t unit_index) {
    if (unit_index >= 0) {
        Unit[unit_index].owner &= 0x0Fu;
    }
}

/* 0x04BD8: Clears high visibility nibble on every unit in chain_head's tile chain. */
int16_t clear_chain_field1_hi(uint8_t arg_0) {
    int16_t unit = seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));
    while (unit >= 0) {
        clear_unit_field1_hi(unit);
        unit = seg001_get_unit_next_link(unit);
    }
    return 0;
}

/* 0x04C02: Sets bit (0x10 << shift_count) in Unit[unit_idx].owner. */
static void seg001_set_unit_field1_hi(int16_t unit_idx, int16_t shift_count) {
    if (unit_idx >= 0) {
        Unit[unit_idx].owner |= (uint8_t)(0x10u << shift_count);
    }
}

int16_t set_unit_field1_hi(uint8_t arg_0, uint8_t arg_1) {
    seg001_set_unit_field1_hi(seg001_decode_u8_unit(arg_0), (int16_t)arg_1);
    return 0;
}

/* 0x04C1C: Sets bit (0x10 << shift_count) on every unit in chain_head's tile chain. */
static void seg001_set_chain_field1_hi(int16_t chain_head, int16_t shift_count) {
    int16_t unit = seg001_find_unit_chain_tail_a(chain_head);
    while (unit >= 0) {
        seg001_set_unit_field1_hi(unit, shift_count);
        unit = seg001_get_unit_next_link(unit);
    }
}

void set_chain_field1_hi(uint8_t arg_0, uint8_t arg_1) {
    seg001_set_chain_field1_hi(seg001_decode_u8_unit(arg_0), (int16_t)arg_1);
}

/* ============================================================================
 * 65-86. Adjacency Queries, Chain Capabilities, Boarding & Unit Predicates
 *        (0x04C4C - 0x0559F)
 * ============================================================================ */

/* 0x04C4C: Scans 8 adjacent tiles for a foreign settlement or unit matching terrain
 * domain; stores the owner in adjacent_owner and returns 1 if found, 0 otherwise. */
int16_t find_adjacent_colony_owner(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t nation = (int16_t)arg_2;
    int16_t base_ocean = seg001_check_tile_is_ocean(x, y);
    int16_t base_has_tribe = (seg001_get_tribe_at_tile(x, y) >= 0) ? 1 : 0;
    int16_t idx;

    adjacent_owner = -1;
    for (idx = 0; idx < 8 && adjacent_owner < 0; ++idx) {
        int16_t adj_x = x + (int16_t)x_offsets[idx];
        int16_t adj_y = y + (int16_t)y_offsets[idx];
        int16_t neighbor_ocean = (base_has_tribe != 0) ? base_ocean : seg001_check_tile_is_ocean(adj_x, adj_y);
        int16_t neighbor_owner = seg001_get_tribe_at_tile(adj_x, adj_y);

        if (neighbor_owner >= 0) {
            base_ocean = neighbor_ocean;
        } else {
            neighbor_owner = seg001_get_colony_owner_at_tile(adj_x, adj_y);
        }

        if (neighbor_owner >= 0 && neighbor_owner != nation && neighbor_ocean == base_ocean) {
            adjacent_owner = neighbor_owner;
        }
    }
    return (adjacent_owner >= 0) ? 1 : 0;
}

/* 0x04D20: Finds first adjacent foreign unit owner (legacy tribe name); writes adjacent_owner. */
int16_t find_adjacent_tribe(int16_t x, int16_t y, int16_t nation) {
    int16_t idx;

    adjacent_owner = -1;
    for (idx = 0; idx < 8 && adjacent_owner < 0; ++idx) {
        int16_t neighbor = seg001_get_colony_owner_at_tile(
            (int16_t)(x + x_offsets[idx]),
            (int16_t)(y + y_offsets[idx])
        );
        if (neighbor >= 0 && neighbor != nation) {
            adjacent_owner = neighbor;
        }
    }
    return (adjacent_owner >= 0) ? 1 : 0;
}

/* 0x04D78: Scans 8 adjacent tiles for a foreign unit or settlement matching center
 * ocean/land domain; later settlement match on same neighbor overrides unit match. */
int16_t find_adjacent_nation(int16_t x, int16_t y, int16_t nation) {
    int16_t base_ocean = seg001_check_tile_is_ocean(x, y);
    int16_t idx;

    adjacent_owner = -1;
    for (idx = 0; idx < 8 && adjacent_owner < 0; ++idx) {
        int16_t adj_x = (int16_t)(x + x_offsets[idx]);
        int16_t adj_y = (int16_t)(y + y_offsets[idx]);
        int16_t owner = seg001_get_colony_owner_at_tile(adj_x, adj_y);
        int16_t tribe_owner;

        if (owner >= 0 && owner != nation && seg001_check_tile_is_ocean(adj_x, adj_y) == base_ocean) {
            adjacent_owner = owner;
        }
        tribe_owner = seg001_get_tribe_at_tile(adj_x, adj_y);
        if (tribe_owner >= 0 && tribe_owner != nation && seg001_check_tile_is_ocean(adj_x, adj_y) == base_ocean) {
            adjacent_owner = tribe_owner;
        }
    }
    return (adjacent_owner >= 0) ? 1 : 0;
}

/* 0x04E3E: Returns 0 if (x, y) has a settlement; otherwise checks find_adjacent_nation. */
int16_t check_entity_at_or_adjacent(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t nation = (int16_t)arg_2;

    if (seg001_get_tribe_at_tile(x, y) < 0) {
        return find_adjacent_nation(x, y, nation);
    }
    return 0;
}

/* 0x04E6E: Returns 1 if any of the 8 neighbors of (x, y) has unit owner or colony == nation. */
static int16_t seg001_check_nation_adjacent_to_tile(int16_t x, int16_t y, int16_t nation) {
    int16_t idx;

    if (seg001_check_bounds_2d(x, y) == 0) {
        return 0;
    }
    for (idx = 0; idx < 8; ++idx) {
        int16_t adj_x = (int16_t)(x + x_offsets[idx]);
        int16_t adj_y = (int16_t)(y + y_offsets[idx]);
        if (seg001_get_colony_owner_at_tile(adj_x, adj_y) == nation ||
            seg001_get_indian_nation_at_tile(adj_x, adj_y) == nation) {
            return 1;
        }
    }
    return 0;
}

int16_t check_nation_adjacent_to_tile(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    return seg001_check_nation_adjacent_to_tile((int16_t)arg_0, (int16_t)arg_1, (int16_t)arg_2);
}

/* 0x04EE2: ORs flag_mask into Unit[u].owner walking backward from unit_idx. */
int16_t set_chain_flag_bits(uint8_t arg_0, uint8_t arg_1) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    while (unit >= 0) {
        Unit[unit].owner |= arg_1;
        unit = seg001_get_unit_next_link(unit);
    }
    return 0;
}

/* 0x04F0A: Computes 4-nation visibility bitmask (bits 4..7) for tile (x, y). */
int16_t get_tile_visibility_flags(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t visitor_mode = (int16_t)arg_2;
    uint16_t flags = 0;
    int16_t nation;

    if (visitor_mode < 4) {
        uint8_t shift = (uint8_t)((uint8_t)seg001_read_visitor_nibble_hi(x, y) & 31u);
        flags = (uint16_t)((uint32_t)16u << shift);
    }
    for (nation = 0; nation < 4; ++nation) {
        if (seg001_check_nation_adjacent_to_tile(x, y, nation) != 0) {
            flags |= (uint16_t)((uint32_t)16u << (nation & 31));
        }
    }
    return (int16_t)flags;
}

/* 0x04F56: Marks high-nibble chain visibility flags for every European nation adjacent to unit. */
int16_t mark_unit_chain_for_directions(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    int16_t nation;

    for (nation = 0; nation < 4; ++nation) {
        if (seg001_check_nation_adjacent_to_tile((int16_t)Unit[unit].x, (int16_t)Unit[unit].y, nation) != 0) {
            seg001_set_chain_field1_hi(unit, nation);
        }
    }
    return 0;
}

/* 0x04F8E: Sets low nibble (nation index) of Unit[unit_idx].owner, preserving high nibble. */
int16_t set_unit_field1_lo(uint8_t arg_0, uint8_t arg_1) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    uint8_t delta = (uint8_t)((Unit[unit].owner ^ arg_1) & 0x0Fu);
    Unit[unit].owner ^= delta;
    return 0;
}

/* 0x04FA8: Walks a unit's tile chain tail-to-head and accumulates a query-specific metric. */
int16_t get_unit_type_capability(uint8_t arg_0, enum UnitChainQuery query) {
    int16_t unit = seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));
    int16_t accumulated = 0;

    while (unit >= 0) {
        uint8_t type = Unit[unit].type;

        switch (query) {
            case CHAIN_QUERY_SUM_CONSTRUCTION_BASE:
                accumulated = (int16_t)(accumulated + (int16_t)UnitTypeProps[type].construction_hammer_base);
                break;

            case CHAIN_QUERY_COUNT_ALL:
                ++accumulated;
                break;

            case CHAIN_QUERY_COUNT_TYPE_2:
                if (type == 2) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_COUNT_COMBAT_CLASS:
                if (type == 1 || type == 4) {
                    ++accumulated;
                }
                if (type == 6 || type == 7 || type == 8 || type == 9) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_COUNT_TYPE_5:
                if (type == 5) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_VETERAN_WEIGHTED_COUNT:
                if (type == 1 || type == 4 || Unit[unit].profession == PROF_VETERAN_SOLDIER) {
                    ++accumulated;
                }
                if (type == 6 || type == 7 || type == 8 || type == 9) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_NONSHIP_ATTACK_COUNT:
                if ((type < 13 || type > 18) && UnitTypeProps[type].combat_attack_base > 1) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_TERRAIN_MATCHED_FIREPOWER: {
                int16_t is_ship = (type >= 13 && type <= 18) ? 1 : 0;
                if (seg001_check_tile_is_ocean((int16_t)Unit[unit].x, (int16_t)Unit[unit].y) == is_ship) {
                    accumulated = (int16_t)(accumulated + seg001_calc_unit_firepower(unit, 1));
                }
                break;
            }

            case CHAIN_QUERY_COUNT_TYPE_11:
                if (type == 11) {
                    ++accumulated;
                }
                break;

            case CHAIN_QUERY_SUM_SHIP_CARGO:
                if (type >= 13 && type <= 18) {
                    accumulated = (int16_t)(accumulated + (int16_t)UnitTypeProps[type].cargo_capacity);
                }
                break;

            case CHAIN_QUERY_MAX_ACTIVE_SHIP_CARGO:
                if (type >= 13 && type <= 18 &&
                    ((Unit[unit].flags & 0x80u) == 0 || type == 11)) {
                    int16_t cap = (int16_t)UnitTypeProps[type].cargo_capacity;
                    if (cap > accumulated) {
                        accumulated = cap;
                    }
                }
                break;

            case CHAIN_QUERY_UNUSED_1:
            case CHAIN_QUERY_UNUSED_7:
            case CHAIN_QUERY_UNUSED_8:
            case CHAIN_QUERY_UNUSED_9:
            default:
                break;
        }

        unit = seg001_get_unit_next_link(unit);
    }

    return accumulated;
}

/* 0x0517E: Returns continent/region ID at Unit[unit_idx]'s coordinates. */
int16_t get_unit_terrain_region(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    return seg001_find_colony_at_tile((int16_t)Unit[unit].x, (int16_t)Unit[unit].y);
}

/* 0x051A0: Deletes every unit in chain_head's tile chain (adjusting saved links on compaction). */
int16_t remove_all_units_in_chain(uint8_t arg_0) {
    int16_t unit = seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));

    while (unit >= 0) {
        int16_t prev = seg001_get_unit_next_link(unit);
        seg001_delete_unit_from_array(unit);
        if (unit < prev) {
            --prev;
        }
        unit = prev;
    }
    return 0;
}

/* 0x051D4: Returns low nibble (bits 0-3) of Unit[unit_idx].profession. */
int16_t get_unit_field15_lo(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    return (int16_t)(Unit[unit].profession & 0x0Fu);
}

/* 0x051E4: Sets low nibble (bits 0-3) of Unit[unit_idx].profession, preserving high nibble. */
int16_t set_unit_field15_lo(uint8_t arg_0, uint8_t arg_1) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    uint8_t delta = (uint8_t)((Unit[unit].profession ^ arg_1) & 0x0Fu);
    Unit[unit].profession ^= delta;
    return 0;
}

/* 0x051FE: Returns sign-extended high nibble (bits 4-7) of Unit[unit_idx].profession. */
int16_t get_unit_field15_hi(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    return (int16_t)((int8_t)Unit[unit].profession >> 4);
}

/* 0x05210: Sets high nibble (bits 4-7) of Unit[unit_idx].profession, preserving low nibble. */
int16_t set_unit_field15_hi(uint8_t arg_0, uint8_t arg_1) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    Unit[unit].profession = (uint8_t)((Unit[unit].profession & 0x0Fu) | (arg_1 << 4));
    return 0;
}

/* 0x05230: Returns 1 if Unit[unit_idx].type is 4, 5, 21, or 22; 0 otherwise. */
int16_t unit_type_check_a(uint8_t arg_0) {
    uint8_t type = Unit[seg001_decode_u8_unit(arg_0)].type;
    return (type == 4 || type == 5 || type == 21 || type == 22) ? 1 : 0;
}

/* 0x0525C: Returns 1 if Unit[unit_idx].type is 1, 4, 11, 20, or 22; 0 otherwise. */
int16_t unit_type_check_b(uint8_t arg_0) {
    uint8_t type = Unit[seg001_decode_u8_unit(arg_0)].type;
    return (type == 1 || type == 4 || type == 11 || type == 20 || type == 22) ? 1 : 0;
}

/* 0x0528C: Promotes stack, repeatedly finds ships (types 13..18) and runs boarding/staging
 * via disband_excess_sea_units, then restores the staged chain back to the tile. */
int16_t assign_and_select_best_unit(int16_t chain_head) {
    int16_t selected_ship = -1;
    int16_t tail;
    int16_t tile_x;
    int16_t tile_y;
    int16_t found_ship;
    int16_t remaining_head;

    /* NOTE (Original 1994 VICEROY.EXE OOB bug at 0x0528C / 0x053BD):
     * disband_excess_sea_units() calls assign_and_select_best_unit(tile_head)
     * without checking tile_head >= 0 when a solo trade-route ship departs an
     * otherwise empty ocean tile. In DOS, tail == -1 read Unit[-1].x/.y at
     * DS:0x3128..0x3129 (28 bytes before Unit[0])! Guard against OOB under ASan. */
    if (chain_head < 0) {
        return -1;
    }
    evacuate_units_from_tile(chain_head, 0);
    tail = seg001_find_unit_chain_tail_a(chain_head);
    if (tail < 0) {
        return -1;
    }
    tile_x = (int16_t)Unit[tail].x;
    tile_y = (int16_t)Unit[tail].y;

    do {
        int16_t cursor = seg001_find_or_report_unit_at_tile(tile_x, tile_y);
        found_ship = 0;
        while (cursor >= 0 && found_ship == 0) {
            uint8_t type = Unit[cursor].type;
            if (type >= 13 && type <= 18) {
                selected_ship = cursor;
                seg001_disband_excess_sea_units(selected_ship);
                found_ship = 1;
            }
            cursor = seg001_get_unit_next_link(cursor);
        }
    } while (found_ship != 0);

    remaining_head = seg001_find_or_report_unit_at_tile(tile_x, tile_y);
    seg001_move_and_continue_unit(selected_ship, tile_x, tile_y);
    return remaining_head;
}

/* 0x0532E: Stages a ship and eligible passengers at its tile to off-map coordinates (-2, -2)
 * up to the ship's remaining cargo hold capacity (legacy name disband_excess_sea_units). */
static void seg001_disband_excess_sea_units(int16_t unit_idx) {
    int16_t available_capacity = 0;
    int16_t saved_guard = seg001_sea_unit_processing_guard;
    int16_t check_capacity_flag = 1;
    int16_t chain_cursor;

    seg001_sea_unit_processing_guard = 1;

    if (saved_guard == 0) {
        evacuate_units_from_tile(unit_idx, 0);
        if (Unit[unit_idx].order == 2) {
            uint8_t europe_dist = (uint8_t)((Unit[unit_idx].owner & 0x0Fu) - Unit[unit_idx].x);
            check_capacity_flag = 0;
            if (europe_dist != 20 &&
                seg001_get_tribe_at_tile((int16_t)Unit[unit_idx].x, (int16_t)Unit[unit_idx].y) < 0) {
                int16_t saved_x = (int16_t)Unit[unit_idx].x;
                int16_t saved_y = (int16_t)Unit[unit_idx].y;
                int16_t tile_head;
                int16_t tile_unit;

                seg001_move_unit_to_tile(unit_idx, -4, -4);
                tile_head = seg001_find_or_report_unit_at_tile(saved_x, saved_y);
                tile_unit = assign_and_select_best_unit(tile_head);
                seg001_move_unit_to_tile(unit_idx, saved_x, saved_y);
                if (tile_unit >= 0) {
                    check_capacity_flag = 1;
                }
            }
        }
    }

    if (check_capacity_flag != 0) {
        available_capacity = (int16_t)UnitTypeProps[Unit[unit_idx].type].cargo_capacity -
                             (int16_t)Unit[unit_idx].holds_occupied;
    }

    chain_cursor = seg001_find_unit_chain_tail_a(unit_idx);
    if (chain_cursor == unit_idx) {
        chain_cursor = seg001_get_unit_next_link(chain_cursor);
    }
    seg001_move_unit_to_tile(unit_idx, -2, -2);

    while (chain_cursor >= 0) {
        int16_t prev_unit = seg001_get_unit_next_link(chain_cursor);
        int16_t should_board = (Unit[chain_cursor].order == 1) ? 1 : 0;
        int16_t check_ocean = (should_board == 0) ? 1 : 0;
        int16_t cargo_weight;

        if (should_board == 0 && (int8_t)Unit[chain_cursor].x < 0) {
            uint8_t europe_dist = (uint8_t)((Unit[chain_cursor].owner & 0x0Fu) - Unit[chain_cursor].x);
            check_ocean = 0;
            if (europe_dist != 20 || Unit[chain_cursor].order == 1) {
                should_board = 1;
            }
        }
        if (check_ocean != 0 &&
            seg001_check_tile_is_ocean((int16_t)Unit[chain_cursor].x, (int16_t)Unit[chain_cursor].y) != 0) {
            should_board = 1;
        }

        cargo_weight = (int16_t)seg001_unit_type_raw[Unit[chain_cursor].type][4];
        if (cargo_weight <= available_capacity && should_board != 0) {
            available_capacity = (int16_t)(available_capacity - cargo_weight);
            Unit[chain_cursor].order = 1;
            seg001_move_unit_to_tile(chain_cursor, -2, -2);
        }

        chain_cursor = prev_unit;
    }

    seg001_sea_unit_processing_guard = saved_guard;
}

int16_t disband_excess_sea_units(uint8_t arg_0) {
    seg001_disband_excess_sea_units(seg001_decode_u8_unit(arg_0));
    return 0;
}

/* 0x054F4: Returns 1 if any unit in chain_head's chain is a ship (type 13..18), 0 otherwise. */
int16_t chain_has_native_unit(uint8_t arg_0) {
    int16_t unit = seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));

    while (unit >= 0) {
        uint8_t type = Unit[unit].type;
        if (type >= 13 && type <= 18) {
            return 1;
        }
        unit = seg001_get_unit_next_link(unit);
    }
    return 0;
}

/* 0x05536: Sets Unit[u].order to order_value for every unit in chain_head's chain. */
int16_t set_chain_movement_status(uint8_t arg_0, uint8_t arg_1) {
    int16_t unit = seg001_find_unit_chain_tail_a(seg001_decode_u8_unit(arg_0));
    while (unit >= 0) {
        Unit[unit].order = arg_1;
        unit = seg001_get_unit_next_link(unit);
    }
    return 0;
}

/* 0x05566: For ship types 13..18, runs disband_excess_sea_units; otherwise detaches to (-2, -2). */
int16_t assign_or_detach_unit(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    if (unit < 0) {
        return 0;
    }
    if (Unit[unit].type >= 13 && Unit[unit].type <= 18) {
        seg001_disband_excess_sea_units(unit);
    } else {
        seg001_move_unit_to_tile(unit, -2, -2);
    }
    return 0;
}

/* ============================================================================
 * 87-96. Unit Action Eligibility, Firepower, and AI Combat Scoring
 *        (0x055A0 - 0x05B33)
 * ============================================================================ */

/* 0x055A0: Returns 1 if unit_idx is in bounds, belongs to active_nation, is not on
 * sentry/patrol (order 1 or 6), is not a non-artillery cargo item, and has moves left. */
static int16_t seg001_check_unit_can_be_damaged_impl(int16_t unit_idx) {
    if (unit_idx < 0 || unit_idx >= (int16_t)unit_count) {
        return 0;
    }
    if (seg001_check_bounds_2d((int16_t)Unit[unit_idx].x, (int16_t)Unit[unit_idx].y) == 0) {
        return 0;
    }
    if ((uint8_t)(Unit[unit_idx].owner & 0x0Fu) != active_nation) {
        return 0;
    }
    if (Unit[unit_idx].order == 1 || Unit[unit_idx].order == 6) {
        return 0;
    }
    if ((Unit[unit_idx].flags & 0x80u) != 0 && Unit[unit_idx].type != 11) {
        return 0;
    }
    if (Unit[unit_idx].moves_spent >= seg001_get_unit_defense_rating(unit_idx)) {
        return 0;
    }
    return 1;
}

int16_t check_unit_can_be_damaged(void) {
    return seg001_check_unit_can_be_damaged_impl(seg001_reg_ax);
}

/* 0x05620: Returns 1 if unit_idx is placed (x >= 0), belongs to active_nation, is not
 * a non-artillery loaded cargo item, and has remaining movement budget. */
static int16_t seg001_check_unit_is_vulnerable_impl(int16_t unit_idx) {
    if (unit_idx < 0 || unit_idx >= (int16_t)unit_count) {
        return 0;
    }
    if ((int8_t)Unit[unit_idx].x < 0) {
        return 0;
    }
    if ((uint8_t)(Unit[unit_idx].owner & 0x0Fu) != active_nation) {
        return 0;
    }
    if ((Unit[unit_idx].flags & 0x80u) != 0 && Unit[unit_idx].type != 11) {
        return 0;
    }
    if (Unit[unit_idx].moves_spent >= seg001_get_unit_defense_rating(unit_idx)) {
        return 0;
    }
    return 1;
}

int16_t check_unit_is_vulnerable(void) {
    return seg001_check_unit_is_vulnerable_impl(seg001_reg_ax);
}

/* 0x05680: Returns 1 if unit_idx is ready for turn action (in bounds or sailing to
 * Europe with order == 2 and (owner - x) == 20, active_nation, active order, moves left). */
static int16_t seg001_check_unit_is_attackable_impl(int16_t unit_idx) {
    if (unit_idx < 0 || unit_idx >= (int16_t)unit_count) {
        return 0;
    }
    if (seg001_check_bounds_2d((int16_t)Unit[unit_idx].x, (int16_t)Unit[unit_idx].y) == 0) {
        uint8_t europe_dist = (uint8_t)((Unit[unit_idx].owner & 0x0Fu) - Unit[unit_idx].x);
        if (Unit[unit_idx].order != 2 || europe_dist != 20) {
            return 0;
        }
    }
    if ((uint8_t)(Unit[unit_idx].owner & 0x0Fu) != active_nation) {
        return 0;
    }
    if (Unit[unit_idx].order == 1 || Unit[unit_idx].order == 6) {
        return 0;
    }
    if ((Unit[unit_idx].flags & 0x80u) != 0 && Unit[unit_idx].type != 11) {
        return 0;
    }
    if (Unit[unit_idx].moves_spent >= seg001_get_unit_defense_rating(unit_idx)) {
        return 0;
    }
    return 1;
}

int16_t check_unit_is_attackable(void) {
    return seg001_check_unit_is_attackable_impl(seg001_reg_ax);
}

/* 0x05710: Scans Unit array circularly after `after` for the next actionable unit
 * (check_unit_is_attackable != 0), returning its index or -1 if none. */
int16_t find_next_visible_unit(uint8_t arg_0) {
    int16_t candidate = seg001_decode_u8_unit(arg_0);
    int16_t last;
    int16_t unit;

    if (candidate < 0 || candidate >= (int16_t)unit_count) {
        if (unit_count == 0) {
            return -1;
        }
        candidate = -1;
        last = (int16_t)unit_count - 1;
    } else {
        last = candidate;
    }

    unit = candidate;
    for (;;) {
        ++unit;
        if (unit >= (int16_t)unit_count) {
            unit = 0;
        }
        if (seg001_check_unit_is_attackable_impl(unit) != 0) {
            return unit;
        }
        if (unit == last) {
            return -1;
        }
    }
}

/* 0x05764: Finds the unit belonging to `nation` (excluding `excluded_unit`) closest to
 * (tile_x, tile_y); stores its distance in seg001_nearest_unit_distance. */
static int16_t seg001_find_nearest_unit_of_nation_impl(
    int16_t nation,
    int16_t excluded_unit,
    int16_t tile_x,
    int16_t tile_y
) {
    int16_t best_unit = -1;
    int16_t best_distance = 9999;
    int16_t i;

    for (i = 0; i < (int16_t)unit_count; ++i) {
        int16_t distance;
        if ((uint8_t)(Unit[i].owner & 0x0Fu) != (uint8_t)nation) {
            continue;
        }
        if (i == excluded_unit) {
            continue;
        }
        distance = seg001_calc_tile_distance(
            (int16_t)(tile_x - (int16_t)Unit[i].x),
            (int16_t)(tile_y - (int16_t)Unit[i].y)
        );
        if (distance <= best_distance) {
            best_unit = i;
            best_distance = distance;
        }
    }

    seg001_nearest_unit_distance = best_distance;
    return best_unit;
}

int16_t find_nearest_unit_of_nation(void) {
    return seg001_find_nearest_unit_of_nation_impl(
        seg001_reg_ax,
        seg001_reg_dx,
        seg001_reg_bx,
        seg001_reg_cx
    );
}

/* 0x057CE: Exhausts Unit[unit_idx]'s movement by copying its movement budget into moves_spent. */
int16_t update_unit_field_02(uint8_t arg_0) {
    int16_t unit = seg001_decode_u8_unit(arg_0);
    Unit[unit].moves_spent = seg001_get_unit_defense_rating(unit);
    return 0;
}

/* 0x057E8: Counts how many of the current colony's fortification flags (bits 0, 1, 2) are set
 * (legacy routine name count_active_european_powers). */
int16_t count_active_european_powers(void) {
    int16_t count = 0;

    if (get_colony_flag_bit_cur(0) != 0) {
        count = 1;
    }
    if (get_colony_flag_bit_cur(1) != 0) {
        ++count;
    }
    if (get_colony_flag_bit_cur(2) != 0) {
        ++count;
    }
    return count;
}

/* 0x0582A: Computes effective firepower (8x scaled) for unit_idx (attack_mode: 0=defend, 1=attack),
 * recording combat modifier flags in seg001_firepower_side_flags and base strength in
 * seg001_firepower_base_by_side. */
static int16_t seg001_calc_unit_firepower(int16_t unit_idx, int16_t attack_mode) {
    int16_t combat_side = (attack_mode == 0) ? 1 : 0;
    uint8_t type = Unit[unit_idx].type;
    int16_t base_strength;
    int16_t firepower;

    if (attack_mode != 0) {
        seg001_firepower_side_flags[combat_side].low_flags |= 0x01u;
        base_strength = (int16_t)UnitTypeProps[type].combat_attack_base;
    } else {
        base_strength = (int16_t)UnitTypeProps[type].combat_defense_base;
    }

    /* Damaged artillery penalty. */
    if (type == 11 && (Unit[unit_idx].flags & 0x80u) != 0) {
        base_strength = (int16_t)(base_strength - 2);
    }

    seg001_firepower_base_by_side[combat_side] = base_strength;
    firepower = (int16_t)(base_strength << 3);

    /* Veteran soldier/dragoon +50% bonus. */
    if ((type == 1 || type == 4) && Unit[unit_idx].profession == PROF_VETERAN_SOLDIER) {
        firepower = (int16_t)(firepower + (firepower >> 1));
        seg001_firepower_side_flags[combat_side].low_flags |= 0x02u;
    }

    /* Francis Drake (flag 13) +50% bonus for privateers. */
    if (type == 16 && get_nation_bit_flag((uint8_t)(Unit[unit_idx].owner & 0x0Fu), 13) != 0) {
        firepower = (int16_t)(firepower + (firepower >> 1));
        seg001_firepower_side_flags[combat_side].high_flags |= 0x40u;
    }

    /* Ship damage penalty (holds_occupied carries accumulated ship damage). */
    if (type >= 13 && type <= 18) {
        uint8_t damage = Unit[unit_idx].holds_occupied;
        firepower = (int16_t)(firepower - (int16_t)damage);
        if (damage != 0) {
            seg001_firepower_side_flags[combat_side].low_flags |= 0x04u;
        }
    }

    return firepower;
}

int16_t calc_unit_firepower(uint8_t arg_0, uint8_t arg_1) {
    return seg001_calc_unit_firepower(seg001_decode_u8_unit(arg_0), (int16_t)arg_1);
}

/* 0x0593E: Computes tactical defense/combat score for defender `attacker_index` against
 * `target_index`, combining settlement fortifications, terrain defense, and fortified bonus. */
int16_t calc_ai_combat_score(uint8_t arg_0, uint8_t arg_1) {
    int16_t defender_index = seg001_decode_u8_unit(arg_0);
    int16_t opponent_index = seg001_decode_u8_unit(arg_1);
    int16_t tile_x = (int16_t)Unit[defender_index].x;
    int16_t tile_y = (int16_t)Unit[defender_index].y;
    int16_t opponent_nation = (int16_t)(Unit[opponent_index].owner & 0x0Fu);
    int16_t base_firepower = seg001_calc_unit_firepower(defender_index, 0);
    int16_t defense_score = 0;

    seg001_combat_deferred_terrain_cost = 0;

    if (seg001_get_european_at_tile(tile_x, tile_y) >= 0) {
        /* Native settlement at defender's tile (visitor index >= 4). */
        int16_t native_ctx = seg001_lookup_native_context(tile_x, tile_y);
        int16_t tribe_nation_idx = (int16_t)Tribe[native_ctx].nation - 4;

        defense_score = 2;
        seg001_combat_native_context = native_ctx;
        if (colony_ship_type[tribe_nation_idx * 78] >= 2) {
            defense_score = 4;
            seg001_firepower_side_flags[1].low_flags |= 0x10u;
        }
        if ((Tribe[native_ctx].state & 0x04u) != 0) {
            defense_score = (int16_t)(defense_score << 1);
            seg001_firepower_side_flags[1].low_flags |= 0x20u;
        }
        seg001_firepower_side_flags[1].low_flags |= 0x08u;
    } else if (seg001_get_indian_nation_at_tile(tile_x, tile_y) >= 0) {
        /* European colony at defender's tile (visitor index 0..3). */
        int16_t colony = find_colony_at_coords_validated((uint8_t)tile_x, (uint8_t)tile_y);
        int16_t fort_count;

        seg001_combat_target_colony = colony;
        seg001_select_colony(colony);
        fort_count = count_active_european_powers();
        defense_score = (int16_t)(defense_score + ((fort_count + 1) << 1));
        seg001_firepower_side_flags[1].low_flags |= 0x40u;
    } else {
        /* Open terrain defense and ambush/peace deferral rules. */
        int16_t terrain_type = seg001_get_terrain_type_ex(tile_x, tile_y);
        uint8_t defender_owner = (uint8_t)(Unit[defender_index].owner & 0x0Fu);
        int16_t use_deferred_check = (defender_owner < 4 &&
            (opponent_nation >= 4 ||
             ((seg001_turn_game_options_low & 0x01u) != 0 && Player[opponent_nation].control == 0)))
            ? 1 : 0;

        if (use_deferred_check == 0) {
            defense_score = (int16_t)(defense_score + (int16_t)seg001_combat_terrain_cost[terrain_type].cost);
            seg001_firepower_side_flags[1].low_flags |= 0x80u;
        } else {
            int16_t defer_terrain_bonus = 1;
            if (opponent_nation < 4 && Player[opponent_nation].control == 0) {
                if (seg001_get_indian_nation_at_tile(tile_x, tile_y) >= 0 ||
                    seg001_get_indian_nation_at_tile((int16_t)Unit[opponent_index].x, (int16_t)Unit[opponent_index].y) >= 0) {
                    defer_terrain_bonus = 0;
                    defense_score = (int16_t)(defense_score + (int16_t)seg001_combat_terrain_cost[terrain_type].cost);
                    seg001_firepower_side_flags[1].low_flags |= 0x80u;
                }
            } else if (Unit[defender_index].order == 6) {
                defer_terrain_bonus = 0;
            }

            if (defer_terrain_bonus != 0) {
                seg001_combat_deferred_terrain_cost = (int16_t)seg001_combat_terrain_cost[terrain_type].cost;
                seg001_firepower_side_flags[0].low_flags |= 0x80u;
            }
        }
    }

    /* Fortified land unit bonus (order == 6, non-ship, defense_score < 5). */
    if (Unit[defender_index].order == 6 &&
        (Unit[defender_index].type < 13 || Unit[defender_index].type > 18) &&
        defense_score < 5) {
        defense_score = (int16_t)(defense_score + 2);
        seg001_firepower_side_flags[1].high_flags |= 0x20u;
    }

    return (int16_t)((int16_t)((int32_t)(defense_score + 4) * base_firepower) >> 2);
}

/* ============================================================================
 * 97-125. Dual-Stride Flag Tables, Display Lookups, Colony Selection,
 *         Rebel Sentiment & Flag Chains (0x05B34 - 0x06285)
 * ============================================================================ */

/* 0x05B34: Reads a diplomacy/colony flag byte (ids >= 4 use stride 78, ids < 4 use stride 316). */
static uint16_t seg001_colony_flag_byte_get(int16_t colony_id, int16_t flag_byte_index) {
    if (colony_id >= 4) {
        return (uint16_t)seg001_colony_flag_high_table[colony_id * 78 + flag_byte_index];
    }
    return (uint16_t)seg001_colony_flag_low_table[colony_id * 316 + flag_byte_index];
}

uint16_t colony_flag_byte_get(uint8_t arg_0, uint8_t arg_1) {
    return seg001_colony_flag_byte_get((int16_t)arg_0, (int16_t)arg_1);
}

/* 0x05B62: Writes a diplomacy/colony flag byte in the dual-stride table and returns new_value. */
int16_t colony_flag_byte_set(int16_t colony_id, int16_t flag_byte_index, int16_t new_value) {
    if (colony_id >= 4) {
        seg001_colony_flag_high_table[colony_id * 78 + flag_byte_index] = (uint8_t)new_value;
    } else {
        seg001_colony_flag_low_table[colony_id * 316 + flag_byte_index] = (uint8_t)new_value;
    }
    return new_value;
}

/* 0x05B96: Symmetrically ORs mask bits into both (colony_id, field_idx) and (field_idx, colony_id). */
int16_t colony_flag_or_set(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t colony_id = (int16_t)arg_0;
    int16_t field_idx = (int16_t)arg_1;
    int16_t mask = (int16_t)arg_2;
    int16_t result_a = colony_flag_byte_set(
        colony_id,
        field_idx,
        (int16_t)((int16_t)seg001_colony_flag_byte_get(colony_id, field_idx) | mask)
    );
    int16_t result_b = colony_flag_byte_set(
        field_idx,
        colony_id,
        (int16_t)((int16_t)seg001_colony_flag_byte_get(field_idx, colony_id) | mask)
    );

    if ((result_b & mask) != (result_a & mask)) {
        notify_flag_mirror(0x0202u, result_a, result_b, mask);
    }
    return result_a;
}

/* 0x05C00: Symmetrically clears mask bits in both (colony_id, field_idx) and (field_idx, colony_id). */
int16_t colony_flag_and_clear(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2) {
    int16_t colony_id = (int16_t)arg_0;
    int16_t field_idx = (int16_t)arg_1;
    int16_t mask = (int16_t)arg_2;
    int16_t inverse = (int16_t)~mask;
    int16_t result_a = colony_flag_byte_set(
        colony_id,
        field_idx,
        (int16_t)((int16_t)seg001_colony_flag_byte_get(colony_id, field_idx) & inverse)
    );
    int16_t result_b = colony_flag_byte_set(
        field_idx,
        colony_id,
        (int16_t)((int16_t)seg001_colony_flag_byte_get(field_idx, colony_id) & inverse)
    );

    if ((result_b & mask) != (result_a & mask)) {
        notify_flag_mirror(0x0212u, result_a, result_b, mask);
    }
    return result_a;
}

/* 0x05C74: Appends the localized name string for unit_type to buffer, with optional lowercase. */
void append_unit_type_string(uint16_t unit_type, uint16_t capitalize_flag, uint8_t *buffer) {
    if (unit_type == 3) {
        append_unit_type_format(buffer, seg001_unit_type_default_format);
        ovl_dispatch_50(buffer);
        if (capitalize_flag == 0) {
            int16_t ch = (int16_t)(int8_t)buffer[0];
            if ((seg001_numeric_prefix_char_class[ch] & 0x01u) != 0) {
                buffer[0] = (uint8_t)(buffer[0] + 32u);
            }
        }
    }
    seg001_append_formatted_text_id(buffer, seg001_unit_type_format_ids[unit_type]);
}

/* 0x05CC8: Cached display lookup value A (checks primary/secondary cache when game_options bit 0 set). */
int16_t get_type_value_a_cached(uint8_t arg_0) {
    int16_t type_index = (int16_t)arg_0;

    if (type_index >= 4) {
        return NationDisplayLookup[type_index].value_a;
    }
    if ((game_options & 0x01u) != 0) {
        if (display_lookup_primary_index == type_index) {
            return display_lookup_a_primary;
        }
        if (display_lookup_secondary_index == type_index) {
            return display_lookup_a_secondary;
        }
    }
    return nation_display_words[type_index];
}

/* 0x05D10: Cached display lookup value B (checks primary/secondary cache when game_options bit 0 set). */
int16_t get_type_value_b_cached(uint8_t arg_0) {
    int16_t type_index = (int16_t)arg_0;

    if (type_index >= 4) {
        return NationDisplayLookup[type_index].value_b;
    }
    if ((game_options & 0x01u) != 0) {
        if (display_lookup_primary_index == type_index) {
            return display_lookup_b_primary;
        }
        if (display_lookup_secondary_index == type_index) {
            return display_lookup_b_secondary;
        }
    }
    return nation_display_words[type_index];
}

/* 0x05D58: Direct display lookup value A (NationDisplayLookup for >= 4, nation_display_words for < 4). */
int16_t get_type_value_a(uint8_t arg_0) {
    int16_t type_index = (int16_t)arg_0;
    if (type_index >= 4) {
        return NationDisplayLookup[type_index].value_a;
    }
    return nation_display_words[type_index];
}

/* 0x05D7E: Direct display lookup value B (NationDisplayLookup for >= 4, nation_display_words for < 4). */
int16_t get_type_value_b(uint8_t arg_0) {
    int16_t type_index = (int16_t)arg_0;
    if (type_index >= 4) {
        return NationDisplayLookup[type_index].value_b;
    }
    return nation_display_words[type_index];
}

/* 0x05DA4: Returns the DS offset (colony_id * 52 + 0x5426) for the player/country row,
 * substituting display_lookup_primary_index when game_options bit 0 is set and id matches secondary. */
int16_t get_colony_row_ptr(uint8_t arg_0) {
    int16_t colony_id = (int16_t)arg_0;
    int16_t index = colony_id;

    if ((game_options & 0x01u) != 0 && colony_id == display_lookup_secondary_index) {
        index = display_lookup_primary_index;
    }
    return (int16_t)(index * 52 + 0x5426);
}

/* 0x05DC6: Selects current native tribe nation context (clamped to [0..7]), setting
 * current_colony_id, current_colony_id_plus4, and current_colony_row_ptr. */
static void seg001_colony_set_current(int16_t colony_id) {
    current_colony_id = (uint16_t)colony_id;
    if (colony_id < 0 || colony_id >= 8) {
        colony_id = 0;
    }
    current_colony_id_plus4 = (uint16_t)(colony_id + 4);
    current_colony_row_ptr = (uint16_t)(colony_id * 78 + 0x5AD6);
}

int16_t colony_set_current(uint8_t arg_0) {
    seg001_colony_set_current((int16_t)(int8_t)arg_0);
    return 0;
}

/* 0x05DF2: Selects Tribe[route_index] into current_tribe and sets its nation context. */
int16_t set_colony_by_route(uint8_t arg_0) {
    int16_t route_index = (int16_t)(int8_t)arg_0;

    seg001_trade_selected_value = route_index;
    if (route_index < 0) {
        return 0;
    }
    if (route_index >= (int16_t)tribe_count) {
        route_index = 0;
    }
    current_tribe = &Tribe[route_index];
    seg001_colony_set_current((int16_t)current_tribe->nation - 4);
    return 0;
}

/* 0x05E2A: Reads native civilization tech/settlement tier from colony_ship_type[id * 78]:
 * 0,1 -> 1; 2 -> 2; 3+ -> 3. */
int16_t colony_ship_type_get(uint8_t arg_0) {
    uint8_t ship_type = colony_ship_type[(uint16_t)arg_0 * 78u];
    if (ship_type <= 1) {
        return 1;
    }
    if (ship_type == 2) {
        return 2;
    }
    return 3;
}

/* 0x05E62: Maps a percentage into quartile tier 0 (<25), 1 (<50), 2 (<75), or 3 (>=75). */
int16_t get_percent_tier(uint8_t arg_0) {
    int16_t percent = (int16_t)arg_0;
    if (percent < 25) {
        return 0;
    }
    if (percent < 50) {
        return 1;
    }
    if (percent < 75) {
        return 2;
    }
    return 3;
}

/* 0x05EA0: Reads a 16-bit word from the 39-column 2D table at DS:0x5B1C. */
uint16_t get_2d_table_word(uint8_t arg_0, uint8_t arg_1) {
    int16_t row = (int16_t)arg_0;
    int16_t col = (int16_t)arg_1;
    return seg001_table_2d_words[row * 39 + col];
}

/* 0x05EB2: Returns 0 for unskilled colonist professions (19, 25, 26, 27, 28); 1 otherwise. */
int16_t unit_type_check_c(uint8_t arg_0) {
    if (arg_0 == 19 || arg_0 == 25 || arg_0 == 26 || arg_0 == 27 || arg_0 == 28) {
        return 0;
    }
    return 1;
}

/* 0x05EDC: Selects Colony[colony_id] into current_colony, checks human ownership,
 * and clears colony cache flags. */
static void seg001_select_colony(int16_t colony_id) {
    int16_t clamped = 0;

    current_colony_flag_id = (uint16_t)colony_id;
    if (colony_id < 0 || colony_id >= (int16_t)colony_count) {
        colony_id = 0;
        clamped = 1;
    }

    current_colony = &Colony[colony_id];
    if (current_colony->nation == view_nation &&
        current_colony->nation < 4 &&
        Player[current_colony->nation].control == 0 &&
        clamped == 0) {
        seg001_selected_colony_is_owned = 1;
    } else {
        seg001_selected_colony_is_owned = 0;
    }

    seg001_colony_dissolved_flag = 0;
    tile_bonus_cache_valid = 0;
}

int16_t select_colony(uint8_t arg_0) {
    seg001_select_colony((int16_t)(int8_t)arg_0);
    return 0;
}

/* 0x05F52: Finds the in-bounds adjacent ocean tile with minimum visitor low-nibble cost
 * (0 ranks as 16), storing coordinates in best_adjacent_x/y; returns 1 if found. */
int16_t find_best_adjacent_terrain(uint8_t arg_0, uint8_t arg_1) {
    int16_t x = (int16_t)arg_0;
    int16_t y = (int16_t)arg_1;
    int16_t best_cost = -1;
    int16_t found = 0;
    int16_t idx;

    for (idx = 0; idx < 8; ++idx) {
        int16_t adj_x = (int16_t)(x + x_offsets[idx]);
        int16_t adj_y = (int16_t)(y + y_offsets[idx]);
        int16_t cost;

        if (seg001_check_bounds_2d(adj_x, adj_y) == 0 ||
            seg001_check_tile_is_ocean(adj_x, adj_y) == 0) {
            continue;
        }
        found = 1;
        cost = (int16_t)seg001_screen_read_c_nibble(adj_x, adj_y);
        if (cost == 0) {
            cost = 16;
        }
        if (best_cost < 0 || cost < best_cost) {
            best_cost = cost;
            best_adjacent_x = adj_x;
            best_adjacent_y = adj_y;
        }
    }
    return found;
}

/* 0x05FF2: Finds the nearest colony matching optional nation_filter and region_filter
 * (region_filter == -2 matches the tile's region and requires production_bonus_flags bit 6). */
static int16_t seg001_find_nearest_colony(
    int16_t tile_x,
    int16_t tile_y,
    int16_t nation_filter,
    int16_t region_filter
) {
    int16_t best_colony = -1;
    int16_t best_distance = 9999;
    int16_t require_special_flag = 0;
    int16_t i;

    if (region_filter == -2) {
        require_special_flag = 1;
        region_filter = seg001_find_colony_at_tile(tile_x, tile_y);
    }

    for (i = 0; i < (int16_t)colony_count; ++i) {
        int16_t distance;
        if (nation_filter >= 0 && Colony[i].nation != (uint8_t)nation_filter) {
            continue;
        }
        if (region_filter >= 0 &&
            seg001_find_colony_at_tile((int16_t)Colony[i].x, (int16_t)Colony[i].y) != region_filter) {
            continue;
        }
        if (require_special_flag != 0 && (Colony[i].production_bonus_flags & 0x40u) == 0) {
            continue;
        }
        distance = seg001_calc_tile_distance(
            (int16_t)(tile_x - (int16_t)Colony[i].x),
            (int16_t)(tile_y - (int16_t)Colony[i].y)
        );
        if (distance <= best_distance) {
            best_colony = i;
            best_distance = distance;
        }
    }

    nearest_colony_distance = best_distance;
    seg001_select_colony(best_colony);
    return best_colony;
}

int16_t find_nearest_colony(uint8_t arg_0, uint8_t arg_1, uint8_t arg_2, uint8_t arg_3) {
    return seg001_find_nearest_colony(
        (int16_t)arg_0,
        (int16_t)arg_1,
        (int16_t)(int8_t)arg_2,
        (int16_t)(int8_t)arg_3
    );
}

/* 0x060C8: Normalizes alternate Free Colonist profession 28 -> 19. */
int16_t normalize_unit_type(int16_t unit_type) {
    if (unit_type == 28) {
        return 19;
    }
    return unit_type;
}

/* 0x060DC: Looks up the base profession name resource index after normalization. */
int16_t get_unit_table_a(uint8_t arg_0) {
    int16_t normalized = normalize_unit_type((int16_t)arg_0);
    return (int16_t)UnitTypeTable[normalized].base_name_resource_index;
}

/* 0x060F2: Looks up the expert plural profession name resource index after normalization. */
int16_t get_unit_table_b(uint8_t arg_0) {
    int16_t normalized = normalize_unit_type((int16_t)arg_0);
    return (int16_t)UnitTypeTable[normalized].expert_plural_name_resource_index;
}

/* 0x06108: Returns the region/continent ID at Colony[colony_id]'s coordinates. */
int16_t colony_goto_xy(int16_t colony_id) {
    return seg001_find_colony_at_tile((int16_t)Colony[colony_id].x, (int16_t)Colony[colony_id].y);
}

/* 0x06124: Computes the current colony's rebel sentiment percentage (0..100+ with
 * optional +20 nation flag 18 bonus, clamped above at 100). */
int16_t calc_colony_rebel_percent(void) {
    int32_t dividend = (int32_t)current_colony->rebel_dividend;
    int32_t divisor = (int32_t)current_colony->rebel_divisor;
    int16_t pct = 0;

    if (divisor > 0) {
        pct = (int16_t)((dividend * 100) / divisor);
    }

    if (get_nation_bit_flag(current_colony->nation, 18) != 0 &&
        current_colony->nation < 4 &&
        Player[current_colony->nation].control == 0) {
        pct = (int16_t)(pct + 20);
    }

    if (pct > 100) {
        pct = 100;
    }
    return pct;
}

/* 0x061B2: Tests bit_index (0..15) in the current colony's Custom House export
 * bitmask (Colony.aux_flags_8a at DS +0x8A). Unified directly with current_colony
 * (DS:0x8542) instead of a detached PlayerFlagView pointer. */
int16_t get_player_flag_bit(uint8_t arg_0) {
    int16_t bit_index = (int16_t)(int8_t)arg_0;
    uint16_t mask;
    if (current_colony == 0 || bit_index < 0 || bit_index >= 16) {
        return 0;
    }
    mask = (uint16_t)(1U << (uint16_t)bit_index);
    return (int16_t)((current_colony->aux_flags_8a & mask) != 0U ? (1 << (bit_index & 7)) : 0);
}

/* 0x061D6: Sets or clears bit_index (0..15) in the current colony's Custom House
 * export bitmask (Colony.aux_flags_8a at DS +0x8A). */
int16_t set_player_flag_bit(uint8_t arg_0, uint8_t arg_1) {
    int16_t bit_index = (int16_t)(int8_t)arg_0;
    uint16_t mask;
    if (current_colony == 0 || bit_index < 0 || bit_index >= 16) {
        return 0;
    }
    mask = (uint16_t)(1U << (uint16_t)bit_index);
    if (arg_1 != 0) {
        current_colony->aux_flags_8a |= mask;
    } else {
        current_colony->aux_flags_8a &= (uint16_t)~mask;
    }
    return 0;
}

/* 0x0620E: Tests building flag bit_index in Colony[colony_id].buildings; returns 0 if bit_index < 0. */
static int16_t seg001_get_colony_flag_bit(int16_t colony_id, int16_t bit_index) {
    int16_t flags;
    int16_t mask;

    if (bit_index < 0) {
        return 0;
    }
    flags = (int16_t)(int8_t)Colony[colony_id].buildings[bit_index >> 3];
    mask = (int16_t)(1 << (bit_index & 7));
    return flags & mask;
}

int16_t get_colony_flag_bit(uint8_t arg_0, uint8_t arg_1) {
    return seg001_get_colony_flag_bit((int16_t)arg_0, (int16_t)(int8_t)arg_1);
}

/* 0x0623E: Tests building flag bit_index in the currently selected colony. */
int16_t get_colony_flag_bit_cur(uint8_t arg_0) {
    return seg001_get_colony_flag_bit((int16_t)current_colony_flag_id, (int16_t)(int8_t)arg_0);
}

/* 0x0624E: Counts how many building flags are set in the current colony along the
 * BuildingRecord.next_flag linked chain starting at start_bit. */
int16_t count_colony_flag_chain(uint8_t arg_0) {
    int16_t bit_index = (int16_t)(int8_t)arg_0;
    int16_t count = 0;

    do {
        if (seg001_get_colony_flag_bit((int16_t)current_colony_flag_id, bit_index) != 0) {
            ++count;
        }
        bit_index = (int16_t)BuildingRecord[bit_index].next_flag;
    } while (bit_index >= 0);

    return count;
}
