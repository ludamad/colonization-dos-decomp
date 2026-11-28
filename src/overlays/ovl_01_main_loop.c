/* VROOMM module 01 — main map turn loop, keyboard/mouse dispatch, unit orders,
 * tutorials, options dialogs, and cheat/debug menu commands (15,632 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_01.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Module-local structures for DS tables (original DS offsets noted below). */
struct Ovl01UnitTypeDesc {
    uint16_t name_id;
    uint8_t reserved_02[5];
    uint8_t cargo_capacity;
    uint8_t reserved_08[6];
};

struct Ovl01TerrainProps {
    uint8_t reserved_00[3];
    uint8_t has_yield;
    uint8_t reserved_04[12];
};

struct Ovl01ProfessionName {
    uint16_t name_id;
    uint8_t reserved_02[6];
};

struct Ovl01DebugMarker {
    int8_t x;
    int8_t y;
    int8_t color;
    int8_t value;
};

struct Ovl01NativeTribeRecord {
    uint8_t reserved_00;
    uint8_t flags;
    uint8_t reserved_02[76];
};

/* DS-resident globals and string literals (original DS offsets noted in comments). */
extern int16_t ovl01_audio_option_3;                 /* DS:0x00A4 */
extern int16_t ovl01_scroll_x_tile;                  /* DS:0x017C */
extern int16_t ovl01_scroll_y_tile;                  /* DS:0x017E */
extern uint8_t ovl01_tile_shift;                     /* DS:0x0184 */
extern int16_t ovl01_zoom_level;                     /* DS:0x0184 */
extern int16_t ovl01_scroll_page_step;               /* DS:0x0188 */
extern int16_t ovl01_palette_cycling_disabled;       /* DS:0x0372 */
extern uint8_t ovl01_build_version_text[];           /* DS:0x080C */
extern uint8_t ovl01_build_date_text[];              /* DS:0x0810 */
extern int16_t ovl01_quit_to_title_flag;             /* DS:0x0826 */
extern int16_t ovl01_cursor_sprite_lo;               /* DS:0x083A */
extern int16_t ovl01_cursor_sprite_hi;               /* DS:0x083C */
extern uint32_t ovl01_unit_sprite_sheet;             /* DS:0x083E */
extern int16_t ovl01_debug_option_mask;              /* DS:0x0894 */
extern struct Ovl10Dialog *ovl01_menu_dialog;        /* DS:0x0896 */
extern uint8_t *ovl01_debug_dialog_bytes;            /* DS:0x0896 */
extern uint8_t ovl01_game_file[];                    /* DS:0x087C "GAME" */
extern uint8_t ovl01_key_landho[];                   /* DS:0x08A2 "LANDHO" */
extern uint8_t ovl01_key_landho_tip[];               /* DS:0x08A9 */
extern uint8_t ovl01_key_tip_first_turn[];           /* DS:0x08B3 */
extern uint8_t ovl01_key_tip_ship[];                 /* DS:0x08BD */
extern uint8_t ovl01_key_tip_pioneer[];              /* DS:0x08C8 */
extern uint8_t ovl01_key_tip_soldier[];              /* DS:0x08D3 */
extern uint8_t ovl01_key_tip_colonist[];             /* DS:0x08DE */
extern uint8_t ovl01_key_tip_site[];                 /* DS:0x08E9 */
extern uint8_t ovl01_key_tip_native_skill[];         /* DS:0x08F3 */
extern uint8_t ovl01_key_tip_road[];                 /* DS:0x08FD */
extern uint8_t ovl01_key_tip_clear[];                /* DS:0x0907 */
extern uint8_t ovl01_key_tip_convert[];              /* DS:0x0912 */
extern uint8_t ovl01_debug_file_91d[];               /* DS:0x091D */
extern uint8_t ovl01_debug_section_922[];            /* DS:0x0922 */
extern uint8_t ovl01_key_overboard[];                /* DS:0x0928 "OVERBOARD" */
extern uint8_t ovl01_key_fortify_war[];              /* DS:0x0932 */
extern uint8_t ovl01_key_already_cleared[];          /* DS:0x093D */
extern uint8_t ovl01_key_indianforest[];             /* DS:0x0944 "INDIANFOREST" */
extern uint8_t ovl01_key_bought_forest[];            /* DS:0x0951 */
extern uint8_t ovl01_key_already_road[];             /* DS:0x095D */
extern uint8_t ovl01_key_indianroad[];               /* DS:0x0964 "INDIANROAD" */
extern uint8_t ovl01_key_bought_road[];              /* DS:0x096F */
extern uint8_t ovl01_key_europenotleave_97b[];       /* DS:0x097B */
extern uint8_t ovl01_key_nocolonieseither[];         /* DS:0x098A "NOCOLONIESEITHER" */
extern uint8_t ovl01_key_seacolony[];                /* DS:0x099B "SEACOLONY" */
extern uint8_t ovl01_key_toonear[];                  /* DS:0x09A5 "TOONEAR" */
extern uint8_t ovl01_key_toomountain[];              /* DS:0x09AD "TOOMOUNTAIN" */
extern uint8_t ovl01_key_toonearbuild[];             /* DS:0x09B9 "TOONEARBUILD" */
extern uint8_t ovl01_key_inland_warn[];              /* DS:0x09C6 */
extern uint8_t ovl01_key_poor_site_warn[];           /* DS:0x09CD */
extern uint8_t ovl01_key_no_wood_warn[];             /* DS:0x09D9 */
extern uint8_t ovl01_key_toomanycolonies[];          /* DS:0x09E5 "TOOMANYCOLONIES" */
extern uint8_t ovl01_key_ship_unloaded[];            /* DS:0x09F5 */
extern uint8_t ovl01_key_suredisband_a01[];          /* DS:0x0A01 "SUREDISBAND" */
extern uint8_t ovl01_key_suredisband_a0d[];          /* DS:0x0A0D "SUREDISBAND" */
extern uint8_t ovl01_str_open_paren[];               /* DS:0x0A19 */
extern uint8_t ovl01_str_close_paren[];              /* DS:0x0A1C */
extern uint8_t ovl01_key_europenotleave_a1e[];       /* DS:0x0A1E */
extern uint8_t ovl01_key_no_trade_routes[];          /* DS:0x0A2D */
extern uint8_t ovl01_key_pick_route[];               /* DS:0x0A37 */
extern uint8_t ovl01_debug_memory_file[];            /* DS:0x0A43 */
extern uint8_t ovl01_debug_memory_section[];         /* DS:0x0A4A */
extern uint8_t ovl01_city_search_text[];             /* DS:0x0A50 */
extern uint8_t ovl01_city_search_key[];              /* DS:0x0A51 */
extern uint8_t ovl01_key_nocity[];                   /* DS:0x0A5A */
extern uint8_t ovl01_key_gameoptions[];              /* DS:0x0A61 "GAMEOPTIONS" */
extern uint8_t ovl01_key_colonyoptions[];            /* DS:0x0A6D "COLONYOPTIONS" */
extern uint8_t ovl01_key_soundoptions[];             /* DS:0x0A7B */
extern uint8_t ovl01_key_pickmusic[];                /* DS:0x0A88 "PICKMUSIC" */
extern uint8_t ovl01_key_music_group_a[];            /* DS:0x0A92 */
extern uint8_t ovl01_key_music_group_b[];            /* DS:0x0AA3 */
extern uint8_t ovl01_key_music_group_c[];            /* DS:0x0AB0 */
extern uint8_t ovl01_debug_options_file[];           /* DS:0x0ABB */
extern uint8_t ovl01_debug_options_section[];        /* DS:0x0AC3 */
extern uint8_t ovl01_key_retire_confirm[];           /* DS:0x0AC9 */
extern uint8_t ovl01_key_quit_confirm[];             /* DS:0x0AD0 */
extern uint8_t ovl01_key_europe_war_block[];         /* DS:0x0AD4 */
extern uint8_t ovl01_debug_europe_file[];            /* DS:0x0AE3 */
extern uint8_t ovl01_debug_europe_section[];         /* DS:0x0AED */
extern uint8_t ovl01_debug_report_file[];            /* DS:0x0AF3 */
extern uint8_t ovl01_debug_report_section[];         /* DS:0x0AFD */
extern uint8_t ovl01_debug_indep_file[];             /* DS:0x0B03 */
extern uint8_t ovl01_debug_indep_section[];          /* DS:0x0B0A */
extern uint8_t ovl01_debug_unit_war_file[];          /* DS:0x0B10 */
extern uint8_t ovl01_debug_unit_war_section[];       /* DS:0x0B18 */
extern uint8_t ovl01_debug_unit_file[];              /* DS:0x0B1E */
extern uint8_t ovl01_debug_unit_section[];           /* DS:0x0B25 */
extern uint8_t ovl01_debug_ship_file[];              /* DS:0x0B2B */
extern uint8_t ovl01_debug_ship_section[];           /* DS:0x0B31 */
extern uint8_t ovl01_debug_owner_file[];             /* DS:0x0B37 */
extern uint8_t ovl01_debug_owner_section[];          /* DS:0x0B3F */
extern uint8_t ovl01_debug_owner_war_file[];         /* DS:0x0B45 */
extern uint8_t ovl01_debug_owner_war_section[];      /* DS:0x0B4E */
extern uint8_t ovl01_debug_reveal_file[];            /* DS:0x0B54 */
extern uint8_t ovl01_debug_reveal_section[];         /* DS:0x0B5C */
extern uint8_t ovl01_debug_human_file[];             /* DS:0x0B62 */
extern uint8_t ovl01_debug_human_section[];          /* DS:0x0B6B */
extern uint8_t ovl01_debug_ai_only_file[];           /* DS:0x0B71 */
extern uint8_t ovl01_debug_ai_only_section[];        /* DS:0x0B79 */
extern uint8_t ovl01_debug_sound_file[];             /* DS:0x0B7F */
extern uint8_t ovl01_debug_sound_section[];          /* DS:0x0B85 */
extern uint8_t ovl01_key_dosyes[];                   /* DS:0x0B8B "DOSYES" */
extern int16_t ovl01_cheat_key_stage;                /* DS:0x0B92 */
extern uint8_t ovl01_drag_move_active;               /* DS:0x0B94 */
extern int16_t ovl01_alt_tap_armed;                  /* DS:0x0B96 */
extern int16_t ovl01_unit_flash_enabled;             /* DS:0x1EA2 */
extern int16_t ovl01_dialog_tribe_context;           /* DS:0x1F5C */
extern int16_t ovl01_status_message_index;           /* DS:0x1F5E */
extern uint8_t *ovl01_dialog_theme_ptr;              /* DS:0x268A */
extern int16_t ovl01_heap_mark_27b2;                 /* DS:0x27B2 */
extern uint8_t ovl01_ctype_flags[];                  /* DS:0x27ED */
extern uint32_t ovl01_mouse_press_tick;              /* DS:0x2D0A */
extern uint16_t ovl01_str_id_free_colonist;          /* DS:0x2DC0 */
extern uint16_t ovl01_str_id_specialist;             /* DS:0x2DC2 */
extern uint16_t ovl01_str_id_cancel;                 /* DS:0x2DFA */
extern struct Ovl01TerrainProps ovl01_terrain_props[]; /* DS:0x2F78 */
extern struct Ovl01UnitTypeDesc ovl01_unit_type_descs[]; /* DS:0x5230 */
extern uint8_t ovl01_tutorial_flags_0;               /* DS:0x5380 */
extern uint8_t ovl01_tutorial_flags_1;               /* DS:0x5381 */
extern uint8_t ovl01_options_lo;                     /* DS:0x5382 */
extern uint8_t ovl01_options_hi;                     /* DS:0x5383 */
extern uint8_t ovl01_colony_options_lo;              /* DS:0x5384 */
extern uint16_t ovl01_colony_options_word;           /* DS:0x5384 */
extern uint8_t ovl01_colony_options_hi;              /* DS:0x5385 */
extern uint8_t ovl01_tutorial_flags_6;               /* DS:0x5386 */
extern uint8_t ovl01_tutorial_flags_7;               /* DS:0x5387 */
extern int16_t ovl01_unit_selection_mode;            /* DS:0x5390 */
extern int16_t ovl01_active_nation_word;             /* DS:0x5394 */
extern int16_t ovl01_view_nation_word;               /* DS:0x5396 */
extern int16_t ovl01_debug_reveal_all;               /* DS:0x53A2 */
extern int16_t ovl01_debug_reveal_nation;            /* DS:0x53A4 */
extern int16_t ovl01_session_active;                 /* DS:0x53C2 */
extern int16_t ovl01_end_of_turn_flag;               /* DS:0x53C6 */
extern int16_t ovl01_rebel_percent_word;             /* DS:0x53D0 */
extern struct Ovl01NativeTribeRecord ovl01_native_tribes[]; /* DS:0x5AD8 */
extern int16_t ovl01_viewport_origin_x;              /* DS:0x832A */
extern int16_t ovl01_viewport_origin_y;              /* DS:0x832C */
extern uint16_t ovl01_nation_name_ids[];             /* DS:0x838C */
extern int16_t ovl01_map_pixel_width;                /* DS:0x8550 */
extern int16_t ovl01_map_pixel_height;               /* DS:0x8552 */
extern int16_t ovl01_region_tile_counts[];           /* DS:0x85C8 */
extern uint8_t ovl01_tribe_policy_bytes[];           /* DS:0x883C (stride 0x13C) */
extern uint16_t ovl01_nation_adj_ids[];              /* DS:0x8D0A */
extern int16_t ovl01_current_village_index;          /* DS:0x8D4C */
extern uint8_t *ovl01_current_colony_row;            /* DS:0x8D4E */
extern struct Ovl01ProfessionName ovl01_profession_names[]; /* DS:0x8EA2 */
extern uint8_t ovl01_nation_colony_counts[];         /* DS:0x9298 */
extern int16_t ovl01_cursor_visible;                 /* DS:0x929C */
extern int16_t ovl01_key_handled;                    /* DS:0x930A */
extern int16_t ovl01_mouse_press_region;             /* DS:0x9328 */
extern int16_t ovl01_mouse_hover_region;             /* DS:0x933E */
extern uint8_t ovl01_region_flags[];                 /* DS:0x95F2 */
extern int16_t ovl01_had_active_unit_this_turn;      /* DS:0x97B0 */
extern uint16_t ovl01_cargo_name_ids[];              /* DS:0x97C0 */
extern uint32_t ovl01_current_tick;                  /* DS:0x97E8 */
extern uint32_t ovl01_cursor_blink_deadline;         /* DS:0x97EC */
extern int16_t ovl01_last_key;                       /* DS:0x981E */
extern uint8_t ovl01_dialog_input_buf[];             /* DS:0x9820 */
extern uint8_t ovl01_nation_region_table[];          /* DS:0x9870 */
extern struct Ovl01DebugMarker ovl01_debug_markers[4][64]; /* DS:0x98B0 */
extern int32_t ovl01_debug_memory_arena;             /* DS:0x9CB0 */
extern int32_t ovl01_debug_memory_dialog;            /* DS:0x9CB4 */
extern int32_t ovl01_debug_memory_heap;              /* DS:0x9CB8 */
extern int32_t ovl01_debug_memory_stack;             /* DS:0x9CBC */
extern int32_t ovl01_debug_memory_work;              /* DS:0x9CC0 */
extern int16_t ovl01_debug_sound_id;                 /* DS:0x9CC8 */
extern int16_t ovl01_minimap_origin_y;               /* DS:0x9CCA */
extern int16_t ovl01_minimap_origin_x;               /* DS:0x9CCC */
extern uint8_t ovl01_vga_saved_palette[768];         /* Original VRAM A000:FC00 */
extern volatile uint8_t ovl01_bios_kbd_flags;        /* Original BDA 0040:0017 */

/* Typed external helpers for resident / cross-overlay calls. */
extern void ovl01_menu_set_item_hidden(struct Ovl10Dialog *dialog, uint16_t item_id, int16_t hidden);
extern void ovl01_menu_set_item_disabled(struct Ovl10Dialog *dialog, uint16_t item_id, int16_t disabled);
extern void ovl01_menu_show_all_items(struct Ovl10Dialog *dialog);
extern void ovl01_menu_enable_all_items(struct Ovl10Dialog *dialog);
extern void ovl01_calculate_viewport_geometry(void);
extern void ovl01_open_colony(int16_t colony_index);
extern int16_t ovl01_read_city_search(uint8_t *section, uint8_t *key, uint8_t *text, int16_t limit);
extern uint16_t ovl01_screen_read_word(int16_t x, int16_t y);
extern void ovl01_render_terrain_mode(int16_t nation);
extern int16_t ovl01_read_event(void);
extern int16_t ovl01_status_text_dialog(uint8_t *key, int16_t mode);
extern uint8_t *ovl01_find_nth_string(uint16_t index);
extern void ovl01_draw_colored_text(uint8_t *text, int16_t x, int16_t y, int16_t color);
extern void ovl01_set_dialog_choice_flag_two(struct Ovl23Dialog *dialog, int16_t identifier, int16_t enabled);
extern void ovl01_free_dialog(struct Ovl23Dialog *dialog);
extern struct Ovl23Dialog *ovl01_create_dialog(uint16_t pool_size, uint8_t *theme_ptr);
extern void ovl01_set_dialog_portrait_frame(struct Ovl23Dialog *dialog, uint32_t sprite_sheet, int16_t frame_id);
extern int16_t ovl01_enter_colony_or_join(int16_t colony_index, int16_t unit_index);
extern int16_t ovl01_get_colony_treasury(int16_t nation);
extern int32_t ovl01_get_colony_treasury_i32(int16_t nation);
extern void ovl01_deduct_colony_gold(int16_t nation, int32_t amount);
extern void ovl01_upload_vga_palette(const uint8_t *palette);
extern void ovl01_append_unit_type_format(uint8_t *buf, uint16_t format_id);
extern void ovl01_select_europe_screen(int16_t nation, int16_t mode);
extern void ovl01_draw_tile_label(int16_t tile_x, int16_t tile_y, int16_t value, int16_t color);
extern void ovl01_set_music_driver(void);
extern int16_t ovl01_create_unit(int16_t unit_type, int16_t nation, int16_t x, int16_t y);

/* Forward declarations for intra-overlay calls. */
void ovl01_publish_build_version(void);
void ovl01_show_landfall_message(void);
void ovl01_show_unit_tutorial(void);
void ovl01_routine_0f48(void);
void ovl01_routine_0fc0(void);
void ovl01_report_debug_counts(void);
void ovl01_configure_unit_menu_items(void);
void ovl01_routine_10c0(int16_t unit_index, int16_t *can_found_colony, int16_t *is_pioneer);
void ovl01_routine_10e4(void);
int16_t ovl01_routine_0f9c(int16_t force_next);
void ovl01_set_viewport_scroll_mode(int16_t mode);
void ovl01_routine_1060(void);
void ovl01_refresh_active_unit_budget(void);
void ovl01_clear_active_unit_order(void);
void ovl01_routine_10b4(void);
void ovl01_mark_active_unit_waiting(void);
void ovl01_routine_0f0c(void);
void ovl01_routine_100c(void);
void ovl01_routine_1114(void);
void ovl01_routine_0fb4(void);
void ovl01_routine_0fe4(void);
void ovl01_routine_0f84(void);
void ovl01_routine_103c(void);
void ovl01_routine_10d8(void);
int16_t ovl01_routine_0f90(int16_t tile_x, int16_t tile_y);
void ovl01_routine_10fc(void);
void ovl01_routine_0ef4(void);
void ovl01_routine_0f60(void);
void ovl01_routine_0fd8(void);
void ovl01_routine_1000(void);
void ovl01_routine_1090(void);
void ovl01_routine_1108(void);
void ovl01_routine_0f24(void);
void ovl01_routine_0f54(void);
void ovl01_routine_0f18(void);
void ovl01_routine_0f78(int16_t command_id);
int16_t ovl01_routine_0ff0(void);
int16_t ovl01_routine_0f30(void);
int16_t ovl01_routine_0fa8(void);
int16_t ovl01_routine_1048(void);
void ovl01_routine_1084(int16_t cursor_id);
void ovl01_routine_10a8(void);
int16_t ovl01_routine_10cc(void);
void ovl01_routine_0fcc(void);
int16_t ovl01_routine_1030(void);
int16_t ovl01_routine_1078(void);
void ovl01_routine_10f0(void);
void ovl01_dispatch_active_unit_order(void);
void ovl01_run_turn_selection(void);

void ovl01_publish_build_version(void) {
    ovl_23_thunk_0416(0, ovl01_build_version_text);
    ovl_23_thunk_0416(1, ovl01_build_date_text);
}

void ovl01_show_landfall_message(void) {
    dispatch_flag_action(1);
    ovl01_status_message_index = 0;
    ovl01_read_city_search(
        ovl01_game_file,
        ovl01_key_landho,
        Player[ovl01_active_nation_word].country,
        23
    );
    crt_strcpy(Player[ovl01_active_nation_word].country, ovl01_dialog_input_buf);
    if ((ovl01_options_lo & 0x80u) != 0) {
        ovl01_status_text_dialog(ovl01_key_landho_tip, 0);
    }
}

void ovl01_show_unit_tutorial(void) {
    int16_t unit_idx;
    int16_t nation;
    int16_t ux;
    int16_t uy;
    int16_t site_ok;
    int16_t best_cargo;
    int16_t good_tiles;
    int16_t i;
    int16_t nx;
    int16_t ny;
    int16_t terrain;
    int16_t resource;
    int16_t region;
    int16_t has_native_contact;
    int16_t prof;
    int16_t can_clear_tip;
    int16_t forest_count;

    unit_idx = active_unit;
    if (Unit[unit_idx].order != 0) {
        return;
    }
    if (unit_idx < 0 || unit_idx >= (int16_t)unit_count) {
        return;
    }
    nation = (int16_t)(Unit[unit_idx].owner & 0x0Fu);
    if (nation != display_lookup_primary_index) {
        return;
    }
    ux = (int16_t)Unit[unit_idx].x;
    uy = (int16_t)Unit[unit_idx].y;
    if (check_bounds_2d(ux, uy) == 0) {
        return;
    }

    if (turn == 0 && difficulty == 0 && (ovl01_tutorial_flags_6 & 0x10u) == 0) {
        draw_related_18628(0, ovl01_unit_type_descs[Unit[unit_idx].type].name_id);
        ovl01_status_text_dialog(ovl01_key_tip_first_turn, 0);
        ovl01_tutorial_flags_6 |= 0x10u;
        return;
    }

    if ((ovl01_tutorial_flags_7 & 0x40u) == 0 && (int16_t)turn < 20 &&
        Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18 &&
        Unit[unit_idx].holds_occupied == 0 &&
        Unit[unit_idx].next_unit_idx < 0 && Unit[unit_idx].prev_unit_idx < 0) {
        draw_related_18628(0, ovl01_unit_type_descs[Unit[unit_idx].type].name_id);
        draw_related_18628(1, ovl01_nation_name_ids[nation]);
        ovl01_status_text_dialog(ovl01_key_tip_ship, 0);
        ovl01_tutorial_flags_7 |= 0x40u;
        return;
    }

    if ((ovl01_tutorial_flags_0 & 0x01u) == 0 && (int16_t)turn < 20 &&
        Unit[unit_idx].type == 2 && wagon_train_limit_by_nation[nation] == 0 &&
        check_tile_is_ocean(ux, uy) == 0) {
        ovl01_status_text_dialog(ovl01_key_tip_pioneer, 3);
        ovl01_tutorial_flags_0 |= 0x01u;
        return;
    }

    if ((ovl01_tutorial_flags_0 & 0x02u) == 0 && (int16_t)turn < 20 &&
        check_tile_is_ocean(ux, uy) == 0 && Unit[unit_idx].type == 1) {
        ovl01_status_text_dialog(ovl01_key_tip_soldier, 1);
        ovl01_tutorial_flags_0 |= 0x02u;
        return;
    }

    if ((int16_t)turn < 40 && (ovl01_tutorial_flags_0 & 0x08u) == 0 &&
        Unit[unit_idx].type == 0) {
        int16_t col = find_colony_at_coords_validated(ux, uy);
        if (col >= 0) {
            ovl_23_thunk_0416(0, Colony[col].name);
            ovl01_status_text_dialog(ovl01_key_tip_colonist, 5);
            ovl01_tutorial_flags_0 |= 0x08u;
            return;
        }
    }

    if ((ovl01_tutorial_flags_6 & 0x40u) == 0 &&
        wagon_train_limit_by_nation[nation] == 0 &&
        Unit[unit_idx].type == 2) {
        int16_t coastal;
        site_ok = 1;
        terrain = get_terrain_type_ex(ux, uy);
        if (terrain == 25 || terrain == 26 || terrain == 27 || terrain == 28) {
            site_ok = 0;
        }
        if (find_nearest_colony(Unit[unit_idx].x, Unit[unit_idx].y, -1, -1) >= 0 &&
            nearest_colony_distance == 1) {
            site_ok = 0;
        }
        coastal = find_best_adjacent_terrain(Unit[unit_idx].x, Unit[unit_idx].y);
        if (coastal != 0) {
            coastal = (screen_read_c_nibble(best_adjacent_x, best_adjacent_y) == 1) ? 1 : 0;
        }
        if (coastal == 0) {
            site_ok = 0;
        }
        if (site_ok != 0) {
            best_cargo = -1;
            good_tiles = 0;
            for (i = 0; i < 9; ++i) {
                ny = (int16_t)y_offsets[i] + uy;
                nx = (int16_t)x_offsets[i] + ux;
                terrain = get_terrain_type_ex(nx, ny);
                if (ovl01_terrain_props[terrain].has_yield != 0) {
                    ++good_tiles;
                }
                resource = get_tile_resource_type(nx, ny);
                if (resource != -1) {
                    switch (resource) {
                    case 2:
                        if (best_cargo < 0) {
                            best_cargo = 0;
                        }
                        break;
                    case 3:
                        best_cargo = 3;
                        break;
                    case 4:
                        best_cargo = 2;
                        break;
                    case 5:
                        best_cargo = 1;
                        break;
                    case 6:
                    case 13:
                        best_cargo = 6;
                        break;
                    case 8:
                    case 9:
                        best_cargo = 4;
                        break;
                    case 10:
                        if (best_cargo < 0) {
                            best_cargo = 5;
                        }
                        break;
                    case 12:
                        best_cargo = 7;
                        break;
                    default:
                        break;
                    }
                }
            }
            region = find_colony_at_tile(ux, uy);
            if (region > 0 && ovl01_region_tile_counts[region] < 7) {
                ++good_tiles;
            }
            if (best_cargo >= 0 && good_tiles >= 5) {
                draw_related_18628(0, ovl01_cargo_name_ids[best_cargo]);
                ovl01_status_text_dialog(ovl01_key_tip_site, 3);
                ovl01_tutorial_flags_6 |= 0x40u;
                return;
            }
        }
    }

    if ((ovl01_tutorial_flags_7 & 0x08u) == 0 && Unit[unit_idx].type == 0 &&
        (Unit[unit_idx].profession == 28 || Unit[unit_idx].profession == 25)) {
        has_native_contact = 0;
        for (i = 0; i < 8; ++i) {
            if (((uint8_t)colony_flag_byte_get(nation, i + 4) & 0x20u) != 0) {
                has_native_contact = 1;
            }
        }
        if (has_native_contact != 0) {
            prof = (int16_t)(int8_t)Unit[unit_idx].profession;
            if (prof == 28) {
                prof = 19;
            }
            draw_related_18628(0, ovl01_profession_names[prof].name_id);
            ovl01_status_text_dialog(ovl01_key_tip_native_skill, 5);
            ovl01_tutorial_flags_7 |= 0x08u;
            return;
        }
    }

    if ((ovl01_tutorial_flags_7 & 0x10u) == 0 && Unit[unit_idx].type == 2) {
        if (find_nearest_colony(ux, uy, -1, -1) >= 0 &&
            nearest_colony_distance == 1 &&
            current_colony->nation == (uint8_t)nation &&
            ((uint8_t)screen_read_b(ux, uy) & 0x0Au) == 0) {
            terrain = get_terrain_type_ex(ux, uy);
            if ((terrain >= 8 && terrain < 16) ||
                (terrain >= 16 && terrain < 24) ||
                terrain == 27 || terrain == 28) {
                ovl01_status_text_dialog(ovl01_key_tip_road, 3);
                ovl01_tutorial_flags_7 |= 0x10u;
                return;
            }
        }
    }

    if ((ovl01_tutorial_flags_7 & 0x20u) == 0 && Unit[unit_idx].type == 2) {
        if (find_nearest_colony(ux, uy, -1, -1) >= 0 &&
            nearest_colony_distance == 1 &&
            current_colony->nation == (uint8_t)nation &&
            ((uint8_t)screen_read_b(ux, uy) & 0x40u) == 0) {
            terrain = get_terrain_type_ex(ux, uy);
            can_clear_tip = ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24)) ? 1 : 0;
            forest_count = 0;
            if ((terrain & 7) < 2 || (terrain & 7) > 5) {
                can_clear_tip = 0;
            }
            if ((int16_t)turn < 16) {
                can_clear_tip = 0;
            }
            for (i = 0; i < 8; ++i) {
                int16_t adj_terrain;
                ny = (int16_t)y_offsets[i] + (int16_t)current_colony->y;
                nx = (int16_t)x_offsets[i] + (int16_t)current_colony->x;
                adj_terrain = get_terrain_type_ex(nx, ny);
                if (adj_terrain >= 2 && adj_terrain <= 5) {
                    can_clear_tip = 0;
                }
                if ((adj_terrain >= 8 && adj_terrain < 16) ||
                    (adj_terrain >= 16 && adj_terrain < 24)) {
                    ++forest_count;
                }
            }
            if (forest_count < 2) {
                can_clear_tip = 0;
            }
            if (can_clear_tip != 0 || (terrain >= 2 && terrain <= 5)) {
                ovl01_status_text_dialog(ovl01_key_tip_clear, 3);
                ovl01_tutorial_flags_7 |= 0x20u;
                return;
            }
        }
    }

    if ((ovl01_tutorial_flags_0 & 0x80u) == 0 &&
        Unit[unit_idx].type == 0 &&
        Unit[unit_idx].profession == 27) {
        ovl01_status_text_dialog(ovl01_key_tip_convert, 4);
        ovl01_tutorial_flags_0 |= 0x80u;
    }
}

void ovl01_routine_0f48(void) {
    int16_t tile_x;
    int16_t tile_y;

    for (tile_x = viewport_left; tile_x <= viewport_right; ++tile_x) {
        for (tile_y = viewport_top; tile_y <= viewport_bottom; ++tile_y) {
            ovl01_draw_tile_label(tile_x, tile_y, (int16_t)(ovl01_screen_read_word(tile_x, tile_y) & 15u), 15);
        }
    }
    wait_for_input_event();
    ovl_21_thunk_0E1C(1);
}

void ovl01_routine_0fc0(void) {
    uint8_t buf[80];
    int16_t nation = ovl01_view_nation_word;
    int16_t idx;

    for (idx = 0; idx < 64; ++idx) {
        struct Ovl01DebugMarker *m = &ovl01_debug_markers[nation][idx];
        if ((uint8_t)m->color != 0xFFu) {
            ovl01_draw_tile_label((int16_t)m->x, (int16_t)m->y, (int16_t)m->value, (int16_t)m->color + 1);
        }
    }
    wait_for_input_event();
    ovl_21_thunk_0E1C(1);

    for (idx = 1; idx < 15; ++idx) {
        buf[0] = 0;
        append_int_to_buf(buf, idx);
        ovl_dispatch_58(buf);
        ovl_dispatch_5E(buf);
        append_int_to_buf(buf, ovl01_region_tile_counts[idx]);
        ovl_dispatch_60(buf);
        ovl_dispatch_50(buf);
        append_int_to_buf(buf, (int16_t)ovl01_nation_region_table[(nation << 4) + idx]);
        ovl_dispatch_50(buf);
        append_padded_int_to_buf(buf, (int16_t)ovl01_region_flags[idx]);
        ovl01_draw_colored_text(buf, 5, (int16_t)(idx * 6 + 10), 15);
    }

    load_and_draw_image(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
    ovl_21_thunk_0E1C(1);
}

void ovl01_report_debug_counts(void) {
    ovl01_options_lo &= 0xF4u;
    advance_turn_inner_18B9E(0, (uint32_t)(int32_t)(int16_t)unit_count);
    advance_turn_inner_18B9E(1, (uint32_t)(int32_t)(int16_t)colony_count);
    ovl_23_thunk_0998(ovl01_debug_file_91d, 0, ovl01_debug_section_922);
}

void ovl01_configure_unit_menu_items(void) {
    ovl01_unit_selection_mode = 1;
    if (active_unit >= 0) {
        ovl_21_thunk_09BA(Unit[active_unit].x, Unit[active_unit].y, 1, 1, 1);
    }
    ovl01_menu_enable_all_items(ovl01_menu_dialog);
    ovl01_menu_show_all_items(ovl01_menu_dialog);
    ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x301, 1);
    ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x330, 1);
    ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x302, 1);
    ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x304, 1);
    ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x310, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x331, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x303, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x310, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x311, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x312, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x313, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x314, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x315, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x316, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x317, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x323, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x320, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x321, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x322, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x0FF, 1);
    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x100, 1);
}

void ovl01_routine_10c0(int16_t unit_index, int16_t *can_found_colony, int16_t *is_pioneer) {
    if (get_colony_owner_status(unit_index) >= 0) {
        *can_found_colony = 1;
    }
    if (Unit[unit_index].type == 2) {
        *is_pioneer = 1;
    }
}

void ovl01_routine_10e4(void) {
    int16_t unit_idx = active_unit;
    int16_t ux;
    int16_t uy;
    uint8_t terrain;
    int16_t can_found = 0;
    int16_t is_pioneer = 0;

    if (ovl01_unit_selection_mode != 0) {
        return;
    }

    ovl01_menu_enable_all_items(ovl01_menu_dialog);
    ovl01_menu_show_all_items(ovl01_menu_dialog);

    ux = (int16_t)Unit[unit_idx].x;
    uy = (int16_t)Unit[unit_idx].y;
    terrain = (uint8_t)get_terrain_type_ex(ux, uy);

    if (get_colony_owner_status(unit_idx) >= 0) {
        ovl01_routine_10c0(unit_idx, &can_found, &is_pioneer);
    }

    ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x317, 1);

    if (can_found == 0) {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x310, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x311, 1);
    } else if (find_colony_at_coords_validated(ux, uy) >= 0) {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x310, 1);
    } else {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x311, 1);
        if (Unit[unit_idx].profession == 27) {
            ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x310, 1);
        }
    }

    if (is_pioneer == 0) {
        ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x312, 1);
        ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x313, 1);
        ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x314, 1);
    }

    if ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24)) {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x313, 1);
    } else {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x312, 1);
    }

    if (terrain == 27 || terrain == 28) {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x313, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x312, 1);
    }

    if (Unit[active_unit].type >= 13 && Unit[active_unit].type <= 18) {
        if (terrain != 26) {
            ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x323, 1);
        }
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x321, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x302, 1);
    } else {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x323, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x320, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x303, 1);
    }

    if (ovl01_unit_type_descs[Unit[active_unit].type].cargo_capacity != 0) {
        if (get_indian_nation_at_tile(ux, uy) < 0) {
            ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x315, 1);
            ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x316, 1);
        }
        if (Unit[active_unit].holds_occupied == 0) {
            ovl01_menu_set_item_disabled(ovl01_menu_dialog, 0x331, 1);
        }
    } else {
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x315, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x316, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x322, 1);
        ovl01_menu_set_item_hidden(ovl01_menu_dialog, 0x331, 1);
    }
}

int16_t ovl01_routine_0f9c(int16_t force_next) {
    int16_t auto_order = 0;
    int16_t should_scroll = ((uint16_t)ovl01_unit_selection_mode >= 1u) ? 1 : 0;

    if (active_unit >= 0) {
        ovl01_unit_flash_enabled = 0;
        calc_unit_explore_and_reveal(active_unit);
        ovl_21_thunk_09BA(Unit[active_unit].x, Unit[active_unit].y, 1, 1, 1);
        ovl01_unit_flash_enabled = 1;
    }

    if (check_unit_is_attackable() == 0 || force_next != 0) {
        int16_t order;
        recall_unit_to_tile(find_next_visible_unit(active_unit));
        order = (int16_t)Unit[active_unit].order;
        if (order == 5 || order == 6 || order == 8 || order == 9) {
            should_scroll = 0;
            auto_order = 1;
        } else {
            should_scroll = 1;
        }
    }

    if (active_unit >= 0) {
        ovl01_unit_selection_mode = 0;
        ovl01_end_of_turn_flag = 0;
        if (auto_order == 0 && check_bounds_2d(Unit[active_unit].x, Unit[active_unit].y) != 0) {
            set_viewport_target(Unit[active_unit].x, Unit[active_unit].y);
            if (should_scroll != 0) {
                check_viewport_scroll(viewport_target_x, viewport_target_y, viewport_target_x, viewport_target_y, 0);
            }
        }
        ovl01_routine_10e4();
    } else {
        ovl01_end_of_turn_flag = 1;
        ovl01_configure_unit_menu_items();
        if (ovl01_had_active_unit_this_turn != 0 && (ovl01_options_hi & 0x08u) == 0) {
            turn_processing = 0;
        }
    }

    if (active_unit >= 0 && (ovl01_options_lo & 0x80u) != 0) {
        ovl01_show_unit_tutorial();
    }
    return auto_order;
}

void ovl01_set_viewport_scroll_mode(int16_t mode) {
    if (mode < 0) {
        mode = 0;
    }
    if (mode > 3) {
        mode = 3;
    }
    ovl01_zoom_level = mode;
    ovl01_calculate_viewport_geometry();
    if (check_viewport_scroll(viewport_target_x, viewport_target_y, viewport_target_x, viewport_target_y, 0) == 0) {
        ovl_21_thunk_0E1C(1);
    }
}

void ovl01_routine_1060(void) {
    ovl01_routine_0f9c(1);
}

void ovl01_refresh_active_unit_budget(void) {
    update_unit_field_02(active_unit);
}

void ovl01_clear_active_unit_order(void) {
    Unit[active_unit].order = 0;
}

void ovl01_routine_10b4(void) {
    uint8_t buf[80];
    int16_t unit_idx = active_unit;
    struct Ovl23Dialog *dialog;
    int16_t hold_idx;
    int16_t cargo_type;
    int16_t cargo_amount;
    int16_t choice;

    if (Unit[unit_idx].holds_occupied == 0) {
        ovl01_status_message_index = -1;
        return;
    }

    ovl01_status_message_index = 0;
    dialog = ovl_23_thunk_1182__far_191F_0182(ovl01_key_overboard, 0, ovl01_game_file);
    if (dialog == 0) {
        ovl01_status_message_index = -1;
        return;
    }

    ovl_23_thunk_1176__far_191F_0176(dialog, ovl01_find_nth_string(ovl01_str_id_cancel), 99);

    for (hold_idx = 0; hold_idx < (int16_t)Unit[unit_idx].holds_occupied; ++hold_idx) {
        cargo_type = get_sorted_pos(unit_idx, hold_idx);
        buf[0] = 0;
        cargo_amount = get_nibble(unit_idx, hold_idx);
        append_int_to_buf(buf, cargo_amount);
        ovl_dispatch_50(buf);
        ovl01_append_unit_type_format(buf, ovl01_cargo_name_ids[cargo_type]);
        ovl_23_thunk_1176__far_191F_0176(dialog, buf, (int16_t)(hold_idx + 1));
    }

    choice = ovl_23_thunk_116A__far_191F_016A(dialog);
    if (choice > 0 && choice != 99) {
        sorted_list_reindex(unit_idx, choice - 1);
    }

    ovl01_status_message_index = -1;
}

void ovl01_mark_active_unit_waiting(void) {
    Unit[active_unit].order = 1;
}

void ovl01_routine_0f0c(void) {
    int16_t unit_idx = active_unit;
    int16_t nation = (int16_t)(Unit[unit_idx].owner & 0x0Fu);
    int16_t ux = (int16_t)Unit[unit_idx].x;
    int16_t uy = (int16_t)Unit[unit_idx].y;
    int16_t warning_tribe = -1;
    int16_t dir;

    if (Unit[unit_idx].type < 13 || Unit[unit_idx].type > 18) {
        for (dir = 0; dir < 8; ++dir) {
            int16_t nx = (int16_t)x_offsets[dir] + ux;
            int16_t ny = (int16_t)y_offsets[dir] + uy;
            int16_t tribe;
            if (check_bounds_2d(nx, ny) == 0) {
                continue;
            }
            if (check_tile_is_ocean(nx, ny) != 0) {
                continue;
            }
            tribe = get_indian_nation_at_tile(nx, ny);
            if (tribe < 0 || tribe == nation) {
                continue;
            }
            if (((uint8_t)colony_flag_byte_get(nation, tribe) & 0x40u) != 0) {
                warning_tribe = tribe;
                break;
            }
        }

        if (warning_tribe >= 0) {
            ovl_23_thunk_0438(0, get_type_value_a_cached(warning_tribe));
            if (ovl01_status_text_dialog(ovl01_key_fortify_war, 1) != 2) {
                return;
            }
            ovl01_tribe_policy_bytes[warning_tribe * 316 + nation] |= 2u;
            colony_flag_and_clear(nation, warning_tribe, 64);
        }
    }

    decode_sound_flags(88);
    Unit[unit_idx].order = 5;
    Unit[unit_idx].aux_16 = 0;
    update_unit_field_02(unit_idx);
}

void ovl01_routine_100c(void) {
    int16_t unit_idx = active_unit;
    int16_t ux = (int16_t)Unit[unit_idx].x;
    int16_t uy = (int16_t)Unit[unit_idx].y;
    int16_t region = find_colony_at_tile(ux, uy);
    int16_t terrain = get_terrain_type_ex(ux, uy);
    int16_t price;
    struct Ovl23Dialog *dialog;
    int16_t choice;

    if (((uint8_t)screen_read_b(ux, uy) & 0x40u) != 0) {
        ovl01_status_text_dialog(ovl01_key_already_cleared, 3);
        return;
    }

    if (get_indian_nation_at_tile(ux, uy) < 0 &&
        ovl_11_thunk_0D84(ux, uy, -1, region) >= 0 &&
        colony_ship_type_get(current_colony_id) >= nearest_colony_distance &&
        ((uint8_t)colony_flag_byte_get(current_colony_id_plus4, ovl01_active_nation_word) & 0x40u) != 0 &&
        ((uint8_t)screen_read_b(ux, uy) & 0x10u) == 0 &&
        ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24))) {
        draw_related_18628(0, get_type_value_b_cached(current_colony_id_plus4));
        price = ovl_11_thunk_0D78(ovl01_current_village_index, ovl01_active_nation_word, ux, uy);
        if (price > 0) {
            ovl_23_thunk_09AE(1, (int32_t)price);
            dialog = ovl_23_thunk_1182__far_191F_0182(ovl01_key_indianforest, 0, ovl01_game_file);
            if (dialog == 0) {
                return;
            }
            if (ovl01_get_colony_treasury_i32(ovl01_active_nation_word) < (int32_t)price) {
                ovl01_set_dialog_choice_flag_two(dialog, 2, 1);
            }
            ovl01_dialog_tribe_context = (int16_t)current_colony_id;
            choice = ovl_23_thunk_116A__far_191F_016A(dialog);
            ovl01_free_dialog(dialog);
            if (choice == 1) {
                Unit[unit_idx].order = 0;
                update_unit_field_02(unit_idx);
                return;
            }
            if (choice == 2) {
                set_map_layer_bit(ux, uy, 16, 1);
                ++ovl01_current_colony_row[5];
                ovl01_deduct_colony_gold(ovl01_active_nation_word, (int32_t)price);
                ovl_23_thunk_119C__far_191F_019C(ovl01_key_bought_forest, (int16_t)current_colony_id);
            }
        }
    }

    Unit[unit_idx].order = 8;
    ovl_08_thunk_11C2__far_191F_01C2(unit_idx);
}

void ovl01_routine_1114(void) {
    int16_t unit_idx = active_unit;
    int16_t ux = (int16_t)Unit[unit_idx].x;
    int16_t uy = (int16_t)Unit[unit_idx].y;
    int16_t region = find_colony_at_tile(ux, uy);
    int16_t village;
    int16_t price;
    struct Ovl23Dialog *dialog;
    int16_t choice;

    if (((uint8_t)screen_read_b(ux, uy) & 0x0Au) != 0) {
        ovl01_status_text_dialog(ovl01_key_already_road, 3);
        return;
    }

    if (get_indian_nation_at_tile(ux, uy) < 0) {
        village = ovl_11_thunk_0D84(ux, uy, -1, region);
        if (village >= 0 &&
            colony_ship_type_get(current_colony_id) >= nearest_colony_distance &&
            ((uint8_t)colony_flag_byte_get(current_colony_id_plus4, ovl01_active_nation_word) & 0x40u) != 0 &&
            ((uint8_t)screen_read_b(ux, uy) & 0x10u) == 0) {
            draw_related_18628(0, get_type_value_b_cached(current_colony_id_plus4));
            price = ovl_11_thunk_0D78(village, ovl01_active_nation_word, ux, uy);
            if (price > 0) {
                ovl_23_thunk_09AE(1, (int32_t)price);
                dialog = ovl_23_thunk_1182__far_191F_0182(ovl01_key_indianroad, 0, ovl01_game_file);
                if (dialog == 0) {
                    return;
                }
                if (ovl01_get_colony_treasury_i32(ovl01_active_nation_word) < (int32_t)price) {
                    ovl01_set_dialog_choice_flag_two(dialog, 2, 1);
                }
                ovl01_dialog_tribe_context = (int16_t)current_colony_id;
                choice = ovl_23_thunk_116A__far_191F_016A(dialog);
                ovl01_free_dialog(dialog);
                if (choice == 1) {
                    Unit[unit_idx].order = 0;
                    update_unit_field_02(unit_idx);
                    return;
                }
                if (choice == 2) {
                    ++ovl01_current_colony_row[5];
                    ovl01_deduct_colony_gold(ovl01_active_nation_word, (int32_t)price);
                    set_map_layer_bit(ux, uy, 16, 1);
                    ovl_23_thunk_119C__far_191F_019C(ovl01_key_bought_road, (int16_t)current_colony_id);
                }
            }
        }
    }

    Unit[unit_idx].order = 9;
    ovl_08_thunk_1216__far_191F_0216(unit_idx);
}

void ovl01_routine_0fb4(void) {
    if ((ovl01_options_lo & 0x01u) != 0) {
        turn_overlay_dialog(ovl01_key_europenotleave_97b);
        return;
    }
    ovl_08_thunk_1208__far_191F_0208();
    show_unit_info_a(active_unit);
}

void ovl01_routine_0fe4(void) {
    int16_t unit_idx = active_unit;
    int16_t colony_idx = find_colony_at_coords_validated(Unit[unit_idx].x, Unit[unit_idx].y);
    int16_t orig_unit = unit_idx;
    int16_t nation;
    int16_t site_score;
    int16_t has_forest;
    int16_t i;
    int16_t coastal;

    if ((ovl01_options_lo & 0x01u) != 0) {
        ovl01_status_text_dialog(ovl01_key_nocolonieseither, 1);
        return;
    }

    nation = (int16_t)(Unit[orig_unit].owner & 0x0Fu);
    if (((int16_t)colony_count >= 48 || ovl01_nation_colony_counts[nation] >= 38) && colony_idx < 0) {
        turn_overlay_dialog(ovl01_key_toomanycolonies);
        return;
    }

    if (colony_idx >= 0) {
        if (Colony[colony_idx].nation == active_nation) {
            if (ovl01_enter_colony_or_join(colony_idx, orig_unit) == 0) {
                ovl_21_thunk_0E1C(1);
            }
        }
        return;
    }

    if (check_tile_is_ocean(Unit[orig_unit].x, Unit[orig_unit].y) != 0) {
        ovl01_status_text_dialog(ovl01_key_seacolony, 0);
        return;
    }

    if (find_nearest_colony(Unit[unit_idx].x, Unit[unit_idx].y, -1, -1) >= 0 &&
        nearest_colony_distance == 1) {
        ovl_23_thunk_0416(0, current_colony->name);
        ovl01_status_text_dialog(ovl01_key_toonear, 5);
        return;
    }

    if (get_terrain_type_ex(Unit[unit_idx].x, Unit[unit_idx].y) == 27) {
        ovl01_status_text_dialog(ovl01_key_toomountain, 3);
        return;
    }

    site_score = 0;
    has_forest = 0;
    for (i = 0; i < 9; ++i) {
        int16_t nx = (int16_t)Unit[unit_idx].x + (int16_t)x_offsets[i];
        int16_t ny = (int16_t)Unit[unit_idx].y + (int16_t)y_offsets[i];
        int16_t scan = find_unit_at_tile(nx, ny);
        int16_t t;
        while (scan >= 0) {
            if (Unit[scan].order == 7) {
                ovl01_status_text_dialog(ovl01_key_toonearbuild, 3);
                return;
            }
            scan = get_unit_prev_idx(scan);
        }
        unit_idx = active_unit;
        t = get_terrain_type_ex(nx, ny);
        if (t != 25 && t != 26 && t != 1 && t != 24 && get_european_at_tile(nx, ny) < 0) {
            ++site_score;
        }
        if (get_tile_resource_type(nx, ny) != -1) {
            ++site_score;
        }
        if ((t >= 8 && t < 16) || (t >= 16 && t < 24)) {
            has_forest = 1;
        }
    }

    coastal = find_best_adjacent_terrain(Unit[unit_idx].x, Unit[unit_idx].y);
    if (coastal != 0) {
        coastal = (screen_read_c_nibble(best_adjacent_x, best_adjacent_y) == 1) ? 1 : 0;
    }
    if (coastal == 0 && ovl01_status_text_dialog(ovl01_key_inland_warn, 3) != 2) {
        return;
    }

    if (difficulty < 2) {
        if (site_score < 4 && ovl01_status_text_dialog(ovl01_key_poor_site_warn, 3) != 2) {
            return;
        }
        if (has_forest == 0 && ovl01_status_text_dialog(ovl01_key_no_wood_warn, 3) != 2) {
            return;
        }
    }

    Unit[unit_idx].order = 7;
    ovl_08_thunk_11FA__far_191F_01FA(unit_idx);
}

void ovl01_routine_0f84(void) {
    int16_t unit_idx = active_unit;
    int16_t colony = find_colony_at_coords_validated(Unit[unit_idx].x, Unit[unit_idx].y);

    if (colony < 0) {
        return;
    }
    select_colony(colony);
    if (ovl_08_thunk_11DE__far_191F_01DE(unit_idx) == 0) {
        turn_overlay_init_display(1, 0);
    }
}

void ovl01_routine_103c(void) {
    int16_t unit_idx = active_unit;
    int16_t colony = find_colony_at_coords_validated(Unit[unit_idx].x, Unit[unit_idx].y);

    if (colony < 0) {
        return;
    }
    select_colony(colony);
    if (ovl_08_thunk_11D0__far_191F_01D0(unit_idx, 0) == 0) {
        turn_overlay_init_display(1, 0);
    }
}

void ovl01_routine_10d8(void) {
    int16_t tile_owner = (int16_t)(int8_t)read_visitor_nibble_hi(viewport_target_x, viewport_target_y);
    int16_t unit_idx;

    if ((ovl01_options_hi & 0x20u) == 0 && tile_owner != ovl01_view_nation_word) {
        return;
    }

    unit_idx = find_unit_at_tile(viewport_target_x, viewport_target_y);
    if (ovl01_unit_selection_mode == 0) {
        unit_idx = active_unit;
    }

    if (unit_idx >= 0) {
        if (Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18) {
            int16_t stack_count;
            disband_excess_sea_units(unit_idx);
            stack_count = get_unit_type_capability(unit_idx, 2);
            move_and_continue_unit(unit_idx, viewport_target_x, viewport_target_y);
            if (stack_count > 1) {
                ovl01_status_text_dialog(ovl01_key_ship_unloaded, 0);
                return;
            }
        }
        draw_related_18628(0, ovl01_unit_type_descs[Unit[unit_idx].type].name_id);
        if (turn_overlay_dialog(ovl01_key_suredisband_a01) != 1) {
            return;
        }
        remove_unit(unit_idx);
        ovl_21_thunk_0E1C(1);
        if (unit_idx <= active_unit) {
            if (unit_idx < active_unit) {
                --active_unit;
            }
            if ((int16_t)unit_count <= active_unit) {
                recall_unit_to_tile(0);
            }
            if ((int16_t)unit_count < 1) {
                ovl01_configure_unit_menu_items();
                return;
            }
            if (ovl01_unit_selection_mode == 0) {
                update_viewport_position(Unit[active_unit].x, Unit[active_unit].y, 1);
            }
        }
        return;
    }

    if ((ovl01_options_hi & 0x20u) != 0) {
        int16_t col = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
        if (col >= 0) {
            ovl_23_thunk_0416(0, Colony[col].name);
            if (turn_overlay_dialog(ovl01_key_suredisband_a0d) == 1) {
                ovl_03_thunk_1254__far_191F_0254(col);
                ovl_21_thunk_0E1C(1);
            }
            return;
        }
        {
            int16_t village = ovl_11_thunk_09F0(viewport_target_x, viewport_target_y);
            if (village >= 0) {
                ovl_12_thunk_1248__far_191F_0248(village);
                ovl_21_thunk_0E1C(1);
            }
        }
    }
}

int16_t ovl01_routine_0f90(int16_t tile_x, int16_t tile_y) {
    uint8_t buf[80];
    int16_t status = 1;
    int16_t count = 0;
    struct Ovl23Dialog *dialog = 0;
    int16_t head_unit;
    int16_t chosen_unit;

    head_unit = find_unit_at_tile(tile_x, tile_y);
    if (head_unit < 0) {
        return status;
    }
    if ((Unit[head_unit].owner & 0x0Fu) != (uint8_t)ovl01_active_nation_word) {
        return status;
    }

    promote_unit_in_stack(head_unit, 0);
    head_unit = find_unit_list_tail(head_unit);

    if (Unit[head_unit].prev_unit_idx < 0 &&
        (check_unit_can_be_damaged() != 0 || Unit[head_unit].order != 0)) {
        Unit[head_unit].order = 0;
        chosen_unit = head_unit;
    } else {
        int16_t item_id = 1;
        int16_t cur = head_unit;
        int16_t pick;

        dialog = ovl01_create_dialog(0x800, ovl01_dialog_theme_ptr);
        if (dialog == 0) {
            return status;
        }
        dialog->text_spacing = 0;
        dialog->choice_offset = 2;
        dialog->flags |= 0x82u;

        while (cur >= 0 && count < 10) {
            int16_t owner = (int16_t)(Unit[cur].owner & 0x0Fu);
            int16_t owner_status;
            crt_far_strcpy(buf, ovl01_find_nth_string(ovl01_nation_adj_ids[owner]));
            ovl_dispatch_50(buf);
            crt_far_strcat(buf, ovl01_find_nth_string(ovl01_unit_type_descs[Unit[cur].type].name_id));
            owner_status = get_colony_owner_status(cur);
            if (owner_status >= 0) {
                uint16_t prof_str_id;
                crt_strcat(buf, ovl01_str_open_paren);
                if (Unit[cur].profession == (uint8_t)owner_status) {
                    prof_str_id = ovl01_str_id_specialist;
                } else if (Unit[cur].profession == 28) {
                    prof_str_id = ovl01_str_id_free_colonist;
                } else {
                    prof_str_id = ovl01_profession_names[(int8_t)Unit[cur].profession].name_id;
                }
                crt_far_strcat(buf, ovl01_find_nth_string(prof_str_id));
                crt_strcat(buf, ovl01_str_close_paren);
            }
            ovl_23_thunk_1230__far_191F_0230(dialog, ovl01_unit_sprite_sheet, (uint16_t)cur, buf, (uint16_t)item_id);
            ++item_id;
            cur = get_unit_prev_idx(cur);
            ++count;
        }

        ovl01_set_dialog_portrait_frame(dialog, ovl01_unit_sprite_sheet, 19);
        pick = ovl_23_thunk_116A__far_191F_016A(dialog);
        if (pick < 1) {
            ovl01_free_dialog(dialog);
            return status;
        }

        chosen_unit = head_unit;
        while (pick > 1) {
            chosen_unit = get_unit_prev_idx(chosen_unit);
            --pick;
        }
    }

    if (active_unit >= 0) {
        ovl01_unit_flash_enabled = 0;
        ovl_21_thunk_09BA(Unit[active_unit].x, Unit[active_unit].y, 1, 1, 1);
        ovl01_unit_flash_enabled = 1;
    }

    recall_unit_to_tile(chosen_unit);
    if (active_unit >= 0) {
        Unit[active_unit].order = 0;
    }
    ovl01_routine_0f9c(0);
    status = 0;

    if (dialog != 0) {
        ovl01_free_dialog(dialog);
    }
    return status;
}

void ovl01_routine_10fc(void) {
    int16_t unit_idx = active_unit;
    int16_t colony = ovl_18_thunk_12F8__far_191F_02F8((uint8_t)unit_idx, (uint8_t)-1, 1, 0);

    if (colony == 999) {
        if ((ovl01_options_lo & 0x01u) != 0) {
            turn_overlay_dialog(ovl01_key_europenotleave_a1e);
            return;
        }
        ovl_08_thunk_12EA__far_191F_02EA(unit_idx);
        return;
    }
    if (colony < 0) {
        return;
    }
    select_colony(colony);
    Unit[unit_idx].order = 3;
    Unit[unit_idx].goto_x = current_colony->x;
    Unit[unit_idx].goto_y = current_colony->y;
}

void ovl01_routine_0ef4(void) {
    int16_t unit_idx;
    int16_t route_class;
    int16_t route_index;
    int16_t route_stop;
    int16_t stop;

    if (trade_route_count == 0) {
        ovl01_status_text_dialog(ovl01_key_no_trade_routes, 0);
        return;
    }

    unit_idx = active_unit;
    if (Unit[unit_idx].type >= 13 && Unit[unit_idx].type <= 18) {
        route_class = 2;
    } else {
        route_class = 1;
    }

    route_index = ovl_18_thunk_12DC__far_191F_02DC((uint8_t)route_class, (uint8_t)get_unit_field15_lo(unit_idx), ovl01_key_pick_route);
    if (route_index < 0) {
        return;
    }

    if (get_unit_field15_lo(unit_idx) != route_index) {
        set_unit_field15_lo(unit_idx, route_index);
        set_unit_field15_hi(unit_idx, 0);
    }

    route_stop = get_unit_field15_hi(unit_idx);
    ovl_18_thunk_12CE__far_191F_02CE((uint8_t)route_index);
    stop = ovl_18_thunk_12C0__far_191F_02C0((uint8_t)route_stop);
    if (stop < 0) {
        return;
    }

    set_unit_field15_hi(unit_idx, stop);
    Unit[unit_idx].order = 2;
    ovl_08_thunk_12B2__far_191F_02B2(unit_idx, 1);
}

void ovl01_routine_0f60(void) {
    int16_t display_mode;
    int16_t key_code;
    int16_t nation;

    for (display_mode = 0; display_mode <= 3; ++display_mode) {
        terrain_display_mode = display_mode;
        nation = (ovl01_debug_reveal_all != 0) ? -1 : ovl01_view_nation_word;
        ovl01_render_terrain_mode(nation);
        ovl_21_thunk_1296__far_191F_0296();
        ovl_21_thunk_1288__far_191F_0288();
    }

    terrain_display_mode = 0;
    key_code = ovl01_read_event();
    if ((ovl01_ctype_flags[key_code] & 2u) != 0) {
        key_code -= 32;
    }

    if (key_code == 72) {
        for (display_mode = 2; display_mode >= 0; --display_mode) {
            terrain_display_mode = display_mode;
            nation = (ovl01_debug_reveal_all != 0) ? -1 : ovl01_view_nation_word;
            ovl01_render_terrain_mode(nation);
            ovl_21_thunk_1296__far_191F_0296();
            ovl_21_thunk_1288__far_191F_0288();
        }
    }

    ovl_21_thunk_0E1C(1);
}

void ovl01_routine_0fd8(void) {
    ovl01_debug_memory_arena = ovl_31_thunk_127A__far_191F_027A();
    ovl01_debug_memory_dialog = *(int32_t *)(ovl01_debug_dialog_bytes + 0x4A);
    ovl01_debug_memory_heap = (int32_t)(uint16_t)crt_sbrk_helper();
    ovl01_debug_memory_stack = (int32_t)(int16_t)stack_measure_usage();
    ovl01_debug_memory_work = (int32_t)(uint16_t)ovl01_heap_mark_27b2;
    ovl_23_thunk_0998(ovl01_debug_memory_file, 0, ovl01_debug_memory_section);
}

void ovl01_routine_1000(void) {
    int16_t found_idx = -1;
    int16_t idx;

    if (ovl01_read_city_search(ovl01_game_file, ovl01_city_search_key, ovl01_city_search_text, 23) != 0) {
        return;
    }

    for (idx = 0; found_idx < 0 && idx < (int16_t)colony_count; ++idx) {
        select_colony(idx);
        if (crt_stricmp(ovl01_dialog_input_buf, current_colony->name) != 0) {
            continue;
        }
        if (ovl01_view_nation_word < 4) {
            uint16_t seen = (uint8_t)ovl01_screen_read_word(current_colony->x, current_colony->y);
            uint16_t mask = (uint16_t)(16u << view_nation);
            if ((seen & mask) == 0 && ovl01_debug_reveal_all == 0) {
                continue;
            }
        }
        found_idx = idx;
    }

    if (found_idx >= 0) {
        ovl01_configure_unit_menu_items();
        update_viewport_position(current_colony->x, current_colony->y, 0);
        return;
    }

    draw_display_viewport_inner_18606(0, ovl01_dialog_input_buf);
    turn_overlay_dialog(ovl01_key_nocity);
}

void ovl01_routine_1090(void) {
    ovl_23_thunk_126E__far_191F_026E();
    ovl_23_thunk_1262__far_191F_0262(1, (ovl01_options_hi & 0x80u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(2, (ovl01_options_hi & 0x40u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(3, (ovl01_options_hi & 0x10u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(4, (ovl01_options_hi & 0x08u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(5, (ovl01_options_hi & 0x04u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(6, (ovl01_options_hi & 0x02u) != 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(7, (ovl01_options_hi & 0x01u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(8, (ovl01_options_lo & 0x80u) != 0 ? 1 : 0);

    turn_overlay_dialog(ovl01_key_gameoptions);
    game_options &= 0x207Fu;

    if (ovl_23_thunk_1306__far_191F_0306(1) != 0) ovl01_options_hi |= 0x80u;
    if (ovl_23_thunk_1306__far_191F_0306(2) != 0) ovl01_options_hi |= 0x40u;
    if (ovl_23_thunk_1306__far_191F_0306(3) != 0) ovl01_options_hi |= 0x10u;
    if (ovl_23_thunk_1306__far_191F_0306(4) != 0) ovl01_options_hi |= 0x08u;
    if (ovl_23_thunk_1306__far_191F_0306(5) != 0) ovl01_options_hi |= 0x04u;
    if (ovl_23_thunk_1306__far_191F_0306(6) != 0) ovl01_options_hi |= 0x02u;
    if (ovl_23_thunk_1306__far_191F_0306(7) == 0) ovl01_options_hi |= 0x01u;
    if (ovl_23_thunk_1306__far_191F_0306(8) != 0) ovl01_options_lo |= 0x80u;

    ovl01_palette_cycling_disabled = ((ovl01_options_hi & 0x01u) == 0) ? 1 : 0;
    if (ovl01_palette_cycling_disabled == 0) {
        ovl01_upload_vga_palette(ovl01_vga_saved_palette);
    }
}

void ovl01_routine_1108(void) {
    ovl_23_thunk_126E__far_191F_026E();
    ovl_23_thunk_1262__far_191F_0262(1, (ovl01_colony_options_lo & 0x02u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(2, (ovl01_colony_options_lo & 0x01u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(3, (ovl01_colony_options_lo & 0x80u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(4, (ovl01_colony_options_lo & 0x40u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(5, (ovl01_colony_options_lo & 0x20u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(6, (ovl01_colony_options_lo & 0x10u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(7, (ovl01_colony_options_lo & 0x08u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(8, (ovl01_colony_options_lo & 0x04u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(9, (ovl01_colony_options_hi & 0x01u) == 0 ? 1 : 0);
    ovl_23_thunk_1262__far_191F_0262(10, (ovl01_colony_options_hi & 0x02u) == 0 ? 1 : 0);

    turn_overlay_dialog(ovl01_key_colonyoptions);
    ovl01_colony_options_word &= 0xFC00u;

    if (ovl_23_thunk_1306__far_191F_0306(1) == 0) ovl01_colony_options_lo |= 0x02u;
    if (ovl_23_thunk_1306__far_191F_0306(2) == 0) ovl01_colony_options_lo |= 0x01u;
    if (ovl_23_thunk_1306__far_191F_0306(3) == 0) ovl01_colony_options_lo |= 0x80u;
    if (ovl_23_thunk_1306__far_191F_0306(4) == 0) ovl01_colony_options_lo |= 0x40u;
    if (ovl_23_thunk_1306__far_191F_0306(5) == 0) ovl01_colony_options_lo |= 0x20u;
    if (ovl_23_thunk_1306__far_191F_0306(6) == 0) ovl01_colony_options_lo |= 0x10u;
    if (ovl_23_thunk_1306__far_191F_0306(7) == 0) ovl01_colony_options_lo |= 0x08u;
    if (ovl_23_thunk_1306__far_191F_0306(8) == 0) ovl01_colony_options_lo |= 0x04u;
    if (ovl_23_thunk_1306__far_191F_0306(9) == 0) ovl01_colony_options_hi |= 0x01u;
    if (ovl_23_thunk_1306__far_191F_0306(10) == 0) ovl01_colony_options_hi |= 0x02u;
}

void ovl01_routine_0f24(void) {
    int16_t option;

    ovl_23_thunk_126E__far_191F_026E();
    ovl_23_thunk_1262__far_191F_0262(1, audio_paused);
    ovl_23_thunk_1262__far_191F_0262(2, audio_enabled);
    ovl_23_thunk_1262__far_191F_0262(3, ovl01_audio_option_3);
    turn_overlay_dialog(ovl01_key_soundoptions);

    audio_paused = (int16_t)ovl_23_thunk_1306__far_191F_0306(1);
    audio_enabled = (int16_t)ovl_23_thunk_1306__far_191F_0306(2);
    option = (int16_t)ovl_23_thunk_1306__far_191F_0306(3);
    ovl01_audio_option_3 = option;

    ovl01_tutorial_flags_6 &= 0xF1u;
    if (audio_paused != 0) ovl01_tutorial_flags_6 |= 0x02u;
    if (audio_enabled != 0) ovl01_tutorial_flags_6 |= 0x04u;
    if (option != 0) ovl01_tutorial_flags_6 |= 0x08u;

    if (audio_enabled == 0 || audio_paused == 0 || option == 0) {
        atexit_push_or_dispatch();
    }
}

void ovl01_routine_0f54(void) {
    int16_t current_choice = 0;
    int16_t selected_track = 0;
    struct Ovl23Dialog *dialog;
    int16_t sub_choice;

    switch (music_track) {
    case 0x20: current_choice = 1; break;
    case 0x21: current_choice = 2; break;
    case 0x22: current_choice = 3; break;
    case 0x23: current_choice = 4; break;
    case 0x24: current_choice = 5; break;
    case 0x25: current_choice = 6; break;
    case 0x26: current_choice = 7; break;
    case 0x27: current_choice = 8; break;
    case 0x39: current_choice = 9; break;
    case 0x38: current_choice = 10; break;
    case 0x3A: current_choice = 11; break;
    case 0x3B: current_choice = 12; break;
    case 0x28: case 0x29: case 0x2A: case 0x2B: case 0x2C: case 0x2D:
        current_choice = 13;
        break;
    case 0x2E: case 0x2F: case 0x30: case 0x31:
        current_choice = 14;
        break;
    case 0x32: case 0x33: case 0x35: case 0x36:
        current_choice = 15;
        break;
    default:
        break;
    }

    dialog = ovl_23_thunk_1182__far_191F_0182(ovl01_key_pickmusic, (uint16_t)current_choice, ovl01_game_file);
    if (dialog == 0) {
        return;
    }
    if (current_choice != 0) {
        ovl_23_thunk_133C__far_191F_033C(dialog, current_choice, 1);
    }

    current_choice = ovl_23_thunk_116A__far_191F_016A(dialog);
    ovl01_free_dialog(dialog);

    if (current_choice <= 0) {
        return;
    }

    switch (current_choice) {
    case 1: selected_track = 0x20; break;
    case 2: selected_track = 0x21; break;
    case 3: selected_track = 0x22; break;
    case 4: selected_track = 0x23; break;
    case 5: selected_track = 0x24; break;
    case 6: selected_track = 0x25; break;
    case 7: selected_track = 0x26; break;
    case 8: selected_track = 0x27; break;
    case 9: selected_track = 0x39; break;
    case 10: selected_track = 0x38; break;
    case 11: selected_track = 0x3A; break;
    case 12: selected_track = 0x3B; break;
    case 13:
        sub_choice = turn_overlay_dialog(ovl01_key_music_group_a);
        if (sub_choice != 0) {
            selected_track = (int16_t)(sub_choice + 0x28);
        }
        break;
    case 14:
        sub_choice = turn_overlay_dialog(ovl01_key_music_group_b);
        if (sub_choice != 0) {
            selected_track = (int16_t)(sub_choice + 0x2D);
        }
        break;
    case 15:
        sub_choice = turn_overlay_dialog(ovl01_key_music_group_c);
        if (sub_choice > 2) {
            ++sub_choice;
        }
        if (sub_choice != 0) {
            selected_track = (int16_t)(sub_choice + 0x31);
        }
        break;
    default:
        break;
    }

    if (selected_track != 0) {
        music_track = (uint16_t)selected_track;
        decode_sound_flags(selected_track);
    }
}

void ovl01_routine_0f18(void) {
    int16_t option_index;

    ovl_23_thunk_126E__far_191F_026E();
    for (option_index = 0; option_index < 7; ++option_index) {
        uint16_t mask = (uint16_t)(1u << (uint8_t)option_index);
        ovl_23_thunk_1262__far_191F_0262((uint16_t)(option_index + 1), (int16_t)(ovl01_debug_option_mask & (int16_t)mask));
    }

    ovl_23_thunk_0998(ovl01_debug_options_file, 0, ovl01_debug_options_section);

    ovl01_debug_option_mask = 0;
    for (option_index = 0; option_index < 7; ++option_index) {
        uint16_t enabled = (ovl_23_thunk_1306__far_191F_0306((uint16_t)(option_index + 1)) >= 1u) ? 1u : 0u;
        ovl01_debug_option_mask |= (int16_t)(enabled << (uint8_t)option_index);
    }
}

void ovl01_routine_0f78(int16_t command_id) {
    int16_t choice;
    int16_t target_nation;
    int16_t spawned_unit;
    int16_t unit_type;

    switch (command_id) {
    case 1:
        ovl01_routine_1090();
        break;
    case 2:
        ovl01_routine_1108();
        break;
    case 3:
        ovl01_routine_0f24();
        break;
    case 4:
        ovl01_routine_0f54();
        break;
    case 26:
        ovl_26_thunk_132E__far_191F_032E();
        break;
    case 27: {
        int16_t res = ovl_26_thunk_1320__far_191F_0320();
        if (res == 0) {
            init_display_and_redraw();
        } else if (res == 2) {
            ovl01_session_active = 0;
        }
        break;
    }
    case 28:
        ovl_06_thunk_1312__far_191F_0312();
        break;
    case 30:
        if (ovl_23_thunk_0998(ovl01_key_retire_confirm, 0, ovl01_game_file) == 1) {
            if ((ovl01_options_lo & 0x10u) == 0) {
                advance_turn_inner_18764();
            }
            ovl01_session_active = 0;
        }
        break;
    case 31:
        if (ovl_23_thunk_0998(ovl01_key_quit_confirm, 0, ovl01_game_file) == 1) {
            ovl01_session_active = 0;
        }
        break;
    case 32:
        if (ovl01_unit_selection_mode == 0) {
            update_viewport_position(viewport_target_x, viewport_target_y, 1);
        } else {
            ovl01_routine_0f9c(0);
        }
        break;
    case 33:
        ovl01_configure_unit_menu_items();
        break;
    case 34:
        if ((ovl01_options_lo & 0x01u) != 0 && ovl01_debug_reveal_all == 0) {
            turn_overlay_dialog(ovl01_key_europe_war_block);
        } else if (ovl01_debug_reveal_all != 0) {
            ovl01_status_message_index = 4;
            choice = ovl_23_thunk_0998(
                ovl01_debug_europe_file,
                (uint16_t)(ovl01_view_nation_word + 1),
                ovl01_debug_europe_section
            );
            if (choice > 0) {
                ovl01_select_europe_screen(choice - 1, -1);
            }
        } else if (ovl01_debug_reveal_nation >= 0) {
            ovl01_select_europe_screen(ovl01_debug_reveal_nation, -1);
        } else {
            ovl01_select_europe_screen(ovl01_active_nation_word, -1);
        }
        break;
    case 35:
        ovl01_routine_1000();
        break;
    case 36:
        ovl01_set_viewport_scroll_mode(ovl01_zoom_level - 1);
        break;
    case 37:
        ovl01_set_viewport_scroll_mode(ovl01_zoom_level + 1);
        break;
    case 38:
    case 39:
    case 40:
    case 41:
        ovl01_set_viewport_scroll_mode(41 - command_id);
        break;
    case 42:
        ovl01_routine_0f60();
        break;
    case 43:
        update_viewport_position(viewport_target_x, viewport_target_y, 1);
        break;
    case 64:
        if (ovl01_view_nation_word < 4) {
            uint16_t seen = (uint8_t)ovl01_screen_read_word(viewport_target_x, viewport_target_y);
            uint16_t mask = (uint16_t)(16u << view_nation);
            if ((seen & mask) == 0 && ovl01_debug_reveal_all == 0) {
                break;
            }
        }
        ovl_22_thunk_1428__far_191F_0428(get_terrain_type_ex(viewport_target_x, viewport_target_y));
        init_display_and_redraw();
        break;
    case 65:
    case 66:
    case 67:
    case 68:
    case 69:
    case 70:
    case 71:
    case 72:
    case 73:
        target_nation = ovl01_view_nation_word;
        if (ovl01_debug_reveal_all != 0) {
            ovl01_status_message_index = 5;
            choice = ovl_23_thunk_0998(
                ovl01_debug_report_file,
                (uint16_t)(target_nation + 1),
                ovl01_debug_report_section
            );
            target_nation = choice - 1;
        }
        if (target_nation >= 0) {
            if (command_id == 72) ovl_05_thunk_141A__far_191F_041A(target_nation);
            if (command_id == 65) ovl_05_thunk_140C__far_191F_040C(target_nation);
            if (command_id == 66) ovl_05_thunk_13FE__far_191F_03FE(target_nation);
            if (command_id == 67) ovl_05_thunk_13F0__far_191F_03F0(target_nation);
            if (command_id == 68) ovl_05_thunk_13E2__far_191F_03E2(target_nation);
            if (command_id == 69) ovl_05_thunk_13D4__far_191F_03D4(target_nation);
            if (command_id == 70) ovl_05_thunk_13C6__far_191F_03C6(target_nation);
            if (command_id == 71) ovl_05_thunk_13B8__far_191F_03B8(target_nation);
            if (command_id == 73) {
                if ((ovl01_options_hi & 0x20u) != 0) {
                    advance_turn_inner_18764();
                } else {
                    ovl_05_thunk_13AA__far_191F_03AA(1);
                }
            }
            init_display_and_redraw();
        }
        break;
    case 80:
        ovl_18_thunk_138E__far_191F_038E((uint8_t)-1);
        break;
    case 81:
        ovl_18_thunk_139C__far_191F_039C();
        break;
    case 82:
        ovl_18_thunk_1380__far_191F_0380();
        break;
    case 98:
        if ((int16_t)unit_count >= 300) {
            break;
        }
        target_nation = ovl01_active_nation_word;
        spawned_unit = -1;
        do {
            ovl01_status_message_index = 1;
            if ((ovl01_options_lo & 0x01u) != 0) {
                choice = ovl_23_thunk_0998(ovl01_debug_unit_war_file, 0, ovl01_debug_unit_war_section);
            } else {
                choice = ovl_23_thunk_0998(ovl01_debug_unit_file, 0, ovl01_debug_unit_section);
            }
            switch (choice) {
            case 1:
                spawned_unit = ovl01_create_unit(0, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 2:
                spawned_unit = ovl01_create_unit(2, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 3:
                spawned_unit = ovl01_create_unit(1, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 4:
                spawned_unit = ovl01_create_unit(3, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 5:
                spawned_unit = ovl01_create_unit(5, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 6:
                spawned_unit = ovl01_create_unit(11, target_nation, viewport_target_x, viewport_target_y);
                break;
            case 7:
                spawned_unit = ovl01_create_unit(12, target_nation, viewport_target_x, viewport_target_y);
                Unit[spawned_unit].colony_id = (uint8_t)find_nearest_colony(viewport_target_x, viewport_target_y, target_nation, -1);
                break;
            case 8:
                spawned_unit = ovl01_create_unit(10, target_nation, viewport_target_x, viewport_target_y);
                Unit[spawned_unit].profession = 1;
                break;
            case 9:
                ovl01_status_message_index = 0;
                choice = ovl_23_thunk_0998(ovl01_debug_ship_file, 0, ovl01_debug_ship_section);
                if (choice > 0) {
                    spawned_unit = ovl01_create_unit(choice + 12, target_nation, viewport_target_x, viewport_target_y);
                }
                break;
            case 10:
            case 11:
            case 12:
            case 13:
                if ((ovl01_options_lo & 0x01u) == 0) {
                    if (ovl_11_thunk_0D84(viewport_target_x, viewport_target_y, -1, -1) >= 0) {
                        spawned_unit = ovl01_create_unit(choice + 9, current_colony_id_plus4, viewport_target_x, viewport_target_y);
                    }
                } else {
                    target_nation = (choice >= 12) ? display_lookup_secondary_index : display_lookup_primary_index;
                    unit_type = 0;
                    if (choice == 10) unit_type = 9;
                    if (choice == 11) unit_type = 7;
                    if (choice == 12) unit_type = 6;
                    if (choice == 13) unit_type = 8;
                    spawned_unit = ovl01_create_unit(unit_type, target_nation, viewport_target_x, viewport_target_y);
                }
                break;
            case 14:
                ovl01_status_message_index = 2;
                if ((ovl01_options_lo & 0x01u) == 0) {
                    target_nation = ovl_23_thunk_0998(ovl01_debug_owner_file, 0, ovl01_debug_owner_section) - 1;
                    if (target_nation < 0) {
                        target_nation = ovl01_active_nation_word;
                    }
                } else {
                    target_nation = ovl_23_thunk_0998(ovl01_debug_owner_war_file, 0, ovl01_debug_owner_war_section) - 1;
                    if (target_nation == 1) {
                        target_nation = display_lookup_secondary_index;
                    } else {
                        target_nation = display_lookup_primary_index;
                    }
                }
                break;
            default:
                break;
            }
        } while (choice == 14);
        if (spawned_unit >= 0) {
            Unit[spawned_unit].owner |= 0xF0u;
        }
        ovl_21_thunk_0E1C(1);
        break;
    case 99:
        ovl01_routine_0f18();
        break;
    case 101: {
        int16_t default_item = (ovl01_debug_reveal_all != 0 || ovl01_debug_reveal_nation >= 0) ? 6 : 5;
        ovl01_status_message_index = 3;
        choice = ovl_23_thunk_0998(ovl01_debug_reveal_file, (uint16_t)default_item, ovl01_debug_reveal_section);
        ovl01_debug_reveal_all = (choice == 5) ? 1 : 0;
        ovl01_debug_reveal_nation = (choice >= 5) ? -1 : (choice - 1);
        if (ovl01_debug_reveal_all != 0) {
            ovl01_options_hi &= 0x7Fu;
        }
        if (ovl01_debug_reveal_nation >= 0) {
            ovl01_view_nation_word = ovl01_debug_reveal_nation;
        }
        ovl_21_thunk_0E1C(1);
        break;
    }
    case 102: {
        int16_t p;
        ovl01_status_message_index = 3;
        choice = ovl_23_thunk_0998(ovl01_debug_human_file, 0, ovl01_debug_human_section);
        if (choice == 0) {
            break;
        }
        --choice;
        for (p = 0; p < 4; ++p) {
            Player[p].control = 1;
        }
        if (choice < 4) {
            Player[choice].control = 0;
            display_lookup_primary_index = choice;
            ovl01_active_nation_word = choice;
            ovl01_view_nation_word = choice;
            ovl_21_thunk_0E1C(1);
        } else if (ovl_23_thunk_0998(ovl01_debug_ai_only_file, 0, ovl01_debug_ai_only_section) == 1) {
            ovl01_quit_to_title_flag = 1;
        }
        break;
    }
    case 103: {
        int16_t active_tribes = 0;
        int16_t t;
        struct Ovl23Dialog *dialog;
        for (t = 0; t < 8; ++t) {
            if ((ovl01_native_tribes[t].flags & 0x80u) != 0) {
                ++active_tribes;
            }
        }
        if (active_tribes < 8) {
            dialog = ovl01_create_dialog(0x800, ovl01_dialog_theme_ptr);
            if (dialog != 0) {
                for (t = 0; t < 8; ++t) {
                    if ((ovl01_native_tribes[t].flags & 0x80u) == 0) {
                        ovl_23_thunk_1176__far_191F_0176(
                            dialog,
                            ovl01_find_nth_string(get_type_value_a_cached(t + 4)),
                            t + 1
                        );
                    }
                }
                choice = ovl_23_thunk_116A__far_191F_016A(dialog);
                ovl01_free_dialog(dialog);
                if (choice > 0) {
                    ovl_12_thunk_1442__far_191F_0442(choice - 1);
                }
            }
        }
        ovl_21_thunk_0E1C(1);
        break;
    }
    case 104:
        if (ovl01_rebel_percent_word < 75 || (ovl01_tutorial_flags_1 & 0x80u) != 0) {
            ovl01_rebel_percent_word = 75;
            if (display_lookup_secondary_index < 0) {
                ovl_06_thunk_1364__far_191F_0364();
            }
        } else if ((ovl01_options_lo & 0x01u) == 0) {
            ovl_06_thunk_1356__far_191F_0356();
        } else if ((ovl01_options_lo & 0x02u) == 0) {
            ovl_06_thunk_1348__far_191F_0348();
        } else {
            ovl01_options_lo |= 0x20u;
            ovl_23_thunk_0998(ovl01_debug_indep_file, 0, ovl01_debug_indep_section);
        }
        break;
    case 105:
        if (ovl_23_thunk_1436__far_191F_0436(ovl01_debug_sound_file, 1, ovl01_debug_sound_section) == 0) {
            decode_sound_flags(ovl01_debug_sound_id);
        }
        break;
    case 106:
        ovl01_routine_0fd8();
        break;
    case 107:
        ovl01_routine_0fc0();
        break;
    case 108:
        ovl01_routine_0f48();
        break;
    case 111:
        ovl01_report_debug_counts();
        break;
    case 112:
    case 113:
    case 114:
    case 115:
    case 116:
    case 117:
    case 118:
    case 119:
        ovl_22_thunk_1372__far_191F_0372(command_id - 112);
        init_display_and_redraw();
        break;
    case 0x300:
        ovl01_routine_0f90(viewport_target_x, viewport_target_y);
        break;
    case 0x301:
        ovl01_routine_1060();
        break;
    case 0x302:
    case 0x303:
        ovl01_routine_0f0c();
        break;
    case 0x304:
        ovl01_mark_active_unit_waiting();
        break;
    case 0x310:
    case 0x311:
        ovl01_routine_0fe4();
        break;
    case 0x312:
    case 0x313:
        ovl01_routine_100c();
        break;
    case 0x314:
        ovl01_routine_1114();
        break;
    case 0x315:
        ovl01_routine_0f84();
        break;
    case 0x316:
        ovl01_routine_103c();
        break;
    case 0x320:
    case 0x321:
        ovl01_routine_10fc();
        break;
    case 0x322:
        ovl01_routine_0ef4();
        break;
    case 0x323:
        ovl01_routine_0fb4();
        break;
    case 0x330:
        ovl01_refresh_active_unit_budget();
        break;
    case 0x331:
        ovl01_routine_10b4();
        break;
    case 0x332:
        ovl01_routine_10d8();
        break;
    default:
        break;
    }

    ovl01_routine_10e4();
}

int16_t ovl01_routine_0ff0(void) {
    int16_t handled = 1;
    int16_t move_dir = -1;
    int16_t cheat_advanced = 0;
    int16_t key = ovl01_last_key;
    int16_t new_x;
    int16_t new_y;

    switch (key) {
    case 0x111: /* Alt-W */
    case 0x117: /* Alt-I */
    case 0x125: /* Alt-K */
    case 0x131: /* Alt-N */
        if ((ovl01_options_hi & 0x20u) != 0) {
            ovl_10_thunk_145C__far_191F_045C(ovl01_menu_dialog, 6, 1);
            setup_display_buffer(1);
            ovl01_options_hi ^= 0x20u;
        } else if (ovl01_cheat_key_stage == 0) {
            if (key == 0x111) {
                ++ovl01_cheat_key_stage;
                cheat_advanced = 1;
            }
        } else if (ovl01_cheat_key_stage == 1) {
            if (key == 0x117) {
                ++ovl01_cheat_key_stage;
                cheat_advanced = 1;
            }
        } else if (key == 0x131) {
            ovl_10_thunk_145C__far_191F_045C(ovl01_menu_dialog, 6, (ovl01_options_hi & 0x20u) != 0 ? 1 : 0);
            setup_display_buffer(1);
            ovl01_options_hi ^= 0x20u;
        }
        break;

    case 0x11:  /* Ctrl-Q */
    case 0x18:  /* Ctrl-X */
    case 0x1B:  /* Escape */
    case 0x110: /* Alt-Q */
    case 0x12D: /* Alt-X */
        if (turn_overlay_dialog(ovl01_key_dosyes) == 1) {
            ovl01_session_active = 0;
        }
        break;

    case '8':
        new_y = ovl01_scroll_y_tile - 1;
        if (new_y < 0) new_y = 0;
        ovl01_scroll_y_tile = new_y;
        update_viewport_position(ovl01_scroll_x_tile, new_y, 1);
        break;

    case '2':
        new_y = ovl01_scroll_y_tile + 1;
        if (new_y > (int16_t)map_size_y - 1) new_y = (int16_t)map_size_y - 1;
        ovl01_scroll_y_tile = new_y;
        update_viewport_position(ovl01_scroll_x_tile, new_y, 1);
        break;

    case '4':
        new_x = ovl01_scroll_x_tile - 1;
        if (new_x < 0) new_x = 0;
        ovl01_scroll_x_tile = new_x;
        update_viewport_position(new_x, ovl01_scroll_y_tile, 1);
        break;

    case '6':
        new_x = ovl01_scroll_x_tile + 1;
        if (new_x > (int16_t)map_size_x - 1) new_x = (int16_t)map_size_x - 1;
        ovl01_scroll_x_tile = new_x;
        update_viewport_position(new_x, ovl01_scroll_y_tile, 1);
        break;

    case '9':
        new_y = ovl01_scroll_y_tile - ovl01_scroll_page_step;
        if (new_y < 0) new_y = 0;
        ovl01_scroll_y_tile = new_y;
        update_viewport_position(ovl01_scroll_x_tile, new_y, 1);
        break;

    case '3':
        new_y = ovl01_scroll_y_tile + ovl01_scroll_page_step;
        if (new_y > (int16_t)map_size_y - 1) new_y = (int16_t)map_size_y - 1;
        ovl01_scroll_y_tile = new_y;
        update_viewport_position(ovl01_scroll_x_tile, new_y, 1);
        break;

    case '7':
        new_x = ovl01_scroll_x_tile - ovl01_scroll_page_step;
        if (new_x < 0) new_x = 0;
        ovl01_scroll_x_tile = new_x;
        update_viewport_position(new_x, ovl01_scroll_y_tile, 1);
        break;

    case '1':
        new_x = ovl01_scroll_x_tile + ovl01_scroll_page_step;
        if (new_x > (int16_t)map_size_x - 1) new_x = (int16_t)map_size_x - 1;
        ovl01_scroll_x_tile = new_x;
        update_viewport_position(new_x, ovl01_scroll_y_tile, 1);
        break;

    case 0x148: move_dir = 0; break; /* Up */
    case 0x149: move_dir = 1; break; /* PgUp */
    case 0x14D: move_dir = 2; break; /* Right */
    case 0x151: move_dir = 3; break; /* PgDn */
    case 0x150: move_dir = 4; break; /* Down */
    case 0x14F: move_dir = 5; break; /* End */
    case 0x14B: move_dir = 6; break; /* Left */
    case 0x147: move_dir = 7; break; /* Home */

    default:
        handled = 0;
        break;
    }

    if (cheat_advanced == 0) {
        ovl01_cheat_key_stage = 0;
    }

    if (move_dir >= 0) {
        if (ovl01_unit_selection_mode == 0) {
            ovl_07_thunk_144E__far_191F_044E((int16_t)x_offsets[move_dir], (int16_t)y_offsets[move_dir]);
        } else {
            scroll_viewport_by_direction(move_dir);
        }
        handled = 1;
    }

    ovl01_routine_10e4();
    return handled;
}

int16_t ovl01_routine_0f30(void) {
    int16_t colony;

    if (ovl01_last_key != 13) {
        return 0;
    }
    colony = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
    if (colony >= 0 && (Colony[colony].nation == view_nation || ovl01_debug_reveal_all != 0)) {
        ovl01_open_colony(colony);
    }
    return 1;
}

int16_t ovl01_routine_0fa8(void) {
    if (ovl01_last_key == 13) {
        int16_t colony = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
        if (colony >= 0 && (Colony[colony].nation == view_nation || ovl01_debug_reveal_all != 0)) {
            ovl01_open_colony(colony);
            return 1;
        }
        if (ovl01_end_of_turn_flag != 0) {
            turn_processing = 0;
        }
        return 1;
    }
    if (ovl01_last_key == 32) {
        if (ovl01_end_of_turn_flag != 0) {
            turn_processing = 0;
            return 1;
        }
        ovl01_routine_0f9c(0);
        if (ovl01_unit_selection_mode == 1) {
            turn_processing = 0;
        }
        return 1;
    }
    return 0;
}

int16_t ovl01_routine_1048(void) {
    int16_t region = 0;

    if (mouse_x >= 0 && mouse_y >= 8 &&
        mouse_x < ovl01_map_pixel_width && mouse_y < ovl01_map_pixel_height + 8) {
        region = 1;
    }
    if (mouse_x >= 0xFC && mouse_y >= 9 && mouse_x < 0x134 && mouse_y < 48) {
        region = 2;
    }
    if (check_rect_contains_07E8(0xF1, 50, 79, 0x96) != 0) {
        region = 3;
    }
    return region;
}

void ovl01_routine_1084(int16_t cursor_id) {
    render_cursor_to_buffer(cursor_id, ovl01_cursor_sprite_lo, ovl01_cursor_sprite_hi);
}

void ovl01_routine_10a8(void) {
    ovl01_routine_1084(1);
}

int16_t ovl01_routine_10cc(void) {
    int16_t action_taken = 0;
    uint32_t now;
    int16_t tile_size;
    int16_t tile_x;
    int16_t tile_y;

    if (ovl01_mouse_hover_region != ovl01_mouse_press_region) {
        return 0;
    }

    now = get_timer_count_indirect();
    if (mouse_new_press != 0) {
        ovl01_drag_move_active = 0;
        ovl01_mouse_press_tick = now;
        ovl01_routine_10a8();
    }

    if (mouse_any_event == 0) {
        ovl01_routine_10e4();
        return action_taken;
    }

    if (ovl01_unit_selection_mode == 0 && mouse_button_selector != 0 && ovl01_drag_move_active == 0) {
        ovl01_configure_unit_menu_items();
    }

    if (ovl01_unit_selection_mode == 0 && (int32_t)(now - ovl01_mouse_press_tick) > 20) {
        ovl01_drag_move_active = 1;
        ovl01_routine_1084(2);
    }

    tile_size = (int16_t)(16 >> ovl01_tile_shift);
    tile_x = (int16_t)(mouse_x / tile_size) - ovl01_viewport_origin_x + viewport_left;
    tile_y = (int16_t)((mouse_y - 8) / tile_size) - ovl01_viewport_origin_y + viewport_top;

    if (ovl01_unit_selection_mode == 1 && (tile_x != viewport_target_x || tile_y != viewport_target_y)) {
        if (ovl01_cursor_visible != 0) {
            render_viewport_cursor();
        }
        set_viewport_target(tile_x, tile_y);
        render_viewport_cursor();
        ovl_09_thunk_055E(1, 0);
    }

    if (mouse_click_event != 0 && ovl01_drag_move_active != 0) {
        int16_t unit_idx = active_unit;
        int16_t dx = tile_x - (int16_t)Unit[unit_idx].x;
        int16_t dy = tile_y - (int16_t)Unit[unit_idx].y;
        int16_t abs_dx = (dx > 0) ? dx : (int16_t)(-dx);
        int16_t abs_dy = (dy > 0) ? dy : (int16_t)(-dy);

        action_taken = 1;
        ovl01_routine_10a8();

        if (abs_dx <= 1 && abs_dy <= 1 && (dx != 0 || dy != 0)) {
            int16_t step_x = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
            int16_t step_y = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
            ovl_07_thunk_144E__far_191F_044E(step_x, step_y);
        } else {
            Unit[unit_idx].order = 3;
            Unit[unit_idx].goto_x = (uint8_t)tile_x;
            Unit[unit_idx].goto_y = (uint8_t)tile_y;
        }
    }

    if (mouse_click_event != 0 && ovl01_drag_move_active == 0) {
        int16_t expect_cursor = (ovl01_unit_selection_mode == 0) ? 1 : 0;
        if (expect_cursor == ovl01_cursor_visible) {
            render_viewport_cursor();
        }
        if (mouse_button_selector == 0) {
            int16_t col = find_colony_at_coords_validated(tile_x, tile_y);
            if (col >= 0 && (Colony[col].nation == view_nation || ovl01_debug_reveal_all != 0)) {
                ovl_02_thunk_0608(col);
                action_taken = 1;
            } else {
                int16_t u = find_unit_at_tile(tile_x, tile_y);
                if (u >= 0 && (Unit[u].owner & 0x0Fu) == (uint8_t)ovl01_view_nation_word) {
                    ovl01_routine_0f90(tile_x, tile_y);
                    action_taken = 1;
                }
            }
        }
        if (action_taken == 0) {
            update_viewport_position(tile_x, tile_y, 1);
        }
    }

    ovl01_routine_10e4();
    return action_taken;
}

void ovl01_routine_0fcc(void) {
    int16_t tx;
    int16_t ty;

    if (mouse_click_event == 0) {
        return;
    }
    ty = (int16_t)((mouse_y - 9) + ovl01_minimap_origin_y);
    tx = (int16_t)clamp_value((int16_t)((mouse_x - 252) + ovl01_minimap_origin_x), 1, (int16_t)(map_size_x - 2));
    ty = (int16_t)clamp_value(ty, 1, (int16_t)(map_size_y - 2));
    if (tx != ovl01_scroll_x_tile || ty != ovl01_scroll_y_tile) {
        update_viewport_position(tx, ty, 1);
    }
}

int16_t ovl01_routine_1030(void) {
    int16_t click_processed = 0;

    if (ovl01_mouse_hover_region != ovl01_mouse_press_region || mouse_click_event == 0) {
        return 0;
    }
    click_processed = 1;
    if (ovl01_cursor_visible != 0) {
        render_viewport_cursor();
    }
    if (ovl01_end_of_turn_flag != 0) {
        turn_processing = 0;
    } else if (ovl01_unit_selection_mode == 1) {
        ovl01_routine_0f9c(0);
    } else {
        ovl01_configure_unit_menu_items();
    }
    render_viewport_cursor();
    return click_processed;
}

int16_t ovl01_routine_1078(void) {
    int16_t click_result = 0;
    int16_t cursor_mode = ovl01_routine_1048();

    ovl01_mouse_hover_region = cursor_mode;
    if (mouse_new_press != 0) {
        ovl01_mouse_press_region = cursor_mode;
    }
    if (mouse_any_event == 0) {
        return 0;
    }

    switch (ovl01_mouse_press_region) {
    case 1:
        click_result = ovl01_routine_10cc();
        break;
    case 2:
        ovl01_routine_0fcc();
        break;
    case 3:
        click_result = ovl01_routine_1030();
        break;
    default:
        break;
    }
    return click_result;
}

void ovl01_routine_10f0(void) {
    int16_t done = 0;
    int16_t alt_was_held;
    int16_t alt_now;
    int16_t has_key;

    if (ovl01_unit_selection_mode == 0) {
        ovl01_had_active_unit_this_turn = 1;
    }

    ovl01_cursor_blink_deadline = get_timer_count_indirect() + 20u;
    ovl01_cursor_visible = (ovl01_unit_selection_mode == 0) ? 1 : 0;
    render_viewport_cursor();
    ovl01_set_music_driver();

    alt_was_held = (ovl01_bios_kbd_flags & 0x08u) != 0 ? 8 : 0;

    while (done == 0) {
        select_music_for_state();
        ovl01_current_tick = get_timer_count_indirect();
        poll_mouse_input_state();
        has_key = keyboard_buffer_has_key();

        if (has_key != 0 || ovl_10_thunk_147E__far_191F_047E(0, ovl01_menu_dialog) != 0) {
            if (ovl01_cursor_visible != 0) {
                ovl01_cursor_blink_deadline = ovl01_current_tick;
            } else {
                ovl01_cursor_blink_deadline = ovl01_current_tick + 20u;
            }
        }

        if ((int32_t)(ovl01_cursor_blink_deadline - ovl01_current_tick) <= 0) {
            render_viewport_cursor();
            ovl01_cursor_blink_deadline = ovl01_current_tick + 20u;
        }

        alt_now = (ovl01_bios_kbd_flags & 0x08u) != 0 ? 8 : 0;

        if (has_key != 0) {
            ovl01_last_key = read_key();
            ovl01_key_handled = 0;
            ovl01_alt_tap_armed = 0;

            if (ovl01_last_key == 100) {
                ovl01_key_handled = 1;
            }
            if (ovl01_key_handled == 0 && ovl01_last_key < 0xFF &&
                (ovl01_ctype_flags[ovl01_last_key] & 2u) != 0) {
                ovl01_last_key -= 32;
            }
            if (ovl01_key_handled == 0) {
                ovl01_key_handled = ovl_10_thunk_1496__far_191F_0496((uint16_t)ovl01_last_key, ovl01_menu_dialog);
            }
            if (ovl01_key_handled == 0) {
                ovl01_key_handled = (int16_t)ovl_10_thunk_148A__far_191F_048A((uint16_t)ovl01_last_key, ovl01_menu_dialog);
            }
            if (ovl01_key_handled == 0) {
                ovl01_key_handled = ovl01_routine_0ff0();
            }
            if (ovl01_key_handled == 0) {
                if (ovl01_unit_selection_mode == 0) {
                    ovl01_key_handled = ovl01_routine_0f30();
                } else {
                    ovl01_key_handled = ovl01_routine_0fa8();
                }
            }
            ovl01_cursor_blink_deadline = get_timer_count_indirect() + 20u;
            done = 1;
        }

        if (has_key == 0 && ovl01_menu_dialog->selection == 0) {
            ovl_10_thunk_147E__far_191F_047E(1, ovl01_menu_dialog);
            if (ovl01_menu_dialog->selection == 0) {
                done |= ovl01_routine_1078();
            }
        }

        if (ovl01_menu_dialog->selection != 0) {
            done = 1;
            ovl01_routine_0f78((int16_t)ovl01_menu_dialog->selection);
        }

        wait_for_mouse_release(ovl01_session_active);
        if ((mouse_click_event != 0 || mouse_any_event == 0) && ovl01_drag_move_active != 0) {
            ovl01_drag_move_active = 0;
            ovl01_routine_10a8();
        }

        if (ovl01_session_active != 0 &&
            (poll_timer_deadline() != 0 || (mouse_input_changed != 0 && mouse_y < 7))) {
            display_and_wait(0);
            setup_display_buffer(1);
        }

        if (ovl01_session_active != 0) {
            if (ovl01_alt_tap_armed != 0 && alt_now == 0 && done == 0) {
                if (alt_was_held != 0) {
                    alt_was_held = 0;
                    ovl01_alt_tap_armed = 0;
                } else {
                    done = 1;
                    ovl_10_thunk_1472__far_191F_0472(ovl01_menu_dialog->first_group);
                }
            } else {
                alt_was_held = (alt_was_held != 0 && alt_now != 0) ? 1 : 0;
                ovl01_alt_tap_armed = (alt_now != 0 && has_key == 0) ? 1 : 0;
            }
        }
    }

    ovl01_alt_tap_armed = 0;
    if (ovl01_session_active != 0) {
        if (ovl01_drag_move_active != 0) {
            ovl01_drag_move_active = 0;
            ovl01_routine_10a8();
        }
        select_music_for_state();
    }
}

void ovl01_dispatch_active_unit_order(void) {
    switch (Unit[active_unit].order) {
    case 2:
        ovl_08_thunk_12B2__far_191F_02B2(active_unit, 0);
        break;
    case 3:
        ovl_08_thunk_14BA__far_191F_04BA(active_unit);
        break;
    case 5:
        ovl_08_thunk_14AC__far_191F_04AC(active_unit);
        break;
    case 7:
        ovl_08_thunk_11FA__far_191F_01FA(active_unit);
        break;
    case 8:
        ovl_08_thunk_11C2__far_191F_01C2(active_unit);
        break;
    case 9:
        ovl_08_thunk_1216__far_191F_0216(active_unit);
        break;
    default:
        ovl01_routine_10f0();
        break;
    }
}

void ovl01_run_turn_selection(void) {
    int16_t auto_order;
    uint32_t start_tick;

    turn_processing = 1;
    set_related_1900C(1);
    active_unit = -1;
    ovl01_had_active_unit_this_turn = 0;
    ovl01_routine_0f9c(0);
    flush_keyboard_buffer();

    do {
        auto_order = 0;
        if (ovl01_unit_selection_mode == 0 && check_unit_is_attackable() == 0) {
            start_tick = get_timer_count_indirect();
            auto_order = ovl01_routine_0f9c(0);
            if (auto_order == 0) {
                while ((int32_t)(get_timer_count_indirect() - (start_tick + 30u)) < 0) {
                }
                flush_keyboard_buffer();
                if ((ovl01_options_lo & 0x80u) != 0) {
                    ovl01_show_unit_tutorial();
                }
            }
        }

        if (turn_processing != 0) {
            if (auto_order == 0) {
                ovl_09_thunk_055E(1, 0);
            }
            if (ovl01_unit_selection_mode == 0) {
                ovl01_dispatch_active_unit_order();
            } else {
                ovl01_routine_10f0();
            }
        }
    } while (ovl01_session_active != 0 && turn_processing != 0 && ovl01_quit_to_title_flag == 0);
}
