/* Resident segment 5 (seg005, CS 0x1047, image offsets 0x0F670..0x136D6)
 * of VICEROY.EXE (Sid Meier's Colonization, 1994, MicroProse).
 *
 * True single-source C99: compiled directly by CASM v2 into byte-identical
 * VICEROY.EXE (with raw/CRT/XMS assembly fragments included under __CASM__)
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

/* @casm-mem addr=0x26F0 type=uint8[128] */
extern uint8_t audio_device_table[128];

#else /* Host 64-bit C99 */

#define audio_device_table ((uint8_t *)(void *)seg005_audio_device_table)

int16_t return_zero_far(void);
uint16_t get_keyboard_mode(void);
uint16_t find_device_index(uint16_t device_type);
static int16_t seg005_parse_hex_string_impl(uint8_t *text);
static uint16_t seg005_parse_binary_options_impl(uint8_t *text);


/* Resident segment 5 (seg005) — Borland CRT/heap/file/exec/string/audio/FAB/XMS/VROOMM runtime.
 * Portable C99 standalone implementation covering 100% of all 44 <include> routines
 * in src/viceroy/seg005.casm. Original byte-verified CASM disassembly remains under
 * src/routines/ (see src/viceroy/seg005.casm). */

/* ============================================================================
 * Module-private data types
 * ============================================================================ */

typedef uint16_t (*seg005_fab_read_fn)(uint16_t *count_ptr, uint8_t *buffer);
typedef uint16_t (*seg005_fab_write_fn)(uint16_t *count_ptr, const uint8_t *buffer);

struct Seg005DeviceEntry {
    uint8_t device_type;
    uint8_t reserved[5];
    uint8_t slot_type;
    uint8_t pad;
};

struct Seg005MzHeader {
    uint16_t signature;      /* 0x5A4D ("MZ") or 0x4D5A ("ZM") */
    uint16_t bytes_last_page;
    uint16_t pages_in_file;
    uint16_t reloc_count;
    uint16_t header_paragraphs;
    uint16_t min_extra_paragraphs;
    uint16_t max_extra_paragraphs;
    uint16_t initial_ss;
    uint16_t initial_sp;
    uint16_t checksum;
    uint16_t initial_ip;
    uint16_t initial_cs;
};

struct Seg005OverlaySlot {
    uint16_t flags;          /* +0x00: bit0=resident, bit1=ems, bit2=xms, bit5=swappable, bit7=used, bit11/12/13=lock */
    uint16_t load_segment;   /* +0x02 */
    uint16_t code_paras;     /* +0x04 */
    uint16_t lru_score;      /* +0x06 */
    uint32_t file_offset;    /* +0x08..+0x0A */
    uint16_t file_slot;      /* +0x0C */
    uint16_t next_slot;      /* +0x0E */
    uint16_t aux_flags;      /* +0x10 */
    uint16_t prev_segment;   /* +0x12 */
    uint16_t handle;         /* +0x18 */
    uint16_t swap_segment;   /* +0x1E */
};

struct Seg005IntToStringContext {
    uint32_t value;
    uint8_t *buffer;
    uint16_t radix;
    uint8_t is_signed;
};

struct Seg005FabContext {
    uint32_t *out_size;
    uint8_t *dest;
    const uint8_t *src;
    seg005_fab_read_fn read_cb;
    seg005_fab_write_fn write_cb;
};

struct Seg005StreamCallContext {
    const uint16_t *count_ptr;
    uint8_t *dest;
    const uint8_t *src;
};

/* ============================================================================
 * External DS / CS runtime state (original DOS offsets documented)
 * ============================================================================ */

/* Near heap and CRT stdio / errno tables */
extern struct HeapNearDescriptor heap_near_descriptor[1]; /* DS:0x2778 */
extern uint8_t *seg005_heap_limit;                        /* DS:0x2782 (heap_near_descriptor + 0x0A) */
extern uint16_t seg005_heap_min_block_size;               /* DS:0x2AB8 */
extern struct CrtStream crt_streams[20];                  /* DS:0x2856 */
extern struct CrtBufferInfo crt_buffer_info[20];          /* DS:0x28F6 */
extern uint16_t seg005_crt_umask;                         /* DS:0x27AE */
extern uint16_t seg005_crt_psp_segment;                   /* DS:0x27B2 */
extern uint8_t seg005_dos_version_major;                  /* DS:0x27B4 */
extern uint8_t seg005_dos_version_minor;                  /* DS:0x27B5 */
extern uint16_t seg005_crt_errno;                         /* DS:0x27B5 */
extern uint16_t seg005_crt_dos_errno;                     /* DS:0x27B7 */
extern uint16_t seg005_crt_dos_handle_limit;              /* DS:0x27B9 */
extern uint8_t seg005_crt_handle_flags[64];               /* DS:0x27BB */
extern uint16_t seg005_crt_stack_limit;                   /* DS:0x27E6 */
extern uint8_t numeric_prefix_char_class[256];            /* DS:0x27ED */
extern uint8_t seg005_crt_fmode_flags;                    /* DS:0x2B01 */
extern uint16_t seg005_crt_inherit_handles;               /* DS:0x2B12 */
extern uint8_t **seg005_crt_environ;                      /* DS:0x2B14 */

/* CRT exec / path string constants and state */
extern uint8_t seg005_crt_env_file_info_prefix[];         /* DS:0x2790 (";C_FILE_INFO=") */
extern uint8_t seg005_path_env_name[];                    /* DS:0x2ABA ("PATH") */
extern uint8_t seg005_path_separator[];                   /* DS:0x2ABF ("\\") */
extern uint16_t seg005_ctrlc_vector_seg;                  /* DS:0x2ADC */
extern uint16_t seg005_ctrlc_vector_off;                  /* DS:0x2ADE */
extern uint8_t seg005_comspec_env_name[];                 /* DS:0x2AE2 ("COMSPEC") */
extern uint8_t *seg005_file_extensions[3];                /* DS:0x2AFA (".COM", ".EXE", ".BAT") */
extern uint8_t seg005_cmd_switch_prefix[];                /* DS:0x2B02 (" /c ") */
extern uint16_t seg005_exec_saved_mcb;                    /* DS:0x2B08 */
extern uint8_t *seg005_exec_env_copy;                     /* DS:0x2B0A */
extern uint16_t seg005_exec_env_size;                     /* DS:0x2B0C */
extern uint16_t seg005_exec_child_segment;                /* DS:0x2B10 */

/* Overlay loader MCB owner stamp and parameter block */
extern uint16_t seg005_overlay_exec_load_seg;             /* DS:0x26A7 */
extern uint16_t seg005_overlay_exec_reloc_seg;            /* DS:0x26A9 */
extern uint8_t seg005_overlay_mcb_owner[8];               /* DS:0x26AB */

/* Interrupt/driver vector dispatch table, atexit table, and audio device table */
extern uint16_t seg005_atexit_table[8];                   /* DS:0x26B4 */
extern uint8_t atexit_handler_count;                      /* DS:0x26C4 */
extern uint8_t atexit_pending_flag;                       /* DS:0x26C5 */
extern uint16_t seg005_sound_music_entry_seg;             /* DS:0x26DA */
extern uint16_t seg005_sound_sfx_entry_seg;               /* DS:0x26DE */
extern uint16_t seg005_sound_status_entry_seg;            /* DS:0x26E2 */
extern struct Seg005DeviceEntry seg005_audio_device_table[16]; /* DS:0x26F0 */
extern uint16_t seg005_driver_vector_table[10];           /* DS:0xA654 (5 far-ptr pairs) */

/* Sound streaming buffer state */
extern uint32_t seg005_audio_written;                     /* DS:0xA628 */
extern int32_t seg005_audio_write_remaining;              /* DS:0xA62C */
extern int32_t seg005_audio_read_remaining;               /* DS:0xA630 */
extern uint32_t seg005_audio_read_total;                  /* DS:0xA634 */
extern struct CrtStream *seg005_audio_output_stream;      /* DS:0xA638 */
extern uint8_t *seg005_audio_write_ptr;                   /* DS:0xA63E */
extern struct CrtStream *seg005_audio_input_stream;       /* DS:0xA642 */
extern const uint8_t *seg005_audio_read_ptr;              /* DS:0xA648 */

/* XMS driver and UMB tracking state */
extern uint8_t seg005_xms_slot_mode;                      /* DS:0x264E */
extern uint16_t seg005_xms_slot_a;                        /* DS:0x2666 */
extern uint16_t seg005_xms_slot_b;                        /* DS:0x2668 */
extern uint16_t seg005_xms_available;                     /* DS:0x26E4 */
extern uint16_t seg005_xms_init_done;                     /* DS:0x26E6 */
extern uint16_t seg005_xms_entry_offset;                  /* DS:0x26E8 */
extern uint16_t seg005_xms_entry_segment;                 /* DS:0x26EA */
extern uint16_t seg005_xms_umb_base;                      /* DS:0x26EC */
extern uint16_t seg005_xms_handle_count;                  /* DS:0x2770 */
extern uint16_t seg005_xms_version;                       /* DS:0xA668 */
extern uint16_t seg005_xms_handle_table[32];              /* DS:0xA66A */

/* Borland VROOMM overlay manager state (CS-relative in original binary) */
extern uint16_t seg005_vroomm_alloc_reserve_max;          /* CS:0x0663 */
extern uint16_t seg005_vroomm_stack_top;                  /* CS:0x3952 */
extern uint16_t seg005_vroomm_base_segment;               /* CS:0x3954 */
extern uint16_t seg005_vroomm_resident_bytes;             /* CS:0x3956 */
extern uint16_t seg005_vroomm_active_overlay_id;          /* CS:0x3958 */
extern uint16_t seg005_vroomm_active_overlay_seg;         /* CS:0x395A */
extern uint16_t seg005_vroomm_frame_return_off;           /* CS:0x395C */
extern uint16_t seg005_vroomm_saved_ss;                   /* CS:0x3962 */
extern uint8_t seg005_vroomm_init_param;                  /* CS:0x396C */
extern uint16_t seg005_vroomm_swap_countdown;             /* CS:0x396F */
extern uint16_t seg005_vroomm_swap_period;                /* CS:0x3971 */
extern uint16_t seg005_vroomm_open_file_slot;             /* CS:0x3973 */
extern uint16_t seg005_vroomm_open_file_handle;           /* CS:0x3975 */
extern uint16_t seg005_vroomm_last_loaded_overlay;        /* CS:0x3991 */
extern uint16_t seg005_vroomm_last_loaded_kb;             /* CS:0x3993 */
extern uint16_t seg005_vroomm_env_segment;                /* CS:0x3995 */
extern uint16_t seg005_vroomm_top_segment;                /* CS:0x3997 */
extern uint16_t seg005_vroomm_header_segment;             /* CS:0x3999 */
extern uint16_t seg005_vroomm_table_base_seg;             /* CS:0x399B */
extern uint16_t seg005_vroomm_ems_page_count;             /* CS:0x39A3 */
extern uint16_t seg005_vroomm_xms_page_count;             /* CS:0x39A7 */
extern uint16_t seg005_vroomm_heap_growth_paras;          /* CS:0x39B7 */
extern uint16_t seg005_vroomm_block_segment;              /* CS:0x39C3 */
extern uint16_t seg005_vroomm_block_paragraphs;           /* CS:0x39C9 */
extern uint8_t seg005_vroomm_capability_flags;            /* CS:0x39DD */
extern uint8_t seg005_vroomm_state_flags;                 /* CS:0x39DE */
extern uint8_t seg005_vroomm_init_sentinel;               /* CS:0x39E3 */
extern uint8_t seg005_vroomm_swap_dirty_flag;             /* CS:0x39E5 */
extern uint16_t seg005_vroomm_swap_pool_paras;            /* CS:0x39E6 */
extern uint16_t seg005_vroomm_ems_kb;                     /* CS:0x39E8 */
extern uint16_t seg005_vroomm_xms_kb;                     /* CS:0x39EA */
extern uint16_t seg005_vroomm_xms_secondary_kb;           /* CS:0x39EC */
extern uint8_t seg005_vroomm_file_open_mode;              /* CS:0x3C3A */
extern uint16_t seg005_vroomm_heap_offset_paras;          /* CS:0x5DA3 */
extern uint16_t seg005_vroomm_heap_upper_bound;           /* CS:0x5DA5 */
extern uint16_t seg005_vroomm_heap_lower_bound;           /* CS:0x5DA7 */
extern uint8_t seg005_vroomm_ems_page_nibble_map[256];    /* CS:0x4EC1 */
extern uint16_t seg005_vroomm_ems_page_state;             /* CS:0x4FC3 */
extern uint8_t seg005_vroomm_ems_page_shift;              /* CS:0x4FC5 */
extern struct Seg005OverlaySlot seg005_vroomm_overlay_slots[64];
extern uint8_t seg005_vroomm_call_stack[256];

/* Register/pointer argument bridges for legacy zero-arg or 8-bit stub wrappers */
extern struct Seg005IntToStringContext seg005_int_to_string_ctx;
extern const uint8_t *seg005_binary_options_arg;
extern uint16_t seg005_slot_lookup_query;
extern const uint8_t *seg005_stdout_write_buf;
extern struct Seg005FabContext seg005_fab_ctx;
extern struct Seg005StreamCallContext seg005_stream_ctx;

/* ============================================================================
 * Portable HAL extern declarations (replacing DOS INT 21h / 2Fh / 67h / XMS)
 * ============================================================================ */

extern uint8_t *seg005_hal_resolve_near_ptr(uint16_t offset);
extern uint8_t *seg005_hal_resolve_far_ptr(uint16_t offset, uint16_t segment);
extern uint16_t seg005_hal_near_offset_of(const void *ptr);
extern uint16_t seg005_hal_read_seg_word(uint16_t segment, uint16_t offset);
extern void seg005_hal_write_seg_word(uint16_t segment, uint16_t offset, uint16_t value);
extern uint8_t seg005_hal_read_seg_byte(uint16_t segment, uint16_t offset);
extern void seg005_hal_write_seg_byte(uint16_t segment, uint16_t offset, uint8_t value);

/* Near heap and CRT error/stack HAL */
extern int16_t seg005_hal_near_sbrk(uint16_t requested_bytes);
extern void seg005_hal_crt_alloc_error(uint16_t context_word);
extern int16_t seg005_hal_crt_set_dos_errno(uint16_t dos_error_code);
extern uint16_t seg005_hal_get_stack_pointer(void);

/* DOS file I/O HAL (INT 21h 3Ch/3Dh/3Eh/3Fh/40h/42h/43h/44h/02h) */
extern int16_t seg005_hal_dos_open(const uint8_t *filename, uint8_t mode_byte, uint16_t *out_error);
extern int16_t seg005_hal_dos_create(const uint8_t *filename, uint16_t attributes, uint16_t *out_error);
extern int16_t seg005_hal_dos_close(int16_t handle);
extern int16_t seg005_hal_dos_read(int16_t handle, uint8_t *buffer, uint16_t count);
extern int16_t seg005_hal_dos_write(int16_t handle, const uint8_t *buffer, uint16_t count);
extern int32_t seg005_hal_dos_seek(int16_t handle, int32_t offset, uint8_t origin);
extern int16_t seg005_hal_dos_get_attr(const uint8_t *filename, uint16_t *out_attr);
extern int16_t seg005_hal_dos_set_attr(const uint8_t *filename, uint16_t attr);
extern int16_t seg005_hal_dos_ioctl_get_devinfo(int16_t handle, uint16_t *out_devinfo);
extern int16_t seg005_hal_dos_access(const uint8_t *filename, uint16_t mode);
extern void seg005_hal_dos_putch(uint8_t ch);

/* DOS memory, MCB, process, and overlay HAL (INT 21h 1Ah/25h/29h/30h/48h/49h/4Ah/4Bh/4Ch/52h/67h) */
extern uint16_t seg005_hal_dos_probe_max_paragraphs(void);
extern int16_t seg005_hal_dos_alloc_paragraphs(uint16_t paragraphs, uint16_t *out_segment);
extern int16_t seg005_hal_dos_free_segment(uint16_t segment);
extern int16_t seg005_hal_dos_resize_block(uint16_t segment, uint16_t paragraphs, uint16_t *out_max_paras);
extern uint16_t seg005_hal_dos_alloc_chain(uint16_t requested_paragraphs);
extern void seg005_hal_dos_free_chain(uint16_t segment);
extern uint16_t seg005_hal_dos_get_version(void);
extern void seg005_hal_dos_set_interrupt_vector(uint8_t vector, uint16_t seg, uint16_t off);
extern void seg005_hal_dos_set_handle_count(uint16_t count);
extern void seg005_hal_dos_set_dta(uint16_t seg, uint16_t off);
extern uint8_t seg005_hal_dos_parse_fcb(const uint8_t *cmd_tail, uint16_t psp_seg, uint16_t fcb_off);
extern void seg005_hal_dos_stamp_mcb_owner(uint16_t segment, const uint8_t owner_name[8]);
extern uint16_t seg005_hal_dos_walk_mcb_free_tail(uint16_t psp_segment, uint16_t *out_free_mcb);
extern void seg005_hal_dos_free_owned_mcbs(uint16_t psp_segment, uint16_t keep_env_segment);
extern int16_t seg005_hal_dos_load_overlay(const uint8_t *filename, uint16_t load_segment, uint16_t reloc_segment);
extern int16_t seg005_hal_dos_exec_child(uint16_t exec_mode, const uint8_t *path, uint16_t env_seg, const uint8_t *cmd_tail, uint16_t child_seg);
extern void seg005_hal_dos_print_and_abort(const uint8_t *message);
extern void seg005_hal_crt_flush_before_exec(void);

/* Driver dispatch and sound output HAL */
extern int16_t seg005_hal_dispatch_driver_entry(uint16_t vector_index, uint16_t argument);
extern uint32_t seg005_hal_sound_output_write(struct CrtStream *stream, const uint8_t *source, uint16_t count);

/* XMS & EMS driver HAL (INT 2Fh / INT 67h / XMS far entry) */
extern uint8_t seg005_hal_xms_installed(void);
extern void seg005_hal_xms_get_entry(uint16_t *out_off, uint16_t *out_seg);
extern uint16_t seg005_hal_xms_get_version(void);
extern uint8_t seg005_hal_xms_query_largest_umb(uint16_t *out_paragraphs, uint8_t *out_error_code);
extern uint8_t seg005_hal_xms_alloc_umb(uint16_t paragraphs, uint16_t *out_segment);
extern uint8_t seg005_hal_xms_free_umb(uint16_t handle);
extern uint16_t seg005_hal_xms_query_free_kb(uint8_t *out_error_code);
extern uint8_t seg005_hal_xms_alloc_emb(uint16_t size_kb, uint16_t *out_handle);
extern void seg005_hal_xms_free_emb(uint16_t handle);
extern uint8_t seg005_hal_ems_present(void);
extern uint16_t seg005_hal_ems_get_free_pages(void);
extern uint8_t seg005_hal_ems_alloc_pages(uint16_t page_count, uint16_t *out_handle);
extern void seg005_hal_ems_release_handle(uint16_t handle);
extern uint8_t seg005_hal_ems_chain_original(uint16_t ax, uint16_t bx, uint16_t dx);

/* VROOMM overlay runtime HAL */
extern void seg005_hal_vroomm_build_tables(void);
extern void seg005_hal_vroomm_heap_grow(uint16_t paragraphs);
extern int16_t seg005_hal_vroomm_heap_shrink(uint16_t paragraphs);
extern void seg005_hal_vroomm_decay_lru(void);
extern void seg005_hal_vroomm_release_slot(uint16_t overlay_id);
extern uint16_t seg005_hal_vroomm_load_slot_from_cache(uint16_t overlay_id, uint16_t use_xms);
extern uint16_t seg005_hal_vroomm_load_slot_from_disk(uint16_t overlay_id, int16_t file_handle);
extern void seg005_hal_vroomm_relocate_slot(uint16_t overlay_id, uint16_t load_segment);
extern uint16_t seg005_hal_vroomm_init_swap_pool(uint16_t env_seg, uint16_t pool_paras);
extern void seg005_hal_game_main(void);

/* ============================================================================
 * Forward declarations for intra-segment helpers
 * ============================================================================ */

static uint8_t *seg005_heap_first_fit_scan(struct HeapNearDescriptor *arena, uint8_t *limit, uint16_t request_bytes);
static uint8_t *seg005_malloc(uint16_t requested_bytes);
static uint16_t seg005_dos_filter_create_attr(uint16_t create_attr);
static int16_t seg005_dos_open_file_core(const uint8_t *filename, uint16_t access_mode, uint16_t creation_attributes, uint8_t sharing_mode);
uint16_t heap_sbrk(int16_t paragraph_delta);
int16_t heap_sbrk_resize(int16_t delta_paragraphs);
void unwind_saved_frames(const uint16_t *target_sp_ptr);

/* ============================================================================
 * Small portable string and little-endian byte helpers
 * ============================================================================ */

static uint16_t seg005_strlen(const uint8_t *s) {
    uint16_t n = 0;
    if (s == 0) {
        return 0;
    }
    while (s[n] != 0) {
        ++n;
    }
    return n;
}

static const uint8_t *seg005_strchr(const uint8_t *s, uint8_t ch) {
    if (s == 0) {
        return 0;
    }
    while (*s != 0) {
        if (*s == ch) {
            return s;
        }
        ++s;
    }
    return (ch == 0) ? s : 0;
}

static const uint8_t *seg005_strrchr(const uint8_t *s, uint8_t ch) {
    const uint8_t *last = 0;
    if (s == 0) {
        return 0;
    }
    while (*s != 0) {
        if (*s == ch) {
            last = s;
        }
        ++s;
    }
    return (ch == 0) ? s : last;
}

static uint16_t seg005_load_u16_le(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static void seg005_store_u16_le(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)(value >> 8);
}

/* ============================================================================
 * 1. Near-heap arena allocator & statistics
 *    (heap_scan_and_remainder.casm, heap_alloc_far_override.casm,
 *     heap_free_block.casm, heap_alloc_near.casm, dos_open_file.casm tail)
 * ============================================================================ */

/* First-fit coalescing scanner for Borland's 2-byte-header near heap (0x0FAF2).
 * Each block has a 2-byte header immediately before the payload:
 *   bit 0 == 1 -> free block, payload size = header - 1
 *   bit 0 == 0 -> allocated block, payload size = header
 *   0xFFFE     -> end-of-arena sentinel */
static uint8_t *seg005_heap_first_fit_scan(struct HeapNearDescriptor *arena, uint8_t *limit, uint16_t request_bytes) {
    uint16_t aligned_req = (uint16_t)((request_bytes + 1u) & 0xFFFEu);
    uint8_t *scan_start = arena->rover;
    uint8_t *scan_end = limit;
    int pass;

    for (pass = 0; pass < 2; ++pass) {
        uint8_t *cursor = scan_start;
        if (pass == 1) {
            if (arena->base == arena->rover) {
                break;
            }
            cursor = arena->base;
            scan_end = arena->rover;
        }

        while (cursor < scan_end) {
            uint16_t header = seg005_load_u16_le(cursor);
            uint8_t *payload = cursor + 2;

            if (header == 0xFFFEu) {
                break;
            }
            if ((header & 1u) == 0u) {
                /* Allocated block: skip payload. */
                cursor = payload + header;
                continue;
            }

            /* Free block: coalesce consecutive free blocks until large enough. */
            uint16_t free_size = (uint16_t)(header - 1u);
            uint8_t *block_start = cursor;
            uint8_t *probe = payload;

            while (free_size < aligned_req) {
                uint8_t *next_hdr_ptr = probe + free_size;
                uint16_t next_hdr;
                if (next_hdr_ptr >= scan_end) {
                    cursor = next_hdr_ptr;
                    goto next_scan_iteration;
                }
                next_hdr = seg005_load_u16_le(next_hdr_ptr);
                if (next_hdr == 0xFFFEu || (next_hdr & 1u) == 0u) {
                    cursor = next_hdr_ptr + 2 + ((next_hdr == 0xFFFEu) ? 0u : next_hdr);
                    goto next_scan_iteration;
                }
                /* Absorb next free block including its 2-byte header. */
                free_size = (uint16_t)(free_size + (next_hdr - 1u) + 2u);
                seg005_store_u16_le(block_start, (uint16_t)(free_size | 1u));
            }

            /* Found a large enough free block: mark allocated and split remainder. */
            seg005_store_u16_le(block_start, aligned_req);
            if (free_size > aligned_req) {
                uint16_t rem_total = (uint16_t)(free_size - aligned_req);
                seg005_store_u16_le(payload + aligned_req, (uint16_t)(rem_total - 1u));
            }
            arena->rover = payload + aligned_req;
            return payload;

        next_scan_iteration:
            ;
        }
    }

    arena->rover = arena->base;
    return 0;
}

static uint8_t *seg005_malloc(uint16_t requested_bytes) {
    uint8_t *ptr;
    if (requested_bytes > (uint16_t)(0xFFE8u)) {
        return 0;
    }
    ptr = seg005_heap_first_fit_scan(&heap_near_descriptor[0], seg005_heap_limit, requested_bytes);
    if (ptr != 0) {
        return ptr;
    }
    if (seg005_hal_near_sbrk(requested_bytes) < 0) {
        return 0;
    }
    return seg005_heap_first_fit_scan(&heap_near_descriptor[0], seg005_heap_limit, requested_bytes);
}

/* Borland RTL near-heap statistics walker (0x0F696). */
uint16_t heap_scan_stats(uint16_t alloc_size, uint16_t *out_largest, uint16_t *out_total) {
    struct HeapNearDescriptor *arena = &heap_near_descriptor[0];
    uint8_t *cursor;
    uint16_t largest = 0;
    uint16_t total_free = 0;
    uint16_t fit_count = 0;
    uint16_t rounded_size = alloc_size;

    /* Trigger full coalescing pass with sentinel request size 0xFFFE. */
    (void)seg005_heap_first_fit_scan(arena, seg005_heap_limit, 0xFFFEu);

    if (rounded_size != 0xFFFFu) {
        rounded_size = (uint16_t)((rounded_size + 3u) & 0xFFFEu);
    }

    cursor = arena->base;
    while (cursor != 0) {
        uint16_t header = seg005_load_u16_le(cursor);
        cursor += 2;
        if ((header & 1u) != 0u) {
            uint16_t free_bytes = (uint16_t)(header - 1u);
            total_free = (uint16_t)(total_free + free_bytes);
            if (free_bytes >= largest) {
                largest = free_bytes;
            }
            if (rounded_size != 0xFFFFu && rounded_size != 0u) {
                fit_count = (uint16_t)(fit_count + (free_bytes / rounded_size));
            }
            cursor += free_bytes;
        } else {
            if (header == 0xFFFEu) {
                break;
            }
            cursor += header;
        }
    }

    if (out_largest != 0) {
        *out_largest = largest;
    }
    if (out_total != 0) {
        *out_total = total_free;
    }
    return fit_count;
}

/* Returns usable bytes remaining in the current heap block (0x0F6E0). */
uint16_t heap_available_bytes(const uint16_t *descriptor) {
    uint16_t usable = (uint16_t)(descriptor[-1] - 2u);
    uint16_t threshold = (uint16_t)(descriptor[2] - 1u);
    if (usable <= threshold) {
        return 0;
    }
    return (uint16_t)(usable - threshold);
}

/* Near-heap allocation with temporary 1KB minimum sbrk granularity override (0x0F8AC). */
uint8_t *heap_alloc_far_override(uint16_t requested_bytes) {
    uint16_t old_limit = seg005_heap_min_block_size;
    uint8_t *result;

    seg005_heap_min_block_size = 0x0400u;
    result = seg005_malloc(requested_bytes);
    seg005_heap_min_block_size = old_limit;

    if (result == 0) {
        seg005_hal_crt_alloc_error(old_limit);
    }
    return result;
}

/* Borland RTL near-heap free(): sets bit 0 of 2-byte arena header and updates rover (0x0FE14). */
void heap_free_block(uint8_t *user_pointer) {
    struct HeapNearDescriptor *arena = &heap_near_descriptor[0];
    uint8_t *header_ptr;

    if (user_pointer == 0 || arena->base >= user_pointer) {
        return;
    }
    header_ptr = user_pointer - 2;
    *header_ptr |= 1u;
    if (header_ptr < arena->rover) {
        arena->rover = header_ptr;
    }
}

/* Borland RTL near-heap malloc() entry returning near offset (0x0FE35). */
int16_t crt_heap_alloc_near_body(uint16_t requested_bytes) {
    uint8_t *ptr = seg005_malloc(requested_bytes);
    if (ptr == 0) {
        return 0;
    }
    return (int16_t)seg005_hal_near_offset_of(ptr);
}

/* Borland RTL stackavail() helper embedded after dos_open_file (0x0FAD2). */
uint16_t seg005_crt_stackavail(void) {
    uint16_t sp = seg005_hal_get_stack_pointer();
    if (seg005_crt_stack_limit >= sp) {
        return 0;
    }
    return (uint16_t)(sp - seg005_crt_stack_limit);
}

/* ============================================================================
 * 2. Integer-to-ASCII conversion (int_to_string.casm, 0x0F6F6)
 * ============================================================================ */

uint8_t *seg005_int_to_string(uint32_t value, uint8_t *buffer, uint16_t radix, uint8_t is_signed) {
    uint8_t *out = buffer;
    uint8_t *digits_start;
    uint8_t *left;
    uint8_t *right;

    if (radix < 2u) {
        radix = 10u;
    }
    if (is_signed != 0u && radix == 10u && (int32_t)value < 0) {
        *out++ = (uint8_t)'-';
        value = (uint32_t)(-(int32_t)value);
    }

    digits_start = out;
    do {
        uint32_t rem = value % (uint32_t)radix;
        uint8_t ch = (uint8_t)(rem + (uint32_t)'0');
        value /= (uint32_t)radix;
        if (ch > (uint8_t)'9') {
            ch = (uint8_t)(ch + 0x27u); /* 'a' - ('9' + 1) */
        }
        *out++ = ch;
    } while (value != 0u);

    *out = 0;

    /* Reverse generated digits in place. */
    left = digits_start;
    right = out - 1;
    while (left < right) {
        uint8_t tmp = *left;
        *left++ = *right;
        *right-- = tmp;
    }
    return buffer;
}

int16_t int_to_string(void) {
    uint8_t *res = seg005_int_to_string(
        seg005_int_to_string_ctx.value,
        seg005_int_to_string_ctx.buffer,
        seg005_int_to_string_ctx.radix,
        seg005_int_to_string_ctx.is_signed
    );
    return (int16_t)seg005_hal_near_offset_of(res);
}

/* ============================================================================
 * 3. FILE* buffer init and low-level DOS file open/create
 *    (file_buffer_init.casm, dos_open_file_ext.casm, dos_open_file.casm)
 * ============================================================================ */

/* Allocates a 512-byte stream buffer or falls back to 1-byte unbuffered mode (0x0F8D2). */
uint8_t *file_buffer_init(struct CrtStream *input_stream) {
    struct CrtBufferInfo *info = &crt_buffer_info[input_stream - crt_streams];
    uint8_t *buffer = seg005_malloc(512u);

    if (buffer != 0) {
        input_stream->flags |= 0x08u;
        info->size = 512u;
    } else {
        input_stream->flags |= 0x04u;
        info->size = 1u;
        buffer = &info->single_byte;
    }

    input_stream->current = buffer;
    input_stream->base = buffer;
    input_stream->remaining = 0;
    return buffer;
}

/* Apply process umask (DS:0x27AE) to creation permissions (0x0FAC1). */
static uint16_t seg005_dos_filter_create_attr(uint16_t create_attr) {
    uint16_t effective = (uint16_t)((~seg005_crt_umask) & create_attr);
    return ((effective & 0x0080u) == 0u) ? 0x0001u : 0x0000u;
}

/* Core Borland RTL low-level open/create/truncate/Ctrl-Z/IOCTL implementation (0x0F930). */
static int16_t seg005_dos_open_file_core(
    const uint8_t *filename,
    uint16_t access_mode,
    uint16_t creation_attributes,
    uint8_t sharing_mode
) {
    uint8_t device_flags = 0;
    uint8_t opened_existing = 0;
    uint16_t dos_err = 0;
    uint16_t file_attr = 0;
    uint16_t create_dos_attr = 0;
    uint8_t handle_flags = 0;
    int16_t handle;

    if ((access_mode & 0x8000u) == 0u) {
        if ((access_mode & 0x4000u) != 0u || (seg005_crt_fmode_flags & 0x80u) == 0u) {
            device_flags = 0x80u; /* Text mode */
        }
    }

    /* Attempt INT 21h/3Dh open of existing file. */
    handle = seg005_hal_dos_open(filename, (uint8_t)((access_mode & 0x03u) | sharing_mode), &dos_err);
    if (handle < 0) {
        if (dos_err != 2u || (access_mode & 0x0100u) == 0u) {
            return seg005_hal_crt_set_dos_errno(dos_err);
        }

        /* O_CREAT path: compute DOS attribute and create via INT 21h/3Ch. */
        opened_existing = 0;
        create_dos_attr = seg005_dos_filter_create_attr(creation_attributes);
        creation_attributes = create_dos_attr;
        if (sharing_mode != 0u || (access_mode & 0x0002u) == 0u) {
            create_dos_attr &= (uint16_t)(~0x0001u);
        }

    create_new_file:
        handle = seg005_hal_dos_create(filename, create_dos_attr, &dos_err);
        if (handle < 0) {
            return seg005_hal_crt_set_dos_errno(dos_err);
        }

        /* Reopen with requested access/sharing mode when required. */
        if (sharing_mode != 0u || (access_mode & 0x0002u) == 0u) {
            seg005_hal_dos_close(handle);
            handle = seg005_hal_dos_open(filename, (uint8_t)((access_mode & 0x03u) | sharing_mode), &dos_err);
            if (handle < 0) {
                return seg005_hal_crt_set_dos_errno(dos_err);
            }
            if ((opened_existing & 1u) == 0u && (creation_attributes & 0x0001u) != 0u) {
                create_dos_attr |= 0x0001u;
                if (seg005_hal_dos_set_attr(filename, create_dos_attr) < 0) {
                    return seg005_hal_crt_set_dos_errno(seg005_crt_dos_errno);
                }
            }
        }
    } else {
        /* Opened an existing file: enforce O_CREAT|O_EXCL. */
        if ((access_mode & 0x0500u) == 0x0500u) {
            seg005_hal_dos_close(handle);
            return seg005_hal_crt_set_dos_errno(0x1100u);
        }

        opened_existing = 1;
        {
            uint16_t devinfo = 0;
            if (seg005_hal_dos_ioctl_get_devinfo(handle, &devinfo) >= 0 && (devinfo & 0x0080u) != 0u) {
                device_flags |= 0x40u;
            }
        }

        if ((device_flags & 0x40u) == 0u) {
            if ((access_mode & 0x0200u) != 0u) {
                /* O_TRUNC */
                if ((access_mode & 0x0003u) != 0u) {
                    seg005_hal_dos_write(handle, 0, 0u);
                } else {
                    seg005_hal_dos_close(handle);
                    seg005_hal_dos_get_attr(filename, &create_dos_attr);
                    goto create_new_file;
                }
            } else if ((device_flags & 0x80u) != 0u && (access_mode & 0x0002u) != 0u) {
                /* Text-mode read/write: strip trailing Ctrl-Z (0x1A) if present. */
                uint8_t trailing_byte = 0;
                seg005_hal_dos_seek(handle, -1, 2u);
                if (seg005_hal_dos_read(handle, &trailing_byte, 1u) > 0 && trailing_byte == 0x1Au) {
                    seg005_hal_dos_seek(handle, -1, 2u);
                    seg005_hal_dos_write(handle, 0, 0u);
                }
                seg005_hal_dos_seek(handle, 0, 0u);
            }
        }
    }

    /* Finalize handle table flags. */
    if ((device_flags & 0x40u) == 0u) {
        if (seg005_hal_dos_get_attr(filename, &file_attr) >= 0 && (file_attr & 0x0001u) != 0u) {
            handle_flags = 0x10u;
        }
        if ((access_mode & 0x0008u) != 0u) {
            handle_flags |= 0x20u; /* O_APPEND */
        }
    }

    if ((uint16_t)handle >= seg005_crt_dos_handle_limit) {
        seg005_hal_dos_close(handle);
        return seg005_hal_crt_set_dos_errno(0x1800u);
    }

    handle_flags |= device_flags | 0x01u;
    seg005_crt_handle_flags[(uint16_t)handle] = handle_flags;
    return handle;
}

/* Extended open entry with DOS 3.0+ sharing mode support (0x0F916). */
int16_t dos_open_file_ext(uint16_t filename_offset, uint16_t filename_segment, uint16_t sharing_mode, uint16_t access_mode) {
    uint8_t share_byte = (seg005_dos_version_major >= 3u) ? (uint8_t)(sharing_mode & 0xFFu) : 0u;
    const uint8_t *filename = seg005_hal_resolve_far_ptr(filename_offset, filename_segment);
    return seg005_dos_open_file_core(filename, access_mode, 0u, share_byte);
}

/* Standard open entry with compatibility sharing mode (0x0F930). */
int16_t dos_open_file(uint16_t filename_offset, uint16_t access_mode, uint16_t creation_attributes) {
    const uint8_t *filename = seg005_hal_resolve_near_ptr(filename_offset);
    return seg005_dos_open_file_core(filename, access_mode, creation_attributes, 0u);
}

/* ============================================================================
 * 4. PATH search, extension probing, command-block builder, and DOS EXEC
 *    (search_path_for_file.casm, find_file_with_extension.casm,
 *     load_executable.casm, build_exec_command_block, dos_exec_program.casm,
 *     dos_load_overlay.casm)
 * ============================================================================ */

/* Search PATH environment directories for an executable/file (0x0F756). */
int16_t search_path_for_file(uint16_t filename_offset, uint16_t open_mode, uint16_t open_flags) {
    const uint8_t *filename = seg005_hal_resolve_near_ptr(filename_offset);
    uint8_t *path_env;
    const uint8_t *path_cursor;
    uint8_t *path_buffer = 0;

    (void)find_file_with_extension(filename_offset, open_mode, open_flags);
    if (seg005_crt_errno != 2u) {
        return -1;
    }

    /* Do not search PATH if filename already contains a separator or drive letter. */
    if (seg005_strchr(filename, (uint8_t)'\\') != 0 || seg005_strchr(filename, (uint8_t)'/') != 0) {
        return -1;
    }
    if (filename != 0 && filename[0] != 0 && filename[1] == (uint8_t)':') {
        return -1;
    }

    path_env = crt_getenv(seg005_path_env_name);
    if (path_env == 0) {
        return -1;
    }

    path_buffer = seg005_malloc(0x0104u);
    if (path_buffer == 0) {
        return -1;
    }

    path_cursor = path_env;
    while (*path_cursor != 0) {
        uint16_t pos = 0;
        uint16_t dir_len;
        uint16_t file_len;

        while (*path_cursor != 0 && *path_cursor != (uint8_t)';' && pos < 0x0102u) {
            path_buffer[pos++] = *path_cursor++;
        }
        path_buffer[pos] = 0;

        if (pos > 0 && path_buffer[pos - 1u] != (uint8_t)'\\' && path_buffer[pos - 1u] != (uint8_t)'/') {
            crt_strcat(path_buffer, seg005_path_separator);
        }

        dir_len = seg005_strlen(path_buffer);
        file_len = seg005_strlen(filename);
        if ((uint16_t)(dir_len + file_len) >= 0x0104u) {
            break;
        }

        crt_strcat(path_buffer, (uint8_t *)filename);
        (void)find_file_with_extension(seg005_hal_near_offset_of(path_buffer), open_mode, open_flags);

        if (seg005_crt_errno != 2u) {
            int is_unc = ((path_buffer[0] == (uint8_t)'\\' || path_buffer[0] == (uint8_t)'/') &&
                          (path_buffer[1] == (uint8_t)'\\' || path_buffer[1] == (uint8_t)'/'));
            if (!is_unc) {
                break;
            }
        }

        if (*path_cursor == 0) {
            break;
        }
        ++path_cursor;
    }

    heap_free_block(path_buffer);
    return -1;
}

/* Locate file extension or probe .BAT/.EXE/.COM variants before loading (0x0FD02). */
int16_t find_file_with_extension(uint16_t filename_offset, uint16_t argument_2, uint16_t argument_3) {
    const uint8_t *filename = seg005_hal_resolve_near_ptr(filename_offset);
    const uint8_t *last_back = seg005_strrchr(filename, (uint8_t)'\\');
    const uint8_t *last_fwd = seg005_strrchr(filename, (uint8_t)'/');
    const uint8_t *base_part;
    const uint8_t *dot;
    uint8_t *variant_buf;
    uint16_t base_len;
    int16_t result = -1;
    int16_t ext_idx;

    if (last_fwd == 0) {
        base_part = (last_back != 0) ? last_back : filename;
    } else if (last_back == 0 || last_fwd > last_back) {
        base_part = last_fwd;
    } else {
        base_part = last_back;
    }

    dot = seg005_strchr(base_part, (uint8_t)'.');
    if (dot != 0) {
        uint16_t load_mode = (uint16_t)crt_stricmp((uint8_t *)dot, seg005_file_extensions[0]);
        return load_executable(filename_offset, argument_2, argument_3, load_mode);
    }

    base_len = seg005_strlen(filename);
    variant_buf = seg005_malloc((uint16_t)(base_len + 5u));
    if (variant_buf == 0) {
        return -1;
    }

    crt_strcpy(variant_buf, (uint8_t *)filename);
    for (ext_idx = 2; ext_idx >= 0; --ext_idx) {
        crt_strcpy(variant_buf + base_len, seg005_file_extensions[ext_idx]);
        if (seg005_hal_dos_access(variant_buf, 0u) != -1) {
            result = load_executable(
                seg005_hal_near_offset_of(variant_buf),
                argument_2,
                argument_3,
                (uint16_t)ext_idx
            );
            break;
        }
    }

    heap_free_block(variant_buf);
    return result;
}

/* Build environment block, inherited handle string, and DOS command tail (0x0FE5E). */
int16_t build_exec_command_block(
    uint16_t argument_vector,
    uint16_t environment_vector,
    uint16_t allocation_out,
    uint16_t environment_out,
    uint16_t command_tail_out,
    uint16_t program_name,
    uint16_t extra_argument
) {
    uint8_t *env_vec_raw = (environment_vector != 0u)
        ? seg005_hal_resolve_near_ptr(environment_vector)
        : 0;
    uint8_t *arg_vec_raw = seg005_hal_resolve_near_ptr(argument_vector);
    uint8_t *alloc_out_ptr = seg005_hal_resolve_near_ptr(allocation_out);
    uint8_t *env_out_ptr = seg005_hal_resolve_near_ptr(environment_out);
    uint8_t *cmd_tail = seg005_hal_resolve_near_ptr(command_tail_out);
    const uint8_t *prog_name_str = (program_name != 0u) ? seg005_hal_resolve_near_ptr(program_name) : 0;
    const uint8_t *extra_arg_str = (extra_argument != 0u) ? seg005_hal_resolve_near_ptr(extra_argument) : 0;

    uint16_t total_size = 0;
    uint16_t handle_count = 0;
    uint16_t old_min_block;
    uint8_t *alloc_block;
    uint8_t *env_cursor;
    uint16_t env_aligned_off;
    uint16_t tail_len = 0;
    uint8_t *tail_cursor;
    uint16_t idx;

    /* 1. Sum environment string lengths. */
    if (env_vec_raw != 0) {
        idx = 0;
        while (total_size <= 0x7FFFu) {
            uint16_t str_off = seg005_load_u16_le(env_vec_raw + (uint16_t)(idx * 2u));
            if (str_off == 0u) {
                break;
            }
            total_size = (uint16_t)(total_size + seg005_strlen(seg005_hal_resolve_near_ptr(str_off)) + 1u);
            ++idx;
        }
    } else if (seg005_crt_environ != 0) {
        idx = 0;
        while (seg005_crt_environ[idx] != 0 && total_size <= 0x7FFFu) {
            total_size = (uint16_t)(total_size + seg005_strlen(seg005_crt_environ[idx]) + 1u);
            ++idx;
        }
    }

    /* 2. Account for inherited open file handle table (;C_FILE_INFO=). */
    if (seg005_crt_inherit_handles != 0u) {
        handle_count = seg005_crt_dos_handle_limit;
        while (handle_count > 0u && seg005_crt_handle_flags[handle_count - 1u] == 0u) {
            --handle_count;
        }
        if (handle_count > 0u) {
            total_size = (uint16_t)(total_size + ((handle_count + 7u) << 1));
        }
    }

    /* 3. Account for trailing program path and terminating NUL. */
    if (prog_name_str != 0) {
        total_size = (uint16_t)(total_size + seg005_strlen(prog_name_str) + 3u);
    }
    ++total_size;

    if (total_size > 0x7FFFu) {
        seg005_crt_errno = 7u;
        seg005_crt_dos_errno = 0x0Au;
        return -1;
    }

    /* 4. Allocate environment buffer with 16-byte alignment slack. */
    old_min_block = seg005_heap_min_block_size;
    seg005_heap_min_block_size = 0x0010u;
    alloc_block = seg005_malloc((uint16_t)(total_size + 15u));
    seg005_heap_min_block_size = old_min_block;

    if (alloc_block == 0) {
        seg005_crt_errno = 0x0Cu;
        seg005_crt_dos_errno = 0x08u;
        return -1;
    }

    {
        uint16_t alloc_off = seg005_hal_near_offset_of(alloc_block);
        env_aligned_off = (uint16_t)((alloc_off + 15u) & 0xFFF0u);
        seg005_store_u16_le(alloc_out_ptr, alloc_off);
        seg005_store_u16_le(env_out_ptr, env_aligned_off);
        env_cursor = alloc_block + (uint16_t)(env_aligned_off - alloc_off);
    }

    /* 5. Copy environment strings. */
    if (env_vec_raw != 0) {
        idx = 0;
        for (;;) {
            uint16_t str_off = seg005_load_u16_le(env_vec_raw + (uint16_t)(idx * 2u));
            const uint8_t *s;
            uint16_t len;
            if (str_off == 0u) {
                break;
            }
            s = seg005_hal_resolve_near_ptr(str_off);
            len = seg005_strlen(s);
            casm_memcpy_bytes(env_cursor, s, (uint16_t)(len + 1u));
            env_cursor += (len + 1u);
            ++idx;
        }
    } else if (seg005_crt_environ != 0) {
        idx = 0;
        while (seg005_crt_environ[idx] != 0) {
            uint16_t len = seg005_strlen(seg005_crt_environ[idx]);
            casm_memcpy_bytes(env_cursor, seg005_crt_environ[idx], (uint16_t)(len + 1u));
            env_cursor += (len + 1u);
            ++idx;
        }
    }

    /* 6. Encode inherited handle flags as two 'A'-based hex nibbles per handle. */
    if (handle_count > 0u) {
        uint16_t prefix_len = seg005_strlen(seg005_crt_env_file_info_prefix);
        casm_memcpy_bytes(env_cursor, seg005_crt_env_file_info_prefix, prefix_len);
        env_cursor += prefix_len;
        for (idx = 0; idx < handle_count; ++idx) {
            uint8_t flags = seg005_crt_handle_flags[idx];
            *env_cursor++ = (uint8_t)(((flags >> 4) & 0x0Fu) + (uint8_t)'A');
            *env_cursor++ = (uint8_t)((flags & 0x0Fu) + (uint8_t)'A');
        }
        *env_cursor++ = 0;
    }

    *env_cursor++ = 0;
    if (prog_name_str != 0) {
        uint16_t len = seg005_strlen(prog_name_str);
        *env_cursor++ = 0x01u;
        *env_cursor++ = 0x00u;
        casm_memcpy_bytes(env_cursor, prog_name_str, (uint16_t)(len + 1u));
    }

    /* 7. Build DOS PSP command tail (length byte, text, trailing CR). */
    tail_cursor = cmd_tail + 1;
    if (extra_arg_str != 0) {
        uint16_t p_len = seg005_strlen(seg005_cmd_switch_prefix);
        uint16_t e_len = seg005_strlen(extra_arg_str);
        casm_memcpy_bytes(tail_cursor, seg005_cmd_switch_prefix, p_len);
        tail_cursor += p_len;
        casm_memcpy_bytes(tail_cursor, extra_arg_str, e_len);
        tail_cursor += e_len;
        if (tail_cursor >= cmd_tail + 5) {
            tail_cursor -= 4;
            tail_len = (uint16_t)(tail_cursor - (cmd_tail + 1));
        }
    }

    if (arg_vec_raw != 0 && seg005_load_u16_le(arg_vec_raw) != 0u) {
        if (seg005_load_u16_le(arg_vec_raw + 2) != 0u) {
            *tail_cursor++ = (uint8_t)' ';
            ++tail_len;
        }
        idx = 1;
        for (;;) {
            uint16_t arg_off = seg005_load_u16_le(arg_vec_raw + (uint16_t)(idx * 2u));
            const uint8_t *arg_str;
            uint16_t arg_len;
            if (arg_off == 0u) {
                break;
            }
            arg_str = seg005_hal_resolve_near_ptr(arg_off);
            arg_len = seg005_strlen(arg_str);
            if ((uint16_t)(tail_len + arg_len) > 0x007Du) {
                seg005_crt_errno = 7u;
                seg005_crt_dos_errno = 0x0Au;
                heap_free_block(alloc_block);
                return -1;
            }
            casm_memcpy_bytes(tail_cursor, arg_str, arg_len);
            tail_cursor += arg_len;
            tail_len = (uint16_t)(tail_len + arg_len);
            ++idx;
            if (seg005_load_u16_le(arg_vec_raw + (uint16_t)(idx * 2u)) != 0u) {
                *tail_cursor++ = (uint8_t)' ';
                ++tail_len;
            }
        }
    }

    *tail_cursor = 0x0Du;
    cmd_tail[0] = (uint8_t)tail_len;
    return (int16_t)total_size;
}

/* Load and validate MZ/COM executable header, build EXEC block, and launch (0x0FB6E). */
int16_t load_executable(uint16_t filename_offset, uint16_t argument_2, uint16_t argument_3, uint16_t load_mode) {
    uint8_t cmd_tail_buf[142];
    uint8_t mz_raw[24];
    uint16_t alloc_off = 0;
    uint16_t env_off = 0;
    uint16_t exec_mode = 1u; /* 1 = COM/non-MZ, 0 = MZ EXE */
    uint16_t target_off = filename_offset;
    uint16_t env_size = 0;
    int16_t handle;
    int32_t file_size;
    uint16_t file_paragraphs;
    uint16_t sig;
    uint16_t pages;
    uint16_t hdr_paras;
    uint16_t min_extra;
    uint16_t requested_paras;
    uint16_t exec_word_14;
    uint16_t exec_word_16;
    uint16_t exec_word_18;
    uint16_t exec_word_1a;
    int16_t status;

    if (load_mode == 0u) {
        uint8_t *comspec = crt_getenv(seg005_comspec_env_name);
        if (comspec == 0) {
            seg005_crt_errno = 8u;
            return -1;
        }
        target_off = seg005_hal_near_offset_of(comspec);
        status = build_exec_command_block(
            argument_2,
            argument_3,
            seg005_hal_near_offset_of(&alloc_off),
            seg005_hal_near_offset_of(&env_off),
            seg005_hal_near_offset_of(cmd_tail_buf),
            target_off,
            filename_offset
        );
        if (status == -1) {
            return -1;
        }
        env_size = (uint16_t)status;
    }

    handle = dos_open_file(target_off, 0x8000u, 0x0020u);
    if (handle == -1) {
        if (alloc_off != 0u) {
            heap_free_block(seg005_hal_resolve_near_ptr(alloc_off));
        }
        return -1;
    }

    if (seg005_hal_dos_read(handle, mz_raw, 24u) == -1) {
        crt_dos_close_handle((uint16_t)handle);
        if (alloc_off != 0u) {
            heap_free_block(seg005_hal_resolve_near_ptr(alloc_off));
        }
        seg005_crt_errno = 8u;
        seg005_crt_dos_errno = 0x0Bu;
        return -1;
    }

    file_size = seg005_hal_dos_seek(handle, 0, 2u);
    file_paragraphs = (uint16_t)(((uint32_t)(file_size + 15)) >> 4);
    crt_dos_close_handle((uint16_t)handle);

    sig = seg005_load_u16_le(mz_raw + 0);
    if (sig == 0x4D5Au || sig == 0x5A4Du) {
        exec_mode = 0u;
    }

    if (load_mode != 0u) {
        status = build_exec_command_block(
            argument_2,
            argument_3,
            seg005_hal_near_offset_of(&alloc_off),
            seg005_hal_near_offset_of(&env_off),
            seg005_hal_near_offset_of(cmd_tail_buf),
            target_off,
            0u
        );
        if (status == -1) {
            return -1;
        }
        env_size = (uint16_t)status;
    }

    pages = seg005_load_u16_le(mz_raw + 4);
    hdr_paras = seg005_load_u16_le(mz_raw + 8);
    min_extra = seg005_load_u16_le(mz_raw + 10);
    exec_word_14 = seg005_load_u16_le(mz_raw + 14); /* initial SS */
    exec_word_16 = seg005_load_u16_le(mz_raw + 16); /* initial SP */
    exec_word_18 = seg005_load_u16_le(mz_raw + 20); /* initial IP */
    exec_word_1a = seg005_load_u16_le(mz_raw + 22); /* initial CS */
    requested_paras = (uint16_t)(((uint16_t)(pages << 5)) - hdr_paras + min_extra);

    status = dos_exec_program(
        exec_mode,
        target_off,
        (uint16_t)(seg005_strlen(seg005_hal_resolve_near_ptr(target_off)) + 1u),
        seg005_hal_near_offset_of(cmd_tail_buf),
        env_off,
        env_size,
        requested_paras,
        exec_word_14,
        exec_word_16,
        exec_word_18,
        exec_word_1a,
        file_paragraphs
    );

    if (alloc_off != 0u) {
        heap_free_block(seg005_hal_resolve_near_ptr(alloc_off));
    }
    return status;
}

/* DOS INT 21h/4Bh EXEC / chain-loader lifecycle (0x100D6). */
int16_t dos_exec_program(
    uint16_t exec_mode,
    uint16_t exec_buffer_offset,
    uint16_t exec_buffer_length,
    uint16_t command_tail_offset,
    uint16_t environment_offset,
    uint16_t image_bytes,
    uint16_t requested_paragraphs,
    uint16_t exec_word_14,
    uint16_t exec_word_16,
    uint16_t exec_word_18,
    uint16_t exec_word_1a,
    uint16_t overlay_paragraphs
) {
    uint16_t avail_paras;
    uint16_t free_mcb = 0;
    uint16_t env_paras;
    uint16_t needed_paras;
    uint16_t child_env_seg = 0;
    uint16_t psp_seg = seg005_crt_psp_segment;
    uint16_t max_psp_paras = 0;
    const uint8_t *program_path = seg005_hal_resolve_near_ptr(exec_buffer_offset);
    const uint8_t *env_src = seg005_hal_resolve_near_ptr(environment_offset);
    const uint8_t *cmd_tail = seg005_hal_resolve_near_ptr(command_tail_offset);

    (void)exec_buffer_length;
    (void)exec_word_14;
    (void)exec_word_16;
    (void)exec_word_18;
    (void)exec_word_1a;

    /* 1. Probe conventional memory and walk MCB chain from PSP. */
    (void)seg005_hal_dos_probe_max_paragraphs();
    avail_paras = seg005_hal_dos_walk_mcb_free_tail(psp_seg, &free_mcb);
    seg005_exec_saved_mcb = free_mcb;

    if (seg005_dos_version_major <= 2u) {
        if (avail_paras < 0x0281u) {
            return seg005_hal_crt_set_dos_errno(8u);
        }
        avail_paras = (uint16_t)(avail_paras - 0x0281u);
    }

    /* 2. Verify memory sufficiency for environment + PSP + image. */
    env_paras = (uint16_t)((image_bytes + 15u) >> 4);
    if (avail_paras <= env_paras || (uint16_t)(avail_paras - env_paras) < 2u) {
        return seg005_hal_crt_set_dos_errno(8u);
    }
    avail_paras = (uint16_t)(avail_paras - env_paras - 2u);

    needed_paras = (exec_mode == 0u) ? requested_paragraphs : (uint16_t)(overlay_paragraphs + 1u);
    if (exec_mode != 0u && needed_paras == 0u) {
        return seg005_hal_crt_set_dos_errno(8u);
    }
    if ((uint32_t)needed_paras + 16u > 0xFFFFu || avail_paras < (uint16_t)(needed_paras + 16u)) {
        return seg005_hal_crt_set_dos_errno(8u);
    }

    /* 3. Allocate child environment block and copy environment bytes. */
    if (seg005_hal_dos_alloc_paragraphs(env_paras, &child_env_seg) < 0) {
        return seg005_hal_crt_set_dos_errno(8u);
    }
    seg005_exec_env_size = image_bytes;
    seg005_hal_write_seg_word(psp_seg, 0x002Cu, child_env_seg);
    {
        uint16_t i;
        for (i = 0; i < image_bytes; ++i) {
            seg005_hal_write_seg_byte(child_env_seg, i, env_src[i]);
        }
    }

    /* 4. Restore Ctrl-C vector, flush CRT streams, reset DOS 3.30+ handle count. */
    if (seg005_ctrlc_vector_seg != 0u) {
        seg005_hal_dos_set_interrupt_vector(0x23u, seg005_ctrlc_vector_seg, seg005_ctrlc_vector_off);
    }
    seg005_hal_crt_flush_before_exec();
    {
        uint16_t dos_ver = (uint16_t)(((uint16_t)seg005_dos_version_major << 8) | seg005_dos_version_minor);
        if (dos_ver >= 0x031Eu) {
            seg005_hal_dos_set_handle_count(20u);
        }
    }

    /* 5. Free other MCBs owned by current PSP and expand PSP block. */
    seg005_hal_dos_free_owned_mcbs(psp_seg, child_env_seg);
    (void)seg005_hal_dos_resize_block(psp_seg, 0xFFFFu, &max_psp_paras);
    if (seg005_hal_dos_resize_block(psp_seg, max_psp_paras, &max_psp_paras) < 0) {
        seg005_hal_dos_print_and_abort(seg005_exec_env_copy);
        return -1;
    }

    seg005_hal_write_seg_word(psp_seg, 0x0002u, (uint16_t)(psp_seg + max_psp_paras));
    seg005_exec_child_segment = (uint16_t)(psp_seg + 0x0010u);

    /* 6. Set DTA to PSP:0080, copy command tail, parse FCB1/FCB2, and exec. */
    seg005_hal_dos_set_dta(psp_seg, 0x0080u);
    {
        uint16_t copy_len = (uint16_t)((uint16_t)cmd_tail[0] + 2u);
        uint16_t i;
        for (i = 0; i < copy_len; ++i) {
            seg005_hal_write_seg_byte(psp_seg, (uint16_t)(0x0080u + i), cmd_tail[i]);
        }
    }
    (void)seg005_hal_dos_parse_fcb(cmd_tail + 1, psp_seg, 0x005Cu);
    (void)seg005_hal_dos_parse_fcb(cmd_tail + 1, psp_seg, 0x006Cu);

    return seg005_hal_dos_exec_child(exec_mode, program_path, child_env_seg, cmd_tail, seg005_exec_child_segment);
}

/* Load an overlay segment via DOS INT 21h/4Bh mode 03h and shrink to fit (0x1045A). */
int16_t dos_load_overlay(uint16_t filename_offset, uint16_t flags) {
    const uint8_t *filename = seg005_hal_resolve_near_ptr(filename_offset);
    uint16_t attr = 0;
    uint16_t max_paras;
    uint16_t block_paras;
    uint16_t load_segment = 0;
    uint16_t header_code;
    uint16_t header_extra;
    uint16_t needed_paras;
    uint16_t ignored_max = 0;

    /* 1. Attribute validation entry (0x1045A..0x10478). */
    if (seg005_hal_dos_get_attr(filename, &attr) < 0) {
        return seg005_hal_crt_set_dos_errno(seg005_crt_dos_errno);
    }
    if ((flags & 0x0002u) != 0u && (attr & 0x0001u) != 0u) {
        return seg005_hal_crt_set_dos_errno(0x0D00u);
    }

    /* 2. Allocate largest available conventional memory block (max - 2 paragraphs). */
    max_paras = seg005_hal_dos_probe_max_paragraphs();
    if (max_paras <= 2u) {
        return 0;
    }
    block_paras = (uint16_t)(max_paras - 2u);
    if (seg005_hal_dos_alloc_paragraphs(block_paras, &load_segment) < 0 || load_segment == 0u) {
        return 0;
    }

    /* 3. Stamp MCB owner name and load overlay via INT 21h/4Bh03. */
    seg005_hal_dos_stamp_mcb_owner(load_segment, seg005_overlay_mcb_owner);
    seg005_overlay_exec_load_seg = load_segment;
    seg005_overlay_exec_reloc_seg = load_segment;

    if (seg005_hal_dos_load_overlay(filename, load_segment, load_segment) < 0) {
        seg005_hal_dos_free_segment(load_segment);
        return 0;
    }

    /* 4. Read loaded overlay size from header (+0x2A, +0x2C) and shrink block. */
    header_code = seg005_hal_read_seg_word(load_segment, 0x002Au);
    header_extra = seg005_hal_read_seg_word(load_segment, 0x002Cu);
    needed_paras = (uint16_t)(header_code + (uint16_t)(((uint32_t)header_extra + 15u) >> 4) - load_segment + 8u);

    if (needed_paras > block_paras || seg005_hal_dos_resize_block(load_segment, needed_paras, &ignored_max) < 0) {
        seg005_hal_dos_free_segment(load_segment);
        return 0;
    }

    return (int16_t)load_segment;
}

/* ============================================================================
 * 5. Driver dispatch vectors, memory release, atexit, and device lookup
 *    (copy_interrupt_vectors.casm, free_dos_memory.casm, return_zero_far.casm,
 *     init_interrupt_vectors.casm, get_keyboard_mode.casm,
 *     keyboard_exit_dispatch.casm, atexit_register.casm, find_device_index.casm)
 * ============================================================================ */

/* Copy 5 driver entry offsets from a loaded segment into DS:0xA654 (0x10528). */
void seg005_copy_interrupt_vectors(uint16_t segment) {
    uint16_t i;
    driver_setup_flag = 0xFFu;
    if (segment == 0u) {
        return;
    }
    {
        uint16_t shared_word = seg005_hal_read_seg_word(segment, 0x0028u);
        for (i = 0; i < 5u; ++i) {
            uint16_t entry_off = seg005_hal_read_seg_word(segment, (uint16_t)(0x0032u + (i * 2u)));
            seg005_driver_vector_table[i * 2u] = entry_off;
            seg005_driver_vector_table[(i * 2u) + 1u] = shared_word;
        }
    }
}

int16_t copy_interrupt_vectors(int16_t arg_0) {
    seg005_copy_interrupt_vectors((uint16_t)arg_0);
    return 0;
}

/* Free DOS memory block and reset driver vectors to no-op stubs (0x10559). */
void seg005_free_dos_memory(uint16_t segment) {
    if (segment != 0u) {
        (void)seg005_hal_dos_free_segment(segment);
        init_interrupt_vectors();
    }
}

int16_t free_dos_memory(int16_t arg_0) {
    seg005_free_dos_memory((uint16_t)arg_0);
    return 0;
}

/* Initialize all 5 driver dispatch vectors at DS:0xA654 to return_zero_far (0x10576). */
void init_interrupt_vectors(void) {
    uint16_t i;
    for (i = 0; i < 5u; ++i) {
        seg005_driver_vector_table[i * 2u] = 0x0103u;       /* offset of return_zero_far */
        seg005_driver_vector_table[(i * 2u) + 1u] = 0x1047u; /* segment of return_zero_far */
    }
}

/* Primary vector 0 dispatch (0x10596). */
int16_t keyboard_exit_dispatch(void) {
    return seg005_hal_dispatch_driver_entry(0u, 0u);
}

/* Alternate entry (0x1059A): dispatches vector 1 or queues handler while atexit pending. */
int16_t seg005_keyboard_exit_dispatch_alt(uint16_t handler_offset) {
    if (atexit_pending_flag == 0u) {
        return seg005_hal_dispatch_driver_entry(1u, handler_offset);
    }
    return atexit_register(handler_offset);
}

/* Queue an exit/deferred handler into DS:0x26B4..0x26C3 (0x105B1). */
int16_t atexit_register(uint16_t handler_offset) {
    if (atexit_handler_count < 8u) {
        seg005_atexit_table[atexit_handler_count] = handler_offset;
        ++atexit_handler_count;
    }
    return (int16_t)handler_offset;
}

/* Mark deferred atexit/handler queueing active (0x105C1). */
void atexit_mark_pending(void) {
    atexit_pending_flag = 0xFFu;
}

/* Flush and invoke all queued handlers, then clear the table (0x105C7). */
int16_t atexit_dispatch(void) {
    uint16_t count = (uint16_t)atexit_handler_count;
    uint16_t i;

    atexit_pending_flag = 0u;
    for (i = 0; i < count; ++i) {
        (void)seg005_keyboard_exit_dispatch_alt(seg005_atexit_table[i]);
    }
    atexit_handler_count = 0u;
    return 0;
}

/* Vector 2/3/4 indirect jump thunks (0x105EF, 0x105F3, 0x105F7). */
int16_t seg005_dispatch_driver_slot(uint16_t slot_index, uint16_t arg) {
    return seg005_hal_dispatch_driver_entry(slot_index, arg);
}

/* Lookup slot type byte at offset +6 of matching entry in DS:0x26F0 (0x105FC). */
uint8_t seg005_runtime_lookup_slot_type(uint16_t slot_id) {
    uint16_t i;
    for (i = 0; i < 16u; ++i) {
        if ((uint16_t)seg005_audio_device_table[i].device_type == slot_id) {
            return seg005_audio_device_table[i].slot_type;
        }
    }
    return (uint8_t)'N'; /* 0x4E default */
}

int16_t runtime_lookup_slot_type(void) {
    return (int16_t)seg005_runtime_lookup_slot_type(seg005_slot_lookup_query);
}

/* ============================================================================
 * 6. Audio streaming buffers, sound system init, and stdout write
 *    (sound_stream_read.casm, sound_buffer_write.casm, sound_buffer_read.casm,
 *     sound_stream_write.casm, sound_system_init.casm, dos_file_write.casm)
 * ============================================================================ */

/* Read bytes from memory audio input stream buffer (0x10666). */
uint16_t seg005_sound_stream_read(const uint16_t *count_ptr, uint8_t *dest) {
    uint16_t requested = *count_ptr;

    if (seg005_audio_read_remaining >= 0) {
        if (seg005_audio_read_remaining == 0) {
            return 0;
        }
        if ((uint32_t)requested > (uint32_t)seg005_audio_read_remaining) {
            requested = (uint16_t)seg005_audio_read_remaining;
        }
        seg005_audio_read_remaining -= (int32_t)requested;
    }

    seg005_audio_read_total += (uint32_t)requested;
    if (requested > 0u) {
        casm_memcpy_bytes(dest, seg005_audio_read_ptr, requested);
        seg005_audio_read_ptr += requested;
    }
    return requested;
}

int16_t sound_stream_read(int16_t arg_0, int16_t arg_1, int16_t arg_2, int16_t arg_3) {
    (void)arg_0;
    (void)arg_1;
    (void)arg_2;
    (void)arg_3;
    return (int16_t)seg005_sound_stream_read(seg005_stream_ctx.count_ptr, seg005_stream_ctx.dest);
}

/* Write bytes to memory audio output buffer (0x106DA). */
uint16_t seg005_sound_buffer_write(const uint16_t *count_ptr, const uint8_t *source) {
    uint16_t requested = *count_ptr;

    if (seg005_audio_write_remaining >= 0) {
        if (seg005_audio_write_remaining == 0) {
            return 0;
        }
        if ((uint32_t)requested > (uint32_t)seg005_audio_write_remaining) {
            requested = (uint16_t)seg005_audio_write_remaining;
        }
        seg005_audio_write_remaining -= (int32_t)requested;
    }

    seg005_audio_written += (uint32_t)requested;
    if (requested > 0u) {
        casm_memcpy_bytes(seg005_audio_write_ptr, source, requested);
        seg005_audio_write_ptr += requested;
    }
    return requested;
}

int16_t sound_buffer_write(uint16_t count_offset, uint16_t count_segment, uint16_t source_offset, uint16_t source_segment) {
    const uint8_t *count_bytes = seg005_hal_resolve_far_ptr(count_offset, count_segment);
    const uint8_t *source = seg005_hal_resolve_far_ptr(source_offset, source_segment);
    uint16_t requested = seg005_load_u16_le(count_bytes);
    return (int16_t)seg005_sound_buffer_write(&requested, source);
}

/* Read audio bytes from disk-backed input stream handle (0x10748). */
uint16_t sound_buffer_read(uint16_t count_offset, uint16_t count_segment, uint16_t destination_offset, uint16_t destination_segment) {
    const uint8_t *count_bytes = seg005_hal_resolve_far_ptr(count_offset, count_segment);
    uint16_t requested = seg005_load_u16_le(count_bytes);
    uint16_t actual_read;

    if (seg005_audio_read_remaining >= 0) {
        if ((uint32_t)requested > (uint32_t)seg005_audio_read_remaining) {
            requested = (uint16_t)seg005_audio_read_remaining;
        }
    }

    if (requested == 0u) {
        return 0u;
    }

    actual_read = (uint16_t)write_to_file_handle(
        seg005_audio_input_stream,
        0u,
        1u,
        requested,
        0u,
        destination_offset,
        destination_segment
    );

    if (seg005_audio_read_remaining > 0) {
        seg005_audio_read_remaining -= (int32_t)actual_read;
    }
    seg005_audio_read_total += (uint32_t)actual_read;
    return actual_read;
}

/* Write audio bytes to output stream device/file handle (0x107C2). */
uint16_t seg005_sound_stream_write(const uint16_t *count_ptr, const uint8_t *source) {
    uint16_t requested = *count_ptr;

    if (seg005_audio_write_remaining >= 0) {
        if ((uint32_t)requested > (uint32_t)seg005_audio_write_remaining) {
            requested = (uint16_t)seg005_audio_write_remaining;
        }
    }

    if (requested == 0u) {
        return 0u;
    }

    if (seg005_hal_sound_output_write(seg005_audio_output_stream, source, requested) == 0u) {
        return 0u;
    }

    if (seg005_audio_write_remaining > 0) {
        seg005_audio_write_remaining -= (int32_t)requested;
    }
    seg005_audio_written += (uint32_t)requested;
    return requested;
}

int16_t sound_stream_write(int16_t arg_0, int16_t arg_1) {
    (void)arg_0;
    (void)arg_1;
    return (int16_t)seg005_sound_stream_write(seg005_stream_ctx.count_ptr, seg005_stream_ctx.src);
}

/* One-time initialization of sound driver dispatch configuration (0x10853). */
void sound_system_init(void) {
    sound_driver_active = 1u;
    sound_channel_mask = 0xFFu;
    sound_effect_timer = 0u;
    sound_effect_id = 0u;
    sound_music_entry_offset = 0x0014u;
    seg005_sound_music_entry_seg = 0x1B1Fu;
    sound_sfx_entry_offset = 0x000Au;
    seg005_sound_sfx_entry_seg = 0x1B1Fu;
    sound_status_entry_offset = 0x0000u;
    seg005_sound_status_entry_seg = 0x1B1Fu;
}

/* Write string to DOS stdout with optional LF+CR terminator (0x1088C). */
void seg005_dos_file_write_str(const uint8_t *text, uint16_t append_newline) {
    uint16_t length = crt_far_strlen_and_helpers((uint8_t *)text);
    (void)seg005_hal_dos_write(1, text, length);
    if (append_newline != 0u) {
        seg005_hal_dos_putch(0x0Au); /* LF */
        seg005_hal_dos_putch(0x0Du); /* CR */
    }
}

int16_t dos_file_write(int16_t arg_0, int16_t arg_1) {
    (void)arg_0;
    seg005_dos_file_write_str(seg005_stdout_write_buf, (uint16_t)arg_1);
    return 0;
}

/* ============================================================================
 * 7. String trimming and numeric/option parsers
 *    (trim_trailing_whitespace.casm, parse_hex_string.casm,
 *     parse_binary_options.casm)
 * ============================================================================ */

/* Trim trailing ASCII spaces (0x20) and tabs (0x09) from a string in place (0x1094A). */
void trim_trailing_whitespace(uint8_t *text) {
    uint16_t length;
    if (text == 0) {
        return;
    }
    length = crt_far_strlen_and_helpers(text);
    while (length > 0u) {
        uint8_t last = text[length - 1u];
        if (last != 0x20u && last != 0x09u) {
            break;
        }
        text[length - 1u] = 0;
        --length;
    }
}


/* ============================================================================
 * 8. FAB (Fast Adaptive Bitstream) LZ77 decompressors
 *    (fab_decompress_mem.casm, fab_decompress_far.casm, fab_decompress_stream.casm)
 * ============================================================================ */

struct Seg005FabReader {
    seg005_fab_read_fn read_cb;
    const uint8_t *direct_src;
    uint8_t input_buf[2049];
    uint16_t pos;
    uint16_t bit_buf;
    uint16_t bits_left;
};

static void seg005_fab_refill(struct Seg005FabReader *r) {
    uint16_t count = 0x0800u;
    /* Preserve lookahead byte across refill when pos == 0x0800, matching original 0x10C13. */
    if (r->pos == 0x0800u) {
        r->input_buf[0] = r->input_buf[0x0800u];
        r->pos = 0u;
    } else {
        r->pos = 1u;
    }
    (void)r->read_cb(&count, r->input_buf + 1);
}

static uint8_t seg005_fab_read_u8(struct Seg005FabReader *r) {
    if (r->direct_src != 0) {
        return *r->direct_src++;
    }
    if (r->pos > 0x0800u) {
        seg005_fab_refill(r);
    }
    return r->input_buf[r->pos++];
}

static uint16_t seg005_fab_read_u16(struct Seg005FabReader *r) {
    uint8_t lo;
    uint8_t hi;
    if (r->direct_src != 0) {
        lo = *r->direct_src++;
        hi = *r->direct_src++;
        return (uint16_t)((uint16_t)lo | ((uint16_t)hi << 8));
    }
    if (r->pos >= 0x0800u) {
        seg005_fab_refill(r);
    }
    lo = r->input_buf[r->pos++];
    hi = r->input_buf[r->pos++];
    return (uint16_t)((uint16_t)lo | ((uint16_t)hi << 8));
}

/* Consumes one LSB-first bitstream bit; reloads next 16-bit word on the 16th bit
 * to match the exact stream interleaving of the original SHR/RCL/RCR sequence. */
static uint16_t seg005_fab_next_bit(struct Seg005FabReader *r) {
    uint16_t bit = (uint16_t)(r->bit_buf & 1u);
    r->bit_buf >>= 1;
    if (--r->bits_left == 0u) {
        r->bit_buf = seg005_fab_read_u16(r);
        r->bits_left = 16u;
    }
    return bit;
}

static uint16_t seg005_fab_parse_header(
    struct Seg005FabReader *r,
    uint8_t *out_shift,
    uint8_t *out_len_mask,
    uint8_t *out_off_hi_mask,
    uint16_t *out_window_size
) {
    uint16_t magic_fa = seg005_fab_read_u16(r);
    uint16_t magic_bv;
    uint8_t version;
    uint8_t shift;

    if (magic_fa != 0x4146u) {
        return 0x0016u;
    }
    magic_bv = seg005_fab_read_u16(r);
    if ((magic_bv & 0xFFu) != 0x42u) {
        return 0x0016u;
    }
    version = (uint8_t)(magic_bv >> 8);
    if (version < 0x0Au || version > 0x0Du) {
        return 0x0016u;
    }

    shift = (uint8_t)(16u - version);
    *out_shift = shift;
    *out_len_mask = (uint8_t)((1u << shift) - 1u);
    *out_window_size = (uint16_t)(1u << version);
    *out_off_hi_mask = (uint8_t)(0xFFu << (version - 8u));

    r->bit_buf = seg005_fab_read_u16(r);
    r->bits_left = 16u;
    return 0u;
}

/* Callback-to-callback FAB decompressor with 8KB history + 4KB output flush window (0x10A56). */
uint16_t seg005_fab_decompress_mem(uint32_t *out_size_ptr, seg005_fab_read_fn read_cb, seg005_fab_write_fn write_cb) {
    struct Seg005FabReader reader;
    uint8_t window_buf[0x3000]; /* 8192-byte history prefix + 4096-byte active output */
    uint16_t out_pos = 0x2000u;
    uint32_t total_out = 0;
    uint8_t shift = 0;
    uint8_t len_mask = 0;
    uint8_t off_hi_mask = 0;
    uint16_t window_size = 0;
    uint16_t err;

    if (out_size_ptr == 0) {
        return 0x382Cu;
    }

    reader.read_cb = read_cb;
    reader.direct_src = 0;
    reader.pos = 0x0801u;
    reader.input_buf[0] = 0;
    reader.bit_buf = 0;
    reader.bits_left = 0;

    err = seg005_fab_parse_header(&reader, &shift, &len_mask, &off_hi_mask, &window_size);
    if (err != 0u) {
        return err;
    }

    for (;;) {
        if (seg005_fab_next_bit(&reader) != 0u) {
            uint8_t literal = seg005_fab_read_u8(&reader);
            if (out_pos >= 0x3000u) {
                uint16_t flush_count = (uint16_t)(out_pos - 0x2000u);
                total_out += (uint32_t)flush_count;
                (void)write_cb(&flush_count, window_buf + 0x2000u);
                if (flush_count == 0x1000u) {
                    casm_memcpy_bytes(window_buf + (uint16_t)(0x2000u - window_size), window_buf + (uint16_t)(0x3000u - window_size), window_size);
                }
                out_pos = 0x2000u;
            }
            window_buf[out_pos++] = literal;
        } else {
            uint16_t match_len;
            int16_t rel_offset;
            uint16_t i;

            if (seg005_fab_next_bit(&reader) == 0u) {
                /* Short match: 2-bit length + 2, 8-bit negative offset. */
                uint16_t b1 = seg005_fab_next_bit(&reader);
                uint16_t b0 = seg005_fab_next_bit(&reader);
                uint8_t off_lo = seg005_fab_read_u8(&reader);
                match_len = (uint16_t)(((b1 << 1) | b0) + 2u);
                rel_offset = (int16_t)(0xFF00u | (uint16_t)off_lo);
            } else {
                /* Long match: 16-bit packed offset + length. */
                uint16_t packed = seg005_fab_read_u16(&reader);
                uint8_t lo = (uint8_t)(packed & 0xFFu);
                uint8_t hi = (uint8_t)(packed >> 8);
                uint8_t off_hi = (uint8_t)((hi >> shift) | off_hi_mask);
                uint8_t len_field = (uint8_t)(hi & len_mask);
                rel_offset = (int16_t)(((uint16_t)off_hi << 8) | (uint16_t)lo);

                if (len_field != 0u) {
                    match_len = (uint16_t)(len_field + 2u);
                } else {
                    uint8_t ext = seg005_fab_read_u8(&reader);
                    if (ext == 0x00u) {
                        break; /* End-of-stream marker */
                    }
                    if (ext == 0x01u) {
                        continue; /* Segment checkpoint */
                    }
                    match_len = (uint16_t)(ext + 1u);
                }
            }

            for (i = 0; i < match_len; ++i) {
                uint8_t b = window_buf[(int32_t)out_pos + (int32_t)rel_offset];
                if (out_pos >= 0x3000u) {
                    uint16_t flush_count = (uint16_t)(out_pos - 0x2000u);
                    total_out += (uint32_t)flush_count;
                    (void)write_cb(&flush_count, window_buf + 0x2000u);
                    if (flush_count == 0x1000u) {
                        casm_memcpy_bytes(window_buf + (uint16_t)(0x2000u - window_size), window_buf + (uint16_t)(0x3000u - window_size), window_size);
                    }
                    out_pos = 0x2000u;
                }
                window_buf[out_pos++] = b;
            }
        }
    }

    /* Final flush and report total decompressed byte count. */
    {
        uint16_t flush_count = (uint16_t)(out_pos - 0x2000u);
        total_out += (uint32_t)flush_count;
        (void)write_cb(&flush_count, window_buf + 0x2000u);
    }
    *out_size_ptr = total_out;
    return 0u;
}

/* Shared direct-output FAB core for both far-output and memory-to-memory variants. */
static uint16_t seg005_fab_decompress_to_buffer(
    uint32_t *out_size_ptr,
    uint8_t *dest,
    struct Seg005FabReader *reader
) {
    uint8_t shift = 0;
    uint8_t len_mask = 0;
    uint8_t off_hi_mask = 0;
    uint16_t window_size = 0;
    uint8_t *out = dest;
    uint16_t err;

    err = seg005_fab_parse_header(reader, &shift, &len_mask, &off_hi_mask, &window_size);
    if (err != 0u) {
        return err;
    }

    for (;;) {
        if (seg005_fab_next_bit(reader) != 0u) {
            *out++ = seg005_fab_read_u8(reader);
        } else {
            uint16_t match_len;
            int16_t rel_offset;
            uint16_t i;

            if (seg005_fab_next_bit(reader) == 0u) {
                uint16_t b1 = seg005_fab_next_bit(reader);
                uint16_t b0 = seg005_fab_next_bit(reader);
                uint8_t off_lo = seg005_fab_read_u8(reader);
                match_len = (uint16_t)(((b1 << 1) | b0) + 2u);
                rel_offset = (int16_t)(0xFF00u | (uint16_t)off_lo);
            } else {
                uint16_t packed = seg005_fab_read_u16(reader);
                uint8_t lo = (uint8_t)(packed & 0xFFu);
                uint8_t hi = (uint8_t)(packed >> 8);
                uint8_t off_hi = (uint8_t)((hi >> shift) | off_hi_mask);
                uint8_t len_field = (uint8_t)(hi & len_mask);
                rel_offset = (int16_t)(((uint16_t)off_hi << 8) | (uint16_t)lo);

                if (len_field != 0u) {
                    match_len = (uint16_t)(len_field + 2u);
                } else {
                    uint8_t ext = seg005_fab_read_u8(reader);
                    if (ext == 0x00u) {
                        break;
                    }
                    if (ext == 0x01u) {
                        continue; /* Flat memory needs no segment normalization */
                    }
                    match_len = (uint16_t)(ext + 1u);
                }
            }

            for (i = 0; i < match_len; ++i) {
                uint8_t b = out[rel_offset];
                *out++ = b;
            }
        }
    }

    *out_size_ptr = (uint32_t)(out - dest);
    return 0u;
}

/* Callback input -> direct memory output FAB decompressor (0x10CA4). */
uint16_t seg005_fab_decompress_far(uint32_t *out_size_ptr, uint8_t *dest, seg005_fab_read_fn read_cb) {
    struct Seg005FabReader reader;
    if (out_size_ptr == 0) {
        return 0x0820u;
    }
    reader.read_cb = read_cb;
    reader.direct_src = 0;
    reader.pos = 0x0801u;
    reader.bit_buf = 0;
    reader.bits_left = 0;
    return seg005_fab_decompress_to_buffer(out_size_ptr, dest, &reader);
}

/* Memory-to-memory FAB decompressor (0x10EB0). */
uint16_t seg005_fab_decompress_stream(uint32_t *out_size_ptr, uint8_t *dest, const uint8_t *src) {
    struct Seg005FabReader reader;
    if (out_size_ptr == 0) {
        return 0x0004u;
    }
    reader.read_cb = 0;
    reader.direct_src = src;
    reader.pos = 0;
    reader.bit_buf = 0;
    reader.bits_left = 0;
    return seg005_fab_decompress_to_buffer(out_size_ptr, dest, &reader);
}

int16_t fab_decompress_mem(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
    (void)arg_0;
    (void)arg_1;
    (void)arg_2;
    return (int16_t)seg005_fab_decompress_mem(seg005_fab_ctx.out_size, seg005_fab_ctx.read_cb, seg005_fab_ctx.write_cb);
}

int16_t fab_decompress_far(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
    (void)arg_0;
    (void)arg_1;
    (void)arg_2;
    return (int16_t)seg005_fab_decompress_far(seg005_fab_ctx.out_size, seg005_fab_ctx.dest, seg005_fab_ctx.read_cb);
}

int16_t fab_decompress_stream(int16_t arg_0, int16_t arg_1, int16_t arg_2) {
    (void)arg_0;
    (void)arg_1;
    (void)arg_2;
    return (int16_t)seg005_fab_decompress_stream(seg005_fab_ctx.out_size, seg005_fab_ctx.dest, seg005_fab_ctx.src);
}

/* ============================================================================
 * 9. XMS detection, UMB allocation/free, and free-memory query
 *    (xms_detect_init.casm, xms_query_free_memory.casm, xms_alloc_block.casm,
 *     xms_free_block.casm)
 * ============================================================================ */

/* Detect and initialize XMS v2.00+ driver and probe UMB base (0x108C8). */
uint16_t xms_detect_init(void) {
    seg005_xms_available = 0u;

    if (seg005_xms_init_done == 0u) {
        if (seg005_hal_xms_installed() == 0x80u) {
            seg005_hal_xms_get_entry(&seg005_xms_entry_offset, &seg005_xms_entry_segment);
            seg005_xms_version = seg005_hal_xms_get_version();
            if (seg005_xms_version >= 0x0200u) {
                seg005_xms_available = 0xFFFFu;
            }
        }
    }

    seg005_xms_slot_a = 0xFFFFu;
    seg005_xms_slot_b = 0xFFFFu;
    seg005_xms_slot_mode = 0u;

    if (seg005_xms_available != 0u) {
        uint16_t probe_handle = (uint16_t)xms_alloc_block_body(1u, 0u);
        if (probe_handle != 0u) {
            seg005_xms_umb_base = (uint16_t)(probe_handle - 1u);
            (void)xms_free_block(0u, probe_handle);
        }
    }

    return seg005_xms_available;
}

/* Query largest available XMS/UMB block in bytes (0x1100E). */
uint32_t seg005_xms_query_free_memory_bytes(void) {
    uint16_t paragraphs = 0;
    uint8_t err_code = 0;

    if (seg005_xms_available == 0u) {
        return 0u;
    }
    if (seg005_hal_xms_query_largest_umb(&paragraphs, &err_code) != 0u) {
        return 0u;
    }
    if (err_code != 0xB0u) {
        return 0u;
    }
    return ((uint32_t)paragraphs) << 4;
}

int16_t xms_query_free_memory(void) {
    return (int16_t)(seg005_xms_query_free_memory_bytes() & 0xFFFFu);
}

/* Allocate XMS/UMB block and record handle in DS:0xA66A table (0x1103A). */
int16_t xms_alloc_block_body(uint16_t size_low, uint16_t size_high) {
    uint16_t paragraphs;
    uint16_t handle = 0;

    if ((int16_t)seg005_xms_handle_count >= 16) {
        return 0;
    }

    paragraphs = (uint16_t)((((uint16_t)(size_low - 1u)) >> 4) + 1u + (uint16_t)(size_high << 12));
    if (seg005_hal_xms_alloc_umb(paragraphs, &handle) == 0u) {
        return 0;
    }

    {
        uint16_t idx = seg005_xms_handle_count;
        ++seg005_xms_handle_count;
        seg005_xms_handle_table[idx * 2u] = handle;
    }
    return (int16_t)handle;
}

/* Remove handle from DS:0xA66A table (compacting entries) and release via XMS (0x1107C). */
int16_t xms_free_block(uint16_t unused_word, uint16_t handle) {
    uint16_t count = seg005_xms_handle_count;
    uint16_t i;

    (void)unused_word;

    for (i = 0; i < count; ++i) {
        if (seg005_xms_handle_table[i] == handle) {
            uint16_t j;
            for (j = i; (uint16_t)(j + 1u) < count; ++j) {
                seg005_xms_handle_table[j] = seg005_xms_handle_table[j + 1u];
            }
            --seg005_xms_handle_count;
            break;
        }
    }

    (void)seg005_hal_xms_free_umb(handle);
    return 0;
}

/* VROOMM EMS/INT-67h page-map intercept handler trailing xms_free_block (0x11120..0x1174D). */
uint8_t seg005_vroomm_ems_interrupt_dispatch(uint16_t ax, uint16_t bx, uint16_t dx) {
    uint8_t fn = (uint8_t)(ax >> 8);
    uint8_t subfn = (uint8_t)(ax & 0xFFu);

    if (fn < 0x40u) {
        return 0x84u; /* Invalid EMS function */
    }

    /* Save/restore 4-bit logical page map nibble around EMS page mapping calls. */
    if (fn == 0x44u && dx < 256u) {
        uint8_t shift = seg005_vroomm_ems_page_shift;
        uint8_t nibble = (uint8_t)((seg005_vroomm_ems_page_state >> shift) & 0x0Fu);
        seg005_vroomm_ems_page_nibble_map[dx] = (uint8_t)((seg005_vroomm_ems_page_nibble_map[dx] & 0xF0u) | nibble);
        return seg005_hal_ems_chain_original(ax, bx, dx);
    }

    if (fn == 0x47u && dx < 256u) {
        uint8_t status = seg005_hal_ems_chain_original(ax, bx, dx);
        if (status == 0u) {
            uint8_t shift = seg005_vroomm_ems_page_shift;
            uint16_t mask = (uint16_t)(0x000Fu << shift);
            uint16_t saved = (uint16_t)((seg005_vroomm_ems_page_nibble_map[dx] & 0x0Fu) << shift);
            seg005_vroomm_ems_page_state = (uint16_t)((seg005_vroomm_ems_page_state & (uint16_t)(~mask)) | saved);
        }
        return status;
    }

    (void)subfn;
    return seg005_hal_ems_chain_original(ax, bx, dx);
}

/* ============================================================================
 * 10. Borland VROOMM allocation hook, interrupt handler, init, and sbrk
 *     (xms_alloc_hook.casm, xms_interrupt_handler.casm, heap_sbrk.casm)
 * ============================================================================ */

/* INT 21h/48h reservation hook protecting VROOMM overlay swap area (0x1174E). */
uint16_t xms_alloc_hook(uint16_t requested_paragraphs) {
    uint16_t available = (uint16_t)(seg005_vroomm_heap_upper_bound - seg005_vroomm_heap_lower_bound - 1u);
    uint16_t request = requested_paragraphs;

    if (available >= request) {
        if (available >= seg005_vroomm_alloc_reserve_max) {
            int16_t shrink_amount = (int16_t)(-(int16_t)(seg005_vroomm_alloc_reserve_max + 1u));
            if (heap_sbrk(shrink_amount) == 0u) {
                request = seg005_vroomm_alloc_reserve_max;
            }
        } else {
            uint16_t half = (uint16_t)(available >> 1);
            if (request <= half) {
                request = half;
            }
        }
    }

    return seg005_hal_dos_alloc_chain(request);
}

/* INT 21h/49h free hook consolidating VROOMM heap when our block is freed (0x1179F). */
void xms_interrupt_handler(uint16_t free_segment) {
    uint16_t expected = (uint16_t)(seg005_vroomm_heap_upper_bound + seg005_vroomm_heap_offset_paras + 1u);
    if (free_segment != expected) {
        seg005_hal_dos_free_chain(free_segment);
        return;
    }
    (void)heap_sbrk(0);
    (void)heap_sbrk(0);
}

/* One-time VROOMM overlay table initializer (0x117D1). */
void seg005_vroomm_init_overlay(uint8_t init_param) {
    seg005_vroomm_init_param = init_param;
    seg005_vroomm_init_sentinel = 0xFFu;
    if ((seg005_vroomm_state_flags & 0x08u) == 0u) {
        seg005_hal_vroomm_build_tables();
        seg005_vroomm_state_flags |= 0x08u;
    }
}

/* VROOMM pre-main startup: detect DOS 3+, EMS, XMS, and size overlay swap pool (0x117F7). */
void seg005_vroomm_pre_main_init(void) {
    uint16_t dos_ver;
    uint16_t max_conv_paras = 0;
    uint16_t ems_hold_handle = 0;
    uint8_t held_ems = 0u;

    seg005_vroomm_resident_bytes = (uint16_t)((0x1755u - seg005_vroomm_base_segment) << 4);

    /* Enable DOS 3.0+ file sharing mode for overlay file reads. */
    dos_ver = seg005_hal_dos_get_version();
    if ((uint8_t)(dos_ver & 0xFFu) >= 3u) {
        seg005_vroomm_file_open_mode = 0xA0u;
    }

    /* Probe EMS (Expanded Memory Specification, INT 67h). */
    if (seg005_hal_ems_present() != 0u) {
        uint16_t pages = seg005_hal_ems_get_free_pages();
        seg005_vroomm_ems_page_count = pages;
        seg005_vroomm_capability_flags |= 0x01u;
        seg005_vroomm_ems_kb = (uint16_t)(pages << 4);
        if (seg005_vroomm_ems_kb != 0u) {
            uint16_t test_handle = 0;
            if (seg005_hal_ems_alloc_pages(1u, &test_handle) == 0u) {
                seg005_hal_ems_release_handle(test_handle);
            } else {
                seg005_vroomm_ems_kb = 0u;
            }
        }
    }

    /* Probe XMS (Extended Memory Specification) while temporarily holding EMS to avoid double counting. */
    if (seg005_hal_xms_installed() == 0x80u) {
        uint8_t xms_err = 0;
        uint16_t free_kb;

        if (seg005_vroomm_ems_kb != 0u) {
            if (seg005_hal_ems_alloc_pages(seg005_vroomm_ems_page_count, &ems_hold_handle) == 0u) {
                held_ems = 1u;
            }
        }

        free_kb = seg005_hal_xms_query_free_kb(&xms_err);
        if (xms_err == 0xA0u) {
            free_kb = 0u;
        }

        if (held_ems != 0u) {
            seg005_hal_ems_release_handle(ems_hold_handle);
        }

        if (free_kb != 0u) {
            uint16_t test_emb = 0;
            if (seg005_hal_xms_alloc_emb(1u, &test_emb) != 0u) {
                seg005_hal_xms_free_emb(test_emb);
            } else {
                free_kb = 0u;
            }
        }

        seg005_vroomm_xms_kb = free_kb;
        seg005_vroomm_xms_page_count = (uint16_t)(free_kb >> 4);
        seg005_vroomm_capability_flags |= 0x02u;

        {
            uint8_t sec_err = 0;
            uint16_t sec_kb = seg005_hal_xms_query_free_kb(&sec_err);
            seg005_vroomm_xms_secondary_kb = (sec_err == 0xA0u) ? 0u : sec_kb;
        }
    }

    /* Probe conventional memory ceiling and initialize swap pool. */
    (void)seg005_hal_dos_resize_block(seg005_vroomm_env_segment, 0xFFFFu, &max_conv_paras);
    seg005_vroomm_top_segment = (uint16_t)(seg005_vroomm_env_segment + max_conv_paras);
    seg005_vroomm_swap_pool_paras = seg005_hal_vroomm_init_swap_pool(seg005_vroomm_env_segment, max_conv_paras);
}

/* EXE bootstrap entry point (0x117ED). */
void seg005_program_entry_point(void) {
    seg005_vroomm_pre_main_init();
    seg005_hal_game_main();
}

/* Resize main DOS memory block by signed paragraph delta (0x12D13). */
int16_t heap_sbrk_resize(int16_t delta_paragraphs) {
    uint16_t new_size = (uint16_t)((int32_t)seg005_vroomm_block_paragraphs + (int32_t)delta_paragraphs);
    uint16_t ignored_max = 0;

    if (seg005_hal_dos_resize_block(seg005_vroomm_block_segment, new_size, &ignored_max) < 0) {
        return -1;
    }
    seg005_vroomm_block_paragraphs = new_size;
    return 0;
}

/* Borland RTL sbrk(): query free paragraphs, grow, or shrink program heap (0x12C94). */
uint16_t heap_sbrk(int16_t paragraph_delta) {
    if ((paragraph_delta & 0x7FFF) == 0) {
        if (paragraph_delta == 0) {
            /* Query mode 0: probe max free paragraphs available to resize. */
            uint16_t current_size = seg005_vroomm_block_paragraphs;
            uint16_t max_paras = 0;
            uint16_t ignored = 0;
            (void)seg005_hal_dos_resize_block(seg005_vroomm_block_segment, 0xFFFFu, &max_paras);
            (void)seg005_hal_dos_resize_block(seg005_vroomm_block_segment, current_size, &ignored);
            return (uint16_t)(max_paras - seg005_vroomm_block_paragraphs);
        }
        /* Query mode 0x8000: return internal heap gap. */
        return (uint16_t)(seg005_vroomm_heap_lower_bound - seg005_vroomm_heap_upper_bound);
    }

    if (paragraph_delta > 0) {
        if (heap_sbrk_resize(paragraph_delta) < 0) {
            return 1u;
        }
        seg005_hal_vroomm_heap_grow((uint16_t)paragraph_delta);
        seg005_vroomm_heap_growth_paras = (uint16_t)(seg005_vroomm_heap_growth_paras + (uint16_t)paragraph_delta);
        return 0u;
    }

    /* Negative delta: shrink heap first, then commit resize to DOS. */
    {
        uint16_t shrink_paras = (uint16_t)(-paragraph_delta);
        if (seg005_hal_vroomm_heap_shrink(shrink_paras) < 0 || seg005_vroomm_heap_growth_paras < shrink_paras) {
            return 1u;
        }
        seg005_vroomm_heap_growth_paras = (uint16_t)(seg005_vroomm_heap_growth_paras - shrink_paras);
        (void)heap_sbrk_resize(paragraph_delta);
        return 0u;
    }
}

/* ============================================================================
 * 11. VROOMM stack pointer, stack unwinding, setjmp/longjmp, and overlay fault loader
 *     (get_stack_ptr.casm, stack_unwind.casm, longjmp_restore.casm, setjmp_restore.casm)
 * ============================================================================ */

/* Store current VROOMM overlay frame stack pointer (CS:0x3952) to *out_frame_ptr (0x12D31). */
void get_stack_ptr(uint16_t *out_frame_ptr) {
    if (out_frame_ptr != 0) {
        *out_frame_ptr = seg005_vroomm_stack_top;
    }
}

/* Unwind VROOMM overlay call stack to the target saved stack pointer (0x12D45). */
int16_t stack_unwind(uint16_t offset, uint16_t segment) {
    const uint8_t *target_bytes = seg005_hal_resolve_far_ptr(offset, segment);
    uint16_t target_sp = seg005_load_u16_le(target_bytes);
    unwind_saved_frames(&target_sp);
    return 0;
}

/* Save current VROOMM overlay call-frame context into a 12-byte jmp_buf (0x12D66). */
void longjmp_restore(uint8_t *jmp_buf_dest) {
    uint16_t sp = seg005_vroomm_stack_top;

    seg005_store_u16_le(jmp_buf_dest, sp);
    if (sp >= 10u && sp <= sizeof(seg005_vroomm_call_stack)) {
        casm_memcpy_bytes(jmp_buf_dest + 2, &seg005_vroomm_call_stack[sp - 10u], 10u);
    } else {
        seg005_store_u16_le(jmp_buf_dest + 6, seg005_vroomm_active_overlay_id);
        seg005_store_u16_le(jmp_buf_dest + 8, seg005_vroomm_frame_return_off);
    }
}

/* Release active pin bit on an unwound overlay slot (0x12E8D). */
static void seg005_vroomm_release_overlay_ref(uint16_t encoded_overlay_id, uint16_t cur_sp, uint16_t target_sp) {
    uint16_t overlay_id;
    if ((encoded_overlay_id & 0x8000u) == 0u) {
        return;
    }
    overlay_id = (uint16_t)(encoded_overlay_id & 0x3FFFu);
    if (overlay_id == 0u || overlay_id > 64u) {
        return;
    }
    {
        struct Seg005OverlaySlot *slot = &seg005_vroomm_overlay_slots[overlay_id - 1u];
        if ((slot->flags & 0x0020u) != 0u) {
            slot->flags &= 0x7FFFu;
            if (cur_sp != target_sp) {
                seg005_hal_vroomm_release_slot(overlay_id);
            }
        }
    }
}

/* Walk back saved VROOMM overlay frames down to *target_sp_ptr (0x12E19). */
void unwind_saved_frames(const uint16_t *target_sp_ptr) {
    uint16_t target_sp = *target_sp_ptr;
    uint16_t active_id = seg005_vroomm_active_overlay_id;

    if (active_id != 0u && active_id <= 64u) {
        struct Seg005OverlaySlot *slot = &seg005_vroomm_overlay_slots[active_id - 1u];
        uint16_t inverted_pin = (uint16_t)((slot->flags & 0x8000u) ^ 0x8000u);
        seg005_vroomm_release_overlay_ref((uint16_t)(active_id | inverted_pin), 0xFFFFu, target_sp);
    }

    if ((int16_t)seg005_vroomm_stack_top > (int16_t)target_sp && seg005_vroomm_stack_top >= 10u) {
        seg005_vroomm_stack_top = (uint16_t)(seg005_vroomm_stack_top - 10u);
        while (seg005_vroomm_stack_top > target_sp && seg005_vroomm_stack_top >= 10u) {
            uint16_t frame_off = (uint16_t)(seg005_vroomm_stack_top - 10u);
            uint16_t saved_id;
            seg005_vroomm_stack_top = frame_off;
            if (frame_off + 10u <= sizeof(seg005_vroomm_call_stack)) {
                seg005_vroomm_frame_return_off = seg005_load_u16_le(&seg005_vroomm_call_stack[frame_off + 6u]);
                saved_id = seg005_load_u16_le(&seg005_vroomm_call_stack[frame_off + 4u]);
                seg005_vroomm_release_overlay_ref(saved_id, frame_off, target_sp);
            }
        }
    }

    seg005_vroomm_stack_top = target_sp;
    seg005_vroomm_active_overlay_id = 0u;
}

/* Restore VROOMM overlay stack context from a saved jmp_buf (0x12DB1). */
void setjmp_restore(const uint8_t *jmp_buf_src) {
    uint16_t target_sp = seg005_load_u16_le(jmp_buf_src);

    unwind_saved_frames(&target_sp);

    if (seg005_vroomm_stack_top >= 10u && seg005_vroomm_stack_top <= sizeof(seg005_vroomm_call_stack)) {
        casm_memcpy_bytes(&seg005_vroomm_call_stack[seg005_vroomm_stack_top - 10u], jmp_buf_src + 2, 10u);
    } else {
        uint16_t saved_id = (uint16_t)(seg005_load_u16_le(jmp_buf_src + 6) & 0x3FFFu);
        seg005_vroomm_frame_return_off = seg005_load_u16_le(jmp_buf_src + 8);
        seg005_vroomm_active_overlay_id = saved_id;
        if (saved_id != 0u) {
            seg005_vroomm_active_overlay_seg = (uint16_t)(((saved_id - 1u) << 1) + seg005_vroomm_table_base_seg);
        }
    }
}

/* Mark VROOMM lock/priority flag (0x0800 / 0x1000 / 0x2000) on active overlay (0x12EC1). */
void seg005_vroomm_mark_overlay_flag(uint16_t flag_mask) {
    uint16_t overlay_id = seg005_vroomm_active_overlay_id;

    if (overlay_id == 0u) {
        uint16_t cursor = seg005_vroomm_stack_top;
        while (cursor >= 4u && cursor <= sizeof(seg005_vroomm_call_stack)) {
            if (seg005_load_u16_le(&seg005_vroomm_call_stack[cursor - 2u]) == 0xFFFFu) {
                cursor = (uint16_t)(cursor - 4u);
                continue;
            }
            if (cursor < 10u) {
                break;
            }
            cursor = (uint16_t)(cursor - 10u);
            overlay_id = (uint16_t)(seg005_load_u16_le(&seg005_vroomm_call_stack[cursor + 4u]) & 0x3FFFu);
            if (overlay_id != 0u) {
                break;
            }
        }
    }

    if (overlay_id > 0u && overlay_id <= 64u) {
        seg005_vroomm_overlay_slots[overlay_id - 1u].flags |= flag_mask;
    }
}

/* VROOMM overlay fault loader: bring overlay into conventional memory from EMS/XMS/disk (0x12F8D). */
uint16_t seg005_vroomm_overlay_fault_load(uint16_t encoded_overlay_id) {
    uint16_t overlay_id = (uint16_t)(encoded_overlay_id & 0x3FFFu);
    struct Seg005OverlaySlot *slot;
    uint16_t load_segment;

    if (overlay_id == 0u || overlay_id > 64u) {
        return 0u;
    }
    slot = &seg005_vroomm_overlay_slots[overlay_id - 1u];

    /* Already resident in conventional memory? */
    if ((slot->flags & 0x0001u) != 0u) {
        return slot->load_segment;
    }

    /* Periodic LRU score decay across overlay slots. */
    if (seg005_vroomm_swap_countdown > 0u) {
        --seg005_vroomm_swap_countdown;
    }
    if (seg005_vroomm_swap_countdown == 0u) {
        seg005_hal_vroomm_decay_lru();
        seg005_vroomm_swap_countdown = seg005_vroomm_swap_period;
    }

    seg005_vroomm_swap_dirty_flag = 0u;

    /* Try EMS cache (bit 1) or XMS cache (bit 2) before falling back to disk. */
    if ((slot->flags & 0x0006u) != 0u) {
        uint16_t use_xms = ((slot->flags & 0x0002u) == 0u) ? 1u : 0u;
        if (!use_xms && overlay_id == seg005_vroomm_last_loaded_overlay) {
            slot->flags |= 0x0080u;
            if ((uint16_t)(slot->lru_score + 1u) < slot->lru_score) {
                seg005_hal_vroomm_decay_lru();
                slot->lru_score = 0x1000u;
            } else {
                ++slot->lru_score;
            }
            return slot->load_segment;
        }
        load_segment = seg005_hal_vroomm_load_slot_from_cache(overlay_id, use_xms);
        if (load_segment != 0u) {
            slot->flags |= 0x0080u;
            seg005_vroomm_swap_dirty_flag = 0xFFu;
            seg005_vroomm_last_loaded_overlay = overlay_id;
        }
    } else {
        /* Disk load path: ensure overlay file is open, seek, read, and relocate. */
        slot->flags = (uint16_t)((slot->flags & 0xBFFFu) | 0x0010u);
        slot->prev_segment = 0u;
        load_segment = seg005_hal_vroomm_load_slot_from_disk(overlay_id, (int16_t)seg005_vroomm_open_file_handle);
    }

    if (load_segment != 0u) {
        seg005_hal_vroomm_relocate_slot(overlay_id, load_segment);
        slot->load_segment = load_segment;
        slot->flags |= 0x0001u;
        if (seg005_vroomm_swap_dirty_flag != 0u) {
            slot->prev_segment = load_segment;
        }
    }

    return slot->load_segment;
}


#endif /* __CASM__ */

#ifdef __CASM__
<include>../routines/heap_scan_and_remainder.casm</include>
<include>../routines/int_to_string.casm</include>
<include>../routines/search_path_for_file.casm</include>
<include>../routines/heap_alloc_far_override.casm</include>
<include>../routines/file_buffer_init.casm</include>
<include>../routines/dos_open_file_ext.casm</include>
<include>../routines/dos_open_file.casm</include>
<include>../routines/load_executable.casm</include>
<include>../routines/find_file_with_extension.casm</include>
<include>../routines/heap_free_block.casm</include>
<include>../routines/heap_alloc_near.casm</include>
<include>../routines/dos_exec_program.casm</include>
<include>../routines/dos_load_overlay.casm</include>
<include>../routines/copy_interrupt_vectors.casm</include>
<include>../routines/free_dos_memory.casm</include>
#endif

/* ── return_zero_far.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x10573 size=3 no-prologue */
int16_t return_zero_far(void) {
  /* @casm form=xor-zero */
  return 0;
}

#ifdef __CASM__
<include>../routines/init_interrupt_vectors.casm</include>
#endif

/* ── get_keyboard_mode.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x1058F size=6 no-prologue */
uint16_t get_keyboard_mode(void) {
  return (/* @casm order=rtl */ (uint16_t)driver_setup_flag);
}

#ifdef __CASM__
<include>../routines/keyboard_exit_dispatch.casm</include>
<include>../routines/atexit_register.casm</include>
#endif

/* ── find_device_index.casm ───────────────────────────────────────────── */
/* @casm-func addr=0x10636 size=48 reg-args=ax spill-args=device_type save-regs=di */
uint16_t find_device_index(uint16_t device_type) {
  /* @casm frame=enter save=di */
  /* @casm loc=di */ uint16_t result = 0xffff;
  /* @casm loc=dx form=sub-zero */ uint16_t index = 0;
  /* @casm loc=cx */ uint16_t found = index;
  /* @casm loc=bx */ uint8_t *entry = audio_device_table;
  /* @casm loc=ax */ uint16_t device_value;
test_entry:
  if (entry >= audio_device_table + 128) goto done;
  device_value = (uint16_t)*entry;
  if (device_value != device_type) goto next_entry;
  found = 0xffff;
  result = index;
next_entry:
  entry += 8;
  /* @casm form=inc */ ++index;
  if (/* @casm form=or */ found == 0) goto test_entry;
done:
  return result;
}

#ifdef __CASM__
<include>../routines/sound_stream_read.casm</include>
<include>../routines/sound_buffer_write.casm</include>
<include>../routines/sound_buffer_read.casm</include>
<include>../routines/sound_stream_write.casm</include>
<include>../routines/sound_system_init.casm</include>
<include>../routines/dos_file_write.casm</include>
<include>../routines/xms_detect_init.casm</include>
<include>../routines/trim_trailing_whitespace.casm</include>
    nop                                                  ; 0x109A9
#endif

/* ── parse_hex_string.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x109AA seg=0x109A size=99 reg-args=bx spill-args=text save-regs=di,si locals=4 note="Parses hex string from DS:BX, returns 16-bit value in ax." */
int16_t parse_hex_string(uint8_t *text)
#else
static int16_t seg005_parse_hex_string_impl(uint8_t *text)
#endif
{
  /* @casm frame=enter save=di,si ret=leave */
  /* @casm loc=di form=sub-zero */ uint16_t accumulator = 0;
  /* @casm loc=bx */ uint8_t *cursor = text;
  /* @casm loc=si */ int16_t character;
  /* @casm loc=ax */ int16_t digit;
  if (*cursor == 0) goto done;
next_character:
  character = (int8_t)*cursor;
  /* @casm form=inc */ ++text;
  if ((numeric_prefix_char_class[character] & 2) == 0) goto digit_test;
  character -= 32;
digit_test:
  if ((numeric_prefix_char_class[character] & 4) == 0) goto letter_test;
  accumulator <<= 4;
  /* @casm form=lea */ digit = character + (-48);
add_digit:
  accumulator += (uint16_t)digit;
  /* @casm pad=nop */ goto check_remaining;
letter_test:
  if (character < 65) goto invalid_digit;
  if (character > 70) goto invalid_digit;
  accumulator <<= 4;
  /* @casm form=lea */ digit = character + (-55);
  goto add_digit;
invalid_digit:
  cursor = text;
  if (*cursor == 0) goto check_remaining;
skip_invalid:
  /* @casm form=inc */ ++cursor;
  if (*cursor != 0) goto skip_invalid;
  text = cursor;
check_remaining:
  cursor = text;
  if (*cursor != 0) goto next_character;
done:
  return accumulator;
}
#ifndef __CASM__
int16_t parse_hex_string(uint16_t text_offset) {
  return (int16_t)seg005_parse_hex_string_impl(seg005_hal_resolve_near_ptr(text_offset));
}
#endif

#ifdef __CASM__
    nop                                                  ; 0x10A0D
#endif

/* ── parse_binary_options.casm ───────────────────────────────────────────── */
#ifdef __CASM__
/* @casm-func addr=0x10A0E seg=0x10A0 size=71 reg-args=bx save-regs=di,si no-prologue */
uint16_t parse_binary_options(uint8_t *text)
#else
static uint16_t seg005_parse_binary_options_impl(uint8_t *text)
#endif
{
  /* @casm frame=none save=di,si */
  /* @casm loc=di form=sub-zero */ uint16_t accumulator = 0;
  /* @casm loc=si */ uint8_t *cursor;
  /* @casm loc=dx */ int16_t character;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint16_t char_index;
  if (*text == 0) goto done;
  cursor = text;
next_character:
  value = (int8_t)*cursor;
  character = value;
  /* @casm form=inc */ ++cursor;
  char_index = (uint16_t)character;
  if ((numeric_prefix_char_class[char_index] & 2) == 0) goto check_digit;
  character -= 32;
check_digit:
  if (character == 48) goto add_digit;
  if (character == 49) goto add_digit;
  if (*cursor == 0) goto check_done;
skip_invalid:
  /* @casm form=inc */ ++cursor;
  if (*cursor != 0) goto skip_invalid;
  /* @casm branch=short */
  goto check_done;
add_digit:
  accumulator <<= 1;
  value = character;
  /* @casm form=imm16 */
  value -= 48;
  accumulator += (uint16_t)value;
check_done:
  if (*cursor != 0) goto next_character;
done:
  value = (int16_t)accumulator;
  return (uint16_t)value;
}
#ifndef __CASM__
int16_t parse_binary_options(void) {
  return (int16_t)seg005_parse_binary_options_impl((uint8_t *)seg005_binary_options_arg);
}
#endif

#ifdef __CASM__
    nop                                                  ; 0x10A55
<include>../routines/fab_decompress_mem.casm</include>
<include>../routines/fab_decompress_far.casm</include>
<include>../routines/fab_decompress_stream.casm</include>
<include>../routines/xms_query_free_memory.casm</include>
<include>../routines/xms_alloc_block.casm</include>
<include>../routines/xms_free_block.casm</include>
<include>../routines/xms_alloc_hook.casm</include>
<include>../routines/xms_interrupt_handler.casm</include>
<include>../routines/heap_sbrk.casm</include>
<include>../routines/get_stack_ptr.casm</include>
<include>../routines/stack_unwind.casm</include>
<include>../routines/longjmp_restore.casm</include>
<include>../routines/setjmp_restore.casm</include>
#endif
