/* VROOMM module 30 — VGA palette fades/calibration, tile debug labels, and resource loaders (1,744 bytes).
 * Portable C89/C99 source; original byte-verified CASM disassembly remains in ovl_30.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* Module-local data symbols (original DS offsets noted in comments). */
extern uint8_t ovl30_tile_shift;                 /* DS:0x0184 */
extern int16_t ovl30_word_0184;                  /* DS:0x0184 */
extern int16_t ovl30_word_0800;                  /* DS:0x0800 */
extern int16_t ovl30_word_0802;                  /* DS:0x0802 */
extern int16_t ovl30_word_0804;                  /* DS:0x0804 */
extern int16_t ovl30_word_0806;                  /* DS:0x0806 */
extern uint16_t ovl30_palette_update_active;     /* DS:0x0808 */
extern uint16_t ovl30_use_fast_ports;            /* DS:0x080A */
extern uint16_t ovl30_font_offset;               /* DS:0x089E */
extern uint16_t ovl30_font_segment;              /* DS:0x08A0 */
extern uint16_t ovl30_label_surface_descriptor;  /* DS:0x25AC */
extern uint16_t ovl30_label_surface_words[4];    /* DS:0x25AC */
extern uint8_t ovl30_debug_file[7];              /* DS:0x25B4 */
extern uint8_t ovl30_debug_section[6];           /* DS:0x25BB */
extern uint8_t ovl30_log_create_mode[3];         /* DS:0x25C1 */
extern uint8_t ovl30_log_create_filename[12];    /* DS:0x25C4 */
extern uint8_t ovl30_log_append_mode[3];         /* DS:0x25D0 */
extern uint8_t ovl30_log_append_filename[12];    /* DS:0x25D3 */
extern uint8_t ovl30_log_format[17];             /* DS:0x25DF */
extern uint8_t ovl30_log_written;                /* DS:0x25F0 */
extern uint8_t ovl30_palette_mode[4];            /* DS:0x25F2 */
extern uint8_t ovl30_cycle_mode[3];              /* DS:0x25F6 */
extern uint8_t ovl30_cycle_filename[10];         /* DS:0x25F9 */
extern uint16_t ovl30_loaded_segment;            /* DS:0x2604 */
extern int16_t ovl30_use_literal_path;           /* DS:0x2606 */
extern int16_t ovl30_tile_width;                 /* DS:0x5AD4 */
extern int16_t ovl30_tile_height;                /* DS:0x8326 */
extern int16_t ovl30_word_832a;                  /* DS:0x832A */
extern int16_t ovl30_word_832c;                  /* DS:0x832C */
extern uint16_t ovl30_cycle_table_header;        /* DS:0x929E */
extern uint8_t ovl30_cycle_table[34];            /* DS:0x929E */
extern int32_t ovl30_debug_value_x;              /* DS:0x9CB0 */
extern int32_t ovl30_debug_value_y;              /* DS:0x9CB4 */
extern int32_t ovl30_debug_value_z;              /* DS:0x9CB8 */
extern uint8_t ovl30_vga_fade_source_palette[768]; /* Original VRAM A000:FC00 */

/* Module-local helper prototypes and external resident entries. */
extern void ovl30_format_path(uint8_t *destination, uint8_t *source);
extern uint16_t ovl30_load_segment(uint8_t *path);
extern int16_t ovl30_dispatch_resource(int16_t selector, int16_t arg5, int16_t arg4, int16_t arg3, int16_t arg2, int16_t arg1, int16_t arg0);
extern void ovl30_set_palette(uint8_t *palette);
extern int16_t ovl30_check_viewport(int16_t x, int16_t y);
extern int16_t ovl30_measure_text(int16_t spacing, uint8_t *text, uint16_t font_offset, uint16_t font_segment);
extern void ovl30_fill_rect(int16_t x, int16_t y, int16_t width, int16_t color, int16_t height, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);
extern void ovl30_set_text_colors(int16_t bg_color, int16_t fg_color, int16_t shadow_color, int16_t highlight_color);
extern struct CrtStream *ovl30_fopen(uint8_t *filename, uint8_t *mode);
extern int16_t ovl30_close_stream(struct CrtStream *stream);
extern void ovl30_render_text(uint16_t *surface, int16_t x, int16_t y, int16_t spacing, uint8_t *text, uint16_t font_offset, uint16_t font_segment);
extern void ovl30_log_printf(struct CrtStream *stream, uint8_t *format, int16_t a, int16_t b, int16_t c, int16_t d);
extern struct CrtStream *ovl30_open_stream(uint8_t *mode, uint8_t *filename);
extern int16_t ovl30_request_debug_section(uint8_t *section, uint8_t *file, uint16_t variant);
extern void ovl30_atexit_push_or_dispatch(int16_t flag);

/* Forward declarations for module-local calls. */
void ovl30_read_vga_palette(uint8_t *palette);
void ovl30_prepare_palette_delta(const uint8_t *source, uint8_t *destination, int16_t shift_count);
void ovl30_release_loaded_segment(void);

/* Latch and read the 16-bit PIT channel 0 counter (ports 0x43/0x40). */
static uint16_t ovl30_read_pit_counter(void) {
    uint8_t lo;
    uint8_t hi;
    casm_out8(0x43, 0);
    lo = casm_in8(0x40);
    hi = casm_in8(0x40);
    return (uint16_t)((uint16_t)lo | ((uint16_t)hi << 8));
}

/* Measure PIT ticks elapsed while uploading `color_count` VGA DAC RGB triplets
 * starting at `first_color` from `palette`. */
uint16_t ovl30_measure_palette_upload(int16_t color_count, int16_t first_color, const uint8_t *palette) {
    int16_t first_byte = first_color * 3;
    int16_t byte_count = color_count * 3;
    const uint8_t *src = palette + first_byte;
    uint16_t start_ticks;
    uint16_t end_ticks;
    int16_t i;

    casm_cli();
    start_ticks = ovl30_read_pit_counter();
    casm_out8(0x03C8, (uint8_t)first_color);
    for (i = 0; i < byte_count; ++i) {
        casm_out8(0x03C9, src[i]);
    }
    end_ticks = ovl30_read_pit_counter();
    casm_sti();
    return (uint16_t)(start_ticks - end_ticks);
}

/* Calibrate how many VGA palette colors can be uploaded during vertical retrace. */
void ovl30_calibrate_retrace_budget(void) {
    uint8_t palette[768];
    int16_t color_count;
    int16_t attempt_count;
    int16_t within_budget;
    int16_t upload_ticks;
    int16_t step_size;
    uint16_t total_ticks = 0;
    int16_t sample;

    ovl30_use_fast_ports = 0;
    for (sample = 0; sample < 32; ++sample) {
        uint16_t start_ticks;
        uint16_t end_ticks;
        casm_cli();
        while ((casm_in8(0x03DA) & 0x08) != 0) {}
        while ((casm_in8(0x03DA) & 0x08) == 0) {}
        start_ticks = ovl30_read_pit_counter();
        while ((casm_in8(0x03DA) & 0x08) != 0) {}
        end_ticks = ovl30_read_pit_counter();
        casm_sti();
        total_ticks = (uint16_t)(total_ticks + (uint16_t)(start_ticks - end_ticks));
    }

    ovl30_word_0802 = (int16_t)(total_ticks >> 5);
    ovl30_read_vga_palette(palette);

    step_size = 64;
    color_count = 128;
    within_budget = 0;
    attempt_count = 0;

    while ((step_size > 2 || within_budget == 0) && attempt_count < 64) {
        upload_ticks = (int16_t)ovl30_measure_palette_upload(color_count, 0, palette);
        if ((uint16_t)ovl30_word_0802 >= (uint16_t)upload_ticks) {
            color_count += step_size;
            if (color_count > 256) {
                color_count = 256;
            }
            within_budget = 1;
        } else {
            color_count -= step_size;
            if (color_count < 1) {
                color_count = 1;
            }
            within_budget = 0;
        }
        if (step_size > 2) {
            step_size >>= 1;
        }
        ++attempt_count;
    }

    if (within_budget == 0) {
        ovl30_word_0804 = 32;
    } else {
        ovl30_word_0804 = (int16_t)(color_count * 14);
    }
    ovl30_word_0806 = (int16_t)(ovl30_word_0804 * 3);
    ovl30_word_0800 = 1;
}

void ovl30_draw_tile_label(int16_t tile_x, int16_t tile_y, int16_t label_value, int16_t text_color) {
    uint8_t label[80];
    int16_t screen_x;
    int16_t screen_y;
    int16_t label_width;
    uint8_t shift_count;

    if (ovl30_check_viewport(tile_x, tile_y) == 0) {
        return;
    }
    screen_x = (int16_t)((int32_t)(ovl30_word_832a - viewport_left + tile_x) * ovl30_tile_width);
    screen_y = (int16_t)((int32_t)(ovl30_word_832c - viewport_top + tile_y) * ovl30_tile_height) + 8;

    label[0] = 0;
    append_int_to_buf(label, label_value);
    label_width = (int16_t)(ovl30_measure_text(0, label, ovl30_font_offset, ovl30_font_segment) + 1);

    shift_count = ovl30_tile_shift;
    screen_x += (int16_t)(7 >> shift_count);
    screen_y += (int16_t)(6 >> shift_count);

    if (ovl30_word_0184 == 0) {
        ovl30_fill_rect(
            (int16_t)(screen_x - 1),
            (int16_t)(screen_y - 1),
            label_width,
            0,
            7,
            ovl30_label_surface_words[0],
            ovl30_label_surface_words[1],
            ovl30_label_surface_words[2],
            ovl30_label_surface_words[3]
        );
    }
    ovl30_set_text_colors(-1, text_color, text_color, text_color);
    ovl30_render_text(&ovl30_label_surface_descriptor, screen_x, screen_y, 0, label, ovl30_font_offset, ovl30_font_segment);
}

void ovl30_show_debug_dialog(uint8_t *message, int16_t x, int16_t y, int16_t z) {
    ovl_23_thunk_0416(0, message);
    ovl30_debug_value_x = (int32_t)x;
    ovl30_debug_value_y = (int32_t)y;
    ovl30_debug_value_z = (int32_t)z;
    ovl30_request_debug_section(ovl30_debug_section, ovl30_debug_file, 0);
}

void ovl30_write_debug_log(int16_t a, int16_t b, int16_t c, int16_t d) {
    struct CrtStream *stream;

    if (ovl30_log_written == 0) {
        stream = ovl30_fopen(ovl30_log_create_filename, ovl30_log_create_mode);
    } else {
        stream = ovl30_fopen(ovl30_log_append_filename, ovl30_log_append_mode);
    }
    if (stream != 0) {
        ovl30_log_written = 1;
        ovl30_log_printf(stream, ovl30_log_format, a, b, c, d);
        ovl30_close_stream(stream);
    }
}

int16_t ovl30_read_palette_file(uint8_t *filename, uint8_t *destination) {
    int16_t status = 1;
    uint8_t palette[768];
    struct CrtStream *stream;

    stream = ovl30_open_stream(ovl30_palette_mode, filename);
    if (stream != 0) {
        if (crt_fread(palette, 768, 1, stream) != 0) {
            casm_memcpy_bytes(destination, palette, 768);
            status = 0;
        }
        file_close_impl(stream);
    }
    return status;
}

/* Compute per-channel fade step deltas: rounded right shift, clamped to >= 1. */
void ovl30_prepare_palette_delta(const uint8_t *source, uint8_t *destination, int16_t shift_count) {
    uint8_t shift = (uint8_t)shift_count;
    int16_t i;

    for (i = 0; i < 768; ++i) {
        uint8_t val = source[i];
        uint8_t carry = (shift > 0 && shift <= 8) ? (uint8_t)((val >> (shift - 1)) & 1u) : 0u;
        uint8_t step = (uint8_t)((val >> shift) + carry);
        if (step == 0) {
            step = 1;
        }
        destination[i] = step;
    }
}

/* Smoothly fade `palette` out to black, pacing frames by `frame_delay` vsync ticks. */
void ovl30_fade_palette_out(int16_t frame_delay, uint8_t *palette) {
    uint8_t palette_delta[768];
    int16_t colors_remaining;
    int32_t deadline;
    int16_t i;

    raw_timer_tick_hi = 0;
    raw_timer_tick_lo = 0;
    ovl30_prepare_palette_delta(palette, palette_delta, 3);

    do {
        colors_remaining = 0;
        deadline = (int32_t)get_vsync_timer_count() + (int32_t)frame_delay;
        for (i = 0; i < 768; ++i) {
            uint8_t cur = palette[i];
            uint8_t delta = palette_delta[i];
            if (cur >= delta) {
                cur = (uint8_t)(cur - delta);
            } else {
                cur = 0;
            }
            palette[i] = cur;
            if (cur != 0) {
                colors_remaining = 1;
            }
        }
        ovl30_set_palette(palette);
        while ((int32_t)get_vsync_timer_count() < deadline) {}
    } while (colors_remaining != 0);
}

/* Smoothly fade `palette` up toward the saved target palette in `ovl30_vga_fade_source_palette`. */
void ovl30_fade_palette_in_local(int16_t frame_delay, uint8_t *palette) {
    uint8_t palette_delta[768];
    int16_t colors_remaining;
    int32_t deadline;
    int16_t i;

    raw_timer_tick_hi = 0;
    raw_timer_tick_lo = 0;
    ovl30_prepare_palette_delta(ovl30_vga_fade_source_palette, palette_delta, 3);

    do {
        colors_remaining = 0;
        deadline = (int32_t)get_vsync_timer_count() + (int32_t)frame_delay;
        for (i = 0; i < 768; ++i) {
            uint8_t target = ovl30_vga_fade_source_palette[i];
            uint8_t next = (uint8_t)(palette[i] + palette_delta[i]);
            if (next > target) {
                next = target;
            } else {
                colors_remaining = 1;
            }
            palette[i] = next;
        }
        ovl30_set_palette(palette);
        while ((int32_t)get_vsync_timer_count() < deadline) {}
    } while (colors_remaining != 0);
}

void ovl30_load_cycle_table(void) {
    struct CrtStream *stream;

    ovl30_cycle_table_header = 0;
    stream = ovl30_open_stream(ovl30_cycle_mode, ovl30_cycle_filename);
    if (stream != 0) {
        crt_fread(ovl30_cycle_table, 34, 1, stream);
        ovl30_close_stream(stream);
    }
}

void ovl30_release_loaded_segment(void) {
    if (ovl30_loaded_segment != 0) {
        ovl30_atexit_push_or_dispatch(0);
        set_word_92F6(0);
        overlay_dispatch();
        free_dos_memory(ovl30_loaded_segment);
        init_interrupt_vectors();
    }
    ovl30_loaded_segment = 0;
}

uint16_t ovl30_load_dispatch_resource(
    int16_t selector,
    int16_t replacement,
    uint8_t *path_template,
    int16_t arg0,
    int16_t arg1,
    int16_t arg2,
    int16_t arg3,
    int16_t arg4,
    int16_t arg5
) {
    uint8_t path[80];
    uint8_t expanded[80];
    uint8_t *cursor;
    uint16_t segment;

    crt_strcpy(path, path_template);
    for (cursor = path; *cursor != 0; ++cursor) {
        if (*cursor == '#') {
            *cursor = (uint8_t)replacement;
        }
    }

    if (ovl30_use_literal_path != 0) {
        crt_strcpy(expanded, path);
    } else {
        ovl30_format_path(expanded, path);
    }

    ovl30_release_loaded_segment();
    segment = ovl30_load_segment(expanded);
    ovl30_loaded_segment = segment;
    if (segment != 0) {
        copy_interrupt_vectors(segment);
        if (ovl30_dispatch_resource(selector, arg5, arg4, arg3, arg2, arg1, arg0) != 0) {
            while (ovl30_dispatch_resource(selector, arg5, arg4, arg3, arg2, arg1, arg0) != 0) {}
        }
    } else {
        init_interrupt_vectors();
    }
    set_word_92F6(ovl30_loaded_segment);
    return ovl30_loaded_segment;
}

/* Read all 256 VGA DAC RGB entries (768 bytes) in 64-byte vertical-retrace bursts. */
void ovl30_read_vga_palette(uint8_t *palette) {
    int16_t remaining = 768;
    int16_t offset = 0;

    ovl30_palette_update_active = 1;
    casm_out8(0x03C7, 0);

    while (remaining > 0) {
        int16_t chunk = remaining > 64 ? 64 : remaining;
        int16_t i;

        while ((casm_in8(0x03DA) & 0x08) != 0) {}
        while ((casm_in8(0x03DA) & 0x08) == 0) {}

        casm_cli();
        for (i = 0; i < chunk; ++i) {
            palette[offset + i] = casm_in8(0x03C9);
        }
        casm_sti();

        offset += chunk;
        remaining -= chunk;
    }

    palette_update_active = 0;
}
