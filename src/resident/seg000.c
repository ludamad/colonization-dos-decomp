/* Resident segment 0 (seg000, image offsets 0x00000..0x0326B) of VICEROY.EXE
 * (Sid Meier's Colonization, 1994, MicroProse).
 *
 * Portable C99 standalone source covering all 93 included routines (100 func
 * entries plus 1 helper entry) and 3 inline data code routines from
 * src/viceroy/seg000.casm. Original byte-verified CASM disassembly remains in
 * src/viceroy/seg000.casm and src/routines/ .casm files. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* ── Module-local data structures ─────────────────────────────────────────── */

struct Seg000SurfaceDesc {
    uint16_t height;
    uint16_t stride;
    uint16_t offset;
    uint16_t segment;
};

struct Seg000SpriteMetric {
    uint8_t reserved[62];
    int16_t width;   /* +0x3E */
    int16_t height;  /* +0x40 */
};

struct Seg000SpriteTableEntry {
    uint8_t header[54];
    /* 12-byte descriptors start at +0x36; width at +0x3E, height at +0x40 */
};

struct Seg000SpriteEntry {
    int16_t x;
    int16_t y;
    int16_t field_04;
    int16_t field_06;
    int16_t width;   /* +0x08 */
    int16_t height;  /* +0x0A */
};

struct Seg000ScaledSpriteOut {
    int16_t field_00;
    int16_t field_02;
    int16_t field_04;
    int16_t field_06;
    int16_t width;   /* bp-0x36 relative to bp-0x3E */
    int16_t height;  /* bp-0x34 relative to bp-0x3E */
};

struct Seg000UnitTypeInfo {
    uint8_t base_sprite;  /* +0x00 (DS:0x5232) */
    uint8_t reserved_01;
    uint8_t reserved_02;
    uint8_t max_hp;       /* +0x03 (DS:0x5235) */
    uint8_t reserved_04[10];
};

struct Seg000TribeRecord {
    uint8_t x;            /* +0x00 (DS:0x54EC) */
    uint8_t y;            /* +0x01 (DS:0x54ED) */
    uint8_t nation;       /* +0x02 (DS:0x54EE) */
    uint8_t state;        /* +0x03 (DS:0x54EF) */
    uint8_t population;   /* +0x04 (DS:0x54F0) */
    int8_t mission;       /* +0x05 (DS:0x54F1) */
    uint8_t reserved[4];
    int16_t attitude[4];  /* +0x0A (DS:0x54F6), 18-byte stride */
};

struct Seg000TribeNationInfo {
    uint8_t settlement_style; /* +0x00 (DS:0x5AD8) */
    uint8_t reserved[77];     /* 78-byte stride */
};

struct Seg000ColonyRecord {
    uint8_t x;                       /* +0x00 (DS:0x5D46) */
    uint8_t y;                       /* +0x01 (DS:0x5D47) */
    uint8_t name[24];                /* +0x02 (DS:0x5D48) */
    uint8_t nation;                  /* +0x1A (DS:0x5D60) */
    uint8_t reserved_1b;             /* +0x1B (DS:0x5D61) */
    uint8_t status_flags;            /* +0x1C (DS:0x5D62) */
    uint8_t reserved_1d[2];          /* +0x1D..0x1E */
    int8_t population;               /* +0x1F (DS:0x5D65) */
    uint8_t body[154];               /* +0x20..0xB9 */
    uint8_t known_population[4];     /* +0xBA (DS:0x5E00) */
    uint8_t known_fortification[4];  /* +0xBE (DS:0x5E04) */
    uint8_t tail[8];                 /* +0xC2..0xC9 (202 bytes total) */
};

struct Seg000FontTableEntry {
    uint16_t resource_id; /* +0x00 (DS:0x2F74) */
    uint8_t reserved[14]; /* 16-byte stride */
};

/* ── Module-local data symbols (original DS offsets noted in comments) ────── */

extern uint8_t seg000_dialog_input_flag;                  /* DS:0x004B */
extern uint8_t seg000_dialog_append_suffix[];             /* DS:0x004D */
extern uint8_t seg000_dispatch_suffix_50[];               /* DS:0x0050 */
extern uint8_t seg000_dispatch_suffix_52[];               /* DS:0x0052 */
extern uint8_t seg000_dispatch_suffix_55[];               /* DS:0x0055 */
extern uint8_t seg000_dispatch_suffix_58[];               /* DS:0x0058 */
extern uint8_t seg000_dispatch_suffix_5c[];               /* DS:0x005C */
extern uint8_t seg000_dispatch_suffix_5e[];               /* DS:0x005E */
extern uint8_t seg000_dispatch_suffix_60[];               /* DS:0x0060 */
extern uint8_t seg000_dispatch_suffix_62[];               /* DS:0x0062 */
extern uint8_t seg000_dispatch_suffix_64[];               /* DS:0x0064 */
extern uint8_t seg000_dispatch_suffix_66[];               /* DS:0x0066 */
extern uint8_t seg000_dispatch_suffix_68[];               /* DS:0x0068 */
extern uint8_t seg000_dispatch_suffix_6a[];               /* DS:0x006A */
extern uint8_t seg000_zero_pad_char[];                    /* DS:0x006C */
extern uint8_t seg000_format_render_text_suffix[];        /* DS:0x006E */
extern int16_t seg000_scrollbar_number_indicators;        /* DS:0x0070 */
extern uint8_t seg000_intro_filename_prefix[];            /* DS:0x0072 */
extern uint8_t seg000_intro_zero_digit[];                 /* DS:0x0079 */
extern uint8_t seg000_intro_record_name[];                /* DS:0x007B */
extern uint8_t seg000_intro_dialog_prefix[];              /* DS:0x0084 */
extern int16_t seg000_intro_done;                         /* DS:0x008A */
extern int16_t seg000_intro_slide_count;                  /* DS:0x008C */
extern uint16_t seg000_intro_last_tick_low;               /* DS:0x0090 */
extern int16_t seg000_intro_last_tick_high;               /* DS:0x0092 */
extern int16_t seg000_music_requested_track;              /* DS:0x0094 */
extern uint16_t seg000_music_saved_era;                   /* DS:0x009C */
extern uint16_t seg000_midi_enabled;                      /* DS:0x00A4 */
extern uint8_t seg000_wrapped_text_prompt[];              /* DS:0x00F4 */
extern uint8_t seg000_zoom_shift;                         /* DS:0x0184 */
extern int16_t seg000_animation_render_scale;             /* DS:0x0186 */
extern int16_t seg000_timer_animation_enabled;            /* DS:0x0372 */
extern uint8_t seg000_timer_previous_buttons_low;         /* DS:0x07EE */
extern uint16_t seg000_turn_attack_pending;               /* DS:0x0826 */
extern uint8_t seg000_turn_exit_flag;                     /* DS:0x0828 */
extern uint16_t *seg000_tile_overlay_b;                   /* DS:0x082C */
extern uint16_t *seg000_tile_overlay_a;                   /* DS:0x082E */
extern uint8_t seg000_default_text_foreground;            /* DS:0x0830 */
extern uint8_t seg000_default_text_background;            /* DS:0x0833 */
extern uint16_t seg000_sprite_table_offset;               /* DS:0x083E */
extern uint16_t seg000_sprite_table_segment;              /* DS:0x0840 */
extern struct Seg000SpriteEntry *seg000_sprite_entries;   /* DS:0x083E (+0x36 header) */
extern uint8_t seg000_nation_colors[16];                  /* DS:0x0848 */
extern uint8_t seg000_tribe_colors[12];                   /* DS:0x084C */
extern uint8_t seg000_intro_text_filename[];              /* DS:0x087C */
extern uint8_t seg000_unit_render_display_flags;          /* DS:0x0894 */
extern uint16_t seg000_normal_font_offset;                /* DS:0x089E */
extern uint16_t seg000_normal_font_segment;               /* DS:0x08A0 */
extern uint8_t *seg000_normal_font_data;                  /* DS:0x089E far font header */
extern uint16_t *seg000_dialog_pattern_surface;           /* DS:0x14BA */
extern int16_t seg000_intro_text_x;                       /* DS:0x1F4A */
extern int16_t seg000_intro_text_y;                       /* DS:0x1F50 */
extern uint8_t seg000_intro_style_flags;                  /* DS:0x1F56 */
extern int16_t seg000_intro_display_restore;              /* DS:0x1F64 */
extern int16_t seg000_intro_display_enabled;              /* DS:0x1F6A */
extern uint16_t seg000_dialog_font_offset;                /* DS:0x268A */
extern uint16_t seg000_dialog_font_segment;               /* DS:0x268C */
extern int16_t seg000_display_list_counts[10];            /* DS:0x2CCE */
extern int16_t seg000_scrollbar_list_count;               /* DS:0x2CE0 */
extern int16_t seg000_display_list_secondary[9];          /* DS:0x2CE2 */
extern uint16_t seg000_display_list_entries[10];          /* DS:0x2CF4 */
extern uint16_t seg000_text_buffer_descriptor;            /* DS:0x2D40 */
extern uint8_t *seg000_text_buffer_base;                  /* DS:0x2D42 (far ptr) */
extern uint16_t seg000_text_buffer_entry_count;           /* DS:0x2D52 */
extern uint8_t seg000_dialog_text_buffer[80];             /* DS:0x2D54 */
extern uint16_t seg000_timed_input_deadline_low;          /* DS:0x2DA4 */
extern uint16_t seg000_timed_input_deadline_high;         /* DS:0x2DA6 */
extern uint16_t seg000_back_buffer_offset;                /* DS:0x2DAC */
extern uint16_t seg000_back_buffer_segment;               /* DS:0x2DAE */
extern struct Seg000SurfaceDesc seg000_back_surface;      /* DS:0x2DA8 */
extern uint16_t seg000_font_secondary_resource;           /* DS:0x2DB0 */
extern uint16_t seg000_default_font_resource;             /* DS:0x2E0A */
extern struct Seg000FontTableEntry seg000_font_table[32]; /* DS:0x2F74 */
extern struct Seg000UnitTypeInfo seg000_unit_type_info[]; /* DS:0x5232 */
extern uint8_t seg000_game_options_low;                   /* DS:0x5382 */
extern uint8_t seg000_game_options_high;                  /* DS:0x5383 */
extern int16_t seg000_view_nation_word;                   /* DS:0x5396 */
extern int16_t seg000_unit_render_show_all;               /* DS:0x53A2 */
extern uint8_t seg000_event_flag_bytes[32];               /* DS:0x540A */
extern uint8_t seg000_unit_order_badge_chars[16];         /* DS:0x54DE */
extern struct Seg000TribeRecord seg000_tribes[];          /* DS:0x54EC */
extern int16_t seg000_tile_width;                         /* DS:0x5AD4 */
extern struct Seg000TribeNationInfo seg000_tribe_nations[]; /* DS:0x5AD8 */
extern struct Seg000ColonyRecord seg000_colonies[];       /* DS:0x5D46 */
extern int16_t seg000_tile_height;                        /* DS:0x8326 */
extern int16_t seg000_cursor_grid_offset_x;               /* DS:0x832A */
extern int16_t seg000_cursor_grid_offset_y;               /* DS:0x832C */
extern struct Seg000SurfaceDesc seg000_anim_save_surface; /* DS:0x8330 */
extern uint8_t seg000_intro_caption_buffer[];             /* DS:0x833C */
extern uint16_t seg000_intro_nation_resources[4];         /* DS:0x838C */
extern uint16_t seg000_intro_difficulty_resources[5];     /* DS:0x8394 */
extern struct Seg000SurfaceDesc seg000_intro_surface;     /* DS:0x839E */
extern uint16_t seg000_music_tempo_seed;                  /* DS:0x83A6 */
extern uint16_t seg000_music_phase_seed;                  /* DS:0x83A8 */
extern uint16_t seg000_mouse_present_display;             /* DS:0x83AC */
extern uint8_t seg000_bios_keyboard_shift_flags;          /* BDA 0040:0017 */

/* ── External resident / overlay helper prototypes (typed views) ──────────── */

extern void seg000_blit_tiled_region_ext(
    uint16_t dst_height, uint16_t dst_stride, uint16_t dst_off, uint16_t dst_seg,
    uint16_t pat_height, uint16_t pat_stride, uint16_t pat_off, uint16_t pat_seg,
    int16_t x, int16_t y, int16_t width, int16_t height, int16_t ox, int16_t oy); /* 0x0BF5:0x0000 */
extern void seg000_fill_rect_solid_ext(
    int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height,
    uint16_t surf_height, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg); /* 0x0B9E:0x000A */
extern void seg000_clear_surface_ext(
    uint8_t color, uint16_t surf_height, uint16_t surf_stride,
    uint16_t surf_off, uint16_t surf_seg); /* 0x0B8D:0x0004 */
extern void seg000_draw_dialog_frame_ext(
    int16_t left, int16_t top, int16_t right, int16_t color, int16_t bottom,
    uint16_t surf_height, uint16_t surf_stride, uint16_t surf_off, uint16_t surf_seg); /* 0x0BCA:0x0002 */
extern int16_t seg000_measure_string_width_ext(
    int16_t spacing, const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x0C2A:0x0006 */
extern int16_t seg000_render_font_string_ext(
    uint16_t *surface, int16_t x, int16_t y, int16_t spacing,
    const uint8_t *text, uint16_t font_off, uint16_t font_seg); /* 0x0C11:0x000C */
extern void seg000_draw_sprite_clipped_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, int16_t y,
    uint16_t table_off, uint16_t table_seg); /* 0x0C11:draw_sprite_clipped */
extern void seg000_draw_sprite_scaled_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, int16_t scale_pct,
    int16_t y, uint16_t table_off, uint16_t table_seg); /* draw_sprite_scaled */
extern void seg000_blit_sprite_solid_color_ext(
    uint16_t *surface, int16_t sprite_index, int16_t x, uint8_t color,
    int16_t y, uint16_t table_off, uint16_t table_seg); /* blit_sprite_solid_color */
extern void seg000_scale_sprite_entry_ext(
    int16_t sprite_index, int16_t x, int16_t y,
    struct Seg000ScaledSpriteOut *out_rect, int16_t scale_pct,
    uint16_t table_off, uint16_t table_seg); /* scale_sprite_entry */
extern int16_t seg000_hit_test_rect_ext(
    int16_t left, int16_t top, int16_t right, int16_t bottom); /* 0x0ACB:0x0006 */
extern void seg000_cursor_timer_setup_ext(void); /* 0x0ACB:0x0030 */
extern void seg000_cursor_timer_update_ext(int16_t mode); /* 0x0ACB:0x0056 */
extern void seg000_cursor_timer_tick_ext(int16_t mode, int16_t active); /* 0x0ACB:0x011A */
extern void seg000_set_palette_ext(const uint8_t *palette); /* 0x0ADE:0x0004 */
extern void seg000_set_mouse_callback_far(uint16_t offset, uint16_t segment); /* 0x0A29:0x021B */
extern int16_t seg000_find_unit_chain_tail_ext(int16_t unit_index); /* 0x0427:0x0002 */
extern int16_t seg000_unit_chain_prev_ext(int16_t unit_index); /* 0x0427:0x004A */
extern int16_t seg000_check_bounds_2d_ext(int16_t x, int16_t y); /* check_bounds_2d */
extern int16_t seg000_get_colony_flag_bit_ext(int16_t colony_index, int16_t bit_index); /* get_colony_flag_bit */
extern int16_t seg000_get_2d_table_word_ext(int16_t tribe_nation, int16_t european_nation); /* get_2d_table_word */
extern void seg000_check_viewport_scroll_ext(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t flags); /* check_viewport_scroll */
extern void seg000_format_nation_name_ext(int16_t nation, int16_t mode, uint8_t *buffer); /* 0x05B3:0x0144 */
extern int16_t seg000_load_intro_image_ext(
    uint8_t *filename, uint16_t surf_h, uint16_t surf_w, uint16_t surf_off,
    uint16_t surf_seg, int16_t flags, uint8_t *palette_out); /* 0x181F:0x044E */
extern int16_t seg000_music_acquire_lock_ext(int16_t lock_id); /* 0x1059:0x000A */
extern void seg000_music_release_driver_ext(void); /* 0x1059:0x005F */
extern int16_t seg000_music_seed_ext(uint16_t seed); /* 0x09EF:0x002C */
extern int16_t seg000_music_random_in_range_ext(int16_t minimum, int16_t maximum); /* 0x09EF:0x0032 */
extern void seg000_copy_vga_blit_ext(uint16_t src_off, uint16_t src_seg, uint16_t dst_off, uint16_t dst_seg, uint16_t mode); /* 0x0D1D:0x0132 */
extern uint8_t *seg000_strchr_ext(uint8_t *str, int16_t ch); /* 0x0D1D:0x0C56 */
extern uint16_t seg000_get_keyboard_mode_ext(void); /* 0x1047:0x011F */
extern void seg000_init_mouse_driver_ext(int16_t mode, int16_t flags); /* init_mouse_driver */
extern void seg000_cleanup_display_ext(void); /* 0x175D:0x06B3 */
extern void seg000_exec_wrapped_lines_ext(uint8_t *first_line, uint8_t **lines); /* crt_putenv / spawn */
extern void seg000_print_prompt_ext(const uint8_t *prompt); /* 0x0D1D:0x0712 */
extern void seg000_show_turn_message_ext(int16_t msg_id); /* 0x181F:0x05B6 */
extern uint8_t *seg000_surface_pixel_ptr_ext(const struct Seg000SurfaceDesc *surface, int16_t x, int16_t y); /* 0x0A4E:0x0008 */

/* ── Forward declarations for intra-module calls ──────────────────────────── */

void get_display_dimensions(uint16_t mode, uint16_t *width_out, uint16_t *height_out);
int16_t poll_timed_input(void);
void format_and_print_long(uint16_t low_word, uint16_t high_word);
void truncate_string_at_2D54(void);
uint8_t *ovl_dispatch_62(uint8_t *param);
uint8_t *ovl_dispatch_64(uint8_t *param);
int16_t buf_find_268A(const uint8_t *text);
int16_t draw_dialog_text(const uint8_t *text, int16_t x, int16_t y);
void draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box);
void reset_scrollbar_list_count(void);
int16_t adjust_tile_index(int16_t tile_idx);
int16_t cargo_type_jump_dispatch(int16_t profession);
int16_t find_ship_unit_sprite(int16_t default_unit, int16_t search_flag, int16_t *out_unit);
int16_t poll_and_get_event(void);
void far_call_overlay_stub(void);
void display_intro_screen(int16_t screen_number);
void set_flag_bit_540A(int16_t bit_num, int16_t value);
void display_wrapped_text(uint8_t *text_ptr);
void check_game_time(void);

static void seg000_append_dialog_text(const uint8_t *source);
static int16_t seg000_render_text_dialog_impl(int16_t repaint, const uint8_t *title);
static void seg000_append_nth_string(uint8_t *destination, uint16_t index);
static int16_t seg000_measure_normal_text(const uint8_t *text);
static int16_t seg000_draw_colored_text_impl(const uint8_t *text, int16_t x, int16_t y, int16_t color);
static int16_t seg000_draw_centered_colored_text_impl(const uint8_t *text, int16_t x_offset, int16_t width, int16_t y, int16_t color);
static int16_t seg000_draw_dialog_text_colored_impl(const uint8_t *text, int16_t x, int16_t y, int16_t fg_color, int16_t bg_color);
static int16_t seg000_calc_text_layout_spacing_impl(
    int16_t font_index, int16_t count, int16_t *buffer_present, int16_t flags,
    int16_t *stride_out, int16_t *spacing_out, int16_t min_width, int16_t max_width,
    int16_t width_out, int16_t *center_out);
static int16_t seg000_get_unit_cargo_sprite_impl(int16_t unit_index);
static int16_t seg000_translate_key_code_impl(int16_t key);
static void seg000_set_word_009A_impl(uint16_t value);
static void seg000_set_word_0098_impl(uint16_t value);
static void seg000_set_music_track_with_notify_impl(uint16_t track_id);
static void seg000_dispatch_music_track_impl(uint16_t track_id);
static uint8_t seg000_adjust_tone_impl(uint8_t tone, uint8_t base, uint16_t row_pos, uint16_t col_pos);

/* ============================================================================
 * Section 1: Text Buffer, Timed Input & Dialog Formatting (0x00000..0x004AF)
 * ============================================================================ */

/* 0x00000: Initialize text buffer storage and reset entry count. */
void init_text_buffer(uint16_t arg0, uint16_t arg1) {
    text_buffer_init_overlay(
        9, 0x42, dos_get_ds(), arg0, arg1,
        &seg000_text_buffer_descriptor, dos_get_ds());
    seg000_text_buffer_entry_count = 0;
}

/* 0x00022: Release the allocated text buffer overlay block. */
void release_text_buffer(void) {
    text_buffer_release_overlay(&seg000_text_buffer_descriptor, dos_get_ds());
}

/* 0x0002C: Append a far string to the text buffer pool and return its index. */
int16_t add_text_buffer_entry(uint16_t text_offset, uint16_t text_segment) {
    uint16_t len = (uint16_t)(text_buffer_strlen_words(text_offset, text_segment) + 1);
    uint32_t dst_addr = ovl_31_thunk_002C(0, (int16_t)len, 0, (int16_t)dos_get_ds());
    uint8_t *dst = dos_far_ptr_from_u32(dst_addr);
    uint8_t *src = dos_make_far_ptr(text_segment, text_offset);
    int16_t entry_index;

    crt_far_strcpy(dst, src);
    entry_index = (int16_t)seg000_text_buffer_entry_count;
    ++seg000_text_buffer_entry_count;
    return entry_index;
}

/* 0x00062: Skip `count` NUL-terminated strings in the text buffer and return
 * a pointer to the (count + 1)th string. */
uint8_t *find_nth_string_in_buf(uint16_t count) {
    uint8_t *cursor = seg000_text_buffer_base;
    uint16_t remaining = count;

    while (remaining != 0) {
        uint16_t scan = 0xFFFFu;
        int found = 0;
        while (scan != 0) {
            uint8_t ch = *cursor++;
            --scan;
            if (ch == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            break;
        }
        --remaining;
    }
    return cursor;
}

/* 0x00094: Map dialog mode selector (1..3 or default) to text style width and
 * background color/height code (34). */
void get_display_dimensions(uint16_t mode, uint16_t *width_out, uint16_t *height_out) {
    switch (mode) {
        case 1:
        case 2:
            *width_out = 149;
            break;
        case 3:
            *width_out = 12;
            break;
        default:
            *width_out = 68;
            break;
    }
    *height_out = 34;
}

/* 0x000C6: Poll keyboard/mouse events until input arrives or the deadline
 * (capped at current tick + 30) expires, then drain the keyboard queue. */
int16_t poll_timed_input(void) {
    if (sound_playing != 0 && mouse_previous_buttons == 0) {
        int32_t now = (int32_t)get_timer_count_indirect();
        int32_t limit = now + 30;
        int32_t deadline = (int32_t)casm_make32(
            seg000_timed_input_deadline_high, seg000_timed_input_deadline_low);
        int32_t end_tick = (limit <= deadline) ? limit : deadline;

        for (;;) {
            int16_t cursor_x = 0;
            int16_t cursor_y = 0;
            if (keyboard_queue_ready() != 0) {
                break;
            }
            if (get_cursor_position(&cursor_x, &cursor_y) != 0) {
                break;
            }
            if ((int32_t)get_timer_count_indirect() >= end_tick) {
                break;
            }
        }
    }
    drain_AE7_queue();
    return 0;
}

/* 0x00144: Poll input, optionally repaint the dialog clip region and wait one
 * timer tick, then clear active dialog/input state flags. */
int16_t display_and_wait(uint8_t flag) {
    poll_timed_input();

    if (sound_playing != 0 && flag != 0) {
        if (seg000_dialog_pattern_surface == NULL) {
            fill_rect_register_entry(
                (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
                (int16_t)gfx_clip_right, 34, (int16_t)gfx_clip_bottom,
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
        } else {
            uint16_t *pat = seg000_dialog_pattern_surface;
            seg000_blit_tiled_region_ext(
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment,
                pat[0], pat[1], pat[2], pat[3],
                (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
                (int16_t)gfx_clip_right, (int16_t)gfx_clip_bottom, 0, 0);
        }
        restore_draw_clip(
            (int16_t)gfx_clip_left, (int16_t)gfx_clip_top,
            (int16_t)gfx_clip_left, (int16_t)gfx_clip_bottom,
            (int16_t)gfx_clip_right, (int16_t)gfx_clip_top);

        {
            uint32_t start_tick = get_timer_count_indirect();
            while (get_timer_count_indirect() == start_tick) {
            }
        }
    }

    sound_playing = 0;
    seg000_dialog_input_flag = 0;
    sound_mode = 0;
    seg000_dialog_text_buffer[0] = 0;
    return 0;
}

/* 0x0020E: Append `source` followed by the fixed separator at DS:0x004D onto
 * the dialog text buffer at DS:0x2D54. */
static void seg000_append_dialog_text(const uint8_t *source) {
    crt_far_strcat(seg000_dialog_text_buffer, (uint8_t *)source);
    crt_far_strcat(seg000_dialog_text_buffer, seg000_dialog_append_suffix);
}

void call_11B4_twice(uint8_t text_off, uint8_t text_seg) {
    seg000_append_dialog_text(dos_make_far_ptr(text_seg, text_off));
}

/* 0x00232: Look up string `index` in the text buffer and append it to the
 * dialog text buffer. */
int16_t call_chain_0062_020E(uint8_t index) {
    uint8_t *source = find_nth_string_in_buf((uint16_t)index);
    seg000_append_dialog_text(source);
    return 0;
}

/* 0x00248: Format signed 16-bit integer in base 10 and append to dialog buffer. */
void format_and_print_int(int16_t value) {
    uint8_t buffer[20];
    crt_format_word_into_buffer(value, buffer, 10);
    seg000_append_dialog_text(buffer);
}

/* 0x00268: Format 32-bit value (low_word, high_word) in base 10 and append. */
void format_and_print_long(uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
    seg000_append_dialog_text(buffer);
}

/* 0x0028C: Format 32-bit word pair with fixed suffix and append to dialog buffer. */
void format_and_print_str(uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    buffer[0] = 0;
    append_formatted_words_with_suffix(buffer, low_word, high_word);
    seg000_append_dialog_text(buffer);
}

/* 0x002B2 (inline data): If dialog text buffer at DS:0x2D54 is non-empty,
 * trim its final character by writing NUL at index (strlen - 1). */
void truncate_string_at_2D54(void) {
    uint16_t len = crt_near_buffer_length(seg000_dialog_text_buffer);
    if (len != 0) {
        uint16_t actual_len = crt_near_buffer_length(seg000_dialog_text_buffer);
        if (actual_len != 0) {
            seg000_dialog_text_buffer[actual_len - 1] = 0;
        }
    }
}

/* 0x002D4: Poll prior input, activate timed dialog display mode, and arm the
 * 32-bit timer deadline. */
void init_timer_deadline_body(uint16_t mode, uint16_t delay_low, uint16_t delay_high) {
    uint32_t tick;

    poll_timed_input();
    sound_playing = 1;
    seg000_dialog_input_flag = seg000_timer_previous_buttons_low;
    sound_mode = (uint8_t)mode;

    tick = get_timer_count_indirect();
    tick += casm_make32(delay_high, delay_low);
    seg000_timed_input_deadline_low = (uint16_t)tick;
    seg000_timed_input_deadline_high = (uint16_t)(tick >> 16);
}

/* 0x00300: Poll whether the timed dialog deadline has expired; if so, dismiss
 * it via display_and_wait(0) and return 1. */
int16_t poll_timer_deadline(void) {
    if (sound_playing == 0) {
        return 0;
    }
    if (seg000_dialog_input_flag != 0 && mouse_any_event != 0) {
        return 0;
    }
    seg000_dialog_input_flag = 0;

    {
        int32_t now = (int32_t)get_timer_count_indirect();
        int32_t deadline = (int32_t)casm_make32(
            seg000_timed_input_deadline_high, seg000_timed_input_deadline_low);
        if (now < deadline) {
            return 0;
        }
    }

    display_and_wait(0);
    return 1;
}

/* 0x0033E: Set the active graphics clip rectangle globals. */
void set_quad_2CCA(uint16_t a, uint16_t b, uint16_t c, uint16_t d) {
    gfx_clip_left = a;
    gfx_clip_top = b;
    gfx_clip_right = c;
    gfx_clip_bottom = d;
}

/* 0x0035C: Render a framed text dialog box in the active clip rectangle. */
static int16_t seg000_render_text_dialog_impl(int16_t repaint, const uint8_t *title) {
    uint16_t color_word = 0;
    uint16_t text_style = 0;
    uint8_t title_buffer[80];
    int16_t left = (int16_t)gfx_clip_left;
    int16_t top = (int16_t)gfx_clip_top;
    int16_t right = (int16_t)gfx_clip_right;
    int16_t bottom = (int16_t)gfx_clip_bottom;

    if (sound_playing == 0 && title == NULL) {
        return 0;
    }

    seg000_draw_dialog_frame_ext(
        (int16_t)(left - 1), (int16_t)(top - 1),
        (int16_t)(left + right), 0, (int16_t)(top + bottom),
        screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);

    get_display_dimensions((uint16_t)sound_mode, &text_style, &color_word);

    if (color_word == 34 && seg000_dialog_pattern_surface != NULL) {
        uint16_t *pat = seg000_dialog_pattern_surface;
        seg000_blit_tiled_region_ext(
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            pat[0], pat[1], pat[2], pat[3],
            left, top, right, bottom, 0, 0);
    } else {
        seg000_fill_rect_solid_ext(
            left, top, right, (uint8_t)color_word, bottom,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
    }

    if (sound_playing != 0) {
        crt_strcpy(title_buffer, seg000_dialog_text_buffer);
    } else {
        crt_far_strcpy(title_buffer, (uint8_t *)title);
    }

    seg000_draw_centered_colored_text_impl(
        title_buffer, left, right, (int16_t)(top + 1), (int16_t)text_style);

    if (repaint != 0) {
        restore_draw_clip(left, top, left, bottom, right, top);
    }
    return 0;
}

int16_t render_text_dialog(uint8_t repaint, uint8_t title_lo, uint8_t title_hi) {
    const uint8_t *title = (title_lo == 0 && title_hi == 0)
        ? NULL
        : dos_make_far_ptr(title_hi, title_lo);
    return seg000_render_text_dialog_impl((int16_t)repaint, title);
}

/* 0x00492: Arm timed dialog deadline then render it immediately. */
int16_t call_chain_02D4_035C(uint8_t mode, uint8_t delay_lo, uint8_t delay_hi) {
    start_sound_playback((uint16_t)mode, (uint16_t)delay_lo, (uint16_t)delay_hi);
    check_sound_mode(1, 0, 0);
    return 0;
}

/* ============================================================================
 * Section 2: String Append Wrappers & Formatting Helpers (0x004B0..0x006FD)
 * ============================================================================ */

/* 0x004B0: Append near string at DS:0x0050. */
uint8_t *ovl_dispatch_50(uint8_t *param) {
    return crt_strcat(param, seg000_dispatch_suffix_50);
}

/* 0x004C0: Append DS:0x0050 string `count` times if count > 0. */
int16_t ovl_repeat_50(uint8_t *param, uint8_t count) {
    int16_t remaining = (int16_t)(int8_t)count;
    while (remaining > 0) {
        ovl_dispatch_50(param);
        --remaining;
    }
    return 0;
}

/* 0x004E2..0x00582: Append near punctuation/format suffixes at DS:0x0052..0x006A. */
uint8_t *ovl_dispatch_52(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_52); }
uint8_t *ovl_dispatch_55(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_55); }
uint8_t *ovl_dispatch_58(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_58); }
uint8_t *ovl_dispatch_5C(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_5c); }
uint8_t *ovl_dispatch_5E(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_5e); }
uint8_t *ovl_dispatch_60(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_60); }
uint8_t *ovl_dispatch_62(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_62); }
uint8_t *ovl_dispatch_64(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_64); }
uint8_t *ovl_dispatch_66(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_66); }
uint8_t *ovl_dispatch_68(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_68); }
uint8_t *ovl_dispatch_6A(uint8_t *param) { return crt_strcat(param, seg000_dispatch_suffix_6a); }

/* 0x00592: Append the Nth string from the text buffer onto `destination`. */
static void seg000_append_nth_string(uint8_t *destination, uint16_t index) {
    uint8_t *source = find_nth_string_in_buf(index);
    crt_far_strcat(destination, source);
}

int16_t call_chain_0062_11B4(uint8_t dst_off, uint8_t index) {
    seg000_append_nth_string(dos_make_far_ptr(dos_get_ds(), dst_off), (uint16_t)index);
    return 0;
}

/* 0x005AC: Wrap the Nth string in DS:0x0062 and DS:0x0064 delimiters. */
void format_print_and_restore(uint8_t *buffer, uint16_t format_index) {
    uint8_t *source;
    ovl_dispatch_62(buffer);
    source = find_nth_string_in_buf(format_index);
    crt_far_strcat(buffer, source);
    ovl_dispatch_64(buffer);
}

/* 0x005DE: Format signed 16-bit integer in base 10 and append to `destination`. */
void append_int_to_buf(uint8_t *destination, int16_t value) {
    uint8_t buffer[20];
    crt_format_word_into_buffer(value, buffer, 10);
    crt_far_strcat(destination, buffer);
}

/* 0x00606: Format 16-bit integer in base 2, left-padded with '0' to width 8,
 * and append to `destination`. */
void append_padded_int_to_buf(uint8_t *destination, int16_t value) {
    uint8_t buffer[20];
    int16_t length;
    int16_t pad;

    crt_format_word_into_buffer(value, buffer, 2);
    length = (int16_t)crt_near_buffer_length(buffer);
    for (pad = (int16_t)(8 - length); pad > 0; --pad) {
        crt_far_strcat(destination, seg000_zero_pad_char);
    }
    crt_far_strcat(destination, buffer);
}

/* 0x0066E: Format 32-bit value in base 10 and append to `destination`. */
void append_long_to_buf(uint8_t *destination, uint16_t low_word, uint16_t high_word) {
    uint8_t buffer[20];
    crt_format_long_words_into_buffer(low_word, high_word, buffer, 10);
    crt_far_strcat(destination, buffer);
}

/* 0x00698: Append formatted 32-bit integer followed by DS:0x006E suffix. */
void format_and_render_text(
    uint16_t buffer_offset, uint16_t buffer_segment,
    uint16_t value_low, uint16_t value_high
) {
    uint8_t *destination = dos_make_far_ptr(buffer_segment, buffer_offset);
    append_long_to_buf(destination, value_low, value_high);
    crt_far_strcat(destination, seg000_format_render_text_suffix);
}

/* 0x006C6: Measure pixel width of `text` in normal font minus 1. */
static int16_t seg000_measure_normal_text(const uint8_t *text) {
    return (int16_t)(seg000_measure_string_width_ext(
        0, text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);
}

int16_t buf_find_089E(uint8_t text_off, uint8_t text_seg) {
    return seg000_measure_normal_text(dos_make_far_ptr(text_seg, text_off));
}

/* 0x006E2: Measure pixel width of `text` in dialog font minus 1. */
int16_t buf_find_268A(const uint8_t *text) {
    return (int16_t)(seg000_measure_string_width_ext(
        0, text, seg000_dialog_font_offset, seg000_dialog_font_segment) - 1);
}

/* ============================================================================
 * Section 3: Text Measurement, Font Rendering & Scrollbars (0x006FE..0x0101D)
 * ============================================================================ */

/* 0x006FE: Set default text foreground color and draw text in normal font. */
static int16_t seg000_set_color_and_draw_text_impl(const uint8_t *text, int16_t x, int16_t y) {
    text_color_overlay_fg_selector((int16_t)seg000_default_text_foreground, -1, 0, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

int16_t set_color_and_draw_text(uint8_t text_off, uint8_t text_seg, uint8_t x, uint8_t y) {
    return seg000_set_color_and_draw_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)x, (int16_t)y);
}

/* 0x00738: Draw text in normal font with solid color `color`. */
static int16_t seg000_draw_colored_text_impl(const uint8_t *text, int16_t x, int16_t y, int16_t color) {
    text_color_overlay_fg_bg(color, color, -1, color);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

int16_t draw_colored_text(uint8_t text_off, uint8_t text_seg, uint8_t x, uint8_t y, uint8_t color) {
    return seg000_draw_colored_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)x, (int16_t)y, (int16_t)color);
}

/* 0x00772: Draw text right-aligned ending at `right_x` in normal font. */
static int16_t seg000_draw_right_aligned_text_impl(const uint8_t *text, int16_t right_x, int16_t y, int16_t color) {
    int16_t width;
    int16_t draw_x;

    text_color_overlay_fg_bg(color, color, -1, color);
    width = seg000_measure_string_width_ext(
        0, text, seg000_normal_font_offset, seg000_normal_font_segment);
    draw_x = (int16_t)(right_x - width);
    seg000_render_font_string_ext(
        &screen_height, draw_x, y, 0, text,
        seg000_normal_font_offset, seg000_normal_font_segment);
    return draw_x;
}

int16_t draw_right_aligned_text(uint8_t text_off, uint8_t text_seg, uint8_t right_x, uint8_t y, uint8_t color) {
    return seg000_draw_right_aligned_text_impl(
        dos_make_far_ptr(text_seg, text_off), (int16_t)right_x, (int16_t)y, (int16_t)color);
}

/* 0x007C8: Center text horizontally within [x_offset, x_offset + width) and
 * draw with normal font. */
static int16_t seg000_draw_centered_colored_text_impl(
    const uint8_t *text, int16_t x_offset, int16_t width, int16_t y, int16_t color
) {
    int16_t text_width = seg000_measure_normal_text(text);
    int16_t draw_x = (int16_t)((width >> 1) - (text_width >> 1) + x_offset);
    if (draw_x < 0) {
        draw_x = 0;
    }
    return seg000_draw_colored_text_impl(text, draw_x, y, color);
}

int16_t draw_centered_colored_text(
    uint8_t text_off, uint8_t text_seg, uint8_t x_offset,
    uint8_t width, uint8_t y, uint8_t color, uint8_t unused_color
) {
    (void)unused_color;
    return seg000_draw_centered_colored_text_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x_offset, (int16_t)width, (int16_t)y, (int16_t)color);
}

/* 0x0080C: Draw text using default foreground/background colors and dialog font. */
int16_t draw_dialog_text(const uint8_t *text, int16_t x, int16_t y) {
    text_color_overlay_fg_bg(
        (int16_t)seg000_default_text_foreground,
        (int16_t)seg000_default_text_background, -1, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
}

/* 0x0084A: Draw text using explicit foreground/background colors and dialog font. */
static int16_t seg000_draw_dialog_text_colored_impl(
    const uint8_t *text, int16_t x, int16_t y, int16_t fg_color, int16_t bg_color
) {
    text_color_overlay(-1, fg_color, bg_color, 0);
    return seg000_render_font_string_ext(
        &screen_height, x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
}

int16_t draw_dialog_text_colored(
    uint8_t text_off, uint8_t text_seg, uint8_t x, uint8_t y,
    uint8_t fg_color, uint8_t bg_color
) {
    return seg000_draw_dialog_text_colored_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x, (int16_t)y, (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x00882: Draw right-aligned text in dialog font with fg/bg colors. */
static int16_t seg000_render_text_at_pos_impl(
    const uint8_t *text, int16_t right_x, int16_t y, int16_t fg_color, int16_t bg_color
) {
    int16_t width;
    int16_t draw_x;

    text_color_overlay(-1, fg_color, bg_color, 0);
    width = seg000_measure_string_width_ext(
        0, text, seg000_dialog_font_offset, seg000_dialog_font_segment);
    draw_x = (int16_t)(right_x - width);
    seg000_render_font_string_ext(
        &screen_height, draw_x, y, 0, text,
        seg000_dialog_font_offset, seg000_dialog_font_segment);
    return draw_x;
}

int16_t render_text_at_pos(
    uint8_t text_off, uint8_t text_seg, uint8_t right_x,
    uint8_t y, uint8_t fg_color, uint8_t bg_color
) {
    return seg000_render_text_at_pos_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)right_x, (int16_t)y, (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x008E0: Center text within [x_offset, x_offset + width) and draw in dialog font. */
static int16_t seg000_draw_centered_dialog_text_impl(
    const uint8_t *text, int16_t x_offset, int16_t width,
    int16_t y, int16_t fg_color, int16_t bg_color
) {
    int16_t text_width = buf_find_268A(text);
    int16_t draw_x = (int16_t)((width >> 1) - (text_width >> 1) + x_offset);
    if (draw_x < 0) {
        draw_x = 0;
    }
    return seg000_draw_dialog_text_colored_impl(text, draw_x, y, fg_color, bg_color);
}

int16_t draw_centered_dialog_text(
    uint8_t text_off, uint8_t text_seg, uint8_t x_offset,
    uint8_t width, uint8_t y, uint8_t fg_color, uint8_t bg_color
) {
    return seg000_draw_centered_dialog_text_impl(
        dos_make_far_ptr(text_seg, text_off),
        (int16_t)x_offset, (int16_t)width, (int16_t)y,
        (int16_t)fg_color, (int16_t)bg_color);
}

/* 0x00928: Append the resource name for `font_idx` (or default if < 0) to
 * `buffer`, plus a space and secondary label for indices 8..23. */
static void seg000_load_and_set_font_impl(uint8_t *buffer, int16_t font_idx) {
    uint16_t resource_id = (font_idx >= 0)
        ? seg000_font_table[font_idx].resource_id
        : seg000_default_font_resource;
    seg000_append_nth_string(buffer, resource_id);

    if (font_idx >= 8 && font_idx < 24) {
        ovl_dispatch_50(buffer);
        seg000_append_nth_string(buffer, seg000_font_secondary_resource);
    }
}

int16_t load_and_set_font(uint8_t buf_off, uint8_t font_idx) {
    seg000_load_and_set_font_impl(
        dos_make_far_ptr(dos_get_ds(), buf_off), (int16_t)(int8_t)font_idx);
    return 0;
}

/* 0x00974: Calculate sprite-strip layout spacing, shift compression, remainder,
 * and optional horizontal centering offset. */
static int16_t seg000_calc_text_layout_spacing_impl(
    int16_t font_index, int16_t count, int16_t *buffer_present, int16_t flags,
    int16_t *stride_out, int16_t *spacing_out, int16_t min_width, int16_t max_width,
    int16_t width_out, int16_t *center_out
) {
    int16_t character_spacing = 0;
    int16_t glyph_width;
    int16_t available_width;
    int16_t unscaled_width;
    int16_t column_width;
    int16_t remaining_width;
    (void)width_out;

    if (count == 0 || buffer_present == NULL) {
        return 0;
    }

    *stride_out = 0;
    glyph_width = seg000_sprite_entries[font_index].width;
    if ((flags & 2) != 0) {
        glyph_width += 2;
    }

    available_width = (int16_t)(max_width - glyph_width);
    if (count <= 1) {
        character_spacing = 1;
    } else {
        int16_t step = (int16_t)(available_width / (count - 1));
        int16_t limit = (int16_t)(glyph_width + 1);
        if (step > limit) {
            step = limit;
        }
        if (step < 1) {
            step = 1;
        }
        character_spacing = step;
    }

    unscaled_width = (int16_t)((count - 1) * character_spacing);
    column_width = (int16_t)(unscaled_width + glyph_width);

    while ((unscaled_width >> (uint8_t)(*stride_out)) > available_width) {
        ++(*stride_out);
        column_width = (int16_t)((unscaled_width >> (uint8_t)(*stride_out)) + glyph_width);
    }

    remaining_width = (int16_t)(((min_width - 1) > column_width ? min_width : max_width) - column_width);
    if (spacing_out != NULL) {
        *spacing_out = remaining_width;
    }
    if (min_width != 0 && center_out != NULL) {
        *center_out += (int16_t)(remaining_width >> 1);
    }
    return character_spacing;
}

int16_t calc_text_layout_spacing(
    uint8_t font_index, uint8_t count, uint8_t has_buffer, uint8_t flags,
    uint8_t stride_arg, uint8_t spacing_arg, uint8_t min_width,
    uint8_t max_width, uint8_t width_out, uint8_t center_arg
) {
    int16_t stride_val = (int16_t)stride_arg;
    int16_t spacing_val = (int16_t)spacing_arg;
    int16_t center_val = (int16_t)center_arg;
    int16_t present_sentinel = 1;
    return seg000_calc_text_layout_spacing_impl(
        (int16_t)font_index, (int16_t)count,
        has_buffer != 0 ? &present_sentinel : NULL,
        (int16_t)flags, &stride_val, &spacing_val,
        (int16_t)min_width, (int16_t)max_width, (int16_t)width_out, &center_val);
}

/* 0x00A4E: Draw a positive decimal number with optional dark background box. */
void draw_number_indicator(int16_t value, int16_t x, int16_t y, int16_t color, int16_t box) {
    uint8_t number_text[20];
    int16_t pixel_width;

    if (value <= 0) {
        return;
    }

    y += 2;
    crt_format_word_into_buffer(value, number_text, 10);
    pixel_width = (int16_t)(seg000_measure_string_width_ext(
        0, number_text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);

    if (box != 0) {
        seg000_fill_rect_solid_ext(
            x, y, (int16_t)(pixel_width + 2), 0, 7,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
    }

    text_color_overlay_fg_bg(color, color, -1, color);
    seg000_render_font_string_ext(
        &screen_height, (int16_t)(x + 1), (int16_t)(y + 1), 0, number_text,
        seg000_normal_font_offset, seg000_normal_font_segment);
}

/* 0x00AE4: Draw a horizontal strip of sprites with selected-portion markers
 * (sprite 56) and optional numeric count badges. */
static int16_t seg000_draw_scrollbar_impl(
    int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags,
    int16_t start_position, int16_t min_width, int16_t max_width,
    int16_t row, int16_t cursor_position
) {
    int16_t spacing_shift = 0;
    int16_t spacing_remainder = 0;
    int16_t cursor_step;
    int16_t original_start;
    int16_t remaining_count;
    int16_t scaled_remaining;
    int16_t scaled_track;
    int16_t scaled_count;
    int16_t initial_cursor_x;
    int16_t selected_cursor_x = 0;
    int16_t spacing_accumulator = 0;
    int16_t item_index;
    int16_t draw_labels;

    cursor_step = seg000_calc_text_layout_spacing_impl(
        sprite_index, track_size, &total_count, flags,
        &spacing_shift, &spacing_remainder, min_width, max_width,
        row, &cursor_position);
    if (cursor_step == 0) {
        return 0;
    }

    original_start = start_position;
    remaining_count = (int16_t)(total_count - start_position);
    scaled_remaining = remaining_count;

    start_position >>= (uint8_t)spacing_shift;
    scaled_remaining >>= (uint8_t)spacing_shift;
    scaled_track = (int16_t)(track_size >> (uint8_t)spacing_shift);
    scaled_count = (int16_t)(total_count >> (uint8_t)spacing_shift);

    if (spacing_shift != 0 && ((original_start & remaining_count & 1) != 0)) {
        ++remaining_count;
    }

    initial_cursor_x = cursor_position;
    for (item_index = 0; item_index < scaled_count; ++item_index) {
        if ((flags & 2) != 0) {
            render_unit_tile_parts(
                (uint16_t)cursor_position, (uint16_t)(row + 1),
                (uint16_t)sprite_index, 3);
        } else {
            seg000_draw_sprite_clipped_ext(
                &screen_height, sprite_index, cursor_position, (int16_t)(row + 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }

        if (scaled_remaining == item_index) {
            selected_cursor_x = cursor_position;
        }
        if (scaled_remaining <= item_index) {
            seg000_draw_sprite_clipped_ext(
                &screen_height, 56, cursor_position, (int16_t)(row + 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }

        cursor_position += cursor_step;
        if ((flags & 1) != 0) {
            spacing_accumulator += spacing_remainder;
            while (spacing_accumulator >= scaled_track) {
                spacing_accumulator -= scaled_track;
                ++cursor_position;
            }
        }
    }

    draw_labels = seg000_scrollbar_number_indicators;
    if (cursor_step == 1 && total_count > 1) {
        draw_labels = 1;
    }
    if (draw_labels != 0) {
        draw_number_indicator(remaining_count, (int16_t)(initial_cursor_x + 2), row, 15, 1);
        draw_number_indicator(original_start, (int16_t)(selected_cursor_x + 2), row, 12, 1);
    }
    return draw_labels;
}

int16_t draw_scrollbar(
    uint8_t sprite_index, uint8_t track_size, uint8_t total_count, uint8_t flags,
    uint8_t start_position, uint8_t min_width, uint8_t max_width,
    uint8_t row, uint8_t cursor_position
) {
    return seg000_draw_scrollbar_impl(
        (int16_t)sprite_index, (int16_t)track_size, (int16_t)total_count,
        (int16_t)flags, (int16_t)start_position, (int16_t)min_width,
        (int16_t)max_width, (int16_t)row, (int16_t)cursor_position);
}

/* 0x00C4A: Hit-test the current mouse click against a horizontal strip of
 * scrollbar items, scanning right-to-left; returns clicked index or -1. */
static int16_t seg000_scrollbar_hit_test_impl(
    int16_t sprite_index, int16_t track_size, int16_t item_count, int16_t flags,
    int16_t min_width, int16_t max_width, int16_t row, int16_t item_position
) {
    int16_t hit_index = -1;
    int16_t spacing_shift = 0;
    int16_t item_step;
    int16_t sprite_width;
    int16_t sprite_height;
    int16_t item_index;

    item_step = seg000_calc_text_layout_spacing_impl(
        sprite_index, track_size, &item_count, flags,
        &spacing_shift, NULL, min_width, max_width, row, &item_position);
    if (item_step == 0) {
        return -1;
    }

    sprite_width = seg000_sprite_entries[sprite_index].width;
    if ((flags & 2) != 0) {
        sprite_width += 2;
    }
    sprite_height = seg000_sprite_entries[sprite_index].height;

    item_position += (int16_t)((item_count - 1) * item_step);
    for (item_index = (int16_t)(item_count - 1); item_index >= 0 && hit_index < 0; --item_index) {
        if (seg000_hit_test_rect_ext(
                item_position, (int16_t)(row + 1),
                (int16_t)(item_position + sprite_width - 1),
                (int16_t)(row + sprite_height)) != 0) {
            hit_index = item_index;
        }
        item_position -= item_step;
    }
    return hit_index;
}

int16_t scrollbar_hit_test(
    uint8_t sprite_index, uint8_t track_size, uint8_t item_count, uint8_t flags,
    uint8_t min_width, uint8_t max_width, uint8_t row, uint8_t item_position
) {
    return seg000_scrollbar_hit_test_impl(
        (int16_t)sprite_index, (int16_t)track_size, (int16_t)item_count,
        (int16_t)flags, (int16_t)min_width, (int16_t)max_width,
        (int16_t)row, (int16_t)item_position);
}

/* 0x00D04: Render the queued multi-group display list (DS:0x2CCE/0x2CE2/0x2CF4)
 * with adaptive spacing, marker overlays (sprites 56/58), and numeric badges. */
static int16_t seg000_render_scrollbar_list_impl(
    int16_t current_x, int16_t row_y, int16_t extent, int16_t item_spacing
) {
    int16_t total_entries = 0;
    int16_t multi_item_count = 0;
    int16_t extra_marker_count = 0;
    int16_t total_sprite_width = 0;
    int16_t spacing_adjustment = 0;
    int16_t available_extent = 0;
    int16_t marker_step = 0;
    int16_t spacing_shift = 0;
    int16_t item_index;

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        int16_t count = seg000_display_list_counts[item_index];
        total_entries += count;
        if (count > 1) {
            ++multi_item_count;
            extra_marker_count += (int16_t)(count - 1);
        }
    }

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        uint16_t sprite_id = seg000_display_list_entries[item_index] & 0x0FFFu;
        total_sprite_width += seg000_sprite_entries[sprite_id].width;
    }

    for (;;) {
        int16_t item_extent = (int16_t)(total_sprite_width - seg000_scrollbar_list_count * spacing_adjustment);
        if (item_extent < 0) {
            item_extent = 0;
        }
        available_extent = (int16_t)(extent - item_extent + (1 - seg000_scrollbar_list_count) * item_spacing);
        if (available_extent >= multi_item_count) {
            break;
        }
        if (item_spacing > 0) {
            --item_spacing;
        } else if (item_extent > 0) {
            ++spacing_adjustment;
        } else {
            available_extent = multi_item_count;
            break;
        }
    }

    if (extra_marker_count != 0) {
        marker_step = (int16_t)(available_extent / extra_marker_count);
        if (marker_step == 0) {
            do {
                ++spacing_shift;
            } while ((extra_marker_count >> (uint8_t)spacing_shift) > available_extent);
        }
    }

    for (item_index = 0; item_index < seg000_scrollbar_list_count; ++item_index) {
        uint16_t entry_word = seg000_display_list_entries[item_index];
        uint16_t sprite_id = entry_word & 0x0FFFu;
        int16_t sprite_width = seg000_sprite_entries[sprite_id].width;
        int16_t count = seg000_display_list_counts[item_index];
        int16_t secondary = seg000_display_list_secondary[item_index];
        int16_t draw_step = 1;
        int16_t primary_count = (int16_t)(count - secondary);
        int16_t selected_index = (int16_t)(primary_count >> (uint8_t)spacing_shift);
        int16_t marker_limit = (int16_t)(count >> (uint8_t)spacing_shift);
        int16_t label_start_x = current_x;
        int16_t selected_x = -1;
        int16_t marker_index;
        int16_t draw_labels;

        if (marker_step != 0) {
            draw_step = (int16_t)(sprite_width + 1);
            if (draw_step > marker_step) {
                draw_step = marker_step;
            }
        }

        for (marker_index = 0; marker_index < marker_limit; ++marker_index) {
            if (marker_index == selected_index) {
                selected_x = current_x;
            }
            if ((entry_word & 0x4000u) != 0 && marker_index < selected_index) {
                seg000_draw_sprite_clipped_ext(
                    &screen_height, 58, current_x, row_y,
                    seg000_sprite_table_offset, seg000_sprite_table_segment);
            } else {
                seg000_draw_sprite_clipped_ext(
                    &screen_height, (int16_t)sprite_id, current_x, row_y,
                    seg000_sprite_table_offset, seg000_sprite_table_segment);
                if ((entry_word & 0x8000u) != 0 ||
                    (marker_index >= selected_index && (entry_word & 0x4000u) == 0)) {
                    seg000_draw_sprite_clipped_ext(
                        &screen_height, 56, current_x, row_y,
                        seg000_sprite_table_offset, seg000_sprite_table_segment);
                }
            }
            if (marker_index < marker_limit - 1) {
                current_x += draw_step;
            }
        }

        draw_labels = seg000_scrollbar_number_indicators;
        if (draw_step == 1 && count > 1) {
            draw_labels = 1;
        }
        if (draw_labels != 0) {
            int16_t secondary_label = secondary;
            int16_t primary_color = (entry_word & 0x8000u) ? 12 : 15;
            int16_t secondary_color = (entry_word & 0x4000u) ? 15 : 12;

            if ((entry_word & 0x4000u) != 0) {
                primary_count += secondary_label;
                secondary_label = 0;
            }
            draw_number_indicator(primary_count, (int16_t)(label_start_x + 2), row_y, primary_color, 1);
            draw_number_indicator(secondary_label, (int16_t)(selected_x + 2), row_y, secondary_color, 1);
        }

        current_x += (int16_t)(sprite_width - spacing_adjustment + item_spacing);
    }

    return seg000_scrollbar_list_count;
}

int16_t render_scrollbar_list(
    uint8_t current_x, uint8_t row_y, uint8_t extent, uint8_t item_spacing
) {
    return seg000_render_scrollbar_list_impl(
        (int16_t)current_x, (int16_t)row_y, (int16_t)extent, (int16_t)item_spacing);
}

/* 0x00FEA: Reset the queued scrollbar display list count to zero. */
void reset_scrollbar_list_count(void) {
    seg000_scrollbar_list_count = 0;
}

/* 0x00FF2: Append an entry to the display list arrays if count or secondary is nonzero. */
void append_display_entry(uint16_t entry_value, uint16_t incoming_bx, uint16_t incoming_dx) {
    int16_t index;
    if (incoming_dx == 0 && incoming_bx == 0) {
        return;
    }
    index = seg000_scrollbar_list_count;
    seg000_display_list_entries[index] = entry_value;
    seg000_display_list_counts[index] = (int16_t)incoming_dx;
    seg000_display_list_secondary[index] = (int16_t)incoming_bx;
    ++seg000_scrollbar_list_count;
}

/* ============================================================================
 * Section 4: Tile Blitting, Cargo Sprite Lookup & Map Entity Rendering
 *            (0x0101E..0x024CB)
 * ============================================================================ */

/* 0x0101E: Scale signed 16-bit value by 256 (fixed-point << 8) and invoke
 * overlay 31 thunk 0x029A. */
int16_t shift_and_call_181F(uint8_t value) {
    int32_t scaled = ((int32_t)(int8_t)value) << 8;
    uint32_t res = ovl_31_thunk_029A(
        (uint16_t)((uint32_t)scaled >> 16), (uint16_t)(uint32_t)scaled);
    return (int16_t)res;
}

/* 0x01036: Remap tile indices into the display tile bank (9 and 17 -> 8;
 * indices >= 8 subtract 15). */
int16_t adjust_tile_index(int16_t tile_idx) {
    if (tile_idx == 17 || tile_idx == 9) {
        return 8;
    }
    if (tile_idx >= 8) {
        tile_idx -= 15;
    }
    return tile_idx;
}

/* 0x01060: Copy an opaque 16x16 tile from `src_tiles` to `surface` at (gfx_x, gfx_y). */
static void seg000_copy_tile_16x16_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t *dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    uint16_t stride = surface->stride;
    const uint8_t *src = src_tiles + ((uint16_t)(uint8_t)adjusted << 8);
    int16_t row;

    for (row = 0; row < 16; ++row) {
        casm_memcpy_bytes(dst, src, 16);
        src += 16;
        dst += stride;
    }
}

int16_t copy_tile_16x16(
    uint8_t src_off, uint8_t src_seg, uint8_t tile_index,
    uint8_t gfx_struct, uint8_t gfx_x, uint8_t gfx_y
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_16x16_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y);
    return 0;
}

/* 0x010C4: Copy a 16x16 tile skipping destination pixels that are already nonzero. */
static void seg000_copy_tile_16x16_masked_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t *dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    uint16_t stride = surface->stride;
    const uint8_t *src = src_tiles + ((uint16_t)(uint8_t)adjusted << 8);
    int16_t row;
    int16_t col;

    for (row = 0; row < 16; ++row) {
        for (col = 0; col < 16; ++col) {
            if (dst[col] == 0) {
                dst[col] = src[col];
            }
        }
        src += 16;
        dst += stride;
    }
}

int16_t copy_tile_16x16_masked(
    uint8_t src_off, uint8_t src_seg, uint8_t tile_index,
    uint8_t gfx_struct, uint8_t gfx_x, uint8_t gfx_y
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_16x16_masked_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y);
    return 0;
}

/* 0x01136: Copy a 16x16 tile downscaled by 2^scale centered at (gfx_x, gfx_y). */
static void seg000_copy_tile_scaled_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t shift = (uint8_t)scale;
    int16_t dim = (int16_t)(16 >> shift);
    int16_t sample_step = (int16_t)(1 << shift);
    int16_t source_row_stride = (int16_t)(16 << shift);
    int16_t horiz_inset = (int16_t)(sample_step >> 1);
    int16_t vert_inset = (int16_t)(horiz_inset << 4);
    uint8_t *dst;
    uint16_t stride;
    const uint8_t *src_row;
    int16_t row;
    int16_t col;

    gfx_y -= (int16_t)(dim - 1);
    gfx_x -= (int16_t)(dim >> 1);

    dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    stride = surface->stride;
    src_row = src_tiles + ((uint16_t)(uint8_t)adjusted << 8) + horiz_inset + vert_inset;

    for (row = 0; row < dim; ++row) {
        const uint8_t *src_col = src_row;
        for (col = 0; col < dim; ++col) {
            dst[col] = *src_col;
            src_col += sample_step;
        }
        src_row += source_row_stride;
        dst += stride;
    }
}

int16_t copy_tile_scaled(
    uint8_t src_off, uint8_t src_seg, uint8_t tile_index,
    uint8_t gfx_struct, uint8_t gfx_x, uint8_t gfx_y, uint8_t scale
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_scaled_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y, (int16_t)scale);
    return 0;
}

/* 0x011EC: Copy a downscaled 16x16 tile skipping nonzero destination pixels. */
static void seg000_copy_tile_scaled_masked_impl(
    const uint8_t *src_tiles, int16_t tile_index,
    const struct Seg000SurfaceDesc *surface, int16_t gfx_x, int16_t gfx_y, int16_t scale
) {
    int16_t adjusted = adjust_tile_index(tile_index);
    uint8_t shift = (uint8_t)scale;
    int16_t dim = (int16_t)(16 >> shift);
    int16_t sample_step = (int16_t)(1 << shift);
    int16_t source_row_stride = (int16_t)(16 << shift);
    int16_t horiz_inset = (int16_t)(sample_step >> 1);
    int16_t vert_inset = (int16_t)(horiz_inset << 4);
    uint8_t *dst;
    uint16_t stride;
    const uint8_t *src_row;
    int16_t row;
    int16_t col;

    gfx_y -= (int16_t)(dim - 1);
    gfx_x -= (int16_t)(dim >> 1);

    dst = seg000_surface_pixel_ptr_ext(surface, gfx_x, gfx_y);
    stride = surface->stride;
    src_row = src_tiles + ((uint16_t)(uint8_t)adjusted << 8) + horiz_inset + vert_inset;

    for (row = 0; row < dim; ++row) {
        const uint8_t *src_col = src_row;
        for (col = 0; col < dim; ++col) {
            if (dst[col] == 0) {
                dst[col] = *src_col;
            }
            src_col += sample_step;
        }
        src_row += source_row_stride;
        dst += stride;
    }
}

int16_t copy_tile_scaled_masked(
    uint8_t src_off, uint8_t src_seg, uint8_t tile_index,
    uint8_t gfx_struct, uint8_t gfx_x, uint8_t gfx_y, uint8_t scale
) {
    struct Seg000SurfaceDesc surf = seg000_back_surface;
    (void)gfx_struct;
    seg000_copy_tile_scaled_masked_impl(
        dos_make_far_ptr(src_seg, src_off), (int16_t)(int8_t)tile_index,
        &surf, (int16_t)gfx_x, (int16_t)gfx_y, (int16_t)scale);
    return 0;
}

/* 0x012B2 (inline data): Map colonist profession codes 0x13..0x1C to display
 * sprite indices; all other professions map to (profession + 82). */
int16_t cargo_type_jump_dispatch(int16_t profession) {
    switch (profession) {
        case PROF_FREE_COLONIST:      /* 0x13 */
        case PROF_FREE_COLONIST_ALT:  /* 0x1C */
            return 0x0065;
        case PROF_HARDY_PIONEER:      /* 0x14 */
            return 0x003B;
        case PROF_VETERAN_SOLDIER:    /* 0x15 */
            return 0x003C;
        case PROF_SEASONED_SCOUT:     /* 0x16 */
            return 0x003D;
        case PROF_JESUIT_MISSIONARY:  /* 0x18 */
            return 0x003E;
        case PROF_INDENTURED_SERVANT: /* 0x19 */
            return 0x006B;
        case PROF_PETTY_CRIMINAL:     /* 0x1A */
            return 0x006C;
        case PROF_INDIAN_CONVERT:     /* 0x1B */
            return 0x0043;
        default:
            return (int16_t)(profession + 82);
    }
}

/* 0x01310: Determine the display sprite index for unit `unit_index`, taking
 * unit type, profession overrides, and damaged artillery into account. */
static int16_t seg000_get_unit_cargo_sprite_impl(int16_t unit_index) {
    int16_t unit_type = (int16_t)Unit[unit_index].type;
    int16_t profession = (int16_t)(int8_t)Unit[unit_index].profession;
    int16_t sprite_index = (int16_t)seg000_unit_type_info[unit_type].base_sprite;

    if (unit_type == 0) {
        sprite_index = cargo_type_jump_dispatch(profession);
    }

    if (unit_type == 2 && profession != PROF_HARDY_PIONEER) {
        sprite_index = 0x4A;
    }
    if (unit_type == 1 && profession != PROF_VETERAN_SOLDIER) {
        sprite_index = 0x4B;
    }
    if (unit_type == 4 && profession != PROF_VETERAN_SOLDIER) {
        sprite_index = 0x4D;
    }
    if (unit_type == 5 && profession != PROF_SEASONED_SCOUT) {
        sprite_index = 0x4C;
    }
    if (unit_type == 3 && profession != PROF_JESUIT_MISSIONARY) {
        sprite_index = 0x4E;
    }
    if (unit_type == 11 && (Unit[unit_index].flags & 0x80u) != 0) {
        sprite_index = 0x42;
    }

    return sprite_index;
}

int16_t get_unit_cargo_sprite(uint8_t unit_index) {
    return seg000_get_unit_cargo_sprite_impl((int16_t)unit_index);
}

/* 0x013BE: Optionally search the tile's unit stack for a ship (types 13..18),
 * store the chosen unit index in `*out_unit`, and return its display sprite. */
int16_t find_ship_unit_sprite(int16_t default_unit, int16_t search_flag, int16_t *out_unit) {
    int16_t selected = -1;

    if (search_flag != 0) {
        int16_t unit = seg000_find_unit_chain_tail_ext(default_unit);
        while (unit >= 0 && selected < 0) {
            uint8_t unit_type = Unit[unit].type;
            if (unit_type >= 13 && unit_type <= 18) {
                selected = unit;
            }
            unit = seg000_unit_chain_prev_ext(unit);
        }
    }

    if (selected < 0) {
        selected = default_unit;
    }
    *out_unit = selected;
    return seg000_get_unit_cargo_sprite_impl(selected);
}

/* 0x0140C: Render a unit sprite silhouette (bit 0) and/or inset sprite (bit 1);
 * bit 2 selects silhouette color 0x5F instead of black (0x00). */
void render_unit_tile_parts(
    uint16_t y_offset, uint16_t tile_sprite, uint16_t sprite_index, uint16_t flags
) {
    if ((flags & 1u) != 0) {
        uint8_t color = (flags & 4u) ? 0x5Fu : 0u;
        seg000_blit_sprite_solid_color_ext(
            &screen_height, (int16_t)sprite_index, (int16_t)y_offset,
            color, (int16_t)tile_sprite,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }
    if ((flags & 2u) != 0) {
        seg000_draw_sprite_clipped_ext(
            &screen_height, (int16_t)sprite_index, (int16_t)(y_offset + 2),
            (int16_t)tile_sprite,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }
}

/* 0x0146A: Render a complete unit tile including scaled/full sprite, stacked-unit
 * shadow badge, nationality badge, move/cargo/HP indicator, and damage overlay. */
void render_unit_tile(
    int16_t sprite_x, int16_t render_flags, int16_t unit_ref,
    int16_t scale_pct, int16_t surface_width, int16_t y_pos
) {
    int16_t drawn_unit = unit_ref;
    int16_t sprite_entry_idx;
    int16_t has_stack_behind = 0;
    int16_t render_mode = 0;
    int16_t unit_type;
    int16_t nation_index;
    int16_t order_code;
    int16_t is_hidden_privateer = 0;
    int16_t is_damaged = 0;
    uint8_t badge_char;
    uint8_t badge_color;
    uint8_t fill_color;
    uint8_t badge_text[2];
    int16_t badge_width;
    int16_t badge_height;
    int16_t sprite_width;
    int16_t total_width;
    int16_t sprite_height;
    int16_t draw_x;

    render_flags &= ~0x20;
    sprite_entry_idx = find_ship_unit_sprite(unit_ref, (int16_t)(render_flags & 64), &drawn_unit);

    if ((render_flags & 0x80) != 0) {
        int16_t tail = seg000_find_unit_chain_tail_ext(unit_ref);
        int16_t prev = seg000_unit_chain_prev_ext(tail);
        has_stack_behind = (prev >= 0) ? 1 : 0;
    }

    unit_type = (int16_t)Unit[drawn_unit].type;
    if (unit_type >= 13 && unit_type <= 18) {
        if (unit_type >= 15 && unit_type <= 18) {
            render_mode = 1;
        } else {
            render_mode = 3;
        }
    } else if (unit_type == 4 || unit_type == 5 || unit_type == 7 ||
               unit_type == 8 || unit_type == 21 || unit_type == 22) {
        render_mode = 3;
    } else if (unit_type == 10 || unit_type == 11 || unit_type == 12) {
        render_mode = 2;
        if (unit_type == 11 && (Unit[drawn_unit].flags & 0x80u) != 0) {
            render_mode = 4;
        }
    }

    nation_index = (int16_t)(Unit[drawn_unit].owner & 0x0Fu);
    order_code = (nation_index < 4) ? (int16_t)Unit[drawn_unit].order : 0;
    badge_char = seg000_unit_order_badge_chars[order_code];

    if (unit_type >= 13 && unit_type <= 18 && seg000_view_nation_word != nation_index) {
        badge_char = (uint8_t)(Unit[drawn_unit].cargo_01 + '0');
        if (unit_type == 16 && seg000_unit_render_show_all == 0) {
            is_hidden_privateer = 1;
            badge_char = 'X';
        }
    }

    if (nation_index < 4 && player_array[nation_index].founded_colonies != 0 &&
        (seg000_game_options_high & 0x20u) != 0 &&
        (seg000_unit_render_display_flags & 0x08u) != 0) {
        uint8_t cargo_letter = Unit[drawn_unit].sprite;
        badge_char = (cargo_letter < 128) ? cargo_letter : (uint8_t)'E';
    }

    badge_color = seg000_nation_colors[nation_index];
    fill_color = is_hidden_privateer ? 0 : badge_color;

    if ((Unit[drawn_unit].flags & 0x80u) != 0 && unit_type != 11) {
        int16_t current_hp;
        is_damaged = 1;
        current_hp = (int16_t)seg000_unit_type_info[unit_type].max_hp -
                     (int16_t)Unit[drawn_unit].aux_16;
        if (seg000_check_bounds_2d_ext(
                (int16_t)Unit[drawn_unit].x, (int16_t)Unit[drawn_unit].y) != 0) {
            current_hp = (int16_t)((current_hp + 1) >> 1);
        }
        badge_char = (current_hp < 10) ? (uint8_t)(current_hp + '0') : (uint8_t)'+';
    }

    badge_text[0] = badge_char;
    badge_text[1] = 0;

    badge_width = (int16_t)(seg000_measure_string_width_ext(
        0, badge_text, seg000_normal_font_offset, seg000_normal_font_segment) + 3);
    badge_height = (int16_t)(seg000_normal_font_data[0] + 3);
    sprite_width = seg000_sprite_entries[sprite_entry_idx].width;

    if (scale_pct == 100) {
        total_width = (int16_t)(badge_width + sprite_width);
        sprite_height = seg000_sprite_entries[sprite_entry_idx].height;
    } else {
        struct Seg000ScaledSpriteOut scaled_out;
        scaled_out.width = 0;
        scaled_out.height = 0;
        seg000_scale_sprite_entry_ext(
            sprite_entry_idx, sprite_x, y_pos, &scaled_out, scale_pct,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
        total_width = scaled_out.width;
        sprite_height = scaled_out.height;
    }

    draw_x = sprite_x;
    if (surface_width > total_width) {
        draw_x += (int16_t)((surface_width - total_width) >> 1);
    }

    if (scale_pct != 100) {
        int16_t dot_x;
        int16_t dot_y;

        if (scale_pct == 25) {
            dot_x = (int16_t)(sprite_x + 1);
            dot_y = (int16_t)(y_pos + 1);
        } else if (scale_pct == 50) {
            dot_x = (int16_t)(sprite_x + 5);
            dot_y = (int16_t)(y_pos + 5);
            seg000_draw_sprite_scaled_ext(
                &screen_height, sprite_entry_idx,
                (int16_t)(draw_x + (total_width >> 1)), scale_pct,
                (int16_t)(y_pos + sprite_height - 1),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        } else {
            dot_x = sprite_x;
            dot_y = y_pos;
        }

        seg000_fill_rect_solid_ext(
            dot_x, dot_y, 2, fill_color, 2,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
        return;
    }

    /* Full scale (100%) rendering path. */
    {
        int16_t badge_x;
        int16_t badge_y;
        int16_t shadow_x;
        int16_t shadow_y;
        int16_t unit_sprite_x = draw_x;
        int16_t combined_extent;
        int16_t draw_silhouette_before;

        if ((render_flags & 0x20) != 0) {
            badge_width = 4;
            badge_height = 4;
        }

        badge_x = (int16_t)(draw_x + sprite_width);
        combined_extent = (int16_t)(badge_width + sprite_width);
        if (combined_extent > 16) {
            badge_x -= (int16_t)(combined_extent - 16);
        }

        switch (render_mode) {
            case 1:
                shadow_x = (int16_t)(badge_x - 2);
                badge_y = y_pos;
                shadow_y = (int16_t)(y_pos + 2);
                draw_silhouette_before = 0;
                break;
            case 2:
            case 4:
                badge_x = (int16_t)(draw_x - (badge_width >> 1) + 9);
                badge_y = (render_mode == 4) ? (int16_t)(y_pos + 2) : y_pos;
                shadow_x = (int16_t)(badge_x - 2);
                shadow_y = (int16_t)(badge_y + 2);
                draw_silhouette_before = 1;
                break;
            case 3:
                badge_x = draw_x;
                badge_y = y_pos;
                shadow_x = (int16_t)(draw_x + 2);
                shadow_y = (int16_t)(y_pos + 2);
                draw_silhouette_before = 1;
                unit_sprite_x = (int16_t)(draw_x + badge_width);
                if (combined_extent + 2 > 16) {
                    unit_sprite_x -= (int16_t)(combined_extent - 14);
                }
                break;
            default:
                shadow_x = (int16_t)(badge_x - 2);
                badge_y = (int16_t)(y_pos - badge_height + sprite_height);
                shadow_y = (int16_t)(badge_y - 2);
                draw_silhouette_before = 0;
                break;
        }

        if (draw_silhouette_before != 0) {
            render_unit_tile_parts(
                (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 1);
        }

        if (has_stack_behind != 0) {
            seg000_fill_rect_solid_ext(
                shadow_x, shadow_y, badge_width, 0, badge_height,
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
            seg000_fill_rect_solid_ext(
                (int16_t)(shadow_x + 1), (int16_t)(shadow_y + 1),
                (int16_t)(badge_width - 2), fill_color, (int16_t)(badge_height - 2),
                screen_height, screen_width,
                seg000_back_buffer_offset, seg000_back_buffer_segment);
        }

        seg000_fill_rect_solid_ext(
            badge_x, badge_y, badge_width, 0, badge_height,
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);
        seg000_fill_rect_solid_ext(
            (int16_t)(badge_x + 1), (int16_t)(badge_y + 1),
            (int16_t)(badge_width - 2), fill_color, (int16_t)(badge_height - 2),
            screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);

        if (draw_silhouette_before == 0) {
            render_unit_tile_parts(
                (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 1);
        }
        render_unit_tile_parts(
            (uint16_t)unit_sprite_x, (uint16_t)y_pos, (uint16_t)sprite_entry_idx, 2);

        if ((render_flags & 0x20) == 0) {
            if (order_code == 1 || order_code == 6) {
                badge_color = (nation_index < 4) ? (uint8_t)(badge_color - 8) : 8;
            } else {
                badge_color = 0;
            }
            if (is_hidden_privateer != 0) {
                badge_color = 15;
            }
            if (is_damaged != 0) {
                badge_color = (nation_index == 2) ? 12 : 15;
            }

            text_color_overlay_fg_bg(
                (int16_t)badge_color, (int16_t)badge_color, -1, (int16_t)badge_color);
            seg000_render_font_string_ext(
                &screen_height, (int16_t)(badge_x + 2), (int16_t)(badge_y + 2),
                0, badge_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }

        if (is_damaged != 0 && scale_pct == 100) {
            seg000_draw_sprite_clipped_ext(
                &screen_height, 56, (int16_t)(unit_sprite_x + 4), (int16_t)(y_pos + 4),
                seg000_sprite_table_offset, seg000_sprite_table_segment);
        }
    }
}

/* 0x01A40: Render an Indian village/tribe settlement with style-specific
 * color pips, capital overlay (sprite 18), threat/attitude pips, missionary
 * cross, optional debug attitude value, and zoomed-out swatch. */
void render_tribe_tile(
    int16_t tile_y, int16_t tile_x, int16_t tribe_index, int16_t scale_pct,
    int16_t surface_height, int16_t surface_stride,
    int16_t surface_offset, int16_t surface_segment
) {
    struct Seg000SurfaceDesc surf;
    struct Seg000TribeRecord *tribe = &seg000_tribes[tribe_index];
    int16_t tribe_nation = (int16_t)tribe->nation - 4;
    int16_t style = (int16_t)seg000_tribe_nations[tribe_nation].settlement_style;
    int16_t tile_extent;
    int16_t base_sprite;
    int16_t center_x;
    int16_t bottom_y;
    uint8_t tribe_color;

    surf.height = (uint16_t)surface_height;
    surf.stride = (uint16_t)surface_stride;
    surf.offset = (uint16_t)surface_offset;
    surf.segment = (uint16_t)surface_segment;

    if (scale_pct < 100) {
        tile_x -= (int16_t)(2 >> seg000_zoom_shift);
        tile_extent = seg000_tile_width;
    } else {
        tile_extent = 16;
    }

    bottom_y = (int16_t)(tile_y + tile_extent - 1);
    center_x = (int16_t)(tile_x + (tile_extent >> 1));
    base_sprite = (int16_t)((style > 3 ? 3 : style) + 11);

    seg000_draw_sprite_scaled_ext(
        &surf.height, base_sprite, center_x, scale_pct, bottom_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    tribe_color = seg000_tribe_colors[tribe_nation];

    if (scale_pct == 100) {
        if (style == 0) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 3), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 12), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 9), (int16_t)(tile_y + 6), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        } else if (style == 1) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 4), (int16_t)(tile_y + 9), 2, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 9), (int16_t)(tile_y + 11), 3, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }
    } else if (scale_pct == 50) {
        if (style == 0) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 2), (int16_t)(tile_y + 2), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 6), (int16_t)(tile_y + 2), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 5), (int16_t)(tile_y + 3), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        } else if (style == 1) {
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 2), (int16_t)(tile_y + 4), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(tile_x + 5), (int16_t)(tile_y + 5), 1, tribe_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }
    }

    if ((tribe->state & 4u) != 0) {
        seg000_draw_sprite_scaled_ext(
            &surf.height, 18, center_x, scale_pct, bottom_y,
            seg000_sprite_table_offset, seg000_sprite_table_segment);
    }

    if (scale_pct == 100) {
        int16_t pip_x = (int16_t)(tile_x + 6);
        int16_t score_out = 0;
        int16_t relation_nation = ovl_11_thunk_0316(tribe_index, &score_out);

        if (relation_nation >= 0) {
            int16_t remaining = score_out;
            uint8_t pip_color;
            uint8_t border_color;

            if (seg000_view_nation_word == relation_nation) {
                int16_t att = tribe->attitude[relation_nation];
                int16_t tier;
                if (att < 0) {
                    att = 0;
                }
                tribe->attitude[relation_nation] = att;
                tier = (int16_t)(att >> 5);
                if (tier > 3) {
                    tier = 3;
                }
                if (seg000_get_2d_table_word_ext(tribe_nation, relation_nation) >= 75) {
                    tier = 3;
                }
                switch (tier) {
                    case 0: pip_color = 10; break;
                    case 1: pip_color = 11; break;
                    case 2: pip_color = 14; break;
                    default: pip_color = 12; break;
                }
                border_color = 0;
            } else {
                remaining = 1;
                pip_color = seg000_nation_colors[relation_nation];
                border_color = pip_color;
            }

            if (remaining >= 0) {
                int16_t pip_y = (int16_t)(tile_y + 4);
                do {
                    if (remaining <= 2) {
                        pip_color = (uint8_t)(pip_color - 8);
                    }
                    seg000_fill_rect_solid_ext(pip_x, pip_y, 3, border_color, 7,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    seg000_fill_rect_solid_ext((int16_t)(pip_x + 1), (int16_t)(pip_y + 1),
                        1, pip_color, 5,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    seg000_fill_rect_solid_ext((int16_t)(pip_x + 1), (int16_t)(pip_y + 4),
                        1, border_color, 1,
                        surf.height, surf.stride, surf.offset, surf.segment);
                    pip_x += 2;
                    remaining -= 4;
                } while (remaining >= 0);
            }
            pip_x += 2;
        }

        if (tribe->mission >= 0) {
            int16_t mission_raw = (int16_t)tribe->mission;
            uint8_t cross_color = seg000_nation_colors[mission_raw & 0x0F];
            int16_t cross_x = (int16_t)(pip_x + 1);
            int16_t cross_y = (int16_t)(tile_y + 6);

            if ((mission_raw & 0x10) == 0) {
                cross_color = (uint8_t)(cross_color - 8);
            }

            seg000_fill_rect_solid_ext(pip_x, (int16_t)(cross_y - 1), 5, 0, 6,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext((int16_t)(cross_x + 1), cross_y, 1, cross_color, 4,
                surf.height, surf.stride, surf.offset, surf.segment);
            seg000_fill_rect_solid_ext(cross_x, (int16_t)(cross_y + 1), 3, cross_color, 1,
                surf.height, surf.stride, surf.offset, surf.segment);
        }

        if ((seg000_unit_render_display_flags & 1u) != 0) {
            uint8_t debug_text[80];
            int16_t text_w;
            int16_t box_x = (int16_t)(tile_x + 2);
            int16_t box_y = (int16_t)(tile_y + 9);

            crt_format_word_into_buffer(
                tribe->attitude[seg000_view_nation_word], debug_text, 10);
            text_w = (int16_t)(seg000_measure_string_width_ext(
                0, debug_text, seg000_normal_font_offset, seg000_normal_font_segment) - 1);

            seg000_fill_rect_solid_ext(
                box_x, box_y, (int16_t)(text_w + 2), 0,
                (int16_t)(seg000_normal_font_data[0] + 1),
                surf.height, surf.stride, surf.offset, surf.segment);
            text_color_overlay_fg_bg(15, 15, -1, 15);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(box_x + 1), (int16_t)(box_y + 1), 0, debug_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }
    }

    if (scale_pct <= 25) {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, tile_extent, seg000_tribe_colors[tribe_nation], tile_extent,
            surf.height, surf.stride, surf.offset, surf.segment);
    }
}

/* 0x01F14: Render a European colony tile with fortification sprite, national
 * flag, population count, colony name label, and zoomed-out swatch. */
void render_colony_tile(
    int16_t tile_y, int16_t tile_x, int16_t colony_index,
    int16_t name_flag, int16_t population_flag, int16_t scale_pct,
    uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment
) {
    struct Seg000SurfaceDesc surf;
    struct Seg000ColonyRecord *col = &seg000_colonies[colony_index];
    int16_t owner_nation = (int16_t)col->nation;
    int16_t displayed_pop = (int16_t)col->population;
    int16_t fort_level = 0;
    int16_t visible_fort;
    int16_t layout_width;
    int16_t center_x;
    int16_t bottom_y;
    int16_t flag_x;
    int16_t flag_y;
    int16_t flag_nation;
    int16_t flag_sprite;

    surf.height = surface_height;
    surf.stride = surface_stride;
    surf.offset = surface_offset;
    surf.segment = surface_segment;

    if (seg000_get_colony_flag_bit_ext(colony_index, 0) != 0) {
        fort_level = 1;
    }
    if (seg000_get_colony_flag_bit_ext(colony_index, 1) != 0) {
        ++fort_level;
    }
    if (seg000_get_colony_flag_bit_ext(colony_index, 2) != 0) {
        ++fort_level;
    }

    if (owner_nation == seg000_view_nation_word || seg000_unit_render_show_all != 0) {
        visible_fort = fort_level;
    } else {
        visible_fort = (int16_t)col->known_fortification[seg000_view_nation_word];
        displayed_pop = (int16_t)col->known_population[seg000_view_nation_word];
        if (displayed_pop == 0) {
            displayed_pop = 1;
            col->known_population[seg000_view_nation_word] = 1;
        }
    }

    visible_fort = (int16_t)((visible_fort - 1) & 3);

    if (scale_pct < 100) {
        tile_x -= (int16_t)(2 >> seg000_zoom_shift);
        layout_width = seg000_tile_width;
    } else {
        layout_width = 16;
    }

    center_x = (int16_t)(tile_x + (layout_width >> 1));
    bottom_y = (int16_t)(tile_y + layout_width - 1);

    if (scale_pct == 100) {
        flag_x = (int16_t)(tile_x + 6);
        flag_y = (int16_t)(tile_y + 4);
    } else {
        flag_x = (int16_t)(tile_x + 3);
        flag_y = (int16_t)(tile_y + 2);
    }

    seg000_draw_sprite_scaled_ext(
        &surf.height, (int16_t)(visible_fort + 1), center_x, scale_pct, bottom_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    flag_nation = owner_nation;
    if ((seg000_game_options_low & 1u) != 0 && owner_nation == display_lookup_secondary_index) {
        flag_nation = display_lookup_primary_index;
    }
    flag_sprite = (int16_t)(flag_nation + 119);
    if ((seg000_game_options_low & 1u) != 0 && owner_nation == display_lookup_primary_index) {
        flag_sprite = 131;
    }

    seg000_draw_sprite_scaled_ext(
        &surf.height, flag_sprite, flag_x, scale_pct, flag_y,
        seg000_sprite_table_offset, seg000_sprite_table_segment);

    if (scale_pct == 100) {
        uint8_t pop_color = 15;
        if ((col->status_flags & 4u) != 0) {
            pop_color = ((col->status_flags & 2u) != 0) ? 11 : 10;
        }
        text_color_overlay_fg_bg((int16_t)pop_color, (int16_t)pop_color, -1, (int16_t)pop_color);

        if (population_flag != 0) {
            uint8_t pop_text[20];
            crt_format_word_into_buffer(displayed_pop, pop_text, 10);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(tile_x + 7), (int16_t)(tile_y + 7), 0, pop_text,
                seg000_normal_font_offset, seg000_normal_font_segment);
        }

        if (name_flag != 0) {
            text_color_overlay(-1, 15, 0, 0);
            seg000_render_font_string_ext(
                &surf.height, (int16_t)(tile_x + 2), (int16_t)(tile_y + 16), 0, col->name,
                seg000_dialog_font_offset, seg000_dialog_font_segment);
        }
    }

    if (scale_pct <= 25) {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, seg000_tile_width,
            seg000_nation_colors[col->nation], seg000_tile_height,
            surf.height, surf.stride, surf.offset, surf.segment);
    }
}

/* 0x02166: Smoothly animate a unit moving from (from_x, from_y) to (to_x, to_y)
 * with background save/restore, optional other_unit redraw, and vsync pacing. */
void animate_unit_movement(
    int16_t moving_unit, int16_t render_flags, int16_t other_unit,
    int16_t from_x, int16_t from_y, int16_t to_x, int16_t to_y
) {
    int16_t other_x = 0;
    int16_t other_y = 0;
    int16_t min_x = (to_x < from_x) ? to_x : from_x;
    int16_t min_y = (to_y < from_y) ? to_y : from_y;
    int16_t region_w = seg000_tile_width;
    int16_t region_h = seg000_tile_height;
    int16_t tiles_w = 1;
    int16_t tiles_h = 1;
    int16_t steps = (int16_t)(16 >> seg000_zoom_shift);
    int16_t region_px_x;
    int16_t region_px_y;
    int16_t step_dx;
    int16_t step_dy;
    int16_t cur_x;
    int16_t cur_y;
    int32_t frame_delay;
    int32_t last_tick;
    int16_t frame;

    seg000_check_viewport_scroll_ext(from_x, from_y, from_x, from_y, 1);

    if (to_x != from_x) {
        region_w <<= 1;
        tiles_w = 2;
    }
    if (to_y != from_y) {
        region_h <<= 1;
        tiles_h = 2;
    }

    animation_prepare_tiles(min_x, min_y, tiles_w, tiles_h);
    animation_refresh_tiles(min_x, min_y, tiles_w, tiles_h);

    if (other_unit >= 0) {
        other_x = (int16_t)Unit[other_unit].x;
        other_y = (int16_t)Unit[other_unit].y;
        animation_prepare_tiles(other_x, other_y, 1, 1);
        render_unit_tile(
            (int16_t)((other_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
            0, other_unit, seg000_animation_render_scale, seg000_tile_width,
            (int16_t)((other_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));
    }

    region_px_x = (int16_t)((min_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width);
    region_px_y = (int16_t)((min_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8);

    copy_huge_memory_block(
        0, (uint16_t)region_px_y, (uint16_t)region_px_x,
        (uint16_t)region_h, (uint16_t)region_w, 0,
        (uint8_t)seg000_anim_save_surface.height, seg000_anim_save_surface.stride,
        seg000_anim_save_surface.offset, seg000_anim_save_surface.segment,
        (uint8_t)screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);

    step_dx = (to_x > from_x) ? 1 : ((to_x < from_x) ? -1 : 0);
    step_dy = (to_y > from_y) ? 1 : ((to_y < from_y) ? -1 : 0);

    cur_x = (int16_t)(region_px_x + (step_dx < 0 ? seg000_tile_width : 0));
    cur_y = (int16_t)(region_px_y + (step_dy < 0 ? seg000_tile_height : 0));

    raw_timer_tick_hi = 0;
    raw_timer_tick_lo = 0;
    last_tick = (int32_t)get_vsync_timer_count();
    frame_delay = (int32_t)(((seg000_game_options_high & 0x10u) ? 8 : 10) << seg000_zoom_shift);

    for (frame = 0; frame < steps; ++frame) {
        int32_t now_tick;

        copy_huge_memory_block(
            (uint16_t)region_px_x, 0, 0,
            (uint16_t)region_h, (uint16_t)region_w, (uint16_t)region_px_y,
            (uint8_t)screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            (uint8_t)seg000_anim_save_surface.height, seg000_anim_save_surface.stride,
            seg000_anim_save_surface.offset, seg000_anim_save_surface.segment);

        render_unit_tile(
            cur_x, render_flags, moving_unit,
            seg000_animation_render_scale, seg000_tile_width, cur_y);

        restore_draw_clip(
            region_px_x, region_px_y, region_px_x,
            region_h, region_w, region_px_y);

        cur_x += step_dx;
        cur_y += step_dy;

        if (frame < steps - 1) {
            do {
                now_tick = (int32_t)get_vsync_timer_count();
            } while ((now_tick - last_tick) < frame_delay);
            last_tick = now_tick;
        }
    }

    if (other_unit >= 0) {
        animation_prepare_tiles(other_x, other_y, 1, 1);
        if ((render_flags & 16) != 0) {
            render_unit_tile(
                (int16_t)((other_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
                0, other_unit, seg000_animation_render_scale, seg000_tile_width,
                (int16_t)((other_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));
        }

        animation_prepare_tiles(from_x, from_y, 1, 1);
        render_unit_tile(
            (int16_t)((from_x - viewport_left + seg000_cursor_grid_offset_x) * seg000_tile_width),
            render_flags, moving_unit, seg000_animation_render_scale, seg000_tile_width,
            (int16_t)((from_y - viewport_top + seg000_cursor_grid_offset_y) * seg000_tile_height + 8));

        restore_draw_clip(
            region_px_x, region_px_y, region_px_x,
            region_h, region_w, region_px_y);
    }
}

/* ============================================================================
 * Section 5: Math, Distance, Input Queue & Geometry Utilities
 *            (0x024CC..0x02771)
 * ============================================================================ */

/* 0x024CC: Clamp `value` to the inclusive range [minimum, maximum]. */
static int16_t seg000_clamp_value_impl(int16_t minimum, int16_t value, int16_t maximum) {
    if (value < minimum) {
        value = minimum;
    }
    if (value > maximum) {
        value = maximum;
    }
    return value;
}

int16_t clamp_value(uint8_t minimum, uint8_t value, uint8_t maximum) {
    return seg000_clamp_value_impl(
        (int16_t)(int8_t)minimum, (int16_t)(int8_t)value, (int16_t)(int8_t)maximum);
}

/* 0x024EA: Swap two 16-bit signed integers through their pointers. */
void swap_word_ptrs(int16_t *ptr_a, int16_t *ptr_b) {
    int16_t old_left = *ptr_a;
    *ptr_a = *ptr_b;
    *ptr_b = old_left;
}

/* 0x02500: Octagonal weighted distance max(|dx|, |dy|) + min(|dx|, |dy|) / 2. */
static int16_t seg000_weighted_distance_components_impl(int16_t dx_value, int16_t dy_value) {
    int16_t horizontal = (dx_value <= 0) ? (int16_t)(-dx_value) : dx_value;
    int16_t vertical = (dy_value <= 0) ? (int16_t)(-dy_value) : dy_value;

    if (vertical < horizontal) {
        return (int16_t)((vertical >> 1) + horizontal);
    }
    return (int16_t)((horizontal >> 1) + vertical);
}

int16_t weighted_distance_components(uint8_t dx_value, uint8_t dy_value) {
    return seg000_weighted_distance_components_impl(
        (int16_t)(int8_t)dx_value, (int16_t)(int8_t)dy_value);
}

/* 0x0253C: Weighted octagonal distance between (x1, y1) and (x2, y2). */
static int16_t seg000_calc_weighted_distance_a_impl(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    int16_t dx = (int16_t)(x1 - x2);
    int16_t dy = (int16_t)(y1 - y2);
    int16_t abs_x = (dx <= 0) ? (int16_t)(-dx) : dx;
    int16_t abs_y = (dy <= 0) ? (int16_t)(-dy) : dy;
    return seg000_weighted_distance_components_impl(abs_x, abs_y);
}

int16_t calc_weighted_distance_a(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
    return seg000_calc_weighted_distance_a_impl(
        (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2);
}

/* 0x02584: Chebyshev distance max(|dx|, |dy|). */
static int16_t seg000_maximum_absolute_component_impl(int16_t dx_value, int16_t dy_value) {
    int16_t horizontal = (dx_value <= 0) ? (int16_t)(-dx_value) : dx_value;
    int16_t vertical = (dy_value <= 0) ? (int16_t)(-dy_value) : dy_value;
    return (vertical < horizontal) ? horizontal : vertical;
}

int16_t maximum_absolute_component(uint8_t dx_value, uint8_t dy_value) {
    return seg000_maximum_absolute_component_impl(
        (int16_t)(int8_t)dx_value, (int16_t)(int8_t)dy_value);
}

/* 0x025B4: Chebyshev distance between (x1, y1) and (x2, y2). */
static int16_t seg000_calc_weighted_distance_b_impl(int16_t x1, int16_t y1, int16_t x2, int16_t y2) {
    int16_t dx = (int16_t)(x1 - x2);
    int16_t dy = (int16_t)(y1 - y2);
    int16_t abs_x = (dx <= 0) ? (int16_t)(-dx) : dx;
    int16_t abs_y = (dy <= 0) ? (int16_t)(-dy) : dy;
    return seg000_maximum_absolute_component_impl(abs_x, abs_y);
}

int16_t calc_weighted_distance_b(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2) {
    return seg000_calc_weighted_distance_b_impl(
        (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2);
}

/* 0x025FC: Return 1 if 8-way directions `dir_a` and `dir_b` differ by +-1 mod 8. */
int16_t check_directions_adjacent(uint16_t dir_a, uint16_t dir_b) {
    if ((((uint8_t)(dir_b + 1u)) & 7u) == dir_a) {
        return 1;
    }
    if ((((uint8_t)(dir_b - 1u)) & 7u) == dir_a) {
        return 1;
    }
    return 0;
}

/* 0x02622: Read BIOS keyboard shift state (BDA 0040:0017) low 2 bits. */
int16_t read_keyboard_shift_state(void) {
    return (int16_t)(seg000_bios_keyboard_shift_flags & 0x03u);
}

/* 0x02632: Clear back buffer to black and flush full 320x200 viewport. */
int16_t clear_screen_and_set_viewport(void) {
    seg000_clear_surface_ext(
        0, screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);
    restore_draw_clip(0, 0, 0, 200, 320, 0);
    return 0;
}

/* 0x0265C: Pump music state and block until a nonzero key event is read. */
int16_t poll_and_get_event(void) {
    int16_t event = 0;
    while (event == 0) {
        select_music_for_state();
        if (keyboard_queue_ready() != 0) {
            event = read_key();
        }
    }
    return event;
}

/* 0x02680: Wait for keyboard event, mouse click, or optional 120-tick timeout
 * when `turn_attack_pending` (DS:0x0826) is set. Returns key code or 0. */
int16_t wait_for_input_event(void) {
    int16_t continuing = 1;
    int16_t event_code = 0;
    int32_t start_tick = (int32_t)get_timer_count_indirect();

    seg000_cursor_timer_setup_ext();

    while (continuing != 0) {
        select_music_for_state();
        seg000_cursor_timer_update_ext(0);

        if (keyboard_queue_ready() != 0) {
            event_code = read_key();
            continuing = 0;
        }
        if (mouse_click_event != 0) {
            continuing = 0;
        }

        seg000_cursor_timer_tick_ext(0, continuing);

        if (seg000_turn_attack_pending != 0) {
            int32_t now_tick = (int32_t)get_timer_count_indirect();
            if (now_tick >= start_tick + 120) {
                continuing = 0;
            }
        }
    }

    return event_code;
}

/* 0x026FA: Drain all pending key events from the 0x0AE7 input queue. */
void drain_AE7_queue(void) {
    while (keyboard_queue_ready() != 0) {
        read_key();
    }
}

/* 0x02716: Return 1 if current mouse coordinates (mouse_x, mouse_y) lie inside
 * [x, x + w - 1] x [y, y + h - 1], else 0. */
static int16_t seg000_check_rect_contains_07E8_impl(int16_t x, int16_t y, int16_t w, int16_t h) {
    if (x <= mouse_x && mouse_x <= (int16_t)(x + w - 1) &&
        y <= mouse_y && mouse_y <= (int16_t)(y + h - 1)) {
        return 1;
    }
    return 0;
}

int16_t check_rect_contains_07E8(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    return seg000_check_rect_contains_07E8_impl(
        (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h);
}

/* 0x02748: Wrap `value` into [0, limit - 1] (negative -> limit - 1, >= limit -> 0). */
static int16_t seg000_validate_range_impl(int16_t value, int16_t limit) {
    if (value < 0) {
        value = (int16_t)(limit - 1);
    }
    if (value >= limit) {
        value = 0;
    }
    return value;
}

int16_t validate_range(uint8_t value, uint8_t limit) {
    return seg000_validate_range_impl((int16_t)(int8_t)value, (int16_t)limit);
}

/* 0x02762 (inline data): Register overlay callback 0x0A0A:0x007A via 0x0A29:0x021B. */
void far_call_overlay_stub(void) {
    seg000_set_mouse_callback_far(0x007A, 0x0A0A);
}

/* ============================================================================
 * Section 6: Intro Screens, Music State Machine, VGA Blit & Audio Flags
 *            (0x02772..0x02DD1)
 * ============================================================================ */

/* 0x02772: Load and render intro/endgame slide `screen_number` with dynamic
 * caption substitutions, palette upload (on slide 1), and VGA presentation. */
void display_intro_screen(int16_t screen_number) {
    uint8_t filename[80];
    uint8_t palette[768];
    int16_t saved_x;
    int16_t saved_y;

    crt_strcpy(filename, seg000_intro_filename_prefix);
    if (screen_number < 10) {
        crt_strcat(filename, seg000_intro_zero_digit);
    }
    append_int_to_buf(filename, screen_number);

    if (screen_number == 1) {
        clear_screen_and_set_viewport();
    }

    if (seg000_load_intro_image_ext(
            filename, screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment,
            0, palette) == 0) {
        blit_rect_between_buffers(
            320, 0, 0, 200,
            (uint8_t)seg000_intro_surface.height, seg000_intro_surface.stride,
            seg000_intro_surface.offset, seg000_intro_surface.segment,
            (uint8_t)screen_height, screen_width,
            seg000_back_buffer_offset, seg000_back_buffer_segment);

        switch (screen_number) {
            case 2:
                ovl_23_thunk_0438(0, seg000_intro_difficulty_resources[difficulty]);
                ovl_23_thunk_0416(1, player_array[display_lookup_primary_index].name);
                break;
            case 3:
                ovl_23_thunk_0438(0, seg000_intro_nation_resources[display_lookup_primary_index]);
                break;
            case 4:
                filename[0] = 0;
                seg000_format_nation_name_ext(display_lookup_primary_index, 0, filename);
                ovl_23_thunk_0416(0, filename);
                ovl_24_thunk_0422(
                    seg000_intro_text_filename, seg000_intro_record_name,
                    display_lookup_primary_index);
                ovl_23_thunk_0416(1, seg000_intro_caption_buffer);
                break;
            default:
                break;
        }

        ovl_23_thunk_040A();
        seg000_intro_style_flags |= 32u;
        seg000_intro_display_enabled = 1;
        seg000_intro_display_restore = 0;

        crt_strcpy(filename, seg000_intro_dialog_prefix);
        append_int_to_buf(filename, screen_number);

        saved_x = seg000_intro_text_x;
        saved_y = seg000_intro_text_y;
        seg000_intro_text_x = 14;
        seg000_intro_text_y = 54;
        ovl_23_thunk_03FE(filename);
        seg000_intro_text_x = saved_x;
        seg000_intro_text_y = saved_y;

        if (screen_number == 1) {
            seg000_set_palette_ext(palette);
        }
        copy_screen_to_vga(8);
    }

    seg000_intro_display_enabled = 0;
    seg000_intro_display_restore = 1;
}

/* 0x0291E: Drive the intro slideshow timing (570 ticks per slide, 10 slides)
 * and abort/exit on keyboard or mouse activity. Returns `seg000_intro_done`. */
int16_t process_intro_screen_events(void) {
    int32_t now_tick = (int32_t)get_timer_count_indirect();
    int32_t last_tick = (int32_t)casm_make32(
        (uint16_t)seg000_intro_last_tick_high, seg000_intro_last_tick_low);
    int16_t mouse_pos_x = 0;
    int16_t mouse_pos_y = 0;

    if (seg000_intro_last_tick_high < 0 || (now_tick - last_tick) >= 570) {
        seg000_intro_last_tick_low = (uint16_t)now_tick;
        seg000_intro_last_tick_high = (int16_t)((uint32_t)now_tick >> 16);
        if (seg000_intro_slide_count >= 10) {
            seg000_intro_done = 1;
        } else {
            ++seg000_intro_slide_count;
            display_intro_screen(seg000_intro_slide_count);
        }
    }

    if (keyboard_queue_ready() != 0) {
        int16_t key = read_key();
        drain_AE7_queue();
        seg000_intro_done = 1;
        if (key == 0x12D || key == 0x110) {
            seg000_turn_exit_flag = 1;
        }
        if (seg000_turn_exit_flag != 0) {
            ovl_29_thunk_03D4();
            crt_exit_normal(3);
        }
    }

    if (get_cursor_position(&mouse_pos_x, &mouse_pos_y) != 0) {
        seg000_intro_done = 1;
        if (seg000_turn_exit_flag != 0) {
            ovl_29_thunk_03D4();
            crt_exit_normal(3);
        }
    }

    return seg000_intro_done;
}

/* 0x029F8: Translate 1-based music pool key (1..26) to internal track ID. */
static int16_t seg000_translate_key_code_impl(int16_t key) {
    switch (key) {
        case 1:  return 32;
        case 2:  return 33;
        case 3:  return 34;
        case 4:  return 35;
        case 5:  return 58;
        case 6:  return 59;
        case 7:  return 56;
        case 8:  return 36;
        case 9:  return 37;
        case 10: return 38;
        case 11: return 39;
        case 12: return 57;
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
        case 21:
        case 22:
            return (int16_t)(key + 27);
        case 23: return 51;
        case 24: return 50;
        case 25: return 53;
        case 26: return 54;
        default: return 37;
    }
}

int16_t translate_key_code(uint8_t key) {
    return seg000_translate_key_code_impl((int16_t)key);
}

/* 0x02AE6: Music selection state machine: picks the next background track from
 * pending requests or era-based pools without repeating the current track. */
int16_t select_music_for_state(void) {
    int16_t pool_first;
    int16_t pool_count;
    int16_t selected_key = 0;
    int16_t selected_track;

    if (audio_paused == 0 && music_change_pending == 0) {
        return 0;
    }
    if (seg000_music_acquire_lock_ext(8) != 0) {
        return 0;
    }

    music_change_pending = 0;

    if (seg000_music_requested_track >= 0) {
        selected_track = seg000_music_requested_track;
        seg000_music_requested_track = -1;
    } else {
        seg000_music_seed_ext(seg000_music_phase_seed);

        if ((seg000_game_options_low & 0x01u) == 0) {
            pool_first = 1;
            pool_count = 12;
            if (seg000_music_random_in_range_ext(0, 8) == 0) {
                pool_first = 13;
                pool_count = 11;
            }
        } else {
            pool_first = 13;
            pool_count = 6;
            if (seg000_music_random_in_range_ext(0, 4) == 0) {
                pool_first = 1;
                pool_count = 12;
            }
        }

        if (seg000_turn_exit_flag != 0) {
            pool_first = 1;
            pool_count = 24;
        }

        switch ((int16_t)music_tempo) {
            case 1:
                pool_first = 1;
                pool_count = 7;
                break;
            case 2:
                pool_first = 8;
                pool_count = 5;
                break;
            case 3:
                pool_first = 13;
                pool_count = 6;
                break;
            case 4:
                pool_first = 19;
                pool_count = 4;
                break;
            case 5:
                if (music_track != 51) {
                    pool_first = 23;
                    pool_count = 1;
                }
                break;
            case 6:
                if (music_track != 53) {
                    pool_first = 25;
                    pool_count = 1;
                }
                break;
            case 7:
                if (music_track != 54) {
                    pool_first = 26;
                    pool_count = 1;
                }
                break;
            default:
                break;
        }

        do {
            selected_key = (int16_t)(seg000_music_random_in_range_ext(0, (int16_t)(pool_count - 1)) + pool_first);
            selected_track = seg000_translate_key_code_impl(selected_key);
        } while (music_track == (uint16_t)selected_track);

        seg000_music_seed_ext(seg000_music_tempo_seed);
        if (music_tempo == 0) {
            if (selected_key <= 6) {
                music_tempo = 1;
            } else if (selected_key <= 12) {
                music_tempo = 2;
            } else if (selected_key <= 18) {
                music_tempo = 3;
            } else if (selected_key <= 22) {
                music_tempo = 4;
            } else if (selected_key <= 24) {
                music_tempo = 5;
            } else if (selected_key <= 25) {
                music_tempo = 6;
            } else {
                music_tempo = 7;
            }
        }

        seg000_music_saved_era = music_tempo;
        music_tempo = music_next_era;
        music_next_era = 0;
    }

    music_track = (uint16_t)selected_track;
    decode_sound_flags((uint16_t)selected_track);
    return selected_track;
}

/* 0x02CBC: Request an explicit music track and notify the audio driver. */
void request_music_track(int16_t track_id) {
    if (track_id != (int16_t)music_track) {
        seg000_music_requested_track = track_id;
        if (audio_enabled != 0 && audio_paused == 0) {
            music_change_pending = 1;
        }
        if (track_id >= 0) {
            decode_sound_flags(1);
        }
    }
}

/* 0x02CF0: Set active music era (DS:0x009A). */
static void seg000_set_word_009A_impl(uint16_t value) {
    music_tempo = value;
}

int16_t set_word_009A(uint8_t value) {
    seg000_set_word_009A_impl((uint16_t)value);
    return 0;
}

/* 0x02CFC: Set queued next music era (DS:0x0098). */
static void seg000_set_word_0098_impl(uint16_t value) {
    music_next_era = value;
}

int16_t set_word_0098(uint8_t value) {
    seg000_set_word_0098_impl((uint16_t)value);
    return 0;
}

/* 0x02D08: Update the music era and notify the sound driver if it changed. */
static void seg000_set_music_track_with_notify_impl(uint16_t track_id) {
    seg000_set_word_009A_impl(track_id);
    if (seg000_music_saved_era == track_id) {
        return;
    }
    if (audio_enabled != 0 && audio_paused == 0) {
        music_change_pending = 1;
    }
    decode_sound_flags(1);
}

int16_t set_music_track_with_notify(uint8_t track_id) {
    seg000_set_music_track_with_notify_impl((uint16_t)track_id);
    return 0;
}

/* 0x02D3C: Dispatch a music era update with driver notification when active. */
static void seg000_dispatch_music_track_impl(uint16_t track_id) {
    if (audio_enabled != 0 && audio_paused == 0) {
        seg000_set_music_track_with_notify_impl(track_id);
        return;
    }
    seg000_set_word_009A_impl(track_id);
}

int16_t dispatch_music_track(uint8_t track_id) {
    seg000_dispatch_music_track_impl((uint16_t)track_id);
    return 0;
}

/* 0x02D60: Copy back buffer to VGA framebuffer (0xA000:0000), bracketed by
 * mouse cursor hide/show. */
void copy_screen_to_vga(uint8_t mode) {
    hide_mouse_cursor();
    seg000_copy_vga_blit_ext(
        seg000_back_buffer_offset, seg000_back_buffer_segment,
        0, 0xA000, (uint16_t)mode);
    if (seg000_mouse_present_display != 0) {
        show_mouse_cursor();
    }
}

/* 0x02D8E: Decode audio command/capability flags and forward to sound driver
 * (0x1059:0x000A) if the corresponding audio channel is enabled. */
int16_t decode_sound_flags(uint16_t probe_flags) {
    int16_t basic_audio = ((int16_t)probe_flags < 16) ? 1 : 0;
    int16_t midi_support = ((probe_flags & 0x40u) != 0) ? 1 : 0;
    int16_t digital_audio = ((probe_flags & 0x20u) != 0) ? 1 : 0;

    if (basic_audio != 0 ||
        (digital_audio != 0 && audio_enabled != 0) ||
        (midi_support != 0 && seg000_midi_enabled != 0)) {
        return seg000_music_acquire_lock_ext((int16_t)probe_flags);
    }
    return 0;
}

/* ============================================================================
 * Section 7: Tile Overlays, Tone-Adjusted Copy, Event Flags & Turn Banner
 *            (0x02DD2..0x0326B)
 * ============================================================================ */

/* Shared helper for blit_tile_with_overlay_a (0x02DD2) and _b (0x02E34). */
static void seg000_blit_tile_with_overlay_impl(
    const uint16_t *overlay,
    uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment,
    int16_t tile_x, int16_t tile_y, int16_t tile_width,
    int16_t tile_height, uint8_t fill_color
) {
    if (overlay != NULL) {
        seg000_blit_tiled_region_ext(
            surface_height, surface_stride, surface_offset, surface_segment,
            overlay[0], overlay[1], overlay[2], overlay[3],
            tile_x, tile_y, tile_width, tile_height, 0, 0);
    } else {
        seg000_fill_rect_solid_ext(
            tile_x, tile_y, tile_width, fill_color, tile_height,
            surface_height, surface_stride, surface_offset, surface_segment);
    }
}

/* 0x02DD2: Blit tile using overlay A (DS:0x082E) if set, else solid fill. */
int16_t blit_tile_with_overlay_a(
    uint8_t surface_height, uint8_t surface_stride, uint8_t surface_offset,
    uint8_t surface_segment, uint8_t tile_x, uint8_t tile_y,
    uint8_t tile_width, uint8_t tile_height, uint8_t fill_color
) {
    seg000_blit_tile_with_overlay_impl(
        seg000_tile_overlay_a,
        (uint16_t)surface_height, (uint16_t)surface_stride,
        (uint16_t)surface_offset, (uint16_t)surface_segment,
        (int16_t)tile_x, (int16_t)tile_y, (int16_t)tile_width,
        (int16_t)tile_height, fill_color);
    return 0;
}

/* 0x02E34: Blit tile using overlay B (DS:0x082C) if set, else solid fill. */
int16_t blit_tile_with_overlay_b(
    uint8_t surface_height, uint8_t surface_stride, uint8_t surface_offset,
    uint8_t surface_segment, uint8_t tile_x, uint8_t tile_y,
    uint8_t tile_width, uint8_t tile_height, uint8_t fill_color
) {
    seg000_blit_tile_with_overlay_impl(
        seg000_tile_overlay_b,
        (uint16_t)surface_height, (uint16_t)surface_stride,
        (uint16_t)surface_offset, (uint16_t)surface_segment,
        (int16_t)tile_x, (int16_t)tile_y, (int16_t)tile_width,
        (int16_t)tile_height, fill_color);
    return 0;
}

/* 0x02E96: Dither/adjust a palette tone index (0x10..0x87) based on 4x4
 * spatial hash (row_pos, col_pos) and phase `base`, clamped within its ramp. */
static uint8_t seg000_adjust_tone_impl(
    uint8_t tone, uint8_t base, uint16_t row_pos, uint16_t col_pos
) {
    uint8_t shift_count = 2;
    uint8_t range_mask = 0x07u;
    uint8_t hash = (uint8_t)((row_pos & 3u) + ((col_pos & 3u) << 2));
    uint8_t phase;
    int8_t delta;
    uint8_t ramp_pos;

    if (tone < 0x10u || tone >= 0x88u) {
        return tone;
    }
    if (tone <= 0x30u) {
        shift_count = 0;
        range_mask = 0x1Fu;
    } else if (tone <= 0x40u) {
        shift_count = 2;
        range_mask = 0x0Fu;
    }

    phase = (uint8_t)((base + hash) & 0x0Fu);
    if (phase == 0 || phase == 8) {
        return tone;
    }

    if (phase < 8) {
        delta = (int8_t)(-((int8_t)((uint8_t)(phase + 1u) >> shift_count)));
    } else {
        delta = (int8_t)((uint8_t)(phase - 7u) >> shift_count);
    }

    ramp_pos = (uint8_t)((uint8_t)(tone - 0x10u) & range_mask);
    if ((uint8_t)(ramp_pos + (uint8_t)delta) >= (uint8_t)(range_mask + 1u)) {
        delta = (int8_t)(-delta);
    }
    return (uint8_t)(tone + (uint8_t)delta);
}

int16_t adjust_tone_value(void) {
    return (int16_t)seg000_adjust_tone_impl(0, 0, 0, 0);
}

/* 0x02F1C: Copy rectangular pixel buffer with 1.5x interlaced stretch and
 * per-pixel dithered tone adjustment via seg000_adjust_tone_impl. */
static void seg000_copy_buffer_with_tone_adjust_impl(
    uint16_t source_width, uint16_t source_stride,
    uint16_t source_base_offset, uint16_t source_base_segment,
    uint16_t dest_width, uint16_t dest_stride,
    uint16_t dest_base_offset, uint16_t dest_base_segment,
    int16_t source_x, int16_t source_y, int16_t dest_x, int16_t dest_y,
    uint16_t samples_per_row, uint16_t rows_remaining
) {
    struct Seg000SurfaceDesc src_surf;
    struct Seg000SurfaceDesc dst_surf;
    uint8_t *src_ptr;
    uint8_t *dst_ptr;
    uint16_t dst_off;
    uint8_t write_twice = 0;
    uint8_t repeat_toggle = 0;
    uint8_t pass_toggle = 0;
    uint16_t double_write_bias = 0;

    src_surf.height = source_width;
    src_surf.stride = source_stride;
    src_surf.offset = source_base_offset;
    src_surf.segment = source_base_segment;
    dst_surf.height = dest_width;
    dst_surf.stride = dest_stride;
    dst_surf.offset = dest_base_offset;
    dst_surf.segment = dest_base_segment;

    src_ptr = seg000_surface_pixel_ptr_ext(&src_surf, source_x, source_y);
    dst_ptr = seg000_surface_pixel_ptr_ext(&dst_surf, dest_x, dest_y);
    dst_off = (uint16_t)(dest_base_offset + (uint16_t)(dest_y * (int16_t)dest_stride + dest_x));

    while (rows_remaining != 0) {
        uint16_t alignment = 0;
        for (;;) {
            uint16_t written_samples = 0;
            uint16_t col;

            if ((rows_remaining & 3u) == 0) {
                alignment = (uint16_t)(alignment + 13u);
                double_write_bias = 0;
            }

            for (col = 0; col < samples_per_row; ++col) {
                uint8_t sample = *src_ptr++;

                if ((dst_off & 3u) == 0) {
                    alignment = (uint16_t)(alignment + 17u);
                }
                *dst_ptr++ = seg000_adjust_tone_impl(
                    sample, (uint8_t)alignment, rows_remaining, dst_off);
                ++dst_off;
                ++written_samples;

                write_twice = (uint8_t)(~write_twice);
                if (write_twice != 0) {
                    if ((dst_off & 3u) == 0) {
                        alignment = (uint16_t)(alignment + 17u);
                        double_write_bias = (uint16_t)(double_write_bias + 17u);
                    }
                    *dst_ptr++ = seg000_adjust_tone_impl(
                        sample, (uint8_t)alignment, rows_remaining, dst_off);
                    ++dst_off;
                    ++written_samples;
                }
            }

            alignment = (uint16_t)(alignment - double_write_bias);
            src_ptr -= samples_per_row;
            dst_ptr = dst_ptr - written_samples + dest_stride;
            dst_off = (uint16_t)(dst_off - written_samples + dest_stride);

            if (pass_toggle != 0) {
                repeat_toggle = (uint8_t)(~repeat_toggle);
                if (repeat_toggle != 0) {
                    continue;
                }
            }
            break;
        }

        pass_toggle = (uint8_t)(~pass_toggle);
        src_ptr += source_stride;
        --rows_remaining;
    }
}

int16_t copy_buffer_with_tone_adjust(
    uint8_t source_width, uint8_t source_stride, uint8_t source_base_offset,
    uint8_t source_base_segment, uint8_t dest_width, uint8_t dest_stride,
    uint8_t dest_base_offset, uint8_t dest_base_segment,
    uint8_t source_x, uint8_t source_y, uint8_t dest_x, uint8_t dest_y,
    uint8_t samples_per_row, uint8_t rows_remaining
) {
    seg000_copy_buffer_with_tone_adjust_impl(
        (uint16_t)source_width, (uint16_t)source_stride,
        (uint16_t)source_base_offset, (uint16_t)source_base_segment,
        (uint16_t)dest_width, (uint16_t)dest_stride,
        (uint16_t)dest_base_offset, (uint16_t)dest_base_segment,
        (int16_t)source_x, (int16_t)source_y, (int16_t)dest_x, (int16_t)dest_y,
        (uint16_t)samples_per_row, (uint16_t)rows_remaining);
    return 0;
}

/* 0x02FDE: Set or clear 1-based bit `bit_num` in the event bitfield at DS:0x540A. */
void set_flag_bit_540A(int16_t bit_num, int16_t value) {
    int16_t zero_based = (int16_t)(bit_num - 1);
    int16_t byte_index = (int16_t)(zero_based >> 3);
    uint8_t bit_mask = (uint8_t)(1u << (uint8_t)(zero_based & 7));

    if (value != 0) {
        seg000_event_flag_bytes[byte_index] |= bit_mask;
    } else {
        seg000_event_flag_bytes[byte_index] &= (uint8_t)(~bit_mask);
    }
}

/* 0x03018: Return nonzero if 1-based bit `bit_num` is set in DS:0x540A. */
int16_t get_flag_bit_540A(uint8_t bit_num) {
    int16_t zero_based = (int16_t)((int16_t)bit_num - 1);
    int16_t byte_index = (int16_t)(zero_based >> 3);
    uint8_t bit_mask = (uint8_t)(1u << (uint8_t)(zero_based & 7));
    return (int16_t)(seg000_event_flag_bytes[byte_index] & bit_mask);
}

/* 0x0303C: Deduplicate positive event IDs via DS:0x540A, trigger the matching
 * music transition/request, and invoke overlay 22 handler 0x181F:0x052E. */
int16_t dispatch_flag_action(uint8_t action_id_arg) {
    int16_t action_id = (int16_t)(int8_t)action_id_arg;

    if (action_id > 0) {
        if (get_flag_bit_540A((uint8_t)action_id) != 0) {
            return 1;
        }
        set_flag_bit_540A(action_id, 1);
    }

    switch (action_id) {
        case 0:
        case 1:
            if (audio_enabled != 0 && audio_paused == 0) {
                seg000_set_music_track_with_notify_impl(2);
            }
            break;
        case 2:
            seg000_dispatch_music_track_impl(2);
            break;
        case 3:
            request_music_track(51);
            break;
        case 4:
            request_music_track(53);
            break;
        case 5:
            request_music_track(54);
            break;
        case 6:
            request_music_track(57);
            break;
        case 9:
            seg000_set_music_track_with_notify_impl(2);
            break;
        default:
            break;
    }

    return ovl_22_thunk_052E(action_id);
}

/* 0x030DA: Tokenize `text_ptr` on spaces into up to 10 lines (80 chars each),
 * shut down audio/timers/graphics, hand the token vector to the DOS launcher,
 * print the prompt, and exit with status 3. */
void display_wrapped_text(uint8_t *text_ptr) {
    uint8_t lines[10][80];
    uint8_t *line_pointers[11];
    int16_t line_count = 0;
    int16_t wait_counter = 0;
    uint8_t *cursor = text_ptr;

    while (*cursor != 0) {
        uint8_t *space_ptr = seg000_strchr_ext(cursor, ' ');
        if (space_ptr != NULL) {
            *space_ptr = 0;
        }
        if (line_count < 10) {
            crt_strcpy(lines[line_count], cursor);
            line_pointers[line_count] = lines[line_count];
            ++line_count;
        }
        if (space_ptr != NULL) {
            *space_ptr = ' ';
        }
        while (*cursor != 0 && *cursor != ' ') {
            ++cursor;
        }
        while (*cursor == ' ') {
            ++cursor;
        }
    }

    line_pointers[line_count] = NULL;
    if (line_count <= 0) {
        return;
    }

    if (seg000_get_keyboard_mode_ext() != 0) {
        audio_paused = 0;
        seg000_music_acquire_lock_ext(1);
    }

    seg000_timer_animation_enabled = 0;
    ovl_26_thunk_05EC();

    seg000_clear_surface_ext(
        0, screen_height, screen_width,
        seg000_back_buffer_offset, seg000_back_buffer_segment);
    restore_draw_clip(0, 0, 0, 200, 320, 0);

    if (seg000_get_keyboard_mode_ext() != 0) {
        while (seg000_music_acquire_lock_ext(8) != 0) {
            if (wait_counter >= 30000) {
                break;
            }
            ++wait_counter;
        }
        seg000_music_release_driver_ext();
    }

    uninstall_timer_isr();
    seg000_init_mouse_driver_ext(0, 19);
    seg000_cleanup_display_ext();
    seg000_exec_wrapped_lines_ext(line_pointers[0], line_pointers);
    seg000_print_prompt_ext(seg000_wrapped_text_prompt);
    crt_exit_normal(3);
}

/* 0x03242: Show decade milestone message (8) on spring of every 10th year
 * after turn 2, otherwise show ordinary turn message (9). */
void check_game_time(void) {
    int16_t msg_id = 9;
    if (((int16_t)year % 10) == 0 && autumn == 0 && (int16_t)turn > 2) {
        msg_id = 8;
    }
    seg000_show_turn_message_ext(msg_id);
}
