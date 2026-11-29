/* Resident segment 3 (0x09798..0x0C831) — Colony helpers, viewport/UI/text
 * rendering, animation timer slots, INT 08h PIT ISR, INT 33h mouse & software
 * cursor sprite engine, VGA palette sync, keyboard, path/file I/O, banked
 * framebuffer blitting/lines/recoloring, save slots, bitmap font, and RLE/scaled
 * sprite rendering (all 112 included routines from src/viceroy/seg003.casm).
 *
 * Standalone 64-bit portable C99 source; original byte-verified CASM
 * disassembly remains in src/viceroy/seg003.casm and src/routines/. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* =========================================================================
 * Module-local data symbols (original DS offsets noted in comments)
 * ========================================================================= */

struct Seg003SurfaceDesc {
    uint16_t height;
    uint16_t stride;
    uint16_t data_offset;
    uint16_t data_segment;
};

struct Seg003SpriteHeader {
    uint16_t pixel_offset;
    uint16_t pixel_segment;
    uint16_t reserved_04;
    uint16_t reserved_06;
    int16_t width;
    int16_t height;
};

/* Primary clip / display surface descriptors */
extern uint16_t seg003_primary_clip_height;           /* DS:0x0360 */
extern uint16_t seg003_primary_clip_stride;           /* DS:0x0362 */
extern uint16_t seg003_primary_clip_offset;           /* DS:0x0364 */
extern uint16_t seg003_primary_clip_segment;          /* DS:0x0366 */
extern uint16_t seg003_back_buffer_offset;            /* DS:0x2DAC */
extern uint16_t seg003_back_buffer_segment;           /* DS:0x2DAE */
extern struct Seg003SurfaceDesc seg003_back_surface;  /* DS:0x2DA8 */
extern struct Seg003SurfaceDesc seg003_front_surface; /* DS:0x839E */

/* Viewport & map rendering globals */
extern uint16_t seg003_turn_viewport_cache_x;         /* DS:0x017C */
extern uint16_t seg003_turn_viewport_cache_y;         /* DS:0x017E */
extern int16_t seg003_viewport_cursor_zoom;           /* DS:0x0184 */
extern uint16_t seg003_sprite_table_offset;           /* DS:0x083E */
extern uint16_t seg003_sprite_table_segment;          /* DS:0x0840 */
extern uint16_t seg003_display_screen_arg0;           /* DS:0x0896 */
extern uint16_t seg003_display_screen_arg1;           /* DS:0x0898 */
extern uint16_t seg003_dispatch_table_words[16];      /* DS:0x2DBA */
extern int16_t seg003_unit_type_name_table[];         /* DS:0x5230 (stride 14 bytes / 7 words) */
extern int16_t seg003_viewport_cursor_game_mode;      /* DS:0x5390 */
extern uint16_t seg003_unit_info_nation_index_word;   /* DS:0x5394 */
extern int16_t seg003_animation_tile_width;           /* DS:0x5AD4 */
extern int16_t seg003_animation_tile_height;          /* DS:0x8326 */
extern int16_t seg003_cursor_grid_offset_x;           /* DS:0x832A */
extern int16_t seg003_cursor_grid_offset_y;           /* DS:0x832C */
extern int16_t seg003_turn_display_word;              /* DS:0x8330 */
extern int16_t seg003_unit_render_show_all;           /* DS:0x8334 */
extern int16_t seg003_unit_render_view_nation;        /* DS:0x8336 */
extern int16_t seg003_unit_info_nation_text_ids[4];   /* DS:0x838C */
extern uint16_t seg003_viewport_cursor_visibility;    /* DS:0x929C */

/* String / path / locale globals */
extern uint16_t seg003_format_locale_mode;            /* DS:0x036C */
extern uint8_t seg003_format_directory[80];           /* DS:0x84FE */
extern uint8_t seg003_file_extension_separator[2];    /* DS:0x2626 (".") */
extern uint8_t seg003_path_backslash_a[2];            /* DS:0x2628 ("\\") */
extern uint8_t seg003_path_backslash_b[2];            /* DS:0x262A ("\\") */
extern uint8_t seg003_numeric_prefix_char_class[256]; /* DS:0x27ED */

/* Animation timer slots & INT 08h PIT ISR state */
extern uint8_t *seg003_palette_anim_data;             /* DS:0x036E (far ptr to palette cycle data) */
extern uint16_t seg003_palette_anim_offset;           /* DS:0x036E */
extern uint16_t seg003_palette_anim_segment;          /* DS:0x0370 */
extern int16_t seg003_timer_animation_enabled;        /* DS:0x0372 */
extern uint16_t seg003_timer_frame_skip_counter;      /* DS:0x0374 */
extern uint8_t seg003_timer_divider_0376;             /* DS:0x0376 */
extern uint8_t seg003_timer_divider_0377;             /* DS:0x0377 */
extern uint8_t seg003_timer_byte_0378;                /* DS:0x0378 */
extern uint16_t seg003_timer_install_flag;            /* DS:0x0379 */
extern uint16_t seg003_timer_saved_interrupt_sp;      /* DS:0x037B */
extern uint16_t seg003_timer_saved_interrupt_ss;      /* DS:0x037D */
extern uint16_t seg003_timer_saved_callback_sp;       /* DS:0x037F */
extern uint16_t seg003_timer_saved_callback_ss;       /* DS:0x0381 */
extern uint8_t seg003_timer_callback_stack[256];      /* DS:0x0384 */
extern uint8_t seg003_timer_isr_stack[256];           /* DS:0x0484 */
extern uint16_t seg003_active_timer_offset;           /* DS:0x267A */
extern uint16_t seg003_active_timer_segment;          /* DS:0x267C */
extern uint8_t seg003_palette_rotate_scratch[3];      /* DS:0x2D06 */
extern int16_t seg003_num_active_timer_slots;         /* DS:0x929E */
extern struct TimerAnimationSlot seg003_timer_slots[8]; /* DS:0x92A0 */
extern int16_t seg003_timer_animation_mode;           /* DS:0x92C0 */
extern int16_t seg003_timer_palette_entry_count;      /* DS:0x92C2 */
extern uint32_t seg003_timer_slot_timestamps[8];      /* DS:0x92C4 */
extern uint16_t seg003_timer_callback_offset;         /* DS:0x92E4 */
extern uint16_t seg003_timer_callback_segment;        /* DS:0x92E6 */
extern void (*seg003_timer_callback_fn)(void);        /* Portable callback shadow for DS:0x92E4 */
extern uint16_t seg003_timer_callback_enabled;        /* DS:0x92F0 */
extern uint16_t seg003_saved_int08_offset;            /* CS:0x0000 in timer_isr_handler */
extern uint16_t seg003_saved_int08_segment;           /* CS:0x0002 in timer_isr_handler */
extern uint8_t seg003_bios_keyboard_flags;            /* BDA 0040:0017 */
extern uint8_t seg003_bios_equipment_byte;            /* BDA 0040:0010 */
extern volatile uint32_t seg003_bios_tick_counter;    /* BDA 0040:006C */

/* Mouse driver & custom software cursor sprite state */
extern uint16_t seg003_cursor_saved_segment;          /* DS:0x0586 */
extern uint16_t seg003_cursor_saved_offset;           /* DS:0x0588 */
extern uint16_t seg003_cursor_saved_x;                /* DS:0x058C */
extern int16_t seg003_cursor_visible_x;               /* DS:0x0594 */
extern int16_t seg003_cursor_visible_y;               /* DS:0x0596 */
extern uint8_t seg003_mouse_coord_x_shift;            /* DS:0x0598 */
extern uint8_t seg003_mouse_coord_y_shift;            /* DS:0x0599 */
extern int16_t seg003_cursor_custom_disabled;         /* DS:0x059A */
extern uint16_t seg003_mouse_deferred_raw_x;          /* DS:0x059C */
extern uint16_t seg003_mouse_deferred_raw_y;          /* DS:0x059E */
extern uint16_t seg003_cursor_visible_height;         /* DS:0x05A0 */
extern uint16_t seg003_cursor_visible_width;          /* DS:0x05A2 */
extern int16_t seg003_cursor_skip_x;                  /* DS:0x05A4 (hotspot / clip skip X) */
extern int16_t seg003_cursor_skip_y;                  /* DS:0x05A6 (hotspot / clip skip Y) */
extern uint16_t seg003_cursor_sprite_offset;          /* DS:0x05A8 */
extern uint8_t seg003_mouse_init_byte_05ab;           /* DS:0x05AB */
extern uint16_t seg003_cursor_save_buffer_segment;    /* DS:0x05AC */
extern uint16_t seg003_cursor_save_buffer_offset;     /* DS:0x05AE */
extern uint16_t seg003_cursor_scanline_stride;        /* DS:0x05B0 */
extern uint16_t seg003_draw_origin_linear_offset;     /* DS:0x05BE */
extern uint16_t seg003_cursor_buffer_start;           /* DS:0x05C0 */
extern uint16_t seg003_draw_rect_video_offset;        /* DS:0x05C2 */
extern uint16_t seg003_draw_rect_video_column;        /* DS:0x05C4 */
extern uint16_t seg003_cursor_saved_dimensions;       /* DS:0x05C6 */
extern uint16_t seg003_cursor_saved_screen_offset;    /* DS:0x05C8 */
extern uint16_t seg003_cursor_saved_sprite_offset;    /* DS:0x05CA */
extern uint8_t seg003_cursor_work_buffer[256];        /* DS:0x05CC */
extern uint16_t seg003_mouse_event_lock;              /* DS:0x06D2 */
extern uint8_t seg003_cursor_shape_mask[256];         /* DS:0x06D4 */
extern uint16_t seg003_mouse_present_word;            /* DS:0x83AC */
extern struct Seg003SurfaceDesc seg003_cursor_surface;/* DS:0x9300..0x9306 */
extern uint16_t seg003_mouse_video_mode_word;         /* DS:0x9308 */
extern int16_t seg003_cursor_cached_x;                /* DS:0x262C */
extern int16_t seg003_cursor_cached_y;                /* DS:0x262E */

/* VGA palette, stack guard, file I/O, save slots, and font globals */
extern uint16_t seg003_vga_palette_burst_limit;       /* DS:0x0806 */
extern uint16_t seg003_crt_transfer_mode_word;        /* DS:0x2624 */
extern uint8_t seg003_save_write_mode[4];             /* DS:0x2630 ("wb") */
extern uint8_t seg003_save_filename_template[8];      /* DS:0x2634 */
extern uint8_t seg003_save_slot_cursor;               /* DS:0x263C */
extern uint8_t seg003_save_slot_in_use[10];           /* DS:0x263E */
extern uint8_t seg003_save_read_mode[4];              /* DS:0x2648 ("rb") */
extern uint8_t seg003_font_palette[4];                /* DS:0x269E..0x26A1 */
extern uint8_t *seg003_stack_bottom_ptr;              /* DS:0x27E6 */
extern uint16_t seg003_saved_int24_offset;            /* CS:0x0006 in seg 0x0B22 */
extern uint16_t seg003_saved_int24_segment;           /* CS:0x0008 in seg 0x0B22 */
extern uint8_t seg003_vga_scratch_a[96];              /* Original VRAM A000:FF00 */
extern uint8_t seg003_vga_scratch_b[96];              /* Original VRAM A000:FD50 */

/* Portable register-bridge inputs for zero-arg / register-ABI stubs in overlay_stubs.h */
extern uint16_t seg003_reg_ax;
extern uint16_t seg003_reg_bx;
extern uint16_t seg003_reg_cx;
extern uint16_t seg003_reg_dx;
extern int16_t *seg003_reg_descriptor;
extern struct CrtStream *seg003_reg_stream;
extern uint8_t *seg003_reg_text;

/* =========================================================================
 * External resident / overlay / CRT prototypes not in overlay_stubs.h
 * ========================================================================= */
extern void clear_colony_entity_grid(void);
extern void reassign_unassigned_workers(void);
extern int16_t count_scored_units_at_colony(void);
extern void refresh_viewport_overlay(uint16_t refresh);
extern void draw_viewport_cursor_overlay(int16_t x, int16_t y, int16_t a, int16_t b, int16_t c, int16_t nation, uint16_t visibility);
extern int16_t check_viewport_bounds_far(int16_t x, int16_t y);
extern void redraw_entire_map(int16_t present);
extern void seg003_ovl21_toggle_cursor(int16_t flag);                        /* 181F:0E2A */
extern void seg003_ovl21_refresh_tile(int16_t x, int16_t y, int16_t w, int16_t h); /* 181F:0344 */
extern void seg003_ovl21_display_screen(uint16_t a, uint16_t b, int16_t c, int16_t d, int16_t e); /* 181F:0E52 */
extern uint32_t input_read_bios_ticks(void);                                 /* 0C0C:0012 */
extern void input_seed_ticks(uint16_t seed);                                 /* 0D1D:0DF2 */
extern uint8_t *format_copy_string_words(uint16_t dst_off, uint16_t dst_seg, uint16_t src_off, uint16_t src_seg);
extern uint8_t *format_join_path_words(uint16_t src_off, uint16_t src_seg, uint16_t dir_off, uint16_t dir_seg, uint16_t dst_off, uint16_t dst_seg);
extern void seg003_vga_calc_pixel_addr(uint16_t x, uint16_t y, uint16_t *out_seg, uint16_t *out_off, uint16_t *out_col); /* 0D1C:0000 */
extern void seg003_dos_set_int_vector(uint8_t vec, uint16_t seg, uint16_t off);
extern void seg003_dos_get_int_vector(uint8_t vec, uint16_t *out_seg, uint16_t *out_off);
extern void seg003_chain_int08_handler(uint16_t seg, uint16_t off);
extern void seg003_chain_int24_handler(uint16_t seg, uint16_t off);
extern void seg003_mouse_query_driver(uint16_t *out_buttons, uint16_t *out_x, uint16_t *out_y);
extern int16_t seg003_dos_open_readonly(const uint8_t *path, uint16_t *out_handle);
extern void seg003_dos_close_handle(uint16_t handle);
extern int16_t seg003_dos_rawread(int16_t handle, uint8_t *buffer, uint16_t count, uint16_t *actual); /* 0D1D:0E96 */
extern int16_t seg003_crt_fgetc(struct CrtStream *stream);                   /* 0D1D:0786 */
extern uint16_t seg003_crt_atoi(const uint8_t *text);                        /* 0D1D:08F6 */
extern int16_t seg003_save_slot_delete_path(const uint8_t *path);            /* 0D1D:0E4A */
extern int32_t seg003_write_save_record(struct CrtStream *stream, uint32_t record_size, uint32_t item_count, uint16_t buf_off, uint16_t buf_seg); /* 1A1F:0C9C */
extern void seg003_blit_display_descriptor_to_vga(const uint16_t *descriptor, uint16_t src_x, uint16_t src_row, uint16_t dst_x, uint16_t dst_y, uint16_t width, uint16_t height); /* 0D11:001C */
extern uint16_t seg003_bios_read_key(void);                                  /* INT 16h AH=00h */
extern int16_t seg003_bios_key_ready(void);                                  /* INT 16h AH=01h */

/* =========================================================================
 * Forward declarations for intra-segment routines and typed helpers
 * ========================================================================= */
void init_production_cache(void);
int16_t draw_rect_scaled_4x(int16_t x, int16_t y, uint8_t color);
int16_t draw_pixel_1x1(int16_t x, int16_t y, uint8_t color);
void dispatch_field_07(int8_t *record);
void process_timer_slots(void);
void timer_isr_handler(void);
void set_byte_0383(int16_t value);
uint32_t get_timer_stack_ptr(void);
uint16_t get_byte_0584(void);
uint32_t get_cursor_buf_ptr(void);
void wait_timer_tick(void);
void set_cursor_position(int16_t x_pos, int16_t y_pos);
void scale_cursor_position(uint16_t *x, uint16_t *y);
void hide_cursor_sprite(void);
void show_cursor_sprite(void);
void copy_sprite_block(uint8_t *dst, const uint8_t *src, uint8_t width, uint8_t height, uint16_t src_stride, uint16_t dst_stride);
void apply_cursor_mask(void);
void restore_cursor_background(void);
void disable_custom_cursor(void);
int16_t check_rect_contains_cursor(int16_t left, int16_t top, int16_t right, int16_t bottom);
void reset_input_tracking(void);
uint16_t get_stack_free_bytes(void);
uint16_t count_stack_dirty_bytes(void);
int16_t check_keyboard_ready(void);
void append_newline_to_string(uint8_t *text);
int16_t read_string_from_stream(struct CrtStream *stream, uint8_t *buffer);
uint8_t *extract_filename_from_path(uint8_t *src, uint8_t *dst);
uint32_t get_game_timer_count(void);
void process_pending_events(void);
void wait_vblank(void);

static uint32_t seg003_calc_array_element_addr(uint16_t sub_offset, int16_t element_index, const int16_t *descriptor);
static int16_t seg003_fill_rect_solid_16(int16_t x, int16_t y, int16_t fill_width, uint8_t color, int16_t height, uint16_t surface_height, uint16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
static void seg003_draw_hline_clipped_16(int16_t first_x, int16_t last_x, int16_t row, uint8_t color, int16_t height, int16_t stride, uint16_t buf_off, uint16_t buf_seg);
static void seg003_draw_vline_clipped_16(int16_t column, int16_t first_y, int16_t last_y, uint8_t color, int16_t height, int16_t stride, uint16_t buf_off, uint16_t buf_seg);
static void seg003_draw_rect_outline_16(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, int16_t surface_height, int16_t stride, uint16_t buffer_offset, uint16_t buffer_segment);
static void seg003_set_vga_palette_range_impl(uint16_t start_index, uint16_t color_count, const uint8_t *palette);
static int16_t seg003_draw_sprite_clipped_impl(int16_t sprite_index, int16_t x_pos, const struct Seg003SurfaceDesc *surface, int16_t y_pos, uint16_t table_off, uint16_t table_seg);
static int16_t seg003_draw_sprite_scaled_impl(int16_t sprite_index, int16_t x_pos, const struct Seg003SurfaceDesc *surface, int16_t scale_pct, int16_t y_pos, uint16_t table_off, uint16_t table_seg);
static void seg003_mouse_event_dispatch(uint16_t raw_x, uint16_t raw_y, int16_t force_redraw);
static void seg003_set_draw_rect_16(int16_t left, int16_t top, int16_t right, int16_t bottom);
static void seg003_set_far_ptr_05AE_16(uint16_t far_ptr_lo, uint16_t far_ptr_hi, uint16_t stride);
static void seg003_set_draw_origin_16(int16_t x, int16_t y);
static uint8_t *seg003_format_number_to_buf_16(int16_t digit_count, int16_t value, uint8_t *buffer);
static void seg003_format_string_to_buf_ptr(uint8_t *dest, const uint8_t *src);

/* =========================================================================
 * 1..5: Colony helpers & nation bit flag
 * ========================================================================= */

/* 1. find_nth_active_colony (0x09798)
 * Scans buildable indices 0..48 and returns the Nth index that passes
 * check_unit_buildable, or -2 if fewer than rank+1 entries pass. */
int16_t find_nth_active_colony(uint8_t rank) {
    int16_t result = -2;
    int16_t matched_rank = -1;
    int16_t colony_index = -1;

    while (result < -1) {
        if (colony_index >= 49) {
            break;
        }
        if (check_unit_buildable((uint8_t)colony_index) != 0) {
            ++matched_rank;
            if (matched_rank == (int16_t)rank) {
                result = colony_index;
            }
        }
        ++colony_index;
    }
    return result;
}

/* 2. init_production_cache (0x097E0)
 * Rebuilds the per-colony tile bonus cache, entity grid, unassigned worker
 * placement, and scored unit count. */
void init_production_cache(void) {
    build_tile_bonus_cache();
    clear_colony_entity_grid();
    reassign_unassigned_workers();
    scored_unit_count = count_scored_units_at_colony();
    production_cache_scratch_a = 0;
    production_cache_scratch_b = 0;
}

/* 3. run_census_and_plan (0x097FC)
 * Runs the per-colony census, then derives the AI resource plan. */
int16_t run_census_and_plan(void) {
    colony_census();
    return calc_ai_colony_resource_plan();
}

/* 4. init_colony_state_full (0x09806)
 * Full colony initialization: production cache, census, and AI resource plan. */
int16_t init_colony_state_full(void) {
    init_production_cache();
    return run_census_and_plan();
}

/* 5. get_nation_bit_flag (0x09810)
 * Tests a single Founding Father / nation bit in Nation[nation_id].father_flag_bytes. */
int16_t get_nation_bit_flag(uint8_t nation_id, uint8_t bit_index) {
    int16_t signed_bit = (int16_t)(int8_t)bit_index;
    if (signed_bit < 0) {
        return 1;
    }
    if (nation_id >= 4) {
        return 0;
    }
    /* DOS indexes the packed record, including bytes following the bitmap. */
    const uint8_t *record = (const uint8_t *)&Nation[nation_id];
    uint8_t byte_value = record[offsetof(struct Nation, father_flag_bytes) + (signed_bit >> 3)];
    uint8_t mask = (uint8_t)(1u << (signed_bit & 7));
    return (int16_t)(byte_value & mask);
}

/* =========================================================================
 * 6..15: Basic offscreen draws & map viewport scrolling / cursor
 * ========================================================================= */

/* 6. draw_rect_scaled_4x (0x0984E)
 * Draws a 4x4 scaled rectangle at (x*4, y*4) onto the primary clip surface. */
int16_t draw_rect_scaled_4x(int16_t x, int16_t y, uint8_t color) {
    return fill_rect_register_entry(
        (int16_t)(x << 2),
        (int16_t)(y << 2),
        4,
        color,
        4,
        seg003_primary_clip_height,
        seg003_primary_clip_stride,
        seg003_primary_clip_offset,
        seg003_primary_clip_segment
    );
}

/* 7. draw_pixel_1x1 (0x09880)
 * Draws a 1x1 pixel at (x, y) onto the primary clip surface. */
int16_t draw_pixel_1x1(int16_t x, int16_t y, uint8_t color) {
    return fill_rect_register_entry(
        x,
        y,
        1,
        color,
        1,
        seg003_primary_clip_height,
        seg003_primary_clip_stride,
        seg003_primary_clip_offset,
        seg003_primary_clip_segment
    );
}

/* 8. draw_sprite_to_offscreen (0x098AA)
 * Draws a 1x3 color bar at (x + 315, 197) in the offscreen back buffer and
 * refreshes the status region clip rect. */
int16_t draw_sprite_to_offscreen(uint8_t x, uint8_t color) {
    seg003_fill_rect_solid_16(
        (int16_t)(x + 315),
        197,
        1,
        color,
        3,
        screen_height,
        screen_width,
        seg003_back_buffer_offset,
        seg003_back_buffer_segment
    );
    return restore_draw_clip(315, 197, 315, 3, 5, 197);
}

/* 9. draw_fill_offscreen (0x098EA)
 * Fills the 5x3 indicator box at (315, 197) in the offscreen back buffer. */
int16_t draw_fill_offscreen(uint8_t color) {
    fill_rect_register_entry(
        315,
        197,
        5,
        color,
        3,
        screen_height,
        screen_width,
        seg003_back_buffer_offset,
        seg003_back_buffer_segment
    );
    return restore_draw_clip(315, 197, 315, 3, 5, 197);
}

/* 10. set_viewport_target (0x09928)
 * Validates (x, y) against map bounds and updates the viewport target tile. */
int16_t set_viewport_target(uint8_t x, uint8_t y) {
    int16_t valid = check_bounds_2d(x, y);
    if (valid != 0) {
        viewport_target_x = (int16_t)x;
        viewport_target_y = (int16_t)y;
    }
    return valid;
}

/* 11. render_viewport_cursor (0x0994A)
 * Toggles cursor blink visibility, updates target from active unit in unit mode,
 * redraws the tile/overlay, and composites the cursor sprite if on-screen. */
int16_t render_viewport_cursor(void) {
    int16_t pixel_x;
    int16_t pixel_y;

    seg003_viewport_cursor_visibility = (seg003_viewport_cursor_visibility < 1) ? 1 : 0;

    if (seg003_viewport_cursor_game_mode == 0) {
        set_viewport_target(Unit[active_unit].x, Unit[active_unit].y);
    }

    if (seg003_turn_display_word != 0) {
        refresh_viewport_overlay(1);
    }

    if (check_viewport_bounds_far(viewport_target_x, viewport_target_y) != 0) {
        draw_viewport_cursor_overlay(
            viewport_target_x,
            viewport_target_y,
            1,
            1,
            1,
            (seg003_unit_render_show_all != 0) ? -1 : seg003_unit_render_view_nation,
            seg003_viewport_cursor_visibility
        );
    }

    if (viewport_target_x < viewport_left ||
        viewport_target_x >= (int16_t)(viewport_left + (int16_t)scroll_x) ||
        viewport_target_y < viewport_top ||
        viewport_target_y >= (int16_t)(viewport_top + (int16_t)scroll_y)) {
        return 0;
    }

    pixel_x = (int16_t)((int32_t)(viewport_target_x - viewport_left + seg003_cursor_grid_offset_x) *
                        (int32_t)seg003_animation_tile_width);
    pixel_y = (int16_t)((int32_t)(viewport_target_y - viewport_top + seg003_cursor_grid_offset_y) *
                        (int32_t)seg003_animation_tile_height);

    copy_huge_memory_block(
        (uint16_t)pixel_x,
        (uint16_t)pixel_y,
        (uint16_t)pixel_x,
        (uint16_t)seg003_animation_tile_height,
        (uint16_t)seg003_animation_tile_width,
        (uint16_t)(pixel_y + 8),
        (uint8_t)seg003_back_surface.height,
        seg003_back_surface.stride,
        seg003_back_surface.data_offset,
        seg003_back_surface.data_segment,
        (uint8_t)seg003_front_surface.height,
        seg003_front_surface.stride,
        seg003_front_surface.data_offset,
        seg003_front_surface.data_segment
    );

    if (seg003_viewport_cursor_game_mode == 0) {
        seg003_ovl21_toggle_cursor((seg003_viewport_cursor_visibility < 1) ? 1 : 0);
    } else {
        seg003_ovl21_refresh_tile(viewport_target_x, viewport_target_y, 1, 1);
        if (seg003_viewport_cursor_visibility != 0) {
            seg003_draw_sprite_clipped_impl(
                (int16_t)(seg003_viewport_cursor_zoom + 19),
                pixel_x,
                &seg003_back_surface,
                (int16_t)(pixel_y + 8),
                seg003_sprite_table_offset,
                seg003_sprite_table_segment
            );
        }
    }

    return restore_draw_clip(
        pixel_x,
        (int16_t)(pixel_y + 8),
        pixel_x,
        seg003_animation_tile_height,
        seg003_animation_tile_width,
        (int16_t)(pixel_y + 8)
    );
}

/* 12. update_viewport_position (0x09ADE)
 * Validates (x, y), erases/redraws cursor if in view mode, updates cached
 * viewport coordinates, and triggers a map redraw. */
int16_t update_viewport_position(uint8_t x, uint8_t y, uint8_t flag) {
    if (check_bounds_2d(x, y) == 0) {
        return 0;
    }
    if (seg003_viewport_cursor_game_mode == 1) {
        if (flag != 0 && seg003_viewport_cursor_visibility != 0) {
            render_viewport_cursor();
        }
        set_viewport_target(x, y);
        if (flag != 0) {
            seg003_viewport_cursor_visibility = 0;
            render_viewport_cursor();
        }
    }
    seg003_turn_viewport_cache_x = x;
    seg003_turn_viewport_cache_y = y;
    redraw_entire_map(1);
    return 1;
}

/* 13. check_viewport_scroll (0x09B3C)
 * Checks whether the bounding box of (x1,y1)-(x2,y2) is within 2 tiles of any
 * scrollable viewport edge; if so, recenters the viewport on (x1,y1). */
int16_t check_viewport_scroll(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t flag) {
    int16_t result = 0;
    int16_t min_x = (x2 < x1) ? (int16_t)x2 : (int16_t)x1;
    int16_t max_x = (x2 > x1) ? (int16_t)x2 : (int16_t)x1;
    int16_t min_y = (y2 < y1) ? (int16_t)y2 : (int16_t)y1;
    int16_t max_y = (y2 > y1) ? (int16_t)y2 : (int16_t)y1;

    if (min_x < viewport_left + 2 && viewport_left > 1) {
        result = 1;
    }
    if (min_y < viewport_top + 2 && viewport_top > 1) {
        result = 1;
    }
    if (max_x > viewport_right - 2 && viewport_right < (int16_t)map_size_x - 2) {
        result = 1;
    }
    if (max_y > viewport_bottom - 2 && viewport_bottom < (int16_t)map_size_y - 2) {
        result = 1;
    }

    if (result != 0) {
        update_viewport_position(x1, y1, flag);
    }
    return result;
}

/* 14. call_draw_self_rect (0x09BF2)
 * Checks if single tile (a, b) requires viewport scrolling (flag = 0). */
int16_t call_draw_self_rect(uint8_t a, uint8_t b) {
    return check_viewport_scroll(a, b, a, b, 0);
}

/* 15. scroll_viewport_by_direction (0x09C0A)
 * Moves the viewport target one step in direction_idx (0..7), scrolls if near
 * an edge, and redraws the viewport cursor. */
int16_t scroll_viewport_by_direction(uint8_t direction_idx) {
    int16_t old_x = viewport_target_x;
    int16_t old_y = viewport_target_y;
    int16_t new_x = (int16_t)(old_x + x_offsets[direction_idx]);
    int16_t new_y = (int16_t)(old_y + y_offsets[direction_idx]);

    if (check_bounds_2d((uint8_t)new_x, (uint8_t)new_y) != 0) {
        check_viewport_scroll((uint8_t)old_x, (uint8_t)old_y, (uint8_t)old_x, (uint8_t)old_y, 1);
        set_viewport_target((uint8_t)new_x, (uint8_t)new_y);
        render_viewport_cursor();
        return 1;
    }
    return 0;
}

/* =========================================================================
 * 16..29: Message boxes, display buffer init, unit info, key thunks, format
 * ========================================================================= */

/* 16. draw_text_and_wait (0x09C7A) */
int16_t draw_text_and_wait(uint8_t str_id, uint8_t y, uint8_t color) {
    init_and_poll_timer(str_id, y, color);
    return render_text_dialog(1, 0, 0);
}

/* 17. dispatch_table_2DBA (0x09C9A) */
int16_t dispatch_table_2DBA(uint8_t index) {
    return call_chain_0062_020E((uint8_t)seg003_dispatch_table_words[index]);
}

/* 18. show_message_box (0x09CAE) */
int16_t show_message_box(uint8_t str_ptr, uint8_t color) {
    display_and_wait(1);
    dispatch_table_2DBA(str_ptr);
    return draw_text_and_wait(color, 120, 0);
}

/* 19. setup_display_buffer (0x09CD0)
 * Clears the top bar / menu strip and optionally blits it to screen. */
int16_t setup_display_buffer(uint8_t flag) {
    if (sound_playing != 0) {
        render_text_dialog(0, 0, 0);
    } else {
        seg003_draw_rect_outline_16(
            -1,
            -1,
            320,
            0,
            7,
            (int16_t)screen_height,
            (int16_t)screen_width,
            seg003_back_buffer_offset,
            seg003_back_buffer_segment
        );
        seg003_ovl21_display_screen(seg003_display_screen_arg0, seg003_display_screen_arg1, 0, 0, 0);
    }
    if (flag != 0) {
        return restore_draw_clip(0, 0, 0, 7, 320, 0);
    }
    return 0;
}

/* 20. init_display_and_redraw (0x09D36) */
int16_t init_display_and_redraw(void) {
    set_quad_2CCA(0, 0, 320, 7);
    setup_display_buffer(0);
    redraw_entire_map(0);
    turn_overlay_init_display(0, 0);
    return restore_draw_clip(0, 0, 0, 200, 320, 0);
}

/* Shared helper for show_unit_info_a/b/c (0x09D7A / 0x09DF8 / 0x09E76). */
static void seg003_show_unit_info_common(uint8_t unit_idx, uint8_t dispatch_code) {
    uint8_t owner_nibble = (uint8_t)(Unit[unit_idx].owner & 0x0F);
    uint8_t unit_type = Unit[unit_idx].type;

    unit_info_display_wait(1);
    call_chain_0062_020E((uint8_t)nation_display_words[owner_nibble]);
    call_chain_0062_020E((uint8_t)seg003_unit_type_name_table[(uint16_t)unit_type * 7u]);
    dispatch_table_2DBA(dispatch_code);
    unit_info_append_text((uint8_t)seg003_unit_info_nation_text_ids[seg003_unit_info_nation_index_word]);
    draw_text_and_wait(1, 120, 0);
    setup_display_buffer(1);
}

/* 21. show_unit_info_a (0x09D7A) */
int16_t show_unit_info_a(uint8_t unit_idx) {
    seg003_show_unit_info_common(unit_idx, 5);
    return 0;
}

/* 22. show_unit_info_b (0x09DF8) */
void show_unit_info_b(uint8_t unit_idx) {
    seg003_show_unit_info_common(unit_idx, 7);
}

/* 23. show_unit_info_c (0x09E76) */
void show_unit_info_c(uint8_t unit_idx) {
    seg003_show_unit_info_common(unit_idx, 6);
}

/* 24a. return_zero (0x09EF4) */
int16_t return_zero(void) {
    return 0;
}

/* 24b. read_key_and_dispatch (0x09EF8) */
int16_t read_key_and_dispatch(void) {
    uint16_t seed = (uint16_t)input_read_bios_ticks() & 0x7FFFu;
    input_seed_ticks(seed);
    return (int16_t)seed;
}

/* 24c. dispatch_key_code (0x09F0A) */
int16_t dispatch_key_code(uint8_t key_code) {
    uint16_t masked = (uint16_t)key_code & 0x7FFFu;
    crt_srand_and_rand(masked);
    return (int16_t)masked;
}

/* 24d. read_and_dispatch_key (0x09F1C) */
int16_t read_and_dispatch_key(void) {
    return read_key_and_dispatch();
}

/* 25. random_in_range (0x09F22)
 * Returns a pseudo-random integer uniformly distributed in [min_val, max_val]. */
int16_t random_in_range(int16_t min_val, int16_t max_val) {
    int16_t random_word = rand();
    int16_t range = (int16_t)((uint16_t)max_val - (uint16_t)min_val + 1u);
    return (int16_t)((uint16_t)(((int32_t)range * (int32_t)random_word) >> 15) + (uint16_t)min_val);
}

/* 26. format_number_to_buf (0x09F62)
 * Appends `digit_count` zero-padded decimal digits of `value` to `buffer`. */
static uint8_t *seg003_format_number_to_buf_16(int16_t digit_count, int16_t value, uint8_t *buffer) {
    int16_t highest_place = 1;
    int16_t i;

    for (i = 0; i < digit_count; ++i) {
        if (i > 0) {
            highest_place = (int16_t)(highest_place * 10);
        }
        crt_far_strcat(buffer, decimal_zero_padding);
    }

    uint16_t total_len = crt_far_strlen_and_helpers(buffer);
    uint16_t write_index = (uint16_t)(total_len - (uint16_t)digit_count);
    if (total_len > write_index) {
        int16_t divisor = highest_place;
        int16_t remainder = value;
        while (total_len > write_index) {
            if (divisor > 0 && divisor <= remainder) {
                int16_t digit = (int16_t)(remainder / divisor);
                remainder = (int16_t)(remainder - digit * divisor);
                buffer[write_index] = (uint8_t)(buffer[write_index] + (uint8_t)digit);
            }
            divisor = (int16_t)(divisor / 10);
            ++write_index;
            total_len = crt_far_strlen_and_helpers(buffer);
        }
    }
    return buffer;
}

uint8_t *format_number_to_buf(uint8_t digit_count, uint8_t value, uint8_t *buffer) {
    return seg003_format_number_to_buf_16((int16_t)digit_count, (int16_t)value, buffer);
}

/* 27. format_string_to_buffer (0x0A010)
 * Strips a leading '*' prefix if present, then either copies directly or joins
 * with the configured data directory when format_locale_mode is nonzero. */
static void seg003_format_string_to_buf_ptr(uint8_t *dest, const uint8_t *src) {
    const uint8_t *cursor = src;
    if (cursor[0] == '*') {
        ++cursor;
    }
    if (seg003_format_locale_mode == 0) {
        crt_copy_far_string(dest, (uint8_t *)cursor);
    } else {
        build_path_with_trailing_slash((uint8_t *)cursor, seg003_format_directory, dest);
    }
}

uint32_t format_string_to_buffer(uint8_t dest_ptr, uint8_t dest_seg, uint8_t src_ptr, uint8_t src_seg) {
    uint16_t src_off = src_ptr;
    uint16_t dst_off = dest_ptr;
    uint8_t *src = dos_make_far_ptr(src_seg, src_off);
    if (src[0] == '*') {
        ++src_off;
    }
    if (seg003_format_locale_mode == 0) {
        format_copy_string_words(dst_off, dest_seg, src_off, src_seg);
    } else {
        uint8_t *dst = dos_make_far_ptr(dest_seg, dst_off);
        build_path_with_trailing_slash(dos_make_far_ptr(src_seg, src_off), seg003_format_directory, dst);
    }
    return ((uint32_t)dest_seg << 16) | (uint32_t)dst_off;
}

/* 28a. render_formatted_string (0x0A05A)
 * Expands a path/string into an 80-byte local buffer and opens/forwards it
 * with the mode word held in BX. */
int16_t render_formatted_string(uint8_t src_ptr, uint8_t src_seg) {
    uint8_t formatted[80];
    uint8_t *src = dos_make_far_ptr(src_seg, src_ptr);
    seg003_format_string_to_buf_ptr(formatted, src);
    formatted_string_forward_words(formatted, seg003_reg_bx);
    return 0;
}

/* 28b. dispatch_field_07 (0x0A086)
 * Reads signed file handle byte at record[7] and queries filelength. */
void dispatch_field_07(int8_t *record) {
    crt_filelength((uint8_t)(int16_t)record[7]);
}

/* 29. fwd_0B22 (0x0A098) */
int16_t fwd_0B22(uint8_t *filename) {
    return check_file_exists(filename);
}

/* =========================================================================
 * 30..40: Animation timer slots, video buffer swap, INT 08h timer ISR
 * ========================================================================= */

/* 30. init_timer_slots (0x0A0A4)
 * Snapshots the current timer tick into all 8 animation slots, sums total
 * animated palette entries, sets frame-skip mode (3 if > 16 else 0), and
 * stores the animation enable flag. */
int16_t init_timer_slots(uint8_t mode) {
    uint32_t current_tick = get_timer_count_indirect();
    int16_t slot;

    for (slot = 0; slot < 8; ++slot) {
        seg003_timer_slot_timestamps[slot] = current_tick;
    }

    seg003_timer_palette_entry_count = 0;
    for (slot = 0; slot < seg003_num_active_timer_slots; ++slot) {
        seg003_timer_palette_entry_count = (int16_t)(
            seg003_timer_palette_entry_count + (int16_t)seg003_timer_slots[slot].total_frames
        );
        seg003_timer_slots[slot].current_frame = 0;
    }

    seg003_timer_animation_mode = (seg003_timer_palette_entry_count <= 16) ? 0 : 3;
    seg003_timer_animation_enabled = (int16_t)mode;
    return seg003_timer_animation_enabled;
}

/* 31. process_timer_slots (0x0A11A)
 * Advances palette-cycling animation slots based on elapsed ticks and uploads
 * the rotated palette range to VGA hardware whenever any slot advances. */
void process_timer_slots(void) {
    uint32_t current_tick;
    int16_t any_changed = 0;
    int16_t slot;

    if (seg003_timer_animation_enabled == 0) {
        return;
    }

    ++seg003_timer_frame_skip_counter;
    if ((int16_t)seg003_timer_frame_skip_counter < seg003_timer_animation_mode) {
        return;
    }

    if (palette_update_active != 0) {
        return;
    }

    current_tick = get_timer_count_indirect();

    for (slot = 0; slot < seg003_num_active_timer_slots; ++slot) {
        uint32_t due_tick = (uint32_t)seg003_timer_slots[slot].frame_delay +
                            seg003_timer_slot_timestamps[slot];
        if ((int32_t)due_tick > (int32_t)current_tick) {
            continue;
        }

        seg003_timer_slot_timestamps[slot] = current_tick;

        uint16_t total_frames = seg003_timer_slots[slot].total_frames;
        uint16_t palette_start = seg003_timer_slots[slot].palette_start;
        uint16_t current_frame = seg003_timer_slots[slot].current_frame;
        any_changed = 1;

        if (total_frames > 1) {
            uint8_t *palette_base = (seg003_palette_anim_data != 0)
                ? seg003_palette_anim_data
                : dos_make_far_ptr(seg003_palette_anim_segment, seg003_palette_anim_offset);
            uint16_t range_bytes = (uint16_t)(total_frames * 3u);
            uint16_t start_byte = (uint16_t)(palette_start * 3u);
            uint16_t end_byte = (uint16_t)(start_byte + range_bytes);
            uint16_t idx;

            /* Save the final RGB triplet, shift remaining entries up by 3 bytes,
             * and wrap the saved triplet into the start of the slot range. */
            seg003_palette_rotate_scratch[0] = palette_base[end_byte - 3u];
            seg003_palette_rotate_scratch[1] = palette_base[end_byte - 2u];
            seg003_palette_rotate_scratch[2] = palette_base[end_byte - 1u];

            for (idx = (uint16_t)(range_bytes - 3u); idx > 0; --idx) {
                palette_base[start_byte + idx + 2u] = palette_base[start_byte + idx - 1u];
            }

            palette_base[start_byte + 0u] = seg003_palette_rotate_scratch[0];
            palette_base[start_byte + 1u] = seg003_palette_rotate_scratch[1];
            palette_base[start_byte + 2u] = seg003_palette_rotate_scratch[2];

            ++current_frame;
            if (current_frame >= total_frames) {
                current_frame = 0;
            }
        }

        seg003_timer_slots[slot].current_frame = (uint8_t)current_frame;
    }

    if (any_changed != 0) {
        const uint8_t *palette_base = (seg003_palette_anim_data != 0)
            ? seg003_palette_anim_data
            : dos_make_far_ptr(seg003_palette_anim_segment, seg003_palette_anim_offset);
        seg003_set_vga_palette_range_impl(
            seg003_timer_slots[0].palette_start,
            (uint16_t)seg003_timer_palette_entry_count,
            palette_base
        );
    }

    seg003_timer_frame_skip_counter = 0;
}

/* 32. swap_video_buffers (0x0A246)
 * Copies a 96-byte scratch region between VGA offscreen offsets A000:FD50 and
 * A000:FF00 (direction != 0 copies FD50->FF00; direction == 0 copies FF00->FD50). */
int16_t swap_video_buffers(uint8_t direction) {
    if (direction != 0) {
        crt_far_memcpy(seg003_vga_scratch_a, seg003_vga_scratch_b, 96);
    } else {
        crt_far_memcpy(seg003_vga_scratch_b, seg003_vga_scratch_a, 96);
    }
    return 0;
}

/* 33. timer_isr_handler (0x0A292)
 * Custom INT 08h (IRQ 0 / PIT channel 0) handler running at ~609 Hz:
 * increments vsync counter every tick, drives sound every 2nd tick, drives
 * music & game timer every 10th tick, dispatches periodic timer callback,
 * suppresses NumLock, and chains to BIOS INT 08h every 3rd keyboard divider. */
void timer_isr_handler(void) {
    uint32_t vsync_ticks = ((uint32_t)raw_timer_tick_hi << 16) | (uint32_t)raw_timer_tick_lo;
    ++vsync_ticks;
    raw_timer_tick_lo = (uint16_t)vsync_ticks;
    raw_timer_tick_hi = (uint16_t)(vsync_ticks >> 16);

    if ((raw_timer_tick_lo & 1u) != 0) {
        casm_out8(0x20, 0x20);
        return;
    }

    if ((uint8_t)sound_tick_flag != 0) {
        sound_driver_tick();
    }

    --seg003_timer_divider_0376;
    if (seg003_timer_divider_0376 != 0) {
        if (timer_callback_pending == 0) {
            casm_cli();
            casm_out8(0x20, 0x20);
            return;
        }
        timer_callback_pending = 0;
        seg003_timer_divider_0377 = 3;
        seg003_bios_keyboard_flags &= 0xDFu;
        casm_cli();
        seg003_chain_int08_handler(seg003_saved_int08_segment, seg003_saved_int08_offset);
        return;
    }

    seg003_timer_divider_0376 = 5;

    if ((uint8_t)music_tick_flag != 0) {
        int16_t music_status;
        process_music_tick();
        music_status = (int16_t)seg003_reg_ax;
        if (music_status > 0) {
            sound_tick_flag = 0xFFFFu;
        } else if (music_status < 0) {
            sound_tick_flag = 0;
        }
    }

    {
        uint32_t game_ticks = ((uint32_t)timer_tick_hi << 16) | (uint32_t)timer_tick_lo;
        ++game_ticks;
        timer_tick_lo = (uint16_t)game_ticks;
        timer_tick_hi = (uint16_t)(game_ticks >> 16);
    }

    if (seg003_timer_callback_enabled != 0) {
        if (timer_callback_running != 0) {
            ++timer_callback_reentrant_count;
        } else {
            --seg003_timer_divider_0377;
            if (seg003_timer_divider_0377 == 0) {
                timer_callback_pending = -1;
            }
            casm_cli();
            timer_callback_running = 1;
            casm_out8(0x20, 0x20);
            seg003_timer_saved_callback_ss = seg003_timer_saved_interrupt_ss;
            seg003_timer_saved_callback_sp = seg003_timer_saved_interrupt_sp;
            casm_sti();
            if (seg003_timer_callback_fn != 0) {
                seg003_timer_callback_fn();
            }
            casm_cli();
            timer_callback_running = 0;
            return;
        }
    }

    --seg003_timer_divider_0377;
    if (seg003_timer_divider_0377 != 0) {
        casm_cli();
        casm_out8(0x20, 0x20);
        return;
    }

    seg003_timer_divider_0377 = 3;
    seg003_bios_keyboard_flags &= 0xDFu;
    casm_cli();
    seg003_chain_int08_handler(seg003_saved_int08_segment, seg003_saved_int08_offset);
}

/* 34. set_byte_0383 (0x0A3DF) */
void set_byte_0383(int16_t value) {
    raw_byte_0383 = (uint8_t)value;
}

/* 35. install_timer_isr (0x0A3EB)
 * Resets timer counters/dividers, saves the original INT 08h vector, installs
 * timer_isr_handler, reprograms PIT channel 0 to divisor 0x07A8 (~608.8 Hz),
 * and redirects the indirect timer pointer to the game timer. */
int16_t install_timer_isr(void) {
    music_tick_flag = 0;
    sound_tick_flag = 0;
    seg003_timer_divider_0376 = 1;
    seg003_timer_divider_0377 = 1;
    seg003_timer_byte_0378 = 1;
    timer_tick_lo = 0;
    timer_tick_hi = 0;
    raw_timer_tick_lo = 0;
    raw_timer_tick_hi = 0;
    timer_callback_running = 0;

    seg003_dos_get_int_vector(0x08, &seg003_saved_int08_segment, &seg003_saved_int08_offset);
    seg003_dos_set_int_vector(0x08, 0x0A29, 0x0004);

    set_pit_divisor(0x07A8);

    seg003_active_timer_segment = 0x1B5A;
    seg003_active_timer_offset = 0x92E8;
    seg003_timer_install_flag = 0xFFFFu;
    return 0;
}

/* 36. uninstall_timer_isr (0x0A461)
 * Restores the original INT 08h vector, resets PIT to 18.2 Hz (divisor 0),
 * and redirects the indirect timer pointer back to BIOS 0040:006C. */
int16_t uninstall_timer_isr(void) {
    if (seg003_timer_install_flag != 0) {
        seg003_dos_set_int_vector(0x08, seg003_saved_int08_segment, seg003_saved_int08_offset);
        set_pit_divisor(0);
        seg003_active_timer_segment = 0x0040;
        seg003_active_timer_offset = 0x006C;
    }
    seg003_timer_install_flag = 0;
    return 0;
}

/* 37. set_word_92F6 (0x0A499) */
int16_t set_word_92F6(uint8_t value) {
    music_tick_flag = (uint16_t)value;
    sound_tick_flag = 0;
    return 0;
}

/* 38. set_mouse_callback (0x0A4AB)
 * Atomically registers or clears the periodic timer ISR callback far pointer. */
int16_t set_mouse_callback(uint8_t callback_lo, uint8_t callback_hi) {
    uint16_t prior_flags = casm_save_flags();
    casm_cli();

    seg003_timer_callback_offset = (uint16_t)callback_lo;
    seg003_timer_callback_segment = (uint16_t)callback_hi;
    timer_callback_running = 0;
    timer_callback_reentrant_count = 0;
    timer_callback_pending = 0;
    seg003_timer_callback_enabled = (uint16_t)(seg003_timer_callback_offset | seg003_timer_callback_segment);

    casm_restore_flags(prior_flags);
    return (int16_t)seg003_timer_callback_enabled;
}

/* 39. get_timer_stack_ptr (0x0A4DB) */
uint32_t get_timer_stack_ptr(void) {
    return dos_relocated_address(0x1B5A, 0x0384);
}

/* 40. get_byte_0584 (0x0A4E2) */
uint16_t get_byte_0584(void) {
    return (uint16_t)raw_byte_0584;
}

/* =========================================================================
 * 41..43: Descriptor address calc, rectangle clipping, cursor buffer ptr
 * ========================================================================= */

/* 41. calc_array_element_addr (0x0A4E8)
 * Computes seg:off = descriptor[3] : (descriptor[2] + index * descriptor[1] + sub_offset). */
static uint32_t seg003_calc_array_element_addr(
    uint16_t sub_offset,
    int16_t element_index,
    const int16_t *descriptor
) {
    uint16_t offset = (uint16_t)((int32_t)descriptor[1] * (int32_t)element_index);
    offset = (uint16_t)(offset + (uint16_t)descriptor[2] + sub_offset);
    uint16_t segment = (uint16_t)descriptor[3];
    return ((uint32_t)segment << 16) | (uint32_t)offset;
}

int16_t calc_array_element_addr(void) {
    uint32_t addr = seg003_calc_array_element_addr(
        seg003_reg_ax,
        (int16_t)seg003_reg_dx,
        seg003_reg_descriptor
    );
    seg003_reg_ax = (uint16_t)addr;
    seg003_reg_dx = (uint16_t)(addr >> 16);
    return (int16_t)addr;
}

/* 42. clip_rect_to_viewport (0x0A4FC)
 * Clips (*origin_a, *origin_b, *height_out, *width_out) against
 * bounds_input[0..1] (max width, max height). Returns 0 if visible, 1 if clipped. */
int16_t clip_rect_to_viewport(
    int16_t *origin_a,
    int16_t *origin_b,
    int16_t *bounds_input,
    int16_t *width_out,
    int16_t *height_out
) {
    int16_t bottom;
    int16_t right;
    int16_t max_a;
    int16_t max_b;

    if (*origin_a < 0) {
        *height_out = (int16_t)(*height_out + *origin_a);
        *origin_a = 0;
    }
    if (*origin_b < 0) {
        *width_out = (int16_t)(*width_out + *origin_b);
        *origin_b = 0;
    }

    bottom = (int16_t)(*height_out + *origin_a - 1);
    max_a = (int16_t)(bounds_input[1] - 1);
    if (bottom > max_a) {
        bottom = max_a;
    }

    right = (int16_t)(*width_out + *origin_b - 1);
    max_b = (int16_t)(bounds_input[0] - 1);
    if (right > max_b) {
        right = max_b;
    }

    *height_out = (int16_t)(bottom - *origin_a + 1);
    *width_out = (int16_t)(right - *origin_b + 1);

    if (*height_out <= 0 || *width_out <= 0) {
        return 1;
    }
    return 0;
}

/* 43. get_cursor_buf_ptr (0x0A586) */
uint32_t get_cursor_buf_ptr(void) {
    return dos_relocated_address(0x1B5A, 0x05CC);
}

/* =========================================================================
 * 44..66: Mouse driver (INT 33h), software cursor sprite engine, input poll
 * ========================================================================= */

/* 44. show_mouse_cursor (0x0A58D) */
int16_t show_mouse_cursor(void) {
    if (turn_processing != 0) {
        uint8_t visibility = mouse_capture_busy[0];
        if (visibility != 0) {
            ++visibility;
            if (visibility == 0) {
                show_cursor_sprite();
            }
            mouse_capture_busy[0] = visibility;
        }
    } else if (seg003_mouse_present_word != 0) {
        dos_int_ax(0x33, 0x0001);
        if (mouse_capture_busy[0] != 0) {
            ++mouse_capture_busy[0];
        }
    }
    return 0;
}

/* 45. hide_mouse_cursor (0x0A5D4) */
int16_t hide_mouse_cursor(void) {
    if (turn_processing != 0) {
        uint8_t prev = mouse_capture_busy[0];
        mouse_capture_busy[0] = (uint8_t)(prev - 1u);
        if (prev == 0) {
            hide_cursor_sprite();
        }
    } else if (seg003_mouse_present_word != 0) {
        dos_int_ax(0x33, 0x0002);
        --mouse_capture_busy[0];
    }
    return 0;
}

/* 46. init_mouse_driver (0x0A60C)
 * Configures video mode, probes INT 33h mouse driver presence/sensitivity,
 * sets coordinate shift factors, and installs custom VGA cursor hooks. */
int16_t init_mouse_driver(uint8_t use_mouse, uint8_t video_mode) {
    int16_t detected = 0;
    uint16_t int33_seg = 0;
    uint16_t int33_off = 0;

    set_video_mode(video_mode, 0);

    seg003_cursor_surface.height = 16;
    seg003_cursor_surface.stride = 16;
    seg003_cursor_surface.data_offset = 0x06D4;
    seg003_cursor_surface.data_segment = 0x1B5A;
    seg003_mouse_video_mode_word = (uint16_t)video_mode;

    seg003_mouse_present_word = 0;
    turn_processing = 0;

    seg003_dos_get_int_vector(0x33, &int33_seg, &int33_off);
    if ((int33_seg | int33_off) != 0) {
        const uint8_t *handler_code = dos_make_far_ptr(int33_seg, int33_off);
        if (handler_code[0] != 0xCFu) {
            if (dos_int_ax(0x33, 0x0000) == 0xFFFFu) {
                uint16_t tries;
                dos_int86_ax(0x33, 0x000F, 0, 8, 24);
                for (tries = 0xFFFFu; tries > 0; --tries) {
                    uint16_t buttons = 0;
                    uint16_t mx = 0;
                    uint16_t my = 0;
                    seg003_mouse_query_driver(&buttons, &mx, &my);
                    if (buttons == 0) {
                        break;
                    }
                }
                detected = -1;
            }
        }
    }

    if (use_mouse == 0) {
        return (int16_t)seg003_mouse_present_word;
    }

    seg003_mouse_present_word = (uint16_t)detected;
    mouse_capture_busy[0] = 0xFFu;
    mouse_deferred_mode = 0;
    scaled_cursor_x = 160;
    scaled_cursor_y = 100;
    cursor_button_mask = 0;
    seg003_mouse_init_byte_05ab = 1;
    seg003_mouse_coord_x_shift = 0;
    seg003_mouse_coord_y_shift = 0;

    if (seg003_mouse_video_mode_word == 0x13u) {
        turn_processing = -1;
        if (seg003_cursor_custom_disabled == 0) {
            seg003_mouse_coord_x_shift = 1;
        }
        cursor_hide_entry_offset = 0x043A;
        cursor_show_entry_offset = 0x04CC;
        cursor_save_entry_offset = 0x0682;
        cursor_restore_entry_offset = 0x070F;
        cursor_update_entry_offset = 0x03FA;
    } else {
        turn_processing = 0;
        if (seg003_mouse_video_mode_word == 4u) {
            seg003_mouse_coord_x_shift = 1;
            return (int16_t)seg003_mouse_present_word;
        }
        if (seg003_mouse_video_mode_word <= 3u || seg003_mouse_video_mode_word == 7u) {
            seg003_mouse_coord_x_shift = 3;
            seg003_mouse_coord_y_shift = 3;
        }
    }

    if (detected != 0 && turn_processing != 0) {
        dos_int86_ax(0x33, 0x0014, 0, 1, 0x0207);
    }

    return (int16_t)seg003_mouse_present_word;
}

/* 47. set_color_nibbles (0x0A759)
 * Stores cursor hotspot/nibble offsets (masked to 0..15) in DS:0x0590/0x0592. */
void set_color_nibbles(uint8_t first, uint8_t second) {
    cursor_nibble_0590 = (uint16_t)(first & 0x0Fu);
    cursor_nibble_0592 = (uint16_t)(second & 0x0Fu);
}

/* 48. wait_timer_tick (0x0A772)
 * Waits until the BIOS 18.2 Hz tick counter at 0040:006C changes. */
void wait_timer_tick(void) {
    uint16_t initial_tick = (uint16_t)seg003_bios_tick_counter;
    while ((uint16_t)seg003_bios_tick_counter == initial_tick) {
        /* wait for next BIOS tick */
    }
}

/* 49. mouse_event_handler (0x0A787) and secondary entry (0x0A7EC)
 * Re-entrancy-guarded mouse motion callback. In deferred mode, latches raw
 * coordinates; otherwise scales X and updates or redraws the software cursor. */
static void seg003_mouse_event_dispatch(uint16_t raw_x, uint16_t raw_y, int16_t force_redraw) {
    uint16_t scaled_x;

    if (seg003_mouse_event_lock != 0) {
        return;
    }
    seg003_mouse_event_lock = 1;

    if (force_redraw == 0 && mouse_deferred_mode != 0) {
        mouse_deferred_dirty = 0xFFu;
        seg003_mouse_deferred_raw_x = raw_x;
        seg003_mouse_deferred_raw_y = raw_y;
        seg003_mouse_event_lock = 0;
        return;
    }

    scaled_x = (uint16_t)(raw_x >> seg003_mouse_coord_x_shift);

    if (force_redraw != 0 || mouse_capture_busy[0] == 0) {
        hide_cursor_sprite();
        scaled_cursor_x = scaled_x;
        scaled_cursor_y = raw_y;
        show_cursor_sprite();
    } else if (mouse_capture_busy[0] != 0x80u) {
        scaled_cursor_x = scaled_x;
        scaled_cursor_y = raw_y;
    }

    seg003_mouse_event_lock = 0;
}

int16_t mouse_event_handler(void) {
    seg003_mouse_event_dispatch(seg003_reg_cx, seg003_reg_dx, 0);
    return 0;
}

/* 50. enable_mouse_capture (0x0A84E) */
int16_t enable_mouse_capture(void) {
    if (turn_processing != 0) {
        mouse_deferred_dirty = 0;
        mouse_deferred_mode = 0xFFu;
    }
    return 0;
}

/* 51. get_mouse_state (0x0A860)
 * Exits deferred cursor capture mode and flushes any pending motion update. */
int16_t get_mouse_state(void) {
    if (turn_processing == 0) {
        return 0;
    }

    uint8_t previous_guard = casm_atomic_xchg8(&mouse_capture_busy[0], 0x80u);
    uint16_t deferred_x = seg003_mouse_deferred_raw_x;
    uint16_t deferred_y = seg003_mouse_deferred_raw_y;
    mouse_deferred_mode = 0;

    if (mouse_deferred_dirty != 0 && previous_guard == 0) {
        seg003_mouse_event_dispatch(deferred_x, deferred_y, 1);
    }

    mouse_capture_busy[0] = previous_guard;
    return 0;
}

/* 52. set_cursor_position (0x0A88F)
 * Moves the mouse/software cursor to (x_pos, y_pos) and refreshes display. */
void set_cursor_position(int16_t x_pos, int16_t y_pos) {
    uint16_t raw_x = (uint16_t)((uint16_t)x_pos << 1);
    uint16_t raw_y = (uint16_t)y_pos;

    if (turn_processing == 0) {
        hide_mouse_cursor();
    } else {
        enable_mouse_capture();
    }

    scaled_cursor_x = (uint16_t)x_pos;
    scaled_cursor_y = raw_y;

    if (seg003_mouse_present_word != 0) {
        dos_int86_ax(0x33, 0x0004, 0, raw_x, raw_y);
        if (turn_processing != 0) {
            casm_cli();
            seg003_mouse_event_dispatch(raw_x, raw_y, 0);
            casm_sti();
            get_mouse_state();
            return;
        }
    }

    show_mouse_cursor();
}

/* 53. scale_cursor_position (0x0A8EB)
 * Applies the active video mode's X/Y shift factors to raw driver coordinates. */
void scale_cursor_position(uint16_t *x, uint16_t *y) {
    *x = (uint16_t)(*x >> seg003_mouse_coord_x_shift);
    *y = (uint16_t)(*y >> seg003_mouse_coord_y_shift);
    if (turn_processing == 0) {
        scaled_cursor_x = *x;
        scaled_cursor_y = *y;
    }
}

/* 54. get_cursor_position (0x0A90B)
 * Reads current cursor coordinates into *out_x and *out_y and returns the button
 * bitmask OR'd with cursor_button_mask. */
int16_t get_cursor_position(int16_t *out_x, int16_t *out_y) {
    uint16_t buttons = 0;
    uint16_t cur_x = 0;
    uint16_t cur_y = 0;
    uint16_t saved_x = 0;
    uint16_t saved_y = 0;

    if (turn_processing != 0) {
        saved_x = scaled_cursor_x;
        saved_y = scaled_cursor_y;
        cur_x = saved_x;
        cur_y = saved_y;
    }

    if (seg003_mouse_present_word != 0) {
        seg003_mouse_query_driver(&buttons, &cur_x, &cur_y);
        scale_cursor_position(&cur_x, &cur_y);
    }

    if (turn_processing != 0) {
        cur_x = saved_x;
        cur_y = saved_y;
    }

    *out_x = (int16_t)cur_x;
    *out_y = (int16_t)cur_y;
    return (int16_t)(buttons | (uint16_t)cursor_button_mask);
}

/* 55. poll_mouse_button (0x0A94E) */
int16_t poll_mouse_button(void) {
    if (turn_processing != 0 && mouse_capture_busy[0] == 0) {
        enable_mouse_capture();
    }
    return 0;
}

/* 56. update_cursor_sprite (0x0A962)
 * Re-applies the cursor mask onto the saved background, blits the updated
 * cursor sprite to VGA memory, and flushes deferred mouse state. */
int16_t update_cursor_sprite(void) {
    if (turn_processing == 0 || mouse_capture_busy[0] != 0) {
        return 0;
    }

    apply_cursor_mask();

    uint8_t *dst = dos_make_far_ptr(seg003_cursor_saved_segment, seg003_cursor_saved_offset);
    const uint8_t *src = dos_make_far_ptr(
        seg003_cursor_saved_segment,
        (uint16_t)(0xFB00u + seg003_cursor_sprite_offset)
    );
    copy_sprite_block(
        dst,
        src,
        (uint8_t)seg003_cursor_visible_width,
        (uint8_t)seg003_cursor_visible_height,
        16,
        320
    );

    get_mouse_state();
    return 0;
}

/* 57. hide_cursor_sprite (0x0A9AD)
 * Restores the background rectangle saved under the software cursor. */
void hide_cursor_sprite(void) {
    uint8_t *dst = dos_make_far_ptr(seg003_cursor_saved_segment, seg003_cursor_saved_offset);
    const uint8_t *src = dos_make_far_ptr(
        seg003_cursor_saved_segment,
        (uint16_t)(0xFA00u + seg003_cursor_sprite_offset)
    );
    copy_sprite_block(
        dst,
        src,
        (uint8_t)seg003_cursor_visible_width,
        (uint8_t)seg003_cursor_visible_height,
        16,
        320
    );
}

/* 58. show_cursor_sprite (0x0A9D6)
 * Clips the 16x16 cursor sprite against the 320x200 screen, saves the covered
 * background to VRAM offset 0xFA00, composites the cursor mask into 0xFB00,
 * and blits the visible region to the VGA framebuffer. */
void show_cursor_sprite(void) {
    int16_t x = (int16_t)scaled_cursor_x - (int16_t)cursor_nibble_0590;
    int16_t y = (int16_t)scaled_cursor_y - (int16_t)cursor_nibble_0592;
    uint16_t skip_x = 0;
    uint16_t skip_y = 0;
    uint16_t vis_h;
    uint16_t vis_w;
    uint16_t saved_col = 0;

    if (x < 0) {
        skip_x = (uint16_t)(-x);
        x = 0;
    }
    seg003_cursor_skip_x = (int16_t)skip_x;
    seg003_cursor_visible_x = x;

    if (y < 0) {
        skip_y = (uint16_t)(-y);
        y = 0;
    }
    seg003_cursor_skip_y = (int16_t)skip_y;
    seg003_cursor_visible_y = y;

    vis_h = (y <= 184) ? 16u : (uint16_t)(200 - y);
    vis_h = (uint16_t)(vis_h - skip_y);
    seg003_cursor_visible_height = vis_h;

    vis_w = (x <= 304) ? 16u : (uint16_t)(320 - x);
    vis_w = (uint16_t)(vis_w - skip_x);
    seg003_cursor_visible_width = vis_w;

    seg003_vga_calc_pixel_addr(
        (uint16_t)x,
        (uint16_t)y,
        &seg003_cursor_saved_segment,
        &seg003_cursor_saved_offset,
        &saved_col
    );
    seg003_cursor_saved_x = (uint16_t)x;

    seg003_cursor_sprite_offset = (uint16_t)(skip_y * 16u + skip_x);

    {
        uint8_t *vram_bg = dos_make_far_ptr(
            seg003_cursor_saved_segment,
            (uint16_t)(0xFA00u + seg003_cursor_sprite_offset)
        );
        const uint8_t *vram_screen = dos_make_far_ptr(
            seg003_cursor_saved_segment,
            seg003_cursor_saved_offset
        );
        copy_sprite_block(vram_bg, vram_screen, (uint8_t)vis_w, (uint8_t)vis_h, 320, 16);
    }

    apply_cursor_mask();

    {
        uint8_t *vram_screen = dos_make_far_ptr(
            seg003_cursor_saved_segment,
            seg003_cursor_saved_offset
        );
        const uint8_t *vram_cursor = dos_make_far_ptr(
            seg003_cursor_saved_segment,
            (uint16_t)(0xFB00u + seg003_cursor_sprite_offset)
        );
        copy_sprite_block(vram_screen, vram_cursor, (uint8_t)vis_w, (uint8_t)vis_h, 16, 320);
    }
}

/* 59. copy_sprite_block (0x0AA98)
 * Copies a `width` x `height` pixel block with independent source and
 * destination scanline strides. */
void copy_sprite_block(
    uint8_t *dst,
    const uint8_t *src,
    uint8_t width,
    uint8_t height,
    uint16_t src_stride,
    uint16_t dst_stride
) {
    uint8_t row;
    for (row = 0; row < height; ++row) {
        casm_memcpy_bytes(dst, src, width);
        src += src_stride;
        dst += dst_stride;
    }
}

/* 60. apply_cursor_mask (0x0AAAD)
 * Composites the 16x16 cursor shape (DS:0x06D4; 0xFF = transparent) over the
 * saved background at VRAM 0xFA00 into the composited cursor buffer at 0xFB00. */
void apply_cursor_mask(void) {
    const uint8_t *bg = dos_make_far_ptr(seg003_cursor_saved_segment, 0xFA00u);
    uint8_t *composited = dos_make_far_ptr(seg003_cursor_saved_segment, 0xFB00u);
    uint16_t i;

    for (i = 0; i < 256u; ++i) {
        uint8_t pixel = seg003_cursor_shape_mask[i];
        if (pixel == 0xFFu) {
            pixel = bg[i];
        }
        composited[i] = pixel;
    }
}

/* 61. set_far_ptr_05AE (0x0AACF) */
static void seg003_set_far_ptr_05AE_16(uint16_t far_ptr_lo, uint16_t far_ptr_hi, uint16_t stride) {
    seg003_cursor_save_buffer_offset = far_ptr_lo;
    seg003_cursor_save_buffer_segment = far_ptr_hi;
    seg003_cursor_scanline_stride = stride;
}

int16_t set_far_ptr_05AE(uint8_t far_ptr_lo, uint8_t far_ptr_hi, uint8_t extra) {
    seg003_set_far_ptr_05AE_16((uint16_t)far_ptr_lo, (uint16_t)far_ptr_hi, (uint16_t)extra);
    return 0;
}

/* 62. set_draw_rect (0x0AAE8) */
static void seg003_set_draw_rect_16(int16_t left, int16_t top, int16_t right, int16_t bottom) {
    uint16_t unused_seg = 0;
    draw_rect_left = left;
    draw_rect_top = top;
    draw_rect_right = right;
    draw_rect_bottom = bottom;
    seg003_vga_calc_pixel_addr(
        (uint16_t)left,
        (uint16_t)top,
        &unused_seg,
        &seg003_draw_rect_video_offset,
        &seg003_draw_rect_video_column
    );
}

int16_t set_draw_rect(uint8_t left, uint8_t top, uint8_t right, uint8_t bottom) {
    seg003_set_draw_rect_16((int16_t)left, (int16_t)top, (int16_t)right, (int16_t)bottom);
    return 0;
}

/* 63. set_draw_origin (0x0AB19) */
static void seg003_set_draw_origin_16(int16_t x, int16_t y) {
    uint16_t linear = (uint16_t)((uint16_t)y * seg003_cursor_scanline_stride + (uint16_t)x);
    draw_origin_x = x;
    draw_origin_y = y;
    seg003_draw_origin_linear_offset = linear;
    seg003_cursor_buffer_start = (uint16_t)(linear + seg003_cursor_save_buffer_offset);
}

int16_t set_draw_origin(uint8_t x, uint8_t y) {
    seg003_set_draw_origin_16((int16_t)x, (int16_t)y);
    return 0;
}

/* 64a. save_cursor_background (0x0AB3E)
 * Clips the software cursor against draw_rect_*, saves the offscreen pixels
 * under the cursor into VRAM 0xFA00, composites the cursor mask, and draws the
 * cursor into the offscreen buffer. Returns -1 if drawn, 0 if clipped/hidden. */
int16_t save_cursor_background(void) {
    int16_t sprite_width;
    int16_t sprite_height;
    int16_t horiz_pos;
    int16_t right_edge;
    int16_t vert_pos;
    int16_t bottom_edge;
    int16_t screen_clip_x;
    int16_t screen_clip_y;
    int16_t sprite_clip_x;
    int16_t sprite_clip_y;
    uint8_t visible_width;
    uint8_t visible_height;
    uint16_t screen_off;
    uint16_t sprite_off;

    if (turn_processing == 0 || mouse_capture_busy[0] != 0) {
        return 0;
    }

    sprite_width = (int16_t)(16 - seg003_cursor_skip_x);
    sprite_height = (int16_t)(16 - seg003_cursor_skip_y);

    horiz_pos = seg003_cursor_visible_x;
    if (horiz_pos > draw_rect_right) {
        return 0;
    }
    right_edge = (int16_t)(horiz_pos + sprite_width - 1);
    if (right_edge < draw_rect_left) {
        return 0;
    }

    vert_pos = seg003_cursor_visible_y;
    if (vert_pos > draw_rect_bottom) {
        return 0;
    }
    bottom_edge = (int16_t)(vert_pos + sprite_height - 1);
    if (bottom_edge < draw_rect_top) {
        return 0;
    }

    /* Clip vertically against draw_rect_top..draw_rect_bottom. */
    vert_pos = (int16_t)(vert_pos - draw_rect_top);
    if (vert_pos < 0) {
        sprite_clip_y = (int16_t)(-vert_pos);
        visible_height = (uint8_t)(vert_pos + sprite_height);
        screen_clip_y = 0;
    } else {
        screen_clip_y = vert_pos;
        sprite_clip_y = 0;
        bottom_edge = (int16_t)(bottom_edge - draw_rect_bottom);
        if (bottom_edge > 0) {
            visible_height = (uint8_t)(sprite_height - bottom_edge);
        } else {
            visible_height = (uint8_t)sprite_height;
        }
    }

    /* Clip horizontally against draw_rect_left..draw_rect_right. */
    horiz_pos = (int16_t)(horiz_pos - draw_rect_left);
    if (horiz_pos < 0) {
        sprite_clip_x = (int16_t)(-horiz_pos);
        visible_width = (uint8_t)(horiz_pos + sprite_width);
        screen_clip_x = 0;
    } else {
        screen_clip_x = horiz_pos;
        sprite_clip_x = 0;
        right_edge = (int16_t)(right_edge - draw_rect_right);
        if (right_edge > 0) {
            visible_width = (uint8_t)(sprite_width - right_edge);
        } else {
            visible_width = (uint8_t)sprite_width;
        }
    }

    screen_off = (uint16_t)(
        (uint16_t)screen_clip_y * seg003_cursor_scanline_stride +
        (uint16_t)screen_clip_x +
        seg003_cursor_buffer_start
    );
    sprite_off = (uint16_t)(
        0xFA00u + seg003_cursor_sprite_offset +
        (uint16_t)sprite_clip_y * 16u +
        (uint16_t)sprite_clip_x
    );

    {
        uint8_t *vram_bg = dos_make_far_ptr(seg003_cursor_saved_segment, sprite_off);
        const uint8_t *offscreen_src = dos_make_far_ptr(seg003_cursor_save_buffer_segment, screen_off);
        copy_sprite_block(
            vram_bg,
            offscreen_src,
            visible_width,
            visible_height,
            seg003_cursor_scanline_stride,
            16
        );
    }

    apply_cursor_mask();

    seg003_cursor_saved_dimensions = (uint16_t)(((uint16_t)visible_height << 8) | (uint16_t)visible_width);
    seg003_cursor_saved_screen_offset = sprite_off;
    seg003_cursor_saved_sprite_offset = screen_off;

    {
        uint8_t *offscreen_dst = dos_make_far_ptr(seg003_cursor_save_buffer_segment, screen_off);
        const uint8_t *vram_cursor = dos_make_far_ptr(
            seg003_cursor_saved_segment,
            (uint16_t)(sprite_off + 256u)
        );
        copy_sprite_block(
            offscreen_dst,
            vram_cursor,
            visible_width,
            visible_height,
            16,
            seg003_cursor_scanline_stride
        );
    }

    return -1;
}

/* 64b. restore_cursor_background (0x0AC7D) */
void restore_cursor_background(void) {
    uint8_t visible_width = (uint8_t)(seg003_cursor_saved_dimensions & 0xFFu);
    uint8_t visible_height = (uint8_t)(seg003_cursor_saved_dimensions >> 8);
    uint8_t *offscreen_dst = dos_make_far_ptr(
        seg003_cursor_save_buffer_segment,
        seg003_cursor_saved_sprite_offset
    );
    const uint8_t *vram_bg = dos_make_far_ptr(
        seg003_cursor_saved_segment,
        seg003_cursor_saved_screen_offset
    );

    copy_sprite_block(
        offscreen_dst,
        vram_bg,
        visible_width,
        visible_height,
        16,
        seg003_cursor_scanline_stride
    );
}

/* 64c. disable_custom_cursor (0x0ACAE) */
void disable_custom_cursor(void) {
    seg003_cursor_custom_disabled = -1;
}

/* 64d. check_rect_contains_cursor (0x0ACB5) */
int16_t check_rect_contains_cursor(int16_t left, int16_t top, int16_t right, int16_t bottom) {
    if (left > mouse_x || right < mouse_x || top > mouse_y || bottom < mouse_y) {
        return 0;
    }
    return 1;
}

/* 64e. reset_input_tracking (0x0ACE0) */
void reset_input_tracking(void) {
    int16_t buttons;
    prev_mouse_x = -1;
    prev_mouse_y = -1;
    buttons = get_cursor_position(&mouse_x, &mouse_y);
    mouse_button_state = buttons;
    mouse_previous_buttons = buttons;
    mouse_pressed_latch = 0;
    mouse_new_press = 0;
}

/* 65. poll_mouse_input_state (0x0AD06)
 * Samples mouse coordinates and button state, then publishes press/release
 * transitions and change flags for UI handlers. */
void poll_mouse_input_state(void) {
    int16_t buttons;
    int16_t new_press;

    prev_mouse_x = mouse_x;
    prev_mouse_y = mouse_y;
    mouse_button_state = get_cursor_position(&mouse_x, &mouse_y);
    mouse_sample_tick = get_timer_count_indirect();
    buttons = mouse_button_state;

    if (mouse_pressed_latch != 0 && buttons == 0) {
        mouse_click_event = 1;
    } else {
        mouse_click_event = 0;
    }

    if (buttons != 0 && mouse_previous_buttons == 0) {
        new_press = 1;
    } else {
        new_press = 0;
    }

    mouse_previous_buttons = buttons;
    if (buttons == 0) {
        mouse_pressed_latch = 0;
    }

    if (prev_mouse_x != mouse_x ||
        prev_mouse_y != mouse_y ||
        new_press != 0 ||
        mouse_click_event != new_press) {
        mouse_input_changed = 1;
    } else {
        mouse_input_changed = 0;
    }

    mouse_new_press = new_press;
    if (new_press != 0) {
        mouse_pressed_latch = 1;
        mouse_button_selector = (((uint8_t)buttons & 1u) < 1u) ? 1 : 0;
    }

    if (buttons != 0 || mouse_click_event != buttons) {
        mouse_any_event = 1;
    } else {
        mouse_any_event = 0;
    }
}

/* 66. wait_for_mouse_release (0x0ADCA) */
void wait_for_mouse_release(uint16_t button_state) {
    if (button_state != 0) {
        while (get_timer_count_indirect() == mouse_sample_tick) {
            /* spin until timer advances past last sample tick */
        }
    }
}

/* =========================================================================
 * 67..70: Full VGA palette upload, stack watermarks, BIOS keyboard & scancodes
 * ========================================================================= */

/* 67a. upload_vga_palette (0x0ADE4)
 * Uploads all 256 VGA palette RGB triplets (768 bytes) synced to vertical
 * retrace via ports 0x3C8/0x3C9/0x3DA. */
static void seg003_upload_vga_palette_ptr(const uint8_t *palette) {
    uint16_t chunk_limit = 768u;
    uint16_t remaining = 768u;
    uint16_t offset = 0;

    palette_update_active = 1;
    (void)seg003_vga_palette_burst_limit;

    casm_out8(0x03C8, 0);

    while (remaining > 0) {
        uint16_t burst = (remaining <= chunk_limit) ? remaining : chunk_limit;
        uint16_t i;

        while ((casm_in8(0x03DA) & 0x08u) != 0) {}
        while ((casm_in8(0x03DA) & 0x08u) == 0) {}

        casm_cli();
        for (i = 0; i < burst; ++i) {
            casm_out8(0x03C9, palette[offset + i]);
        }
        casm_sti();

        offset = (uint16_t)(offset + burst);
        remaining = (uint16_t)(remaining - burst);
    }

    palette_update_active = 0;
}

int16_t upload_vga_palette(uint8_t palette_ptr_lo, uint8_t palette_ptr_hi) {
    const uint8_t *palette = dos_make_far_ptr((uint16_t)palette_ptr_hi, (uint16_t)palette_ptr_lo);
    seg003_upload_vga_palette_ptr(palette);
    return 0;
}

/* 67b. get_stack_free_bytes (0x0AE36)
 * Measures free bytes between stack bottom (DS:0x27E6) and current stack frame
 * and zeroes the free stack region for later high-water-mark measurement. */
uint16_t get_stack_free_bytes(void) {
    uint8_t stack_probe = 0;
    if (seg003_stack_bottom_ptr == 0 || &stack_probe <= seg003_stack_bottom_ptr) {
        return 0;
    }
    ptrdiff_t span = &stack_probe - seg003_stack_bottom_ptr;
    uint16_t free_bytes = (span > 0xFFFF) ? 0xFFFFu : (uint16_t)span;
    casm_memset_bytes(seg003_stack_bottom_ptr, 0, free_bytes);
    return free_bytes;
}

/* 67c. count_stack_dirty_bytes (0x0AE51)
 * Scans upward from stack bottom (DS:0x27E6) to find the first non-zero byte
 * and returns the number of untouched leading zero bytes. */
uint16_t count_stack_dirty_bytes(void) {
    uint8_t stack_probe = 0;
    if (seg003_stack_bottom_ptr == 0 || &stack_probe <= seg003_stack_bottom_ptr) {
        return 0;
    }
    ptrdiff_t span = &stack_probe - seg003_stack_bottom_ptr;
    uint16_t total = (span > 0xFFFF) ? 0xFFFFu : (uint16_t)span;
    uint16_t idx;
    for (idx = 0; idx < total; ++idx) {
        if (seg003_stack_bottom_ptr[idx] != 0) {
            return idx;
        }
    }
    return total;
}

/* 67d. check_keyboard_ready (0x0AE71) */
int16_t check_keyboard_ready(void) {
    return (seg003_bios_key_ready() != 0) ? 1 : 0;
}

/* 68. read_key (0x0AE86)
 * Reads a keystroke via BIOS INT 16h AH=00h. Returns 0x0000|ASCII for normal
 * keys or 0x0100|scancode for extended keys (AL == 0). */
int16_t read_key(void) {
    uint16_t key_word = seg003_bios_read_key();
    uint8_t ascii = (uint8_t)(key_word & 0xFFu);
    uint8_t scan = (uint8_t)(key_word >> 8);
    if (ascii != 0) {
        return (int16_t)ascii;
    }
    return (int16_t)(0x0100u | (uint16_t)scan);
}

/* 69. flush_keyboard_buffer (0x0AE9C) */
int16_t flush_keyboard_buffer(void) {
    while (keyboard_buffer_has_key() != 0) {
        read_key();
    }
    return 0;
}

/* 70. translate_scancode_to_ascii (0x0AEAC)
 * Maps extended Alt+letter scancodes (0x110..0x132) to uppercase ASCII letters
 * and uppercases lowercase ASCII ('a'..'z'); other codes pass through unchanged. */
static int16_t seg003_translate_scancode_i16(int16_t scancode) {
    switch (scancode) {
        case 0x110: return 'Q';
        case 0x111: return 'W';
        case 0x112: return 'E';
        case 0x113: return 'R';
        case 0x114: return 'T';
        case 0x115: return 'Y';
        case 0x116: return 'U';
        case 0x117: return 'I';
        case 0x118: return 'O';
        case 0x119: return 'P';
        case 0x11E: return 'A';
        case 0x11F: return 'S';
        case 0x120: return 'D';
        case 0x121: return 'F';
        case 0x122: return 'G';
        case 0x123: return 'H';
        case 0x124: return 'J';
        case 0x125: return 'K';
        case 0x126: return 'L';
        case 0x12C: return 'Z';
        case 0x12D: return 'X';
        case 0x12E: return 'C';
        case 0x12F: return 'V';
        case 0x130: return 'B';
        case 0x131: return 'N';
        case 0x132: return 'M';
        default:
            if (scancode >= 'a' && scancode <= 'z') {
                return (int16_t)(scancode - 32);
            }
            return scancode;
    }
}

int16_t translate_scancode_to_ascii(uint8_t scancode) {
    return seg003_translate_scancode_i16((int16_t)scancode);
}

/* =========================================================================
 * 71..81: String newline helpers, buffered/direct file I/O, path manipulation
 * ========================================================================= */

/* 71. find_and_truncate_at_newline (0x0AFBE) */
uint8_t *find_and_truncate_at_newline(uint8_t *text) {
    uint8_t *match = crt_far_strrchr(text, '\n');
    if (match != 0) {
        match[0] = 0;
    }
    return match;
}

/* 72. append_newline_to_string (0x0AFEC) */
void append_newline_to_string(uint8_t *text) {
    uint16_t len = crt_far_strlen_and_helpers(text);
    text[len] = '\n';
    text[len + 1u] = 0;
}

/* 73a. write_to_file_handle (0x0B01E)
 * Reads `item_count * count` bytes from `stream` into the far buffer
 * (`buf_seg:buf_off`), using either direct chunked DOS reads (<= 0xF000 bytes)
 * or 256-byte buffered `crt_fread` staging depending on DS:0x2624.
 * Returns 1 if the full item_count matched transferred bytes, else
 * `transferred / item_count`. */
int32_t write_to_file_handle(
    struct CrtStream *stream,
    uint16_t item_count_hi,
    uint16_t item_count_lo,
    uint16_t count_lo,
    uint16_t count_hi,
    uint16_t buf_off,
    uint16_t buf_seg
) {
    uint32_t item_size = ((uint32_t)item_count_hi << 16) | (uint32_t)item_count_lo;
    uint32_t total_requested;
    uint32_t progressed = 0;
    uint32_t transferred = 0;
    uint8_t transfer_buffer[256];
    uint16_t cur_off = buf_off;
    uint16_t cur_seg = buf_seg;

    if (item_size == 0) {
        return 0;
    }

    if (count_lo == 1 && count_hi == 0) {
        total_requested = item_size;
    } else {
        total_requested = crt_lmul(count_lo, count_hi, item_count_lo, item_count_hi);
    }

    if (seg003_crt_transfer_mode_word == 0) {
        /* Direct mode: first drain any bytes already buffered in `stream`. */
        if ((int16_t)stream->remaining > 0) {
            uint16_t chunk = stream->remaining;
            if ((int32_t)(int16_t)chunk > (int32_t)total_requested) {
                chunk = (uint16_t)total_requested;
            }
            crt_far_memcpy(dos_make_far_ptr(cur_seg, cur_off), stream->current, chunk);
            stream->current += chunk;
            stream->remaining = (uint16_t)(stream->remaining - chunk);
            transferred = chunk;
            progressed = chunk;
            {
                uint32_t next_off = (uint32_t)cur_off + (uint32_t)chunk;
                cur_off = (uint16_t)next_off;
                cur_seg = (uint16_t)(cur_seg + ((uint16_t)(next_off >> 16) << 12));
            }
        }

        if (stream->remaining == 0 && (stream->flags & 4u) == 0) {
            crt_fopen_mode(stream, 0);
        }

        while ((int32_t)progressed < (int32_t)total_requested) {
            int32_t remaining = (int32_t)(total_requested - transferred);
            uint16_t chunk = (remaining > (int32_t)0xF000u) ? 0xF000u : (uint16_t)remaining;
            uint16_t actual_chunk = 0;
            int16_t status = seg003_dos_rawread(
                (int16_t)(int8_t)stream->handle,
                dos_make_far_ptr(cur_seg, cur_off),
                chunk,
                &actual_chunk
            );
            if (status != 0) {
                break;
            }
            transferred += (uint32_t)actual_chunk;
            {
                uint32_t next_off = (uint32_t)cur_off + (uint32_t)actual_chunk;
                cur_off = (uint16_t)next_off;
                cur_seg = (uint16_t)(cur_seg + ((uint16_t)(next_off >> 16) << 12));
            }
            progressed += (uint32_t)chunk;
        }
    } else if ((int32_t)total_requested > 0) {
        /* Buffered CRT stream mode: stage in 256-byte stack chunks. */
        while ((int32_t)progressed < (int32_t)total_requested) {
            int32_t remaining = (int32_t)(total_requested - transferred);
            uint16_t chunk = (remaining > 256) ? 256u : (uint16_t)remaining;
            if (crt_fread(transfer_buffer, chunk, 1, stream) == 0) {
                break;
            }
            crt_far_memcpy(dos_make_far_ptr(cur_seg, cur_off), transfer_buffer, chunk);
            transferred += (uint32_t)chunk;
            {
                uint32_t next_off = (uint32_t)cur_off + (uint32_t)chunk;
                cur_off = (uint16_t)next_off;
                cur_seg = (uint16_t)(cur_seg + ((uint16_t)(next_off >> 16) << 12));
            }
            progressed += (uint32_t)chunk;
        }
    }

    if (transferred == item_size) {
        return 1;
    }
    return crt_signed_long_divide_words(
        (uint16_t)transferred,
        (uint16_t)(transferred >> 16),
        item_count_lo,
        item_count_hi
    );
}

/* 73b. seg003_int24_critical_error_handler (0x0B22C)
 * Custom DOS INT 24h critical-error handler: fails device-not-ready errors
 * (code 2 with fail-allowed bit 0x08 set) silently with AL=3, otherwise chains
 * to the saved INT 24h handler. */
uint8_t seg003_int24_critical_error_handler(uint8_t error_flags, uint8_t device_error_code) {
    if (device_error_code == 2u && (error_flags & 0x08u) != 0) {
        return 3u;
    }
    seg003_chain_int24_handler(seg003_saved_int24_segment, seg003_saved_int24_offset);
    return 0;
}

/* 74a. check_file_exists (0x0B242)
 * Expands `filename_ptr`, temporarily hooks INT 24h to suppress DOS media
 * prompts, tests read-only open/close, and returns -1 if found else 0. */
int16_t check_file_exists(uint8_t *filename_ptr) {
    uint8_t local_name[80];
    uint8_t expanded_path[82];
    uint16_t i;
    uint16_t handle = 0;
    int16_t exists_result = 0;

    for (i = 0; i < 79u; ++i) {
        local_name[i] = filename_ptr[i];
        if (local_name[i] == 0) {
            break;
        }
    }
    local_name[79] = 0;

    seg003_format_string_to_buf_ptr(expanded_path, local_name);

    seg003_dos_get_int_vector(0x24, &seg003_saved_int24_segment, &seg003_saved_int24_offset);
    seg003_dos_set_int_vector(0x24, 0x0B22, 0x000C);

    if (seg003_dos_open_readonly(expanded_path, &handle) == 0) {
        seg003_dos_close_handle(handle);
        exists_result = -1;
    }

    seg003_dos_set_int_vector(0x24, seg003_saved_int24_segment, seg003_saved_int24_offset);
    return exists_result;
}

/* 74b. read_string_from_stream (0x0B2C8)
 * Reads up to 79 characters from `stream` into `buffer` until a NUL byte,
 * consumes one trailing separator/EOF byte, and returns the original buffer status. */
int16_t read_string_from_stream(struct CrtStream *stream, uint8_t *buffer) {
    int16_t count = 0;
    int16_t ch = 0;

    while (count < 79) {
        ch = seg003_crt_fgetc(stream);
        buffer[count] = (uint8_t)ch;
        ++count;
        if (ch == 0) {
            break;
        }
    }
    (void)seg003_crt_fgetc(stream);
    return count;
}

/* 75. print_string_chars (0x0B300)
 * Writes each byte of `text` (including NUL) to `stream` via crt_fputc,
 * followed by a trailing Ctrl-Z (0x1A) terminator byte. */
static void seg003_print_string_chars_impl(struct CrtStream *stream, const uint8_t *text) {
    const uint8_t *cursor = text;
    uint8_t ch;

    do {
        ch = *cursor++;
        crt_fputc((uint16_t)(int16_t)(int8_t)ch, stream);
    } while (ch != 0);

    crt_fputc(26u, stream);
}

int16_t print_string_chars(void) {
    seg003_print_string_chars_impl(seg003_reg_stream, seg003_reg_text);
    return 0;
}

/* 76. append_file_extension (0x0B32E)
 * If `name` does not already contain '.', appends "." and `extension`, then
 * uppercases the resulting filename in place. */
void append_file_extension(
    uint16_t extension_offset,
    uint16_t extension_segment,
    uint16_t name_offset,
    uint16_t name_segment
) {
    if (extension_find_character(name_offset, name_segment, '.') == 0) {
        extension_append_separator(name_offset, name_segment, seg003_file_extension_separator);
        extension_append_words(name_offset, name_segment, extension_offset, extension_segment);
    }
    extension_uppercase_words(name_offset, name_segment);
}

/* 77. build_file_path_string (0x0B37C)
 * Copies directory (`dst`) to output (`ext`) if distinct, truncates at any '.',
 * appends "\\" and filename (`src`), and uppercases the result. */
int16_t build_file_path_string(
    uint8_t src_off,
    uint8_t src_seg,
    uint8_t dst_off,
    uint8_t dst_seg,
    uint8_t ext_off,
    uint8_t ext_seg
) {
    uint8_t *filename = dos_make_far_ptr((uint16_t)src_seg, (uint16_t)src_off);
    uint8_t *directory = dos_make_far_ptr((uint16_t)dst_seg, (uint16_t)dst_off);
    uint8_t *output = dos_make_far_ptr((uint16_t)ext_seg, (uint16_t)ext_off);
    uint8_t *dot;

    if (dst_off != ext_off || dst_seg != ext_seg) {
        crt_copy_far_string(output, directory);
    }

    dot = crt_far_strrchr(output, '.');
    if (dot != 0) {
        dot[0] = 0;
    }

    crt_far_strcat(output, seg003_path_backslash_a);
    crt_far_strcat(output, filename);
    crt_far_strupr(output);
    return 0;
}

/* 78. extract_filename_from_path (0x0B3F4)
 * Extracts the basename after the last '\\' (or whole path if none), copies
 * to `dst`, uppercases `dst`, and returns `dst`. */
uint8_t *extract_filename_from_path(uint8_t *src, uint8_t *dst) {
    uint8_t buffer[82];
    uint8_t *match;

    crt_copy_far_string(buffer, src);
    match = crt_far_strrchr(buffer, '\\');
    if (match != 0) {
        ++match;
    } else {
        match = buffer;
    }
    crt_copy_far_string(dst, match);
    crt_far_strupr(dst);
    return dst;
}

/* 79. extract_directory_from_path (0x0B45E)
 * Extracts the directory prefix up to the last '\\' (preserving a trailing '\\'),
 * copies to `dst`, uppercases `dst`, and returns `dst`. */
uint8_t *extract_directory_from_path(uint8_t *src, uint8_t *dst) {
    uint8_t buffer[82];
    uint8_t *match;

    crt_copy_far_string(buffer, src);
    match = crt_far_strrchr(buffer, '\\');
    if (match != 0) {
        if (match[1] != 0) {
            match[0] = 0;
        }
        crt_copy_far_string(dst, buffer);
        match[0] = '\\';
    } else {
        crt_copy_far_string(dst, buffer);
    }
    crt_far_strupr(dst);
    return dst;
}

/* 80. build_path_with_trailing_slash (0x0B4E4)
 * Copies `directory`, ensures a trailing '\\', appends `filename`, uppercases
 * `destination`, and returns `destination`. */
uint8_t *build_path_with_trailing_slash(uint8_t *filename, uint8_t *directory, uint8_t *destination) {
    uint8_t buffer[82];
    uint16_t len = 0;

    crt_copy_far_string(buffer, directory);
    while (buffer[len] != 0) {
        ++len;
    }
    if (len == 0 || buffer[len - 1u] != '\\') {
        crt_strcat(buffer, seg003_path_backslash_b);
    }
    crt_copy_far_string(destination, buffer);
    crt_far_strcat(destination, filename);
    crt_far_strupr(destination);
    return destination;
}

/* 81. strip_leading_whitespace (0x0B572)
 * Trims trailing whitespace, then removes leading spaces and tabs in place. */
void strip_leading_whitespace(uint8_t *text) {
    uint8_t buffer[258];
    uint8_t *suffix = text;

    trim_trailing_whitespace(text);
    while (*suffix == ' ' || *suffix == '\t') {
        ++suffix;
    }
    crt_copy_far_string(buffer, suffix);
    crt_copy_far_string(text, buffer);
}

/* =========================================================================
 * 82..94: Cursor/sprite compositing, banked blitting, solid fill, lines, recolor
 * ========================================================================= */

/* 82a. render_cursor_to_buffer (0x0B5E0)
 * Renders cursor sprite `sprite_index` into a 17x17 transparent buffer, scans
 * the sentinel column 0 and row 16 to detect the cursor hotspot, and blits the
 * 16x16 cursor mask to DS:0x06D4 (updating cursor visibility/hotspot if moved). */
int16_t render_cursor_to_buffer(uint8_t sprite_index, uint8_t cursor_seg, uint8_t cursor_off) {
    uint8_t buffer[17 * 17];
    struct Seg003SurfaceDesc local_surface;
    int16_t last_row = 0;
    int16_t last_col = 0;
    int16_t idx;

    casm_memset_bytes(buffer, 0xFFu, (uint16_t)sizeof(buffer));

    local_surface.height = 17;
    local_surface.stride = 17;
    local_surface.data_offset = 0;
    local_surface.data_segment = 0;

    /* Render into the local 17x17 buffer. */
    seg003_draw_sprite_clipped_impl(
        (int16_t)sprite_index,
        0,
        &local_surface,
        0,
        (uint16_t)cursor_off,
        (uint16_t)cursor_seg
    );

    /* Scan column 0 (rows 0..15) for hotspot Y and row 16 (cols 0..15) for hotspot X. */
    for (idx = 0; idx < 16; ++idx) {
        if (buffer[idx * 17] != 0xFFu) {
            last_row = idx;
        }
        if (buffer[16 * 17 + idx] != 0xFFu) {
            last_col = idx;
        }
    }

    if (last_col == seg003_cursor_cached_x && last_row == seg003_cursor_cached_y) {
        poll_mouse_button();
        copy_sprite_block(seg003_cursor_shape_mask, buffer, 16, 16, 17, 16);
        update_cursor_sprite();
    } else {
        seg003_cursor_cached_x = last_col;
        seg003_cursor_cached_y = last_row;
        hide_mouse_cursor();
        set_color_nibbles((uint8_t)last_col, (uint8_t)last_row);
        copy_sprite_block(seg003_cursor_shape_mask, buffer, 16, 16, 17, 16);
        show_mouse_cursor();
    }
    return 0;
}

/* 82b. set_display_and_screen_0B702 (0x0B702)
 * Initializes cursor save-buffer pointer, clip rect, and origin to the full
 * back buffer (0, 0, screen_width - 1, screen_height - 1). */
void set_display_and_screen_0B702(void) {
    seg003_set_far_ptr_05AE_16(seg003_back_buffer_offset, seg003_back_buffer_segment, screen_width);
    seg003_set_draw_rect_16(0, 0, (int16_t)(screen_width - 1u), (int16_t)(screen_height - 1u));
    seg003_set_draw_origin_16(0, 0);
}

/* 83. load_and_draw_image (0x0B73A)
 * Wraps a VGA descriptor blit with software cursor capture/save/restore. */
int16_t load_and_draw_image(
    uint16_t destination_x,
    uint16_t source_x,
    uint16_t source_row,
    uint16_t height,
    uint16_t width,
    uint16_t destination_y
) {
    int16_t cursor_was_drawn;
    uint16_t descriptor[4];

    descriptor[0] = screen_height;
    descriptor[1] = screen_width;
    descriptor[2] = seg003_back_buffer_offset;
    descriptor[3] = seg003_back_buffer_segment;

    enable_mouse_capture();
    cursor_was_drawn = save_cursor_background();
    seg003_blit_display_descriptor_to_vga(
        descriptor,
        source_x,
        source_row,
        destination_x,
        destination_y,
        width,
        height
    );
    if (cursor_was_drawn != 0) {
        restore_cursor_background();
    }
    get_mouse_state();
    return 0;
}

/* 84a. render_sprite_with_shadow (0x0B780)
 * Composites a unit sprite with optional solid shadow into a 16x16 buffer,
 * computes the sprite center from its 12-byte table header, and updates the
 * cursor mask buffer at DS:0x06D4. */
int16_t render_sprite_with_shadow(
    uint8_t sprite_index,
    uint8_t shadow_flag,
    uint8_t sprite_off,
    uint8_t sprite_seg
) {
    uint8_t pixel_buffer[256];
    struct Seg003SurfaceDesc local_surface;
    int16_t shadow_displacement = 0;
    const uint8_t *header_bytes;
    int16_t center_x;
    int16_t center_y;

    casm_memset_bytes(pixel_buffer, 0xFFu, 256u);

    local_surface.height = 16;
    local_surface.stride = 16;
    local_surface.data_offset = 0;
    local_surface.data_segment = 0;

    if (shadow_flag != 0) {
        blit_sprite_solid_color(sprite_index, 0, 0, 0, 0, sprite_off, sprite_seg);
        shadow_displacement = 2;
    }

    seg003_draw_sprite_clipped_impl(
        (int16_t)sprite_index,
        0,
        &local_surface,
        shadow_displacement,
        (uint16_t)sprite_off,
        (uint16_t)sprite_seg
    );

    header_bytes = dos_make_far_ptr(
        (uint16_t)sprite_seg,
        (uint16_t)((uint16_t)sprite_off + (uint16_t)sprite_index * 12u + 54u)
    );
    center_x = (int16_t)(((uint16_t)header_bytes[8] | ((uint16_t)header_bytes[9] << 8)) >> 1);
    center_y = (int16_t)(((uint16_t)header_bytes[10] | ((uint16_t)header_bytes[11] << 8)) >> 1);

    if (center_x == seg003_cursor_cached_x && center_y == seg003_cursor_cached_y) {
        poll_mouse_button();
        copy_sprite_block(seg003_cursor_shape_mask, pixel_buffer, 16, 16, 16, 16);
        update_cursor_sprite();
    } else {
        seg003_cursor_cached_x = center_x;
        seg003_cursor_cached_y = center_y;
        hide_mouse_cursor();
        set_color_nibbles((uint8_t)center_x, (uint8_t)center_y);
        copy_sprite_block(seg003_cursor_shape_mask, pixel_buffer, 16, 16, 16, 16);
        show_mouse_cursor();
    }
    return 0;
}

/* 84b. seg003_set_bios_video_equipment_mode (0x0B8B4)
 * Updates the BIOS Data Area equipment-list initial video mode bits (4..5)
 * at 0040:0010 to monochrome (0x30) for mode 7 or 80x25 color (0x20) otherwise. */
void seg003_set_bios_video_equipment_mode(int16_t mode) {
    seg003_bios_equipment_byte = (uint8_t)(
        (seg003_bios_equipment_byte & 0xCFu) | ((mode == 7) ? 0x30u : 0x20u)
    );
}

/* 85. draw_filled_rect (0x0B8D4)
 * Fills the entire surface described by (height, width, y, x) with `color`
 * starting at (0, 0). */
void draw_filled_rect(uint16_t color, uint16_t height, uint16_t width, uint16_t y, uint16_t x) {
    seg003_fill_rect_solid_16(
        0,
        0,
        (int16_t)width,
        (uint8_t)color,
        (int16_t)height,
        height,
        width,
        y,
        x
    );
}

/* 86. blit_rect_between_buffers (0x0B8F6)
 * Copies `row_count` rows of `row_bytes` bytes at the same (start_offset, start_row)
 * from the source surface descriptor to the destination surface descriptor. */
uint16_t blit_rect_between_buffers(
    uint16_t row_bytes,
    uint16_t start_row,
    uint16_t start_offset,
    uint16_t row_count,
    uint8_t destination_descriptor_word,
    uint16_t destination_stride,
    uint16_t destination_base_offset,
    uint16_t destination_base_segment,
    uint8_t source_descriptor_word,
    uint16_t source_stride,
    uint16_t source_base_offset,
    uint16_t source_base_segment
) {
    int16_t src_desc[4];
    int16_t dst_desc[4];
    uint32_t src_addr;
    uint32_t dst_addr;
    const uint8_t *src_rows;
    uint8_t *dst_rows;
    uint16_t row;

    if ((source_base_segment | source_base_offset) == 0 ||
        (destination_base_segment | destination_base_offset) == 0) {
        return 0;
    }

    src_desc[0] = (int16_t)source_descriptor_word;
    src_desc[1] = (int16_t)source_stride;
    src_desc[2] = (int16_t)source_base_offset;
    src_desc[3] = (int16_t)source_base_segment;

    dst_desc[0] = (int16_t)destination_descriptor_word;
    dst_desc[1] = (int16_t)destination_stride;
    dst_desc[2] = (int16_t)destination_base_offset;
    dst_desc[3] = (int16_t)destination_base_segment;

    src_addr = seg003_calc_array_element_addr(start_offset, (int16_t)start_row, src_desc);
    src_addr = normalize_far_pointer((uint16_t)src_addr, (uint16_t)(src_addr >> 16));
    src_rows = dos_make_far_ptr((uint16_t)(src_addr >> 16), (uint16_t)src_addr);

    dst_addr = seg003_calc_array_element_addr(start_offset, (int16_t)start_row, dst_desc);
    dst_addr = normalize_far_pointer((uint16_t)dst_addr, (uint16_t)(dst_addr >> 16));
    dst_rows = dos_make_far_ptr((uint16_t)(dst_addr >> 16), (uint16_t)dst_addr);

    for (row = 0; row < row_count; ++row) {
        casm_memcpy_bytes(
            dst_rows + (uint32_t)row * (uint32_t)destination_stride,
            src_rows + (uint32_t)row * (uint32_t)source_stride,
            row_bytes
        );
    }

    return 1;
}

/* 87. fill_rect_solid (0x0B9EA)
 * Clips (x, y, fill_width, height) against (surface_height, stride) and fills
 * the visible rectangle in the surface buffer with `color`. */
static int16_t seg003_fill_rect_solid_16(
    int16_t x,
    int16_t y,
    int16_t fill_width,
    uint8_t color,
    int16_t height,
    uint16_t surface_height,
    uint16_t stride,
    uint16_t buffer_offset,
    uint16_t buffer_segment
) {
    int16_t desc[4];
    uint32_t start_addr;
    uint8_t *dst;
    int16_t row;

    desc[0] = (int16_t)surface_height;
    desc[1] = (int16_t)stride;
    desc[2] = (int16_t)buffer_offset;
    desc[3] = (int16_t)buffer_segment;

    if (clip_rect_to_viewport(&x, &y, desc, &height, &fill_width) != 0) {
        return 0;
    }
    if ((buffer_segment | buffer_offset) == 0) {
        return 0;
    }

    start_addr = seg003_calc_array_element_addr((uint16_t)x, y, desc);
    start_addr = normalize_far_pointer((uint16_t)start_addr, (uint16_t)(start_addr >> 16));
    dst = dos_make_far_ptr((uint16_t)(start_addr >> 16), (uint16_t)start_addr);

    if (height <= 0 || fill_width <= 0) {
        return 1;
    }

    for (row = 0; row < height; ++row) {
        casm_memset_bytes(dst + (uint32_t)row * (uint32_t)stride, color, (uint16_t)fill_width);
    }
    return 1;
}

int16_t fill_rect_solid(
    int16_t x,
    int16_t y,
    int16_t fill_width,
    uint8_t color,
    uint8_t height,
    uint8_t surface_height,
    uint8_t stride,
    uint8_t buffer_offset,
    uint8_t buffer_segment
) {
    return seg003_fill_rect_solid_16(
        x,
        y,
        fill_width,
        color,
        (int16_t)height,
        (uint16_t)surface_height,
        (uint16_t)stride,
        (uint16_t)buffer_offset,
        (uint16_t)buffer_segment
    );
}

/* 88. copy_huge_memory_block (0x0BAA6)
 * Copies a `row_bytes` x `row_count` rectangle from (source_offset, source_row)
 * in the source surface to (destination_offset, destination_row) in the
 * destination surface. */
uint16_t copy_huge_memory_block(
    uint16_t destination_offset,
    uint16_t source_row,
    uint16_t source_offset,
    uint16_t row_count,
    uint16_t row_bytes,
    uint16_t destination_row,
    uint8_t destination_descriptor_word,
    uint16_t destination_stride,
    uint16_t destination_base_offset,
    uint16_t destination_base_segment,
    uint8_t source_descriptor_word,
    uint16_t source_stride,
    uint16_t source_base_offset,
    uint16_t source_base_segment
) {
    int16_t src_desc[4];
    int16_t dst_desc[4];
    uint32_t src_addr;
    uint32_t dst_addr;
    const uint8_t *src_rows;
    uint8_t *dst_rows;
    uint16_t row;

    if ((source_base_segment | source_base_offset) == 0 ||
        (destination_base_segment | destination_base_offset) == 0) {
        return 0;
    }

    src_desc[0] = (int16_t)source_descriptor_word;
    src_desc[1] = (int16_t)source_stride;
    src_desc[2] = (int16_t)source_base_offset;
    src_desc[3] = (int16_t)source_base_segment;

    dst_desc[0] = (int16_t)destination_descriptor_word;
    dst_desc[1] = (int16_t)destination_stride;
    dst_desc[2] = (int16_t)destination_base_offset;
    dst_desc[3] = (int16_t)destination_base_segment;

    src_addr = seg003_calc_array_element_addr(source_offset, (int16_t)source_row, src_desc);
    src_addr = normalize_far_pointer((uint16_t)src_addr, (uint16_t)(src_addr >> 16));
    src_rows = dos_make_far_ptr((uint16_t)(src_addr >> 16), (uint16_t)src_addr);

    dst_addr = seg003_calc_array_element_addr(destination_offset, (int16_t)destination_row, dst_desc);
    dst_addr = normalize_far_pointer((uint16_t)dst_addr, (uint16_t)(dst_addr >> 16));
    dst_rows = dos_make_far_ptr((uint16_t)(dst_addr >> 16), (uint16_t)dst_addr);

    for (row = 0; row < row_count; ++row) {
        casm_memcpy_bytes(
            dst_rows + (uint32_t)row * (uint32_t)destination_stride,
            src_rows + (uint32_t)row * (uint32_t)source_stride,
            row_bytes
        );
    }

    return 1;
}

/* 89. write_pixel_at_coords (0x0BB9A)
 * Writes `pixel` to the element address computed from (seg003_reg_ax, seg003_reg_dx)
 * within the surface descriptor (height, stride, offset, segment). */
void write_pixel_at_coords(
    uint16_t pixel,
    uint16_t height,
    uint16_t stride,
    uint16_t offset,
    uint16_t segment
) {
    int16_t desc[4];
    uint32_t addr;
    uint8_t *dst;

    desc[0] = (int16_t)height;
    desc[1] = (int16_t)stride;
    desc[2] = (int16_t)offset;
    desc[3] = (int16_t)segment;

    addr = seg003_calc_array_element_addr(seg003_reg_ax, (int16_t)seg003_reg_dx, desc);
    dst = dos_make_far_ptr((uint16_t)(addr >> 16), (uint16_t)addr);
    dst[0] = (uint8_t)pixel;
}

/* 90. read_pixel_at_coords (0x0BBB6)
 * Reads a pixel byte at (seg003_reg_ax, seg003_reg_dx) within the surface descriptor. */
uint8_t read_pixel_at_coords(
    uint16_t height,
    uint16_t stride,
    uint16_t offset,
    uint16_t segment
) {
    int16_t desc[4];
    uint32_t addr;
    const uint8_t *src;

    desc[0] = (int16_t)height;
    desc[1] = (int16_t)stride;
    desc[2] = (int16_t)offset;
    desc[3] = (int16_t)segment;

    addr = seg003_calc_array_element_addr(seg003_reg_ax, (int16_t)seg003_reg_dx, desc);
    src = dos_make_far_ptr((uint16_t)(addr >> 16), (uint16_t)addr);
    return src[0];
}

/* 91. draw_hline_clipped (0x0BBCC) */
static void seg003_draw_hline_clipped_16(
    int16_t first_x,
    int16_t last_x,
    int16_t row,
    uint8_t color,
    int16_t height,
    int16_t stride,
    uint16_t buf_off,
    uint16_t buf_seg
) {
    uint16_t start_offset;
    int16_t count;
    uint8_t *dst;
    int16_t i;

    if (row < 0 || row >= height) {
        return;
    }
    if (first_x < 0) {
        first_x = 0;
    }
    if (last_x > stride - 1) {
        last_x = (int16_t)(stride - 1);
    }
    count = (int16_t)(last_x - first_x + 1);
    if (count <= 0) {
        return;
    }

    start_offset = (uint16_t)((uint16_t)stride * (uint16_t)row + (uint16_t)first_x + buf_off);
    dst = dos_make_far_ptr(buf_seg, start_offset);
    for (i = 0; i < count; ++i) {
        dst[i] = color;
    }
}

int16_t draw_hline_clipped(
    int16_t first_x,
    int16_t last_x,
    int16_t row,
    int16_t color,
    uint16_t width,
    uint16_t stride,
    uint16_t buf_off,
    uint16_t buf_seg
) {
    seg003_draw_hline_clipped_16(
        first_x,
        last_x,
        row,
        (uint8_t)color,
        (int16_t)width,
        (int16_t)stride,
        buf_off,
        buf_seg
    );
    return 0;
}

/* 92. draw_vline_clipped (0x0BC36) */
static void seg003_draw_vline_clipped_16(
    int16_t column,
    int16_t first_y,
    int16_t last_y,
    uint8_t color,
    int16_t height,
    int16_t stride,
    uint16_t buf_off,
    uint16_t buf_seg
) {
    uint16_t start_offset;
    int16_t count;
    uint8_t *dst;
    int16_t i;

    if (column < 0 || column >= stride) {
        return;
    }
    if (first_y < 0) {
        first_y = 0;
    }
    if (last_y > height - 1) {
        last_y = (int16_t)(height - 1);
    }
    count = (int16_t)(last_y - first_y + 1);
    if (count <= 0) {
        return;
    }

    start_offset = (uint16_t)((uint16_t)stride * (uint16_t)first_y + (uint16_t)column + buf_off);
    dst = dos_make_far_ptr(buf_seg, start_offset);
    for (i = 0; i < count; ++i) {
        dst[(uint32_t)i * (uint32_t)(uint16_t)stride] = color;
    }
}

int16_t draw_vline_clipped(
    int16_t column,
    int16_t first_y,
    int16_t last_y,
    int16_t color,
    uint16_t width,
    uint16_t height,
    uint16_t stride_lo,
    uint16_t stride_hi
) {
    seg003_draw_vline_clipped_16(
        column,
        first_y,
        last_y,
        (uint8_t)color,
        (int16_t)width,
        (int16_t)height,
        stride_lo,
        stride_hi
    );
    return 0;
}

/* 93. draw_rect_outline (0x0BCA2)
 * Sorts horizontal/vertical endpoints and draws all four rectangle edges. */
static void seg003_draw_rect_outline_16(
    int16_t left,
    int16_t top,
    int16_t right,
    uint8_t color,
    int16_t bottom,
    int16_t surface_height,
    int16_t stride,
    uint16_t buffer_offset,
    uint16_t buffer_segment
) {
    if (right < left) {
        int16_t tmp = left;
        left = right;
        right = tmp;
    }
    if (bottom < top) {
        int16_t tmp = top;
        top = bottom;
        bottom = tmp;
    }
    seg003_draw_hline_clipped_16(left, right, top, color, surface_height, stride, buffer_offset, buffer_segment);
    seg003_draw_hline_clipped_16(left, right, bottom, color, surface_height, stride, buffer_offset, buffer_segment);
    seg003_draw_vline_clipped_16(left, top, bottom, color, surface_height, stride, buffer_offset, buffer_segment);
    seg003_draw_vline_clipped_16(right, top, bottom, color, surface_height, stride, buffer_offset, buffer_segment);
}

int16_t draw_rect_outline(
    int16_t left,
    int16_t top,
    int16_t right,
    int16_t color,
    int16_t bottom,
    uint16_t surface_height,
    uint16_t stride,
    uint16_t buffer_offset,
    uint16_t buffer_segment
) {
    seg003_draw_rect_outline_16(
        left,
        top,
        right,
        (uint8_t)color,
        bottom,
        (int16_t)surface_height,
        (int16_t)stride,
        buffer_offset,
        buffer_segment
    );
    return 0;
}

/* 94. replace_color_in_sprite (0x0BD46)
 * Scans a rectangular region of pixels and replaces every pixel equal to
 * `old_color` with `new_color` (used for nationality sprite recoloring). */
int16_t replace_color_in_sprite(
    uint8_t x,
    uint8_t y,
    uint8_t width,
    uint8_t new_color,
    uint8_t old_color,
    uint8_t height,
    uint8_t surface_width,
    uint8_t pitch,
    uint8_t data_off,
    uint8_t data_seg
) {
    int16_t desc[4];
    uint32_t addr;
    uint8_t *pixels;
    uint16_t row;
    uint16_t col;

    if ((data_seg | data_off) == 0) {
        return 0;
    }

    desc[0] = (int16_t)surface_width;
    desc[1] = (int16_t)pitch;
    desc[2] = (int16_t)data_off;
    desc[3] = (int16_t)data_seg;

    addr = seg003_calc_array_element_addr((uint16_t)x, (int16_t)y, desc);
    addr = normalize_far_pointer((uint16_t)addr, (uint16_t)(addr >> 16));
    pixels = dos_make_far_ptr((uint16_t)(addr >> 16), (uint16_t)addr);

    for (row = 0; row < (uint16_t)height; ++row) {
        uint8_t *scanline = pixels + (uint32_t)row * (uint32_t)pitch;
        for (col = 0; col < (uint16_t)width; ++col) {
            if (scanline[col] == old_color) {
                scanline[col] = new_color;
            }
        }
    }
    return 1;
}

/* =========================================================================
 * 95..99: Save-slot scratch files, tiled blit, far pointer norm, number parse
 * ========================================================================= */

/* 95. find_free_save_slot_and_write (0x0BDD2)
 * Finds a free temporary save slot (0..9) in round-robin order, writes
 * `record_count` records of `record_size` bytes from the array descriptor,
 * and returns the allocated slot index (0..9) or -1 on failure. */
int16_t find_free_save_slot_and_write(
    uint8_t array_x,
    uint8_t first_record,
    uint8_t array_descriptor,
    uint8_t record_count,
    uint8_t record_size
) {
    uint8_t filename[40];
    int16_t selected_slot = -1;
    struct CrtStream *stream = 0;
    int16_t attempts = 0;
    int16_t found = 0;
    int16_t rec;

    (void)array_descriptor;

    while (found == 0) {
        seg003_save_slot_cursor = (uint8_t)(((int16_t)seg003_save_slot_cursor + 1) % 10);
        crt_strcpy(filename, seg003_save_filename_template);
        seg003_format_number_to_buf_16(1, (int16_t)seg003_save_slot_cursor, filename);

        if (seg003_save_slot_in_use[seg003_save_slot_cursor] == 0) {
            found = -1;
        } else {
            ++attempts;
            if (attempts > 10) {
                return -1;
            }
        }
    }

    seg003_save_slot_in_use[seg003_save_slot_cursor] = 0xFFu;
    stream = fwd_04AE_with_zero(filename, (int8_t *)seg003_save_write_mode);
    if (stream != 0) {
        int16_t ok = 1;
        for (rec = 0; rec < (int16_t)record_count; ++rec) {
            uint32_t addr = seg003_calc_array_element_addr(
                (uint16_t)array_x,
                (int16_t)(first_record + rec),
                seg003_reg_descriptor
            );
            int32_t written = seg003_write_save_record(
                stream,
                (uint32_t)record_size,
                1u,
                (uint16_t)addr,
                (uint16_t)(addr >> 16)
            );
            if (written == 0) {
                ok = 0;
                break;
            }
        }
        if (ok != 0) {
            selected_slot = (int16_t)seg003_save_slot_cursor;
        }
        file_close_impl(stream);
    }

    return selected_slot;
}

/* 96. read_save_slot_records (0x0BEB0)
 * Opens temporary save slot `save_slot`, reads `record_count` records of
 * `record_size` bytes into the array descriptor, closes the stream, and
 * releases/deletes the slot file unless `preserve_empty_slot` is nonzero. */
int16_t read_save_slot_records(
    uint8_t save_slot,
    uint8_t preserve_empty_slot,
    uint8_t array_descriptor,
    uint8_t record_count,
    uint8_t record_size,
    uint8_t buf_off,
    uint8_t buf_seg
) {
    uint8_t filename[40];
    struct CrtStream *stream;
    int16_t rec;

    (void)array_descriptor;

    crt_strcpy(filename, seg003_save_filename_template);
    seg003_format_number_to_buf_16(1, (int16_t)save_slot, filename);

    stream = fwd_04AE_with_zero(filename, (int8_t *)seg003_save_read_mode);
    if (stream == 0) {
        return 0;
    }

    for (rec = 0; rec < (int16_t)record_count; ++rec) {
        uint32_t addr = seg003_calc_array_element_addr(
            (uint16_t)buf_seg,
            (int16_t)(buf_off + rec),
            seg003_reg_descriptor
        );
        int32_t read_ok = write_to_file_handle(
            stream,
            0,
            (uint16_t)record_size,
            1,
            0,
            (uint16_t)addr,
            (uint16_t)(addr >> 16)
        );
        if (read_ok == 0) {
            break;
        }
    }

    file_close_impl(stream);
    if (preserve_empty_slot == 0) {
        seg003_save_slot_in_use[save_slot] = 0;
        seg003_save_slot_delete_path(filename);
    }
    return 0;
}

/* 97. blit_tiled_region (0x0BF50)
 * Fills a destination rectangle (dest_x, dest_y, dest_width, dest_height) by
 * tiling a repeating source pattern aligned to (pattern_x, pattern_y). */
int16_t blit_tiled_region(
    uint8_t source_seg,
    uint8_t source_off,
    uint8_t source_aux_seg,
    uint8_t source_aux_off,
    uint8_t tile_height,
    uint8_t tile_width,
    uint8_t source_x,
    uint8_t source_y,
    uint8_t dest_x,
    uint8_t dest_y,
    uint8_t dest_width,
    uint8_t dest_height,
    uint8_t pattern_x,
    uint8_t pattern_y
) {
    int16_t pat_h = (int16_t)tile_height;
    int16_t pat_w = (int16_t)tile_width;
    int16_t dx_abs;
    int16_t dy_abs;
    int16_t initial_col;
    int16_t src_row;
    int16_t right_edge;
    int16_t bottom_edge;
    int16_t tile_y;

    if (pat_w == 0 || pat_h == 0) {
        return 0;
    }

    dx_abs = (int16_t)((int16_t)dest_x - (int16_t)pattern_x);
    if (dx_abs <= 0) {
        dx_abs = (int16_t)(-dx_abs);
    }
    initial_col = (int16_t)(dx_abs % pat_w);

    dy_abs = (int16_t)((int16_t)dest_y - (int16_t)pattern_y);
    if (dy_abs <= 0) {
        dy_abs = (int16_t)(-dy_abs);
    }
    src_row = (int16_t)(dy_abs % pat_h);

    right_edge = (int16_t)((int16_t)dest_x + (int16_t)dest_width);
    bottom_edge = (int16_t)((int16_t)dest_y + (int16_t)dest_height);
    tile_y = (int16_t)dest_y;

    while (tile_y < bottom_edge) {
        int16_t src_col = initial_col;
        int16_t tile_x = (int16_t)dest_x;

        while (tile_x < right_edge) {
            int16_t next_col = (int16_t)(tile_x - src_col + pat_w);
            int16_t span_x = (next_col <= right_edge ? next_col : right_edge) - tile_x;
            int16_t next_row = (int16_t)(tile_y - src_row + pat_h);
            int16_t span_y = (next_row <= bottom_edge ? next_row : bottom_edge) - tile_y;

            copy_huge_memory_block(
                (uint16_t)tile_x,
                (uint16_t)src_row,
                (uint16_t)src_col,
                (uint16_t)span_y,
                (uint16_t)span_x,
                (uint16_t)tile_y,
                source_seg,
                (uint16_t)source_off,
                (uint16_t)source_aux_seg,
                (uint16_t)source_aux_off,
                tile_height,
                (uint16_t)tile_width,
                (uint16_t)source_x,
                (uint16_t)source_y
            );

            tile_x = next_col;
            src_col = 0;
        }

        tile_y = (int16_t)(tile_y + pat_h - src_row);
        src_row = 0;
    }

    return 0;
}

/* 98. normalize_far_pointer (0x0C054)
 * Folds the upper 12 bits of `offset` into `segment`, leaving `offset` in 0..15. */
uint32_t normalize_far_pointer(uint16_t offset, uint16_t segment) {
    uint16_t normalized_segment = (uint16_t)(segment + (offset >> 4));
    uint16_t normalized_offset = (uint16_t)(offset & 0x000Fu);
    return ((uint32_t)normalized_segment << 16) | (uint32_t)normalized_offset;
}

/* 99. parse_numeric_string (0x0C06C)
 * Parses a numeric literal with optional 0x/0b/0d prefix (case-insensitive)
 * or plain decimal digits. */
static uint16_t seg003_parse_numeric_string_ptr(uint8_t *text) {
    if (text[0] == '0') {
        uint8_t specifier = text[1];
        if ((seg003_numeric_prefix_char_class[specifier] & 2u) != 0) {
            specifier = (uint8_t)(specifier - 32u);
        }
        if (specifier == 'X') {
            return parse_hex_digits(text + 2);
        }
        if (specifier == 'B') {
            return parse_binary_digits(text + 2);
        }
        if (specifier == 'D') {
            return seg003_crt_atoi(text + 2);
        }
    }
    return seg003_crt_atoi(text);
}

uint16_t parse_numeric_string(void) {
    return seg003_parse_numeric_string_ptr(seg003_reg_text);
}

/* =========================================================================
 * 100..105: Timer accessors, event processor, PIT divisor
 * ========================================================================= */

/* 100. get_timer_count_indirect (0x0C0C6) */
uint32_t get_timer_count_indirect(void) {
    return timer_counter_ptr->ticks;
}

/* 101. get_bios_timer_count (0x0C0D2) */
uint32_t get_bios_timer_count(void) {
    return dos_far_read32(0x0040, 0x006C);
}

/* 102. get_vsync_timer_count (0x0C0E2) */
uint32_t get_vsync_timer_count(void) {
    return ((uint32_t)raw_timer_tick_hi << 16) | (uint32_t)raw_timer_tick_lo;
}

/* 103. get_game_timer_count (0x0C0EA) */
uint32_t get_game_timer_count(void) {
    return ((uint32_t)timer_tick_hi << 16) | (uint32_t)timer_tick_lo;
}

/* 104. process_pending_events (0x0C0F2) */
void process_pending_events(void) {
    install_timer_isr();
    process_music_tick();
    init_interrupt_vectors();
    uninstall_timer_isr();
}

/* 105. set_pit_divisor (0x0C108)
 * Programs PIT channel 0 (mode 3, lo/hi) on ports 0x43/0x40 with IRQs disabled. */
void set_pit_divisor(uint16_t divisor) {
    casm_cli();
    casm_out8(0x43, 0x36);
    casm_out8(0x40, (uint8_t)(divisor & 0xFFu));
    casm_out8(0x40, (uint8_t)(divisor >> 8));
    casm_sti();
}

/* =========================================================================
 * 106..110: Bitmap font rendering, font colors, text width, vblank, palette
 * ========================================================================= */

/* 106. render_font_string (0x0C11C)
 * Renders a NUL-terminated string using a 2-bit-per-pixel packed bitmap font
 * (header byte 0 = height, bytes +2..+129 = glyph widths, words +0x82.. = glyph
 * offsets) with vertical and right-edge clipping, mapping 2-bit pixel codes
 * through `seg003_font_palette[0..3]` (0xFF = transparent). Returns final X. */
static int16_t seg003_render_font_string_impl(
    int16_t render_x,
    int16_t render_y,
    const int16_t *surface_desc,
    int16_t spacing,
    const uint8_t *text,
    const uint8_t *font_data
) {
    uint8_t local_string[80];
    uint8_t palette[4];
    int16_t top_clip = 0;
    int16_t visible_height;
    int16_t glyph_bottom;
    int16_t surface_height;
    int16_t scanline_stride;
    int16_t current_x;
    uint32_t start_addr;
    uint8_t *row_base;
    int16_t x_advance = 0;
    uint16_t char_idx = 0;

    palette[0] = seg003_font_palette[0];
    palette[1] = seg003_font_palette[1];
    palette[2] = seg003_font_palette[2];
    palette[3] = seg003_font_palette[3];

    crt_copy_far_string(local_string, (uint8_t *)text);

    if (render_y < 0) {
        top_clip = (int16_t)(-render_y);
        render_y = 0;
    }

    visible_height = (int16_t)font_data[0] - top_clip;
    if (visible_height < 0) {
        visible_height = 0;
    }

    glyph_bottom = (int16_t)(render_y + visible_height - 1);
    surface_height = surface_desc[0];
    if (glyph_bottom > surface_height - 1) {
        int16_t bottom_clip = (int16_t)(glyph_bottom - surface_height + 1);
        if (bottom_clip > visible_height) {
            bottom_clip = visible_height;
        }
        visible_height = (int16_t)(visible_height - bottom_clip);
    }

    if (visible_height <= 0) {
        return 0;
    }

    start_addr = seg003_calc_array_element_addr((uint16_t)render_x, render_y, surface_desc);
    row_base = dos_make_far_ptr((uint16_t)(start_addr >> 16), (uint16_t)start_addr);
    scanline_stride = surface_desc[1];
    current_x = render_x;

    while (local_string[char_idx] != 0) {
        uint8_t ch = local_string[char_idx++];
        uint8_t glyph_idx = (uint8_t)(ch - 1u);
        uint8_t glyph_width;
        uint16_t glyph_offset;
        const uint8_t *glyph_src;
        int16_t row;

        if ((int8_t)glyph_idx < 0) {
            break;
        }

        glyph_width = font_data[2u + (uint16_t)glyph_idx];
        if (glyph_width == 0) {
            continue;
        }

        current_x = (int16_t)(current_x + (int16_t)glyph_width);
        if ((uint16_t)current_x > (uint16_t)scanline_stride) {
            break;
        }

        {
            uint16_t off_pos = (uint16_t)(0x82u + (uint16_t)glyph_idx * 2u);
            glyph_offset = (uint16_t)((uint16_t)font_data[off_pos] | ((uint16_t)font_data[off_pos + 1u] << 8));
        }

        if (top_clip > 0) {
            uint16_t bytes_per_row = (uint16_t)(((uint16_t)(glyph_width - 1u) >> 2) + 1u);
            glyph_offset = (uint16_t)(glyph_offset + (uint16_t)top_clip * bytes_per_row);
        }

        glyph_src = font_data + glyph_offset;

        for (row = 0; row < visible_height; ++row) {
            uint8_t *dst_px = row_base + (uint32_t)row * (uint32_t)(uint16_t)scanline_stride + (uint16_t)x_advance;
            uint8_t remaining_w = glyph_width;
            uint8_t packed = *glyph_src++;
            uint8_t pixels_left = 4;

            while (remaining_w > 0) {
                uint8_t color_idx = (uint8_t)(packed >> 6);
                uint8_t color = palette[color_idx];
                packed = (uint8_t)(packed << 2);

                if (color != 0xFFu) {
                    *dst_px = color;
                }
                ++dst_px;
                --remaining_w;
                if (remaining_w == 0) {
                    break;
                }
                --pixels_left;
                if (pixels_left == 0) {
                    packed = *glyph_src++;
                    pixels_left = 4;
                }
            }
        }

        x_advance = (int16_t)(x_advance + (int16_t)(int8_t)glyph_width + spacing);
        current_x = (int16_t)(current_x + spacing);
    }

    return (int16_t)(render_x + x_advance);
}

int16_t render_font_string(
    uint8_t render_x,
    uint8_t render_y,
    uint8_t descriptor,
    uint8_t spacing,
    uint8_t dest_off,
    uint8_t dest_seg,
    uint8_t str_off,
    uint8_t str_seg
) {
    (void)descriptor;
    return seg003_render_font_string_impl(
        (int16_t)render_x,
        (int16_t)render_y,
        seg003_reg_descriptor,
        (int16_t)spacing,
        dos_make_far_ptr((uint16_t)dest_seg, (uint16_t)dest_off),
        dos_make_far_ptr((uint16_t)str_seg, (uint16_t)str_off)
    );
}

/* 107. set_font_colors (0x0C28A) */
void set_font_colors(uint16_t color0, uint16_t color1, uint16_t color2, uint16_t bg_color) {
    seg003_font_palette[0] = (uint8_t)color0;
    seg003_font_palette[1] = (uint8_t)color1;
    seg003_font_palette[2] = (uint8_t)color2;
    seg003_font_palette[3] = (uint8_t)bg_color;
}

/* 108. calc_string_pixel_width (0x0C2A6)
 * Sums glyph widths from `font_data[2 + (ch - 1)]`, adding `spacing` after
 * each positive-width glyph that is not the last character. */
static int16_t seg003_calc_string_pixel_width_impl(
    int16_t spacing,
    const uint8_t *text,
    const uint8_t *font_data
) {
    int16_t total_width = 0;

    while (*text != 0) {
        int16_t ch = (int16_t)(int8_t)(*text++);
        int16_t glyph_w = (int16_t)font_data[(uint16_t)(ch - 1) + 2u];
        if (glyph_w > 0 && *text != 0) {
            glyph_w = (int16_t)(glyph_w + spacing);
        }
        total_width = (int16_t)(total_width + glyph_w);
    }
    return total_width;
}

int16_t calc_string_pixel_width(
    uint8_t spacing,
    uint8_t str_off,
    uint8_t str_seg,
    uint8_t font_off,
    uint8_t font_seg
) {
    return seg003_calc_string_pixel_width_impl(
        (int16_t)spacing,
        dos_make_far_ptr((uint16_t)str_seg, (uint16_t)str_off),
        dos_make_far_ptr((uint16_t)font_seg, (uint16_t)font_off)
    );
}

/* 109. wait_vblank (0x0C2EE)
 * Waits for VGA vertical retrace bit (port 0x3DA bit 3) to fall, then rise. */
void wait_vblank(void) {
    while ((casm_in8(0x03DA) & 0x08u) != 0) {}
    while ((casm_in8(0x03DA) & 0x08u) == 0) {}
}

/* 110. set_vga_palette_range (0x0C302)
 * Uploads `color_count` RGB triplets starting at `start_index` in vblank-synced
 * bursts capped at DS:0x0806 bytes per retrace. */
static void seg003_set_vga_palette_range_impl(
    uint16_t start_index,
    uint16_t color_count,
    const uint8_t *palette
) {
    uint16_t start_byte = (uint16_t)(start_index * 3u);
    uint16_t remaining = (uint16_t)(color_count * 3u);
    uint16_t chunk_limit = seg003_vga_palette_burst_limit;
    uint16_t offset = start_byte;

    if (chunk_limit == 0) {
        chunk_limit = remaining;
    }

    palette_update_active = 1;
    casm_out8(0x03C8, (uint8_t)start_index);

    while (remaining > 0) {
        uint16_t burst = (remaining <= chunk_limit) ? remaining : chunk_limit;
        uint16_t i;

        wait_vblank();

        casm_cli();
        for (i = 0; i < burst; ++i) {
            casm_out8(0x03C9, palette[offset + i]);
        }
        casm_sti();

        offset = (uint16_t)(offset + burst);
        remaining = (uint16_t)(remaining - burst);
    }

    palette_update_active = 0;
}

int16_t set_vga_palette_range(
    uint8_t start_index,
    uint8_t color_count,
    uint8_t pal_off,
    uint8_t pal_seg
) {
    seg003_set_vga_palette_range_impl(
        (uint16_t)start_index,
        (uint16_t)color_count,
        dos_make_far_ptr((uint16_t)pal_seg, (uint16_t)pal_off)
    );
    return 0;
}

/* =========================================================================
 * 111..112: RLE-compressed sprite rendering (clipped & Bresenham-scaled)
 * ========================================================================= */

/* 111. draw_sprite_clipped (0x0C36A)
 * Decodes and renders an RLE-compressed sprite from the sprite table at
 * `table_seg:table_off` into `surface` at (`x_pos`, `y_pos`), with full 4-edge
 * clipping and optional horizontal mirroring when bit 15 of `sprite_index` is set. */
static int16_t seg003_draw_sprite_clipped_impl(
    int16_t sprite_index,
    int16_t x_pos,
    const struct Seg003SurfaceDesc *surface,
    int16_t y_pos,
    uint16_t table_off,
    uint16_t table_seg
) {
    int16_t right_boundary = (int16_t)(surface->stride - 1u);
    int16_t bottom_boundary = (int16_t)(surface->height - 1u);
    int16_t pixel_dir = (sprite_index < 0) ? -1 : 1;
    uint16_t clean_idx = (uint16_t)(sprite_index & 0x7FFF);
    const uint8_t *hdr = dos_make_far_ptr(
        table_seg,
        (uint16_t)(table_off + clean_idx * 12u + 54u)
    );
    uint16_t pixel_off = (uint16_t)((uint16_t)hdr[0] | ((uint16_t)hdr[1] << 8));
    uint16_t pixel_seg = (uint16_t)((uint16_t)hdr[2] | ((uint16_t)hdr[3] << 8));
    int16_t sprite_w = (int16_t)((uint16_t)hdr[8] | ((uint16_t)hdr[9] << 8));
    int16_t sprite_h = (int16_t)((uint16_t)hdr[10] | ((uint16_t)hdr[11] << 8));
    int16_t stride = (int16_t)surface->stride;
    int16_t vis_w = sprite_w;
    int16_t skip_x = 0;
    int16_t vis_h = sprite_h;
    int16_t skip_y = 0;
    int16_t col_start;
    int16_t col_limit;
    int16_t row_start;
    int16_t row_limit;
    uint8_t *dst_base;
    uint8_t *dst_row;
    const uint8_t *src;
    int16_t row;

    /* Horizontal clipping */
    {
        int16_t right_edge = (int16_t)(x_pos + vis_w - 1);
        if (x_pos < 0) {
            vis_w = (int16_t)(vis_w + x_pos);
            skip_x = (int16_t)(-x_pos);
        }
        if (right_edge > right_boundary) {
            vis_w = (int16_t)(vis_w - (right_edge - right_boundary));
        }
    }
    if (vis_w <= 0) {
        return 0;
    }

    col_start = skip_x;
    col_limit = (int16_t)(skip_x + vis_w);

    if (pixel_dir != 1) {
        x_pos = (int16_t)(x_pos + sprite_w - 1);
        col_start = (int16_t)(-(sprite_w - col_limit));
        col_limit = (int16_t)((-col_start) + vis_w);
    }

    /* Vertical clipping */
    {
        int16_t bottom_edge = (int16_t)(y_pos + vis_h - 1);
        if (y_pos < 0) {
            vis_h = (int16_t)(vis_h + y_pos);
            skip_y = (int16_t)(-y_pos);
        }
        if (bottom_edge > bottom_boundary) {
            vis_h = (int16_t)(vis_h - (bottom_edge - bottom_boundary));
        }
    }
    if (vis_h <= 0) {
        return 0;
    }

    row_start = skip_y;
    row_limit = (int16_t)(skip_y + vis_h);

    dst_base = dos_make_far_ptr(surface->data_segment, surface->data_offset);
    dst_row = dst_base + (int32_t)(y_pos + row_start) * (int32_t)stride + (int32_t)x_pos + (int32_t)col_start;
    src = dos_make_far_ptr(pixel_seg, pixel_off);

    {
        int16_t effective_col_start = (int16_t)(col_start * pixel_dir);

        for (row = 0; row < row_limit; ++row) {
            int16_t end_of_row = 0;

            if (row >= row_start) {
                uint8_t *dst_px = dst_row;
                int16_t col = 0;
                uint8_t mode_byte = *src++;

                if (mode_byte == 0xFFu) {
                    end_of_row = -1;
                } else if (mode_byte == 0xFDu) {
                    /* Pure RLE-pair row */
                    while (col < col_limit) {
                        uint8_t run_len = *src++;
                        uint8_t pixel;
                        if (run_len == 0xFFu) {
                            end_of_row = -1;
                            break;
                        }
                        pixel = *src++;
                        while (run_len > 0) {
                            if (col >= effective_col_start && col < col_limit) {
                                if (pixel != 0xFDu) {
                                    *dst_px = pixel;
                                }
                                dst_px += pixel_dir;
                            }
                            ++col;
                            --run_len;
                        }
                    }
                } else {
                    /* Mixed literal + 0xFE RLE row */
                    while (col < col_limit) {
                        uint8_t cmd = *src++;
                        if (cmd == 0xFFu) {
                            end_of_row = -1;
                            break;
                        }
                        if (cmd == 0xFEu) {
                            uint8_t run_len = *src++;
                            uint8_t pixel = *src++;
                            while (run_len > 0) {
                                if (col >= effective_col_start && col < col_limit) {
                                    if (pixel != 0xFDu) {
                                        *dst_px = pixel;
                                    }
                                    dst_px += pixel_dir;
                                }
                                ++col;
                                --run_len;
                            }
                        } else {
                            if (col >= effective_col_start && col < col_limit) {
                                if (cmd != 0xFDu) {
                                    *dst_px = cmd;
                                }
                                dst_px += pixel_dir;
                            }
                            ++col;
                        }
                    }
                }

                dst_row += stride;
            }

            if (end_of_row != -1) {
                while (*src++ != 0xFFu) {}
            }
        }
    }

    return 0;
}

int16_t draw_sprite_clipped(
    uint8_t sprite_index,
    uint8_t x_pos,
    uint8_t buffer_desc,
    uint8_t y_pos,
    uint8_t dest_off,
    uint8_t dest_seg
) {
    struct Seg003SurfaceDesc surface;
    (void)buffer_desc;
    if (seg003_reg_descriptor != 0) {
        surface.height = (uint16_t)seg003_reg_descriptor[0];
        surface.stride = (uint16_t)seg003_reg_descriptor[1];
        surface.data_offset = (uint16_t)seg003_reg_descriptor[2];
        surface.data_segment = (uint16_t)seg003_reg_descriptor[3];
    } else {
        surface = seg003_back_surface;
    }
    return seg003_draw_sprite_clipped_impl(
        (int16_t)sprite_index,
        (int16_t)x_pos,
        &surface,
        (int16_t)y_pos,
        (uint16_t)dest_off,
        (uint16_t)dest_seg
    );
}

/* 112. draw_sprite_scaled (0x0C564)
 * Draws an RLE-compressed sprite scaled to `scale_pct` (0..100%) using a
 * Bresenham row/column visibility table, centered horizontally and anchored at
 * the bottom edge (`y_pos`), with clipping and optional horizontal mirroring. */
static int16_t seg003_draw_sprite_scaled_impl(
    int16_t sprite_index,
    int16_t x_pos,
    const struct Seg003SurfaceDesc *surface,
    int16_t scale_pct,
    int16_t y_pos,
    uint16_t table_off,
    uint16_t table_seg
) {
    uint8_t visibility[320];
    int16_t right_boundary = (int16_t)(surface->stride - 1u);
    int16_t bottom_boundary = (int16_t)(surface->height - 1u);
    int16_t pixel_dir = (sprite_index < 0) ? -1 : 1;
    uint16_t clean_idx = (uint16_t)(sprite_index & 0x7FFF);
    const uint8_t *hdr = dos_make_far_ptr(
        table_seg,
        (uint16_t)(table_off + clean_idx * 12u + 54u)
    );
    uint16_t pixel_off = (uint16_t)((uint16_t)hdr[0] | ((uint16_t)hdr[1] << 8));
    uint16_t pixel_seg = (uint16_t)((uint16_t)hdr[2] | ((uint16_t)hdr[3] << 8));
    int16_t sprite_w = (int16_t)((uint16_t)hdr[8] | ((uint16_t)hdr[9] << 8));
    int16_t sprite_h = (int16_t)((uint16_t)hdr[10] | ((uint16_t)hdr[11] << 8));
    int16_t max_dim = (sprite_w > sprite_h) ? sprite_w : sprite_h;
    int16_t stride = (int16_t)surface->stride;
    int16_t scaled_w = 0;
    int16_t scaled_h = 0;
    int16_t accum = 50;
    int16_t vis_w;
    int16_t skip_x = 0;
    int16_t vis_h;
    int16_t skip_y = 0;
    int16_t col_start;
    int16_t col_limit;
    int16_t row_start;
    int16_t row_limit;
    uint8_t *dst_base;
    uint8_t *dst_row;
    const uint8_t *src;
    int16_t idx;

    if (max_dim > 320) {
        max_dim = 320;
    }

    /* Build Bresenham visibility mask for both rows and columns. */
    for (idx = 0; idx < max_dim; ++idx) {
        accum = (int16_t)(accum + scale_pct);
        if (accum >= 100) {
            visibility[idx] = 0xFFu;
            accum = (int16_t)(accum - 100);
            if (idx < sprite_w) {
                ++scaled_w;
            }
            if (idx < sprite_h) {
                ++scaled_h;
            }
        } else {
            visibility[idx] = 0;
        }
    }

    /* Center horizontally and anchor bottom at y_pos. */
    x_pos = (int16_t)(x_pos - (int16_t)((uint16_t)scaled_w >> 1));
    y_pos = (int16_t)(y_pos - scaled_h + 1);

    /* Horizontal clipping with scaled width */
    vis_w = scaled_w;
    {
        int16_t right_edge = (int16_t)(x_pos + vis_w - 1);
        if (x_pos < 0) {
            vis_w = (int16_t)(vis_w + x_pos);
            skip_x = (int16_t)(-x_pos);
        }
        if (right_edge > right_boundary) {
            vis_w = (int16_t)(vis_w - (right_edge - right_boundary));
        }
    }
    if (vis_w <= 0) {
        return 0;
    }

    col_start = skip_x;
    col_limit = (int16_t)(skip_x + vis_w);

    if (pixel_dir != 1) {
        x_pos = (int16_t)(x_pos + scaled_w - 1);
        col_start = (int16_t)(-(scaled_w - col_limit));
        col_limit = (int16_t)((-col_start) + vis_w);
    }

    /* Vertical clipping with scaled height */
    vis_h = scaled_h;
    {
        int16_t bottom_edge = (int16_t)(y_pos + vis_h - 1);
        if (y_pos < 0) {
            vis_h = (int16_t)(vis_h + y_pos);
            skip_y = (int16_t)(-y_pos);
        }
        if (bottom_edge > bottom_boundary) {
            vis_h = (int16_t)(vis_h - (bottom_edge - bottom_boundary));
        }
    }
    if (vis_h <= 0) {
        return 0;
    }

    row_start = skip_y;
    row_limit = (int16_t)(skip_y + vis_h);

    dst_base = dos_make_far_ptr(surface->data_segment, surface->data_offset);
    dst_row = dst_base + (int32_t)(y_pos + row_start) * (int32_t)stride + (int32_t)x_pos + (int32_t)col_start;
    src = dos_make_far_ptr(pixel_seg, pixel_off);

    {
        int16_t effective_col_start = (int16_t)(col_start * pixel_dir);
        int16_t scaled_row = -1;
        int16_t src_row;

        for (src_row = 0; src_row < sprite_h; ++src_row) {
            int16_t end_of_row = 0;

            if (visibility[src_row] != 0) {
                ++scaled_row;
                if (scaled_row >= row_limit) {
                    break;
                }
                if (scaled_row >= row_start) {
                    uint8_t *dst_px = dst_row;
                    int16_t src_col = 0;
                    int16_t scaled_col = 0;
                    uint8_t mode_byte = *src++;

                    if (mode_byte == 0xFFu) {
                        end_of_row = -1;
                    } else if (mode_byte == 0xFDu) {
                        /* Pure RLE-pair row with per-column scaling */
                        while (scaled_col < col_limit) {
                            uint8_t run_len = *src++;
                            uint8_t pixel;
                            if (run_len == 0xFFu) {
                                end_of_row = -1;
                                break;
                            }
                            pixel = *src++;
                            while (run_len > 0) {
                                if (src_col < 320 && visibility[src_col] != 0) {
                                    if (scaled_col >= effective_col_start && scaled_col < col_limit) {
                                        if (pixel != 0xFDu) {
                                            *dst_px = pixel;
                                        }
                                        dst_px += pixel_dir;
                                    }
                                    ++scaled_col;
                                }
                                ++src_col;
                                --run_len;
                            }
                        }
                    } else {
                        /* Mixed literal + 0xFE RLE row with per-column scaling */
                        while (scaled_col < col_limit) {
                            uint8_t cmd = *src++;
                            if (cmd == 0xFFu) {
                                end_of_row = -1;
                                break;
                            }
                            if (cmd == 0xFEu) {
                                uint8_t run_len = *src++;
                                uint8_t pixel = *src++;
                                while (run_len > 0) {
                                    if (src_col < 320 && visibility[src_col] != 0) {
                                        if (scaled_col >= effective_col_start && scaled_col < col_limit) {
                                            if (pixel != 0xFDu) {
                                                *dst_px = pixel;
                                            }
                                            dst_px += pixel_dir;
                                        }
                                        ++scaled_col;
                                    }
                                    ++src_col;
                                    --run_len;
                                }
                            } else {
                                if (src_col < 320 && visibility[src_col] != 0) {
                                    if (scaled_col >= effective_col_start && scaled_col < col_limit) {
                                        if (cmd != 0xFDu) {
                                            *dst_px = cmd;
                                        }
                                        dst_px += pixel_dir;
                                    }
                                    ++scaled_col;
                                }
                                ++src_col;
                            }
                        }
                    }

                    dst_row += stride;
                }
            }

            if (end_of_row != -1) {
                while (*src++ != 0xFFu) {}
            }
        }
    }

    return 0;
}

int16_t draw_sprite_scaled(
    uint8_t sprite_index,
    uint8_t x_pos,
    uint8_t buffer_desc,
    uint8_t scale_pct,
    uint8_t y_pos,
    uint8_t dest_off,
    uint8_t dest_seg
) {
    struct Seg003SurfaceDesc surface;
    (void)buffer_desc;
    if (seg003_reg_descriptor != 0) {
        surface.height = (uint16_t)seg003_reg_descriptor[0];
        surface.stride = (uint16_t)seg003_reg_descriptor[1];
        surface.data_offset = (uint16_t)seg003_reg_descriptor[2];
        surface.data_segment = (uint16_t)seg003_reg_descriptor[3];
    } else {
        surface = seg003_back_surface;
    }
    return seg003_draw_sprite_scaled_impl(
        (int16_t)sprite_index,
        (int16_t)x_pos,
        &surface,
        (int16_t)scale_pct,
        (int16_t)y_pos,
        (uint16_t)dest_off,
        (uint16_t)dest_seg
    );
}
