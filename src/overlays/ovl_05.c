/* VROOMM module 05 — Advisor reports (Indian, Religious, Continental Congress,
 * Labor, Trade, Colony, Naval, Foreign Affairs), Score screen, and Hall of Fame (16,448 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_05.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Overlay-local data structures. */
struct Ovl05NationStats {
    uint8_t reserved_00[12];
    int16_t liberty_bells;
    uint8_t reserved_0e[4];
    int16_t current_father;
    uint8_t reserved_14[4];
    uint8_t villages_burned;
    uint8_t reserved_19[17];
    int32_t treasury_gold;
    int16_t crosses_displayed;
    int16_t crosses_total;
};

struct Ovl05NativeNationRow {
    uint8_t reserved_00[2];
    uint8_t tech_level;
    uint8_t flags;
    uint8_t reserved_04[3];
    int8_t base_braves;
    int8_t field_08;
};

struct Ovl05TribeTypeStrings {
    uint16_t type_name_id;
    uint16_t settlement_singular_id;
    uint16_t settlement_plural_id;
};

struct Ovl05FatherStrings {
    uint16_t name_id;
    uint16_t reserved_02;
    uint16_t reserved_04;
};

struct Ovl05ProfessionStrings {
    uint16_t name_id;
    uint16_t reserved_02;
    uint16_t reserved_04;
    uint16_t reserved_06;
};

struct Ovl05UnitTypeStrings {
    uint16_t name_id;
    uint8_t reserved_02[4];
    uint8_t attack_base;
    uint8_t reserved_07[7];
};

struct Ovl05NationRecord {
    uint8_t flags;
    uint8_t reserved_01[24];
    uint8_t rebel_pct;
    uint8_t reserved_1a[98];
    int32_t trade_gold[16];
    int32_t trade_tons[16];
    uint8_t reserved_fc[64];
};

struct Ovl05NationFleetCounts {
    uint8_t count_a;
    uint8_t count_b;
    uint8_t reserved_02[17];
};

struct Ovl05SpriteTable {
    uint8_t reserved_00[0x332];
    int16_t bell_width;
    int16_t bell_height;
    uint8_t reserved_336[0x2D8];
    int16_t rebel_icon_width;
    int16_t rebel_icon_height;
};

struct Ovl05ScoreSprite {
    uint8_t reserved_00[0x46];
    int16_t x_pos;
    int16_t y_pos;
};

struct Ovl05HallOfFameEntry {
    uint8_t leader_name[24];
    int16_t nation;
    int16_t independent_flag;
    int16_t victory_flag;
    int16_t year;
    int16_t autumn;
    int16_t difficulty;
    int16_t score;
    int16_t percent_score;
    int16_t rank;
};

/* DS-resident tables and globals (original DS offsets noted in comments). */
extern int16_t ovl05_scrollbar_flag_0070;                /* DS:0x0070 */
extern int16_t ovl05_input_cancel_flag;                  /* DS:0x0346 */
extern int16_t ovl05_palette_mode;                       /* DS:0x0372 */
extern uint8_t ovl05_text_color_normal;                  /* DS:0x0830 */
extern uint8_t ovl05_text_color_highlight;               /* DS:0x0831 */
extern uint8_t ovl05_text_color_shadow;                  /* DS:0x0833 */
extern uint8_t ovl05_bar_color_bg;                       /* DS:0x0835 */
extern struct Ovl05SpriteTable *ovl05_sprite_table;      /* DS:0x083E */
extern uint16_t ovl05_sprite_table_offset;               /* DS:0x083E */
extern uint16_t ovl05_sprite_table_segment;              /* DS:0x0840 */
extern uint8_t ovl05_nation_colors[];                    /* DS:0x0848 */
extern uint8_t ovl05_game_section_name[];                /* DS:0x087C */
extern uint8_t *ovl05_font_89e;                          /* DS:0x089E */
extern uint16_t ovl05_font_89e_offset;                   /* DS:0x089E */
extern uint16_t ovl05_font_89e_segment;                  /* DS:0x08A0 */
extern uint8_t ovl05_report_bg_prefix[];                 /* DS:0x11A2 */
extern uint8_t ovl05_population_count_format[];          /* DS:0x11A9 */
extern uint8_t ovl05_currency_suffix[];                  /* DS:0x11B4 */
extern uint8_t ovl05_foreign_disabled_key[];             /* DS:0x11B6 */
extern uint8_t ovl05_wood_panel_resource[9];             /* DS:0x11C6 */
extern uint8_t ovl05_score_prefix[];                     /* DS:0x11CF */
extern uint8_t ovl05_zero_digit_str[];                   /* DS:0x11D5 */
extern uint8_t ovl05_woodpan2_name[];                    /* DS:0x11D7 */
extern uint8_t ovl05_exploits_section[];                 /* DS:0x11E0 */
extern uint8_t ovl05_score_section[];                    /* DS:0x11E9 */
extern uint8_t ovl05_hof_read_mode[];                    /* DS:0x11EF */
extern uint8_t ovl05_hof_filename[];                     /* DS:0x11F2 */
extern uint8_t ovl05_woodpanl_name[];                    /* DS:0x11FF */
extern uint8_t ovl05_independent_section[];              /* DS:0x1208 */
extern uint8_t ovl05_names_file[];                       /* DS:0x1214 */
extern uint8_t ovl05_hof_pct_prefix[];                   /* DS:0x121A */
extern uint8_t ovl05_hof_pct_suffix[];                   /* DS:0x121F */
extern uint8_t ovl05_hof_write_mode[];                   /* DS:0x1224 */
extern uint8_t ovl05_hof_write_filename[];               /* DS:0x1227 */
extern uint8_t *ovl05_active_palette_ptr;                /* DS:0x23F2 */
extern uint8_t *ovl05_font_268a;                         /* DS:0x268A */
extern int16_t ovl05_report_sprite_x;                    /* DS:0x2D0E */
extern int16_t ovl05_report_sprite_y;                    /* DS:0x2D10 */
extern uint16_t ovl05_surface_words[4];                  /* DS:0x2DA8 */
extern uint16_t ovl05_surface_offset;                    /* DS:0x2DAC */
extern uint16_t ovl05_surface_segment;                   /* DS:0x2DAE */
extern uint16_t ovl05_string_table_2dba[];               /* DS:0x2DBA */
extern uint16_t ovl05_str_of_2de0;                       /* DS:0x2DE0 */
extern uint16_t ovl05_str_of_2dee;                       /* DS:0x2DEE */
extern uint16_t ovl05_str_mission_singular;              /* DS:0x2DF0 */
extern uint16_t ovl05_str_mission_plural;                /* DS:0x2DF2 */
extern uint16_t ovl05_str_indian_title;                  /* DS:0x2DF4 */
extern uint16_t ovl05_str_religious_title;               /* DS:0x2DF6 */
extern uint16_t ovl05_str_congress_title;                /* DS:0x2E04 */
extern uint16_t ovl05_str_alarm_label;                   /* DS:0x2E14 */
extern uint16_t ovl05_str_close_button;                  /* DS:0x2E16 */
extern uint16_t ovl05_str_labor_title;                   /* DS:0x2E1C */
extern uint16_t ovl05_str_trade_title;                   /* DS:0x2E1E */
extern uint16_t ovl05_str_colony_title;                  /* DS:0x2E20 */
extern uint16_t ovl05_str_naval_title;                   /* DS:0x2E22 */
extern uint16_t ovl05_labor_summary_ids[3];              /* DS:0x2E24 */
extern uint16_t ovl05_str_labor_subtitle;                /* DS:0x2E2A */
extern uint16_t ovl05_str_thousands_suffix;              /* DS:0x2E2C */
extern uint16_t ovl05_str_trade_col_tons;                /* DS:0x2E2E */
extern uint16_t ovl05_str_trade_col_gold;                /* DS:0x2E30 */
extern uint16_t ovl05_str_naval_col_ship;                /* DS:0x2E34 */
extern uint16_t ovl05_str_naval_col_cargo;               /* DS:0x2E36 */
extern uint16_t ovl05_str_naval_col_location;            /* DS:0x2E38 */
extern uint16_t ovl05_str_naval_col_dest;                /* DS:0x2E3A */
extern uint16_t ovl05_str_rebel_label;                   /* DS:0x2E44 */
extern uint16_t ovl05_str_sentiment_label;               /* DS:0x2E48 */
extern uint16_t ovl05_str_ref_title;                     /* DS:0x2E64 */
extern uint16_t ovl05_str_fathers_title;                 /* DS:0x2E6C */
extern uint16_t ovl05_str_foreign_title;                 /* DS:0x2E74 */
extern uint16_t ovl05_str_comma_of;                      /* DS:0x2E76 */
extern uint16_t ovl05_str_colonies_label;                /* DS:0x2E78 */
extern uint16_t ovl05_str_population_label;              /* DS:0x2E7A */
extern uint16_t ovl05_str_avg_size_label;                /* DS:0x2E7C */
extern uint16_t ovl05_str_military_label;                /* DS:0x2E7E */
extern uint16_t ovl05_str_merchant_label;                /* DS:0x2E80 */
extern uint16_t ovl05_str_naval_label;                   /* DS:0x2E82 */
extern uint16_t ovl05_str_continental_title;             /* DS:0x2E98 */
extern uint16_t ovl05_str_currently_electing;            /* DS:0x2E9A */
extern uint16_t ovl05_str_rebellion_header;              /* DS:0x2E9C */
extern uint16_t ovl05_str_score_title;                   /* DS:0x2E9E */
extern uint16_t ovl05_str_citizens_label;                /* DS:0x2EA0 */
extern uint16_t ovl05_str_independence_word;             /* DS:0x2EA2 */
extern uint16_t ovl05_str_villages_burned;               /* DS:0x2EA4 */
extern uint16_t ovl05_str_bonus_word;                    /* DS:0x2EA8 */
extern uint16_t ovl05_str_total_score_label;             /* DS:0x2EAC */
extern uint16_t ovl05_str_cheat_no_score;                /* DS:0x2EB6 */
extern uint16_t ovl05_str_tribe_defeated;                /* DS:0x2EBE */
extern uint16_t ovl05_str_fathers_score_label;           /* DS:0x2EC6 */
extern uint16_t ovl05_str_early_indep_label;             /* DS:0x2ED6 */
extern uint16_t ovl05_str_other_indep_label;             /* DS:0x2ED8 */
extern uint16_t ovl05_str_eliminated;                    /* DS:0x2F36 */
extern uint16_t ovl05_str_independent_prefix;            /* DS:0x2F38 */
extern uint16_t ovl05_str_hof_title;                     /* DS:0x2F3A */
extern uint16_t ovl05_str_hof_in_word;                   /* DS:0x2F3C */
extern uint16_t ovl05_str_hof_year_word;                 /* DS:0x2F3E */
extern uint16_t ovl05_str_hof_president_word;            /* DS:0x2F40 */
extern uint16_t ovl05_str_hof_rebel_word;                /* DS:0x2F42 */
extern uint16_t ovl05_str_hof_viceroy_word;              /* DS:0x2F44 */
extern uint16_t ovl05_str_hof_score_word;                /* DS:0x2F46 */
extern uint16_t ovl05_str_hof_rating_word;               /* DS:0x2F48 */
extern uint16_t ovl05_str_printing_press;                /* DS:0x2F4E */
extern uint16_t ovl05_str_trade_col_buy;                 /* DS:0x2F50 */
extern uint16_t ovl05_str_trade_col_sell;                /* DS:0x2F52 */
extern uint16_t ovl05_str_trade_prices_subtitle;         /* DS:0x2F56 */
extern uint16_t ovl05_str_trade_stock_subtitle;          /* DS:0x2F58 */
extern uint16_t ovl05_str_colony_garrison_subtitle;      /* DS:0x2F5A */
extern uint16_t ovl05_str_colony_rebel_subtitle;         /* DS:0x2F5C */
extern struct Ovl05UnitTypeStrings ovl05_unit_types[];   /* DS:0x5230 */
extern uint8_t ovl05_sprite_ref_regular;                 /* DS:0x5286 */
extern uint8_t ovl05_sprite_cont_cavalry;                /* DS:0x5294 */
extern uint8_t ovl05_sprite_ref_cavalry;                 /* DS:0x52A2 */
extern uint8_t ovl05_sprite_cont_army;                   /* DS:0x52B0 */
extern uint8_t ovl05_sprite_artillery;                   /* DS:0x52CC */
extern uint8_t ovl05_sprite_man_o_war;                   /* DS:0x532E */
extern uint8_t ovl05_game_flags_lo;                      /* DS:0x5382 */
extern uint8_t ovl05_game_flags_hi;                      /* DS:0x5383 */
extern int16_t ovl05_debug_reveal;                       /* DS:0x53A2 */
extern int8_t ovl05_indep_century;                       /* DS:0x53A7 */
extern int8_t ovl05_indep_year_mod100;                   /* DS:0x53A8 */
extern int16_t ovl05_rebel_pct_global;                   /* DS:0x53D0 */
extern uint8_t ovl05_rebel_nation_id;                    /* DS:0x53D2 */
extern int16_t ovl05_congress_nation;                    /* DS:0x53D4 */
extern int16_t ovl05_ref_forces[4];                      /* DS:0x53DA */
extern int16_t ovl05_continental_forces[4];              /* DS:0x53E2 */
extern uint8_t ovl05_text_scratch[];                     /* DS:0x833C */
extern uint16_t ovl05_nation_name_ids[];                 /* DS:0x838C */
extern uint16_t ovl05_difficulty_name_ids[];             /* DS:0x8394 */
extern struct Ovl05NationStats *ovl05_nation_stats;      /* DS:0x84FC */
extern struct Ovl05NationRecord ovl05_nations[4];        /* DS:0x8808 */
extern uint16_t ovl05_foreign_nation_name_ids[];         /* DS:0x8D42 */
extern struct Ovl05NativeNationRow *ovl05_native_row;    /* DS:0x8D4E (current_colony_row_ptr) */
extern int16_t ovl05_colony_bells_production;            /* DS:0x8DEC */
extern struct Ovl05ProfessionStrings ovl05_prof_strings[]; /* DS:0x8EA4 */
extern uint16_t ovl05_str_newspaper;                     /* DS:0x9072 */
extern struct Ovl05NationFleetCounts ovl05_fleet_counts[4]; /* DS:0x925C */
extern uint8_t ovl05_nation_colonist_count[4];           /* DS:0x9410 */
extern uint8_t ovl05_nation_ship_capacity[4];            /* DS:0x9414 */
extern int16_t ovl05_nation_attack_total[4];             /* DS:0x941C */
extern int16_t ovl05_nation_avg_colony_pop[4];           /* DS:0x944E */
extern struct Ovl05TribeTypeStrings ovl05_tribe_type_strings[]; /* DS:0x9632 */
extern struct Ovl05FatherStrings ovl05_father_strings[]; /* DS:0x9652 */
extern uint16_t ovl05_cargo_name_ids[16];                /* DS:0x97C0 */
extern uint16_t ovl05_str_braves_label;                  /* DS:0x97DE */
extern uint16_t ovl05_str_liberty_bonus_label;           /* DS:0x97E4 */
extern uint16_t ovl05_season_name_ids[2];                /* DS:0x9800 */
extern int16_t ovl05_congress_skip_flag;                 /* DS:0x9E38 */
extern uint8_t ovl05_saved_vga_palette[768];             /* Original VRAM A000:FC00 */

/* Typed resident and cross-overlay helpers used by module 05. */
extern void ovl05_append_format(uint8_t *buffer, uint16_t format_id);
extern int16_t ovl05_draw_text(uint8_t *text, int16_t x, int16_t y, int16_t color);
extern void ovl05_draw_centered_text(uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t color);
extern void ovl05_draw_centered_dialog_text(uint8_t *text, int16_t x, int16_t width, int16_t y, int16_t fg_color, int16_t shadow_color);
extern void ovl05_draw_dialog_text_colored(uint8_t *text, int16_t x, int16_t y, int16_t fg_color, int16_t shadow_color);
extern int16_t ovl05_buffer_pixel_width(uint8_t *text);
extern int16_t ovl05_calc_string_pixel_width(int16_t spacing, uint8_t *text, uint16_t font_offset, uint16_t font_segment);
extern uint16_t ovl05_load_report_image(uint8_t *name, int16_t height, int16_t width, uint16_t offset, uint16_t segment, uint16_t flags, uint8_t *palette);
extern void ovl05_set_report_palette(uint16_t start_index, uint16_t color_count, uint8_t *palette);
extern void ovl05_upload_vga_palette(uint8_t *palette);
extern uint16_t ovl05_draw_wood_panel_resource(uint8_t *resource, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment, uint16_t flags);
extern void ovl05_fill_report_surface(uint8_t color, uint16_t surface_height, uint16_t surface_width, uint16_t surface_offset, uint16_t surface_segment);
extern void ovl05_draw_rect_outline(int16_t x1, int16_t y1, int16_t x2, int16_t color, int16_t y2, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl05_fill_rect_solid(int16_t x, int16_t y, int16_t width, int16_t color, int16_t height, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl05_draw_vline_clipped(int16_t x, int16_t y1, int16_t y2, int16_t color, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl05_draw_hline_clipped(int16_t x1, int16_t x2, int16_t y, int16_t color, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl05_draw_sprite_clipped(int16_t sprite_id, int16_t x, uint16_t *surface, int16_t y, uint16_t table_offset, uint16_t table_segment);
extern void ovl05_draw_sprite_scaled(int16_t frame, int16_t x, uint16_t *surface, int16_t scale_pct, int16_t y, struct Ovl05ScoreSprite *sprite);
extern void ovl05_draw_unit_icon(int16_t sprite_id, int16_t x, int16_t y, int16_t flags);
extern void ovl05_report_scrollbar(int16_t total, int16_t displayed, int16_t style, int16_t flags, int16_t start, int16_t end, int16_t width, int16_t y, int16_t x);
extern void ovl05_render_scrollbar_list(int16_t x, int16_t y, int16_t width, int16_t spacing);
extern void ovl05_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t mode);
extern int16_t ovl05_format_population_counts(uint8_t *buffer, uint8_t *format, int16_t displayed, int16_t total);
extern int16_t ovl05_check_rect_contains(int16_t x, int16_t y, int16_t width, int16_t height);
extern int16_t ovl05_clamp_value(int16_t value, int16_t min_val, int16_t max_val);
extern int16_t ovl05_get_percent_tier(int16_t value);
extern void ovl05_show_message_dialog(uint8_t *key, int16_t mode);
extern void ovl05_open_text_section(uint8_t *file, uint8_t *section);
extern void ovl05_read_text_line(void);
extern uint8_t *ovl05_next_text_token(void);
extern void ovl05_close_text_section(void);
extern void ovl05_format_text_template(uint8_t *source, uint8_t *destination);
extern void ovl05_load_indexed_name(uint8_t *file, uint8_t *section, int16_t index);
extern void ovl05_set_dialog_string(int16_t slot, uint8_t *text);
extern void ovl05_set_dialog_number(int16_t slot, int32_t value);
extern void ovl05_prepare_score_audio(void);
extern struct Ovl05ScoreSprite *ovl05_load_score_sprite(uint8_t *name, int16_t mode);
extern void ovl05_finish_score_audio(void);
extern void ovl05_play_score_music(int16_t track_id);
extern void ovl05_fade_to_screen(int16_t steps);
extern uint8_t *ovl05_strchr(uint8_t *str, int16_t ch);
extern struct CrtStream *ovl05_fopen(uint8_t *filename, uint8_t *mode);
extern void ovl05_clear_screen_and_viewport(void);
extern void ovl05_drain_input_queue(void);

/* Forward declarations for intra-module calls. */
void load_report_background(int16_t report_number);
void draw_report_heading(int16_t heading_x, int16_t heading_y);
void report_routine_0d3e(int16_t nation, int16_t profession_id, int16_t total_count);
void report_routine_1438(int16_t nation);
void report_routine_1550(int16_t nation);
void report_routine_1b94(void);
void report_routine_1bec(int16_t nation);
void report_routine_1e80(void);
void report_routine_20b4(int16_t nation);
void draw_wood_panel(void);
void advance_report_sprite(int16_t sprite_id);
int16_t report_routine_2ba2(int16_t draw_flag);
int16_t report_routine_3680(int16_t draw_flag, int16_t *out_rank);
void report_routine_3a66(struct Ovl05HallOfFameEntry *new_entry);

/* Load a numbered report background image and apply its upper palette band,
 * falling back to a solid fill if the image cannot be loaded. */
void load_report_background(int16_t report_number) {
    uint8_t text_buffer[80];
    int16_t saved_palette_mode;
    uint8_t palette_buffer[768];

    crt_strcpy(text_buffer, ovl05_report_bg_prefix);
    append_int_to_buf(text_buffer, report_number);
    if (ovl05_load_report_image(
            text_buffer,
            (int16_t)screen_height,
            (int16_t)screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment,
            0,
            palette_buffer) != 0) {
        ovl05_fill_report_surface(
            34,
            screen_height,
            screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment);
        return;
    }

    saved_palette_mode = ovl05_palette_mode;
    ovl05_palette_mode = 0;
    ovl05_set_report_palette(0x98, 100, palette_buffer);
    ovl05_palette_mode = saved_palette_mode;
}

/* Draw the standard framed report close/heading button at `(heading_x, heading_y)`. */
void draw_report_heading(int16_t heading_x, int16_t heading_y) {
    int16_t glyph_half_height;

    if (heading_y < 0) {
        heading_y = 0xB8;
    }
    if (heading_x == -1) {
        heading_x = 0x91;
    }
    if (heading_x == -2) {
        heading_x = 0x11E;
    }

    ovl05_draw_rect_outline(
        heading_x,
        heading_y,
        (int16_t)(heading_x + 29),
        119,
        (int16_t)(heading_y + 13),
        ovl05_surface_words[0],
        ovl05_surface_words[1],
        ovl05_surface_words[2],
        ovl05_surface_words[3]);

    glyph_half_height = (int16_t)((*ovl05_font_89e) >> 1);
    heading_y = (int16_t)(heading_y + (7 - glyph_half_height));
    ovl05_draw_centered_text(
        find_nth_string_in_buf(ovl05_str_close_button),
        heading_x,
        30,
        heading_y,
        0x92);
}

/* Render the Indian Advisor report for `nation`. */
void report_routine_010a(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t base_x = 10;
    int16_t base_y = 25;
    int16_t tribe_slot;

    load_report_background(1);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_indian_title), 0, 320, 5, 0x90);

    for (tribe_slot = 0; tribe_slot < 8; ++tribe_slot) {
        int16_t tribe_nation;
        int16_t cur_x;
        int16_t cur_y;
        int16_t relation_raw;
        int16_t attitude_tier;
        int16_t sub_tier;
        int16_t display_tier;
        int16_t at_war;
        uint8_t text_color;
        int16_t village_total;
        int16_t mission_total;
        int16_t braves_count;
        int16_t idx;

        colony_set_current((uint8_t)tribe_slot);
        tribe_nation = (int16_t)current_colony_id_plus4;

        if (((colony_flag_byte_get((uint8_t)nation, (uint8_t)tribe_nation) & 0x20u) == 0) &&
            ((ovl05_native_row->flags & 0x80u) == 0)) {
            continue;
        }

        cur_x = base_x;
        cur_y = base_y;

        relation_raw = (int16_t)get_2d_table_word((uint8_t)tribe_slot, (uint8_t)nation);
        attitude_tier = ovl05_get_percent_tier(relation_raw);
        sub_tier = (int16_t)((relation_raw - attitude_tier * 25) / 5);
        if (attitude_tier > 0) {
            sub_tier = (int16_t)(4 - sub_tier);
        }
        sub_tier = ovl05_clamp_value(sub_tier, 0, 4);

        display_tier = attitude_tier;
        at_war = 0;
        if ((colony_flag_byte_get((uint8_t)nation, (uint8_t)tribe_nation) & 0x40u) == 0) {
            at_war = 1;
            display_tier = 4;
        }
        if ((ovl05_native_row->flags & 0x80u) != 0) {
            attitude_tier = 3;
        }

        ovl05_draw_sprite_clipped(
            (int16_t)(attitude_tier + 114),
            cur_x,
            ovl05_surface_words,
            cur_y,
            ovl05_sprite_table_offset,
            ovl05_sprite_table_segment);

        cur_x += 20;
        cur_y += 3;

        text_color = ovl05_nation_colors[tribe_nation];
        if (tribe_nation == 10) {
            text_color = 12;
        }

        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_a_cached((uint8_t)tribe_nation));
        ovl_dispatch_55(text_buffer);

        if ((ovl05_native_row->flags & 0x80u) != 0) {
            ovl05_append_format(text_buffer, ovl05_str_tribe_defeated);
            ovl05_draw_text(text_buffer, cur_x, (int16_t)(cur_y + 1), 0);
            ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), cur_y, 0);
            ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), (int16_t)(cur_y + 1), 0);
            cur_x = ovl05_draw_text(text_buffer, cur_x, cur_y, (int16_t)text_color);
            base_y += 21;
            continue;
        }

        ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), cur_y, 0);
        ovl05_draw_text(text_buffer, cur_x, (int16_t)(cur_y + 1), 0);
        ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), (int16_t)(cur_y + 1), 0);
        cur_x = ovl05_draw_text(text_buffer, cur_x, cur_y, (int16_t)text_color);

        /* Right-aligned civilization/tech level label. */
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_tribe_type_strings[ovl05_native_row->tech_level].type_name_id);
        cur_x = (int16_t)(310 - ovl05_buffer_pixel_width(text_buffer));
        ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), cur_y, 0);
        ovl05_draw_text(text_buffer, cur_x, (int16_t)(cur_y + 1), 0);
        ovl05_draw_text(text_buffer, (int16_t)(cur_x + 1), (int16_t)(cur_y + 1), 0);
        ovl05_draw_text(text_buffer, cur_x, cur_y, (int16_t)text_color);

        cur_x = (int16_t)(base_x + 30);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);

        /* Count villages and missions belonging to this tribe. */
        village_total = 0;
        mission_total = 0;
        for (idx = 0; idx < (int16_t)tribe_count; ++idx) {
            if (Tribe[idx].nation == (uint8_t)tribe_nation) {
                set_colony_by_route((uint8_t)idx);
                ++village_total;
                if ((current_tribe->mission & 0x0Fu) == (uint8_t)nation) {
                    ++mission_total;
                }
            }
        }

        /* Count braves (base + active units of types 20/22) * 50. */
        braves_count = (int16_t)ovl05_native_row->base_braves;
        for (idx = 0; idx < (int16_t)unit_count; ++idx) {
            if (((Unit[idx].owner & 0x0Fu) == (uint8_t)tribe_nation) &&
                (Unit[idx].type == 20 || Unit[idx].type == 22)) {
                ++braves_count;
            }
        }
        braves_count = (int16_t)(braves_count * 50);

        /* Villages count. */
        text_buffer[0] = 0;
        append_int_to_buf(text_buffer, village_total);
        ovl_dispatch_50(text_buffer);
        if (village_total == 1) {
            ovl05_append_format(text_buffer, ovl05_tribe_type_strings[ovl05_native_row->tech_level].settlement_singular_id);
        } else {
            ovl05_append_format(text_buffer, ovl05_tribe_type_strings[ovl05_native_row->tech_level].settlement_plural_id);
        }
        ovl05_draw_text(text_buffer, cur_x, cur_y, 0);

        /* Missions count. */
        cur_x += 56;
        if (mission_total != 0) {
            text_buffer[0] = 0;
            append_int_to_buf(text_buffer, mission_total);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(
                text_buffer,
                mission_total == 1 ? ovl05_str_mission_singular : ovl05_str_mission_plural);
            ovl05_draw_text(text_buffer, cur_x, cur_y, 0);
        }

        /* Braves count. */
        cur_x += 56;
        if (braves_count != 0) {
            text_buffer[0] = 0;
            append_int_to_buf(text_buffer, braves_count);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(text_buffer, ovl05_str_braves_label);
            ovl05_draw_text(text_buffer, cur_x, cur_y, 0);
        }

        /* Auxiliary tribe stat (e.g., alarm/converted). */
        cur_x += 56;
        if (ovl05_native_row->field_08 != 0) {
            text_buffer[0] = 0;
            append_int_to_buf(text_buffer, (int16_t)ovl05_native_row->field_08);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(text_buffer, ovl05_str_alarm_label);
            ovl05_draw_text(text_buffer, cur_x, cur_y, 0);
        }

        base_y += 21;
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
}

/* Render the Religious Advisor report for `nation`. */
void report_routine_0618(int16_t nation) {
    uint8_t text_buffer[40];
    int16_t bar_x = 10;
    int16_t bar_y = 25;

    ovl_04_thunk_0582(nation);
    load_report_background(2);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_religious_title), 0, 320, 5, 144);
    ovl05_report_scrollbar(
        ovl05_nation_stats->crosses_total,
        ovl05_nation_stats->crosses_displayed,
        57,
        1,
        0,
        0,
        300,
        bar_y,
        bar_x);

    if ((ovl05_game_flags_hi & 32u) != 0) {
        ovl05_format_population_counts(
            text_buffer,
            ovl05_population_count_format,
            ovl05_nation_stats->crosses_displayed,
            ovl05_nation_stats->crosses_total);
        ovl05_draw_text(text_buffer, 10, 25, 15);
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
}

/* Render the Continental Congress report for `nation`. */
void report_routine_06d0(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 4;
    int16_t cur_y = 25;
    int16_t required_bells;
    int16_t displayed_bells;
    int16_t total_pop;
    int16_t rebel_count;
    int16_t tory_count;
    int16_t ref_total;
    int16_t continental_total;
    int16_t i;
    int16_t col;
    int16_t grid_x;
    int16_t grid_y;

    ovl_04_thunk_0582(nation);
    load_report_background(3);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_congress_title), 0, 320, 5, 0x90);

    text_buffer[0] = 0;
    if ((ovl05_game_flags_lo & 1u) == 0) {
        ovl05_append_format(text_buffer, ovl05_str_currently_electing);
        ovl_dispatch_55(text_buffer);
        if (ovl05_nation_stats->current_father >= 0) {
            ovl_dispatch_5E(text_buffer);
            ovl05_append_format(text_buffer, ovl05_father_strings[ovl05_nation_stats->current_father].name_id);
            ovl_dispatch_60(text_buffer);
        }
    } else if ((ovl05_game_flags_lo & 2u) == 0) {
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b_cached((uint8_t)ovl05_congress_nation));
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_rebellion_header);
        ovl_dispatch_55(text_buffer);
    }

    required_bells = ovl_06_thunk_1F66(nation);
    if ((ovl05_game_flags_lo & 2u) != 0 && ovl05_nation_stats->liberty_bells > required_bells) {
        required_bells = ovl05_nation_stats->liberty_bells;
    }
    displayed_bells = ovl05_nation_stats->liberty_bells;
    if (displayed_bells > required_bells) {
        displayed_bells = required_bells;
    }

    if ((ovl05_game_flags_hi & 32u) != 0) {
        ovl_dispatch_50(text_buffer);
        ovl_dispatch_5E(text_buffer);
        append_int_to_buf(text_buffer, (int16_t)(required_bells - displayed_bells));
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_of_2dee);
        ovl_dispatch_50(text_buffer);
        append_int_to_buf(text_buffer, required_bells);
        ovl_dispatch_60(text_buffer);
    }

    ovl05_draw_text(text_buffer, left_x, cur_y, 0x92);
    cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);
    ovl05_report_scrollbar(required_bells, displayed_bells, 63, 1, 0, 0, 300, cur_y, left_x);
    cur_y = (int16_t)(cur_y + ovl05_sprite_table->bell_height + 2);

    /* Rebel vs Tory population breakdown. */
    total_pop = (int16_t)ovl05_nation_colonist_count[nation];
    if (total_pop < 1) {
        total_pop = 1;
    }
    rebel_count = (int16_t)(((int32_t)total_pop * (int32_t)ovl05_rebel_pct_global) / 100);
    tory_count = (int16_t)(total_pop - rebel_count);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, (uint16_t)display_lookup_b_primary);
    ovl_dispatch_50(text_buffer);
    ovl05_append_format(text_buffer, ovl05_str_sentiment_label);
    ovl_dispatch_55(text_buffer);
    append_int_to_buf(text_buffer, ovl05_rebel_pct_global);
    ovl_dispatch_5C(text_buffer);
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_50(text_buffer);
    ovl_dispatch_50(text_buffer);
    ovl05_append_format(text_buffer, (uint16_t)display_lookup_b_secondary);
    ovl_dispatch_50(text_buffer);
    ovl05_append_format(text_buffer, ovl05_str_sentiment_label);
    ovl_dispatch_55(text_buffer);
    append_int_to_buf(text_buffer, (int16_t)(100 - ovl05_rebel_pct_global));
    ovl_dispatch_5C(text_buffer);

    cur_y += 12;
    ovl05_draw_text(text_buffer, left_x, cur_y, 0x92);
    cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);

    clear_pen_color();
    append_display_entry(124, 0, (uint16_t)rebel_count);
    append_display_entry(125, 0, (uint16_t)tory_count);
    ovl05_render_scrollbar_list(left_x, cur_y, 300, 4);
    cur_y = (int16_t)(cur_y + ovl05_sprite_table->rebel_icon_height + 14);

    /* Royal Expeditionary Force & Continental Army rows. */
    ref_total = 0;
    continental_total = 0;
    for (i = 0; i < 4; ++i) {
        ref_total = (int16_t)(ref_total + ovl05_ref_forces[i]);
        continental_total = (int16_t)(continental_total + ovl05_continental_forces[i]);
    }

    if (ref_total != 0) {
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b((uint8_t)nation));
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_ref_title);
        ovl_dispatch_55(text_buffer);
        ovl05_draw_text(text_buffer, left_x, cur_y, 0x92);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);

        clear_pen_color();
        append_display_entry(ovl05_sprite_ref_regular, 0, (uint16_t)ovl05_ref_forces[0]);
        append_display_entry(ovl05_sprite_ref_cavalry, 0, (uint16_t)ovl05_ref_forces[1]);
        append_display_entry(ovl05_sprite_artillery, 0, (uint16_t)ovl05_ref_forces[3]);
        append_display_entry(ovl05_sprite_man_o_war, 0, (uint16_t)ovl05_ref_forces[2]);
        ovl05_scrollbar_flag_0070 = 1;
        ovl05_render_scrollbar_list(left_x, cur_y, 300, 4);
        ovl05_scrollbar_flag_0070 = 0;
        cur_y = (int16_t)(cur_y + ovl05_sprite_table->rebel_icon_height + 14);
    }

    if (continental_total != 0) {
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b_cached((uint8_t)ovl05_congress_nation));
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_continental_title);
        ovl_dispatch_55(text_buffer);
        ovl05_draw_text(text_buffer, left_x, cur_y, 0x92);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);

        clear_pen_color();
        append_display_entry(ovl05_sprite_cont_army, 0, (uint16_t)ovl05_continental_forces[0]);
        append_display_entry(ovl05_sprite_cont_cavalry, 0, (uint16_t)ovl05_continental_forces[1]);
        append_display_entry(ovl05_sprite_artillery, 0, (uint16_t)ovl05_continental_forces[3]);
        append_display_entry(ovl05_sprite_man_o_war, 0, (uint16_t)ovl05_continental_forces[2]);
        ovl05_scrollbar_flag_0070 = 1;
        ovl05_render_scrollbar_list(left_x, cur_y, 300, 4);
        ovl05_scrollbar_flag_0070 = 0;
        cur_y = (int16_t)(cur_y + ovl05_sprite_table->rebel_icon_height + 14);
    }

    /* Founding Fathers list in a 4-column grid. */
    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_fathers_title);
    ovl_dispatch_55(text_buffer);
    ovl05_draw_text(text_buffer, left_x, cur_y, 0x92);

    grid_x = left_x;
    cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 2);
    grid_y = cur_y;
    col = 0;

    for (i = 0; i < 25; ++i) {
        if (get_nation_bit_flag((uint8_t)nation, (uint8_t)i) != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_father_strings[i].name_id);
            ovl05_draw_text(text_buffer, grid_x, grid_y, 97);
            grid_x += 78;
            ++col;
            if (col >= 4) {
                col = 0;
                grid_y = (int16_t)(grid_y + (int16_t)(*ovl05_font_89e) + 2);
                grid_x = left_x;
            }
        }
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();

    if (ovl05_input_cancel_flag == 0 && ovl05_congress_skip_flag == 0) {
        ovl_06_thunk_1F74(nation, -1);
    }
}

/* Render the Labor Advisor drill-down report for a single profession. */
void report_routine_0d3e(int16_t nation, int16_t profession_id, int16_t total_count) {
    uint8_t text_buffer[80];
    int16_t colony_counts[48];
    int16_t in_europe = 0;
    int16_t in_field = 0;
    int16_t in_colonies = 0;
    int16_t lookup_prof;
    int16_t colony_idx;
    int16_t unit_idx;
    int16_t slot;
    int16_t cur_x;
    int16_t cur_y;
    int16_t base_x;
    int16_t base_y;
    int16_t col_idx;
    int16_t row_idx;
    int16_t summary_idx;

    casm_memset_bytes(colony_counts, 0, (uint16_t)sizeof(colony_counts));

    lookup_prof = (profession_id == 19) ? 28 : profession_id;

    /* Count colonists of this profession working inside colonies. */
    for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
        select_colony((uint8_t)colony_idx);
        if (current_colony->nation != (uint8_t)nation) {
            continue;
        }
        for (slot = 0; slot < (int16_t)current_colony->population; ++slot) {
            if (get_player_field_40((uint8_t)slot) == lookup_prof) {
                ++in_colonies;
                ++colony_counts[colony_idx];
            }
        }
    }

    /* Count units of this profession on the map or in Europe. */
    for (unit_idx = 0; unit_idx < (int16_t)unit_count; ++unit_idx) {
        int16_t found_colony;

        if ((Unit[unit_idx].owner & 0x0Fu) != (uint8_t)nation) {
            continue;
        }
        if (colony_owner_is_alive((uint8_t)unit_idx) == 0) {
            continue;
        }
        if ((int16_t)(int8_t)Unit[unit_idx].profession != lookup_prof) {
            continue;
        }
        if (check_bounds_2d(Unit[unit_idx].x, Unit[unit_idx].y) == 0) {
            ++in_europe;
            continue;
        }
        found_colony = find_colony_at_coords_validated(Unit[unit_idx].x, Unit[unit_idx].y);
        if (found_colony >= 0) {
            ++in_colonies;
            ++colony_counts[found_colony];
        } else {
            ++in_field;
        }
    }

    load_report_background(4);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_labor_title), 0, 320, 5, 0x90);

    base_y = (int16_t)((int16_t)(*ovl05_font_89e) + 6);
    text_buffer[0] = 0;
    ovl_dispatch_5E(text_buffer);
    ovl05_append_format(text_buffer, ovl05_prof_strings[profession_id].name_id);
    ovl_dispatch_60(text_buffer);
    ovl05_draw_centered_text(text_buffer, 0, 320, base_y, 0x91);

    ovl05_draw_unit_icon((int16_t)get_sprite_display_index((uint16_t)profession_id), 2, 24, 3);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_prof_strings[profession_id].name_id);
    ovl_dispatch_55(text_buffer);
    append_int_to_buf(text_buffer, total_count);
    ovl05_draw_text(text_buffer, 14, 30, 0x92);

    /* Three-line summary: In Europe, In Field, In Colonies. */
    base_x = 160;
    base_y = 25;
    cur_y = base_y;
    for (summary_idx = 0; summary_idx < 3; ++summary_idx) {
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_labor_summary_ids[summary_idx]);
        ovl_dispatch_55(text_buffer);
        ovl05_draw_text(text_buffer, base_x, cur_y, 0x92);

        cur_x = (int16_t)(base_x + 95);
        text_buffer[0] = 0;
        if (summary_idx == 0) {
            append_int_to_buf(text_buffer, in_europe);
        } else if (summary_idx == 1) {
            append_int_to_buf(text_buffer, in_field);
        } else if (summary_idx == 2) {
            append_int_to_buf(text_buffer, in_colonies);
        }
        ovl05_draw_text(text_buffer, cur_x, cur_y, 0x92);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    /* Colony-by-colony breakdown in up to 3 columns x 10 rows. */
    base_x = 2;
    cur_x = base_x;
    base_y += 40;
    cur_y = base_y;
    col_idx = 0;
    row_idx = 0;
    for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
        select_colony((uint8_t)colony_idx);
        if (colony_counts[colony_idx] == 0) {
            continue;
        }
        crt_strcpy(text_buffer, current_colony->name);
        ovl_dispatch_55(text_buffer);
        append_int_to_buf(text_buffer, colony_counts[colony_idx]);
        ovl05_draw_text(text_buffer, cur_x, cur_y, 97);

        cur_x += 105;
        ++col_idx;
        if (col_idx >= 3) {
            col_idx = 0;
            cur_y += 9;
            cur_x = base_x;
            ++row_idx;
            if (row_idx == 10) {
                break;
            }
        }
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
}

/* Render the interactive Labor Advisor overview for `nation`. */
void report_routine_10d8(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t hit_x[29];
    int16_t hit_y[29];
    int16_t prof_counts[29];

    for (;;) {
        int16_t i;
        int16_t slot;
        int16_t col_x;
        int16_t cur_y;
        int16_t base_x = 2;
        int16_t base_y = 25;
        int16_t col_width = 105;
        int16_t row_height = 18;
        int16_t row_in_col;
        int16_t col_idx;
        int16_t selected_prof;

        ovl_04_thunk_0582(nation);
        load_report_background(4);
        ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_labor_title), 0, 320, 5, 144);
        ovl05_draw_centered_text(
            find_nth_string_in_buf(ovl05_str_labor_subtitle),
            0,
            320,
            (int16_t)((int16_t)(*ovl05_font_89e) + 6),
            145);

        casm_memset_bytes(prof_counts, 0, (uint16_t)sizeof(prof_counts));
        for (i = 0; i < 29; ++i) {
            hit_x[i] = 320;
            hit_y[i] = 200;
        }

        /* Tally colonists inside colonies. */
        for (i = 0; i < (int16_t)colony_count; ++i) {
            select_colony((uint8_t)i);
            if (current_colony->nation != (uint8_t)nation) {
                continue;
            }
            for (slot = 0; slot < (int16_t)current_colony->population; ++slot) {
                int16_t prof = get_player_field_40((uint8_t)slot);
                ++prof_counts[prof];
            }
        }

        /* Tally alive units outside colonies. */
        for (i = 0; i < (int16_t)unit_count; ++i) {
            if ((Unit[i].owner & 0x0Fu) != (uint8_t)nation) {
                continue;
            }
            if (colony_owner_is_alive((uint8_t)i) == 0) {
                continue;
            }
            ++prof_counts[(int8_t)Unit[i].profession];
        }

        /* Merge alternate Free Colonist (28) into slot 19. */
        prof_counts[19] = (int16_t)(prof_counts[19] + prof_counts[28]);

        cur_y = base_y;
        col_x = base_x;
        row_in_col = 0;
        col_idx = 0;

        for (i = 0; i < 29; ++i) {
            int16_t disp_prof = i;
            int16_t label_y;
            int16_t count_y;
            int16_t max_rows;

            if (i == 19 || i == 23 || i == 18) {
                continue;
            }
            if (i == 28) {
                disp_prof = 19;
            }

            hit_y[disp_prof] = cur_y;
            hit_x[disp_prof] = col_x;

            ovl05_draw_unit_icon(
                (int16_t)get_sprite_display_index((uint16_t)disp_prof),
                col_x,
                (int16_t)(cur_y - 1),
                3);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_prof_strings[disp_prof].name_id);
            (void)ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment);

            label_y = (int16_t)(cur_y + 1);
            ovl05_draw_text(text_buffer, (int16_t)(col_x + 12), label_y, 0x92);

            count_y = (int16_t)((int16_t)(*ovl05_font_89e) + label_y + 1);
            text_buffer[0] = 0;
            append_int_to_buf(text_buffer, prof_counts[disp_prof]);
            ovl05_draw_text(text_buffer, (int16_t)(col_x + 39), count_y, 97);

            cur_y = (int16_t)(cur_y + row_height);
            max_rows = (col_idx < 1) ? 8 : 9;
            ++row_in_col;
            if (row_in_col >= max_rows && col_idx < 2) {
                row_in_col = 0;
                ++col_idx;
                cur_y = base_y;
                col_x = (int16_t)(col_x + col_width);
            }
        }

        draw_report_heading(-2, -1);
        ovl05_restore_clip(0, 0, 0, 200, 320, 0);

        if (wait_for_input_event() != 0) {
            return;
        }

        selected_prof = -1;
        if (!(mouse_x >= 0x11E && mouse_y >= 0xB8)) {
            for (i = 0; i < 29; ++i) {
                if (ovl05_check_rect_contains(hit_x[i], hit_y[i], col_width, row_height) != 0) {
                    selected_prof = i;
                }
            }
        }

        if (selected_prof < 0) {
            return;
        }

        report_routine_0d3e(nation, selected_prof, prof_counts[selected_prof]);
    }
}

/* Draw the Trade Advisor colony-stockpiles background, commodity icons, and grid. */
void report_routine_1438(int16_t nation) {
    int16_t col_x = 90;
    int16_t top_y = 25;
    int16_t i;

    ovl_04_thunk_0582(nation);
    load_report_background(5);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_title), 0, 320, 5, 144);
    ovl05_draw_centered_text(
        find_nth_string_in_buf(ovl05_str_trade_stock_subtitle),
        0,
        320,
        (int16_t)((int16_t)(*ovl05_font_89e) + 6),
        145);

    ovl05_draw_vline_clipped(
        87,
        25,
        178,
        119,
        ovl05_surface_words[0],
        ovl05_surface_words[1],
        ovl05_surface_words[2],
        ovl05_surface_words[3]);

    for (i = 0; i < 16; ++i) {
        ovl05_draw_sprite_clipped(
            (int16_t)(i + 23),
            col_x,
            ovl05_surface_words,
            (int16_t)(top_y + 2),
            ovl05_sprite_table_offset,
            ovl05_sprite_table_segment);
        col_x += 14;
        ovl05_draw_vline_clipped(
            (int16_t)(col_x - 3),
            25,
            178,
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }

    for (i = 0; i < 18; ++i) {
        ovl05_draw_hline_clipped(
            2,
            0x137,
            (int16_t)(i * 8 + 42),
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }
}

/* Render the Trade Advisor colony-stockpiles table for `nation`. */
void report_routine_1550(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 2;
    int16_t cur_y = 42;
    int16_t shown_any_page = 0;
    int16_t rows_on_page = 0;
    int16_t colony_idx;

    report_routine_1438(nation);

    for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
        int16_t col_x;
        int16_t cargo;

        select_colony((uint8_t)colony_idx);
        if (current_colony->nation != (uint8_t)nation) {
            continue;
        }

        ovl05_draw_text(current_colony->name, left_x, (int16_t)(cur_y + 2), 0x92);

        col_x = 85;
        for (cargo = 0; cargo < 16; ++cargo) {
            int16_t stock = current_colony->stock[cargo];
            int16_t color;
            int16_t draw_x;

            crt_format_word_into_buffer(stock, text_buffer, 10);

            color = 0;
            if (stock != 0) {
                color = 97;
            }
            if (stock >= 100) {
                color = 0x92;
            }

            draw_x = col_x;
            if (stock < 1000) {
                draw_x += 4;
            }
            if (stock < 100) {
                draw_x += 4;
            }
            if (stock < 10) {
                draw_x += 4;
            }
            if (stock >= 1000) {
                crt_format_word_into_buffer((int16_t)(stock / 1000), text_buffer, 10);
                ovl_dispatch_50(text_buffer);
                ovl05_append_format(text_buffer, ovl05_str_thousands_suffix);
                color = 14;
                draw_x += 4;
            }

            ovl05_draw_text(text_buffer, draw_x, (int16_t)(cur_y + 2), color);
            col_x += 14;
        }

        cur_y += 8;
        ++rows_on_page;
        if (rows_on_page >= 17) {
            draw_report_heading(-2, -1);
            ovl05_restore_clip(0, 0, 0, 200, 320, 0);
            wait_for_input_event();
            report_routine_1438(nation);
            left_x = 2;
            cur_y = 42;
            rows_on_page = 0;
            shown_any_page = 1;
        }
    }

    if (rows_on_page != 0 || shown_any_page == 0) {
        draw_report_heading(-2, -1);
        ovl05_restore_clip(0, 0, 0, 200, 320, 0);
        wait_for_input_event();
    }
}

/* Render the Trade Advisor market prices and production/revenue summary for `nation`,
 * then advance into the colony stockpiles table. */
void report_routine_1710(int16_t nation) {
    uint8_t text_buffer[80];
    uint8_t suffix_buf[40];
    int16_t text_width;
    int16_t cur_y;
    int16_t cargo;

    ovl_04_thunk_0582(nation);
    load_report_background(5);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_trade_title), 0, 320, 5, 144);
    ovl05_draw_centered_text(
        find_nth_string_in_buf(ovl05_str_trade_prices_subtitle),
        0,
        320,
        (int16_t)((int16_t)(*ovl05_font_89e) + 6),
        145);

    ovl05_draw_vline_clipped(
        67,
        25,
        161,
        119,
        ovl05_surface_words[0],
        ovl05_surface_words[1],
        ovl05_surface_words[2],
        ovl05_surface_words[3]);

    /* Column headers. */
    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_trade_col_tons);
    ovl05_draw_text(text_buffer, 76, 25, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_trade_col_gold);
    text_width = (int16_t)(ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment) - 1);
    ovl05_draw_text(text_buffer, (int16_t)(144 - text_width), 25, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_trade_col_buy);
    ovl05_draw_text(text_buffer, 170, 25, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_trade_col_sell);
    ovl05_draw_text(text_buffer, 220, 25, 0x92);

    for (cargo = 0; cargo < 17; ++cargo) {
        ovl05_draw_hline_clipped(
            2,
            0x138,
            (int16_t)(cargo * 8 + 33),
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }

    cur_y = 33;
    for (cargo = 0; cargo < 16; ++cargo) {
        int32_t value;
        int16_t color;
        int16_t col_x;
        int16_t text_y = (int16_t)(cur_y + 2);
        int16_t buy_price;
        int16_t sell_price;

        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_cargo_name_ids[cargo]);
        ovl05_draw_text(text_buffer, 2, text_y, 0x92);

        /* Net tons traded. */
        col_x = 70;
        value = ovl05_nations[nation].trade_tons[cargo];
        if (value < 0) {
            value = -value;
            color = 4;
        } else {
            color = 2;
        }
        suffix_buf[0] = 0;
        if (value >= 10000) {
            value /= 1000;
            ovl05_append_format(suffix_buf, ovl05_str_thousands_suffix);
        }
        text_buffer[0] = 0;
        append_long_to_buf(text_buffer, (uint16_t)(value & 0xFFFF), (uint16_t)((uint32_t)value >> 16));
        crt_strcat(text_buffer, suffix_buf);
        color += 8;
        text_width = (int16_t)(ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment) - 1);
        ovl05_draw_text(text_buffer, (int16_t)(col_x - text_width + 21), text_y, color);

        /* Net gold traded. */
        value = ovl05_nations[nation].trade_gold[cargo];
        if (value < 0) {
            value = -value;
            color = 4;
        } else {
            color = 2;
        }
        suffix_buf[0] = 0;
        if (value >= 10000) {
            value /= 1000;
            ovl05_append_format(suffix_buf, ovl05_str_thousands_suffix);
        }
        text_buffer[0] = 0;
        append_long_to_buf(text_buffer, (uint16_t)(value & 0xFFFF), (uint16_t)((uint32_t)value >> 16));
        crt_strcat(text_buffer, suffix_buf);
        crt_strcat(text_buffer, ovl05_currency_suffix);
        color += 8;
        text_width = (int16_t)(ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment) - 1);
        ovl05_draw_text(text_buffer, (int16_t)(col_x - text_width + 74), text_y, color);

        /* Buy price in Europe. */
        text_buffer[0] = 0;
        buy_price = ovl_04_thunk_19EA(cargo);
        append_formatted_words_with_suffix(
            text_buffer,
            (uint16_t)buy_price,
            (uint16_t)(buy_price < 0 ? 0xFFFF : 0));
        text_width = (int16_t)(ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment) - 1);
        col_x += 100;
        ovl05_draw_text(text_buffer, (int16_t)(col_x - text_width + 29), text_y, 97);

        /* Sell price in Europe. */
        text_buffer[0] = 0;
        sell_price = ovl_04_thunk_1C3E(cargo);
        append_formatted_words_with_suffix(
            text_buffer,
            (uint16_t)sell_price,
            (uint16_t)(sell_price < 0 ? 0xFFFF : 0));
        text_width = (int16_t)(ovl05_calc_string_pixel_width(0, text_buffer, ovl05_font_89e_offset, ovl05_font_89e_segment) - 1);
        col_x += 50;
        ovl05_draw_text(text_buffer, (int16_t)(col_x - text_width + 30), text_y, 97);

        cur_y += 8;
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
    report_routine_1550(nation);
}

/* Draw the Colony Advisor (Rebel Sentiment & Bells) background and header. */
void report_routine_1b94(void) {
    load_report_background(6);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_title), 0, 320, 5, 0x90);
    ovl05_draw_centered_text(
        find_nth_string_in_buf(ovl05_str_colony_rebel_subtitle),
        0,
        320,
        (int16_t)((int16_t)(*ovl05_font_89e) + 6),
        0x91);
}

/* Render the Colony Advisor (Rebel Sentiment, Press, Liberty Bells, Statesmen) page. */
void report_routine_1bec(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 2;
    int16_t cur_y = 20;
    int16_t shown_any_page = 0;
    int16_t rows_on_page = 0;
    int16_t colony_idx;

    ovl_04_thunk_0582(nation);
    report_routine_1b94();

    for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
        int16_t text_y;
        int16_t col_x;
        int16_t slot;

        select_colony((uint8_t)colony_idx);
        if (current_colony->nation != (uint8_t)nation) {
            continue;
        }

        update_colony_tile_owners();
        init_colony_state_full();
        calc_ai_colony_resource_plan();

        render_colony_tile(
            cur_y,
            (int16_t)(left_x + 2),
            (int16_t)current_colony_flag_id,
            0,
            1,
            100,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);

        text_y = (int16_t)(cur_y + 7);
        ovl05_draw_text(current_colony->name, (int16_t)(left_x + 23), text_y, 0x92);

        /* Rebel percentage. */
        ovl05_draw_sprite_clipped(
            124,
            110,
            ovl05_surface_words,
            (int16_t)(cur_y + 2),
            ovl05_sprite_table_offset,
            ovl05_sprite_table_segment);
        col_x = (int16_t)(ovl05_sprite_table->rebel_icon_width + 112);

        text_buffer[0] = 0;
        append_int_to_buf(text_buffer, calc_colony_rebel_percent());
        ovl_dispatch_5C(text_buffer);
        ovl05_draw_text(text_buffer, (int16_t)(col_x + 3), text_y, 146);

        /* Printing Press / Newspaper status. */
        col_x = 150;
        text_buffer[0] = 0;
        if (get_colony_flag_bit_cur(20) != 0) {
            ovl05_append_format(text_buffer, ovl05_str_newspaper);
        } else if (get_colony_flag_bit_cur(19) != 0) {
            ovl05_append_format(text_buffer, ovl05_str_printing_press);
        }
        ovl05_draw_text(text_buffer, (int16_t)(col_x + 3), text_y, 0x92);

        /* Liberty Bells produced per turn. */
        ovl05_draw_sprite_clipped(
            63,
            210,
            ovl05_surface_words,
            (int16_t)(cur_y + 2),
            ovl05_sprite_table_offset,
            ovl05_sprite_table_segment);
        col_x = (int16_t)(ovl05_sprite_table->bell_width + 212);

        text_buffer[0] = 0;
        append_int_to_buf(text_buffer, ovl05_colony_bells_production);
        ovl05_draw_text(text_buffer, (int16_t)(col_x + 3), text_y, 146);

        /* Statesmen working in Town Hall. */
        col_x = 250;
        for (slot = 0; slot < (int16_t)current_colony->population; ++slot) {
            if (get_colony_status_at_rank((uint8_t)slot) == 17) {
                int16_t icon_id = consume_food_for_unit((uint8_t)slot);
                ovl05_draw_unit_icon(icon_id, col_x, (int16_t)(cur_y + 1), 7);
                col_x += 12;
            }
        }

        cur_y += 17;
        ++rows_on_page;
        if (rows_on_page >= 9) {
            draw_report_heading(-2, -1);
            ovl05_restore_clip(0, 0, 0, 200, 320, 0);
            wait_for_input_event();
            report_routine_1b94();
            left_x = 2;
            cur_y = 20;
            rows_on_page = 0;
            shown_any_page = 1;
        }
    }

    if (rows_on_page != 0 || shown_any_page == 0) {
        draw_report_heading(-2, -1);
        ovl05_restore_clip(0, 0, 0, 200, 320, 0);
        wait_for_input_event();
    }
}

/* Draw the Colony Advisor (Garrisons) background and header. */
void report_routine_1e80(void) {
    int16_t subtitle_y = (int16_t)((int16_t)(*ovl05_font_89e) + 6);

    load_report_background(6);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_title), 0, 320, 5, 0x90);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_colony_garrison_subtitle), 0, 320, subtitle_y, 0x91);
}

/* Render the Colony Advisor (Military Garrisons) page, then advance to the
 * Rebel Sentiment page (`report_routine_1bec`). */
void report_routine_1ed8(int16_t nation) {
    int16_t left_x = 2;
    int16_t cur_y = 20;
    int16_t shown_any_page = 0;
    int16_t rows_on_page = 0;
    int16_t colony_idx;

    ovl_04_thunk_0582(nation);
    report_routine_1e80();

    for (colony_idx = 0; colony_idx < (int16_t)colony_count; ++colony_idx) {
        int16_t unit_x;
        int16_t stack_head;
        int16_t military_count;
        int16_t spacing;
        int16_t unit_idx;

        select_colony((uint8_t)colony_idx);
        if (current_colony->nation != (uint8_t)nation) {
            continue;
        }

        render_colony_tile(
            cur_y,
            (int16_t)(left_x + 2),
            (int16_t)current_colony_flag_id,
            0,
            1,
            100,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);

        ovl05_draw_text(current_colony->name, (int16_t)(left_x + 23), (int16_t)(cur_y + 7), 0x92);

        unit_x = 110;
        stack_head = find_unit_at_tile(current_colony->x, current_colony->y);
        military_count = get_unit_type_capability((uint8_t)stack_head, CHAIN_QUERY_NONSHIP_ATTACK_COUNT);
        evacuate_units_from_tile(stack_head, 1);
        stack_head = find_unit_chain_tail_a((uint8_t)stack_head);
        if (military_count <= 0) {
            ++military_count;
        }
        spacing = ovl05_clamp_value((int16_t)(210 / military_count), 1, 18);

        for (unit_idx = stack_head; unit_idx >= 0; unit_idx = get_unit_next_link((uint8_t)unit_idx)) {
            uint8_t u_type = Unit[unit_idx].type;
            if (ovl05_unit_types[u_type].attack_base < 1) {
                continue;
            }
            if (u_type >= 13 && u_type <= 18) {
                continue;
            }
            if (unit_x <= 300) {
                render_unit_tile(unit_x, 0, unit_idx, 100, -1, cur_y);
                unit_x = (int16_t)(unit_x + spacing);
            }
        }

        cur_y += 17;
        ++rows_on_page;
        if (rows_on_page >= 9) {
            draw_report_heading(-2, -1);
            ovl05_restore_clip(0, 0, 0, 200, 320, 0);
            wait_for_input_event();
            report_routine_1e80();
            left_x = 2;
            cur_y = 20;
            rows_on_page = 0;
            shown_any_page = 1;
        }
    }

    if (rows_on_page != 0 || shown_any_page == 0) {
        draw_report_heading(-2, -1);
        ovl05_restore_clip(0, 0, 0, 200, 320, 0);
        wait_for_input_event();
    }

    report_routine_1bec(nation);
}

/* Draw the Naval Advisor background, column titles, and table grid. */
void report_routine_20b4(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 2;
    int16_t i;

    ovl_04_thunk_0582(nation);
    load_report_background(7);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_naval_title), 0, 320, 5, 0x90);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_naval_col_ship);
    ovl05_draw_centered_text(text_buffer, left_x, 80, 27, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_naval_col_cargo);
    ovl05_draw_centered_text(text_buffer, 82, 80, 27, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_naval_col_location);
    ovl05_draw_centered_text(text_buffer, 162, 80, 27, 0x92);

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, ovl05_str_naval_col_dest);
    ovl05_draw_centered_text(text_buffer, 242, 76, 27, 0x92);

    for (i = 1; i <= 3; ++i) {
        ovl05_draw_vline_clipped(
            (int16_t)(i * 80 + left_x),
            25,
            180,
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }

    for (i = 0; i < 8; ++i) {
        ovl05_draw_hline_clipped(
            2,
            0x13A,
            (int16_t)((i + 2) * 20),
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }
}

/* Render the Naval Advisor fleet and cargo listing for `nation`. */
void report_routine_220c(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 2;
    int16_t cur_y = 42;
    int16_t shown_any_page = 0;
    int16_t rows_on_page = 0;
    int16_t unit_idx;

    report_routine_20b4(nation);

    for (unit_idx = 0; unit_idx < (int16_t)unit_count; ++unit_idx) {
        uint8_t u_type;
        int16_t is_ship;
        int16_t cargo_x;
        int16_t cargo_y;
        int16_t hold;
        int16_t text_y;
        int16_t col_x;
        int16_t ux;
        int16_t uy;

        if ((Unit[unit_idx].owner & 0x0Fu) != (uint8_t)nation) {
            continue;
        }

        u_type = Unit[unit_idx].type;
        is_ship = (u_type >= 13 && u_type <= 18);
        if (!is_ship && buildable_tile_is_ocean(Unit[unit_idx].x, Unit[unit_idx].y) == 0) {
            continue;
        }

        render_unit_tile(is_ship ? left_x : (int16_t)(left_x + 86), 0, unit_idx, 100, 0, cur_y);

        /* Draw carried cargo icons. */
        cargo_y = (int16_t)(cur_y + 3);
        cargo_x = (int16_t)(left_x + 86);
        for (hold = 0; hold < (int16_t)Unit[unit_idx].holds_occupied; ++hold) {
            int16_t cargo_type = get_sorted_pos((uint8_t)unit_idx, (uint8_t)hold);
            int16_t amount = (int16_t)get_nibble((uint8_t)unit_idx, (uint8_t)hold);
            int16_t sprite_base = (amount < 100) ? 39 : 23;
            ovl05_draw_sprite_clipped(
                (int16_t)(sprite_base + cargo_type),
                cargo_x,
                ovl05_surface_words,
                cargo_y,
                ovl05_sprite_table_offset,
                ovl05_sprite_table_segment);
            cargo_x += 12;
        }

        /* Unit type name. */
        text_y = (int16_t)(cur_y + 6);
        col_x = (int16_t)(left_x + 24);
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_unit_types[u_type].name_id);
        ovl05_draw_text(text_buffer, is_ship ? col_x : (int16_t)(col_x + 86), text_y, 97);

        /* Current location. */
        ux = (int16_t)Unit[unit_idx].x;
        uy = (int16_t)Unit[unit_idx].y;
        text_buffer[0] = 0;
        ovl_09_thunk_1F82(text_buffer, ux, uy, (int16_t)(Unit[unit_idx].owner & 0x0Fu), 0);
        ovl05_draw_centered_text(text_buffer, (int16_t)(left_x + 160), 80, text_y, 97);

        /* Destination / sea-lane target. */
        col_x = (int16_t)(left_x + 240);
        if (Unit[unit_idx].order == 3 || Unit[unit_idx].order == 11 || Unit[unit_idx].order == 2) {
            ux = (int16_t)Unit[unit_idx].goto_x;
            uy = (int16_t)Unit[unit_idx].goto_y;
            text_buffer[0] = 0;
            ovl_09_thunk_1F82(text_buffer, ux, uy, nation, 1);
            ovl05_draw_centered_text(text_buffer, col_x, 76, text_y, 97);
        } else if (check_bounds_2d((uint8_t)ux, (uint8_t)uy) == 0) {
            uint8_t diff = (uint8_t)((uint8_t)nation - (uint8_t)ux);
            text_buffer[0] = 0;
            if (diff == 24 || diff == 28) {
                crt_strcpy(text_buffer, player_array[nation].country);
            } else if (diff == 12 || diff == 16) {
                ovl05_append_format(text_buffer, ovl05_nation_name_ids[nation]);
            }
            ovl05_draw_centered_text(text_buffer, col_x, 76, text_y, 97);
        }

        cur_y += 20;
        ++rows_on_page;
        if (rows_on_page >= 7) {
            draw_report_heading(-2, -1);
            ovl05_restore_clip(0, 0, 0, 200, 320, 0);
            wait_for_input_event();
            report_routine_20b4(nation);
            left_x = 2;
            cur_y = 42;
            rows_on_page = 0;
            shown_any_page = 1;
        }
    }

    if (rows_on_page != 0 || shown_any_page == 0) {
        draw_report_heading(-2, -1);
        ovl05_restore_clip(0, 0, 0, 200, 320, 0);
        wait_for_input_event();
    }
}

/* Render the Foreign Affairs Advisor report for `nation`. */
void render_foreign_affairs_report(int16_t nation) {
    uint8_t text_buffer[80];
    int16_t left_x = 2;
    int16_t cur_y = 13;
    int16_t i;
    int16_t other;

    if ((ovl05_game_flags_lo & 1u) != 0) {
        ovl05_show_message_dialog(ovl05_foreign_disabled_key, 1);
        return;
    }

    ovl_04_thunk_0582(nation);
    load_report_background(8);
    ovl05_draw_centered_text(find_nth_string_in_buf(ovl05_str_foreign_title), 0, 320, 2, 0x90);

    for (i = 0; i < 4; ++i) {
        ovl05_draw_hline_clipped(
            0,
            0x13F,
            (int16_t)(i * 45 + cur_y - 3),
            119,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);
    }

    for (i = 0; i < 4; ++i) {
        int16_t section_top = cur_y;
        int16_t cursor_x;
        int16_t line_step;
        int16_t drew_relation;

        /* Leader and nation heading. */
        text_buffer[0] = 0;
        crt_strcat(text_buffer, player_array[i].name);
        ovl05_append_format(text_buffer, ovl05_str_comma_of);
        ovl_dispatch_50(text_buffer);
        cursor_x = ovl05_draw_text(text_buffer, left_x, cur_y, 146);

        text_buffer[0] = 0;
        if ((ovl05_nations[i].flags & 4u) != 0) {
            ovl05_append_format(text_buffer, ovl05_str_independent_prefix);
            ovl_dispatch_50(text_buffer);
        }
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b_cached((uint8_t)i));
        ovl_dispatch_55(text_buffer);
        ovl05_draw_text(text_buffer, cursor_x, cur_y, 97);

        line_step = (int16_t)((int16_t)(*ovl05_font_89e) + 1);
        cur_y = (int16_t)(cur_y + line_step);

        if (i == display_lookup_secondary_index) {
            text_buffer[0] = 0;
            cur_y = (int16_t)(cur_y + line_step);
            ovl05_append_format(text_buffer, ovl05_str_eliminated);
            ovl05_draw_centered_text(text_buffer, 0, 320, cur_y, 0x91);
            cur_y = (int16_t)(section_top + 45);
            continue;
        }

        /* Detailed intelligence (if player has Franklin or debug reveal). */
        if (get_nation_bit_flag((uint8_t)nation, 4) != 0 || ovl05_debug_reveal != 0) {
            int16_t merchant_strength;

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_colonies_label);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, (int16_t)wagon_train_limit_by_nation[i]);
            ovl05_draw_text(text_buffer, left_x, cur_y, 0x91);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_avg_size_label);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, ovl05_nation_avg_colony_pop[i]);
            ovl05_draw_text(text_buffer, 80, cur_y, 0x91);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_population_label);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, (int16_t)ovl05_nation_colonist_count[i]);
            ovl05_draw_text(text_buffer, 160, cur_y, 0x91);

            cur_y = (int16_t)(cur_y + line_step);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_military_label);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, (int16_t)(ovl05_nation_attack_total[i] >> 3));
            ovl05_draw_text(text_buffer, left_x, cur_y, 0x91);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_merchant_label);
            ovl_dispatch_55(text_buffer);
            merchant_strength = (int16_t)(((int16_t)ovl05_fleet_counts[i].count_a + (int16_t)ovl05_fleet_counts[i].count_b) << 3);
            append_int_to_buf(text_buffer, merchant_strength);
            ovl05_draw_text(text_buffer, 80, cur_y, 0x91);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_naval_label);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, (int16_t)ovl05_nation_ship_capacity[i]);
            ovl05_draw_text(text_buffer, 160, cur_y, 0x91);
        }

        cur_y = (int16_t)(cur_y + line_step);
        cursor_x = left_x;
        drew_relation = 0;

        /* Diplomatic relations with other European powers. */
        for (other = 0; other < 4; ++other) {
            int16_t status_x;
            int16_t at_war;
            uint16_t status_str;
            int16_t status_color;

            if (other == i) {
                continue;
            }
            if ((colony_flag_byte_get((uint8_t)i, (uint8_t)other) & 0x20u) == 0) {
                continue;
            }
            if (other == display_lookup_secondary_index) {
                continue;
            }

            drew_relation = 1;
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_foreign_nation_name_ids[other]);
            ovl_dispatch_55(text_buffer);
            status_x = ovl05_draw_text(text_buffer, cursor_x, cur_y, 0x91);

            text_buffer[0] = 0;
            at_war = (int16_t)(colony_flag_byte_get((uint8_t)i, (uint8_t)other) & 0x40u);
            status_str = ovl05_string_table_2dba[at_war != 0 ? 0x66 : 0x65];
            ovl05_append_format(text_buffer, status_str);
            status_color = (at_war != 0) ? 15 : 12;
            ovl05_draw_text(text_buffer, status_x, cur_y, status_color);

            if (cursor_x < 80) {
                cursor_x = 80;
            } else {
                cursor_x += 80;
            }
        }

        if (drew_relation != 0) {
            cur_y = (int16_t)(cur_y + line_step);
        }

        /* Rebel vs Tory breakdown if not independent. */
        if ((ovl05_nations[i].flags & 4u) == 0) {
            int16_t pop = (int16_t)ovl05_nation_colonist_count[i];
            int16_t rebels = (int16_t)((pop * (int16_t)ovl05_nations[i].rebel_pct) / 100);
            int16_t tories = (int16_t)(pop - rebels);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, (uint16_t)display_lookup_a_primary);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, rebels);
            ovl05_draw_text(text_buffer, left_x, cur_y, 0x91);

            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, (uint16_t)display_lookup_a_secondary);
            ovl_dispatch_55(text_buffer);
            append_int_to_buf(text_buffer, tories);
            ovl05_draw_text(text_buffer, 80, cur_y, 0x91);
        }

        cur_y = (int16_t)(section_top + 45);
    }

    draw_report_heading(-2, -1);
    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    wait_for_input_event();
}

/* Draw the wooden panel backdrop used by the score and Hall of Fame screens. */
void draw_wood_panel(void) {
    if (ovl05_draw_wood_panel_resource(
            ovl05_wood_panel_resource,
            screen_height,
            screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment,
            0) != 0) {
        ovl05_fill_report_surface(
            8,
            screen_height,
            screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment);
    }
}

/* Advance the staggered citizen-icon grid cursor and draw `sprite_id` if on screen. */
void advance_report_sprite(int16_t sprite_id) {
    ovl05_report_sprite_x += 8;
    if (ovl05_report_sprite_x >= 0x124) {
        ovl05_report_sprite_y += 8;
        ovl05_report_sprite_x = (int16_t)(16 + ((ovl05_report_sprite_x & 8) >> 1));
    }
    if (ovl05_report_sprite_y < 0x90) {
        ovl05_draw_sprite_clipped(
            sprite_id,
            ovl05_report_sprite_x,
            ovl05_surface_words,
            ovl05_report_sprite_y,
            ovl05_sprite_table_offset,
            ovl05_sprite_table_segment);
    }
}

/* Calculate the player's Colonization score, optionally rendering the score screen
 * when `draw_flag != 0`. Returns the total score. */
int16_t report_routine_2ba2(int16_t draw_flag) {
    uint8_t text_buffer[80];
    int16_t indep_year = (int16_t)((int16_t)ovl05_indep_year_mod100 + 100 * (int16_t)ovl05_indep_century);
    int16_t other_indep_count = 0;
    int16_t citizen_score = 0;
    int16_t gold_score = 0;
    int16_t rebel_score = 0;
    int16_t indep_bonus_pct = 0;
    int16_t bells_score = 0;
    int16_t burned_penalty = 0;
    int16_t fathers_score = 0;
    int16_t early_indep_score = 0;
    int16_t total_score = 0;
    int16_t player_nation;
    int16_t cur_x = 16;
    int16_t cur_y = 24;
    int16_t label_x;
    int16_t father_y;
    int16_t i;
    int16_t slot;
    int16_t prof = 0;

    for (i = 0; i < 4; ++i) {
        if (i != display_lookup_primary_index && (ovl05_nations[i].flags & 4u) != 0) {
            ++other_indep_count;
        }
    }

    player_nation = display_lookup_primary_index;

    if (draw_flag != 0) {
        draw_wood_panel();
        cur_y = 5;
        ovl05_draw_centered_text(
            find_nth_string_in_buf(ovl05_str_score_title),
            0,
            320,
            cur_y,
            (int16_t)ovl05_text_color_highlight);

        if ((ovl05_game_flags_lo & 16u) != 0) {
            cur_y = 97;
            ovl05_draw_centered_text(
                find_nth_string_in_buf(ovl05_str_cheat_no_score),
                0,
                320,
                cur_y,
                (int16_t)ovl05_text_color_normal);
            ovl05_restore_clip(0, 0, 0, 200, 320, 0);
            ovl05_drain_input_queue();
            wait_for_input_event();
            return total_score;
        }

        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_difficulty_name_ids[difficulty]);
        ovl_dispatch_50(text_buffer);
        crt_strcat(text_buffer, player_array[player_nation].name);
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_of_2de0);
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b((uint8_t)player_nation));
        ovl_dispatch_55(text_buffer);
        ovl05_append_format(text_buffer, ovl05_season_name_ids[autumn]);
        ovl_dispatch_50(text_buffer);
        append_int_to_buf(text_buffer, (int16_t)year);
        ovl05_draw_centered_text(text_buffer, 0, 320, cur_y, (int16_t)ovl05_text_color_highlight);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    /* Tally citizen score across colonies and active units. */
    cur_y = 24;
    cur_x = 16;
    ovl05_report_sprite_x = 16;
    ovl05_report_sprite_y = 32;

    for (i = 0; i < (int16_t)colony_count; ++i) {
        select_colony((uint8_t)i);
        if (current_colony->nation != (uint8_t)player_nation) {
            if ((ovl05_game_flags_lo & 1u) == 0 || current_colony->nation != ovl05_rebel_nation_id) {
                continue;
            }
        }
        for (slot = 0; slot < (int16_t)current_colony->population; ++slot) {
            int16_t sprite_id;
            prof = get_player_field_40((uint8_t)slot);
            sprite_id = (int16_t)get_sprite_display_index((uint16_t)prof);
            if (draw_flag != 0) {
                advance_report_sprite(sprite_id);
            }
            if (prof == 28) {
                citizen_score += 2;
            } else if (prof == 25 || prof == 26 || prof == 27) {
                ++citizen_score;
            } else {
                citizen_score += 4;
            }
        }
    }

    for (i = 0; i < (int16_t)unit_count; ++i) {
        int16_t sprite_id;

        if ((Unit[i].owner & 0x0Fu) != (uint8_t)player_nation) {
            if ((ovl05_game_flags_lo & 1u) == 0 || player_nation != display_lookup_secondary_index) {
                continue;
            }
        }
        if (get_colony_owner_status((uint8_t)i) < 0) {
            continue;
        }
        sprite_id = get_unit_cargo_sprite((uint8_t)i);
        if (sprite_id >= 0x4A && sprite_id <= 0x4E) {
            prof = (int16_t)(int8_t)Unit[i].profession;
            sprite_id = (int16_t)get_sprite_display_index((uint16_t)prof);
        }
        if (draw_flag != 0) {
            advance_report_sprite(sprite_id);
        }
        if (prof == 28) {
            citizen_score += 2;
        } else if (prof == 25 || prof == 26 || prof == 27) {
            ++citizen_score;
        } else {
            citizen_score += 4;
        }
    }

    if (draw_flag != 0) {
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, (uint16_t)get_type_value_b((uint8_t)player_nation));
        ovl_dispatch_50(text_buffer);
        ovl05_append_format(text_buffer, ovl05_str_citizens_label);
        ovl_dispatch_55(text_buffer);
        ovl_dispatch_50(text_buffer);
        ovl_dispatch_66(text_buffer);
        append_int_to_buf(text_buffer, citizen_score);
        ovl05_draw_text(text_buffer, cur_x, cur_y, (int16_t)ovl05_text_color_normal);
    }

    /* Founding Fathers score (5 points each). */
    label_x = 16;
    cur_y = (int16_t)(ovl05_report_sprite_y + 20);
    father_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);

    for (i = 0; i < 25; ++i) {
        if (get_nation_bit_flag((uint8_t)player_nation, (uint8_t)i) == 0) {
            continue;
        }
        fathers_score += 5;
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_father_strings[i].name_id);
            if (father_y <= 0x90) {
                ovl05_draw_text(text_buffer, label_x, father_y, (int16_t)ovl05_text_color_normal);
            }
            label_x += 72;
            if (label_x > 300) {
                label_x = 16;
                father_y = (int16_t)(father_y + (int16_t)(*ovl05_font_89e) + 1);
            }
        }
    }

    text_buffer[0] = 0;
    ovl05_append_format(text_buffer, (uint16_t)get_type_value_b((uint8_t)player_nation));
    ovl_dispatch_50(text_buffer);
    ovl05_append_format(text_buffer, ovl05_str_fathers_score_label);
    ovl_dispatch_55(text_buffer);
    ovl_dispatch_66(text_buffer);
    append_int_to_buf(text_buffer, fathers_score);
    ovl05_draw_text(text_buffer, cur_x, cur_y, (int16_t)ovl05_text_color_normal);

    if (cur_y <= 0x90) {
        cur_y = 0x96;
    } else {
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    /* Gold (1 point per 1,000) and burned Indian villages penalty. */
    cur_x = 16;
    label_x = 16;
    ovl_04_thunk_0582(player_nation);

    if (ovl05_nation_stats->treasury_gold >= 1000) {
        gold_score = (int16_t)(ovl05_nation_stats->treasury_gold / 1000);
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_trade_col_gold);
            ovl_dispatch_55(text_buffer);
            ovl_dispatch_5E(text_buffer);
            append_formatted_words_with_suffix(
                text_buffer,
                (uint16_t)(ovl05_nation_stats->treasury_gold & 0xFFFF),
                (uint16_t)((uint32_t)ovl05_nation_stats->treasury_gold >> 16));
            ovl_dispatch_60(text_buffer);
            ovl_dispatch_50(text_buffer);
            ovl_dispatch_66(text_buffer);
            append_int_to_buf(text_buffer, gold_score);
            label_x = (int16_t)(ovl05_draw_text(text_buffer, 16, cur_y, (int16_t)ovl05_text_color_normal) + 20);
        }
    }

    if (ovl05_nation_stats->villages_burned != 0) {
        burned_penalty = (int16_t)((int16_t)ovl05_nation_stats->villages_burned * (int16_t)(-1 - (int16_t)difficulty));
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            append_int_to_buf(text_buffer, (int16_t)ovl05_nation_stats->villages_burned);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(text_buffer, ovl05_str_villages_burned);
            ovl_dispatch_55(text_buffer);
            ovl_dispatch_50(text_buffer);
            append_int_to_buf(text_buffer, burned_penalty);
            label_x = (int16_t)(ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_normal) + 20);
        }
    }

    /* Rebel sentiment and early-independence bonus. */
    cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    label_x = cur_x;

    if (ovl05_rebel_pct_global != 0) {
        rebel_score = ovl05_rebel_pct_global;
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_rebel_label);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(text_buffer, ovl05_str_sentiment_label);
            ovl_dispatch_55(text_buffer);
            ovl_dispatch_50(text_buffer);
            ovl_dispatch_66(text_buffer);
            append_int_to_buf(text_buffer, rebel_score);
            label_x = (int16_t)(ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_normal) + 20);
        }
    }

    if ((ovl05_game_flags_lo & 8u) != 0 && indep_year < 1780) {
        early_indep_score = (int16_t)((1780 - indep_year) * 2);
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_early_indep_label);
            ovl_dispatch_50(text_buffer);
            ovl_dispatch_5E(text_buffer);
            ovl05_append_format(text_buffer, ovl05_season_name_ids[autumn]);
            ovl_dispatch_50(text_buffer);
            append_int_to_buf(text_buffer, (int16_t)year);
            ovl_dispatch_60(text_buffer);
            ovl_dispatch_55(text_buffer);
            ovl_dispatch_50(text_buffer);
            ovl_dispatch_66(text_buffer);
            append_int_to_buf(text_buffer, early_indep_score);
            label_x = (int16_t)(ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_normal) + 20);
        }
    }

    if (ovl05_rebel_pct_global != 0 || ((ovl05_game_flags_lo & 8u) != 0 && indep_year < 1780)) {
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    /* Post-independence Liberty Bells bonus & War of Independence multiplier. */
    label_x = cur_x;
    if ((ovl05_game_flags_lo & 2u) != 0 && ovl05_nation_stats->liberty_bells >= 100) {
        bells_score = (int16_t)(ovl05_nation_stats->liberty_bells / 100);
        if (bells_score > 100) {
            bells_score = 100;
        }
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_str_liberty_bonus_label);
        ovl_dispatch_55(text_buffer);
        ovl_dispatch_66(text_buffer);
        append_int_to_buf(text_buffer, bells_score);
        label_x = (int16_t)(ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_normal) + 20);
    }

    if ((ovl05_game_flags_lo & 8u) != 0) {
        indep_bonus_pct = (int16_t)(100 >> (uint8_t)other_indep_count);
        if (draw_flag != 0) {
            text_buffer[0] = 0;
            ovl05_append_format(text_buffer, ovl05_str_independence_word);
            ovl_dispatch_50(text_buffer);
            ovl05_append_format(text_buffer, ovl05_str_bonus_word);
            if (other_indep_count != 0) {
                ovl_dispatch_50(text_buffer);
                ovl_dispatch_5E(text_buffer);
                append_int_to_buf(text_buffer, other_indep_count);
                ovl_dispatch_50(text_buffer);
                ovl05_append_format(text_buffer, ovl05_str_other_indep_label);
                ovl_dispatch_60(text_buffer);
            }
            ovl_dispatch_55(text_buffer);
            ovl_dispatch_66(text_buffer);
            append_int_to_buf(text_buffer, indep_bonus_pct);
            ovl_dispatch_5C(text_buffer);
            label_x = (int16_t)(ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_normal) + 20);
        }
    }

    if ((ovl05_game_flags_lo & 2u) != 0 || (ovl05_game_flags_lo & 8u) != 0) {
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    total_score = (int16_t)(
        early_indep_score +
        fathers_score +
        burned_penalty +
        bells_score +
        rebel_score +
        gold_score +
        citizen_score);

    if (indep_bonus_pct != 0) {
        int16_t bonus_eighths = (int16_t)(8 >> (uint8_t)other_indep_count);
        total_score = (int16_t)(((int32_t)total_score * (int32_t)(bonus_eighths + 8)) >> 3);
    }

    if (draw_flag != 0) {
        int16_t bar_width;

        label_x = cur_x;
        text_buffer[0] = 0;
        ovl05_append_format(text_buffer, ovl05_str_total_score_label);
        ovl_dispatch_55(text_buffer);
        append_int_to_buf(text_buffer, total_score);
        ovl05_draw_text(text_buffer, label_x, cur_y, (int16_t)ovl05_text_color_highlight);

        ovl05_fill_rect_solid(
            35,
            0xBA,
            250,
            (int16_t)ovl05_bar_color_bg,
            7,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);

        bar_width = ovl05_clamp_value((int16_t)(total_score >> 2), 0, 250);
        ovl05_fill_rect_solid(
            35,
            0xBA,
            bar_width,
            (int16_t)ovl05_text_color_normal,
            7,
            ovl05_surface_words[0],
            ovl05_surface_words[1],
            ovl05_surface_words[2],
            ovl05_surface_words[3]);

        ovl05_restore_clip(0, 0, 0, 200, 320, 0);
        ovl05_drain_input_queue();
        wait_for_input_event();
    }

    return total_score;
}

/* Compute the percentage score rating and historical-figure rank (`*out_rank`),
 * and optionally display the commemorative exploits screen when `draw_flag != 0`. */
int16_t report_routine_3680(int16_t draw_flag, int16_t *out_rank) {
    uint8_t saved_pal_head[12];
    uint8_t line_buf[80];
    uint8_t title_buf[80];
    uint8_t palette_buf[768];
    int16_t rank = -1;
    int16_t percent_score = 0;
    int16_t saved_palette_mode;
    int16_t raw_score;
    int16_t diff_mult;
    int16_t i;
    int16_t cur_y;
    struct Ovl05ScoreSprite *sprite;
    uint8_t *surname;
    int16_t music_track_id;

    if (out_rank != 0) {
        *out_rank = -1;
    }

    saved_palette_mode = ovl05_palette_mode;
    ovl05_palette_mode = 0;

    raw_score = report_routine_2ba2(0);
    if (raw_score <= 0) {
        return percent_score;
    }

    diff_mult = (int16_t)((int16_t)difficulty + 4);
    if (difficulty >= 3) {
        ++diff_mult;
    }
    if (difficulty >= 4) {
        ++diff_mult;
    }

    if (raw_score != 0) {
        percent_score = (int16_t)((diff_mult * raw_score) / 100);
        for (i = 1; i <= 24; ++i) {
            if ((i * i) / 3 < percent_score) {
                rank = (int16_t)(i - 1);
            }
        }
    }

    percent_score >>= 1;
    if (rank > 23) {
        rank = 23;
    }
    if (out_rank != 0) {
        *out_rank = rank;
    }

    if (rank < 0 || draw_flag == 0 || (ovl05_game_flags_lo & 16u) != 0) {
        return percent_score;
    }

    ovl05_prepare_score_audio();

    crt_strcpy(line_buf, ovl05_score_prefix);
    if (rank < 9) {
        crt_strcat(line_buf, ovl05_zero_digit_str);
    }
    append_int_to_buf(line_buf, (int16_t)(rank + 1));

    ovl05_clear_screen_and_viewport();
    if (ovl05_load_report_image(
            ovl05_woodpan2_name,
            (int16_t)screen_height,
            (int16_t)screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment,
            0,
            palette_buf) != 0) {
        ovl05_fill_report_surface(
            0,
            screen_height,
            screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment);
    } else {
        ovl05_upload_vga_palette(palette_buf);
    }

    casm_memcpy_bytes(saved_pal_head, palette_buf, 12);
    ovl05_active_palette_ptr = palette_buf;
    sprite = ovl05_load_score_sprite(line_buf, 0);
    ovl05_active_palette_ptr = 0;
    casm_memcpy_bytes(palette_buf, saved_pal_head, 12);
    ovl05_upload_vga_palette(palette_buf);

    /* Draw the 3 header lines from GAME / EXPLOITS. */
    cur_y = 5;
    ovl05_open_text_section(ovl05_game_section_name, ovl05_exploits_section);
    ovl05_set_dialog_string(0, player_array[display_lookup_primary_index].country);
    ovl05_set_dialog_number(0, (int32_t)percent_score);

    for (i = 0; i < 3; ++i) {
        ovl05_read_text_line();
        ovl05_format_text_template(ovl05_text_scratch, line_buf);
        ovl05_draw_centered_text(line_buf, 0, 320, cur_y, 0xFC);
        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_89e) + 1);
    }

    /* Draw the historical comparison ladder from SCORE. */
    ovl05_open_text_section(0, ovl05_score_section);
    for (i = 0; i <= rank; ++i) {
        int16_t row_y = (int16_t)(0xC3 - ((int16_t)(*ovl05_font_89e) + 1) * (i + 1));
        int16_t color = (i == rank) ? 0xFC : 0xFE;

        ovl05_read_text_line();
        crt_strcpy(line_buf, ovl05_next_text_token());
        crt_strcpy(title_buf, ovl05_next_text_token());
        ovl05_draw_centered_text(line_buf, 160, 160, row_y, color);
    }
    ovl05_close_text_section();

    /* Draw the commemorative statue caption using the player's surname. */
    surname = ovl05_strchr(player_array[display_lookup_primary_index].name, ' ');
    if (surname == 0) {
        surname = player_array[display_lookup_primary_index].name;
    }
    ovl05_set_dialog_string(0, surname);
    ovl05_format_text_template(title_buf, line_buf);
    ovl05_draw_centered_text(line_buf, 34, 140, 0x8E, 0xFC);

    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    if (sprite != 0) {
        ovl05_draw_sprite_scaled(
            1,
            sprite->x_pos,
            ovl05_surface_words,
            100,
            sprite->y_pos,
            sprite);
    }

    if (rank >= 23) {
        music_track_id = 36;
    } else if (rank > 6) {
        music_track_id = 37;
    } else {
        music_track_id = 33;
    }

    ovl05_play_score_music(music_track_id);
    ovl05_fade_to_screen(8);
    ovl05_finish_score_audio();
    ovl05_drain_input_queue();
    wait_for_input_event();

    ovl05_clear_screen_and_viewport();
    ovl05_upload_vga_palette(ovl05_saved_vga_palette);
    ovl05_palette_mode = saved_palette_mode;
    return percent_score;
}

/* Load, update with `new_entry` (if non-null), display, and save the Hall of Fame. */
void report_routine_3a66(struct Ovl05HallOfFameEntry *new_entry) {
    struct Ovl05HallOfFameEntry entries[6];
    uint8_t line_buf[80];
    struct CrtStream *stream;
    int16_t loaded_ok = 0;
    int16_t inserted_slot = -1;
    int16_t i;
    int16_t j;
    int16_t cur_y;
    int16_t left_x;
    int16_t indent_x;

    stream = ovl05_fopen(ovl05_hof_filename, ovl05_hof_read_mode);
    if (stream != 0) {
        loaded_ok = 1;
        if (crt_fread((uint8_t *)entries, 210, 1, stream) == 0) {
            loaded_ok = 0;
        }
        file_close_impl(stream);
        stream = 0;
    }

    for (i = 0; i < 6; ++i) {
        if (loaded_ok == 0 || i == 5) {
            entries[i].leader_name[0] = 0;
            entries[i].nation = -1;
            entries[i].score = -1;
            entries[i].percent_score = -1;
            entries[i].difficulty = 0;
            entries[i].year = 0;
            entries[i].autumn = 0;
            entries[i].independent_flag = 0;
            entries[i].victory_flag = 0;
        }
    }

    /* Insert the new Hall of Fame record in descending percent_score order. */
    if (new_entry != 0) {
        for (i = 0; i < 6; ++i) {
            if (entries[i].percent_score < new_entry->percent_score || i == 5) {
                for (j = 5; j > i; --j) {
                    entries[j] = entries[j - 1];
                }
                entries[i] = *new_entry;
                inserted_slot = i;
                new_entry = 0;
                break;
            }
        }
    }

    if (ovl05_draw_wood_panel_resource(
            ovl05_woodpanl_name,
            screen_height,
            screen_width,
            ovl05_surface_offset,
            ovl05_surface_segment,
            0) != 0) {
        return;
    }

    ovl05_draw_centered_dialog_text(
        find_nth_string_in_buf(ovl05_str_hof_title),
        0,
        320,
        3,
        (int16_t)ovl05_text_color_normal,
        (int16_t)ovl05_text_color_shadow);

    cur_y = 16;
    left_x = 10;

    for (i = 0; i < 5; ++i) {
        int16_t display_idx = (i == 4 && inserted_slot == 5) ? 5 : i;
        int16_t fg_color;

        if (entries[display_idx].nation < 0) {
            continue;
        }

        fg_color = (display_idx == inserted_slot)
            ? (int16_t)ovl05_text_color_highlight
            : (int16_t)ovl05_text_color_normal;

        cur_y += 4;

        /* Line 1: Rank. Difficulty Leader of [Independent] Nation */
        line_buf[0] = 0;
        append_int_to_buf(line_buf, (int16_t)(display_idx + 1));
        ovl_dispatch_58(line_buf);
        ovl05_append_format(line_buf, ovl05_difficulty_name_ids[entries[i].difficulty]);
        ovl_dispatch_50(line_buf);
        crt_strcat(line_buf, entries[i].leader_name);
        ovl_dispatch_50(line_buf);
        ovl05_append_format(line_buf, ovl05_str_of_2de0);
        ovl_dispatch_50(line_buf);
        if (entries[i].independent_flag != 0) {
            ovl05_append_format(line_buf, ovl05_str_independent_prefix);
            ovl_dispatch_50(line_buf);
        }
        ovl05_append_format(line_buf, (uint16_t)get_type_value_b((uint8_t)entries[i].nation));
        ovl05_draw_dialog_text_colored(line_buf, left_x, cur_y, fg_color, (int16_t)ovl05_text_color_shadow);

        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_268a) + 2);
        indent_x = (int16_t)(left_x + 15);

        /* Line 2: Title / outcome, year, and raw score. */
        line_buf[0] = 0;
        if (entries[i].victory_flag != 0) {
            ovl05_append_format(line_buf, ovl05_str_hof_president_word);
            ovl_dispatch_52(line_buf);
            ovl05_load_indexed_name(ovl05_names_file, ovl05_independent_section, entries[i].nation);
            crt_strcat(line_buf, ovl05_text_scratch);
        } else if (entries[i].independent_flag != 0) {
            ovl05_append_format(line_buf, ovl05_str_hof_rebel_word);
        } else {
            ovl05_append_format(line_buf, ovl05_str_hof_viceroy_word);
            ovl_dispatch_52(line_buf);
            ovl05_append_format(line_buf, (uint16_t)get_type_value_b((uint8_t)entries[i].nation));
            ovl_dispatch_50(line_buf);
            ovl05_append_format(line_buf, ovl05_str_colonies_label);
        }

        ovl_dispatch_50(line_buf);
        ovl05_append_format(line_buf, ovl05_str_hof_in_word);
        ovl_dispatch_50(line_buf);
        ovl05_append_format(line_buf, ovl05_str_hof_year_word);
        ovl_dispatch_50(line_buf);
        append_int_to_buf(line_buf, entries[i].year);
        ovl_dispatch_58(line_buf);
        ovl05_append_format(line_buf, ovl05_str_hof_score_word);
        ovl_dispatch_55(line_buf);
        append_int_to_buf(line_buf, entries[i].score);
        ovl05_draw_dialog_text_colored(line_buf, indent_x, cur_y, fg_color, (int16_t)ovl05_text_color_shadow);

        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_268a) + 2);

        /* Line 3: Colonization rating percentage. */
        line_buf[0] = 0;
        crt_strcat(line_buf, ovl05_hof_pct_prefix);
        ovl05_append_format(line_buf, ovl05_str_hof_rating_word);
        ovl_dispatch_55(line_buf);
        append_int_to_buf(line_buf, entries[i].percent_score);
        ovl_dispatch_5C(line_buf);
        crt_strcat(line_buf, ovl05_hof_pct_suffix);
        ovl05_draw_centered_dialog_text(line_buf, 0, 320, cur_y, fg_color, (int16_t)ovl05_text_color_shadow);

        cur_y = (int16_t)(cur_y + (int16_t)(*ovl05_font_268a) + 1);
    }

    ovl05_restore_clip(0, 0, 0, 200, 320, 0);
    ovl05_drain_input_queue();
    wait_for_input_event();

    stream = ovl05_fopen(ovl05_hof_write_filename, ovl05_hof_write_mode);
    if (stream != 0) {
        crt_fwrite((uint8_t *)entries, 210, 1, stream);
        file_close_impl(stream);
    }
}

/* Assemble the endgame Hall of Fame record, display the rating exploits screen,
 * and present the Hall of Fame. */
void show_endgame_report(void) {
    struct Ovl05HallOfFameEntry entry;
    int16_t rank_out = -1;

    crt_strcpy(entry.leader_name, player_array[display_lookup_primary_index].name);
    entry.nation = display_lookup_primary_index;
    entry.independent_flag = (int16_t)(ovl05_game_flags_lo & 1u);
    entry.victory_flag = (int16_t)(ovl05_game_flags_lo & 8u);
    entry.year = (int16_t)year;
    entry.autumn = (int16_t)autumn;
    entry.difficulty = (int16_t)difficulty;
    entry.score = report_routine_2ba2(0);
    entry.percent_score = report_routine_3680(1, &rank_out);
    entry.rank = rank_out;

    report_routine_3a66(&entry);
}
