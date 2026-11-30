/* Resident segment 4 (seg004, CS 0x0D1D, image offsets 0x0C832..0x0F66F)
 * of VICEROY.EXE (Sid Meier's Colonization, 1994, MicroProse).
 *
 * True single-source C99: compiled directly by CASM v2 into byte-identical
 * VICEROY.EXE (with raw/CRT assembly fragments included under __CASM__)
 * AND by 64-bit Clang (-std=c99) for native/test targets. */

#ifndef __CASM__
#include "../overlays/portable_casm.h"
#include "../overlays/overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#ifndef __CASM__
#include "../defs/ds_accessors.h"
#endif

#ifdef __CASM__

/* @casm-mem addr=0x83AA */
extern uint16_t bios_video_mode;
/* @casm-struct size=8 */
struct CrtStream {
  /* @casm-field offset=0x00 size=2 */
  uint8_t *current;
  /* @casm-field offset=0x02 size=2 */
  uint16_t remaining;
  /* @casm-field offset=0x04 size=2 */
  uint8_t *base;
  /* @casm-field offset=0x06 size=1 */
  uint8_t flags;
  /* @casm-field offset=0x07 size=1 */
  uint8_t handle;
};
/* @casm-stub addr=0x0D1D:0x04AE */
extern struct CrtStream *file_open_impl(uint8_t *filename, int8_t *mode, uint16_t access_arg);
/* @casm-struct size=4 */
struct CrtForwardWords {
  /* @casm-field offset=0x00 size=2 */
  uint16_t first;
  /* @casm-field offset=0x02 size=2 */
  uint16_t second;
};
/* @casm-stub addr=0x0D1D:0x0A3E */
extern void crt_forward_words_impl(uint16_t stream, uint16_t first, uint16_t second, uint16_t mode);
/* @casm-stub addr=0x0D1D:0x2406 cc=far-caller */
extern int16_t crt_configure_buffer(struct CrtStream *stream, uint8_t *buffer, int16_t mode, uint16_t size);
/* @casm-stub addr=0x0D1D:0x03D0 reg-args=ax */
extern void putenv_stack_check(uint16_t mode);
/* @casm-stub addr=0x0D1D:0x2586 */
extern int16_t putenv_worker(uint16_t first, uint16_t second, uint16_t environment);

#else /* Host 64-bit C99 */



int16_t set_video_mode(int16_t mode, int16_t do_bios_call);
struct CrtStream *fwd_04AE_with_zero(uint8_t *filename, int8_t *mode);
uint8_t *crt_strcat(uint8_t *destination, uint8_t *source);
int16_t crt_strcmp(uint8_t *left, uint8_t *right);
int16_t crt_strncmp(uint8_t *s1, uint8_t *s2, uint16_t n);
int16_t char_to_index(int16_t ch);
int16_t crt_toupper_check(int16_t ch);
int16_t crt_atol_wrapper(struct CrtStream *stream, int32_t *result);
void crt_fwrite_wrapper(uint16_t stream, struct CrtForwardWords *pair);
int16_t crt_fopen_mode(struct CrtStream *stream, uint8_t *buffer);
int16_t crt_stricmp(uint8_t *s1, uint8_t *s2);
int16_t crt_strnicmp(uint8_t *s1, uint8_t *s2, uint16_t n);
uint8_t *crt_strupr(uint8_t *text);
uint8_t *crt_memcpy(uint8_t *destination, uint8_t *source, uint16_t count);
uint8_t *crt_memset_and_labs(uint8_t *destination, int16_t value, uint16_t count);
int16_t crt_putenv(int16_t p1, int16_t p2);
uint32_t crt_lmul(uint16_t a_low, uint16_t a_high, uint16_t b_low, uint16_t b_high);
uint8_t far *crt_far_memcpy(uint8_t far *dst, uint8_t far *src, uint16_t n);
uint8_t far *crt_far_strchr_and_helpers(uint8_t far *text, int16_t character);
uint8_t far *crt_far_strrchr(uint8_t far *text, int16_t character);
uint8_t far *crt_far_strupr(uint8_t far *text);
uint16_t crt_far_strlen_and_helpers(uint8_t far *text);
uint8_t far *crt_far_strcat(uint8_t far *destination, uint8_t far *source);
uint8_t far *crt_far_memset(uint8_t far *destination, int16_t value, uint16_t count);

/* Resident segment 4 (0x0C832..0x0F695) — Sprite blitters, insertion sort,
 * VGA framebuffer/retrace utilities, and Borland/Microsoft C runtime library
 * (startup, exit, stdio, string/far-string ops, math, DOS I/O, printf core,
 * heap growth, atol/itoa/ltoa, ftell, setvbuf).
 *
 * Complete 64-bit portable C99 standalone source covering all 81 included
 * routines and both inline data blocks from src/viceroy/seg004.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* =========================================================================
 * Local structured types for seg004 graphics and CRT runtime internals
 * ========================================================================= */

struct Seg004Surface {
    int16_t height;
    int16_t stride;
    uint8_t *pixels;
};

struct Seg004SpriteEntry {
    uint8_t *pixels;
    int16_t origin_x;
    int16_t origin_y;
    int16_t width;
    int16_t height;
};

struct Seg004SpriteTable {
    uint8_t header[54];
    struct Seg004SpriteEntry entries[1];
};

struct Seg004HeapDescriptor {
    uint16_t segment;       /* +0x00: arena segment */
    uint16_t flags;         /* +0x02: bit 0 = growable, bit 2 = near/DGROUP */
    uint16_t limit_offset;  /* +0x04: current top offset */
    uint16_t base_offset;   /* +0x06: first block offset */
    uint16_t rover_offset;  /* +0x08: search rover offset */
    uint16_t end_offset;    /* +0x0A: sentinel block offset */
};

/* =========================================================================
 * External DS/CS/hardware globals (original segment offsets noted)
 * ========================================================================= */

/* Inline data block 1: 20-byte zero-filled BSS pad between calc_vga_offset
 * (0x0D1BF) and vga_retrace_delay (0x0D1E6). */
uint8_t seg004_bss_pad[20]; /* CS:0x0D1D2..0x0D1E5 */

/* Video and VGA hardware state */
extern uint16_t bios_video_mode;                  /* DS:0x83AA */
extern uint8_t seg004_vga_framebuffer[64000];     /* VRAM A000:0000 */
extern volatile uint8_t seg004_bios_motor_flag;   /* BDA 0000:0440 */
extern uint16_t seg004_vga_cal_iters;             /* CS:0x0012 (0x0D1E2) */
extern uint16_t seg004_vga_cal_ratio;             /* CS:0x0014 (0x0D1E4) */
extern uint8_t seg004_ds_memory[];                /* DS:0x0000 base */
extern uint8_t seg004_null_guard_area[0x42];      /* DS:0x0000..0x0041 */

/* PSP and DOS environment state */
extern uint16_t seg004_psp_top_paragraph;         /* PSP:0x0002 */
extern uint16_t seg004_psp_env_segment;           /* PSP:0x002C */
extern uint8_t seg004_psp_cmd_tail[128];          /* PSP:0x0081 */
extern uint8_t seg004_env_block[];                /* DOS environment block */

/* CRT startup, stack, heap, and termination state */
extern uint16_t seg004_crt_sp_initial;            /* DS:0x2772 */
extern void (*seg004_crt_exit_vector)(int16_t);   /* DS:0x2774 */
extern uint16_t seg004_crt_stack_limit;           /* DS:0x2776 */
extern struct Seg004HeapDescriptor seg004_near_heap; /* DS:0x2778 */
extern uint16_t seg004_near_heap_max_limit;       /* DS:0x2776 (desc[-2]) */
extern uint8_t seg004_c_file_info_prefix[13];     /* DS:0x2790 ("_C_FILE_INFO=") */
extern void (*seg004_saved_int0_vector)(void);    /* DS:0x279E..0x27A0 */
extern uint16_t crt_errno_word;                   /* DS:0x27AC */
extern uint16_t seg004_psp_segment;               /* DS:0x27B2 */
extern uint16_t crt_startup_dos_version;          /* DS:0x27B4 */
extern uint8_t crt_dos_major_version;             /* DS:0x27B4 */
extern uint8_t crt_dos_error_byte;                /* DS:0x27B7 */
extern uint16_t crt_dos_handle_limit;             /* DS:0x27B9 */
extern uint8_t crt_handle_flags[20];              /* DS:0x27BB */
extern uint16_t crt_startup_argc;                 /* DS:0x27CF */
extern uint8_t **crt_startup_argv;                /* DS:0x27D1 */
extern uint8_t **crt_environment_vector;          /* DS:0x27D3 */
extern uint16_t crt_environment_vector_offset;    /* DS:0x27D3 */
extern uint8_t *seg004_argv0_string;              /* DS:0x27D5..0x27D7 */
extern uint8_t seg004_ctrl_break_saved;           /* DS:0x27DC */
extern uint8_t seg004_ctrl_break_irq;             /* DS:0x27DD */
extern void (*seg004_ctrl_break_vector)(void);    /* DS:0x27DE..0x27E0 */
extern uint16_t seg004_stack_overflow_flag;       /* DS:0x27E2 */
extern void (*seg004_stack_overflow_hook)(void);  /* DS:0x27E2..0x27E4 */
extern uint16_t seg004_stack_bottom;              /* DS:0x27E6 */
extern uint8_t seg004_tmp_dir_prefix[2];          /* DS:0x27E8 */
extern uint8_t seg004_tmp_separator[2];           /* DS:0x27EA */
extern void (*seg004_startup_error_hook)(void);   /* DS:0x28F2..0x28F4 */
extern uint8_t seg004_dos_errno_map[20];          /* DS:0x28FA */

/* CRT stdio tables and formatter state */
extern struct CrtStream crt_streams[20];          /* DS:0x290E */
extern struct CrtBufferInfo crt_buffer_info[20];  /* DS:0x29AE */
extern struct CrtStream *crt_last_stream;         /* DS:0x2A4E */
extern struct CrtCachedBuffer crt_cached_standard_buffers[3]; /* DS:0x2A50 */
extern uint8_t seg004_printf_state_table[89];     /* DS:0x2A56 */
extern uint8_t seg004_null_string[7];             /* DS:0x2AAF ("(null)") */
extern uint16_t seg004_null_string_len;           /* DS:0x2AB5 */
extern uint16_t seg004_heap_increment;            /* DS:0x2AB8 */
extern uint16_t crt_stream_counter;               /* DS:0x2AC2 */
extern void (*seg004_fmt_double_hook)(const void *, uint8_t *, int16_t, int16_t, int16_t);      /* DS:0x2AC4 */
extern void (*seg004_fmt_strip_zeros_hook)(uint8_t *);                                          /* DS:0x2AC8 */
extern void (*seg004_fmt_force_point_hook)(uint8_t *);                                          /* DS:0x2AD0 */
extern void (*seg004_fmt_long_double_hook)(const void *, uint8_t *, int16_t, int16_t, int16_t); /* DS:0x2AD8 */

/* CRT hook tables and device names */
extern void (*seg004_preinit_hook)(void);         /* DS:0x2B14 */
extern uint16_t crt_device_hook_signature;        /* DS:0x2B16 */
extern void (*seg004_device_io_hook)(void);       /* DS:0x2B18 */
extern void (*seg004_overlay_error_hook)(uint16_t); /* DS:0x2B1A */
extern void (*seg004_overlay_exit_hook)(void);    /* DS:0x2B1C */
extern int16_t (*seg004_env_mgr_hook)(uint16_t, uint16_t, void *); /* DS:0x2B26..0x2B28 */
extern void *seg004_env_mgr_arg0;                 /* DS:0x2B2A */
extern void *seg004_env_mgr_arg1;                 /* DS:0x2B2E */
extern void (*seg004_init_hooks_begin[])(void);   /* DS:0x2B32 */
extern void (*seg004_init_hooks_end[])(void);     /* DS:0x2B32 */
extern void (*seg004_term_hooks_begin[])(void);   /* DS:0x2B36 */
extern void (*seg004_term_hooks_end[])(void);     /* DS:0x2B36 */
extern uint8_t seg004_device_name_table[];        /* DS:0x2B42 */
extern uint8_t seg004_bss_region[0x7BEA];         /* DS:0x2CC6..0xA8AF */
extern struct CrtStream seg004_sprintf_stream;    /* DS:0x2D30..0x2D37 */
extern void (*seg004_atexit_hooks_begin[])(void); /* DS:0x2D38 */
extern void (*seg004_atexit_hooks_end[])(void);   /* DS:0x2D38 */
extern uint8_t numeric_prefix_char_class[256];    /* ctype classification table */

/* =========================================================================
 * External cross-segment runtime helpers (seg005 / main / DOS)
 * ========================================================================= */

extern int16_t seg004_main_entry(uint16_t argc, uint8_t **argv, uint8_t **envp); /* 0x181F:0x0000 */
extern void seg004_overlay_init_hook(void);                                      /* 0x0D1D:0x128E */
extern void seg004_crt_runtime_init_hook(void);                                  /* 0x0D1D:0x0248 */
extern int16_t seg004_crt_signal_cleanup(void);                                  /* 0x0D1D:0x126A */
extern void seg004_crt_initialize_stream_buffer(struct CrtStream *stream);       /* 0x0F8D2 */
extern void seg004_crt_free_buffer(uint8_t *ptr);                                /* 0x0D1D:0x291C */
extern uint16_t seg004_crt_stack_available(void);                                /* 0x0D1D:0x2902 */
extern uint8_t *seg004_crt_startup_alloc(uint16_t size, uint16_t error_code);    /* 0x0F8AC */
extern uint8_t *seg004_int_to_string_core(uint32_t value, uint8_t *buf, uint16_t radix, uint8_t is_signed); /* 0x0F6F6 */
extern void seg004_heap_scan_stats(struct Seg004HeapDescriptor *desc, uint16_t alloc_size,
                                   uint16_t *out_largest_free, uint16_t *out_total_free,
                                   uint16_t *out_fit_count);                     /* 0x0F696 */
extern uint16_t seg004_heap_available_bytes(struct Seg004HeapDescriptor *desc);  /* 0x0F6E0 */
extern void seg004_dos_terminate(uint8_t exit_code);                             /* INT 21h AH=4Ch */
extern void (*seg004_dos_get_interrupt_vector(uint8_t irq))(void);               /* INT 21h AH=35h */
extern void seg004_dos_set_interrupt_vector(uint8_t irq, void (*handler)(void)); /* INT 21h AH=25h */
extern void seg004_dos_divide_error_handler(void);                               /* CS:0x0213 */
extern uint8_t *seg004_dos_get_dta(void);                                        /* INT 21h AH=2Fh */
extern void seg004_dos_set_dta(uint8_t *dta);                                    /* INT 21h AH=1Ah */
extern int16_t seg004_dos_find_file_int21(uint8_t func, const uint8_t *pattern, uint16_t attrib, uint8_t *out_error);
extern int16_t seg004_dos_delete_int21(const uint8_t *path, uint8_t *out_error);
extern int16_t seg004_dos_close_int21(uint16_t handle, uint8_t *out_error);
extern int32_t seg004_dos_lseek_int21(uint16_t handle, int32_t offset, uint8_t whence, uint8_t *out_error);
extern int16_t seg004_dos_read_int21(uint16_t handle, uint8_t *buf, uint16_t count, uint8_t *out_error);
extern int16_t seg004_dos_write_int21(uint16_t handle, const uint8_t *buf, uint16_t count, uint8_t *out_error);
extern int16_t seg004_dos_ioctl_get_devinfo(uint16_t handle, uint16_t *out_info);
extern int16_t seg004_dos_resize_segment(uint16_t seg, uint16_t paragraphs);

/* =========================================================================
 * Forward declarations for intra-segment calls
 * ========================================================================= */

uint8_t *calc_vga_offset(uint16_t row, uint16_t column);
int16_t crt_fprintf_stderr(uint8_t *format);
int16_t crt_putc_pair(uint16_t character);
int16_t seg004_crt_putc_stream(uint16_t character, struct CrtStream *stream);
int16_t crt_getc_pair(void);
int16_t seg004_crt_getc_stream(struct CrtStream *stream);
int16_t char_to_index(int16_t ch);
int16_t crt_far_stricmp(const uint8_t *left, const uint8_t *right);
int16_t crt_startup_and_argv(void);
uint8_t *crt_lookup_device_name(uint16_t handle);
void crt_write_to_handle_and_io(uint16_t handle);
void crt_stream_free_buffer(struct CrtStream *stream);
int16_t crt_stream_alloc_buffer(struct CrtStream *input_stream);
void crt_stream_flush_check(uint16_t should_reset, struct CrtStream *stream);
int16_t crt_fcloseall(int16_t mode);
int32_t crt_atol(uint8_t *text);
static void seg004_crt_dos_error_to_errno(uint16_t error_word);
static int16_t seg004_dos_read_handle(uint16_t handle, uint8_t *buf, uint16_t count);
static int16_t seg004_dos_write_handle(uint16_t handle, const uint8_t *buf, uint16_t count);
static int32_t seg004_dos_lseek_impl(uint16_t handle, int32_t offset, uint16_t whence);
static uint16_t seg004_near_heap_find_tail(struct Seg004HeapDescriptor *desc);

/* =========================================================================
 * Section 1: Sprite scaling, RLE blitting, sorting, and VGA routines
 *            (0x0C832 .. 0x0D301)
 * ========================================================================= */

/* Portable typed implementation of scale_sprite_entry (0x0C832).
 * Scales sprite width and height by scale_pct / 100 (rounded), and computes
 * destination origin offsets relative to (origin_x, origin_y). */
static int16_t seg004_scale_sprite_entry_impl(
    int16_t sprite_index,
    uint16_t origin_y,
    uint16_t origin_x,
    struct Seg004SpriteEntry *destination,
    uint16_t scale_pct,
    const struct Seg004SpriteTable *source
) {
    const struct Seg004SpriteEntry *src = &source->entries[sprite_index];
    uint16_t scaled_width;
    uint16_t scaled_height;

    scaled_width = (uint16_t)(((uint32_t)(uint16_t)src->width * scale_pct + 50u) / 100u);
    destination->width = (int16_t)scaled_width;

    scaled_height = (uint16_t)(((uint32_t)(uint16_t)src->height * scale_pct + 50u) / 100u);
    destination->height = (int16_t)scaled_height;

    destination->origin_x = (int16_t)(origin_x - (scaled_width >> 1));
    destination->origin_y = (int16_t)(origin_y - scaled_height + 1u);
    return (int16_t)scaled_height;
}

/* ABI entry matching overlay_stubs.h (0x0C832). */
int16_t scale_sprite_entry(
    uint16_t origin_y,
    uint16_t origin_x,
    int16_t arg_2,
    int16_t arg_3,
    int16_t arg_4,
    int16_t arg_5,
    int16_t arg_6
) {
    struct Seg004SpriteEntry *destination =
        (struct Seg004SpriteEntry *)dos_make_far_ptr((uint16_t)arg_3, (uint16_t)arg_2);
    const struct Seg004SpriteTable *source =
        (const struct Seg004SpriteTable *)dos_make_far_ptr((uint16_t)arg_6, (uint16_t)arg_5);
    return seg004_scale_sprite_entry_impl(0, origin_y, origin_x, destination, (uint16_t)arg_4, source);
}

/* Shared helper: skip to the end-of-row sentinel (0xFF) in an RLE stream. */
static const uint8_t *seg004_skip_rle_row(const uint8_t *src, int16_t row_ended) {
    if (row_ended != 0) {
        return src;
    }
    while (*src++ != 0xFFu) {}
    return src;
}

/* Portable typed implementation of blit_sprite_clipped (0x0C896).
 * Blits an RLE-encoded sprite with clipping, optional horizontal mirroring
 * (bit 15 of sprite_index), and background-only compositing (writes only
 * where destination pixel is 0x00). */
static int16_t seg004_blit_sprite_clipped_impl(
    int16_t sprite_index,
    int16_t x_pos,
    int16_t y_pos,
    struct Seg004Surface *surface,
    const struct Seg004SpriteTable *sprites
) {
    int16_t right_boundary = (int16_t)(surface->stride - 1);
    int16_t bottom_boundary = (int16_t)(surface->height - 1);
    int16_t pixel_direction = (sprite_index < 0) ? -1 : 1;
    const struct Seg004SpriteEntry *entry = &sprites->entries[sprite_index & 0x7FFF];
    int16_t sprite_width = entry->width;
    int16_t sprite_height = entry->height;
    int16_t scanline_stride = surface->stride;
    int16_t visible_w = sprite_width;
    int16_t skip_x = 0;
    int16_t right_edge = (int16_t)(x_pos + visible_w - 1);
    int16_t column_start;
    int16_t column_limit;
    int16_t clipped_width;
    int16_t visible_h = sprite_height;
    int16_t skip_y = 0;
    int16_t bottom_edge = (int16_t)(y_pos + visible_h - 1);
    int16_t row_start;
    int16_t row_limit;
    int16_t col_min;
    int16_t row;
    uint8_t *row_dst;
    const uint8_t *src = entry->pixels;

    /* Horizontal clipping */
    if (x_pos < 0) {
        visible_w = (int16_t)(visible_w + x_pos);
        skip_x = (int16_t)(-x_pos);
    }
    if (right_edge > right_boundary) {
        visible_w = (int16_t)(visible_w - (right_edge - right_boundary));
    }
    column_start = skip_x;
    clipped_width = visible_w;
    column_limit = (int16_t)(skip_x + visible_w);
    if (visible_w <= 0) {
        return 0;
    }

    if (pixel_direction != 1) {
        x_pos = (int16_t)(x_pos + sprite_width - 1);
        column_start = (int16_t)(column_limit - sprite_width);
        column_limit = (int16_t)((int16_t)(-column_start) + clipped_width);
    }

    /* Vertical clipping */
    if (y_pos < 0) {
        visible_h = (int16_t)(visible_h + y_pos);
        skip_y = (int16_t)(-y_pos);
    }
    if (bottom_edge > bottom_boundary) {
        visible_h = (int16_t)(visible_h - (bottom_edge - bottom_boundary));
    }
    row_start = skip_y;
    row_limit = (int16_t)(skip_y + visible_h);
    if (visible_h <= 0) {
        return 0;
    }

    row_dst = surface->pixels + (int32_t)(y_pos + row_start) * scanline_stride + x_pos + column_start;
    col_min = (int16_t)(column_start * pixel_direction);

    for (row = 0; row < row_limit; ++row) {
        int16_t row_ended = 0;
        if (row >= row_start) {
            uint8_t *dst = row_dst;
            int16_t col = 0;
            uint8_t cmd = *src++;

            if (cmd == 0xFFu) {
                row_ended = 1;
            } else if (cmd == 0xFDu) {
                /* Pure RLE row mode */
                while (col < column_limit) {
                    uint8_t run_len = *src++;
                    uint8_t pixel;
                    if (run_len == 0xFFu) {
                        row_ended = 1;
                        break;
                    }
                    pixel = *src++;
                    do {
                        if (col >= col_min && col < column_limit) {
                            if (pixel != 0xFDu && *dst == 0u) {
                                *dst = pixel;
                            }
                            dst += pixel_direction;
                        }
                        ++col;
                        --run_len;
                    } while (run_len != 0u);
                }
            } else {
                /* Mixed literal and RLE row mode */
                while (col < column_limit) {
                    uint8_t token = *src++;
                    if (token == 0xFFu) {
                        row_ended = 1;
                        break;
                    }
                    if (token == 0xFEu) {
                        uint8_t run_len = *src++;
                        uint8_t pixel = *src++;
                        do {
                            if (col >= col_min && col < column_limit) {
                                if (pixel != 0xFDu && *dst == 0u) {
                                    *dst = pixel;
                                }
                                dst += pixel_direction;
                            }
                            ++col;
                            --run_len;
                        } while (run_len != 0u);
                    } else {
                        if (col >= col_min && col < column_limit) {
                            if (token != 0xFDu && *dst == 0u) {
                                *dst = token;
                            }
                            dst += pixel_direction;
                        }
                        ++col;
                    }
                }
            }
            row_dst += scanline_stride;
        }
        src = seg004_skip_rle_row(src, row_ended);
    }

    return 0;
}

/* ABI entry matching overlay_stubs.h (0x0C896). */
int16_t blit_sprite_clipped(
    int16_t arg_0,
    int16_t arg_1,
    int16_t arg_2,
    int16_t arg_3,
    int16_t arg_4,
    int16_t arg_5
) {
    struct Seg004Surface *surface =
        (struct Seg004Surface *)&seg004_ds_memory[(uint16_t)arg_2];
    const struct Seg004SpriteTable *sprites =
        (const struct Seg004SpriteTable *)dos_make_far_ptr((uint16_t)arg_5, (uint16_t)arg_4);
    return seg004_blit_sprite_clipped_impl((int16_t)arg_0, (int16_t)arg_1, (int16_t)arg_3, surface, sprites);
}

/* Portable typed implementation of blit_sprite_scaled (0x0CAA4).
 * Builds a Bresenham row/column visibility mask for `scale_pct`, centers the
 * scaled sprite horizontally and bottom-aligns vertically, then blits visible
 * rows/columns with background-only compositing. */
static int16_t seg004_blit_sprite_scaled_impl(
    int16_t sprite_index,
    int16_t x_pos,
    int16_t y_pos,
    int16_t scale_pct,
    struct Seg004Surface *surface,
    const struct Seg004SpriteTable *sprites
) {
    int16_t right_boundary = (int16_t)(surface->stride - 1);
    int16_t bottom_boundary = (int16_t)(surface->height - 1);
    int16_t pixel_direction = (sprite_index < 0) ? -1 : 1;
    const struct Seg004SpriteEntry *entry = &sprites->entries[sprite_index & 0x7FFF];
    int16_t sprite_width = entry->width;
    int16_t sprite_height = entry->height;
    int16_t max_dimension = (sprite_width < sprite_height) ? sprite_height : sprite_width;
    int16_t scanline_stride = surface->stride;
    uint8_t visibility[320];
    int16_t scaled_width = 0;
    int16_t scaled_height = 0;
    int16_t accum = 50;
    int16_t i;
    int16_t visible_w;
    int16_t skip_x = 0;
    int16_t right_edge;
    int16_t column_start;
    int16_t column_limit;
    int16_t clipped_width;
    int16_t visible_h;
    int16_t skip_y = 0;
    int16_t bottom_edge;
    int16_t row_start;
    int16_t row_limit;
    int16_t col_min;
    int16_t src_row;
    int16_t out_row = -1;
    uint8_t *row_dst;
    const uint8_t *src = entry->pixels;

    if (max_dimension > 320) {
        max_dimension = 320;
    }

    /* Bresenham scaling visibility table */
    for (i = 0; i < max_dimension; ++i) {
        accum = (int16_t)(accum + scale_pct);
        if (accum >= 100) {
            visibility[i] = 0xFFu;
            accum = (int16_t)(accum - 100);
            if (i < sprite_width) {
                ++scaled_width;
            }
            if (i < sprite_height) {
                ++scaled_height;
            }
        } else {
            visibility[i] = 0u;
        }
    }

    /* Center horizontally and anchor bottom at y_pos */
    x_pos = (int16_t)(x_pos - (int16_t)((uint16_t)scaled_width >> 1));
    y_pos = (int16_t)(y_pos - scaled_height + 1);

    /* Horizontal clipping with scaled width */
    visible_w = scaled_width;
    right_edge = (int16_t)(x_pos + visible_w - 1);
    if (x_pos < 0) {
        visible_w = (int16_t)(visible_w + x_pos);
        skip_x = (int16_t)(-x_pos);
    }
    if (right_edge > right_boundary) {
        visible_w = (int16_t)(visible_w - (right_edge - right_boundary));
    }
    column_start = skip_x;
    clipped_width = visible_w;
    column_limit = (int16_t)(skip_x + visible_w);
    if (visible_w <= 0) {
        return 0;
    }

    if (pixel_direction != 1) {
        x_pos = (int16_t)(x_pos + scaled_width - 1);
        column_start = (int16_t)(column_limit - scaled_width);
        column_limit = (int16_t)((int16_t)(-column_start) + clipped_width);
    }

    /* Vertical clipping with scaled height */
    visible_h = scaled_height;
    bottom_edge = (int16_t)(y_pos + visible_h - 1);
    if (y_pos < 0) {
        visible_h = (int16_t)(visible_h + y_pos);
        skip_y = (int16_t)(-y_pos);
    }
    if (bottom_edge > bottom_boundary) {
        visible_h = (int16_t)(visible_h - (bottom_edge - bottom_boundary));
    }
    row_start = skip_y;
    row_limit = (int16_t)(skip_y + visible_h);
    if (visible_h <= 0) {
        return 0;
    }

    row_dst = surface->pixels + (int32_t)(y_pos + row_start) * scanline_stride + x_pos + column_start;
    col_min = (int16_t)(column_start * pixel_direction);

    for (src_row = 0; src_row < sprite_height; ++src_row) {
        int16_t row_ended = 0;

        if (src_row < 320 && visibility[src_row] != 0u) {
            ++out_row;
            if (out_row >= row_limit) {
                break;
            }
            if (out_row >= row_start) {
                uint8_t *dst = row_dst;
                int16_t src_col = 0;
                int16_t out_col = 0;
                uint8_t cmd = *src++;

                if (cmd == 0xFFu) {
                    row_ended = 1;
                } else if (cmd == 0xFDu) {
                    while (out_col < column_limit) {
                        uint8_t run_len = *src++;
                        uint8_t pixel;
                        if (run_len == 0xFFu) {
                            row_ended = 1;
                            break;
                        }
                        pixel = *src++;
                        do {
                            if (src_col < 320 && visibility[src_col] != 0u) {
                                if (out_col >= col_min && out_col < column_limit) {
                                    if (pixel != 0xFDu && *dst == 0u) {
                                        *dst = pixel;
                                    }
                                    dst += pixel_direction;
                                }
                                ++out_col;
                            }
                            ++src_col;
                            --run_len;
                        } while (run_len != 0u);
                    }
                } else {
                    while (out_col < column_limit) {
                        uint8_t token = *src++;
                        if (token == 0xFFu) {
                            row_ended = 1;
                            break;
                        }
                        if (token == 0xFEu) {
                            uint8_t run_len = *src++;
                            uint8_t pixel = *src++;
                            do {
                                if (src_col < 320 && visibility[src_col] != 0u) {
                                    if (out_col >= col_min && out_col < column_limit) {
                                        if (pixel != 0xFDu && *dst == 0u) {
                                            *dst = pixel;
                                        }
                                        dst += pixel_direction;
                                    }
                                    ++out_col;
                                }
                                ++src_col;
                                --run_len;
                            } while (run_len != 0u);
                        } else {
                            if (src_col < 320 && visibility[src_col] != 0u) {
                                if (out_col >= col_min && out_col < column_limit) {
                                    if (token != 0xFDu && *dst == 0u) {
                                        *dst = token;
                                    }
                                    dst += pixel_direction;
                                }
                                ++out_col;
                            }
                            ++src_col;
                        }
                    }
                }
                row_dst += scanline_stride;
            }
        }
        src = seg004_skip_rle_row(src, row_ended);
    }

    return 0;
}

/* ABI entry matching overlay_stubs.h (0x0CAA4). */
int16_t blit_sprite_scaled(
    int16_t arg_0,
    int16_t arg_1,
    int16_t arg_2,
    int16_t arg_3,
    int16_t arg_4,
    int16_t arg_5,
    int16_t arg_6
) {
    struct Seg004Surface *surface =
        (struct Seg004Surface *)&seg004_ds_memory[(uint16_t)arg_2];
    const struct Seg004SpriteTable *sprites =
        (const struct Seg004SpriteTable *)dos_make_far_ptr((uint16_t)arg_6, (uint16_t)arg_5);
    return seg004_blit_sprite_scaled_impl(
        (int16_t)arg_0, (int16_t)arg_1, (int16_t)arg_4, (int16_t)arg_3, surface, sprites);
}

/* Portable typed implementation of blit_sprite_solid_color (0x0CD84).
 * Renders an RLE sprite silhouette in a fixed solid color with clipping. */
static int16_t seg004_blit_sprite_solid_color_impl(
    int16_t sprite_index,
    int16_t x_pos,
    int16_t y_pos,
    uint8_t solid_color,
    struct Seg004Surface *surface,
    const struct Seg004SpriteTable *sprites
) {
    int16_t right_boundary = (int16_t)(surface->stride - 1);
    int16_t bottom_boundary = (int16_t)(surface->height - 1);
    int16_t pixel_direction = (sprite_index < 0) ? -1 : 1;
    const struct Seg004SpriteEntry *entry = &sprites->entries[sprite_index & 0x7FFF];
    int16_t sprite_width = entry->width;
    int16_t sprite_height = entry->height;
    int16_t scanline_stride = surface->stride;
    int16_t visible_w = sprite_width;
    int16_t skip_x = 0;
    int16_t right_edge = (int16_t)(x_pos + visible_w - 1);
    int16_t column_start;
    int16_t column_limit;
    int16_t clipped_width;
    int16_t visible_h = sprite_height;
    int16_t skip_y = 0;
    int16_t bottom_edge = (int16_t)(y_pos + visible_h - 1);
    int16_t row_start;
    int16_t row_limit;
    int16_t col_min;
    int16_t row;
    uint8_t *row_dst;
    const uint8_t *src = entry->pixels;

    /* Horizontal clipping */
    if (x_pos < 0) {
        visible_w = (int16_t)(visible_w + x_pos);
        skip_x = (int16_t)(-x_pos);
    }
    if (right_edge > right_boundary) {
        visible_w = (int16_t)(visible_w - (right_edge - right_boundary));
    }
    column_start = skip_x;
    clipped_width = visible_w;
    column_limit = (int16_t)(skip_x + visible_w);
    if (visible_w <= 0) {
        return 0;
    }

    if (pixel_direction != 1) {
        x_pos = (int16_t)(x_pos + sprite_width - 1);
        column_start = (int16_t)(column_limit - sprite_width);
        column_limit = (int16_t)((int16_t)(-column_start) + clipped_width);
    }

    /* Vertical clipping */
    if (y_pos < 0) {
        visible_h = (int16_t)(visible_h + y_pos);
        skip_y = (int16_t)(-y_pos);
    }
    if (bottom_edge > bottom_boundary) {
        visible_h = (int16_t)(visible_h - (bottom_edge - bottom_boundary));
    }
    row_start = skip_y;
    row_limit = (int16_t)(skip_y + visible_h);
    if (visible_h <= 0) {
        return 0;
    }

    row_dst = surface->pixels + (int32_t)(y_pos + row_start) * scanline_stride + x_pos + column_start;
    col_min = (int16_t)(column_start * pixel_direction);

    for (row = 0; row < row_limit; ++row) {
        int16_t row_ended = 0;
        if (row >= row_start) {
            uint8_t *dst = row_dst;
            int16_t col = 0;
            uint8_t cmd = *src++;

            if (cmd == 0xFFu) {
                row_ended = 1;
            } else if (cmd == 0xFDu) {
                while (col < column_limit) {
                    uint8_t run_len = *src++;
                    uint8_t pixel;
                    if (run_len == 0xFFu) {
                        row_ended = 1;
                        break;
                    }
                    pixel = *src++;
                    do {
                        if (col >= col_min && col < column_limit) {
                            if (pixel != 0xFDu) {
                                *dst = solid_color;
                            }
                            dst += pixel_direction;
                        }
                        ++col;
                        --run_len;
                    } while (run_len != 0u);
                }
            } else {
                while (col < column_limit) {
                    uint8_t token = *src++;
                    if (token == 0xFFu) {
                        row_ended = 1;
                        break;
                    }
                    if (token == 0xFEu) {
                        uint8_t run_len = *src++;
                        uint8_t pixel = *src++;
                        do {
                            if (col >= col_min && col < column_limit) {
                                if (pixel != 0xFDu) {
                                    *dst = solid_color;
                                }
                                dst += pixel_direction;
                            }
                            ++col;
                            --run_len;
                        } while (run_len != 0u);
                    } else {
                        if (col >= col_min && col < column_limit) {
                            if (token != 0xFDu) {
                                *dst = solid_color;
                            }
                            dst += pixel_direction;
                        }
                        ++col;
                    }
                }
            }
            row_dst += scanline_stride;
        }
        src = seg004_skip_rle_row(src, row_ended);
    }

    return 0;
}

/* ABI entry matching overlay_stubs.h (0x0CD84). */
int16_t blit_sprite_solid_color(
    int16_t arg_0,
    int16_t arg_1,
    int16_t arg_2,
    int16_t arg_3,
    int16_t arg_4,
    int16_t arg_5,
    int16_t arg_6
) {
    struct Seg004Surface *surface =
        (struct Seg004Surface *)&seg004_ds_memory[(uint16_t)arg_2];
    const struct Seg004SpriteTable *sprites =
        (const struct Seg004SpriteTable *)dos_make_far_ptr((uint16_t)arg_6, (uint16_t)arg_5);
    return seg004_blit_sprite_solid_color_impl(
        (int16_t)arg_0, (int16_t)arg_1, (int16_t)arg_4, arg_3, surface, sprites);
}

/* Portable typed implementation of sorted_insert_words (0x0CF8A).
 * Insertion sort on an unsigned 16-bit key array with a parallel byte payload array. */
static void seg004_sorted_insert_words_impl(int16_t item_count, uint16_t *keys, uint8_t *data) {
    int16_t scan_start = 0;
    int16_t last_index = (int16_t)(item_count - 1);

    for (;;) {
        int16_t index = scan_start;
        uint16_t key;
        uint8_t payload;
        int16_t insert_pos;
        int16_t j;

        while (index < last_index && keys[index + 1] >= keys[index]) {
            ++index;
            scan_start = index;
        }
        if (index >= last_index) {
            break;
        }

        /* Extract out-of-order element at index + 1 and shift tail left */
        key = keys[index + 1];
        payload = data[index + 1];
        for (j = (int16_t)(index + 1); j < last_index; ++j) {
            keys[j] = keys[j + 1];
            data[j] = data[j + 1];
        }

        /* Locate sorted insertion position */
        insert_pos = 0;
        while (insert_pos < last_index && key > keys[insert_pos]) {
            ++insert_pos;
        }

        /* Shift [insert_pos .. last_index - 1] right by 1 and store element */
        for (j = last_index; j > insert_pos; --j) {
            keys[j] = keys[j - 1];
            data[j] = data[j - 1];
        }
        keys[insert_pos] = key;
        data[insert_pos] = payload;
    }
}

/* ABI entry matching overlay_stubs.h (0x0CF8A). */
void sorted_insert_words(uint16_t item_count, uint16_t keys_offset, uint16_t keys_segment, uint16_t data_offset, uint16_t data_segment) {
    uint16_t *keys = (uint16_t *)dos_make_far_ptr(keys_segment, keys_offset);
    uint8_t *data = dos_make_far_ptr(data_segment, data_offset);
    seg004_sorted_insert_words_impl((int16_t)item_count, keys, data);
}

/* Portable typed implementation of sorted_insert_bytes (0x0D050).
 * Insertion sort on an unsigned 8-bit key array with a parallel byte payload array. */
static void seg004_sorted_insert_bytes_impl(int16_t item_count, uint8_t *keys, uint8_t *data) {
    int16_t scan_start = 0;
    int16_t last_index = (int16_t)(item_count - 1);

    for (;;) {
        int16_t index = scan_start;
        uint8_t key;
        uint8_t payload;
        int16_t insert_pos;
        int16_t j;

        while (index < last_index && keys[index + 1] >= keys[index]) {
            ++index;
            scan_start = index;
        }
        if (index >= last_index) {
            break;
        }

        /* Extract out-of-order element at index + 1 and shift tail left */
        key = keys[index + 1];
        payload = data[index + 1];
        for (j = (int16_t)(index + 1); j < last_index; ++j) {
            keys[j] = keys[j + 1];
            data[j] = data[j + 1];
        }

        /* Locate sorted insertion position */
        insert_pos = 0;
        while (insert_pos < last_index && key > keys[insert_pos]) {
            ++insert_pos;
        }

        /* Shift [insert_pos .. last_index - 1] right by 1 and store element */
        for (j = last_index; j > insert_pos; --j) {
            keys[j] = keys[j - 1];
            data[j] = data[j - 1];
        }
        keys[insert_pos] = key;
        data[insert_pos] = payload;
    }
}

/* ABI entry matching overlay_stubs.h (0x0D050). */
void sorted_insert_bytes(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3, int16_t arg_4) {
    uint8_t *keys = dos_make_far_ptr((uint16_t)arg_2, (uint16_t)arg_1);
    uint8_t *data = dos_make_far_ptr((uint16_t)arg_4, (uint16_t)arg_3);
    seg004_sorted_insert_bytes_impl((int16_t)arg_0, keys, data);
}

/* Record the video mode in bios_video_mode (DS:0x83AA) and optionally invoke
 * BIOS INT 10h AH=00h to switch hardware mode (0x0D110). */
/* Portable typed implementation of blit_rect_to_vga (0x0D12C).
 * Copies a width x height rectangle from a back-buffer surface to 320x200 VGA VRAM. */
static int16_t seg004_blit_rect_to_vga_impl(
    const struct Seg004Surface *bitmap,
    uint16_t src_x,
    uint16_t src_row,
    uint16_t dst_x,
    uint16_t dst_y,
    uint16_t width,
    uint16_t height
) {
    uint16_t stride = (uint16_t)bitmap->stride;
    const uint8_t *src = bitmap->pixels + (uint32_t)src_row * stride + src_x;
    uint8_t *dst = &seg004_vga_framebuffer[(uint32_t)dst_y * 320u + dst_x];
    uint16_t row;

    if (height == 0u || width == 0u) {
        return 0;
    }

    for (row = 0; row < height; ++row) {
        casm_memcpy_bytes(dst, src, width);
        src += stride;
        dst += 320u;
    }
    return 0;
}

/* ABI entry matching overlay_stubs.h (0x0D12C). */
int16_t blit_rect_to_vga(
    int16_t arg_0,
    int16_t arg_1,
    int16_t arg_2,
    int16_t arg_3,
    int16_t arg_4,
    int16_t arg_5,
    int16_t arg_6,
    int16_t arg_7
) {
    const struct Seg004Surface *bitmap =
        (const struct Seg004Surface *)dos_make_far_ptr((uint16_t)arg_1, (uint16_t)arg_0);
    return seg004_blit_rect_to_vga_impl(
        bitmap,
        (uint16_t)arg_2,
        (uint16_t)arg_3,
        (uint16_t)arg_4,
        (uint16_t)arg_5,
        (uint16_t)arg_6,
        (uint16_t)arg_7);
}

/* Frameless VGA framebuffer address helper (0x0D1BF / 0x0D1C0).
 * Computes A000:(row * 320 + column). */
uint8_t *calc_vga_offset(uint16_t row, uint16_t column) {
    uint16_t offset = (uint16_t)(((uint16_t)(row << 6) + (uint16_t)(row << 8)) + column);
    return &seg004_vga_framebuffer[offset];
}

/* Internal retrace timing measurement (0x0D2CF): counts how many LFSR-scattered
 * byte copies with busy-wait `delay_count` complete during one active display frame. */
static uint16_t seg004_vga_measure_retrace(const uint8_t *src, uint8_t *dst, uint16_t delay_count) {
    uint16_t iterations = 0;
    uint16_t lfsr = 1;

    casm_cli();
    while ((casm_in8(0x03DA) & 0x08u) == 0u) {}
    while ((casm_in8(0x03DA) & 0x08u) != 0u) {}

    do {
        uint16_t spin;
        do {
            uint16_t lsb = (uint16_t)(lfsr & 1u);
            lfsr >>= 1;
            if (lsb != 0u) {
                lfsr ^= 0xB400u;
            }
        } while (lfsr > 0xFA00u);

        dst[0xFFFFu] = src[lfsr - 1u];
        for (spin = delay_count; spin != 0u; --spin) {}
        ++iterations;
    } while ((casm_in8(0x03DA) & 0x08u) == 0u);

    casm_sti();
    return iterations;
}

/* Internal calibration helper for vga_retrace_delay (0x0D29A). */
static void seg004_vga_calibrate_retrace(const uint8_t *src, uint8_t *dst) {
    uint16_t fast_iters = seg004_vga_measure_retrace(src, dst, 1u);
    uint16_t slow_iters;
    uint16_t delta;
    uint32_t scaled_slow;
    uint16_t ratio;
    uint16_t rem;

    seg004_vga_cal_iters = fast_iters;
    slow_iters = seg004_vga_measure_retrace(src, dst, 17u);

    /* Compute rounded (slow_iters << 8) / max(1, fast_iters - slow_iters) */
    scaled_slow = (uint32_t)slow_iters << 8;
    delta = (uint16_t)(fast_iters - slow_iters);
    if (delta == 0u) {
        delta = 1u;
    }
    ratio = (uint16_t)(scaled_slow / delta);
    rem = (uint16_t)(scaled_slow % delta);
    if (rem > (uint16_t)(delta >> 1)) {
        ++ratio;
    }
    seg004_vga_cal_ratio = ratio;
}

/* VGA vertical-retrace-synchronized LFSR dissolve copy (0x0D1E6).
 * Copies 64,000 bytes (0xFA00) from segment p2 to segment p3 in pseudo-random
 * Galois LFSR order (polynomial 0xB400), paced by speed p1. */
int16_t vga_retrace_delay(uint16_t p1, uint16_t p2, uint16_t p3) {
    const uint8_t *src = dos_make_far_ptr(p2, 0u);
    uint8_t *dst = dos_make_far_ptr(p3, 0u);
    uint16_t delay_count = 0;
    uint16_t lfsr = 1;
    uint16_t count;

    /* Wait for BIOS motor-count / fence flag at 0000:0440 to clear */
    seg004_bios_motor_flag = 1u;
    while (seg004_bios_motor_flag == 1u) {}

    if (seg004_vga_cal_iters == 0u) {
        seg004_vga_calibrate_retrace(src, dst);
    }

    if (p1 != 0u) {
        uint16_t target_iters = (uint16_t)(0x2260u / p1);
        if (target_iters == 0u) {
            target_iters = 1u;
        }
        if (seg004_vga_cal_iters > target_iters) {
            uint32_t product = (uint32_t)(uint16_t)(seg004_vga_cal_iters - target_iters) *
                               (uint32_t)seg004_vga_cal_ratio;
            int8_t shift = 4;
            uint16_t quotient;

            while ((uint16_t)(product >> 16) >= target_iters) {
                product >>= 1;
                --shift;
            }
            quotient = (uint16_t)(product / target_iters);
            if (shift >= 0) {
                uint16_t carry = (shift > 0) ? (uint16_t)((quotient >> (shift - 1)) & 1u) : 0u;
                delay_count = (uint16_t)((quotient >> shift) + 1u + carry);
            } else {
                delay_count = (uint16_t)((quotient << (uint8_t)(-shift)) + 1u);
            }
        }
    }

    for (count = 0xFA00u; count != 0u; --count) {
        uint16_t pos;
        do {
            uint16_t lsb = (uint16_t)(lfsr & 1u);
            lfsr >>= 1;
            if (lsb != 0u) {
                lfsr ^= 0xB400u;
            }
        } while (lfsr > 0xFA00u);

        pos = (uint16_t)(lfsr - 1u);
        dst[pos] = src[pos];
        if (delay_count > 1u) {
            uint16_t spin;
            for (spin = delay_count; spin != 0u; --spin) {}
        }
    }

    return 0;
}

/* =========================================================================
 * Section 2: CRT startup, exit, and stdio routines (0x0D302 .. 0x0DCFB)
 * ========================================================================= */

/* Walk a table of callback pointers backwards from `end` down to `begin` (0x0D58D). */
static void seg004_crt_run_hook_list(void (**begin)(void), void (**end)(void)) {
    while (end > begin) {
        --end;
        if (*end != 0) {
            (*end)();
        }
    }
}

/* Restore runtime hooks and interrupt vectors before process exit (0x0D560). */
static void seg004_crt_restore_vectors(void) {
    if (seg004_env_mgr_hook != 0) {
        seg004_env_mgr_hook(2u, 0u, 0);
    }
    seg004_dos_set_interrupt_vector(0u, seg004_saved_int0_vector);
    if (seg004_ctrl_break_saved != 0u) {
        seg004_dos_set_interrupt_vector(seg004_ctrl_break_irq, seg004_ctrl_break_vector);
    }
}

/* Shared fatal startup error entry (0x0D3E3 / 0x0D3F3). */
static void seg004_crt_fatal_error(uint16_t error_code, int16_t use_default_code) {
    if (use_default_code != 0) {
        error_code = 3u;
    }
    crt_startup_and_argv();
    crt_write_to_handle_and_io(error_code);
    if (crt_device_hook_signature == 0xD6D6u && seg004_overlay_error_hook != 0) {
        seg004_overlay_error_hook(error_code);
    }
    if (seg004_crt_exit_vector != 0) {
        seg004_crt_exit_vector(0x00FF);
    } else {
        seg004_dos_terminate(0xFFu);
    }
}

/* Runtime vector/environment/handle initializer (0x0D418..0x0D4DC).
 * Installs INT 00h divide-error vector, invokes optional environment manager hook,
 * decodes _C_FILE_INFO= inherited handle flags, probes handles 0..4 via IOCTL
 * AH=44h/AL=00h, and executes CRT initialization hook tables. */
static void seg004_crt_init_vectors_and_handles(void) {
    uint16_t handle_idx;

    seg004_saved_int0_vector = seg004_dos_get_interrupt_vector(0u);
    seg004_dos_set_interrupt_vector(0u, seg004_dos_divide_error_handler);

    if (seg004_env_mgr_hook != 0) {
        if (seg004_env_mgr_hook(0u, seg004_psp_env_segment, seg004_env_mgr_arg0) != 0) {
            seg004_crt_fatal_error(2u, 0);
        }
        seg004_env_mgr_hook(3u, seg004_psp_env_segment, seg004_env_mgr_arg1);
    }

    if (seg004_psp_env_segment != 0u) {
        const uint8_t *env = seg004_env_block;
        while (*env != 0u) {
            uint16_t k;
            int16_t match = 1;
            for (k = 0; k < 13u; ++k) {
                if (env[k] != seg004_c_file_info_prefix[k]) {
                    match = 0;
                    break;
                }
            }
            if (match != 0) {
                const uint8_t *p = env + 13;
                uint16_t slot = 0;
                while (slot < 20u && p[0] >= 'A' && p[1] >= 'A') {
                    uint8_t hi = (uint8_t)((uint8_t)(p[0] - 'A') << 4);
                    uint8_t lo = (uint8_t)(p[1] - 'A');
                    crt_handle_flags[slot++] = (uint8_t)(hi | lo);
                    p += 2;
                }
                break;
            }
            while (*env != 0u) {
                ++env;
            }
            ++env;
        }
    }

    /* Probe standard handles 0..4 for character device bit (IOCTL 4400h DL bit 7). */
    for (handle_idx = 5u; handle_idx > 0u; --handle_idx) {
        uint16_t h = (uint16_t)(handle_idx - 1u);
        uint16_t dev_info = 0;
        crt_handle_flags[h] &= (uint8_t)~0x40u;
        if (seg004_dos_ioctl_get_devinfo(h, &dev_info) == 0 && (dev_info & 0x0080u) != 0u) {
            crt_handle_flags[h] |= 0x40u;
        }
    }

    seg004_crt_run_hook_list(seg004_init_hooks_begin, seg004_init_hooks_end);
    seg004_crt_run_hook_list(seg004_init_hooks_begin, seg004_init_hooks_end);
}

/* Primary CRT startup sequence (0x0D32D..0x0D3E2).
 * Sizes stack/heap, releases unused DOS paragraphs, zeroes BSS, runs preinit
 * hook, initializes environ/argv/overlays, invokes main(argc, argv, envp),
 * and passes main's return status to crt_exit_normal. */
static void seg004_crt_startup_entry(uint16_t data_segment, uint16_t psp_segment) {
    uint16_t paragraphs = (uint16_t)(seg004_psp_top_paragraph - data_segment);
    int16_t main_status;

    if (paragraphs > 0x1000u) {
        paragraphs = 0x1000u;
    }

    seg004_crt_stack_limit = (uint16_t)((paragraphs << 4) - 1u);
    seg004_near_heap.segment = data_segment;
    seg004_crt_sp_initial = seg004_near_heap.rover_offset;
    seg004_psp_top_paragraph = (uint16_t)(paragraphs + data_segment);
    seg004_dos_resize_segment(psp_segment, (uint16_t)(seg004_psp_top_paragraph - psp_segment));

    seg004_psp_segment = psp_segment;
    casm_memset_bytes(seg004_bss_region, 0u, (uint16_t)sizeof(seg004_bss_region));

    if (seg004_preinit_hook != 0) {
        seg004_preinit_hook();
    }
    crt_init_environ();
    seg004_overlay_init_hook();
    seg004_crt_init_vectors_and_handles();
    seg004_crt_runtime_init_hook();

    main_status = seg004_main_entry(crt_startup_argc, crt_startup_argv, crt_environment_vector);
    crt_exit_normal((uint16_t)main_status);
}

/* Far thunk at 0x0D302 forwarding to vga_retrace_delay (matching overlay_stubs.h). */
int16_t crt_startup(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3, int16_t arg_4) {
    (void)arg_0;
    (void)arg_2;
    return vga_retrace_delay((uint16_t)arg_4, (uint16_t)arg_1, (uint16_t)arg_3);
}

/* Common CRT termination and cleanup dispatcher (0x0D4FE..0x0D55F).
 * cleanup_mode bit 0: 0 = full cleanup (run atexit/finalizers), 1 = quick exit.
 * cleanup_mode bit 8: 0 = terminate via DOS AH=4Ch, 1 = return to caller (cexit). */
static int16_t seg004_crt_exit_common(uint16_t status, uint16_t cleanup_mode) {
    int16_t signal_pending;

    if ((cleanup_mode & 0x00FFu) == 0u) {
        seg004_crt_run_hook_list(seg004_atexit_hooks_begin, seg004_atexit_hooks_end);
        seg004_crt_run_hook_list(seg004_init_hooks_begin, seg004_term_hooks_begin);
        if (crt_device_hook_signature == 0xD6D6u && seg004_overlay_exit_hook != 0) {
            seg004_overlay_exit_hook();
        }
    }

    seg004_crt_run_hook_list(seg004_term_hooks_begin, seg004_term_hooks_end);
    seg004_crt_run_hook_list(seg004_term_hooks_begin, seg004_term_hooks_end);

    signal_pending = seg004_crt_signal_cleanup();
    if (signal_pending != 0 && (cleanup_mode >> 8) == 0u && status == 0u) {
        status = 0x00FFu;
    }

    seg004_crt_restore_vectors();
    if ((cleanup_mode >> 8) == 0u) {
        seg004_dos_terminate((uint8_t)status);
    }
    return (int16_t)status;
}

/* exit(status) — normal exit with full cleanup (0x0D4DD). */
int16_t crt_exit_normal(uint16_t status) {
    return seg004_crt_exit_common(status, 0x0000u);
}

/* _exit(status) — quick exit skipping user atexit hooks (0x0D4E4). */
static int16_t seg004_crt_exit_quick(uint16_t status) {
    return seg004_crt_exit_common(status, 0x0001u);
}

/* _cexit() — full cleanup returning to caller (0x0D4EC). */
static int16_t seg004_crt_cexit(void) {
    return seg004_crt_exit_common(0u, 0x0100u);
}

/* _c_exit() — quick cleanup returning to caller (0x0D4F6). */
static int16_t seg004_crt_c_exit(void) {
    return seg004_crt_exit_common(0u, 0x0101u);
}

/* _alloca(size) stack-limit check (0x0D5A0..0x0D5C3). */
static int16_t seg004_crt_alloca_check(uint16_t requested_bytes, uint16_t current_sp) {
    uint16_t candidate = (uint16_t)(current_sp - requested_bytes);
    if (requested_bytes <= current_sp && candidate >= seg004_stack_bottom) {
        return (int16_t)candidate;
    }
    if ((uint16_t)(seg004_stack_overflow_flag + 1u) != 0u && seg004_stack_overflow_hook != 0) {
        seg004_stack_overflow_hook();
        return -1;
    }
    seg004_crt_fatal_error(0u, 0);
    return -1;
}

/* fclose() implementation (0x0D5C4).
 * Flushes stream, releases buffer, closes DOS handle, deletes temporary file
 * if temp id is recorded in crt_buffer_info[i].reserved_word, clears flags. */
int16_t file_close_impl(struct CrtStream *stream) {
    int16_t result = -1;

    if ((stream->flags & 0x40u) == 0u && (stream->flags & 0x83u) != 0u) {
        struct CrtBufferInfo *info = &crt_buffer_info[stream - crt_streams];
        uint16_t temporary_id;
        int16_t close_result;

        result = crt_fclose(stream);
        temporary_id = info->reserved_word;
        crt_stream_free_buffer(stream);
        close_result = crt_dos_close_handle((uint16_t)stream->handle);
        if (close_result < 0) {
            result = -1;
        } else if (temporary_id != 0u) {
            uint8_t path[10];
            uint8_t *path_tail;

            crt_strcpy(path, seg004_tmp_dir_prefix);
            path_tail = &path[2];
            if (path[0] == '\\') {
                --path_tail;
            } else {
                crt_strcat(path, seg004_tmp_separator);
            }
            crt_format_word_into_buffer((int16_t)temporary_id, path_tail, 10);
            if (crt_delete_dos_path(path) != 0) {
                result = -1;
            }
        }
    }

    stream->flags = 0u;
    return result;
}

/* fopen() allocator + open worker wrapper (0x0D67E). */
struct CrtStream *file_open_impl(uint8_t *filename, int8_t *mode, uint16_t access_arg) {
    struct CrtStream *record = crt_allocate_stream_slot_body();
    if (record == 0) {
        return 0;
    }
    return crt_fopen(filename, mode, access_arg, record);
}

/* vfprintf/fprintf stream formatting entry (0x0D6C0). */
int16_t file_vfprintf(struct CrtStream *stream, uint8_t *format) {
    int16_t buffer_status = crt_stream_alloc_buffer(stream);
    int16_t written = crt_format_stream_core(stream, format, 0u);
    crt_stream_flush_check((uint16_t)buffer_status, stream);
    return written;
}

/* fread(buf, size, count, stream) (0x0D6F8). */
uint16_t crt_fread(uint8_t *buf, uint16_t size, uint16_t count, struct CrtStream *stream) {
    uint16_t total = (uint16_t)((uint32_t)size * count);
    uint16_t remaining = total;
    uint8_t *destination = buf;
    struct CrtBufferInfo *info;
    uint16_t block_size;

    if (remaining == 0u) {
        return 0u;
    }

    info = &crt_buffer_info[stream - crt_streams];
    if ((stream->flags & 0x0Cu) != 0u || (info->flags & 0x01u) != 0u) {
        block_size = info->size;
    } else {
        block_size = 512u;
    }

    while (remaining != 0u) {
        if (((stream->flags & 0x0Cu) != 0u || (info->flags & 0x01u) != 0u) && stream->remaining != 0u) {
            uint16_t chunk = stream->remaining;
            if (chunk > remaining) {
                chunk = remaining;
            }
            crt_memcpy(destination, stream->current, chunk);
            remaining = (uint16_t)(remaining - chunk);
            stream->remaining = (uint16_t)(stream->remaining - chunk);
            destination += chunk;
            stream->current += chunk;
        } else if (remaining >= block_size && block_size != 0u) {
            uint16_t request = (uint16_t)(remaining - (remaining % block_size));
            int16_t got = seg004_dos_read_handle((uint16_t)stream->handle, destination, request);
            if (got == 0) {
                stream->flags |= 0x10u;
                break;
            }
            if (got == -1) {
                stream->flags |= 0x20u;
                break;
            }
            remaining = (uint16_t)(remaining - (uint16_t)got);
            destination += (uint16_t)got;
        } else {
            int16_t ch = crt_util_0E726(stream);
            if (ch == -1) {
                break;
            }
            *destination++ = (uint8_t)ch;
            --remaining;
            block_size = info->size;
        }
    }

    if (remaining == 0u) {
        return count;
    }
    return (uint16_t)((uint16_t)(total - remaining) / size);
}

/* fwrite(buf, size, count, stream) (0x0D7DC). */
uint16_t crt_fwrite(uint8_t *buf, uint16_t size, uint16_t count, struct CrtStream *stream) {
    uint16_t total = (uint16_t)((uint32_t)size * count);
    uint16_t remaining = total;
    uint8_t *source = buf;
    struct CrtBufferInfo *info;
    uint16_t block_size;

    if (remaining == 0u) {
        return 0u;
    }

    info = &crt_buffer_info[stream - crt_streams];
    if ((stream->flags & 0x0Cu) != 0u || (info->flags & 0x01u) != 0u) {
        block_size = info->size;
    } else {
        block_size = 512u;
    }

    while (remaining != 0u) {
        if (((stream->flags & 0x08u) != 0u || (info->flags & 0x01u) != 0u) && stream->remaining != 0u) {
            uint16_t chunk = stream->remaining;
            if (chunk > remaining) {
                chunk = remaining;
            }
            crt_memcpy(stream->current, source, chunk);
            remaining = (uint16_t)(remaining - chunk);
            stream->remaining = (uint16_t)(stream->remaining - chunk);
            source += chunk;
            stream->current += chunk;
        } else if (remaining >= block_size && block_size != 0u) {
            uint16_t request;
            int16_t wrote;

            if ((stream->flags & 0x08u) != 0u || (info->flags & 0x01u) != 0u) {
                if (crt_fclose(stream) != 0) {
                    break;
                }
            }
            request = (uint16_t)(remaining - (remaining % block_size));
            wrote = seg004_dos_write_handle((uint16_t)stream->handle, source, request);
            if (wrote == -1) {
                stream->flags |= 0x20u;
                break;
            }
            remaining = (uint16_t)(remaining - (uint16_t)wrote);
            if ((uint16_t)wrote != request) {
                stream->flags |= 0x20u;
                break;
            }
            source += (uint16_t)wrote;
        } else {
            if (crt_fputc((uint16_t)*source, stream) == -1) {
                break;
            }
            ++source;
            --remaining;
            block_size = info->size;
            if (block_size == 0u) {
                block_size = 1u;
            }
        }
    }

    if (remaining == 0u) {
        return count;
    }
    return (uint16_t)((uint16_t)(total - remaining) / size);
}

/* printf() to stdout (&crt_streams[1], DS:0x2916) (0x0D8E1 / 0x0D8E2). */
int16_t crt_fprintf_stderr(uint8_t *format) {
    struct CrtStream *stdout_stream = &crt_streams[1];
    int16_t buffer_status = crt_stream_alloc_buffer(stdout_stream);
    int16_t written = crt_format_stream_core(stdout_stream, format, 0u);
    crt_stream_flush_check((uint16_t)buffer_status, stdout_stream);
    return written;
}

/* putc(character, stream) shared stream entry (0x0D928). */
int16_t seg004_crt_putc_stream(uint16_t character, struct CrtStream *stream) {
    int16_t next_rem = (int16_t)(stream->remaining - 1u);
    stream->remaining = (uint16_t)next_rem;
    if (next_rem < 0) {
        return crt_fputc(character, stream);
    }
    *stream->current++ = (uint8_t)character;
    return (int16_t)(uint8_t)character;
}

/* putchar(character) -> putc(character, &crt_streams[1]) (0x0D920). */
int16_t crt_putc_pair(uint16_t character) {
    return seg004_crt_putc_stream(character, &crt_streams[1]);
}

/* getc(stream) shared stream entry (0x0D956). */
int16_t seg004_crt_getc_stream(struct CrtStream *stream) {
    int16_t next_rem = (int16_t)(stream->remaining - 1u);
    stream->remaining = (uint16_t)next_rem;
    if (next_rem < 0) {
        return crt_util_0E726(stream);
    }
    return (int16_t)(uint8_t)(*stream->current++);
}

/* getchar() -> getc(&crt_streams[0]) (0x0D94D / 0x0D94E). */
int16_t crt_getc_pair(void) {
    return seg004_crt_getc_stream(&crt_streams[0]);
}

/* =========================================================================
 * Section 3: Near string/memory routines, atol/itoa/ltoa stubs, env, stdio
 *            (0x0D974 .. 0x0E019)
 * ========================================================================= */

/* strcpy(destination, source) (0x0D9B4). */
uint8_t *crt_strcpy(uint8_t *destination, uint8_t *source) {
    uint16_t i = 0;
    for (;;) {
        destination[i] = source[i];
        if (source[i] == 0u) {
            break;
        }
        ++i;
    }
    return destination;
}

/* Near strlen(text) (historical label crt_memcpy_near, 0x0DA12). */
uint16_t crt_memcpy_near(uint8_t *text) {
    uint16_t length = 0;
    while (text[length] != 0u) {
        ++length;
    }
    return length;
}

/* strncat(destination, source, count) (0x0DA2E). */
uint8_t *crt_strncat(uint8_t *destination, uint8_t *source, uint16_t count) {
    uint16_t i = 0;
    uint16_t j = 0;
    while (destination[i] != 0u) {
        ++i;
    }
    while (j < count && source[j] != 0u) {
        destination[i] = source[j];
        ++i;
        ++j;
    }
    destination[i] = 0u;
    return destination;
}

/* strncpy(destination, source, count) (0x0DA64). */
uint8_t *crt_strncpy(uint8_t *destination, uint8_t *source, uint16_t count) {
    uint16_t i = 0;
    while (i < count && source[i] != 0u) {
        destination[i] = source[i];
        ++i;
    }
    while (i < count) {
        destination[i] = 0u;
        ++i;
    }
    return destination;
}

/* Inline data block 2: crt_atol_entry_stubs (0x0DAC6..0x0DAEF).
 * Three packed CRT entry points:
 *   0x0DAC6 — atoi/atol tail jump to crt_atol (0x0F40C)
 *   0x0DACA — itoa(value, buffer, radix) (crt_format_word_into_buffer)
 *   0x0DAE6 — ltoa(low, high, buffer, radix) (crt_format_long_words_into_buffer) */
static int32_t seg004_crt_atoi_stub(uint8_t *text) {
    return crt_atol(text);
}

uint8_t *crt_format_word_into_buffer(int16_t value, uint8_t *buffer, int16_t radix) {
    uint32_t extended = (radix == 10) ? (uint32_t)(int32_t)value : (uint32_t)(uint16_t)value;
    return seg004_int_to_string_core(extended, buffer, (uint16_t)radix, 1u);
}

uint8_t *crt_format_long_words_into_buffer(
    uint16_t low_word,
    uint16_t high_word,
    uint8_t *buffer,
    int16_t radix
) {
    uint32_t value = ((uint32_t)high_word << 16) | (uint32_t)low_word;
    return seg004_int_to_string_core(value, buffer, (uint16_t)radix, 1u);
}

/* getenv(name) (0x0DB12). */
uint8_t *crt_getenv(uint8_t *name) {
    uint8_t **env = crt_environment_vector;
    uint16_t name_len;

    if (env == 0 || name == 0) {
        return 0;
    }

    name_len = crt_memcpy_near(name);
    while (*env != 0) {
        uint8_t *entry = *env;
        if ((int16_t)crt_memcpy_near(entry) > (int16_t)name_len &&
            entry[name_len] == '=' &&
            crt_strncmp(entry, name, name_len) == 0) {
            return entry + name_len + 1;
        }
        ++env;
    }
    return 0;
}

/* fgets(buf, n, stream) (0x0DB9A). */
uint8_t *crt_fgets(uint8_t *buf, int16_t n, struct CrtStream *stream) {
    int16_t remaining = n;
    uint8_t *write = buf;

    if (remaining <= 0) {
        return 0;
    }
    --remaining;

    while (remaining > 0) {
        uint16_t avail = stream->remaining;
        if (avail != 0u) {
            uint16_t chunk = (avail > (uint16_t)remaining) ? (uint16_t)remaining : avail;
            uint16_t copied = 0;
            int16_t found_nl = 0;

            while (copied < chunk) {
                uint8_t ch = *stream->current++;
                *write++ = ch;
                ++copied;
                if (ch == '\n') {
                    found_nl = 1;
                    break;
                }
            }
            stream->remaining = (uint16_t)(stream->remaining - copied);
            remaining = (int16_t)(remaining - (int16_t)copied);
            if (found_nl != 0) {
                break;
            }
        } else {
            int16_t ch = crt_util_0E726(stream);
            if (ch == -1) {
                if (write == buf || (stream->flags & 0x20u) != 0u) {
                    return 0;
                }
                break;
            }
            *write++ = (uint8_t)ch;
            if ((uint8_t)ch == '\n') {
                break;
            }
            --remaining;
        }
    }

    *write = 0u;
    return buf;
}

/* fseek(stream, offset, origin) (0x0DC0E). */
int16_t crt_fseek(struct CrtStream *stream, int32_t offset, int16_t origin) {
    if ((stream->flags & 0x83u) == 0u || origin < 0 || origin > 2) {
        crt_errno_word = 0x16u; /* EINVAL */
        return -1;
    }

    stream->flags &= (uint8_t)~0x10u; /* Clear EOF */

    if (origin == 1) {
        offset = (int32_t)((uint32_t)offset + (uint32_t)crt_ftell(stream));
        origin = 0;
    }

    crt_fclose(stream);
    if ((stream->flags & 0x80u) != 0u) {
        stream->flags &= (uint8_t)~0x03u;
    }

    if (seg004_dos_lseek_impl((uint16_t)stream->handle, offset, (uint16_t)origin) == -1) {
        return -1;
    }
    return 0;
}

/* rewind(stream) (historical label crt_fclose_handler, 0x0DCA8). */
int16_t crt_fclose_handler(struct CrtStream *stream) {
    uint16_t handle = (uint16_t)stream->handle;
    crt_fclose(stream);
    crt_handle_flags[handle] &= (uint8_t)~0x02u;
    stream->flags &= (uint8_t)~0x30u;
    if ((stream->flags & 0x80u) != 0u) {
        stream->flags &= (uint8_t)~0x03u;
    }
    return (int16_t)seg004_dos_lseek_impl(handle, 0, 0u);
}

/* Portable typed implementation of sprintf (0x0DD18). */
static int16_t seg004_crt_sprintf_impl(uint8_t *buf, uint8_t *fmt, uint16_t argument_offset) {
    int16_t written;
    int16_t next_rem;

    seg004_sprintf_stream.flags = 0x42u;
    seg004_sprintf_stream.base = buf;
    seg004_sprintf_stream.current = buf;
    seg004_sprintf_stream.remaining = 0x7FFFu;

    written = crt_format_stream_core(&seg004_sprintf_stream, fmt, argument_offset);
    next_rem = (int16_t)(seg004_sprintf_stream.remaining - 1u);
    seg004_sprintf_stream.remaining = (uint16_t)next_rem;
    if (next_rem >= 0) {
        *seg004_sprintf_stream.current++ = 0u;
    } else {
        crt_fputc(0u, &seg004_sprintf_stream);
    }
    return written;
}

/* ABI entry matching overlay_stubs.h (0x0DD18). */
int16_t crt_sprintf(int16_t arg_0, int16_t arg_1) {
    uint8_t *buf = &seg004_ds_memory[(uint16_t)arg_0];
    uint8_t *fmt = &seg004_ds_memory[(uint16_t)arg_1];
    return seg004_crt_sprintf_impl(buf, fmt, 0u);
}

/* Portable 32-bit filelength(handle) implementation (0x0DD72). */
static int32_t seg004_crt_filelength_impl(int16_t fd) {
    int32_t initial_pos;
    int32_t end_pos;

    if (fd < 0 || (uint16_t)fd >= crt_dos_handle_limit) {
        crt_errno_word = 9u; /* EBADF */
        return -1;
    }

    initial_pos = seg004_dos_lseek_impl((uint16_t)fd, 0, 1u);
    if (initial_pos == -1) {
        return -1;
    }

    end_pos = seg004_dos_lseek_impl((uint16_t)fd, 0, 2u);
    if (end_pos != initial_pos) {
        seg004_dos_lseek_impl((uint16_t)fd, initial_pos, 0u);
    }
    return end_pos;
}

/* ABI entry matching overlay_stubs.h (0x0DD72). */
int16_t crt_filelength(int16_t arg_0) {
    return (int16_t)seg004_crt_filelength_impl((int16_t)arg_0);
}

/* _memmax() near-heap maximum contiguous free extent helper (0x0DDF8). */
int16_t crt_sbrk_helper(void) {
    uint16_t largest_free = 0;
    uint16_t total_free = 0;
    uint16_t fit_count = 0;
    uint16_t extent;

    seg004_heap_scan_stats(&seg004_near_heap, 0xFFFFu, &largest_free, &total_free, &fit_count);
    extent = seg004_heap_available_bytes(&seg004_near_heap);
    if (extent != 0u) {
        uint16_t tail_off = seg004_near_heap_find_tail(&seg004_near_heap);
        uint16_t tail_hdr = (uint16_t)((uint16_t)seg004_ds_memory[tail_off] |
                                       ((uint16_t)seg004_ds_memory[tail_off + 1u] << 8));
        if ((tail_hdr & 1u) != 0u) {
            extent = (uint16_t)(extent + (uint16_t)(tail_hdr - 1u) + 2u);
        }
    }
    if (largest_free > extent) {
        extent = largest_free;
    }
    return (int16_t)extent;
}

/* Near strchr(text, character) (historical label crt_file_error_check, 0x0DE26). */
uint8_t *crt_file_error_check(uint8_t *text, int16_t character) {
    uint16_t i = 0;
    for (;;) {
        if (text[i] == (uint8_t)character) return text + i;
        if (text[i] == 0u) return 0;
        ++i;
    }
}

/* Near strrchr(text, character) (historical label crt_strlen, 0x0DEEA). */
uint8_t *crt_strlen(uint8_t *text, int16_t character) {
    uint16_t i = 0;
    while (text[i] != 0u) {
        ++i;
    }
    for (;;) {
        if (text[i] == (uint8_t)character) return text + i;
        if (i == 0u) return 0;
        --i;
    }
}

/* Near strlwr(text) (historical label crt_strlen_far, 0x0DF16). */
uint8_t *crt_strlen_far(uint8_t *text) {
    uint16_t i = 0;
    while (text[i] != 0u) {
        uint8_t ch = text[i];
        if (ch >= 'A' && ch <= 'Z') {
            text[i] = (uint8_t)(ch + 0x20u);
        }
        ++i;
    }
    return text;
}

/* 32-bit signed absolute value helper (0x0DFAC). */
static int32_t seg004_crt_labs32(int32_t value) {
    return (value < 0) ? -value : value;
}

/* labs(low, high) matching overlay_stubs.h (0x0DFAC). */
int16_t crt_labs(uint16_t low, uint16_t high) {
    int32_t value = (int32_t)(((uint32_t)high << 16) | (uint32_t)low);
    return (int16_t)seg004_crt_labs32(value);
}

/* srand(seed) (0x0DFC2). */
void crt_srand_and_rand(uint16_t seed) {
    crt_random_state_lo = seed;
    crt_random_state_hi = 0u;
}

/* rand() — standard Microsoft C LCG: state = state * 214013 + 2531011 (0x0DFD4). */
uint16_t crt_rand_body(void) {
    uint32_t next = crt_lmul(crt_random_state_lo, crt_random_state_hi, 0x43FDu, 0x0003u) + 0x00269EC3u;
    crt_random_state_lo = (uint16_t)(next & 0xFFFFu);
    crt_random_state_hi = (uint16_t)(next >> 16);
    return (uint16_t)((next >> 16) & 0x7FFFu);
}

/* =========================================================================
 * Section 4: DOS file ops, 32-bit arithmetic, far string/memory, argv/env
 *            (0x0E01A .. 0x0EAE1)
 * ========================================================================= */

/* Common DOS error translation (0x0E6F8..0x0E724).
 * Maps a DOS INT 21h error code in AL (or pre-translated CRT errno in AH)
 * into crt_errno_word (DS:0x27AC) via seg004_dos_errno_map (DS:0x28FA). */
static void seg004_crt_dos_error_to_errno(uint16_t error_word) {
    uint8_t low = (uint8_t)(error_word & 0xFFu);
    uint8_t high = (uint8_t)(error_word >> 8);
    int8_t translated;

    crt_dos_error_byte = low;
    if (high != 0u) {
        translated = (int8_t)high;
    } else {
        uint8_t code = low;
        if (crt_dos_major_version >= 3u) {
            if (code >= 0x22u) {
                code = 0x13u;
            } else if (code >= 0x20u) {
                code = 0x05u;
            }
        }
        if (code > 0x13u) {
            code = 0x13u;
        }
        translated = (int8_t)seg004_dos_errno_map[code];
    }
    crt_errno_word = (uint16_t)(int16_t)translated;
}

/* Shared DOS status return helpers (0x0E6D0, 0x0E6D8, 0x0E6E5). */
static int16_t seg004_crt_dos_result_zero_or_neg1(int16_t failed, uint16_t error_word) {
    if (!failed) {
        return 0;
    }
    seg004_crt_dos_error_to_errno(error_word);
    return -1;
}

static int16_t seg004_crt_dos_result_zero_or_code(int16_t failed, uint16_t error_word) {
    if (!failed) {
        return 0;
    }
    seg004_crt_dos_error_to_errno(error_word);
    return (int16_t)(uint8_t)error_word;
}

static int32_t seg004_crt_dos_result_val_or_neg1(int16_t failed, uint16_t error_word, int32_t value) {
    if (!failed) {
        return value;
    }
    seg004_crt_dos_error_to_errno(error_word);
    return -1;
}

/* _dos_delete(filename) (0x0E01A). */
static int16_t seg004_dos_delete(const uint8_t *filename) {
    uint8_t err = 0;
    int16_t failed = seg004_dos_delete_int21(filename, &err);
    return seg004_crt_dos_result_zero_or_neg1(failed, (uint16_t)err);
}

/* _dos_findfirst(pattern, attrib, dta) (0x0E033) and _dos_findnext(dta) (0x0E028). */
static int16_t seg004_dos_find_common(uint8_t dos_func, const uint8_t *pattern, uint16_t attrib, uint8_t *dta) {
    uint8_t *saved_dta = seg004_dos_get_dta();
    uint8_t err = 0;
    int16_t failed;

    seg004_dos_set_dta(dta);
    failed = seg004_dos_find_file_int21(dos_func, pattern, attrib, &err);
    seg004_dos_set_dta(saved_dta);
    return seg004_crt_dos_result_zero_or_code(failed, (uint16_t)err);
}

static int16_t seg004_dos_findnext(uint8_t *dta) {
    return seg004_dos_find_common(0x4Fu, 0, 0u, dta);
}

static int16_t seg004_dos_findfirst(const uint8_t *pattern, uint16_t attrib, uint8_t *dta) {
    return seg004_dos_find_common(0x4Eu, pattern, attrib, dta);
}

/* _dos_rawread(handle, buf, count, actual) (0x0E066). */
static int16_t seg004_dos_rawread(uint16_t handle, uint8_t *buf, uint16_t count, uint16_t *actual) {
    uint8_t err = 0;
    int16_t transferred;

    if (crt_device_hook_signature == 0xD6D6u && seg004_device_io_hook != 0) {
        seg004_device_io_hook();
    }
    transferred = seg004_dos_read_int21(handle, buf, count, &err);
    if (transferred < 0) {
        return seg004_crt_dos_result_zero_or_code(1, (uint16_t)err);
    }
    *actual = (uint16_t)transferred;
    return 0;
}

/* _dos_rawwrite(handle, buf, count, actual) (0x0E06D). */
static int16_t seg004_dos_rawwrite(uint16_t handle, const uint8_t *buf, uint16_t count, uint16_t *actual) {
    uint8_t err = 0;
    int16_t transferred;

    if (crt_device_hook_signature == 0xD6D6u && seg004_device_io_hook != 0) {
        seg004_device_io_hook();
    }
    transferred = seg004_dos_write_int21(handle, buf, count, &err);
    if (transferred < 0) {
        return seg004_crt_dos_result_zero_or_code(1, (uint16_t)err);
    }
    *actual = (uint16_t)transferred;
    return 0;
}

/* ABI entry for crt_dos_delete_and_find matching overlay_stubs.h (0x0E01A). */
int16_t crt_dos_delete_and_find(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3, uint16_t *actual) {
    (void)arg_1;
    (void)arg_2;
    (void)arg_3;
    (void)actual;
    return seg004_dos_delete(&seg004_ds_memory[(uint16_t)arg_0]);
}

/* 32-bit signed division _ldiv (0x0E096). */
int32_t crt_signed_long_divide(int32_t dividend, int32_t divisor) {
    return dividend / divisor;
}

/* 32-bit signed in-place division *p1 /= divisor (0x0E162). */
int16_t crt_ldiv_assign(uint16_t *p1, int16_t arg_1, int16_t arg_2) {
    int32_t dividend = (int32_t)(((uint32_t)p1[1] << 16) | (uint32_t)p1[0]);
    int32_t divisor = (int32_t)(((uint32_t)arg_2 << 16) | (uint32_t)arg_1);
    int32_t quotient = crt_signed_long_divide(dividend, divisor);
    p1[0] = (uint16_t)((uint32_t)quotient & 0xFFFFu);
    p1[1] = (uint16_t)((uint32_t)quotient >> 16);
    return (int16_t)p1[0];
}

/* _fstricmp(left, right) — case-insensitive far string comparison (0x0E20E). */
int16_t crt_far_stricmp(const uint8_t *left, const uint8_t *right) {
    uint16_t i = 0;
    for (;;) {
        uint8_t a = left[i];
        uint8_t b = right[i];
        if (a != b) {
            if (a >= 'A' && a <= 'Z') a = (uint8_t)(a + 0x20u);
            if (b >= 'A' && b <= 'Z') b = (uint8_t)(b + 0x20u);
            if (a < b) return -1;
            if (a > b) return 1;
        }
        if (a == 0u) return 0;
        ++i;
    }
}

/* _fstrncmp(s1, s2, n) (0x0E254). */
int16_t crt_far_strncmp(uint8_t *s1, uint8_t *s2, uint16_t n) {
    uint16_t i = 0;
    while (i < n) {
        uint8_t a = s1[i];
        uint8_t b = s2[i];
        if (a < b) return -1;
        if (a > b) return 1;
        if (a == 0u) return 0;
        ++i;
    }
    return 0;
}

/* _fstrncpy(destination, source, count) (0x0E290). */
uint8_t *crt_far_strncpy(uint8_t *destination, uint8_t *source, uint16_t count) {
    uint16_t i = 0;
    while (i < count && source[i] != 0u) {
        destination[i] = source[i];
        ++i;
    }
    while (i < count) {
        destination[i] = 0u;
        ++i;
    }
    return destination;
}

/* _fstrcmp(left, right) (0x0E324). */
int16_t crt_far_strcmp(uint8_t *left, uint8_t *right) {
    uint16_t i = 0;
    for (;;) {
        uint8_t a = left[i];
        uint8_t b = right[i];
        if (a < b) return -1;
        if (a > b) return 1;
        if (a == 0u) return 0;
        ++i;
    }
}

/* _fstrcpy(destination, source) (0x0E34E). */
uint8_t *crt_far_strcpy(uint8_t *destination, uint8_t *source) {
    uint16_t i = 0;
    for (;;) {
        destination[i] = source[i];
        if (source[i] == 0u) {
            break;
        }
        ++i;
    }
    return destination;
}

/* Runtime error banner helper (0x0E412..0x0E433). */
int16_t crt_startup_and_argv(void) {
    crt_write_to_handle_and_io(0x00FCu);
    if (seg004_startup_error_hook != 0) {
        seg004_startup_error_hook();
    }
    crt_write_to_handle_and_io(0x00FFu);
    return 0;
}

/* Null-pointer assignment checksum check at DS:0x0000..0x0041 (0x0E43A..0x0E45D). */
static int16_t seg004_crt_null_pointer_check(void) {
    uint8_t checksum = 0;
    uint16_t i;
    for (i = 0; i < 0x42u; ++i) {
        checksum ^= seg004_null_guard_area[i];
    }
    if (checksum == 0x55u) {
        return 0;
    }
    crt_startup_and_argv();
    crt_write_to_handle_and_io(1u);
    return 1;
}

/* Command-line argv parser (0x0E45E..0x0E5EF).
 * Queries DOS version, locates argv[0] after the double-NUL environment block
 * (DOS 3+), parses quoted/backslash-escaped arguments from PSP:0x0081 into
 * crt_startup_argc and crt_startup_argv. */
static void seg004_crt_parse_argv(uint8_t **argv_storage, uint8_t *string_storage) {
    uint16_t dos_ver = dos_get_version();
    uint16_t argc = 1;
    uint16_t cursor;
    uint8_t *dst = string_storage;
    uint16_t slot = 0;
    int16_t done;

    crt_startup_dos_version = dos_ver;

    /* Locate argv[0] after environment block on DOS >= 3.0 */
    if ((uint8_t)dos_ver != 2u) {
        const uint8_t *env = seg004_env_block;
        while (*env != 0u) {
            while (*env++ != 0u) {}
        }
        /* Skip second NUL and 2-byte string count word */
        seg004_argv0_string = (uint8_t *)(env + 3);
    }

    /* Copy argv[0] */
    argv_storage[slot++] = dst;
    if (seg004_argv0_string != 0) {
        const uint8_t *p = seg004_argv0_string;
        do {
            *dst++ = *p;
        } while (*p++ != 0u);
    } else {
        *dst++ = 0u;
    }

    /* Parse command tail at PSP:0x0081 with standard Microsoft C quoting rules */
    cursor = 0;
    done = 0;
    while (done == 0) {
        uint8_t ch;
        int16_t quoted = 0;

        do {
            ch = seg004_psp_cmd_tail[cursor++];
        } while (ch == ' ' || ch == '\t');

        if (ch == '\r' || ch == 0u) {
            break;
        }

        argv_storage[slot++] = dst;
        ++argc;
        --cursor;

        for (;;) {
            ch = seg004_psp_cmd_tail[cursor++];
            if (quoted == 0 && (ch == ' ' || ch == '\t')) {
                *dst++ = 0u;
                break;
            }
            if (ch == '\r' || ch == 0u) {
                *dst++ = 0u;
                done = 1;
                break;
            }
            if (ch == '"') {
                quoted ^= 1;
                continue;
            }
            if (ch == '\\') {
                uint16_t run = 0;
                do {
                    ++run;
                    ch = seg004_psp_cmd_tail[cursor++];
                } while (ch == '\\');

                if (ch != '"') {
                    while (run != 0u) {
                        *dst++ = '\\';
                        --run;
                    }
                    --cursor;
                    continue;
                }
                {
                    uint16_t odd = (uint16_t)(run & 1u);
                    run >>= 1;
                    while (run != 0u) {
                        *dst++ = '\\';
                        --run;
                    }
                    if (odd == 0u) {
                        quoted ^= 1;
                    } else {
                        *dst++ = '"';
                    }
                }
                continue;
            }
            *dst++ = ch;
        }
    }

    argv_storage[slot] = 0;
    crt_startup_argc = argc;
    crt_startup_argv = argv_storage;
}

/* Initialize C environment pointer array from DOS environment block (0x0E5F0).
 * Filters out the internal "_C_FILE_INFO=" entry. */
int16_t crt_init_environ(void) {
    const uint8_t *env = seg004_env_block;
    uint16_t entry_count = 0;
    uint16_t total_bytes = 0;
    uint8_t *str_buf;
    uint8_t **vec_buf;
    uint16_t out_idx = 0;
    uint16_t str_pos = 0;
    uint16_t i;

    if (seg004_psp_env_segment != 0u && env[0] != 0u) {
        const uint8_t *scan = env;
        while (*scan != 0u) {
            while (*scan++ != 0u) {}
            ++entry_count;
        }
        total_bytes = (uint16_t)((scan - env) + 1);
    }

    total_bytes = (uint16_t)((total_bytes + 1u) & 0xFFFEu);
    str_buf = seg004_crt_startup_alloc(total_bytes, 9u);
    vec_buf = (uint8_t **)seg004_crt_startup_alloc(
        (uint16_t)((uint16_t)(entry_count + 1u) * (uint16_t)sizeof(uint8_t *)), 9u);
    crt_environment_vector = vec_buf;

    if (entry_count != 0u) {
        const uint8_t *src = env;
        for (i = 0; i < entry_count; ++i) {
            uint16_t k;
            int16_t is_file_info = 1;
            for (k = 0; k < 12u; ++k) {
                if (src[k] != seg004_c_file_info_prefix[k]) {
                    is_file_info = 0;
                    break;
                }
            }
            if (is_file_info == 0) {
                vec_buf[out_idx++] = &str_buf[str_pos];
            }
            do {
                str_buf[str_pos++] = *src;
            } while (*src++ != 0u);
        }
    }
    vec_buf[out_idx] = 0;
    return 0;
}

/* Scan runtime diagnostic/device message table at DS:0x2B42 for `handle` (0x0E66D / 0x0E66E).
 * Entries are packed as (uint16_t id, NUL-terminated string), terminated by id == 0xFFFF. */
uint8_t *crt_lookup_device_name(uint16_t handle) {
    uint8_t *cursor = seg004_device_name_table;

    for (;;) {
        uint16_t entry_id = (uint16_t)((uint16_t)cursor[0] | ((uint16_t)cursor[1] << 8));
        cursor += 2;
        if (entry_id == handle) {
            return cursor;
        }
        if (entry_id == 0xFFFFu) {
            return 0;
        }
        while (*cursor++ != 0u) {}
    }
}

/* Write the runtime error/device message identified by `handle` to stderr (fd 2) (0x0E699). */
void crt_write_to_handle_and_io(uint16_t handle) {
    uint8_t *message = crt_lookup_device_name(handle);
    uint16_t length;
    uint8_t err = 0;

    if (message == 0) {
        return;
    }

    length = crt_memcpy_near(message);
    if (crt_device_hook_signature == 0xD6D6u && seg004_device_io_hook != 0) {
        seg004_device_io_hook();
    }
    seg004_dos_write_int21(2u, message, length, &err);
}

/* _filbuf(stream) — refill input buffer and return next unsigned byte or -1 (0x0E726). */
int16_t crt_util_0E726(struct CrtStream *stream) {
    uint8_t flags = stream->flags;
    struct CrtBufferInfo *info;
    int16_t bytes_read;

    if ((flags & 0x83u) == 0u || (flags & 0x40u) != 0u) {
        return -1;
    }
    if ((flags & 0x02u) != 0u) {
        stream->flags |= 0x20u;
        return -1;
    }

    flags |= 0x01u;
    stream->flags = flags;
    info = &crt_buffer_info[stream - crt_streams];

    if ((flags & 0x0Cu) == 0u && (info->flags & 0x01u) == 0u) {
        seg004_crt_initialize_stream_buffer(stream);
    }

    stream->current = stream->base;
    bytes_read = seg004_dos_read_handle((uint16_t)stream->handle, stream->base, info->size);
    if (bytes_read == 0) {
        stream->flags |= 0x10u;
        stream->remaining = 0u;
        return -1;
    }
    if (bytes_read == -1) {
        stream->flags |= 0x20u;
        stream->remaining = 0u;
        return -1;
    }

    if ((crt_handle_flags[stream->handle] & 0x82u) == 0x82u &&
        (stream->flags & 0x82u) == 0u) {
        info->flags |= 0x20u;
    }

    stream->remaining = (uint16_t)((uint16_t)bytes_read - 1u);
    return (int16_t)(uint8_t)(*stream->current++);
}

/* _flsbuf(character, stream) — flush output buffer and write one byte (0x0E7BC). */
int16_t crt_fputc(uint16_t character, struct CrtStream *stream) {
    uint8_t flags = stream->flags;
    struct CrtBufferInfo *info;
    uint16_t handle;
    uint16_t expected;
    int16_t written;

    if ((flags & 0x82u) == 0u || (flags & 0x40u) != 0u) {
        stream->flags |= 0x20u;
        return -1;
    }

    stream->remaining = 0u;
    if ((flags & 0x01u) != 0u) {
        if ((flags & 0x10u) == 0u) {
            stream->flags |= 0x20u;
            return -1;
        }
        stream->current = stream->base;
        flags &= (uint8_t)~0x01u;
    }

    flags = (uint8_t)((flags | 0x02u) & (uint8_t)~0x10u);
    stream->flags = flags;
    info = &crt_buffer_info[stream - crt_streams];
    handle = (uint16_t)stream->handle;

    if ((flags & 0x08u) == 0u && (info->flags & 0x01u) == 0u) {
        int16_t direct = ((flags & 0x04u) != 0u);
        if (!direct) {
            if ((stream == &crt_streams[1] || stream == &crt_streams[2] || stream == &crt_streams[4]) &&
                (crt_handle_flags[handle] & 0x40u) != 0u) {
                direct = 1;
            } else {
                seg004_crt_initialize_stream_buffer(stream);
                if ((stream->flags & 0x08u) == 0u) {
                    direct = 1;
                }
            }
        }
        if (direct) {
            uint8_t ch = (uint8_t)character;
            written = seg004_dos_write_handle(handle, &ch, 1u);
            if (written != 1) {
                stream->flags |= 0x20u;
                return -1;
            }
            return (int16_t)ch;
        }
    }

    expected = (uint16_t)(stream->current - stream->base);
    stream->current = stream->base + 1;
    stream->remaining = (uint16_t)(info->size - 1u);

    if (expected != 0u) {
        written = seg004_dos_write_handle(handle, stream->base, expected);
    } else {
        if ((crt_handle_flags[handle] & 0x20u) != 0u) {
            seg004_dos_lseek_impl(handle, 0, 2u);
        }
        written = 0;
        expected = 0u;
    }

    stream->base[0] = (uint8_t)character;
    if ((uint16_t)written != expected) {
        stream->flags |= 0x20u;
        return -1;
    }
    return (int16_t)(uint8_t)character;
}

/* Free a stream's heap-allocated I/O buffer if present (0x0E8A0). */
void crt_stream_free_buffer(struct CrtStream *stream) {
    uint8_t flags = stream->flags;
    if ((flags & 0x83u) != 0u && (flags & 0x08u) != 0u) {
        seg004_crt_free_buffer(stream->base);
        stream->flags &= (uint8_t)~0x08u;
        stream->base = 0;
        stream->current = 0;
        stream->remaining = 0u;
    }
}

/* Open a file and initialize `stream` (0x0E8CC). */
struct CrtStream *crt_fopen(
    uint8_t *filename,
    int8_t *mode,
    uint16_t access_arg,
    struct CrtStream *stream
) {
    uint16_t mode_bits;
    uint8_t stream_flags;
    uint16_t parse_enabled = 1u;
    int16_t handle;
    struct CrtBufferInfo *info;

    switch (*mode) {
    case 'r':
        mode_bits = 0x0000u;
        stream_flags = 0x01u;
        break;
    case 'w':
        mode_bits = 0x0301u;
        stream_flags = 0x02u;
        break;
    case 'a':
        mode_bits = 0x0109u;
        stream_flags = 0x02u;
        break;
    default:
        return 0;
    }

    for (++mode; *mode != 0 && parse_enabled != 0u; ++mode) {
        switch (*mode) {
        case '+':
            if ((mode_bits & 0x0002u) != 0u) {
                parse_enabled = 0u;
            } else {
                mode_bits = (uint16_t)((mode_bits | 0x0002u) & (uint16_t)~0x0001u);
                stream_flags = 0x80u;
            }
            break;
        case 't':
            if ((mode_bits & 0xC000u) != 0u) {
                parse_enabled = 0u;
            } else {
                mode_bits |= 0x4000u;
            }
            break;
        case 'b':
            if ((mode_bits & 0xC000u) != 0u) {
                parse_enabled = 0u;
            } else {
                mode_bits |= 0x8000u;
            }
            break;
        default:
            parse_enabled = 0u;
            break;
        }
    }

    handle = crt_dos_open(filename, mode_bits, access_arg, 0x01A4u);
    if (handle < 0) {
        return 0;
    }

    ++crt_stream_counter;
    info = &crt_buffer_info[stream - crt_streams];
    stream->flags = stream_flags;
    info->flags = 0u;
    stream->remaining = 0u;
    info->reserved_word = 0u;
    stream->current = 0;
    stream->base = 0;
    stream->handle = (uint8_t)handle;
    return stream;
}

/* Allocate or reuse a temporary 512-byte stdout/stderr/stdprn buffer (0x0E9B4). */
int16_t crt_stream_alloc_buffer(struct CrtStream *input_stream) {
    struct CrtCachedBuffer *cache;
    struct CrtBufferInfo *info;
    uint8_t *buffer;

    if (input_stream == &crt_streams[1]) {
        cache = &crt_cached_standard_buffers[0];
    } else if (input_stream == &crt_streams[2]) {
        cache = &crt_cached_standard_buffers[1];
    } else if (input_stream == &crt_streams[4]) {
        cache = &crt_cached_standard_buffers[2];
    } else {
        return 0;
    }

    info = &crt_buffer_info[input_stream - crt_streams];
    if ((input_stream->flags & 0x0Cu) != 0u || (info->flags & 0x01u) != 0u) {
        return 0;
    }

    buffer = cache->pointer;
    if (buffer == 0) {
        buffer = crt_allocate_buffer(512u);
        if (buffer == 0) {
            return 0;
        }
        cache->pointer = buffer;
    }

    input_stream->base = buffer;
    input_stream->current = buffer;
    input_stream->remaining = 512u;
    info->size = 512u;
    input_stream->flags |= 0x02u;
    info->flags = 0x11u;
    return 1;
}

/* Flush a temporary standard-stream buffer after printf/fprintf and optionally detach it (0x0EA27). */
void crt_stream_flush_check(uint16_t should_reset, struct CrtStream *stream) {
    struct CrtBufferInfo *info = &crt_buffer_info[stream - crt_streams];

    if ((info->flags & 0x10u) == 0u) {
        return;
    }
    if ((crt_handle_flags[stream->handle] & 0x40u) == 0u) {
        return;
    }

    crt_fclose(stream);
    if (should_reset != 0u) {
        info->flags = 0u;
        info->size = 0u;
        stream->current = 0;
        stream->base = 0;
    }
}

/* fflush(stream) — flush a single stream or all streams if stream == NULL (0x0EA66). */
int16_t crt_fclose(struct CrtStream *stream) {
    int16_t result = 0;
    uint8_t flags;

    if (stream == 0) {
        return crt_fcloseall(0);
    }

    flags = stream->flags;
    if ((flags & 0x03u) == 0x02u) {
        struct CrtBufferInfo *info = &crt_buffer_info[stream - crt_streams];
        if ((flags & 0x08u) != 0u || (info->flags & 0x01u) != 0u) {
            int16_t dirty = (int16_t)(stream->current - stream->base);
            if (dirty > 0) {
                int16_t wrote = seg004_dos_write_handle(
                    (uint16_t)stream->handle, stream->base, (uint16_t)dirty);
                if (wrote != dirty) {
                    stream->flags |= 0x20u;
                    result = -1;
                }
            }
        }
    }

    stream->current = stream->base;
    stream->remaining = 0u;
    return result;
}

/* flushall() entry (0x0EADA). */
int16_t crt_fflush_all_entry(void) {
    return crt_fcloseall(1);
}

/* =========================================================================
 * Section 5: Stream scan, printf formatter core, low-level DOS/heap I/O,
 *            atol, ftell, and setvbuf (0x0EAE2 .. 0x0F695)
 * ========================================================================= */

/* Internal flush-all dispatcher (0x0EAE2).
 * mode == 1: returns number of open streams successfully flushed (flushall).
 * mode == 0: returns 0 on success or -1 if any stream failed (fflush(NULL)). */
int16_t crt_fcloseall(int16_t mode) {
    struct CrtStream *record = &crt_streams[0];
    int16_t flushed_count = 0;
    int16_t status = 0;

    while (record <= crt_last_stream) {
        if ((record->flags & 0x83u) != 0u) {
            if (crt_fclose(record) == -1) {
                status = -1;
            } else {
                ++flushed_count;
            }
        }
        ++record;
    }

    return (mode == 1) ? flushed_count : status;
}

/* Helper for crt_format_stream_core: write one character to stream (0x0EF7A). */
static int16_t seg004_fmt_write_char(struct CrtStream *stream, uint8_t ch) {
    int16_t next_rem = (int16_t)(stream->remaining - 1u);
    stream->remaining = (uint16_t)next_rem;
    if (next_rem >= 0) {
        *stream->current++ = ch;
        return 0;
    }
    return (crt_fputc((uint16_t)ch, stream) == -1) ? -1 : 0;
}

/* Helper for crt_format_stream_core: write `count` bytes from `text` (0x0EFA4). */
static void seg004_fmt_write_string(
    struct CrtStream *stream,
    const uint8_t *text,
    uint16_t count,
    int16_t *chars_written
) {
    uint16_t i;
    int16_t err = 0;

    if (count == 0u) {
        return;
    }
    *chars_written = (int16_t)(*chars_written + (int16_t)count);
    for (i = 0; i < count; ++i) {
        err |= seg004_fmt_write_char(stream, text[i]);
    }
    if (err != 0) {
        *chars_written = -1;
    }
}

/* Helper for crt_format_stream_core: repeat character `ch` `count` times (0x0EFC2). */
static void seg004_fmt_write_repeat(
    struct CrtStream *stream,
    uint8_t ch,
    uint16_t count,
    int16_t *chars_written
) {
    uint16_t i;
    int16_t err = 0;

    if (count == 0u) {
        return;
    }
    *chars_written = (int16_t)(*chars_written + (int16_t)count);
    for (i = 0; i < count; ++i) {
        err |= seg004_fmt_write_char(stream, ch);
    }
    if (err != 0) {
        *chars_written = -1;
    }
}

/* Helper for crt_format_stream_core: format unsigned 32-bit `value` backwards
 * into `end_ptr` in base `radix` with minimum `min_digits` digits (0x0EFDE).
 * Returns pointer to first generated digit and writes length into `*out_len`. */
static uint8_t *seg004_fmt_u32_backwards(
    uint32_t value,
    uint16_t radix,
    int16_t min_digits,
    uint8_t hex_offset,
    uint8_t *end_ptr,
    uint16_t *out_len
) {
    uint8_t *p = end_ptr;
    while (min_digits > 0 || value != 0u) {
        uint8_t digit = (uint8_t)((value % radix) + '0');
        value /= radix;
        if (digit > '9') {
            digit = (uint8_t)(digit + hex_offset);
        }
        *p-- = digit;
        --min_digits;
    }
    *out_len = (uint16_t)(end_ptr - p);
    return p + 1;
}

/* Read a 16-bit argument word from the emulated argument buffer (0x0EF49). */
static uint16_t seg004_fmt_pop_u16(const uint8_t **arg_cursor) {
    const uint8_t *p = *arg_cursor;
    uint16_t v = (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
    *arg_cursor = p + 2;
    return v;
}

/* Read a 32-bit argument word pair from the emulated argument buffer (0x0EF51). */
static uint32_t seg004_fmt_pop_u32(const uint8_t **arg_cursor) {
    uint16_t lo = seg004_fmt_pop_u16(arg_cursor);
    uint16_t hi = seg004_fmt_pop_u16(arg_cursor);
    return ((uint32_t)hi << 16) | (uint32_t)lo;
}

/* Read a near or far pointer argument according to flags bit 0x20 (0x0EF5D). */
static uint8_t *seg004_fmt_pop_ptr(const uint8_t **arg_cursor, uint8_t flags) {
    if ((flags & 0x20u) != 0u) {
        uint16_t off = seg004_fmt_pop_u16(arg_cursor);
        uint16_t seg = seg004_fmt_pop_u16(arg_cursor);
        if (off == 0u && seg == 0u) {
            return 0;
        }
        return dos_make_far_ptr(seg, off);
    } else {
        uint16_t off = seg004_fmt_pop_u16(arg_cursor);
        if (off == 0u) {
            return 0;
        }
        return &seg004_ds_memory[off];
    }
}

/* Microsoft C _output printf formatting engine (0x0EB3E..0x0F014).
 * Table-driven 8-state parser handling flags (-, +, space, #, 0), width,
 * precision, size modifiers (l, F, N, L, h), and conversions (d, i, u, x, X,
 * o, c, s, n, p, e, E, f, g, G). */
int16_t crt_format_stream_core(struct CrtStream *stream, uint8_t *format, uint16_t argument_offset) {
    const uint8_t *fmt = format;
    const uint8_t *arg_cursor = &seg004_ds_memory[argument_offset];
    int16_t chars_written = 0;
    uint8_t state = 0u;
    uint8_t flags = 0u;       /* [bp-0x04]: 01='+', 02=' ', 04='-', 08='0', 10='l', 20='F', 40=signed, 80='#' */
    uint8_t flags2 = 0u;      /* [bp-0x03]: 01=negative, 02=octal#, 04='L', 08='h', 10='N' */
    uint8_t hex_offset = 0u;  /* [bp-0x01]: 0x07 for 'A'..'F', 0x27 for 'a'..'f' */
    int16_t width = 0;        /* [bp-0x0A] */
    int16_t precision = -1;   /* [bp-0x0C] */
    uint8_t prefix[2];        /* [bp-0x0E..0x0D] */
    uint16_t prefix_len = 0u; /* [bp-0x10] */
    int16_t capexp = 0;       /* [bp-0x12] */
    uint8_t work_buf[360];

    for (;;) {
        uint8_t ch = *fmt++;
        uint8_t char_class;

        if (ch == 0u || chars_written < 0) {
            return chars_written;
        }

        if (ch >= 0x20u && (uint8_t)(ch - 0x20u) <= 0x58u) {
            char_class = (uint8_t)(seg004_printf_state_table[ch - 0x20u] & 0x0Fu);
        } else {
            char_class = 0u;
        }
        state = (uint8_t)(seg004_printf_state_table[(uint8_t)((char_class << 3) + state)] >> 4);

        switch (state) {
        case 0: /* ST_NORMAL */
            seg004_fmt_write_repeat(stream, ch, 1u, &chars_written);
            break;

        case 1: /* ST_PERCENT */
            prefix_len = 0u;
            width = 0;
            capexp = 0;
            flags = 0u;
            flags2 = 0u;
            precision = -1;
            break;

        case 2: /* ST_FLAG */
            if (ch == '-') {
                flags |= 0x04u;
            } else if (ch == '+') {
                flags |= 0x01u;
            } else if (ch == ' ') {
                flags |= 0x02u;
            } else if (ch == '#') {
                flags |= 0x80u;
            } else {
                flags |= 0x08u; /* '0' */
            }
            break;

        case 3: /* ST_WIDTH */
            if (ch == '*') {
                int16_t w = (int16_t)seg004_fmt_pop_u16(&arg_cursor);
                if (w < 0) {
                    w = (int16_t)(-w);
                    flags |= 0x04u;
                }
                width = w;
            } else {
                width = (int16_t)(width * 10 + (int16_t)(ch - '0'));
            }
            break;

        case 4: /* ST_DOT */
            precision = 0;
            break;

        case 5: /* ST_PRECIS */
            if (ch == '*') {
                int16_t p = (int16_t)seg004_fmt_pop_u16(&arg_cursor);
                precision = (p < 0) ? -1 : p;
            } else {
                precision = (int16_t)(precision * 10 + (int16_t)(ch - '0'));
            }
            break;

        case 6: /* ST_SIZE */
            if (ch == 'l') {
                flags |= 0x10u;
            } else if (ch == 'F') {
                flags |= 0x20u;
            } else if (ch == 'N') {
                flags2 |= 0x10u;
            } else if (ch == 'L') {
                flags2 |= 0x04u;
            } else {
                flags2 |= 0x08u; /* 'h' */
            }
            break;

        case 7: /* ST_TYPE */
        default: {
            const uint8_t *text = work_buf;
            uint16_t text_len = 0u;
            int16_t emit_formatted = 1;
            uint8_t radix = 0u;

            switch (ch) {
            case 'd':
            case 'i':
                flags |= 0x40u;
                radix = 10u;
                break;

            case 'u':
                radix = 10u;
                break;

            case 'X':
            case 'x':
                hex_offset = (ch == 'X') ? 0x07u : 0x27u;
                if ((flags & 0x80u) != 0u) {
                    prefix_len = 2u;
                    prefix[0] = '0';
                    prefix[1] = (uint8_t)(0x51u + hex_offset); /* 'X' or 'x' */
                }
                radix = 16u;
                break;

            case 'o':
                if ((flags & 0x80u) != 0u) {
                    flags2 |= 0x02u;
                }
                radix = 8u;
                break;

            case 'c':
                work_buf[0] = (uint8_t)seg004_fmt_pop_u16(&arg_cursor);
                text = work_buf;
                text_len = 1u;
                break;

            case 's': {
                const uint8_t *str = seg004_fmt_pop_ptr(&arg_cursor, flags);
                if (str == 0) {
                    text = seg004_null_string;
                    text_len = seg004_null_string_len;
                } else {
                    uint16_t max_len = (precision < 0) ? 0xFFFFu : (uint16_t)precision;
                    uint16_t len = 0u;
                    while (len < max_len && str[len] != 0u) {
                        ++len;
                    }
                    text = str;
                    text_len = len;
                }
                break;
            }

            case 'n': {
                uint8_t *out_ptr = seg004_fmt_pop_ptr(&arg_cursor, flags);
                if (out_ptr != 0) {
                    out_ptr[0] = (uint8_t)((uint16_t)chars_written & 0xFFu);
                    out_ptr[1] = (uint8_t)((uint16_t)chars_written >> 8);
                    if ((flags & 0x10u) != 0u) {
                        out_ptr[2] = 0u;
                        out_ptr[3] = 0u;
                    }
                }
                emit_formatted = 0;
                break;
            }

            case 'p': {
                uint16_t dummy_len = 0u;
                hex_offset = 0x07u;
                if ((flags & 0x30u) != 0u && (flags2 & 0x18u) == 0u) {
                    uint32_t ptr_val = seg004_fmt_pop_u32(&arg_cursor);
                    seg004_fmt_u32_backwards(ptr_val & 0xFFFFu, 16u, 4, hex_offset, &work_buf[8], &dummy_len);
                    seg004_fmt_u32_backwards(ptr_val >> 16, 16u, 4, hex_offset, &work_buf[3], &dummy_len);
                    work_buf[4] = ':';
                    text = work_buf;
                    text_len = 9u;
                } else {
                    uint16_t off_val = ((flags & 0x30u) != 0u)
                        ? (uint16_t)seg004_fmt_pop_u32(&arg_cursor)
                        : seg004_fmt_pop_u16(&arg_cursor);
                    seg004_fmt_u32_backwards(off_val, 16u, 4, hex_offset, &work_buf[3], &dummy_len);
                    text = work_buf;
                    text_len = 4u;
                }
                break;
            }

            default: {
                /* Floating-point conversions: e, E, f, g, G */
                int16_t lower_spec;
                uint8_t *fp_text = work_buf;

                if (ch == 'E' || ch == 'G') {
                    ++capexp;
                }
                flags |= 0x40u;
                lower_spec = (int16_t)(uint8_t)(ch | 0x20u);
                if (precision < 0) {
                    precision = 6;
                } else if (precision == 0 && lower_spec == 'g') {
                    precision = 1;
                }

                if ((flags2 & 0x04u) != 0u) {
                    if (seg004_fmt_long_double_hook != 0) {
                        seg004_fmt_long_double_hook(arg_cursor, work_buf, lower_spec, precision, capexp);
                    }
                    arg_cursor += 10;
                } else {
                    if (seg004_fmt_double_hook != 0) {
                        seg004_fmt_double_hook(arg_cursor, work_buf, lower_spec, precision, capexp);
                    }
                    arg_cursor += 8;
                }

                if ((flags & 0x80u) != 0u && precision == 0 && seg004_fmt_force_point_hook != 0) {
                    seg004_fmt_force_point_hook(work_buf);
                }
                if (lower_spec == 'g' && (flags & 0x80u) == 0u && seg004_fmt_strip_zeros_hook != 0) {
                    seg004_fmt_strip_zeros_hook(work_buf);
                }
                if (*fp_text == '-') {
                    ++fp_text;
                    flags2 |= 0x01u;
                }
                text = fp_text;
                text_len = 0u;
                while (fp_text[text_len] != 0u) {
                    ++text_len;
                }
                break;
            }
            }

            /* Integer formatting path (d, i, u, x, X, o) */
            if (radix != 0u) {
                uint32_t number;
                uint8_t *num_start;

                if ((flags & 0x10u) != 0u) {
                    number = seg004_fmt_pop_u32(&arg_cursor);
                } else {
                    uint16_t w = seg004_fmt_pop_u16(&arg_cursor);
                    number = ((flags & 0x40u) != 0u)
                        ? (uint32_t)(int32_t)(int16_t)w
                        : (uint32_t)w;
                }

                if ((flags & 0x40u) != 0u && (int32_t)number < 0) {
                    flags2 |= 0x01u;
                    number = (uint32_t)(-(int32_t)number);
                }

                if (precision < 0) {
                    precision = 1;
                } else {
                    flags &= (uint8_t)~0x08u; /* Precision disables '0' padding */
                }

                if (number == 0u) {
                    prefix_len = 0u;
                }

                num_start = seg004_fmt_u32_backwards(
                    number, (uint16_t)radix, precision, hex_offset, &work_buf[350], &text_len);

                if ((flags2 & 0x02u) != 0u && (text_len == 0u || *num_start != '0')) {
                    --num_start;
                    *num_start = '0';
                    ++text_len;
                }
                text = num_start;
            }

            if (emit_formatted != 0) {
                int16_t padding;

                if ((flags & 0x40u) != 0u) {
                    if ((flags2 & 0x01u) != 0u) {
                        prefix[0] = '-';
                        prefix_len = 1u;
                    } else if ((flags & 0x01u) != 0u) {
                        prefix[0] = '+';
                        prefix_len = 1u;
                    } else if ((flags & 0x02u) != 0u) {
                        prefix[0] = ' ';
                        prefix_len = 1u;
                    }
                }

                padding = (int16_t)(width - (int16_t)text_len - (int16_t)prefix_len);
                if (padding < 0) {
                    padding = 0;
                }

                if ((flags & 0x0Cu) == 0u) {
                    seg004_fmt_write_repeat(stream, ' ', (uint16_t)padding, &chars_written);
                }
                seg004_fmt_write_string(stream, prefix, prefix_len, &chars_written);
                if ((flags & 0x08u) != 0u && (flags & 0x04u) == 0u) {
                    seg004_fmt_write_repeat(stream, '0', (uint16_t)padding, &chars_written);
                }
                seg004_fmt_write_string(stream, text, text_len, &chars_written);
                if ((flags & 0x04u) != 0u) {
                    seg004_fmt_write_repeat(stream, ' ', (uint16_t)padding, &chars_written);
                }
            }
            break;
        }
        }
    }
}

/* Allocate a free FILE stream slot from crt_streams[0..19] (0x0F016). */
struct CrtStream *crt_allocate_stream_slot_body(void) {
    struct CrtStream *record = &crt_streams[0];

    while (record <= crt_last_stream) {
        if ((record->flags & 0x83u) == 0u) {
            record->remaining = 0u;
            record->flags = 0u;
            record->base = 0;
            record->current = 0;
            record->handle = 0xFFu;
            return record;
        }
        ++record;
    }
    return 0;
}

/* Close a DOS file handle via INT 21h AH=3Eh (0x0F04A). */
int16_t crt_dos_close_handle(uint16_t handle) {
    uint8_t err = 0;
    int16_t failed;

    if (handle >= crt_dos_handle_limit) {
        return seg004_crt_dos_result_zero_or_neg1(1, 0x0900u);
    }

    failed = seg004_dos_close_int21(handle, &err);
    if (!failed) {
        crt_handle_flags[handle] = 0u;
        return 0;
    }
    return seg004_crt_dos_result_zero_or_neg1(1, (uint16_t)err);
}

/* Low-level 32-bit DOS lseek via INT 21h AH=42h with negative-offset bounds check (0x0F06A). */
static int32_t seg004_dos_lseek_impl(uint16_t handle, int32_t offset, uint16_t whence) {
    uint8_t err = 0;
    int32_t pos;

    if (handle >= crt_dos_handle_limit) {
        return seg004_crt_dos_result_val_or_neg1(1, 0x0900u, -1);
    }

    if (offset < 0) {
        if (whence == 0u) {
            return seg004_crt_dos_result_val_or_neg1(1, 0x1600u, -1);
        }
        pos = seg004_dos_lseek_int21(handle, 0, 1u, &err);
        if (pos < 0) {
            return seg004_crt_dos_result_val_or_neg1(1, (uint16_t)err, -1);
        }
        if ((whence & 2u) != 0u) {
            int32_t saved_pos = pos;
            int32_t end_pos = seg004_dos_lseek_int21(handle, 0, 2u, &err);
            if (end_pos + offset < 0) {
                seg004_dos_lseek_int21(handle, saved_pos, 0u, &err);
                return seg004_crt_dos_result_val_or_neg1(1, 0x1600u, -1);
            }
        } else {
            if (pos + offset < 0) {
                return seg004_crt_dos_result_val_or_neg1(1, 0x1600u, -1);
            }
        }
    }

    pos = seg004_dos_lseek_int21(handle, offset, (uint8_t)whence, &err);
    if (pos < 0) {
        return seg004_crt_dos_result_val_or_neg1(1, (uint16_t)err, -1);
    }
    crt_handle_flags[handle] &= (uint8_t)~0x02u;
    return pos;
}

/* ABI entry for crt_dos_seek_handle matching overlay_stubs.h (0x0F06A). */
int16_t crt_dos_seek_handle(uint16_t handle, uint16_t offset_low, uint16_t offset_high, uint16_t whence) {
    int32_t offset = (int32_t)(((uint32_t)offset_high << 16) | (uint32_t)offset_low);
    return (int16_t)seg004_dos_lseek_impl(handle, offset, whence);
}

/* Low-level DOS read with text-mode CR/LF and Ctrl-Z translation (0x0F0E4..0x0F1CC). */
static int16_t seg004_dos_read_handle(uint16_t handle, uint8_t *buf, uint16_t count) {
    uint8_t err = 0;
    int16_t raw_read;

    if (handle >= crt_dos_handle_limit) {
        return (int16_t)seg004_crt_dos_result_val_or_neg1(1, 0x0900u, -1);
    }
    if (count == 0u || (crt_handle_flags[handle] & 0x02u) != 0u) {
        return 0;
    }

    if (crt_device_hook_signature == 0xD6D6u && seg004_device_io_hook != 0) {
        seg004_device_io_hook();
    }

    raw_read = seg004_dos_read_int21(handle, buf, count, &err);
    if (raw_read < 0) {
        return (int16_t)seg004_crt_dos_result_val_or_neg1(1, (uint16_t)(0x0900u | (uint16_t)err), -1);
    }

    if ((crt_handle_flags[handle] & 0x80u) == 0u) {
        return raw_read;
    }

    /* Text mode translation: strip CR from CR/LF pairs, stop on Ctrl-Z (0x1A). */
    crt_handle_flags[handle] &= (uint8_t)~0x04u;
    if (raw_read == 0) {
        return 0;
    }

    {
        uint16_t remaining = (uint16_t)raw_read;
        const uint8_t *src = buf;
        uint8_t *dst = buf;

        if (*src == '\n') {
            crt_handle_flags[handle] |= 0x04u;
        }

        while (remaining != 0u) {
            uint8_t ch = *src++;
            if (ch == '\r') {
                if (remaining > 1u) {
                    if (*src == '\n') {
                        /* Drop CR before LF */
                        --remaining;
                        continue;
                    }
                    *dst++ = '\r';
                    --remaining;
                    continue;
                }

                /* CR at the very end of the read buffer: peek next byte */
                if ((crt_handle_flags[handle] & 0x40u) != 0u) {
                    uint16_t dev_info = 0;
                    uint8_t peek_ch = 0;
                    seg004_dos_ioctl_get_devinfo(handle, &dev_info);
                    if ((dev_info & 0x0020u) == 0u) {
                        if (seg004_dos_read_int21(handle, &peek_ch, 1u, &err) < 0) {
                            return (int16_t)seg004_crt_dos_result_val_or_neg1(1, (uint16_t)err, -1);
                        }
                    }
                    *dst++ = '\n';
                } else {
                    uint8_t peek_ch = 0;
                    int16_t peek_got = seg004_dos_read_int21(handle, &peek_ch, 1u, &err);
                    if (peek_got < 0) {
                        return (int16_t)seg004_crt_dos_result_val_or_neg1(1, (uint16_t)err, -1);
                    }
                    if (peek_got == 0) {
                        *dst++ = '\r';
                    } else if (count == 1u && peek_ch == '\n') {
                        *dst++ = '\n';
                    } else {
                        seg004_dos_lseek_int21(handle, -1, 1u, &err);
                        if (peek_ch != '\n') {
                            *dst++ = '\r';
                        }
                    }
                }
                --remaining;
                continue;
            }

            if (ch == 0x1Au) {
                crt_handle_flags[handle] |= 0x02u;
                break;
            }
            *dst++ = ch;
            --remaining;
        }

        return (int16_t)(dst - buf);
    }
}

/* Flush helper for text-mode write buffer (0x0F282..0x0F2A2). */
static int16_t seg004_dos_write_flush_buf(
    uint16_t handle,
    const uint8_t *buf,
    uint16_t len,
    uint16_t *total_written,
    uint8_t *out_err
) {
    int16_t wrote;
    if (len == 0u) {
        return 0;
    }
    wrote = seg004_dos_write_int21(handle, buf, len, out_err);
    if (wrote < 0) {
        return -1;
    }
    *total_written = (uint16_t)(*total_written + (uint16_t)wrote);
    if ((uint16_t)wrote < len) {
        return 1;
    }
    return 0;
}

/* Low-level DOS write with append seek and text-mode LF -> CR/LF expansion (0x0F1CE..0x0F30D). */
static int16_t seg004_dos_write_handle(uint16_t handle, const uint8_t *buf, uint16_t count) {
    uint8_t err = 0;
    int16_t wrote;

    if (handle >= crt_dos_handle_limit) {
        return (int16_t)seg004_crt_dos_result_val_or_neg1(1, 0x0900u, -1);
    }

    if (crt_device_hook_signature == 0xD6D6u && seg004_device_io_hook != 0) {
        seg004_device_io_hook();
    }

    if ((crt_handle_flags[handle] & 0x20u) != 0u) {
        if (seg004_dos_lseek_int21(handle, 0, 2u, &err) < 0) {
            return (int16_t)seg004_crt_dos_result_val_or_neg1(1, (uint16_t)err, -1);
        }
    }

    /* Text mode: expand LF to CR/LF if any LF is present in buf */
    if ((crt_handle_flags[handle] & 0x80u) != 0u && count != 0u) {
        uint16_t scan = 0;
        while (scan < count && buf[scan] != '\n') {
            ++scan;
        }
        if (scan < count) {
            uint16_t avail_stack = seg004_crt_stack_available();
            uint16_t chunk_cap = (avail_stack >= 0x0228u) ? 512u : 128u;
            uint8_t xlat_buf[512];
            uint16_t out_pos = 0u;
            uint16_t total_written = 0u;
            uint16_t cr_added = 0u;
            uint16_t i;
            int16_t flush_rc = 0;

            for (i = 0; i < count; ++i) {
                uint8_t ch = buf[i];
                if (ch == '\n') {
                    if (out_pos >= chunk_cap) {
                        flush_rc = seg004_dos_write_flush_buf(handle, xlat_buf, out_pos, &total_written, &err);
                        out_pos = 0u;
                        if (flush_rc != 0) {
                            break;
                        }
                    }
                    xlat_buf[out_pos++] = '\r';
                    ++cr_added;
                }
                if (out_pos >= chunk_cap) {
                    flush_rc = seg004_dos_write_flush_buf(handle, xlat_buf, out_pos, &total_written, &err);
                    out_pos = 0u;
                    if (flush_rc != 0) {
                        break;
                    }
                }
                xlat_buf[out_pos++] = ch;
            }

            if (flush_rc == 0) {
                flush_rc = seg004_dos_write_flush_buf(handle, xlat_buf, out_pos, &total_written, &err);
            }

            if (flush_rc != 0 && total_written == 0u) {
                if (flush_rc < 0) {
                    return (int16_t)seg004_crt_dos_result_val_or_neg1(
                        1, (uint16_t)(0x0900u | (uint16_t)err), -1);
                }
                if ((crt_handle_flags[handle] & 0x40u) != 0u && buf[0] == 0x1Au) {
                    return 0;
                }
                return (int16_t)seg004_crt_dos_result_val_or_neg1(1, 0x1C00u, -1);
            }
            return (int16_t)(uint16_t)(total_written - cr_added);
        }
    }

    if (count == 0u) {
        return 0;
    }

    wrote = seg004_dos_write_int21(handle, buf, count, &err);
    if (wrote < 0) {
        return (int16_t)seg004_crt_dos_result_val_or_neg1(
            1, (uint16_t)(0x0900u | (uint16_t)err), -1);
    }
    if (wrote == 0) {
        if ((crt_handle_flags[handle] & 0x40u) != 0u && buf[0] == 0x1Au) {
            return 0;
        }
        return (int16_t)seg004_crt_dos_result_val_or_neg1(1, 0x1C00u, -1);
    }
    return wrote;
}

/* Walk near-heap arena blocks from rover (or base) to the 0xFFFE end sentinel (0x0F3EB). */
static uint16_t seg004_near_heap_find_tail(struct Seg004HeapDescriptor *desc) {
    uint16_t cursor = desc->rover_offset;
    uint16_t prev = cursor;

    if (cursor == desc->end_offset) {
        cursor = desc->base_offset;
    }

    for (;;) {
        uint16_t header = (uint16_t)((uint16_t)seg004_ds_memory[cursor] |
                                     ((uint16_t)seg004_ds_memory[cursor + 1u] << 8));
        cursor = (uint16_t)(cursor + 2u);
        if (header == 0xFFFEu) {
            return (uint16_t)(prev - 2u);
        }
        prev = cursor;
        cursor = (uint16_t)(cursor + (uint16_t)(header & 0xFFFEu));
    }
}

/* Resize DOS memory block backing near/far heap descriptor (0x0F39A). */
static int16_t seg004_near_heap_resize_dos(struct Seg004HeapDescriptor *desc, uint16_t new_limit, uint16_t *out_limit) {
    uint16_t target_limit = new_limit;
    uint16_t paragraphs;
    uint16_t resize_seg;

    if ((desc->flags & 0x04u) != 0u) {
        uint16_t max_off = (uint16_t)(target_limit - 1u);
        uint16_t cur_off = (uint16_t)(desc->limit_offset - 1u);
        if (max_off >= cur_off && seg004_near_heap_max_limit >= max_off) {
            *out_limit = target_limit;
            return 0;
        }
    }

    paragraphs = (uint16_t)(new_limit >> 4);
    if (paragraphs == 0u) {
        paragraphs = 0x1000u;
    }
    if ((desc->flags & 0x04u) != 0u) {
        resize_seg = seg004_psp_segment;
        paragraphs = (uint16_t)(paragraphs + dos_get_ds() - seg004_psp_segment);
    } else {
        resize_seg = dos_get_ds();
    }

    if (seg004_dos_resize_segment(resize_seg, paragraphs) != 0) {
        return -1;
    }

    if ((desc->flags & 0x04u) != 0u) {
        seg004_near_heap_max_limit = (uint16_t)(target_limit - 1u);
    }
    *out_limit = target_limit;
    return 0;
}

/* Attempt to grow a heap arena to satisfy `requested_bytes` (0x0F30E..0x0F399). */
static int16_t seg004_near_heap_grow(struct Seg004HeapDescriptor *desc, uint16_t requested_bytes) {
    uint16_t tail_off;
    uint16_t tail_hdr;
    uint16_t needed = requested_bytes;
    uint16_t limit;
    uint32_t target;
    uint16_t gran;
    uint16_t new_limit = 0;

    if ((desc->flags & 0x01u) == 0u) {
        return -1;
    }

    tail_off = seg004_near_heap_find_tail(desc);
    tail_hdr = (uint16_t)((uint16_t)seg004_ds_memory[tail_off] |
                          ((uint16_t)seg004_ds_memory[tail_off + 1u] << 8));
    if ((tail_hdr & 1u) != 0u) {
        needed = (uint16_t)(needed - tail_hdr - 1u);
    }
    needed = (uint16_t)(needed + 2u);

    limit = desc->limit_offset;
    if (limit == 0u) {
        return -1;
    }

    target = (uint32_t)limit + (uint32_t)needed;
    if (target > 0x10000u) {
        return -1;
    }

    if (target == 0x10000u) {
        gran = 16u;
        new_limit = 0u;
        if (seg004_near_heap_resize_dos(desc, 0u, &new_limit) != 0) {
            return -1;
        }
    } else {
        uint16_t inc = seg004_heap_increment;
        if (inc == 0x2000u) {
            gran = 0x2000u;
        } else {
            uint16_t p2 = 0x8000u;
            while (p2 >= inc && p2 != 0u) {
                p2 >>= 1;
            }
            gran = (p2 >= 8u) ? (uint16_t)(p2 << 1) : 16u;
        }

        for (;;) {
            uint16_t mask = (uint16_t)(gran - 1u);
            uint32_t rounded = (target + mask) & ~(uint32_t)mask;
            uint16_t candidate = (rounded >= 0x10000u) ? 0u : (uint16_t)rounded;
            if (seg004_near_heap_resize_dos(desc, candidate, &new_limit) == 0) {
                break;
            }
            if (gran == 16u) {
                return -1;
            }
            gran = 16u;
        }
    }

    {
        uint16_t added = (uint16_t)(new_limit - desc->limit_offset);
        uint16_t end_off = desc->end_offset;
        uint16_t free_hdr = (uint16_t)(added - 1u);
        uint16_t new_end = (uint16_t)(end_off + added);

        desc->limit_offset = new_limit;
        desc->rover_offset = tail_off;
        seg004_ds_memory[end_off] = (uint8_t)(free_hdr & 0xFFu);
        seg004_ds_memory[end_off + 1u] = (uint8_t)(free_hdr >> 8);
        seg004_ds_memory[new_end] = 0xFEu;
        seg004_ds_memory[new_end + 1u] = 0xFFu;
        desc->end_offset = new_end;
    }
    return 0;
}

/* atol(text) — convert ASCII decimal string to signed 32-bit integer (0x0F40C). */
int32_t crt_atol(uint8_t *text) {
    uint16_t index = 0u;
    uint32_t value = 0u;
    uint16_t negative = 0u;

    while (text[index] == ' ' || text[index] == '\t') {
        ++index;
    }
    if (text[index] == '-') {
        negative = 1u;
        ++index;
    } else if (text[index] == '+') {
        ++index;
    }
    while (text[index] >= '0' && text[index] <= '9') {
        value = value * 10u + (uint32_t)(text[index] - '0');
        ++index;
    }
    if (negative != 0u) {
        value = (uint32_t)(-(int32_t)value);
    }
    return (int32_t)value;
}

/* ftell(stream) — compute buffered file offset with text-mode CR/LF adjustment (0x0F460). */
int32_t crt_ftell(struct CrtStream *stream) {
    struct CrtBufferInfo *info = &crt_buffer_info[stream - crt_streams];
    uint16_t handle = (uint16_t)stream->handle;
    int32_t position;
    uint16_t adjustment;

    if ((int16_t)stream->remaining < 0) {
        stream->remaining = 0u;
    }

    position = seg004_dos_lseek_impl(handle, 0, 1u);
    if (position < 0) {
        return -1;
    }

    if ((stream->flags & 0x08u) == 0u && (info->flags & 0x01u) == 0u) {
        return position - (int32_t)(int16_t)stream->remaining;
    }

    adjustment = (uint16_t)(stream->current - stream->base);
    if ((stream->flags & 0x03u) != 0u) {
        if ((crt_handle_flags[handle] & 0x80u) != 0u) {
            const uint8_t *scan;
            for (scan = stream->base; scan < stream->current; ++scan) {
                if (*scan == '\n') {
                    ++adjustment;
                }
            }
        }
    } else if ((stream->flags & 0x80u) == 0u) {
        crt_errno_word = 0x16u; /* EINVAL */
        return -1;
    }

    if (position == 0) {
        return (int32_t)(uint32_t)adjustment;
    }

    if ((stream->flags & 0x01u) != 0u) {
        if (stream->remaining == 0u) {
            adjustment = 0u;
        } else {
            uint16_t buffered_length = (uint16_t)((uint16_t)(stream->current - stream->base) + stream->remaining);
            if ((crt_handle_flags[handle] & 0x80u) != 0u) {
                int32_t end_pos = seg004_dos_lseek_impl(handle, 0, 2u);
                if (end_pos == position) {
                    const uint8_t *scan_end = stream->base + buffered_length;
                    const uint8_t *scan;
                    for (scan = stream->base; scan < scan_end; ++scan) {
                        if (*scan == '\n') {
                            ++buffered_length;
                        }
                    }
                    if ((info->flags & 0x20u) != 0u) {
                        ++buffered_length;
                    }
                } else {
                    seg004_dos_lseek_impl(handle, position, 0u);
                    buffered_length = info->size;
                    if ((crt_handle_flags[handle] & 0x04u) != 0u) {
                        ++buffered_length;
                    }
                }
            }
            position -= (int32_t)(uint32_t)buffered_length;
        }
    }

    return position + (int32_t)(uint32_t)adjustment;
}

/* setvbuf(stream, buffer, mode, size) (0x0F5D6). */
int16_t crt_setvbuf(struct CrtStream *stream, uint8_t *buffer, int16_t mode, uint16_t size) {
    int16_t result = 0;
    struct CrtBufferInfo *info;

    if (mode != 4) {
        if (size == 0u || size > 32767u || (mode != 0 && mode != 64)) {
            return -1;
        }
    }

    info = &crt_buffer_info[stream - crt_streams];
    crt_fclose(stream);
    crt_stream_free_buffer(stream);

    if ((mode & 4) != 0) {
        stream->flags |= 0x04u;
        info->flags = 0u;
        buffer = &info->single_byte;
        size = 1u;
    } else if (buffer != 0) {
        ++crt_stream_counter;
        stream->flags &= (uint8_t)~0x0Cu;
        info->flags = 1u;
    } else {
        buffer = crt_allocate_buffer(size);
        if (buffer == 0) {
            return -1;
        }
        stream->flags = (uint8_t)((stream->flags & (uint8_t)~0x04u) | 0x08u);
        info->flags = 0u;
    }

    info->size = size;
    stream->base = buffer;
    stream->current = buffer;
    stream->remaining = 0u;
    return result;
}


#endif /* __CASM__ */

/* ── scale_sprite_entry.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0C832 seg=0x0C83 size=100 cc=far-callee reg-args=ax,bx,dx spill-args=origin_y,origin_x save-regs=di,si note="Scales sprite dimensions by percentage, writes to dst struct." */
void scale_sprite_entry(uint16_t sprite_index, uint16_t origin_y, uint16_t origin_x, uint8_t far *destination, uint16_t scale_pct, uint8_t far *source) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=di */ uint16_t src_base = dos_lds_ptr(source);
  /* @casm loc=bx */ uint16_t dst_off = dos_load_es_offset(destination);
  /* @casm loc=si */ uint16_t src_off = sprite_index;
  /* @casm form=shl1 */ src_off <<= 1;
  src_off += sprite_index;
  src_off <<= 2;
  src_off += src_base;
  /* @casm form=imm8 */ src_off += 54;
  /* @casm loc=ax */ uint16_t dim = dos_ds_load16((uint16_t)(src_off + 8));
  /* @casm loc=cx */ uint16_t divisor;
  {
    /* @casm wide=dx:ax */ uint32_t prod = (uint32_t)dim * (uint32_t)scale_pct;
    dim = (uint16_t)prod;
    dim += 50;
    divisor = 100;
    dim = dim / divisor;
  }
  dos_es_store16((uint16_t)(dst_off + 8), dim);
  {
    /* @casm loc=dx */ uint16_t scaled_w = dim;
    dim = dos_ds_load16((uint16_t)(src_off + 10));
    src_off = scaled_w;
  }
  {
    /* @casm wide=dx:ax */ uint32_t prod = (uint32_t)dim * (uint32_t)scale_pct;
    dim = (uint16_t)prod;
    dim += 50;
    dim = dim / divisor;
  }
  dos_es_store16((uint16_t)(dst_off + 10), dim);
  src_off >>= 1;
  src_off -= origin_x;
  src_off = (uint16_t)(-(int16_t)src_off);
  dos_es_store16((uint16_t)(dst_off + 4), src_off);
  dim -= origin_y;
  dim = (uint16_t)(-(int16_t)dim);
  /* @casm form=inc */ ++dim;
  dos_es_store16((uint16_t)(dst_off + 6), dim);
  divisor = (uint16_t)(dos_relocated_address(0x1B5A, 0) >> 16);
  dos_set_ds(divisor);
  return;
}
#endif

/* ── blit_sprite_clipped.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0C896 seg=0x0C89 size=526 cc=far-callee reg-args=ax,dx,bx spill-args=x_pos,buffer_desc,sprite_index save-regs=di,si locals="int16_t scanline_stride, int16_t end_of_sprite, int16_t clipped_width, int16_t slot_08, int16_t clipped_height, uint16_t sprite_table_segment, uint16_t sprite_record_offset, int16_t pixel_direction, int16_t sprite_width, int16_t sprite_height, uint16_t buffer_segment, uint16_t buffer_offset, uint16_t pixel_data_segment, uint16_t pixel_data_offset, int16_t column_limit, int16_t right_boundary, int16_t column_start, int16_t row_limit, int16_t bottom_boundary, int16_t row_start" */
void blit_sprite_clipped(int16_t sprite_index, int16_t x_pos, int16_t buffer_desc, int16_t y_pos, uint16_t dest_off, uint16_t dest_seg) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t scanline_stride;
  /* @casm loc=stack */ int16_t end_of_sprite;
  /* @casm loc=stack */ int16_t clipped_width;
  /* @casm loc=stack */ int16_t clipped_height;
  /* @casm loc=stack */ uint16_t sprite_table_segment;
  /* @casm loc=stack */ uint16_t sprite_record_offset;
  /* @casm loc=stack */ int16_t pixel_direction;
  /* @casm loc=stack */ int16_t sprite_width;
  /* @casm loc=stack */ int16_t sprite_height;
  /* @casm loc=stack */ uint16_t buffer_segment;
  /* @casm loc=stack */ uint16_t buffer_offset;
  /* @casm loc=stack */ uint16_t pixel_data_segment;
  /* @casm loc=stack */ uint16_t pixel_data_offset;
  /* @casm loc=stack */ int16_t column_limit;
  /* @casm loc=stack */ int16_t right_boundary;
  /* @casm loc=stack */ int16_t column_start;
  /* @casm loc=stack */ int16_t row_limit;
  /* @casm loc=stack */ int16_t bottom_boundary;
  /* @casm loc=stack */ int16_t row_start;
  {
    /* @casm loc=bx */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ int16_t v = (int16_t)desc[1];
    /* @casm form=dec */ --v;
    right_boundary = v;
    v = (int16_t)desc[0];
    /* @casm form=dec */ --v;
    bottom_boundary = v;
    /* @casm loc=dx */ int16_t dir = 1;
    v = sprite_index;
    v |= v;
    if (v < 0) {
      dir = -1;
    }
    pixel_direction = dir;
    v &= 0x7FFF;
    sprite_index = v;
  }
  {
    /* @casm loc=bx */ uint16_t rec = (uint16_t)sprite_index;
    /* @casm loc=ax */ uint16_t tmp = rec;
    /* @casm form=shl1 */ rec <<= 1;
    rec += tmp;
    rec <<= 2;
    rec += dest_off;
    dos_set_es(dest_seg);
    /* @casm form=imm8 */ rec += 54;
    sprite_record_offset = rec;
    sprite_table_segment = dos_get_es();
    /* @casm loc=ax */ uint16_t p_off = dos_es_load16(rec);
    /* @casm loc=dx */ uint16_t p_seg = dos_es_load16((uint16_t)(rec + 2));
    pixel_data_offset = p_off;
    pixel_data_segment = p_seg;
    /* @casm loc=si */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ uint16_t b_off = desc[2];
    /* @casm loc=dx */ uint16_t b_seg = desc[3];
    buffer_offset = b_off;
    buffer_segment = b_seg;
    /* @casm loc=ax */ int16_t stride = (int16_t)desc[1];
    scanline_stride = stride;
    /* @casm loc=ax */ int16_t sw = (int16_t)dos_es_load16((uint16_t)(rec + 8));
    sprite_width = sw;
    /* @casm loc=ax */ int16_t sh = (int16_t)dos_es_load16((uint16_t)(rec + 10));
    sprite_height = sh;
  }
  dos_push_ds();
  /* Horizontal clipping */
  {
    /* @casm loc=bx */ int16_t vis = sprite_width;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    /* @casm loc=ax */ int16_t pos = x_pos;
    /* @casm loc=dx */ int16_t edge = pos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ pos < 0) {
      vis += pos;
      skip -= pos;
    }
    edge -= right_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    column_start = skip;
    clipped_width = vis;
    skip += vis;
    column_limit = skip;
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near */
      goto done_sprite;
    }
    if (pixel_direction != 1) {
      /* @casm loc=di */ int16_t mir = sprite_width;
      pos += mir;
      /* @casm form=dec */ --pos;
      x_pos = pos;
      mir -= skip;
      mir = -mir;
      column_start = mir;
      mir = -mir;
      mir += clipped_width;
      column_limit = mir;
    }
  }
  /* Vertical clipping */
  /* @casm loc=ax */ int16_t ypos;
  /* @casm loc=cx */ int16_t row_skip;
  {
    /* @casm loc=bx */ int16_t vis = sprite_height;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    ypos = y_pos;
    /* @casm loc=dx */ int16_t edge = ypos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ ypos < 0) {
      vis += ypos;
      skip -= ypos;
    }
    edge -= bottom_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    row_start = skip;
    clipped_height = vis;
    dos_stack_push16((uint16_t)skip);
    skip += vis;
    row_limit = skip;
    row_skip = (int16_t)dos_stack_pop16();
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near */
      goto done_sprite;
    }
  }
  /* Compute destination address */
  /* @casm loc=bx */ uint16_t dst_off = buffer_offset;
  dos_set_es(buffer_segment);
  {
    /* @casm loc=dx */ uint16_t dst_seg = dos_get_es();
    /* @casm loc=di */ int16_t stride = scanline_stride;
    row_skip += ypos;
    if (/* @casm flags=reuse */ row_skip != 0) {
      do {
        dst_off += (uint16_t)stride;
        if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
          dst_off -= 0x7000u;
          dst_seg += 0x0700u;
        }
      } while (/* @casm form=loop */ --row_skip != 0);
    }
    dst_off += (uint16_t)x_pos;
    dst_off += (uint16_t)column_start;
    dos_set_es(dst_seg);
  }
  /* Load sprite pixel data */
  /* @casm loc=si */ uint16_t src = dos_lds_ptr(dos_make_far_ptr(pixel_data_segment, pixel_data_offset));
  /* @casm loc=cx */ int16_t col_lo;
  {
    /* @casm loc=ax */ int16_t cs = column_start;
    /* @casm wide=dx:ax */ int32_t prod = (int32_t)cs * (int32_t)pixel_direction;
    col_lo = (int16_t)prod;
  }
  /* @casm loc=di */ int16_t col_hi = column_limit;
  /* @casm loc=dx */ int16_t cur_row = -1;

row_loop:
  end_of_sprite = 0;
  /* @casm form=inc */ ++cur_row;
  if (cur_row >= row_limit) {
    /* @casm branch=near pad=nop */
    goto done_sprite;
  }
  if (cur_row < row_start) {
    /* @casm branch=near */
    goto skip_row_tail;
  }
  dos_stack_push16(dst_off);
  dos_stack_push16((uint16_t)cur_row);
  /* @casm form=xor-zero */ cur_row = 0;
  {
    /* @casm wide=si:ax */ uint32_t cmd = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(cmd >> 16);
    if ((uint8_t)cmd == (uint8_t)255) goto cmd_eos;
    if ((uint8_t)cmd == (uint8_t)253) goto rle_mode_loop;
    /* @casm branch=short pad=nop */
    goto literal_loop;
cmd_eos:
    end_of_sprite = -1;
    /* @casm branch=near */
    goto end_of_row;
  }
rle_mode_loop:
  if (cur_row >= col_hi) {
    /* @casm branch=near pad=nop */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(r >> 16);
    if ((uint8_t)r == (uint8_t)255) {
mark_eos:
      end_of_sprite = -1;
      /* @casm branch=short */
      goto end_of_row;
    }
    /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
    /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
    src = (uint16_t)(p >> 16);
    /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
rle_run_loop:
    if (cur_row >= col_lo && cur_row < col_hi) {
      if ((uint8_t)p_word != (uint8_t)253) {
        if (dos_es_load8(dst_off) == 0) {
          dos_es_store8(dst_off, (uint8_t)p_word);
        }
      }
      dst_off += (uint16_t)pixel_direction;
    }
    /* @casm form=inc */ ++cur_row;
    /* @casm form=dec */ p_word -= 0x0100u;
    if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
      goto rle_run_done;
    }
    /* @casm branch=short */
    goto rle_run_loop;
rle_run_done:
    /* @casm branch=short */
    goto rle_mode_loop;
  }

literal_loop:
  if (cur_row >= col_hi) {
    /* @casm branch=short */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t tok = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(tok >> 16);
    if ((uint8_t)tok == (uint8_t)255) goto lit_eos;
    if ((uint8_t)tok == (uint8_t)254) goto lit_rle;
    /* @casm branch=short pad=nop */
    goto lit_single;
lit_eos:
    /* @casm branch=short */
    goto mark_eos;
lit_rle:
    {
      /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(r >> 16);
      /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
      /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
      src = (uint16_t)(p >> 16);
      /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
lit_rle_loop:
      if (cur_row >= col_lo && cur_row < col_hi) {
        if ((uint8_t)p_word != (uint8_t)253) {
          if (dos_es_load8(dst_off) == 0) {
            dos_es_store8(dst_off, (uint8_t)p_word);
          }
        }
        dst_off += (uint16_t)pixel_direction;
      }
      /* @casm form=inc */ ++cur_row;
      /* @casm form=dec */ p_word -= 0x0100u;
      if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
        goto lit_rle_done;
      }
      /* @casm branch=short pad=nop */
      goto lit_rle_loop;
lit_rle_done:
      /* @casm branch=short */
      goto literal_loop;
dead_rle_fallthrough:
      /* @casm branch=short */
      goto lit_inc;
    }
lit_single:
    {
      /* @casm loc=al */ uint8_t pix = (uint8_t)tok;
      if (cur_row >= col_lo && cur_row < col_hi) {
        if (pix != (uint8_t)253) {
          if (dos_es_load8(dst_off) == 0) {
            dos_es_store8(dst_off, pix);
          }
        }
        dst_off += (uint16_t)pixel_direction;
      }
lit_inc:
      /* @casm form=inc */ ++cur_row;
      /* @casm branch=short pad=nop */
      goto literal_loop;
    }
  }

end_of_row:
  cur_row = (int16_t)dos_stack_pop16();
  dst_off = dos_stack_pop16();
  dst_off += (uint16_t)scanline_stride;
  if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
    dst_off -= 0x7000u;
    /* @casm loc=ax */ uint16_t seg = dos_get_es();
    seg += 0x0700u;
    dos_set_es(seg);
  }

skip_row_tail:
  if (end_of_sprite != -1) {
    uint8_t b;
    do {
      /* @casm wide=si:ax */ uint32_t skipped_byte = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(skipped_byte >> 16);
      b = (uint8_t)skipped_byte;
    } while (b != (uint8_t)255);
  }
  /* @casm branch=near */
  goto row_loop;

done_sprite:
  dos_pop_ds();
  /* @casm pad=nop */
  return;
}
#endif

/* ── blit_sprite_scaled.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0CAA4 seg=0x0CAA size=736 cc=far-callee reg-args=ax,dx,bx spill-args=x_pos,buffer_desc,sprite_index save-regs=di,si locals="int16_t scanline_stride, int16_t end_of_sprite, int16_t clipped_width, int16_t slot_08, int16_t clipped_height, uint16_t sprite_table_segment, uint16_t sprite_record_offset, int16_t pixel_direction, int16_t scaled_width, uint8_t visibility[320], int16_t scaled_height, uint16_t buffer_segment, uint16_t buffer_offset, uint16_t pixel_data_segment, uint16_t pixel_data_offset, int16_t sprite_width, int16_t column_limit, int16_t right_boundary, int16_t sprite_height, int16_t max_dimension, int16_t column_start, int16_t row_limit, int16_t bottom_boundary, int16_t row_start" */
void blit_sprite_scaled(int16_t sprite_index, int16_t x_pos, int16_t buffer_desc, int16_t scale_pct, int16_t y_pos, uint16_t dest_off, uint16_t dest_seg) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t scanline_stride;
  /* @casm loc=stack */ int16_t end_of_sprite;
  /* @casm loc=stack */ int16_t clipped_width;
  /* @casm loc=stack */ int16_t clipped_height;
  /* @casm loc=stack */ uint16_t sprite_table_segment;
  /* @casm loc=stack */ uint16_t sprite_record_offset;
  /* @casm loc=stack */ int16_t pixel_direction;
  /* @casm loc=stack */ int16_t scaled_width;
  uint8_t visibility[320];
  /* @casm loc=stack */ int16_t scaled_height;
  /* @casm loc=stack */ uint16_t buffer_segment;
  /* @casm loc=stack */ uint16_t buffer_offset;
  /* @casm loc=stack */ uint16_t pixel_data_segment;
  /* @casm loc=stack */ uint16_t pixel_data_offset;
  /* @casm loc=stack */ int16_t sprite_width;
  /* @casm loc=stack */ int16_t column_limit;
  /* @casm loc=stack */ int16_t right_boundary;
  /* @casm loc=stack */ int16_t sprite_height;
  /* @casm loc=stack */ int16_t max_dimension;
  /* @casm loc=stack */ int16_t column_start;
  /* @casm loc=stack */ int16_t row_limit;
  /* @casm loc=stack */ int16_t bottom_boundary;
  /* @casm loc=stack */ int16_t row_start;
  {
    /* @casm loc=bx */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ int16_t v = (int16_t)desc[1];
    /* @casm form=dec */ --v;
    right_boundary = v;
    v = (int16_t)desc[0];
    /* @casm form=dec */ --v;
    bottom_boundary = v;
    /* @casm loc=dx */ int16_t dir = 1;
    v = sprite_index;
    v |= v;
    if (v < 0) {
      dir = -1;
    }
    pixel_direction = dir;
    v &= 0x7FFF;
    sprite_index = v;
  }
  {
    /* @casm loc=bx */ uint16_t rec = (uint16_t)sprite_index;
    /* @casm loc=ax */ uint16_t tmp = rec;
    /* @casm form=shl1 */ rec <<= 1;
    rec += tmp;
    rec <<= 2;
    rec += dest_off;
    dos_set_es(dest_seg);
    /* @casm form=imm8 */ rec += 54;
    sprite_record_offset = rec;
    sprite_table_segment = dos_get_es();
    /* @casm loc=ax */ uint16_t p_off = dos_es_load16(rec);
    /* @casm loc=dx */ uint16_t p_seg = dos_es_load16((uint16_t)(rec + 2));
    pixel_data_offset = p_off;
    pixel_data_segment = p_seg;
    /* @casm loc=si */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ uint16_t b_off = desc[2];
    /* @casm loc=dx */ uint16_t b_seg = desc[3];
    buffer_offset = b_off;
    buffer_segment = b_seg;
    /* @casm loc=ax */ int16_t stride = (int16_t)desc[1];
    scanline_stride = stride;
    /* @casm loc=ax */ int16_t sw = (int16_t)dos_es_load16((uint16_t)(rec + 8));
    sprite_width = sw;
    /* @casm loc=cx */ int16_t sh = (int16_t)dos_es_load16((uint16_t)(rec + 10));
    sprite_height = sh;
    if (sw < sh) sw = sh;
    max_dimension = sw;
  }
  dos_push_ds();
  /* Build row/column visibility table using Bresenham scaling */
  {
    /* @casm loc=di form=xor-zero */ int16_t idx = 0;
    /* @casm loc=si */ int16_t pct = scale_pct;
    /* @casm loc=ax form=xor-zero */ int16_t acc = 0;
    scaled_width = acc;
    scaled_height = acc;
    acc = 50;
    /* @casm loc=bx */ int16_t sw = sprite_width;
    /* @casm loc=dx */ int16_t sh = sprite_height;
    do {
      acc += pct;
      if (acc >= 100) {
        visibility[idx] = 255;
        acc -= 100;
        if (idx < sw) {
          /* @casm form=inc */ ++scaled_width;
        }
        if (idx >= sh) goto vis_next;
        /* @casm form=inc */ ++scaled_height;
        /* @casm branch=short pad=nop */
        goto vis_next;
      }
      visibility[idx] = 0;
vis_next:
      /* @casm form=inc */ ++idx;
    } while (idx < max_dimension);
    /* Adjust X/Y position to center scaled sprite */
    acc = scaled_width;
    acc = (int16_t)((uint16_t)acc >> 1);
    x_pos -= acc;
    acc = scaled_height;
    y_pos -= acc;
    /* @casm form=inc */ ++y_pos;
  }
  /* Horizontal clipping with scaled dimensions */
  {
    /* @casm loc=bx */ int16_t vis = scaled_width;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    /* @casm loc=ax */ int16_t pos = x_pos;
    /* @casm loc=dx */ int16_t edge = pos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ pos < 0) {
      vis += pos;
      skip -= pos;
    }
    edge -= right_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    column_start = skip;
    clipped_width = vis;
    skip += vis;
    column_limit = skip;
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near pad=nop */
      goto done_sprite;
    }
    if (pixel_direction != 1) {
      /* @casm loc=di */ int16_t mir = scaled_width;
      pos += mir;
      /* @casm form=dec */ --pos;
      x_pos = pos;
      mir -= skip;
      mir = -mir;
      column_start = mir;
      mir = -mir;
      mir += clipped_width;
      column_limit = mir;
    }
  }
  /* Vertical clipping with scaled dimensions */
  /* @casm loc=ax */ int16_t ypos;
  /* @casm loc=cx */ int16_t row_skip;
  {
    /* @casm loc=bx */ int16_t vis = scaled_height;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    ypos = y_pos;
    /* @casm loc=dx */ int16_t edge = ypos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ ypos < 0) {
      vis += ypos;
      skip -= ypos;
    }
    edge -= bottom_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    row_start = skip;
    clipped_height = vis;
    dos_stack_push16((uint16_t)skip);
    skip += vis;
    row_limit = skip;
    row_skip = (int16_t)dos_stack_pop16();
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near pad=nop */
      goto done_sprite;
    }
  }
  /* Compute destination address */
  /* @casm loc=bx */ uint16_t dst_off = buffer_offset;
  dos_set_es(buffer_segment);
  {
    /* @casm loc=dx */ uint16_t dst_seg = dos_get_es();
    /* @casm loc=di */ int16_t stride = scanline_stride;
    row_skip += ypos;
    if (/* @casm flags=reuse */ row_skip != 0) {
      do {
        dst_off += (uint16_t)stride;
        if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
          dst_off -= 0x7000u;
          dst_seg += 0x0700u;
        }
      } while (/* @casm form=loop */ --row_skip != 0);
    }
    dst_off += (uint16_t)x_pos;
    dst_off += (uint16_t)column_start;
    dos_set_es(dst_seg);
  }
  /* Load sprite pixel data */
  /* @casm loc=si */ uint16_t src = dos_lds_ptr(dos_make_far_ptr(pixel_data_segment, pixel_data_offset));
  {
    /* @casm loc=ax */ int16_t cs = column_start;
    /* @casm wide=dx:ax */ int32_t prod = (int32_t)cs * (int32_t)pixel_direction;
    column_start = (int16_t)prod;
  }
  /* @casm loc=di */ int16_t src_idx = -1;
  /* @casm loc=dx */ int16_t scaled_pos = -1;

row_loop:
  end_of_sprite = 0;
  /* @casm form=inc */ ++src_idx;
  if (src_idx >= sprite_height) {
    /* @casm branch=near pad=nop */
    goto done_sprite;
  }
  {
    /* @casm loc=al */ uint8_t row_vis = visibility[src_idx];
    if (/* @casm form=or */ row_vis == 0) {
      /* @casm branch=near pad=nop */
      goto skip_row_tail;
    }
  }
  /* @casm form=inc */ ++scaled_pos;
  if (scaled_pos >= row_limit) {
    /* @casm branch=near */
    goto done_sprite;
  }
  if (scaled_pos < row_start) {
    /* @casm branch=near pad=nop */
    goto skip_row_tail;
  }
  dos_stack_push16((uint16_t)src_idx);
  /* @casm form=xor-zero */ src_idx = 0;
  dos_stack_push16(dst_off);
  dos_stack_push16((uint16_t)scaled_pos);
  /* @casm form=xor-zero */ scaled_pos = 0;
  {
    /* @casm wide=si:ax */ uint32_t cmd = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(cmd >> 16);
    if ((uint8_t)cmd == (uint8_t)255) goto cmd_eos;
    if ((uint8_t)cmd == (uint8_t)253) goto rle_mode_loop;
    /* @casm branch=short */
    goto literal_loop;
cmd_eos:
    end_of_sprite = -1;
    /* @casm branch=near */
    goto end_of_row;
  }

rle_mode_loop:
  if (scaled_pos >= column_limit) {
    /* @casm branch=near pad=nop */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(r >> 16);
    if ((uint8_t)r == (uint8_t)255) {
mark_eos:
      end_of_sprite = -1;
      /* @casm branch=near pad=nop */
      goto end_of_row;
    }
    /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
    /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
    src = (uint16_t)(p >> 16);
    /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
rle_run_loop:
    {
      /* @casm loc=cl */ uint8_t col_vis = visibility[src_idx];
      if (/* @casm form=or */ col_vis == 0) {
        /* @casm branch=short pad=nop */
        goto rle_col_skip;
      }
    }
    if (scaled_pos >= column_start && scaled_pos < column_limit) {
      if ((uint8_t)p_word != (uint8_t)253) {
        if (dos_es_load8(dst_off) == 0) {
          dos_es_store8(dst_off, (uint8_t)p_word);
        }
      }
      dst_off += (uint16_t)pixel_direction;
    }
    /* @casm form=inc */ ++scaled_pos;
rle_col_skip:
    /* @casm form=inc */ ++src_idx;
    /* @casm form=dec */ p_word -= 0x0100u;
    if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
      goto rle_run_done;
    }
    /* @casm branch=short */
    goto rle_run_loop;
rle_run_done:
    /* @casm branch=short */
    goto rle_mode_loop;
  }

literal_loop:
  if (scaled_pos >= column_limit) {
    /* @casm branch=short */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t tok = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(tok >> 16);
    if ((uint8_t)tok == (uint8_t)255) goto lit_eos;
    if ((uint8_t)tok == (uint8_t)254) goto lit_rle;
    /* @casm branch=short pad=nop */
    goto lit_single;
lit_eos:
    /* @casm branch=short */
    goto mark_eos;
lit_rle:
    {
      /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(r >> 16);
      /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
      /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
      src = (uint16_t)(p >> 16);
      /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
lit_rle_loop:
      {
        /* @casm loc=cl */ uint8_t col_vis = visibility[src_idx];
        if (/* @casm form=or */ col_vis == 0) {
          /* @casm branch=short */
          goto lit_rle_skip;
        }
      }
      if (scaled_pos >= column_start && scaled_pos < column_limit) {
        if ((uint8_t)p_word != (uint8_t)253) {
          if (dos_es_load8(dst_off) == 0) {
            dos_es_store8(dst_off, (uint8_t)p_word);
          }
        }
        dst_off += (uint16_t)pixel_direction;
      }
      /* @casm form=inc */ ++scaled_pos;
lit_rle_skip:
      /* @casm form=inc */ ++src_idx;
      /* @casm form=dec */ p_word -= 0x0100u;
      if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
        goto lit_rle_done;
      }
      /* @casm branch=short */
      goto lit_rle_loop;
lit_rle_done:
      /* @casm branch=short */
      goto literal_loop;
dead_rle_fallthrough:
      /* @casm branch=short */
      goto lit_inc;
    }
lit_single:
    {
      /* @casm loc=al */ uint8_t pix = (uint8_t)tok;
      {
        /* @casm loc=cl */ uint8_t col_vis = visibility[src_idx];
        if (/* @casm form=or */ col_vis == 0) {
          /* @casm branch=short */
          goto lit_skip;
        }
      }
      if (scaled_pos >= column_start && scaled_pos < column_limit) {
        if (pix != (uint8_t)253) {
          if (dos_es_load8(dst_off) == 0) {
            dos_es_store8(dst_off, pix);
          }
        }
        dst_off += (uint16_t)pixel_direction;
      }
lit_inc:
      /* @casm form=inc */ ++scaled_pos;
lit_skip:
      /* @casm form=inc */ ++src_idx;
      /* @casm branch=short */
      goto literal_loop;
    }
  }

end_of_row:
  scaled_pos = (int16_t)dos_stack_pop16();
  dst_off = dos_stack_pop16();
  src_idx = (int16_t)dos_stack_pop16();
  dst_off += (uint16_t)scanline_stride;
  if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
    dst_off -= 0x7000u;
    /* @casm loc=ax */ uint16_t seg = dos_get_es();
    seg += 0x0700u;
    dos_set_es(seg);
  }

skip_row_tail:
  if (end_of_sprite != -1) {
    uint8_t b;
    do {
      /* @casm wide=si:ax */ uint32_t skipped_byte = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(skipped_byte >> 16);
      b = (uint8_t)skipped_byte;
    } while (b != (uint8_t)255);
  }
  /* @casm branch=near pad=nop */
  goto row_loop;

done_sprite:
  dos_pop_ds();
  /* @casm pad=nop */
  return;
}
#endif

/* ── blit_sprite_solid_color.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0CD84 seg=0x0CD8 size=518 cc=far-callee reg-args=ax,dx,bx spill-args=x_pos,buffer_desc,sprite_index save-regs=di,si locals="int16_t scanline_stride, int16_t end_of_sprite, int16_t clipped_width, int16_t slot_08, int16_t clipped_height, uint16_t sprite_table_segment, uint16_t sprite_record_offset, int16_t pixel_direction, int16_t sprite_width, int16_t sprite_height, uint16_t buffer_segment, uint16_t buffer_offset, uint16_t pixel_data_segment, uint16_t pixel_data_offset, int16_t column_limit, int16_t right_boundary, int16_t column_start, int16_t row_limit, int16_t bottom_boundary, int16_t row_start" note="Renders RLE sprite shape as solid color silhouette with clipping." */
void blit_sprite_solid_color(int16_t sprite_index, int16_t x_pos, int16_t buffer_desc, uint8_t color, int16_t y_pos, uint16_t dest_off, uint16_t dest_seg) {
  /* @casm frame=enter save=di,si */
  /* @casm loc=stack */ int16_t scanline_stride;
  /* @casm loc=stack */ int16_t end_of_sprite;
  /* @casm loc=stack */ int16_t clipped_width;
  /* @casm loc=stack */ int16_t clipped_height;
  /* @casm loc=stack */ uint16_t sprite_table_segment;
  /* @casm loc=stack */ uint16_t sprite_record_offset;
  /* @casm loc=stack */ int16_t pixel_direction;
  /* @casm loc=stack */ int16_t sprite_width;
  /* @casm loc=stack */ int16_t sprite_height;
  /* @casm loc=stack */ uint16_t buffer_segment;
  /* @casm loc=stack */ uint16_t buffer_offset;
  /* @casm loc=stack */ uint16_t pixel_data_segment;
  /* @casm loc=stack */ uint16_t pixel_data_offset;
  /* @casm loc=stack */ int16_t column_limit;
  /* @casm loc=stack */ int16_t right_boundary;
  /* @casm loc=stack */ int16_t column_start;
  /* @casm loc=stack */ int16_t row_limit;
  /* @casm loc=stack */ int16_t bottom_boundary;
  /* @casm loc=stack */ int16_t row_start;
  {
    /* @casm loc=bx */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ int16_t v = (int16_t)desc[1];
    /* @casm form=dec */ --v;
    right_boundary = v;
    v = (int16_t)desc[0];
    /* @casm form=dec */ --v;
    bottom_boundary = v;
    /* @casm loc=dx */ int16_t dir = 1;
    v = sprite_index;
    v |= v;
    if (v < 0) {
      dir = -1;
    }
    pixel_direction = dir;
    v &= 0x7FFF;
    sprite_index = v;
  }
  {
    /* @casm loc=bx */ uint16_t rec = (uint16_t)sprite_index;
    /* @casm loc=ax */ uint16_t tmp = rec;
    /* @casm form=shl1 */ rec <<= 1;
    rec += tmp;
    rec <<= 2;
    rec += dest_off;
    dos_set_es(dest_seg);
    /* @casm form=imm8 */ rec += 54;
    sprite_record_offset = rec;
    sprite_table_segment = dos_get_es();
    /* @casm loc=ax */ uint16_t p_off = dos_es_load16(rec);
    /* @casm loc=dx */ uint16_t p_seg = dos_es_load16((uint16_t)(rec + 2));
    pixel_data_offset = p_off;
    pixel_data_segment = p_seg;
    /* @casm loc=si */ uint16_t *desc = (uint16_t *)(uintptr_t)(uint16_t)buffer_desc;
    /* @casm loc=ax */ uint16_t b_off = desc[2];
    /* @casm loc=dx */ uint16_t b_seg = desc[3];
    buffer_offset = b_off;
    buffer_segment = b_seg;
    /* @casm loc=ax */ int16_t stride = (int16_t)desc[1];
    scanline_stride = stride;
    /* @casm loc=ax */ int16_t sw = (int16_t)dos_es_load16((uint16_t)(rec + 8));
    sprite_width = sw;
    /* @casm loc=ax */ int16_t sh = (int16_t)dos_es_load16((uint16_t)(rec + 10));
    sprite_height = sh;
  }
  dos_push_ds();
  /* Horizontal clipping */
  {
    /* @casm loc=bx */ int16_t vis = sprite_width;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    /* @casm loc=ax */ int16_t pos = x_pos;
    /* @casm loc=dx */ int16_t edge = pos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ pos < 0) {
      vis += pos;
      skip -= pos;
    }
    edge -= right_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    column_start = skip;
    clipped_width = vis;
    skip += vis;
    column_limit = skip;
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near */
      goto done_sprite;
    }
    if (pixel_direction != 1) {
      /* @casm loc=di */ int16_t mir = sprite_width;
      pos += mir;
      /* @casm form=dec */ --pos;
      x_pos = pos;
      mir -= skip;
      mir = -mir;
      column_start = mir;
      mir = -mir;
      mir += clipped_width;
      column_limit = mir;
    }
  }
  /* Vertical clipping */
  /* @casm loc=ax */ int16_t ypos;
  /* @casm loc=cx */ int16_t row_skip;
  {
    /* @casm loc=bx */ int16_t vis = sprite_height;
    /* @casm loc=cx form=xor-zero */ int16_t skip = 0;
    ypos = y_pos;
    /* @casm loc=dx */ int16_t edge = ypos;
    edge += vis;
    /* @casm form=dec */ --edge;
    if (/* @casm form=or */ ypos < 0) {
      vis += ypos;
      skip -= ypos;
    }
    edge -= bottom_boundary;
    if (/* @casm flags=reuse */ edge > 0) {
      vis -= edge;
    }
    row_start = skip;
    clipped_height = vis;
    dos_stack_push16((uint16_t)skip);
    skip += vis;
    row_limit = skip;
    row_skip = (int16_t)dos_stack_pop16();
    if (/* @casm form=or */ vis <= 0) {
      /* @casm branch=near */
      goto done_sprite;
    }
  }
  /* Compute destination address */
  /* @casm loc=bx */ uint16_t dst_off = buffer_offset;
  dos_set_es(buffer_segment);
  {
    /* @casm loc=dx */ uint16_t dst_seg = dos_get_es();
    /* @casm loc=di */ int16_t stride = scanline_stride;
    row_skip += ypos;
    if (/* @casm flags=reuse */ row_skip != 0) {
      do {
        dst_off += (uint16_t)stride;
        if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
          dst_off -= 0x7000u;
          dst_seg += 0x0700u;
        }
      } while (/* @casm form=loop */ --row_skip != 0);
    }
    dst_off += (uint16_t)x_pos;
    dst_off += (uint16_t)column_start;
    dos_set_es(dst_seg);
  }
  /* Load sprite pixel data */
  /* @casm loc=si */ uint16_t src = dos_lds_ptr(dos_make_far_ptr(pixel_data_segment, pixel_data_offset));
  /* @casm loc=cx */ int16_t col_lo;
  {
    /* @casm loc=ax */ int16_t cs = column_start;
    /* @casm wide=dx:ax */ int32_t prod = (int32_t)cs * (int32_t)pixel_direction;
    col_lo = (int16_t)prod;
  }
  /* @casm loc=di */ int16_t col_hi = column_limit;
  /* @casm loc=dx */ int16_t cur_row = -1;

row_loop:
  end_of_sprite = 0;
  /* @casm form=inc */ ++cur_row;
  if (cur_row >= row_limit) {
    /* @casm branch=near pad=nop */
    goto done_sprite;
  }
  if (cur_row < row_start) {
    /* @casm branch=near */
    goto skip_row_tail;
  }
  dos_stack_push16(dst_off);
  dos_stack_push16((uint16_t)cur_row);
  /* @casm form=xor-zero */ cur_row = 0;
  {
    /* @casm wide=si:ax */ uint32_t cmd = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(cmd >> 16);
    if ((uint8_t)cmd == (uint8_t)255) goto cmd_eos;
    if ((uint8_t)cmd == (uint8_t)253) goto rle_mode_loop;
    /* @casm branch=short pad=nop */
    goto literal_loop;
cmd_eos:
    end_of_sprite = -1;
    /* @casm branch=near */
    goto end_of_row;
  }
rle_mode_loop:
  if (cur_row >= col_hi) {
    /* @casm branch=near pad=nop3 */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(r >> 16);
    if ((uint8_t)r == (uint8_t)255) {
mark_eos:
      end_of_sprite = -1;
      /* @casm branch=short */
      goto end_of_row;
    }
    /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
    /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
    src = (uint16_t)(p >> 16);
    /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
rle_run_loop:
    if (cur_row >= col_lo && cur_row < col_hi) {
      if ((uint8_t)p_word != (uint8_t)253) {
        p_word = (uint16_t)((p_word & 0xFF00u) | color);
        dos_es_store8(dst_off, (uint8_t)p_word);
      }
      dst_off += (uint16_t)pixel_direction;
    }
    /* @casm form=inc */ ++cur_row;
    /* @casm form=dec */ p_word -= 0x0100u;
    if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
      goto rle_run_done;
    }
    /* @casm branch=short pad=nop */
    goto rle_run_loop;
rle_run_done:
    /* @casm branch=short */
    goto rle_mode_loop;
  }

literal_loop:
  if (cur_row >= col_hi) {
    /* @casm branch=short */
    goto end_of_row;
  }
  {
    /* @casm wide=si:ax */ uint32_t tok = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(tok >> 16);
    if ((uint8_t)tok == (uint8_t)255) goto lit_eos;
    if ((uint8_t)tok == (uint8_t)254) goto lit_rle;
    /* @casm branch=short pad=nop */
    goto lit_single;
lit_eos:
    /* @casm branch=short */
    goto mark_eos;
lit_rle:
    {
      /* @casm wide=si:ax */ uint32_t r = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(r >> 16);
      /* @casm loc=ah */ uint8_t rlen = (uint8_t)r;
      /* @casm wide=si:ax */ uint32_t p = (/* @casm form=no-cld */ casm_lodsb8_hi(src, rlen));
      src = (uint16_t)(p >> 16);
      /* @casm loc=ax */ uint16_t p_word = (uint16_t)p;
lit_rle_loop:
      if (cur_row >= col_lo && cur_row < col_hi) {
        if ((uint8_t)p_word != (uint8_t)253) {
          p_word = (uint16_t)((p_word & 0xFF00u) | color);
          dos_es_store8(dst_off, (uint8_t)p_word);
        }
        dst_off += (uint16_t)pixel_direction;
      }
      /* @casm form=inc */ ++cur_row;
      /* @casm form=dec */ p_word -= 0x0100u;
      if (/* @casm flags=reuse */ (p_word & 0xFF00u) == 0) {
        goto lit_rle_done;
      }
      /* @casm branch=short */
      goto lit_rle_loop;
lit_rle_done:
      /* @casm branch=short */
      goto literal_loop;
dead_rle_fallthrough:
      /* @casm branch=short */
      goto lit_inc;
    }
lit_single:
    {
      /* @casm loc=al */ uint8_t pix = (uint8_t)tok;
      if (cur_row >= col_lo && cur_row < col_hi) {
        if (pix != (uint8_t)253) {
          pix = (uint8_t)color;
          dos_es_store8(dst_off, pix);
        }
        dst_off += (uint16_t)pixel_direction;
      }
lit_inc:
      /* @casm form=inc */ ++cur_row;
      /* @casm branch=short */
      goto literal_loop;
    }
  }

end_of_row:
  cur_row = (int16_t)dos_stack_pop16();
  dst_off = dos_stack_pop16();
  dst_off += (uint16_t)scanline_stride;
  if (/* @casm flags=reuse */ (int16_t)dst_off < 0) {
    dst_off -= 0x7000u;
    /* @casm loc=ax */ uint16_t seg = dos_get_es();
    seg += 0x0700u;
    dos_set_es(seg);
  }

skip_row_tail:
  if (end_of_sprite != -1) {
    uint8_t b;
    do {
      /* @casm wide=si:ax */ uint32_t skipped_byte = (/* @casm form=no-cld */ casm_lodsb8(src));
      src = (uint16_t)(skipped_byte >> 16);
      b = (uint8_t)skipped_byte;
    } while (b != (uint8_t)255);
  }
  /* @casm branch=near */
  goto row_loop;

done_sprite:
  dos_pop_ds();
  /* @casm pad=nop */
  return;
}
#endif

/* ── sorted_insert_words.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0CF8A size=198 cc=far-callee reg-args=ax spill-args=item_count save-regs=di,si locals="int16_t unused_02, int16_t unused_04, int16_t unused_06, int16_t unused_08, int16_t unused_0a, int16_t unused_0c, int16_t unused_0e, int16_t scan_start" */
void sorted_insert_words(int16_t item_count, uint16_t far *keys_ptr, uint8_t far *data_ptr) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t scan_start;
  scan_start = 0;
  dos_push_ds();
  /* @casm loc=di */ uint16_t dest_offset = dos_load_es_offset(keys_ptr);
  /* @casm loc=ax init=uninit */ uint16_t key;
  /* @casm loc=bx init=uninit */ uint16_t word_offset;
  /* @casm loc=cx init=uninit */ int16_t remaining;
  /* @casm loc=si init=uninit */ int16_t index;
  /* @casm loc=dl init=uninit */ uint8_t saved_data;

scan_restart:
  {
    index = scan_start;
    word_offset = (uint16_t)index;
    /* @casm form=shl1 */ word_offset <<= 1;
    /* @casm loc=dx */ int16_t max_index = item_count;
    /* @casm form=dec */ --max_index;
scan_loop:
    if (index >= max_index) {
      /* @casm branch=near */
      goto done;
    }
    key = dos_es_load16((uint16_t)((uint16_t)(word_offset + dest_offset) + 2));
    if (key < dos_es_load16((uint16_t)(word_offset + dest_offset))) goto found_unsorted;
    /* @casm form=inc */ ++index;
    word_offset += 2;
    scan_start = index;
    /* @casm branch=short */
    goto scan_loop;
found_unsorted:
    remaining = max_index;
    remaining -= index;
    /* @casm form=dec */ --remaining;
    dest_offset += word_offset;
    dest_offset += 2;
  }

  dos_stack_push16((uint16_t)index);
  dos_stack_push16((uint16_t)remaining);
  dos_ds_from_es();
  index = (int16_t)dest_offset;
  index += 2;
  if (/* @casm form=or */ remaining != 0) {
    /* @casm wide=si:di */ uint32_t moved = (/* @casm form=no-cld */ casm_rep_movsw(dest_offset, (uint16_t)index, (uint16_t)remaining));
    dest_offset = (uint16_t)moved;
    index = (int16_t)(moved >> 16);
  }

  remaining = (int16_t)dos_stack_pop16();
  index = (int16_t)dos_lds_ptr(data_ptr);
  dest_offset = dos_load_es_offset(data_ptr);
  word_offset = dos_stack_pop16();
  /* @casm form=inc */ ++word_offset;
  index += (int16_t)word_offset;
  dest_offset += word_offset;
  /* @casm form=inc */ ++index;
  saved_data = dos_es_load8(dest_offset);
  if (/* @casm form=or */ remaining != 0) {
    /* @casm wide=si:di */ uint32_t moved = (/* @casm form=no-cld */ casm_rep_movsb(dest_offset, (uint16_t)index, (uint16_t)remaining));
    dest_offset = (uint16_t)moved;
    index = (int16_t)(moved >> 16);
  }

  dest_offset = dos_load_es_offset(keys_ptr);
  /* @casm form=xor-zero */ index = 0;
  /* @casm form=xor-zero */ word_offset = 0;
  remaining = item_count;
  /* @casm form=dec */ --remaining;
find_insert_pos:
  if (index < remaining) goto compare_for_insert;
  /* @casm branch=short pad=nop */
  goto insert;
compare_for_insert:
  if (key <= dos_es_load16((uint16_t)(word_offset + dest_offset))) goto insert;
  /* @casm form=inc */ ++index;
  word_offset += 2;
  /* @casm branch=short pad=nop */
  goto find_insert_pos;

insert:
  dos_stack_push16(word_offset);
  dos_stack_push16((uint16_t)index);
  remaining -= index;
  if (/* @casm flags=reuse */ remaining == 0) goto skip_shift;
  dos_stack_push16((uint16_t)remaining);
  /* @casm form=shl1 */ remaining <<= 1;
  dest_offset += word_offset;
  dos_ds_from_es();
  dest_offset += (uint16_t)remaining;
  index = (int16_t)dest_offset;
  index -= 2;
  dos_set_direction_flag();
  remaining = (int16_t)((uint16_t)remaining >> 1);
  {
    /* @casm wide=si:di */ uint32_t moved = casm_rep_movsw(dest_offset, (uint16_t)index, (uint16_t)remaining);
    dest_offset = (uint16_t)moved;
    index = (int16_t)(moved >> 16);
  }
  index = (int16_t)dos_lds_ptr(data_ptr);
  remaining = (int16_t)dos_stack_pop16();
  dest_offset = dos_stack_pop16();
  dos_stack_push16(dest_offset);
  dest_offset += (uint16_t)index;
  dos_set_es(dos_get_ds());
  dest_offset += (uint16_t)remaining;
  index = (int16_t)dest_offset;
  /* @casm form=dec */ --index;
  {
    /* @casm wide=si:di */ uint32_t moved = casm_rep_movsb(dest_offset, (uint16_t)index, (uint16_t)remaining);
    dest_offset = (uint16_t)moved;
    index = (int16_t)(moved >> 16);
  }
  dos_clear_direction_flag();

skip_shift:
  index = (int16_t)dos_lds_ptr(data_ptr);
  word_offset = dos_stack_pop16();
  (/* @casm seg=ds */ dos_ds_store8((uint16_t)(word_offset + (uint16_t)index), saved_data));
  dest_offset = dos_load_es_offset(keys_ptr);
  word_offset = dos_stack_pop16();
  dos_es_store16((uint16_t)(word_offset + dest_offset), key);
  /* @casm branch=near */
  goto scan_restart;

done:
  dos_pop_ds();
  /* @casm pad=nop */
  return;
}
#endif

/* ── sorted_insert_bytes.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0D050 size=192 cc=far-callee reg-args=ax spill-args=item_count save-regs=di,si locals="int16_t unused_02, int16_t unused_04, int16_t unused_06, int16_t unused_08, int16_t unused_0a, int16_t unused_0c, int16_t unused_0e, int16_t scan_start" */
void sorted_insert_bytes(int16_t item_count, uint8_t far *keys_ptr, uint8_t far *data_ptr) {
  /* @casm frame=enter */
  /* @casm loc=stack */ int16_t scan_start;
  scan_start = 0;
  dos_push_ds();
  /* @casm loc=di */ uint16_t destination_offset = dos_load_es_offset(keys_ptr);
  /* @casm loc=al init=uninit */ uint8_t key;
  /* @casm loc=bx init=uninit */ int16_t byte_offset;
  /* @casm loc=cx init=uninit */ int16_t shift_count;
  /* @casm loc=si init=uninit */ int16_t scan_index;
  /* @casm loc=dl init=uninit */ uint8_t saved_data;

scan_restart:
  {
    scan_index = scan_start;
    byte_offset = scan_index;
    /* @casm loc=dx */ int16_t highest_index = item_count;
    /* @casm form=dec */ --highest_index;
scan_loop:
    if (scan_index >= highest_index) {
      /* @casm branch=near */
      goto done;
    }
    key = dos_es_load8((uint16_t)((uint16_t)((uint16_t)byte_offset + destination_offset) + 1));
    if (key < dos_es_load8((uint16_t)((uint16_t)byte_offset + destination_offset))) goto found_unsorted;
    /* @casm form=inc */ ++scan_index;
    /* @casm form=add */ byte_offset += 1;
    scan_start = scan_index;
    /* @casm branch=short */
    goto scan_loop;
found_unsorted:
    shift_count = highest_index;
    shift_count -= scan_index;
    /* @casm form=dec */ --shift_count;
    destination_offset += (uint16_t)byte_offset;
    /* @casm form=add */ destination_offset += 1;
  }

  dos_stack_push16((uint16_t)scan_index);
  dos_stack_push16((uint16_t)shift_count);
  dos_ds_from_es();
  scan_index = (int16_t)destination_offset;
  /* @casm form=add */ scan_index += 1;
  if (/* @casm form=or */ shift_count != 0) {
    /* @casm wide=si:di */ uint32_t moved = (/* @casm form=no-cld */ casm_rep_movsb(destination_offset, (uint16_t)scan_index, (uint16_t)shift_count));
    destination_offset = (uint16_t)moved;
    scan_index = (int16_t)(moved >> 16);
  }

  shift_count = (int16_t)dos_stack_pop16();
  scan_index = (int16_t)dos_lds_ptr(data_ptr);
  destination_offset = dos_load_es_offset(data_ptr);
  byte_offset = (int16_t)dos_stack_pop16();
  /* @casm form=inc */ ++byte_offset;
  scan_index += byte_offset;
  destination_offset += (uint16_t)byte_offset;
  /* @casm form=inc */ ++scan_index;
  saved_data = dos_es_load8(destination_offset);
  if (/* @casm form=or */ shift_count != 0) {
    /* @casm wide=si:di */ uint32_t moved = (/* @casm form=no-cld */ casm_rep_movsb(destination_offset, (uint16_t)scan_index, (uint16_t)shift_count));
    destination_offset = (uint16_t)moved;
    scan_index = (int16_t)(moved >> 16);
  }

  destination_offset = dos_load_es_offset(keys_ptr);
  /* @casm form=xor-zero */ scan_index = 0;
  /* @casm form=xor-zero */ byte_offset = 0;
  shift_count = item_count;
  /* @casm form=dec */ --shift_count;
find_insert_pos:
  if (scan_index < shift_count) goto compare_for_insert;
  /* @casm branch=short pad=nop */
  goto do_insert;
compare_for_insert:
  if (key <= dos_es_load8((uint16_t)((uint16_t)byte_offset + destination_offset))) goto do_insert;
  /* @casm form=inc */ ++scan_index;
  /* @casm form=add */ byte_offset += 1;
  /* @casm branch=short pad=nop */
  goto find_insert_pos;

do_insert:
  dos_stack_push16((uint16_t)byte_offset);
  dos_stack_push16((uint16_t)scan_index);
  shift_count -= scan_index;
  if (/* @casm flags=reuse */ shift_count == 0) goto skip_shift;
  dos_stack_push16((uint16_t)shift_count);
  destination_offset += (uint16_t)byte_offset;
  dos_ds_from_es();
  destination_offset += (uint16_t)shift_count;
  scan_index = (int16_t)destination_offset;
  /* @casm form=sub */ scan_index -= 1;
  dos_set_direction_flag();
  {
    /* @casm wide=si:di */ uint32_t moved = casm_rep_movsb(destination_offset, (uint16_t)scan_index, (uint16_t)shift_count);
    destination_offset = (uint16_t)moved;
    scan_index = (int16_t)(moved >> 16);
  }
  scan_index = (int16_t)dos_lds_ptr(data_ptr);
  shift_count = (int16_t)dos_stack_pop16();
  destination_offset = dos_stack_pop16();
  dos_stack_push16(destination_offset);
  destination_offset += (uint16_t)scan_index;
  dos_set_es(dos_get_ds());
  destination_offset += (uint16_t)shift_count;
  scan_index = (int16_t)destination_offset;
  /* @casm form=dec */ --scan_index;
  {
    /* @casm wide=si:di */ uint32_t moved = casm_rep_movsb(destination_offset, (uint16_t)scan_index, (uint16_t)shift_count);
    destination_offset = (uint16_t)moved;
    scan_index = (int16_t)(moved >> 16);
  }
  dos_clear_direction_flag();

skip_shift:
  scan_index = (int16_t)dos_lds_ptr(data_ptr);
  byte_offset = (int16_t)dos_stack_pop16();
  (/* @casm seg=ds */ dos_ds_store8((uint16_t)((uint16_t)byte_offset + (uint16_t)scan_index), saved_data));
  destination_offset = dos_load_es_offset(keys_ptr);
  byte_offset = (int16_t)dos_stack_pop16();
  dos_es_store8((uint16_t)((uint16_t)byte_offset + destination_offset), key);
  /* @casm branch=near */
  goto scan_restart;

done:
  dos_pop_ds();
  /* @casm pad=nop */
  return;
}
#endif

/* ── set_video_mode.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0D110 seg=0x0D11 size=28 locals=0 note="Stores mode to [0x83AA], optionally calls BIOS INT 0x10." */
void set_video_mode(uint16_t mode, int16_t do_bios_call)
#else
int16_t set_video_mode(int16_t mode, int16_t do_bios_call)
#endif
{
  /* @casm frame=enter */
  bios_video_mode = mode;
  /* @casm branch=short pad=nop */ goto check_bios_call;
check_bios_call:
  if (do_bios_call != 0) {
    /* @casm loc=ax */ uint16_t req = mode;
    /* @casm form=xor-zero */ req = (uint16_t)(uint8_t)req;
    dos_int_ax(0x10, req);
  }
  #ifdef __CASM__
  return;
#else
  return (int16_t)mode;
#endif
}

/* ── blit_rect_to_vga.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x0D12C seg=0x0D11 size=147 locals=4 */
void blit_rect_to_vga(uint8_t far *bitmap, uint16_t src_x, uint16_t src_row, uint16_t dst_x, uint16_t dst_y, uint16_t width, uint16_t height) {
  /* @casm frame=enter save=ds,es,si,di */
  /* @casm loc=di */ uint16_t dst_offset = dos_load_es_offset(bitmap);
  /* @casm loc=bx */ uint16_t source_gap = dos_es_load16((uint16_t)(dst_offset + 2u));
  /* @casm loc=si */ uint16_t source_offset = dos_es_load16((uint16_t)(dst_offset + 4u));
  /* @casm loc=cx */ uint16_t source_segment = dos_es_load16((uint16_t)(dst_offset + 6u));
  /* @casm loc=ax init=uninit */ uint16_t low_word;
  /* @casm loc=dx init=uninit */ uint16_t high_word;
  {
    low_word = src_row;
    /* @casm wide=dx:ax */ uint32_t prod = (uint32_t)low_word * source_gap;
    low_word = (uint16_t)prod;
    high_word = (uint16_t)(prod >> 16);
    high_word <<= 12;
    source_segment += high_word;
    high_word = low_word;
    /* @casm form=imm8 */ high_word &= (uint16_t)-16;
    high_word >>= 4;
    source_segment += high_word;
    low_word &= 0x000Fu;
    source_offset += low_word;
    source_offset += src_x;
  }
  low_word = 0xA000u;
  dos_set_es(low_word);
  {
    low_word = 320u;
    /* @casm wide=dx:ax */ uint32_t prod = (uint32_t)low_word * dst_y;
    low_word = (uint16_t)prod;
    high_word = (uint16_t)(prod >> 16);
    dst_offset = dst_x;
    dst_offset += low_word;
  }
  high_word = width;
  source_gap -= high_word;
  low_word = height;
  dos_push_bp();
  /* @casm loc=bp */ uint16_t dst_gap = 320u;
  dst_gap -= high_word;
  dos_set_ds(source_segment);
  if (/* @casm form=or */ low_word == 0) {
    /* @casm branch=short pad=nop */
    goto restore_registers;
  }
  {
    uint16_t lsb = high_word & 1u;
    high_word >>= 1;
    if (lsb == 0) goto even_check;
  }

odd_scanline:
  if (/* @casm form=or */ high_word != 0) {
    source_segment = high_word;
    /* @casm wide=si:di */ uint32_t moved_w = (/* @casm form=no-cld */ casm_rep_movsw(dst_offset, source_offset, source_segment));
    dst_offset = (uint16_t)moved_w;
    source_offset = (uint16_t)(moved_w >> 16);
  }
  {
    /* @casm wide=si:di */ uint32_t moved_b = (/* @casm form=no-cld */ casm_movsb(dst_offset, source_offset));
    dst_offset = (uint16_t)moved_b;
    source_offset = (uint16_t)(moved_b >> 16);
  }
  source_offset += source_gap;
  dst_offset += dst_gap;
  /* @casm form=dec */ --low_word;
  if (/* @casm flags=reuse */ low_word != 0) goto odd_scanline;
  /* @casm branch=short pad=nop */
  goto restore_registers;

even_check:
  if (/* @casm flags=reuse */ high_word == 0) goto restore_registers;

even_scanline:
  source_segment = high_word;
  {
    /* @casm wide=si:di */ uint32_t moved_w = (/* @casm form=no-cld */ casm_rep_movsw(dst_offset, source_offset, source_segment));
    dst_offset = (uint16_t)moved_w;
    source_offset = (uint16_t)(moved_w >> 16);
  }
  source_offset += source_gap;
  if (/* @casm flags=reuse-sf */ (int16_t)source_offset < 0) {
    source_offset -= 0x8000u;
    source_segment = dos_get_ds();
    source_segment += 0x0800u;
    dos_set_ds(source_segment);
  }
  dst_offset += dst_gap;
  /* @casm form=dec */ --low_word;
  if (/* @casm flags=reuse */ low_word != 0) goto even_scanline;

restore_registers:
  dos_pop_bp();
  return;
}
#endif

#ifdef __CASM__
<include>../routines/calc_vga_offset.casm</include>
<data>
  <name>seg004_bss_pad</name>
  <addr>0x0D1D2</addr>
  <size>20</size>
  <note>BSS zero-fill between calc_vga_offset and vga_retrace_delay</note>
  <zeroes>20</zeroes>
</data>
<include>../routines/vga_retrace_delay.casm</include>
<include>../routines/crt_startup.casm</include>
<include>../routines/crt_exit_normal.casm</include>
<include>../routines/file_close_impl.casm</include>
<include>../routines/file_open_impl.casm</include>
#endif

/* ── fwd_04AE_with_zero.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0D6AA seg=0x0D1D size=21 pad-after=1 */
struct CrtStream *fwd_04AE_with_zero(uint8_t *filename, int8_t *mode) {
  /* @casm ret=mov-pop */
  /* @casm loc=ax form=sub-zero */
  uint16_t zero = 0;
  return file_open_impl(filename, mode, zero);
}

#ifdef __CASM__
<include>../routines/file_vfprintf.casm</include>
<include>../routines/crt_fread.casm</include>
<include>../routines/crt_fwrite.casm</include>
<include>../routines/crt_fprintf_stderr.casm</include>
<include>../routines/crt_putc_pair.casm</include>
<include>../routines/crt_getc_pair.casm</include>
#endif

/* ── crt_strcat.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0D974 seg=0x0D1D size=63 */
uint8_t *crt_strcat(uint8_t *destination, uint8_t *source) {
  // @casm string-append=rep-scan copy-domain=disjoint-segment df=clear copy-encoding=source-aligned-registers frame-exit=pop-bp
  uint16_t i = 0;
  while (destination[i] != 0) { ++i; }
  uint16_t j = 0;
  while (1) {
    destination[i] = source[j];
    if (source[j] == 0) break;
    ++i;
    ++j;
  }
  return destination;
}

#ifdef __CASM__
<include>../routines/crt_strcpy.casm</include>
#endif

/* ── crt_strcmp.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0D9E6 size=43 */
int16_t crt_strcmp(uint8_t *left, uint8_t *right) {
  // @casm scan-domain=readable df=clear compare-form=near-rewind frame-exit=pop-bp
  uint16_t i = 0;
  while (1) {
    uint8_t a = left[i];
    uint8_t b = right[i];
    if (a < b) return -1;
    if (a > b) return 1;
    if (a == 0) return 0;
    ++i;
  }
}

#ifdef __CASM__
<include>../routines/crt_memcpy_near.casm</include>
<include>../routines/crt_strncat.casm</include>
<include>../routines/crt_strncpy.casm</include>
#endif

/* ── crt_strncmp.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DA8C seg=0x0D1D size=58 cc=far-caller */
int16_t crt_strncmp(uint8_t *s1, uint8_t *s2, uint16_t n) {
  // @casm scan-domain=readable df=clear compare-form=prescan-branch frame-exit=reset-bp
  uint16_t i = 0;
  while (i < n) {
    uint8_t a = s1[i];
    uint8_t b = s2[i];
    if (a < b) return -1;
    if (a > b) return 1;
    if (a == 0) return 0;
    ++i;
  }
  return 0;
}

#ifdef __CASM__
<data>
  <name>crt_atol_entry_stubs</name>
  <addr>0x0DAC6</addr>
  <size>42</size>
  <note>CRT atol/ltoa entry point stubs with jmp to fcloseall routines</note>
    jmp 0xF40C                                           ; 0x0DAC6
    add byte [di-0x75], dl                               ; 0x0DAC9
    in al, dx                                            ; 0x0DACC
    push si                                              ; 0x0DACD
    push di                                              ; 0x0DACE
    mov bl, 0x01                                         ; 0x0DACF
    mov cx, word [bp+0x0A]                               ; 0x0DAD1
    mov ax, word [bp+0x06]                               ; 0x0DAD4
    xor.r dx, dx                                         ; 0x0DAD7
    cmp cx, byte 10                                      ; 0x0DAD9
    jnz 0xDADF                                           ; 0x0DADC
    cwd                                                  ; 0x0DADE
    mov di, word [bp+0x08]                               ; 0x0DADF
    jmp 0xF702                                           ; 0x0DAE2
    add byte [di-0x75], dl                               ; 0x0DAE5
    in al, dx                                            ; 0x0DAE8
    push si                                              ; 0x0DAE9
    push di                                              ; 0x0DAEA
    mov bl, 0x01                                         ; 0x0DAEB
    jmp 0xF6F6                                           ; 0x0DAED
</data>
#endif

/* ── char_to_index.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DAF0 size=12 note="Returns ch - 0x20 (ASCII to printable char index)." */
int16_t char_to_index(int16_t ch) {
  /* @casm ret=pop-bp pad=nop */
  return (int16_t)((uint16_t)ch - 0x20);
}

/* ── crt_toupper_check.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DAFC size=22 */
int16_t crt_toupper_check(int16_t ch) {
  /* @casm ret=pop-bp */
  /* @casm loc=bx */
  int16_t character = ch;
  /* @casm loc=ax */
  int16_t result;
  /* @casm polarity=fallthrough-else */
  if ((numeric_prefix_char_class[character] & 2) == 0) goto unchanged;
  /* @casm form=lea */
  result = character + (-32);
  goto done;
unchanged:
  result = character;
done:
  return result;
}

#ifdef __CASM__
<include>../routines/crt_getenv.casm</include>
#endif

/* ── crt_atol_wrapper.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DB72 size=39 pad-after=1 */
int16_t crt_atol_wrapper(struct CrtStream *stream, int32_t *result) {
  /* @casm ret=pop-bp */
  // The single wide result is stored even when it is the error sentinel.
  /* @casm wide=dx:ax */
  int32_t position = (/* @casm seg=reload form=reset-sp */ crt_ftell(stream));
  /* @casm loc=bx */
  int32_t *out = result;
  *out = position;
  /* @casm loc=ax */
  int16_t status;
  /* @casm polarity=fallthrough-else */
  if (position == -1) {
    status = -1;
  } else {
    /* @casm form=sub-zero */
    status = 0;
  }
  return status;
}

#ifdef __CASM__
<include>../routines/crt_fgets.casm</include>
<include>../routines/crt_fseek.casm</include>
#endif

/* ── crt_fwrite_wrapper.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DC8E size=26 */
void crt_fwrite_wrapper(uint16_t stream, struct CrtForwardWords *pair) {
  /* @casm ret=mov-pop */
  /* @casm loc=ax form=sub-zero */
  uint16_t mode = 0;
  (/* @casm order=rtl */ crt_forward_words_impl(stream, pair->first, pair->second, mode));
  return;
}

#ifdef __CASM__
<include>../routines/crt_fclose_handler.casm</include>
#endif

/* ── crt_fopen_mode.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DCEC seg=0x0D1D size=44 */
int16_t crt_fopen_mode(struct CrtStream *stream, uint8_t *buffer) {
    /* @casm ret=mov-pop */
    /* @casm polarity=fallthrough-else */
    if (buffer != 0) goto buffered;
    /* @casm pad=nop */
    return /* @casm form=shared-call seg=reload */ crt_configure_buffer(stream, 0, 4, 0);
  buffered:;
    return /* @casm form=shared-call seg=reload */ crt_configure_buffer(stream, buffer, 0, 512);
}

#ifdef __CASM__
<include>../routines/crt_sprintf.casm</include>
<include>../routines/crt_filelength.casm</include>
<include>../routines/crt_sbrk_helper.casm</include>
<include>../routines/crt_file_error_check.casm</include>
#endif

/* ── crt_stricmp.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DE50 seg=0x0D1D size=66 */
int16_t crt_stricmp(uint8_t *s1, uint8_t *s2) {
  // @casm ascii-compare=ascii-lower df=clear frame-exit=pop-bp
  uint16_t i = 0;
  while (1) {
    uint8_t a = s1[i];
    uint8_t b = s2[i];
    if (a >= 0x41 && a <= 0x5A) { a = (uint8_t)(a + 0x20); }
    if (b >= 0x41 && b <= 0x5A) { b = (uint8_t)(b + 0x20); }
    if (a < b) return -1;
    if (a > b) return 1;
    if (a == 0) return 0;
    ++i;
  }
}

/* ── crt_strnicmp.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DE92 size=87 */
int16_t crt_strnicmp(uint8_t *s1, uint8_t *s2, uint16_t n) {
  // @casm ascii-compare=ascii-lower df=unchanged frame-exit=reset-bp
  uint16_t i = 0;
  while (i < n) {
    uint8_t a = s1[i];
    uint8_t b = s2[i];
    if (a >= 0x41 && a <= 0x5A) { a = (uint8_t)(a + 0x20); }
    if (b >= 0x41 && b <= 0x5A) { b = (uint8_t)(b + 0x20); }
    if (a < b) return -1;
    if (a > b) return 1;
    if (a == 0) return 0;
    ++i;
  }
  return 0;
}

#ifdef __CASM__
<include>../routines/crt_strlen.casm</include>
<include>../routines/crt_strlen_far.casm</include>
#endif

/* ── crt_strupr.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DF34 seg=0x0D1D size=30 cc=far-caller */
uint8_t *crt_strupr(uint8_t *text) {
  // @casm ascii-case=byte-range frame-exit=pop-bp
  uint16_t i = 0;
  while (text[i] != 0) {
    uint8_t ch = text[i];
    if (ch >= 0x61 && ch <= 0x7A) {
      text[i] = (uint8_t)(ch - 0x20);
    }
    ++i;
  }
  return text;
}

/* ── crt_memcpy.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DF52 size=44 */
uint8_t *crt_memcpy(uint8_t *destination, uint8_t *source, uint16_t count) {
  // @casm copy=rep-aligned df=clear frame-exit=pop-bp
  uint16_t i = 0;
  while (i < count) {
    destination[i] = source[i];
    ++i;
  }
  return destination;
}

/* ── crt_memset_and_labs.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DF7E seg=0x0D1D size=45 */
uint8_t *crt_memset_and_labs(uint8_t *destination, int16_t value, uint16_t count) {
  // @casm fill=rep-aligned df=clear frame-exit=pop-bp
  uint16_t i = 0;
  while (i < count) {
    destination[i] = (uint8_t)value;
    ++i;
  }
  return destination;
}

#ifdef __CASM__
<include>../routines/crt_labs.casm</include>
<include>../routines/crt_srand_and_rand.casm</include>
#endif

/* ── crt_putenv.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0DFFC seg=0x0D1D size=30 */
int16_t crt_putenv(int16_t p1, int16_t p2) {
  /* @casm ret=mov-pop */
  /* @casm loc=ax form=xor-zero */
  uint16_t mode = 0;
  putenv_stack_check(mode);
  /* @casm pad=nop */
  return putenv_worker(p1, p2, crt_environment_vector_offset);
}

#ifdef __CASM__
<include>../routines/crt_dos_delete_and_find.casm</include>
#endif

/* ── crt_lmul.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E130 seg=0x0D1D size=50 cc=far-callee */
uint32_t crt_lmul(uint16_t a_low, uint16_t a_high, uint16_t b_low, uint16_t b_high) {
  return (((uint32_t)(uint16_t)a_high << 16) | (uint16_t)a_low) *
         (((uint32_t)(uint16_t)b_high << 16) | (uint16_t)b_low);
}

#ifdef __CASM__
<include>../routines/crt_ldiv_assign.casm</include>
#endif

/* ── crt_far_memcpy.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E182 seg=0x0D1D size=94 cc=far-caller */
uint8_t far *crt_far_memcpy(uint8_t far *dst, uint8_t far *src, uint16_t n) {
  // @casm copy=rep-huge memory=disjoint-nonvolatile-20bit-nonwrapping indexing=huge-linear df=clear frame-exit=pop-bp
  uint16_t i = 0;
  while (i < n) {
    dst[i] = src[i];
    ++i;
  }
  return dst;
}

/* ── crt_far_strchr_and_helpers.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E1E0 size=45 cc=far-caller */
uint8_t far *crt_far_strchr_and_helpers(uint8_t far *text, int16_t character) {
  // @casm forward-search=repne scan-domain=readable df=clear frame-exit=mov-sp-pop-bp
  uint16_t i = 0;
  while (1) {
    if (text[i] == (uint8_t)character) return text + i;
    if (text[i] == 0) return 0;
    ++i;
  }
}

#ifdef __CASM__
<include>../routines/crt_far_stricmp.casm</include>
<include>../routines/crt_far_strncmp.casm</include>
<include>../routines/crt_far_strncpy.casm</include>
#endif

/* ── crt_far_strrchr.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E2BA seg=0x0D1D size=46 cc=far-caller */
uint8_t far *crt_far_strrchr(uint8_t far *text, int16_t character) {
  // @casm reverse-search=repne scan-domain=readable df=clear frame-exit=mov-sp-pop-bp
  uint16_t i = 0;
  while (text[i] != 0) {
    ++i;
  }
  while (1) {
    if (text[i] == (uint8_t)character) return text + i;
    if (i == 0) return 0;
    --i;
  }
}

/* ── crt_far_strupr.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E2E8 seg=0x0D1D size=36 cc=far-caller */
uint8_t far *crt_far_strupr(uint8_t far *text) {
  // @casm ascii-case=byte-range frame-exit=pop-bp
  uint16_t i = 0;
  while (text[i] != 0) {
    uint8_t ch = text[i];
    if (ch >= 0x61 && ch <= 0x7A) {
      text[i] = (uint8_t)(ch - 0x20);
    }
    ++i;
  }
  return text;
}

/* ── crt_far_strlen_and_helpers.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E30C seg=0x0D1D size=23 */
uint16_t crt_far_strlen_and_helpers(uint8_t far *text) {
  // @casm scan=repne df=clear frame-exit=pop-bp
  uint16_t length = 0;
  while (text[length] != 0) {
    ++length;
  }
  return length;
}

#ifdef __CASM__
<include>../routines/crt_far_strcmp.casm</include>
<include>../routines/crt_far_strcpy.casm</include>
#endif

/* ── crt_far_strcat.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E384 seg=0x0D1D size=70 */
uint8_t far *crt_far_strcat(uint8_t far *destination, uint8_t far *source) {
  // @casm string-append=rep-scan copy-domain=disjoint-segment df=clear copy-encoding=source-aligned-registers frame-exit=pop-bp
  uint16_t i = 0;
  while (destination[i] != 0) { ++i; }
  uint16_t j = 0;
  while (1) {
    destination[i] = source[j];
    if (source[j] == 0) break;
    ++i;
    ++j;
  }
  return destination;
}

/* ── crt_far_memset.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x0E3CA seg=0x0D1D size=72 cc=far-caller */
uint8_t far *crt_far_memset(uint8_t far *destination, int16_t value, uint16_t count) {
  // @casm fill=rep-huge memory=nonvolatile-20bit-nonwrapping indexing=huge-linear df=clear frame-exit=pop-bp
  uint16_t i = 0;
  while (i < count) {
    destination[i] = (uint8_t)value;
    ++i;
  }
  return destination;
}

#ifdef __CASM__
<include>../routines/crt_startup_and_argv.casm</include>
<include>../routines/crt_init_environ.casm</include>
<include>../routines/crt_lookup_device_name.casm</include>
<include>../routines/crt_write_to_handle_and_io.casm</include>
<include>../routines/crt_fputc.casm</include>
<include>../routines/crt_stream_free_buffer.casm</include>
<include>../routines/crt_fopen.casm</include>
<include>../routines/crt_stream_alloc_buffer.casm</include>
<include>../routines/crt_stream_flush_check.casm</include>
<include>../routines/crt_fclose.casm</include>
<include>../routines/crt_fcloseall.casm</include>
<include>../routines/crt_dos_close_handle.casm</include>
<include>../routines/crt_atol.casm</include>
<include>../routines/crt_ftell.casm</include>
<include>../routines/crt_setvbuf.casm</include>
#endif
