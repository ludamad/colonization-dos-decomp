/* 1 MiB Virtual DOS RAM, MCB Allocator, VGA Ports, INT 10h/16h/1Ah/21h/33h,
 * and seg003/seg004/seg005 HAL implementations backed by SDL2.
 */
#include "dos_hal.h"
#ifndef __EMSCRIPTEN__
#include <execinfo.h>
#else
#include <emscripten.h>
#endif
#include "portable_casm.h"
#include "viceroy_types.h"
struct CrtBufferInfo {
    uint8_t flags;
    uint8_t single_byte;
    uint16_t size;
    uint16_t reserved_word;
};
extern struct CrtStream crt_streams[20];
extern struct CrtStream *crt_last_stream;
extern struct CrtBufferInfo crt_buffer_info[20];
extern uint16_t crt_dos_handle_limit;
extern uint8_t crt_handle_flags[64];
extern struct CrtStream *fwd_04AE_with_zero(uint8_t *filename, int8_t *mode);

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* ── Simulated 16-bit Segment & CPU Flag State ──────────────────────────── */
static uint16_t s_ds_seg = DOS_HAL_DS_SEG;
static uint16_t s_es_seg = DOS_HAL_DS_SEG;
static uint16_t s_ss_seg = DOS_HAL_DS_SEG;
static uint16_t s_cs_seg = DOS_HAL_LOAD_SEG;
static uint16_t s_cpu_flags = 0x0202u;
static int s_dir_flag = 1;
static uint16_t s_dta_seg = DOS_HAL_DS_SEG;
static uint16_t s_dta_off = 0x0080u;

/* ── Data Directory & File Handle Table (DOS handles 5..63) ─────────────── */
#define DOS_MAX_HANDLES 64
static char s_data_dir[1024] = ".";
static FILE *s_handles[DOS_MAX_HANDLES];
static char s_handle_rel[DOS_MAX_HANDLES][512];
static int s_headless = 0;
static int s_in_rollout_child = 0;
static void (*s_child_exit_hook)(int exit_code) = NULL;
static uint32_t s_headless_ticks = 1u;
static uint32_t s_headless_seed = 1u;
static int s_seed_explicit = 0;
static uint32_t s_post_mapgen_rng_seed = 0u;

/* ── VGA DAC Port State (0x3C7/0x3C8/0x3C9/0x3DA) ───────────────────────── */
static uint8_t s_dac_write_idx = 0;
static uint8_t s_dac_write_comp = 0;
static uint8_t s_dac_write_rgb[3];
static uint8_t s_dac_read_idx = 0;
static uint8_t s_dac_read_comp = 0;
static uint32_t s_vga_status_polls = 0;

/* ── MCB Conventional Paragraph Allocator (0x3400..0x9F00) ──────────────── */
#define MAX_MCB_BLOCKS 256
typedef struct {
    uint16_t seg;
    uint16_t paras;
    int in_use;
} HalMcbBlock;

static HalMcbBlock s_mcbs[MAX_MCB_BLOCKS];
static int s_mcb_count = 0;
static uint16_t s_heap_next_seg = DOS_HAL_HEAP_START;

/* ── Internal little-endian helpers ─────────────────────────────────────── */
static inline uint16_t rd16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static inline void wr16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)(v >> 8);
}
static inline uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static inline void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}
static inline uint32_t seg_off_lin(uint16_t seg, uint16_t off) {
    return ((((uint32_t)seg << 4) + (uint32_t)off) & 0xFFFFFu);
}

/* ── Synthetic Far-Pointer Registry for 64-bit Host Stack/Heap Buffers ────
 * Maps non-DOS-RAM host pointers (e.g. local C arrays uint8_t filename[80],
 * file_record[202]) to synthetic segments 0xD000..0xDFFF with offset 0 so
 * 16-bit DOS far (seg:off) code can read/write them directly via ES/DS/far. */
#define HOST_FAR_SEG_BASE 0xD000u
#define HOST_FAR_SLOTS    4096u
static uint8_t *s_host_far_ptrs[HOST_FAR_SLOTS];
static uint32_t s_host_far_next = 0;

/* Synthetic Near-Pointer Registry for 64-bit host stack/heap buffers passed
 * through 16-bit DS-offset APIs (e.g. draw_terrain_sprite stack descriptors,
 * call_chain_0062_11B4 text buffers). Uses free upper DGROUP 0xFE00..0xFFFF. */
#define HOST_NEAR_OFF_BASE 0xFE00u
#define HOST_NEAR_SLOTS    512u
static uint8_t *s_host_near_ptrs[HOST_NEAR_SLOTS];
static uint32_t s_host_near_next = 0;

static uint16_t register_host_near_ptr(const void *p) {
    uint32_t i, slot;
    for (i = 1; i <= 64u; ++i) {
        uint32_t idx = (s_host_near_next - i) & (HOST_NEAR_SLOTS - 1u);
        if (s_host_near_ptrs[idx] == (const uint8_t *)p) {
            return (uint16_t)(HOST_NEAR_OFF_BASE + idx);
        }
    }
    slot = (s_host_near_next++) & (HOST_NEAR_SLOTS - 1u);
    s_host_near_ptrs[slot] = (uint8_t *)(uintptr_t)p;
    return (uint16_t)(HOST_NEAR_OFF_BASE + slot);
}

static uint16_t register_host_far_ptr(const void *p) {
    uint32_t i, slot;
    for (i = 1; i <= 64u; ++i) {
        uint32_t idx = (s_host_far_next - i) & (HOST_FAR_SLOTS - 1u);
        if (s_host_far_ptrs[idx] == (const uint8_t *)p) {
            return (uint16_t)(HOST_FAR_SEG_BASE + idx);
        }
    }
    slot = (s_host_far_next++) & (HOST_FAR_SLOTS - 1u);
    s_host_far_ptrs[slot] = (uint8_t *)(uintptr_t)p;
    return (uint16_t)(HOST_FAR_SEG_BASE + slot);
}

static inline uint8_t *dos_resolve_segoff(uint16_t seg, uint16_t off) {
    if (seg >= HOST_FAR_SEG_BASE && seg < HOST_FAR_SEG_BASE + HOST_FAR_SLOTS) {
        uint8_t *base = s_host_far_ptrs[seg - HOST_FAR_SEG_BASE];
        if (base) return base + off;
    }
    if ((seg == DOS_HAL_DS_SEG || seg == 0x1B5Au) && off >= HOST_NEAR_OFF_BASE) {
        uint8_t *base = s_host_near_ptrs[off - HOST_NEAR_OFF_BASE];
        if (base) return base;
    }
    return g_dos_ram + seg_off_lin(seg, off);
}

uint16_t dos_ptr_to_seg(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t ds_b = (uintptr_t)g_dos_ds;
    uintptr_t ram_b = (uintptr_t)g_dos_ram;
    if (!p) return 0;
    if (a >= ds_b && a < ds_b + 0x10000u) return DOS_HAL_DS_SEG;
    if (a >= ram_b && a < ram_b + DOS_HAL_RAM_SIZE) return (uint16_t)((a - ram_b) >> 4);
    return register_host_far_ptr(p);
}

uint16_t dos_ptr_to_off(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t ds_b = (uintptr_t)g_dos_ds;
    uintptr_t ram_b = (uintptr_t)g_dos_ram;
    if (!p) return 0;
    if (a >= ds_b && a < ds_b + 0x10000u) return (uint16_t)(a - ds_b);
    if (a >= ram_b && a < ram_b + DOS_HAL_RAM_SIZE) return (uint16_t)((a - ram_b) & 0x0Fu);
    return 0;
}

uint32_t dos_ptr_to_far32(const void *p) {
    if (!p) return 0;
    return ((uint32_t)dos_ptr_to_seg(p) << 16) | (uint32_t)dos_ptr_to_off(p);
}

/* Strip DOS drive prefix ("C:\..."), leading slashes, and "./" segments */
static const char *normalize_dos_path(const char *dos_path, char *buf, size_t cap) {
    const char *p = dos_path ? dos_path : "";
    size_t i = 0;
    if (p[0] && p[1] == ':') p += 2;
    for (;;) {
        while (*p == '\\' || *p == '/') p++;
        if (p[0] == '.' && (p[1] == '\\' || p[1] == '/')) {
            p += 2;
            continue;
        }
        break;
    }
    while (*p && i + 1 < cap) {
        buf[i++] = (*p == '\\') ? '/' : *p;
        p++;
    }
    buf[i] = '\0';
    return buf;
}

/* Case-insensitive create/truncate in s_data_dir so MEMFS never duplicates files */
static FILE *dos_fcreate_ci(const char *data_dir, const char *norm_rel) {
    char full[1024];
    DIR *d = opendir(data_dir);
    if (d) {
        struct dirent *ent;
        while ((ent = readdir(d)) != NULL) {
            if (strcasecmp(ent->d_name, norm_rel) == 0) {
                snprintf(full, sizeof(full), "%s/%s", data_dir, ent->d_name);
                closedir(d);
                return fopen(full, "w+b");
            }
        }
        closedir(d);
    }
    snprintf(full, sizeof(full), "%s/%s", data_dir, norm_rel);
    return fopen(full, "w+b");
}

static int alloc_dos_handle_named(FILE *fp, const char *rel) {
    int h;
    for (h = 5; h < DOS_MAX_HANDLES; ++h) {
        if (!s_handles[h]) {
            s_handles[h] = fp;
            if (rel && rel[0]) {
                snprintf(s_handle_rel[h], sizeof(s_handle_rel[h]), "%s", rel);
            } else {
                s_handle_rel[h][0] = '\0';
            }
            return h;
        }
    }
    return -1;
}

static int alloc_dos_handle(FILE *fp) {
    return alloc_dos_handle_named(fp, NULL);
}

/* ── Lifecycle & Loaders ────────────────────────────────────────────────── */
int dos_hal_init(const char *data_dir, const DosSdlConfig *cfg) {
    int i;
    if (data_dir && data_dir[0]) {
        snprintf(s_data_dir, sizeof(s_data_dir), "%s", data_dir);
    }
    for (i = 0; i < DOS_MAX_HANDLES; ++i) {
        s_handles[i] = NULL;
        s_handle_rel[i][0] = '\0';
    }
    s_handles[0] = stdin;
    s_handles[1] = stdout;
    s_handles[2] = stderr;
    s_mcb_count = 0;
    s_heap_next_seg = DOS_HAL_HEAP_START;
    s_ds_seg = DOS_HAL_DS_SEG;
    s_es_seg = DOS_HAL_DS_SEG;
    s_ss_seg = DOS_HAL_DS_SEG;
    s_headless = cfg ? cfg->headless : 0;

    if (dos_sdl_init(cfg) != 0) return -1;
    dos_audio_init(s_data_dir, cfg ? (cfg->headless || cfg->no_audio) : 1);
    return 0;
}

static void cleanup_script_and_record(void);

void dos_hal_shutdown(void) {
    int i;
    cleanup_script_and_record();
    for (i = 5; i < DOS_MAX_HANDLES; ++i) {
        if (s_handles[i]) {
            fclose(s_handles[i]);
            s_handles[i] = NULL;
        }
    }
    dos_audio_shutdown();
    dos_sdl_shutdown();
}

int dos_hal_load_viceroy_dgroup(const char *data_dir) {
    size_t sz = 0;
    uint8_t *exe = dos_read_file_ci(data_dir ? data_dir : s_data_dir, "VICEROY.EXE", &sz);
    uint16_t hdr_paras;
    size_t hdr_bytes, dgroup_off, copy_len;
    if (!exe || sz < 64 || exe[0] != 'M' || exe[1] != 'Z') {
        free(exe);
        return -1;
    }
    hdr_paras = rd16(exe + 8);
    hdr_bytes = (size_t)hdr_paras * 16u;
    /* Compute exact MZ load-image end (before appended VROOMM overlays);
     * DGROUP bytes beyond mz_end are zero-initialized DOS BSS! */
    {
        uint16_t e_cblp = rd16(exe + 2);
        uint16_t e_cp = rd16(exe + 4);
        size_t mz_end = (size_t)e_cp * 512u - (e_cblp ? (512u - (size_t)e_cblp) : 0u);
        if (mz_end > sz) mz_end = sz;
        /* DGROUP link-time segment is 0x1B5A relative to MZ image start */
        dgroup_off = hdr_bytes + (size_t)0x1B5Au * 16u;
        if (dgroup_off >= mz_end) {
            free(exe);
            return -2;
        }
        copy_len = mz_end - dgroup_off;
    }
    if (copy_len > 0x10000u) copy_len = 0x10000u;
    memset(g_dos_ds, 0, 0x10000u);
    memcpy(g_dos_ds, exe + dgroup_off, copy_len);
    free(exe);
    dos_hal_hydrate_host_structs();
    dos_hal_sync_ptr_slots_from_ds();
    return 0;
}

int dos_hal_load_memdump(const char *memdump_path) {
    FILE *fp = fopen(memdump_path, "rb");
    size_t n;
    if (!fp) return -1;
    n = fread(g_dos_ram, 1, DOS_HAL_RAM_SIZE, fp);
    fclose(fp);
    if (n != DOS_HAL_RAM_SIZE) return -2;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_NATION_UNIT_CAP) || defined(COL_PATCH_EXPANDED_UNIT_LIMIT)
    /* Vanilla MEMDUMP.BIN stores Unit[] at DS:0x3144; mirror into relocated DS:0xA900. */
    memcpy(g_dos_ds + 0xA900u, g_dos_ds + 0x3144u, 300u * 28u);
#endif
    dos_hal_hydrate_host_structs();
    dos_hal_sync_ptr_slots_from_ds();
    return 0;
}

int dos_hal_load_palette_file(const char *filename) {
    size_t sz = 0;
    uint8_t *pal = dos_read_file_ci(s_data_dir, filename ? filename : "VICEROY.PAL", &sz);
    if (!pal) return -1;
    if (sz >= 768) {
        /* Standard 768-byte 6-bit VGA DAC palette (skip MADSPACK if raw) */
        const uint8_t *rgb = pal;
        if (sz >= 776 && memcmp(pal, "MADSPACK", 8) == 0) {
            DosMadsPack pack;
            free(pal);
            if (dos_madspack_load(s_data_dir, filename ? filename : "VICEROY.PAL", &pack) == 0) {
                int s;
                for (s = 0; s < pack.section_count; ++s) {
                    if (pack.section_sizes[s] >= 768) {
                        dos_vga_load_dac_768(pack.sections[s]);
                        dos_madspack_free(&pack);
                        return 0;
                    }
                }
                dos_madspack_free(&pack);
            }
            return -2;
        }
        dos_vga_load_dac_768(rgb);
    }
    free(pal);
    return 0;
}

void dos_hal_present_vga(void) {
    if (!s_headless) {
        static uint32_t s_last_present_ms = 0;
        static int s_has_presented = 0;
        uint32_t now = dos_sdl_ms();
        if (s_has_presented && (now - s_last_present_ms) < 16u) {
            return;
        }
        if (s_has_presented && !dos_vga_is_dac_dirty() &&
            memcmp(dos_vga_ram, g_dos_ram + DOS_HAL_VGA_BASE, DOS_VGA_SIZE) == 0) {
            return;
        }
        s_last_present_ms = now;
        s_has_presented = 1;
    }
    memcpy(dos_vga_ram, g_dos_ram + DOS_HAL_VGA_BASE, DOS_VGA_SIZE);
    dos_vga_clear_dac_dirty();
    dos_vga_present();
}

int dos_hal_save_ppm(const char *path) {
    memcpy(dos_vga_ram, g_dos_ram + DOS_HAL_VGA_BASE, DOS_VGA_SIZE);
    return dos_vga_save_ppm(path);
}

/* External writable pointer slots emitted by gen_ds_layout.S */
extern void *g_dos_ptr_slot_84FC __attribute__((weak));
extern void *g_dos_ptr_slot_8542 __attribute__((weak));
extern void *g_dos_ptr_slot_8D4A __attribute__((weak));
extern void *g_dos_ptr_slot_8D4E __attribute__((weak));

static void sync_near_slot(void **slot, uint16_t ds_off) {
    uint16_t off;
    if (!slot) return;
    off = rd16(g_dos_ds + ds_off);
    *slot = off ? (void *)(g_dos_ds + off) : NULL;
}

void dos_hal_sync_ptr_slots_from_ds(void) {
    sync_near_slot(&g_dos_ptr_slot_84FC, 0x84FCu);
    sync_near_slot(&g_dos_ptr_slot_8542, 0x8542u);
    sync_near_slot(&g_dos_ptr_slot_8D4A, 0x8D4Au);
    sync_near_slot(&g_dos_ptr_slot_8D4E, 0x8D4Eu);
}

void *dos_hal_read_far_slot(uint16_t ds_off) {
    uint16_t off = rd16(g_dos_ds + ds_off);
    uint16_t seg = rd16(g_dos_ds + ds_off + 2u);
    if (!seg && !off) return NULL;
    return (void *)dos_resolve_segoff(seg, off);
}

void *dos_hal_read_near_slot(uint16_t ds_off) {
    uint16_t off = rd16(g_dos_ds + ds_off);
    if (!off) return NULL;
    return (void *)(g_dos_ds + off);
}

/* ── 16-bit Real-Mode Memory & Segment Primitives (dos_* / casm_*) ──────── */
uint8_t *dos_make_far_ptr(uint16_t seg, uint16_t off) {
    if (seg == 0 && off == 0) return NULL;
    return dos_resolve_segoff(seg, off);
}

uint8_t *dos_far_ptr_from_u32(uint32_t v) {
    return dos_make_far_ptr((uint16_t)(v >> 16), (uint16_t)(v & 0xFFFFu));
}

uint8_t *casm_native_ds_ptr(uint16_t off) {
    if (off >= HOST_NEAR_OFF_BASE) {
        uint8_t *base = s_host_near_ptrs[off - HOST_NEAR_OFF_BASE];
        if (base) return base;
    }
    return g_dos_ds + off;
}

uint16_t casm_native_ptr_to_ds16(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t ds_b = (uintptr_t)g_dos_ds;
    if (!p) return 0;
    if (a >= ds_b && a < ds_b + 0x10000u) return (uint16_t)(a - ds_b);
    return register_host_near_ptr(p);
}

uint16_t dos_load_es_offset(const void *p) {
    if (!p) {
        s_es_seg = 0;
        return 0;
    }
    s_es_seg = dos_ptr_to_seg(p);
    return dos_ptr_to_off(p);
}

uint16_t dos_get_ds(void) { return s_ds_seg; }
uint16_t dos_get_es(void) { return s_es_seg; }
uint16_t dos_get_ss(void) { return s_ss_seg; }
uint16_t dos_get_cs(void) { return s_cs_seg; }
void dos_set_ds(uint16_t seg) {
    if (seg == 0x1B5Au) seg = DOS_HAL_DS_SEG; /* Link-time DGROUP relocation */
    s_ds_seg = seg;
}
void dos_set_es(uint16_t seg) {
    if (seg == 0x1B5Au) seg = DOS_HAL_DS_SEG; /* Link-time DGROUP relocation */
    s_es_seg = seg;
}

uint16_t dos_lds_ds(uint16_t off) {
    const uint8_t *p = dos_resolve_segoff(s_ds_seg, off);
    uint16_t new_off = rd16(p);
    uint16_t new_seg = rd16(p + 2u);
    s_ds_seg = new_seg;
    return new_off;
}

uint16_t dos_lds_es(uint16_t off) {
    const uint8_t *p = dos_resolve_segoff(s_es_seg, off);
    uint16_t new_off = rd16(p);
    uint16_t new_seg = rd16(p + 2u);
    s_ds_seg = new_seg;
    return new_off;
}

uint16_t dos_lds_ptr(uint8_t *ptr) {
    if (!ptr) {
        s_ds_seg = 0;
        return 0;
    }
    s_ds_seg = dos_ptr_to_seg(ptr);
    return dos_ptr_to_off(ptr);
}

uint8_t dos_es_load8(uint16_t off) { return *dos_resolve_segoff(s_es_seg, off); }
uint16_t dos_es_load16(uint16_t off) { return rd16(dos_resolve_segoff(s_es_seg, off)); }
void dos_es_store8(uint16_t off, uint8_t v) { *dos_resolve_segoff(s_es_seg, off) = v; }
void dos_es_store16(uint16_t off, uint16_t v) { wr16(dos_resolve_segoff(s_es_seg, off), v); }

uint8_t dos_ds_load8(uint16_t off) { return *dos_resolve_segoff(s_ds_seg, off); }
uint16_t dos_ds_load16(uint16_t off) { return rd16(dos_resolve_segoff(s_ds_seg, off)); }
void dos_ds_store8(uint16_t off, uint8_t v) { *dos_resolve_segoff(s_ds_seg, off) = v; }
void dos_ds_store16(uint16_t off, uint16_t v) { wr16(dos_resolve_segoff(s_ds_seg, off), v); }

void dos_ds_add32(uint16_t off, uint32_t delta) {
    uint8_t *p = dos_resolve_segoff(s_ds_seg, off);
    wr32(p, rd32(p) + delta);
}

uint8_t dos_ss_load8(uint16_t off) { return *dos_resolve_segoff(s_ss_seg, off); }
uint16_t dos_ss_load16(uint16_t off) { return rd16(dos_resolve_segoff(s_ss_seg, off)); }
uint8_t dos_cs_load8(uint16_t off) { return *dos_resolve_segoff(s_cs_seg, off); }
uint16_t dos_cs_load16(uint16_t off) { return rd16(dos_resolve_segoff(s_cs_seg, off)); }

uint32_t dos_far_read32(uint16_t seg, uint16_t off) { return rd32(dos_resolve_segoff(seg, off)); }
void dos_far_write32(uint16_t seg, uint16_t off, uint32_t v) { wr32(dos_resolve_segoff(seg, off), v); }
uint32_t dos_relocated_address(uint16_t seg, uint16_t off) { return ((uint32_t)seg << 16) | (uint32_t)off; }
void dos_clear_direction_flag(void) { s_dir_flag = 1; }
void dos_set_direction_flag(void) { s_dir_flag = -1; }

void casm_cli(void) { s_cpu_flags &= (uint16_t)~0x0200u; }
void casm_sti(void) { s_cpu_flags |= 0x0200u; }
uint16_t casm_save_flags(void) { return s_cpu_flags; }
void casm_restore_flags(uint16_t f) { s_cpu_flags = f; }
uint8_t casm_atomic_xchg8(uint8_t *ptr, uint8_t val) {
    uint8_t old = ptr ? *ptr : 0;
    if (ptr) *ptr = val;
    return old;
}

/* ── VGA & PIT Port I/O (0x3C7/0x3C8/0x3C9/0x3DA/0x40) ──────────────────── */
uint8_t casm_in8(uint16_t port) {
    if (port == 0x3DAu) {
        s_vga_status_polls++;
        if ((s_vga_status_polls & 0x03u) == 0 && !s_headless) {
            dos_sdl_poll_events();
            dos_hal_present_vga();
        }
        return (s_vga_status_polls & 1u) ? 0x09u : 0x00u;
    }
    if (port == 0x3C9u) {
        uint8_t v = dos_vga_dac[(int)s_dac_read_idx * 3 + s_dac_read_comp];
        s_dac_read_comp++;
        if (s_dac_read_comp >= 3) {
            s_dac_read_comp = 0;
            s_dac_read_idx++;
        }
        return v;
    }
    if (port == 0x40u) {
        if (s_seed_explicit || (s_headless && s_headless_seed != 1u)) {
            return (uint8_t)((s_headless_ticks++) * 1193u);
        }
        return (uint8_t)(dos_sdl_ms() * 1193u);
    }
    return 0;
}

void casm_out8(uint16_t port, uint8_t value) {
    if (port == 0x3C7u) {
        s_dac_read_idx = value;
        s_dac_read_comp = 0;
    } else if (port == 0x3C8u) {
        s_dac_write_idx = value;
        s_dac_write_comp = 0;
    } else if (port == 0x3C9u) {
        s_dac_write_rgb[s_dac_write_comp++] = (uint8_t)(value & 0x3Fu);
        if (s_dac_write_comp >= 3) {
            dos_vga_set_dac_rgb6(s_dac_write_idx, s_dac_write_rgb[0], s_dac_write_rgb[1], s_dac_write_rgb[2]);
            s_dac_write_comp = 0;
            s_dac_write_idx++;
        }
    }
}

uint32_t casm_lodsb8(uint16_t off) {
    uint8_t b = dos_ds_load8(off);
    uint16_t next = (uint16_t)(off + s_dir_flag);
    return ((uint32_t)next << 16) | (uint32_t)b;
}

uint16_t casm_stosb(uint16_t off, uint8_t val) {
    dos_es_store8(off, val);
    return (uint16_t)(off + s_dir_flag);
}

uint16_t casm_outsb(uint16_t port, uint16_t off) {
    casm_out8(port, dos_ds_load8(off));
    return (uint16_t)(off + s_dir_flag);
}

uint16_t casm_rep_outsb(uint16_t port, uint16_t off, uint16_t count) {
    uint16_t i;
    for (i = 0; i < count; ++i) {
        casm_out8(port, dos_ds_load8(off));
        off = (uint16_t)(off + s_dir_flag);
    }
    return off;
}

uint16_t casm_insb(uint16_t port, uint16_t off) {
    dos_es_store8(off, casm_in8(port));
    return (uint16_t)(off + s_dir_flag);
}

/* ── Conventional Memory MCB Allocator (0x3400..0x9F00) ─────────────────── */
static void mcb_coalesce_from(int idx) {
    while (idx + 1 < s_mcb_count &&
           !s_mcbs[idx].in_use && !s_mcbs[idx + 1].in_use &&
           (uint16_t)(s_mcbs[idx].seg + s_mcbs[idx].paras) == s_mcbs[idx + 1].seg) {
        s_mcbs[idx].paras = (uint16_t)(s_mcbs[idx].paras + s_mcbs[idx + 1].paras);
        memmove(&s_mcbs[idx + 1], &s_mcbs[idx + 2],
                (size_t)(s_mcb_count - idx - 2) * sizeof(HalMcbBlock));
        s_mcb_count--;
    }
    while (s_mcb_count > 0 && !s_mcbs[s_mcb_count - 1].in_use &&
           (uint16_t)(s_mcbs[s_mcb_count - 1].seg + s_mcbs[s_mcb_count - 1].paras) == s_heap_next_seg) {
        s_heap_next_seg = s_mcbs[s_mcb_count - 1].seg;
        s_mcb_count--;
    }
}

uint16_t dos_alloc_paragraphs(uint16_t paragraphs) {
    int i;
    if (paragraphs == 0) paragraphs = 1;
    /* First try reusing a freed block of sufficient size, splitting any remainder */
    for (i = 0; i < s_mcb_count; ++i) {
        if (!s_mcbs[i].in_use && s_mcbs[i].paras >= paragraphs) {
            if (s_mcbs[i].paras > paragraphs && s_mcb_count < MAX_MCB_BLOCKS) {
                memmove(&s_mcbs[i + 2], &s_mcbs[i + 1],
                        (size_t)(s_mcb_count - i - 1) * sizeof(HalMcbBlock));
                s_mcbs[i + 1].seg = (uint16_t)(s_mcbs[i].seg + paragraphs);
                s_mcbs[i + 1].paras = (uint16_t)(s_mcbs[i].paras - paragraphs);
                s_mcbs[i + 1].in_use = 0;
                s_mcbs[i].paras = paragraphs;
                s_mcb_count++;
            }
            s_mcbs[i].in_use = 1;
            memset(g_dos_ram + ((uint32_t)s_mcbs[i].seg << 4), 0, (size_t)paragraphs * 16u);
            return s_mcbs[i].seg;
        }
    }
    if ((uint32_t)s_heap_next_seg + (uint32_t)paragraphs > DOS_HAL_HEAP_END) {
        fprintf(stderr, "[dos_hal] OOM dos_alloc_paragraphs(%u) next=0x%04X end=0x%04X\n",
                paragraphs, s_heap_next_seg, DOS_HAL_HEAP_END);
        return 0;
    }
    if (s_mcb_count < MAX_MCB_BLOCKS) {
        uint16_t seg = s_heap_next_seg;
        s_mcbs[s_mcb_count].seg = seg;
        s_mcbs[s_mcb_count].paras = paragraphs;
        s_mcbs[s_mcb_count].in_use = 1;
        s_mcb_count++;
        s_heap_next_seg = (uint16_t)(s_heap_next_seg + paragraphs);
        memset(g_dos_ram + ((uint32_t)seg << 4), 0, (size_t)paragraphs * 16u);
        return seg;
    }
    return 0;
}

static uint16_t free_segment(uint16_t seg) {
    int i;
    for (i = 0; i < s_mcb_count; ++i) {
        if (s_mcbs[i].seg == seg && s_mcbs[i].in_use) {
            s_mcbs[i].in_use = 0;
            while (i > 0 && !s_mcbs[i - 1].in_use &&
                   (uint16_t)(s_mcbs[i - 1].seg + s_mcbs[i - 1].paras) == s_mcbs[i].seg) {
                --i;
            }
            mcb_coalesce_from(i);
            return 0;
        }
    }
    return 9; /* Invalid MCB */
}

uint16_t dos_free_block(const void *block) {
    uintptr_t a = (uintptr_t)block, ram_b = (uintptr_t)g_dos_ram;
    if (a >= ram_b && a < ram_b + DOS_HAL_RAM_SIZE) {
        return free_segment((uint16_t)((a - ram_b) >> 4));
    }
    return 0;
}

uint16_t dos_resize_block(const void *block, uint16_t paragraphs) {
    uintptr_t a = (uintptr_t)block, ram_b = (uintptr_t)g_dos_ram;
    uint16_t seg;
    int i;
    if (a < ram_b || a >= ram_b + DOS_HAL_RAM_SIZE) return 9;
    if (paragraphs == 0) paragraphs = 1;
    seg = (uint16_t)((a - ram_b) >> 4);
    for (i = 0; i < s_mcb_count; ++i) {
        if (s_mcbs[i].seg == seg && s_mcbs[i].in_use) {
            if (paragraphs <= s_mcbs[i].paras) {
                uint16_t extra = (uint16_t)(s_mcbs[i].paras - paragraphs);
                if (extra > 0 && s_mcb_count < MAX_MCB_BLOCKS) {
                    memmove(&s_mcbs[i + 2], &s_mcbs[i + 1],
                            (size_t)(s_mcb_count - i - 1) * sizeof(HalMcbBlock));
                    s_mcbs[i + 1].seg = (uint16_t)(seg + paragraphs);
                    s_mcbs[i + 1].paras = extra;
                    s_mcbs[i + 1].in_use = 0;
                    s_mcbs[i].paras = paragraphs;
                    s_mcb_count++;
                    mcb_coalesce_from(i + 1);
                }
                return 0;
            }
            if (i + 1 < s_mcb_count && !s_mcbs[i + 1].in_use &&
                (uint16_t)(seg + s_mcbs[i].paras) == s_mcbs[i + 1].seg &&
                (uint32_t)s_mcbs[i].paras + s_mcbs[i + 1].paras >= paragraphs) {
                uint16_t need = (uint16_t)(paragraphs - s_mcbs[i].paras);
                if (s_mcbs[i + 1].paras == need) {
                    memmove(&s_mcbs[i + 1], &s_mcbs[i + 2],
                            (size_t)(s_mcb_count - i - 2) * sizeof(HalMcbBlock));
                    s_mcb_count--;
                } else {
                    s_mcbs[i + 1].seg = (uint16_t)(s_mcbs[i + 1].seg + need);
                    s_mcbs[i + 1].paras = (uint16_t)(s_mcbs[i + 1].paras - need);
                }
                s_mcbs[i].paras = paragraphs;
                return 0;
            }
            if (i == s_mcb_count - 1 &&
                (uint16_t)(seg + s_mcbs[i].paras) == s_heap_next_seg &&
                (uint32_t)seg + paragraphs <= DOS_HAL_HEAP_END) {
                s_heap_next_seg = (uint16_t)(seg + paragraphs);
                s_mcbs[i].paras = paragraphs;
                return 0;
            }
            return 8; /* Insufficient memory */
        }
    }
    return 9; /* Invalid MCB */
}

uint32_t dos_query_max_conventional_bytes(void) {
    uint32_t best = (s_heap_next_seg < DOS_HAL_HEAP_END)
                    ? (uint32_t)(DOS_HAL_HEAP_END - s_heap_next_seg) * 16u : 0u;
    int i;
    for (i = 0; i < s_mcb_count; ++i) {
        if (!s_mcbs[i].in_use) {
            uint32_t b = (uint32_t)s_mcbs[i].paras * 16u;
            if (b > best) best = b;
        }
    }
    return best;
}

uint16_t dos_get_version(void) { return 0x0005u; /* MS-DOS 5.0 */ }

/* ── Keyboard Scan/ASCII Translation ────────────────────────────────────── */
static uint16_t key_event_to_bios16(const DosKeyEvent *ev) {
    static const uint8_t alt_sc[26] = {
        0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
        0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C
    };
    switch (ev->key) {
        case DOS_KEY_UP:    return 0x4800u;
        case DOS_KEY_DOWN:  return 0x5000u;
        case DOS_KEY_LEFT:  return 0x4B00u;
        case DOS_KEY_RIGHT: return 0x4D00u;
        case DOS_KEY_HOME:  return 0x4700u;
        case DOS_KEY_END:   return 0x4F00u;
        case DOS_KEY_PGUP:  return 0x4900u;
        case DOS_KEY_PGDN:  return 0x5100u;
        case DOS_KEY_F1:    return 0x3B00u;
        case DOS_KEY_F2:    return 0x3C00u;
        case DOS_KEY_F3:    return 0x3D00u;
        case DOS_KEY_F4:    return 0x3E00u;
        case DOS_KEY_F5:    return 0x3F00u;
        case DOS_KEY_F6:    return 0x4000u;
        case DOS_KEY_F7:    return 0x4100u;
        case DOS_KEY_F8:    return 0x4200u;
        case DOS_KEY_F9:    return 0x4300u;
        case DOS_KEY_F10:   return 0x4400u;
        case DOS_KEY_DELETE:return 0x5300u;
        case 13:            return 0x1C0Du;
        case 27:            return 0x011Bu;
        case 8:             return 0x0E08u;
        case 9:             return (ev->mods & 1u) ? 0x0F00u : 0x0F09u;
        case ' ':           return 0x3920u;
        default:
            if (ev->key > 0 && ev->key < 128) {
                int lo = tolower(ev->key);
                if ((ev->mods & 4u) && lo >= 'a' && lo <= 'z') {
                    return (uint16_t)((uint16_t)alt_sc[lo - 'a'] << 8);
                }
                if ((ev->mods & 2u) && lo >= 'a' && lo <= 'z') {
                    return (uint16_t)(lo - 'a' + 1);
                }
                return (uint16_t)(ev->key & 0xFF);
            }
            return 0;
    }
}

static int s_peeked_valid = 0;
static DosKeyEvent s_peeked_key;

typedef struct {
    uint8_t kind;   /* 0=key, 1=click, 2=drag, 3=hold */
    uint8_t btn;    /* 1=left, 2=right */
    uint16_t key;
    uint16_t x1, y1;
    uint16_t x2, y2;
} ScriptEvent;

static ScriptEvent *s_script_events = NULL;
static int s_script_cap = 0;
static int s_script_count = 0;
static int s_script_pos = 0;
static int s_script_enabled = 0;
static int s_script_paused = 0;
static int s_script_quiet = 0;
static int s_autoplay_enabled = 0;
static int s_uauto_driving = 0;
static int s_key_delay_ms = -1;       /* -1 = auto (0 headless, 35 live) */
static uint32_t s_last_inject_ms = 0;
static int s_sim_speed_override = 0;
static int s_fast_ai = 0;
static FILE *s_record_fp = NULL;
static int s_record_col = 0;
static char s_script_shot[1024] = "";
static int s_mouse_phase = 0;
static int s_mouse_armed = 0;
static int s_mouse_wait_polls = 0;
static uint16_t s_script_mouse_x = 160;
static uint16_t s_script_mouse_y = 100;
static char s_snap_dir[512] = "";
static int s_snap_indices[256];
static int s_snap_count = 0;
static int s_snap_next = 0;
static int s_snap_every = 0;

void dos_hal_set_snap_events(const char *dir, const char *indices_csv) {
    int i, j;
    s_snap_dir[0] = '\0';
    s_snap_count = 0;
    s_snap_next = 0;
    s_snap_every = 0;
    if (!dir || !dir[0] || !indices_csv || !indices_csv[0]) return;
    snprintf(s_snap_dir, sizeof(s_snap_dir), "%s", dir);
    if (strncmp(indices_csv, "every:", 6) == 0) {
        s_snap_every = atoi(indices_csv + 6);
        if (s_snap_every < 1) s_snap_every = 1;
        return;
    }
    {
        const char *p = indices_csv;
        while (*p && s_snap_count < 256) {
            while (*p && (*p == ',' || *p == ' ' || *p == '\t')) p++;
            if (!*p) break;
            s_snap_indices[s_snap_count++] = (int)strtol(p, (char **)&p, 10);
        }
    }
    /* Sort ascending */
    for (i = 0; i < s_snap_count; ++i) {
        for (j = i + 1; j < s_snap_count; ++j) {
            if (s_snap_indices[j] < s_snap_indices[i]) {
                int tmp = s_snap_indices[i];
                s_snap_indices[i] = s_snap_indices[j];
                s_snap_indices[j] = tmp;
            }
        }
    }
}

static void hal_maybe_snap_event(int ev_index) {
    if (!s_snap_dir[0]) return;
    if (s_snap_every > 0) {
        int near_end = (s_script_count > 40 && ev_index >= s_script_count - 40);
        if (ev_index < 40 || near_end || (ev_index % s_snap_every) == 0) {
            char path[768];
            uint16_t yr = rd16(g_dos_ds + 0x538Au);
            snprintf(path, sizeof(path), "%s/ev_%05d_yr%04u.ppm",
                     s_snap_dir, ev_index, (unsigned)yr);
            dos_hal_save_ppm(path);
        }
        return;
    }
    if (s_snap_next >= s_snap_count) return;
    while (s_snap_next < s_snap_count && s_snap_indices[s_snap_next] < ev_index) {
        s_snap_next++;
    }
    if (s_snap_next < s_snap_count && s_snap_indices[s_snap_next] == ev_index) {
        char path[768];
        uint16_t yr = rd16(g_dos_ds + 0x538Au);
        snprintf(path, sizeof(path), "%s/ev_%04d_yr%04u.ppm",
                 s_snap_dir, ev_index, (unsigned)yr);
        dos_hal_save_ppm(path);
        fprintf(stderr, "[native39-snap] Saved %s (ev=%d yr=%u)\n", path, ev_index, (unsigned)yr);
        s_snap_next++;
    }
}

static void push_script_event(const ScriptEvent *ev) {
    if (s_script_count >= s_script_cap) {
        int new_cap = s_script_cap ? (s_script_cap * 2) : 4096;
        ScriptEvent *nb = (ScriptEvent *)realloc(s_script_events, (size_t)new_cap * sizeof(ScriptEvent));
        if (!nb) return;
        s_script_events = nb;
        s_script_cap = new_cap;
    }
    s_script_events[s_script_count++] = *ev;
}

void dos_hal_set_headless_seed(uint32_t seed) {
    s_headless_seed = seed ? seed : 1u;
    s_headless_ticks = s_headless_seed;
}

void dos_hal_set_seed_explicit(uint32_t seed) {
    s_seed_explicit = 1;
    s_headless_seed = seed ? seed : 1u;
    s_headless_ticks = s_headless_seed;
}

extern void crt_srand_and_rand(uint16_t seed);
extern uint16_t crt_rand_body(void);

void dos_hal_set_post_mapgen_rng_seed(uint32_t seed) {
    s_post_mapgen_rng_seed = seed;
}

uint32_t dos_hal_get_post_mapgen_rng_seed(void) {
    return s_post_mapgen_rng_seed;
}

void dos_hal_reseed_rollout(uint32_t seed) {
    uint32_t s = seed ? seed : 1u;
    uint16_t s16 = (uint16_t)((s ^ (s >> 16)) & 0xFFFFu);
    if (s16 == 0u) s16 = 0x5A3Cu;
    s_seed_explicit = 1;
    s_headless_seed = s;
    s_headless_ticks = s;
    srand((unsigned int)s);
    crt_srand_and_rand(s16);
    (void)crt_rand_body();
}

void dos_hal_disable_recording_in_child(void) {
    int h;
    s_in_rollout_child = 1;
    if (s_record_fp) {
        int rfd = fileno(s_record_fp);
        if (rfd >= 0) close(rfd);
        s_record_fp = NULL;
        s_record_col = 0;
    }
    s_snap_dir[0] = '\0';
    s_snap_count = 0;
    s_snap_every = 0;
    s_snap_next = 0;
    s_script_quiet = 1;
    /* Reopen any inherited DOS read handles independently so child fseek/fread
     * NEVER moves the parent's kernel file description offset! */
    for (h = 5; h < DOS_MAX_HANDLES; ++h) {
        if (s_handles[h] && s_handle_rel[h][0]) {
            long pos = ftell(s_handles[h]);
            FILE *nfp = dos_fopen_ci(s_data_dir, s_handle_rel[h], "rb");
            if (nfp) {
                int old_fd = fileno(s_handles[h]);
                if (pos > 0) fseek(nfp, pos, SEEK_SET);
                if (old_fd >= 0) close(old_fd);
                s_handles[h] = nfp;
            }
        }
    }
}

void dos_hal_set_child_exit_hook(void (*hook)(int exit_code)) {
    s_child_exit_hook = hook;
}

int dos_hal_is_headless(void) {
    return s_headless;
}

int dos_hal_is_rollout_child(void) {
    return s_in_rollout_child;
}

void dos_hal_set_key_delay_ms(int delay_ms) {
    s_key_delay_ms = delay_ms >= 0 ? delay_ms : 0;
}

void dos_hal_set_sim_speed(int speed) {
    if (speed < 1) speed = 1;
    if (speed > 20) speed = 20;
    s_sim_speed_override = speed;
}

void dos_hal_set_fast_ai(int enabled) {
    s_fast_ai = enabled ? 1 : 0;
}

int dos_hal_get_fast_ai(void) {
    return s_fast_ai;
}

static int hal_in_ai_turn(void) {
    uint16_t year = rd16(g_dos_ds + 0x538Au);
    uint16_t unit_count = rd16(g_dos_ds + 0x539Cu);
    int16_t sess = (int16_t)rd16(g_dos_ds + 0x53C2u);
    int16_t tp = (int16_t)rd16(g_dos_ds + 0x53C4u);
    int16_t act = (int16_t)rd16(g_dos_ds + 0x5394u);
    int human = -1, i;
    if (year < 1492u || unit_count == 0u || sess == 0) return 0;
    for (i = 0; i < 4; ++i) {
        if (g_dos_ds[0x540Eu + (uint32_t)i * 52u + 0x31u] == 0u) {
            human = i;
            break;
        }
    }
    /* turn_processing (DS:0x53C4) is 1 inside human ovl01_run_turn_selection and 0
     * during Native AI (ovl_12), European AI (ovl_13), REF (ovl_06), and end-of-turn. */
    if (tp == 0) return 1;
    if (human >= 0 && act != human) return 1;
    return 0;
}

void dos_hal_set_autoplay(int enabled) {
    s_autoplay_enabled = enabled ? 1 : 0;
    if (s_autoplay_enabled) {
        s_script_paused = 0;
        if (!getenv("NATIVE39_VERBOSE")) s_script_quiet = 1;
    }
}

static int s_stream_broadcast = 0;
static int s_stream_spectator = 0;
static int s_script_done_notified = 0;
static uint32_t s_live_input_seq = 0;
static int s_instant_load_slot = -1;

int dos_hal_consume_instant_load_slot(void) {
    int s = s_instant_load_slot;
    s_instant_load_slot = -1;
    return s;
}

int dos_hal_should_autosave(void) {
    static uint32_t s_last_save_seq = 0;
    static uint32_t s_last_save_ms = 0;
    uint32_t now;
    if (s_headless || s_stream_spectator) return 0;
    if (s_script_enabled && s_script_pos < s_script_count) return 0;
    if (s_live_input_seq == s_last_save_seq) return 0;
    now = dos_sdl_ms();
    if (s_last_save_ms != 0u && (now - s_last_save_ms) < 8000u && (s_live_input_seq - s_last_save_seq) < 6u) {
        return 0;
    }
    s_last_save_seq = s_live_input_seq;
    s_last_save_ms = now;
    return 1;
}

static inline int hal_script_active(void) {
    return s_script_enabled && (s_script_pos < s_script_count || s_stream_spectator || s_headless);
}

static void record_token(const char *tok) {
    if (!tok || !tok[0]) return;
    if (!s_stream_spectator && (!s_script_enabled || s_script_pos >= s_script_count)) {
        s_live_input_seq++;
    }
#ifdef __EMSCRIPTEN__
    if (s_stream_broadcast && (!s_script_enabled || s_script_pos >= s_script_count)) {
        EM_ASM({ if (typeof window !== 'undefined' && window.__colOnInput) window.__colOnInput(UTF8ToString($0)); }, tok);
    }
#endif
    if (!s_record_fp) return;
    if (s_record_col > 0) fputc(',', s_record_fp);
    fputs(tok, s_record_fp);
    s_record_col++;
    if (s_record_col >= 16) {
        fputc('\n', s_record_fp);
        s_record_col = 0;
    }
    fflush(s_record_fp);
}

static void record_bios_key(uint16_t k) {
    char buf[32];
    if (!k) return;
    if (!s_record_fp && !s_stream_broadcast) {
        if (!s_stream_spectator && (!s_script_enabled || s_script_pos >= s_script_count)) {
            s_live_input_seq++;
        }
        return;
    }
    switch (k) {
        case 0x1C0Du: record_token("enter"); return;
        case 0x011Bu: record_token("esc"); return;
        case 0x3920u: record_token("space"); return;
        case 0x4800u: record_token("up"); return;
        case 0x5000u: record_token("down"); return;
        case 0x4B00u: record_token("left"); return;
        case 0x4D00u: record_token("right"); return;
        case 0x4700u: record_token("home"); return;
        case 0x4F00u: record_token("end"); return;
        case 0x4900u: record_token("pgup"); return;
        case 0x5100u: record_token("pgdn"); return;
        case 0x0F09u: record_token("tab"); return;
        case 0x0E08u: record_token("bs"); return;
        case 0x3B00u: record_token("f1"); return;
        case 0x3C00u: record_token("f2"); return;
        case 0x3D00u: record_token("f3"); return;
        case 0x3E00u: record_token("f4"); return;
        case 0x3F00u: record_token("f5"); return;
        case 0x4000u: record_token("f6"); return;
        case 0x4100u: record_token("f7"); return;
        case 0x4200u: record_token("f8"); return;
        case 0x4300u: record_token("f9"); return;
        case 0x4400u: record_token("f10"); return;
        default: break;
    }
    if (k >= 1u && k <= 26u) {
        snprintf(buf, sizeof(buf), "ctrl-%c", (char)('a' + (k - 1u)));
        record_token(buf);
        return;
    }
    if ((k & 0xFFu) == 0u) {
        static const uint8_t alt_sc[26] = {
            0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
            0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C
        };
        uint8_t sc = (uint8_t)(k >> 8);
        int i;
        for (i = 0; i < 26; ++i) {
            if (alt_sc[i] == sc) {
                snprintf(buf, sizeof(buf), "alt-%c", (char)('a' + i));
                record_token(buf);
                return;
            }
        }
    }
    if (k > 32u && k < 127u && k != ',' && k != '#' && k != ' ') {
        buf[0] = (char)k;
        buf[1] = '\0';
        record_token(buf);
        return;
    }
    snprintf(buf, sizeof(buf), "0x%04x", (unsigned int)k);
    record_token(buf);
}

static void close_record_file(void) {
    if (s_record_fp) {
        if (s_record_col > 0) fputc('\n', s_record_fp);
        fclose(s_record_fp);
        s_record_fp = NULL;
        s_record_col = 0;
    }
}

static void cleanup_script_and_record(void) {
    close_record_file();
    free(s_script_events);
    s_script_events = NULL;
    s_script_cap = 0;
    s_script_count = 0;
}

int dos_hal_set_record_keys(const char *path) {
    close_record_file();
    if (!path || !path[0]) return 0;
    s_record_fp = fopen(path, "wb");
    if (!s_record_fp) return -1;
    fprintf(s_record_fp, "# colonize_native39 input tape (seed=%u)\n",
            (unsigned int)(s_seed_explicit ? s_headless_seed : 0u));
    fflush(s_record_fp);
    atexit(close_record_file);
    return 0;
}

static void hal_update_window_title(int force) {
    static uint32_t s_last_title_ms = 0;
    uint32_t now;
    char title[192];
    uint16_t year;
    if (s_headless) return;
    now = dos_sdl_ms();
    if (!force && (now - s_last_title_ms) < 250u) return;
    s_last_title_ms = now;
    year = rd16(g_dos_ds + 0x538Au);
#ifdef __EMSCRIPTEN__
    if (s_stream_broadcast) {
        static uint16_t s_last_meta_yr = 0xFFFFu, s_last_meta_tr = 0xFFFFu;
        static int s_last_meta_cols = -1, s_last_meta_pop = -1;
        uint16_t tr = rd16(g_dos_ds + 0x538Eu);
        uint16_t cc = rd16(g_dos_ds + 0x539Eu);
        int nation = 0, ci, cols = 0, pop = 0;
        for (ci = 0; ci < 4; ++ci) {
            if (g_dos_ds[0x540Eu + (uint32_t)ci * 52u + 0x31u] == 0) { nation = ci; break; }
        }
        if (cc > 50u) cc = 50u;
        for (ci = 0; ci < (int)cc; ++ci) {
            const uint8_t *c = g_dos_ds + 0x5D46u + (uint32_t)ci * 202u;
            if ((int8_t)c[0x1F] > 0 && (int)c[0x1A] == nation) {
                cols++;
                pop += (int8_t)c[0x1F];
            }
        }
        if (year != s_last_meta_yr || tr != s_last_meta_tr || cols != s_last_meta_cols || pop != s_last_meta_pop) {
            s_last_meta_yr = year;
            s_last_meta_tr = tr;
            s_last_meta_cols = cols;
            s_last_meta_pop = pop;
            EM_ASM({ if (typeof window !== 'undefined' && window.__colOnMeta) window.__colOnMeta($0, $1, $2, $3); }, (int)year, (int)tr, cols, pop);
        }
    }
#endif
    if (s_script_enabled && s_script_pos < s_script_count) {
        snprintf(title, sizeof(title),
                 "Sid Meier's Colonization (1994) | %s %d/%d | Year %u%s | F12: %s",
                 s_script_paused ? "PAUSED" : "REPLAY",
                 s_script_pos, s_script_count, (unsigned)year,
                 s_fast_ai ? " | FastAI" : "",
                 s_script_paused ? "Resume" : "Takeover");
    } else if (s_autoplay_enabled) {
        snprintf(title, sizeof(title),
                 "Sid Meier's Colonization (1994) | %s | Year %u%s | F12: %s",
                 s_script_paused ? "MANUAL (Autoplay Paused)" : "AUTOPLAY",
                 (unsigned)year,
                 s_fast_ai ? " | FastAI" : "",
                 s_script_paused ? "Resume Autoplay" : "Takeover");
    } else {
        int ucnt = native39_unit_auto_count();
        const char *ulbl = native39_unit_auto_active_label();
        char ubuf[48];
        if (ulbl && ulbl[0]) {
            snprintf(ubuf, sizeof(ubuf), " | Auto:%s", ulbl);
        } else if (ucnt > 0) {
            snprintf(ubuf, sizeof(ubuf), " | AutoUnits:%d", ucnt);
        } else {
            ubuf[0] = '\0';
        }
        snprintf(title, sizeof(title),
                 "Sid Meier's Colonization (1994) | Live Play | Year %u%s%s | F12: Autoplay",
                 (unsigned)year,
                 s_fast_ai ? " | FastAI" : "",
                 ubuf);
    }
    dos_sdl_set_title(title);
}

static uint16_t parse_script_key_token(const char *tok) {
    if (strcmp(tok, "enter") == 0 || strcmp(tok, "ret") == 0) return 0x1C0Du;
    if (strcmp(tok, "esc") == 0) return 0x011Bu;
    if (strcmp(tok, "space") == 0) return 0x3920u;
    if (strcmp(tok, "up") == 0) return 0x4800u;
    if (strcmp(tok, "down") == 0) return 0x5000u;
    if (strcmp(tok, "left") == 0) return 0x4B00u;
    if (strcmp(tok, "right") == 0) return 0x4D00u;
    if (strcmp(tok, "home") == 0) return 0x4700u;
    if (strcmp(tok, "end") == 0) return 0x4F00u;
    if (strcmp(tok, "pgup") == 0) return 0x4900u;
    if (strcmp(tok, "pgdn") == 0) return 0x5100u;
    if (strcmp(tok, "tab") == 0) return 0x0F09u;
    if (strcmp(tok, "bs") == 0) return 0x0E08u;
    if (strcmp(tok, "f1") == 0) return 0x3B00u;
    if (strcmp(tok, "f2") == 0) return 0x3C00u;
    if (strcmp(tok, "f3") == 0) return 0x3D00u;
    if (strcmp(tok, "f4") == 0) return 0x3E00u;
    if (strcmp(tok, "f5") == 0) return 0x3F00u;
    if (strcmp(tok, "f6") == 0) return 0x4000u;
    if (strcmp(tok, "f7") == 0) return 0x4100u;
    if (strcmp(tok, "f8") == 0) return 0x4200u;
    if (strcmp(tok, "f9") == 0) return 0x4300u;
    if (strcmp(tok, "f10") == 0) return 0x4400u;
    if (strncmp(tok, "ctrl-", 5) == 0 && tok[5] >= 'a' && tok[5] <= 'z' && !tok[6]) {
        return (uint16_t)(tok[5] - 'a' + 1);
    }
    if (strncmp(tok, "alt-", 4) == 0 && tok[4] >= 'a' && tok[4] <= 'z' && !tok[5]) {
        static const uint8_t alt_sc[26] = {
            0x1E,0x30,0x2E,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
            0x31,0x18,0x19,0x10,0x13,0x1F,0x14,0x16,0x2F,0x11,0x2D,0x15,0x2C
        };
        return (uint16_t)((uint16_t)alt_sc[tok[4] - 'a'] << 8);
    }
    if (strncmp(tok, "0x", 2) == 0) return (uint16_t)strtoul(tok + 2, NULL, 16);
    if (tok[0] && !tok[1]) return (uint16_t)(uint8_t)tok[0];
    return 0;
}

void dos_hal_set_scripted_keys(const char *keys_csv, const char *exit_screenshot_path) {
    s_script_count = 0;
    s_script_pos = 0;
    s_script_enabled = 1;
    s_script_paused = 0;
    s_script_quiet = getenv("NATIVE39_QUIET") ? 1 : 0;
    s_mouse_phase = 0;
    s_mouse_armed = 0;
    s_mouse_wait_polls = 0;
    if (exit_screenshot_path && exit_screenshot_path[0]) {
        snprintf(s_script_shot, sizeof(s_script_shot), "%s", exit_screenshot_path);
    }
    if (!keys_csv || !keys_csv[0]) return;
    const char *p = keys_csv;
    while (*p) {
        char tok[64];
        size_t n = 0;
        while (*p && (*p == ',' || *p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
        if (!*p) break;
        if (*p == '#') {
            while (*p && *p != '\n') p++;
            continue;
        }
        while (*p && *p != ',' && *p != '\n' && *p != '\r' && *p != '\t' && *p != ' ' && *p != '#' && n + 1 < sizeof(tok)) {
            tok[n++] = (char)tolower((unsigned char)*p++);
        }
        tok[n] = '\0';
        if (*p == ',') p++;
        if (n == 0) continue;
        if (strncmp(tok, "click:", 6) == 0 || strncmp(tok, "rclick:", 7) == 0) {
            unsigned int x = 0, y = 0;
            int is_r = (tok[0] == 'r');
            if (sscanf(tok + (is_r ? 7 : 6), "%u:%u", &x, &y) == 2) {
                ScriptEvent e;
                memset(&e, 0, sizeof(e));
                e.kind = 1;
                e.btn = is_r ? 2 : 1;
                e.x1 = (uint16_t)(x < 320u ? x : 319u);
                e.y1 = (uint16_t)(y < 200u ? y : 199u);
                push_script_event(&e);
            }
        } else if (strncmp(tok, "drag:", 5) == 0 || strncmp(tok, "hold:", 5) == 0) {
            unsigned int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
            int is_hold = (tok[0] == 'h');
            if (sscanf(tok + 5, "%u:%u:%u:%u", &x1, &y1, &x2, &y2) == 4) {
                ScriptEvent e;
                memset(&e, 0, sizeof(e));
                e.kind = is_hold ? 3 : 2;
                e.btn = 1;
                e.x1 = (uint16_t)(x1 < 320u ? x1 : 319u);
                e.y1 = (uint16_t)(y1 < 200u ? y1 : 199u);
                e.x2 = (uint16_t)(x2 < 320u ? x2 : 319u);
                e.y2 = (uint16_t)(y2 < 200u ? y2 : 199u);
                push_script_event(&e);
            }
        } else {
            uint16_t k = parse_script_key_token(tok);
            if (k) {
                ScriptEvent e;
                memset(&e, 0, sizeof(e));
                e.kind = 0;
                e.key = k;
                push_script_event(&e);
            }
        }
    }
    if (s_script_count > 60) s_script_quiet = 1;
}

static int s_script_idle_polls = 0;
static int s_script_cooldown = 0;

#ifdef __EMSCRIPTEN__
EMSCRIPTEN_KEEPALIVE void native39_set_broadcast(int enabled) {
    s_stream_broadcast = enabled ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void native39_set_spectator(int enabled) {
    s_stream_spectator = enabled ? 1 : 0;
    if (s_stream_spectator) {
        s_script_enabled = 1;
        s_script_paused = 0;
        if (s_key_delay_ms < 0) s_key_delay_ms = 18;
    }
}

EMSCRIPTEN_KEEPALIVE void native39_set_key_delay(int ms) {
    s_key_delay_ms = ms;
}

EMSCRIPTEN_KEEPALIVE void native39_set_sim_speed(int speed) {
    dos_hal_set_sim_speed(speed);
}

EMSCRIPTEN_KEEPALIVE void native39_set_instant_load_slot(int slot) {
    s_instant_load_slot = (slot >= 0 && slot <= 9) ? slot : -1;
}

EMSCRIPTEN_KEEPALIVE void native39_inject_token(const char *raw_tok) {
    char tok[64];
    size_t n = 0;
    const char *p = raw_tok;
    int was_empty;
    if (!p || !*p) return;
    was_empty = (s_script_pos >= s_script_count);
    if (was_empty) {
        s_script_pos = 0;
        s_script_count = 0;
    }
    while (*p && n + 1 < sizeof(tok)) {
        tok[n++] = (char)tolower((unsigned char)*p++);
    }
    tok[n] = '\0';
    if (strncmp(tok, "click:", 6) == 0 || strncmp(tok, "rclick:", 7) == 0) {
        unsigned int x = 0, y = 0;
        int is_r = (tok[0] == 'r');
        if (sscanf(tok + (is_r ? 7 : 6), "%u:%u", &x, &y) == 2) {
            ScriptEvent e;
            memset(&e, 0, sizeof(e));
            e.kind = 1;
            e.btn = is_r ? 2 : 1;
            e.x1 = (uint16_t)(x < 320u ? x : 319u);
            e.y1 = (uint16_t)(y < 200u ? y : 199u);
            push_script_event(&e);
            s_script_enabled = 1;
            s_script_paused = 0;
            if (was_empty) s_script_cooldown = 0;
        }
    } else if (strncmp(tok, "drag:", 5) == 0 || strncmp(tok, "hold:", 5) == 0) {
        unsigned int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        int is_hold = (tok[0] == 'h');
        if (sscanf(tok + 5, "%u:%u:%u:%u", &x1, &y1, &x2, &y2) == 4) {
            ScriptEvent e;
            memset(&e, 0, sizeof(e));
            e.kind = is_hold ? 3 : 2;
            e.btn = 1;
            e.x1 = (uint16_t)(x1 < 320u ? x1 : 319u);
            e.y1 = (uint16_t)(y1 < 200u ? y1 : 199u);
            e.x2 = (uint16_t)(x2 < 320u ? x2 : 319u);
            e.y2 = (uint16_t)(y2 < 200u ? y2 : 199u);
            push_script_event(&e);
            s_script_enabled = 1;
            s_script_paused = 0;
            if (was_empty) s_script_cooldown = 0;
        }
    } else {
        uint16_t k = parse_script_key_token(tok);
        if (k) {
            ScriptEvent e;
            memset(&e, 0, sizeof(e));
            e.kind = 0;
            e.key = k;
            push_script_event(&e);
            s_script_enabled = 1;
            s_script_paused = 0;
            if (was_empty) s_script_cooldown = 0;
        }
    }
}
#endif

extern void seg003_hal_mouse_motion(uint16_t raw_x, uint16_t raw_y);
static int s_mouse_cb_registered = 0;

static void hal_dispatch_live_mouse_motion(void) {
    static int s_last_mx = -1, s_last_my = -1;
    DosMouseState ms;
    int global_auto = ((hal_script_active() || s_autoplay_enabled) && !s_script_paused);
    if (s_headless || global_auto || s_uauto_driving || !s_mouse_cb_registered) return;
    dos_sdl_peek_mouse(&ms);
    if (ms.x != s_last_mx || ms.y != s_last_my) {
        s_last_mx = ms.x;
        s_last_my = ms.y;
        seg003_hal_mouse_motion((uint16_t)(ms.x * 2), (uint16_t)ms.y);
    }
}

static void hal_pump_live_input(void) {
    DosKeyEvent ev;
    if (s_headless) return;
    if (!dos_sdl_poll_events()) {
        dos_hal_shutdown();
        exit(0);
    }
    hal_dispatch_live_mouse_motion();
    dos_hal_present_vga();
    hal_update_window_title(0);
    if (!s_peeked_valid && dos_sdl_pop_key(&ev)) {
        if (s_stream_spectator) {
            return;
        }
        if ((ev.key == DOS_KEY_F12 && (ev.mods & (1u | 4u)) != 0u) ||
            ((ev.key == 'f' || ev.key == 'F') && (ev.mods & 2u) != 0u)) {
            s_fast_ai = !s_fast_ai;
            fprintf(stderr, "[native39] Fast AI turns %s\n", s_fast_ai ? "ON" : "OFF");
            hal_update_window_title(1);
            return;
        }
        if ((ev.mods & 2u) != 0u &&
            (ev.key == 'e' || ev.key == 'E' ||
             ev.key == 'p' || ev.key == 'P' ||
             ev.key == 'x' || ev.key == 'X')) {
            int mode = (ev.key == 'e' || ev.key == 'E') ? 1 :
                       ((ev.key == 'p' || ev.key == 'P') ? 2 : 3);
            native39_unit_auto_toggle(mode);
            hal_update_window_title(1);
            return;
        }
        if (ev.key == DOS_KEY_F12) {
            if (s_script_enabled && s_script_pos < s_script_count) {
                s_script_paused = !s_script_paused;
                fprintf(stderr, "[native39] Tape replay %s (%d/%d)\n",
                        s_script_paused ? "PAUSED (manual play)" : "RESUMED",
                        s_script_pos, s_script_count);
            } else {
                s_autoplay_enabled = !s_autoplay_enabled;
                s_script_paused = 0;
                fprintf(stderr, "[native39] Live autoplayer %s\n",
                        s_autoplay_enabled ? "ON (press F12 or any key to take over)" : "OFF (manual play)");
            }
            hal_update_window_title(1);
            return;
        }
        if ((s_script_enabled && s_script_pos < s_script_count && !s_script_paused) ||
            (s_autoplay_enabled && !s_script_paused)) {
            s_script_paused = 1;
            fprintf(stderr, "[native39] Manual takeover (press F12 to resume)\n");
            hal_update_window_title(1);
        }
        if (native39_unit_auto_count() > 0) {
            native39_unit_auto_cancel_active();
            if (s_uauto_driving) {
                s_uauto_driving = 0;
                s_script_pos = s_script_count;
                s_mouse_phase = 0;
                s_mouse_armed = 0;
            }
            hal_update_window_title(1);
        }
        s_peeked_key = ev;
        s_peeked_valid = 1;
    }
}

static int hal_effective_key_delay_ms(void) {
    if (s_key_delay_ms >= 0) return s_key_delay_ms;
    return s_headless ? 0 : 35;
}

static void hal_wait_live_key_delay(void) {
    int delay;
    if (s_headless) return;
    delay = hal_effective_key_delay_ms();
    if (delay <= 0 || s_last_inject_ms == 0) return;
    while (!s_script_paused && (int)(dos_sdl_ms() - s_last_inject_ms) < delay) {
        hal_pump_live_input();
        if (s_peeked_valid || s_script_paused) break;
        dos_sdl_delay(1);
    }
}

static int hal_try_enqueue_autoplay(void) {
    int kind = 0;
    uint16_t k = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    ScriptEvent e;
    if (!s_autoplay_enabled || s_script_paused) return 0;
    if (s_script_pos < s_script_count) return 1;
    if (s_script_cooldown > 0) {
        s_script_cooldown--;
        return 0;
    }
    hal_wait_live_key_delay();
    if (s_script_paused || s_peeked_valid) return 0;
    if (!native39_autoplay_decide_event(&kind, &k, &x1, &y1, &x2, &y2)) {
        return 0;
    }
    memset(&e, 0, sizeof(e));
    e.kind = (uint8_t)kind;
    e.btn = (kind == 4) ? 2 : 1;
    if (kind == 4) e.kind = 1;
    e.key = k;
    e.x1 = x1; e.y1 = y1;
    e.x2 = x2; e.y2 = y2;
    push_script_event(&e);
    return 1;
}

static int hal_try_enqueue_unit_auto(void) {
    int kind = 0;
    uint16_t k = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    ScriptEvent e;
    if (native39_unit_auto_count() <= 0) {
        s_uauto_driving = 0;
        return 0;
    }
    if (s_uauto_driving && s_script_pos < s_script_count) return 1;
    if (s_script_cooldown > 0) {
        s_script_cooldown--;
        return 0;
    }
    hal_wait_live_key_delay();
    if (s_peeked_valid) return 0;
    if (!native39_unit_auto_decide_event(&kind, &k, &x1, &y1, &x2, &y2)) {
        s_uauto_driving = 0;
        return 0;
    }
    /* Reuse script buffer cleanly when no replay tape is pending */
    if (!s_script_enabled || s_script_pos >= s_script_count) {
        s_script_count = 0;
        s_script_pos = 0;
    }
    memset(&e, 0, sizeof(e));
    e.kind = (uint8_t)kind;
    e.btn = (kind == 4) ? 2 : 1;
    if (kind == 4) e.kind = 1;
    e.key = k;
    e.x1 = x1; e.y1 = y1;
    e.x2 = x2; e.y2 = y2;
    push_script_event(&e);
    s_uauto_driving = 1;
    return 1;
}

static int hal_key_ready(void) {
    int global_auto = ((hal_script_active() || s_autoplay_enabled) && !s_script_paused);
    if (!s_headless) {
        hal_pump_live_input();
        if (s_peeked_valid) return 1;
    }
    if (!global_auto && native39_unit_auto_count() > 0) {
        hal_try_enqueue_unit_auto();
    }
    if (global_auto || s_uauto_driving) {
        if (global_auto && s_script_pos >= s_script_count && s_autoplay_enabled) {
            hal_try_enqueue_autoplay();
        }
        if (s_script_pos < s_script_count) {
            if (s_script_cooldown > 0) {
                s_script_cooldown--;
                return 0;
            }
            if (s_script_events[s_script_pos].kind != 0) {
                /* Arm scripted mouse event only once game reaches key/event poll loop */
                s_mouse_armed = 1;
                /* Wait for mouse poll to consume this click/drag; skip if game is keyboard-only */
                if (++s_mouse_wait_polls > 6000) {
                    s_script_pos++;
                    s_mouse_phase = 0;
                    s_mouse_armed = 0;
                    s_mouse_wait_polls = 0;
                    if (s_uauto_driving && s_script_pos >= s_script_count) s_uauto_driving = 0;
                }
                return 0;
            }
            hal_wait_live_key_delay();
            if (global_auto && s_script_paused) return s_peeked_valid ? 1 : 0;
            s_script_idle_polls = 0;
            return 1;
        }
        if (s_uauto_driving) s_uauto_driving = 0;
        if (s_script_enabled && s_script_count > 0 && s_script_pos >= s_script_count) {
            if (!s_headless && !s_stream_spectator) {
                s_script_enabled = 0;
            }
#ifdef __EMSCRIPTEN__
            if (!s_script_done_notified) {
                s_script_done_notified = 1;
                dos_hal_present_vga();
                EM_ASM({ if (typeof window !== 'undefined' && window.__colOnScriptDone) window.__colOnScriptDone(); });
            }
#endif
        }
        if (global_auto && s_headless && !s_autoplay_enabled) {
            /* Wait until mapgen/UI finishes and polls for input */
            if (++s_script_idle_polls >= 8000) {
                int nz = 0, i;
                for (i = 0; i < DOS_VGA_SIZE; ++i) {
                    if (g_dos_ram[DOS_HAL_VGA_BASE + i] != 0) nz++;
                }
                if (s_script_shot[0]) {
                    dos_hal_save_ppm(s_script_shot);
                }
                fprintf(stderr, "[native39] Idle after %d keys (VGA non-zero=%d/64000); saved %s\n",
                        s_script_pos, nz, s_script_shot[0] ? s_script_shot : "(none)");
#ifndef __EMSCRIPTEN__
                if (getenv("NATIVE39_TRACE_IDLE")) {
                    void *frames[16];
                    int nf = backtrace(frames, 16);
                    backtrace_symbols_fd(frames, nf, 2);
                }
#endif
                exit(0);
            }
            return 0;
        }
    }
    if (s_peeked_valid) return 1;
    if (!s_headless) {
        static uint32_t s_idle_key_polls = 0;
        if (++s_idle_key_polls >= 16u) {
            s_idle_key_polls = 0;
            dos_sdl_delay(1);
        }
    }
    return 0;
}

static uint16_t hal_read_key(void) {
    DosKeyEvent ev;
    int global_auto = ((hal_script_active() || s_autoplay_enabled) && !s_script_paused);
    if (s_peeked_valid) {
        uint16_t k;
        ev = s_peeked_key;
        s_peeked_valid = 0;
        k = key_event_to_bios16(&ev);
        record_bios_key(k);
        return k;
    }
    if (!global_auto && native39_unit_auto_count() > 0) {
        s_script_cooldown = 0;
        hal_try_enqueue_unit_auto();
    }
    if (global_auto || s_uauto_driving) {
        if (global_auto && s_script_pos >= s_script_count && s_autoplay_enabled) {
            s_script_cooldown = 0;
            hal_try_enqueue_autoplay();
        }
        while (s_script_pos < s_script_count && s_script_events[s_script_pos].kind != 0) {
            s_script_pos++;
        }
        if (s_script_pos < s_script_count) {
            uint16_t k;
            hal_wait_live_key_delay();
            if (s_peeked_valid) {
                ev = s_peeked_key;
                s_peeked_valid = 0;
                k = key_event_to_bios16(&ev);
                record_bios_key(k);
                return k;
            }
            if (global_auto) hal_maybe_snap_event(s_script_pos);
            k = s_script_events[s_script_pos++].key;
            if (s_uauto_driving && s_script_pos >= s_script_count) s_uauto_driving = 0;
            s_script_cooldown = (s_headless || s_seed_explicit) ? 2000 : 120;
            if (!s_headless) s_last_inject_ms = dos_sdl_ms();
            record_bios_key(k);
            if (!s_script_quiet) {
                fprintf(stderr, "[native39] Injecting key #%d: 0x%04X\n", s_script_pos, k);
            }
#ifndef __EMSCRIPTEN__
            if (getenv("NATIVE39_TRACE_KEYS")) {
                void *frames[8];
                int nf = backtrace(frames, 8);
                backtrace_symbols_fd(frames, nf, 2);
            }
#endif
            return k;
        }
        if (s_uauto_driving) s_uauto_driving = 0;
        if (s_script_enabled && s_script_count > 0 && s_script_pos >= s_script_count) {
            if (!s_headless && !s_stream_spectator) {
                s_script_enabled = 0;
            }
#ifdef __EMSCRIPTEN__
            if (!s_script_done_notified) {
                s_script_done_notified = 1;
                dos_hal_present_vga();
                EM_ASM({ if (typeof window !== 'undefined' && window.__colOnScriptDone) window.__colOnScriptDone(); });
            }
#endif
        }
        if (global_auto && s_headless && !s_autoplay_enabled) {
            if (s_script_shot[0]) {
                dos_hal_save_ppm(s_script_shot);
                fprintf(stderr, "[native39] Scripted keys done (%d sent); saved screenshot to %s\n",
                        s_script_pos, s_script_shot);
            }
            exit(0);
        }
    }
    if (s_headless) {
        record_bios_key(0x1C0Du);
        return 0x1C0Du; /* Enter in headless mode */
    }
    for (;;) {
        hal_pump_live_input();
        if (s_peeked_valid) {
            uint16_t k;
            ev = s_peeked_key;
            s_peeked_valid = 0;
            k = key_event_to_bios16(&ev);
            record_bios_key(k);
            return k;
        }
        global_auto = ((hal_script_active() || s_autoplay_enabled) && !s_script_paused);
        if (!global_auto && native39_unit_auto_count() > 0) {
            hal_try_enqueue_unit_auto();
        }
        if (global_auto || s_uauto_driving) {
            if (global_auto && s_script_pos >= s_script_count && s_autoplay_enabled) {
                hal_try_enqueue_autoplay();
            }
            if (s_script_pos < s_script_count && s_script_events[s_script_pos].kind == 0) {
                int delay = hal_effective_key_delay_ms();
                uint32_t now = dos_sdl_ms();
                if (delay == 0 || s_last_inject_ms == 0 || (int)(now - s_last_inject_ms) >= delay) {
                    uint16_t k;
                    if (global_auto) hal_maybe_snap_event(s_script_pos);
                    k = s_script_events[s_script_pos++].key;
                    if (s_uauto_driving && s_script_pos >= s_script_count) s_uauto_driving = 0;
                    s_script_cooldown = s_headless ? 2000 : (s_stream_spectator ? 4 : 30);
                    s_last_inject_ms = now;
                    record_bios_key(k);
                    return k;
                }
            }
        }
        dos_sdl_delay(8);
    }
}

/* ── DOS / BIOS Software Interrupt Dispatch (dos_int_ax / dos_int86_ax) ─── */
uint16_t dos_int86_ax(uint8_t irq, uint16_t ax, uint16_t bx, uint16_t cx, uint16_t dx) {
    uint8_t ah = (uint8_t)(ax >> 8);
    uint8_t al = (uint8_t)(ax & 0xFFu);

    if (irq == 0x10u) {
        if (ah == 0x00u) {
            int nz = 0, i;
            for (i = 0; i < DOS_VGA_SIZE; ++i) {
                if (g_dos_ram[DOS_HAL_VGA_BASE + i] != 0) nz++;
            }
            if (!s_in_rollout_child) {
                if (al == 0x03u && s_snap_dir[0] && s_snap_every > 0 && nz > 0) {
                    char path[768];
                    uint16_t yr = rd16(g_dos_ds + 0x538Au);
                    snprintf(path, sizeof(path), "%s/ev_99999_yr%04u.ppm",
                             s_snap_dir, (unsigned)yr);
                    dos_hal_save_ppm(path);
                }
                fprintf(stderr, "[dos_hal] INT 10h set_video_mode(0x%02X) prev_VGA_nz=%d\n", al, nz);
            } else if (al == 0x03u && s_child_exit_hook) {
                s_child_exit_hook(0);
            }
            if (al == 0x13u) {
                memset(g_dos_ram + DOS_HAL_VGA_BASE, 0, DOS_VGA_SIZE);
                dos_hal_present_vga();
            }
            return 0;
        }
        if (ax == 0x1012u) { /* Set block of DAC registers from ES:DX */
            uint16_t i;
            const uint8_t *p = dos_resolve_segoff(s_es_seg, dx);
            for (i = 0; i < cx && (bx + i) < 256u; ++i) {
                dos_vga_set_dac_rgb6((int)(bx + i), p[i * 3 + 0], p[i * 3 + 1], p[i * 3 + 2]);
            }
            return 0;
        }
        if (ah == 0x0Fu) return 0x2813u; /* Mode 13h active */
        return 0;
    }

    if (irq == 0x16u) {
        if (ah == 0x01u || ah == 0x11u) return hal_key_ready() ? key_event_to_bios16(&s_peeked_key) : 0;
        if (ah == 0x00u || ah == 0x10u) return hal_read_key();
        if (ah == 0x02u || ah == 0x12u) return 0;
        return 0;
    }

    if (irq == 0x1Au) {
        uint32_t t = s_headless ? (s_headless_ticks++) : dos_sdl_bios_ticks();
        wr32(g_dos_ram + 0x046Cu, t);
        return (uint16_t)(t & 0xFFFFu);
    }

    if (irq == 0x33u) {
        if (ax == 0x0000u) return 0xFFFFu; /* Mouse installed */
        if (ax == 0x0004u) { dos_sdl_set_mouse_pos((int)(cx >> 1), (int)dx); return 0; }
        if (ax == 0x0014u) { s_mouse_cb_registered = (cx & 1u) ? 1 : 0; return 0; }
        return 0;
    }

    if (irq == 0x21u) {
        if (ah == 0x30u) return 0x0005u; /* DOS 5.0 */
        if (ah == 0x3Du) { /* Open existing file DS:DX */
            char rel[512];
            const char *path = (const char *)dos_resolve_segoff(s_ds_seg, dx);
            const char *mode = ((al & 3u) == 0) ? "rb" : "r+b";
            const char *norm = normalize_dos_path(path, rel, sizeof(rel));
            FILE *fp = (s_in_rollout_child && (al & 3u) != 0)
                           ? fopen("/dev/null", "wb")
                           : dos_fopen_ci(s_data_dir, norm, mode);
            int h = fp ? alloc_dos_handle_named(fp, ((al & 3u) == 0) ? norm : NULL) : -1;
            return (h >= 0) ? (uint16_t)h : 0xFFFFu;
        }
        if (ah == 0x3Cu) { /* Create file DS:DX */
            char rel[512];
            const char *path = (const char *)dos_resolve_segoff(s_ds_seg, dx);
            FILE *fp = s_in_rollout_child
                           ? fopen("/dev/null", "wb")
                           : dos_fcreate_ci(s_data_dir, normalize_dos_path(path, rel, sizeof(rel)));
            int h = fp ? alloc_dos_handle_named(fp, NULL) : -1;
            return (h >= 0) ? (uint16_t)h : 0xFFFFu;
        }
        if (ah == 0x3Eu) { /* Close handle BX */
            if (bx >= 5 && bx < DOS_MAX_HANDLES && s_handles[bx]) {
                fclose(s_handles[bx]);
                s_handles[bx] = NULL;
                s_handle_rel[bx][0] = '\0';
            }
            return 0;
        }
        if (ah == 0x3Fu) { /* Read CX bytes from handle BX into DS:DX */
            if (bx < DOS_MAX_HANDLES && s_handles[bx]) {
                size_t n = fread(dos_resolve_segoff(s_ds_seg, dx), 1, cx, s_handles[bx]);
                return (uint16_t)n;
            }
            return 0;
        }
        if (ah == 0x40u) { /* Write CX bytes to handle BX from DS:DX */
            if (bx < DOS_MAX_HANDLES && s_handles[bx]) {
                size_t n = fwrite(dos_resolve_segoff(s_ds_seg, dx), 1, cx, s_handles[bx]);
                return (uint16_t)n;
            }
            return 0;
        }
        if (ah == 0x42u) { /* Lseek handle BX, CX:DX, origin AL */
            if (bx < DOS_MAX_HANDLES && s_handles[bx]) {
                int32_t off = (int32_t)(((uint32_t)cx << 16) | (uint32_t)dx);
                int w = (al == 0) ? SEEK_SET : ((al == 1) ? SEEK_CUR : SEEK_END);
                fseek(s_handles[bx], off, w);
                return (uint16_t)(ftell(s_handles[bx]) & 0xFFFFu);
            }
            return 0;
        }
        if (ah == 0x48u) return dos_alloc_paragraphs(bx);
        if (ah == 0x49u) return free_segment(s_es_seg);
        if (ah == 0x1Au) { s_dta_seg = s_ds_seg; s_dta_off = dx; return 0; }
        if (ah == 0x4Cu) {
            if (s_in_rollout_child) {
                if (s_child_exit_hook) s_child_exit_hook((int)al);
                _exit(0);
            }
            fprintf(stderr, "[dos_hal] INT 21h AH=4Ch exit(%d)\n", (int)al);
            exit((int)al);
        }
    }
    return 0;
}

uint16_t dos_int_ax(uint8_t irq, uint16_t ax) {
    return dos_int86_ax(irq, ax, 0, 0, 0);
}

/* ── seg003 Hardware/DOS/VGA Hooks ──────────────────────────────────────── */
int16_t seg003_bios_key_ready(void) { return (int16_t)hal_key_ready(); }
uint16_t seg003_bios_read_key(void) { return hal_read_key(); }
int16_t check_key_pressed(void) { return (int16_t)hal_key_ready(); }
int16_t keyboard_buffer_has_key(void) { return (int16_t)hal_key_ready(); }
int16_t keyboard_queue_ready(void) { return (int16_t)hal_key_ready(); }
uint32_t input_read_bios_ticks(void) {
    if (s_seed_explicit || s_headless_seed != 1u) return s_headless_ticks++;
    return dos_sdl_bios_ticks();
}
extern void crt_srand_and_rand(uint16_t seed);
void input_seed_ticks(uint16_t seed) {
    srand((unsigned int)seed);
    if (s_seed_explicit || !s_headless || s_headless_seed != 1u) {
        crt_srand_and_rand(seed);
    }
}

static uint32_t s_last_pump_ms = 0;
static uint32_t s_game_accum_ms = 0;
static uint32_t hal_sim_speed(void) {
    static uint32_t s_speed = 0;
    if (s_sim_speed_override > 0) return (uint32_t)s_sim_speed_override;
    if (s_speed == 0) {
        const char *env = getenv("NATIVE39_SPEED");
        long v = env ? strtol(env, NULL, 10) : 1L;
        if (v < 1L) v = 1L;
        if (v > 20L) v = 20L;
        s_speed = (uint32_t)v;
    }
    return s_speed;
}
void dos_hal_pump_vsync_timer(void) {
    uint32_t raw = rd32(g_dos_ds + 0x8338u);
    uint32_t game = rd32(g_dos_ds + 0x92E8u);
    if (s_headless) {
        /* Advance vsync & game timers deterministically without wall-clock stall */
        wr32(g_dos_ds + 0x8338u, raw + 16u);
        wr32(g_dos_ds + 0x92E8u, game + 2u);
        return;
    }
    if (s_seed_explicit && (hal_script_active() || s_autoplay_enabled) && !s_script_paused) {
        /* Keep exact headless timer step cadence during seeded live replay so replays never drift */
        static uint32_t s_det_pumps = 0;
        uint32_t spd = hal_sim_speed();
        if (!dos_sdl_poll_events()) {
            dos_hal_shutdown();
            exit(0);
        }
        dos_hal_present_vga();
        wr32(g_dos_ds + 0x8338u, raw + 16u);
        wr32(g_dos_ds + 0x92E8u, game + 2u);
        if (!(s_fast_ai && hal_in_ai_turn())) {
            if ((++s_det_pumps % (spd > 0u ? spd : 1u)) == 0u) {
                dos_sdl_delay(1);
            }
        }
        return;
    }
    if (s_fast_ai && hal_in_ai_turn()) {
        static uint32_t s_fast_ai_pumps = 0;
        wr32(g_dos_ds + 0x8338u, raw + 64u);
        wr32(g_dos_ds + 0x92E8u, game + 8u);
        if ((++s_fast_ai_pumps & 0x1Fu) == 0u) {
            if (!dos_sdl_poll_events()) {
                dos_hal_shutdown();
                exit(0);
            }
            dos_hal_present_vga();
        }
        return;
    }
    if (!dos_sdl_poll_events()) {
        dos_hal_shutdown();
        exit(0);
    }
    dos_hal_present_vga();
    {
        uint32_t now = dos_sdl_ms();
        uint32_t dt;
        uint32_t speed = hal_sim_speed();
        if (s_last_pump_ms == 0) s_last_pump_ms = now;
        dt = now - s_last_pump_ms;
        if (dt == 0u) {
            dos_sdl_delay(1);
            now = dos_sdl_ms();
            dt = now - s_last_pump_ms;
        }
        s_last_pump_ms = now;
        /* Authentic 1994 Colonization timer ISR cadence:
         * - raw_timer_tick (DS:0x8338) runs at ~1000 Hz (~1ms/tick), so a 16-pixel
         *   unit slide (frame_delay=10 per pixel = 160 raw ticks) takes ~160ms!
         * - game_timer_tick (DS:0x92E8) runs at ~60 Hz (~16ms/tick). */
        {
            uint32_t raw_step = dt * speed;
            if (raw_step > 64u * speed) raw_step = 64u * speed;
            wr32(g_dos_ds + 0x8338u, raw + raw_step);
            s_game_accum_ms += dt * speed;
            if (s_game_accum_ms >= 16u) {
                uint32_t gstep = s_game_accum_ms / 16u;
                s_game_accum_ms %= 16u;
                wr32(g_dos_ds + 0x92E8u, game + gstep);
            }
        }
    }
}

void seg003_mouse_query_driver(uint16_t *out_buttons, uint16_t *out_x, uint16_t *out_y) {
    DosMouseState ms;
    int global_auto = ((hal_script_active() || s_autoplay_enabled) && !s_script_paused);
    if (!s_headless) {
        hal_pump_live_input();
    }
    if (global_auto || s_uauto_driving) {
        int have_mouse_ev = (s_script_pos < s_script_count && s_script_cooldown == 0 &&
                             s_script_events[s_script_pos].kind != 0 &&
                             (s_mouse_phase > 0 || s_mouse_armed));
        if (have_mouse_ev && !s_headless && s_mouse_phase == 0) {
            hal_wait_live_key_delay();
            if (global_auto && s_script_paused) have_mouse_ev = 0;
        }
        if (have_mouse_ev && s_mouse_phase == 0 && global_auto) {
            hal_maybe_snap_event(s_script_pos);
        }
        if (have_mouse_ev) {
            const ScriptEvent *e = &s_script_events[s_script_pos];
            uint16_t bx = e->x1, by = e->y1, btn = 0;
            s_script_idle_polls = 0;
            s_mouse_wait_polls = 0;
            if (e->kind == 1) {
                /* Click: 2 hover polls, 3 press polls, 3 release polls */
                if (s_mouse_phase < 2) {
                    btn = 0;
                } else if (s_mouse_phase < 5) {
                    btn = e->btn;
                } else {
                    btn = 0;
                }
                s_mouse_phase++;
                if (s_mouse_phase >= 8) {
                    if (s_record_fp) {
                        char mbuf[48];
                        snprintf(mbuf, sizeof(mbuf), "%s:%u:%u",
                                 (e->btn == 2) ? "rclick" : "click",
                                 (unsigned)e->x1, (unsigned)e->y1);
                        record_token(mbuf);
                    }
                    s_script_pos++;
                    if (s_uauto_driving && s_script_pos >= s_script_count) s_uauto_driving = 0;
                    s_mouse_phase = 0;
                    s_mouse_armed = 0;
                    s_script_cooldown = s_headless ? 1500 : (s_stream_spectator ? 4 : 30);
                    if (!s_headless) s_last_inject_ms = dos_sdl_ms();
                }
            } else {
                /* Drag (kind=2) or Hold (kind=3): hover(2) -> hold+grab(12, >20 ticks) -> mid(6) -> target(6) -> release(4 if drag) */
                if (s_mouse_phase < 2) {
                    bx = e->x1; by = e->y1; btn = 0;
                } else if (s_mouse_phase < 14) {
                    bx = e->x1; by = e->y1; btn = 1;
                    s_headless_ticks += 3;
                } else if (s_mouse_phase < 20) {
                    bx = (uint16_t)((e->x1 + e->x2) >> 1);
                    by = (uint16_t)((e->y1 + e->y2) >> 1);
                    btn = 1;
                } else if (s_mouse_phase < 26) {
                    bx = e->x2; by = e->y2; btn = 1;
                } else {
                    bx = e->x2; by = e->y2; btn = (e->kind == 3) ? 1 : 0;
                }
                s_mouse_phase++;
                if (s_mouse_phase >= 30) {
                    if (s_record_fp) {
                        char mbuf[64];
                        snprintf(mbuf, sizeof(mbuf), "%s:%u:%u:%u:%u",
                                 (e->kind == 3) ? "hold" : "drag",
                                 (unsigned)e->x1, (unsigned)e->y1,
                                 (unsigned)e->x2, (unsigned)e->y2);
                        record_token(mbuf);
                    }
                    s_script_pos++;
                    if (s_uauto_driving && s_script_pos >= s_script_count) s_uauto_driving = 0;
                    s_mouse_phase = 0;
                    s_mouse_armed = 0;
                    s_script_cooldown = s_headless ? 1500 : (s_stream_spectator ? 4 : 30);
                    if (!s_headless) s_last_inject_ms = dos_sdl_ms();
                }
            }
            s_script_mouse_x = bx;
            s_script_mouse_y = by;
            if (out_buttons) *out_buttons = btn;
            if (out_x) *out_x = (uint16_t)(bx * 2u);
            if (out_y) *out_y = by;
            return;
        }
        /* Keep button held after a trailing hold: event for mid-drag screenshot inspection */
        if (s_headless && s_script_pos > 0 && s_script_events[s_script_pos - 1].kind == 3) {
            if (out_buttons) *out_buttons = 1;
            if (out_x) *out_x = (uint16_t)(s_script_mouse_x * 2u);
            if (out_y) *out_y = s_script_mouse_y;
            return;
        }
        if (!s_headless) {
            /* During active replay/autoplay, only allow a live mouse click for manual takeover;
             * keep pointer coordinates deterministic so host cursor hover cannot alter game state. */
            dos_sdl_get_mouse(&ms);
            if (ms.clicked && !s_stream_spectator) {
                if (global_auto) {
                    s_script_paused = 1;
                    fprintf(stderr, "[native39] Manual mouse takeover (press F12 to resume)\n");
                }
                if (native39_unit_auto_count() > 0) {
                    native39_unit_auto_cancel_active();
                    s_uauto_driving = 0;
                    s_script_pos = s_script_count;
                    s_mouse_phase = 0;
                    s_mouse_armed = 0;
                }
                hal_update_window_title(1);
                if (out_buttons) *out_buttons = ms.clicked;
                if (out_x) *out_x = (uint16_t)(ms.click_x * 2u);
                if (out_y) *out_y = (uint16_t)ms.click_y;
                return;
            }
        }
        if (out_buttons) *out_buttons = 0;
        if (out_x) *out_x = (uint16_t)(s_script_mouse_x * 2u);
        if (out_y) *out_y = s_script_mouse_y;
        return;
    }
    dos_sdl_get_mouse(&ms);
    if (ms.clicked) {
        if (s_record_fp || s_stream_broadcast) {
            char mbuf[48];
            snprintf(mbuf, sizeof(mbuf), "%s:%d:%d",
                     (ms.clicked & 2u) ? "rclick" : "click",
                     ms.click_x, ms.click_y);
            record_token(mbuf);
        } else if (!s_stream_spectator) {
            s_live_input_seq++;
        }
    }
    if (s_stream_spectator) {
        if (out_buttons) *out_buttons = 0;
        if (out_x) *out_x = (uint16_t)(s_script_mouse_x * 2u);
        if (out_y) *out_y = s_script_mouse_y;
        return;
    }
    if (ms.clicked) {
        if ((s_script_enabled && s_script_pos < s_script_count && !s_script_paused) ||
            (s_autoplay_enabled && !s_script_paused)) {
            s_script_paused = 1;
            fprintf(stderr, "[native39] Manual mouse takeover (press F12 to resume)\n");
            hal_update_window_title(1);
        }
        if (native39_unit_auto_count() > 0) {
            native39_unit_auto_cancel_active();
            hal_update_window_title(1);
        }
        if (out_buttons) *out_buttons = ms.clicked;
        if (out_x) *out_x = (uint16_t)(ms.click_x * 2);
        if (out_y) *out_y = (uint16_t)ms.click_y;
    } else {
        if (out_buttons) *out_buttons = ms.buttons;
        if (out_x) *out_x = (uint16_t)(ms.x * 2); /* Colonization uses 640x200 INT 33h scale */
        if (out_y) *out_y = (uint16_t)ms.y;
    }
}

int16_t seg003_dos_open_readonly(const uint8_t *path, uint16_t *out_handle) {
    char rel[512];
    FILE *fp = dos_fopen_ci(s_data_dir, normalize_dos_path((const char *)path, rel, sizeof(rel)), "rb");
    int h = fp ? alloc_dos_handle(fp) : -1;
    if (h < 0) return -1;
    if (out_handle) *out_handle = (uint16_t)h;
    return 0;
}

void seg003_dos_close_handle(uint16_t handle) {
    if (handle >= 5 && handle < DOS_MAX_HANDLES && s_handles[handle]) {
        fclose(s_handles[handle]);
        s_handles[handle] = NULL;
        dos_hal_hydrate_host_structs();
    }
}

int16_t seg003_dos_rawread(int16_t handle, uint8_t *buffer, uint16_t count, uint16_t *actual) {
    if (handle < 0 || handle >= DOS_MAX_HANDLES || !s_handles[handle]) return -1;
    size_t n = fread(buffer, 1, count, s_handles[handle]);
    if (actual) *actual = (uint16_t)n;
    return 0;
}

void seg003_dos_set_int_vector(uint8_t vec, uint16_t seg, uint16_t off) { (void)vec; (void)seg; (void)off; }
void seg003_dos_get_int_vector(uint8_t vec, uint16_t *out_seg, uint16_t *out_off) {
    if (vec == 0x33u) {
        /* Report an active INT 33h mouse driver stub (first byte != 0xCF IRET)
         * so seg003 init_mouse_driver() enables full mouse cursor & click handling! */
        g_dos_ram[0xF0100u] = 0x90u;
        if (out_seg) *out_seg = 0xF000u;
        if (out_off) *out_off = 0x0100u;
        return;
    }
    if (out_seg) *out_seg = 0;
    if (out_off) *out_off = 0;
}
void seg003_chain_int08_handler(uint16_t seg, uint16_t off) { (void)seg; (void)off; }
void seg003_chain_int24_handler(uint16_t seg, uint16_t off) { (void)seg; (void)off; }

void seg003_vga_calc_pixel_addr(uint16_t x, uint16_t y, uint16_t *out_seg, uint16_t *out_off, uint16_t *out_col) {
    if (out_seg) *out_seg = 0xA000u;
    if (out_off) *out_off = (uint16_t)(y * 320u + x);
    if (out_col) *out_col = x;
}

uint8_t *seg000_surface_pixel_ptr_ext(const uint16_t *surface, int16_t x, int16_t y) {
    uint8_t *base;
    if (!surface) return NULL;
    base = dos_make_far_ptr(surface[3], surface[2]);
    if (!base) return NULL;
    return base + (int32_t)y * (int32_t)surface[1] + (int32_t)x;
}

uint32_t ovl21_surface_pixel_address(int16_t x, int16_t y, const uint16_t *surface) {
    if (!surface) return 0;
    uint32_t off = (uint32_t)surface[2] + (uint32_t)((int32_t)y * (int32_t)surface[1] + (int32_t)x);
    uint16_t seg = (uint16_t)(surface[3] + (off >> 4));
    return ((uint32_t)seg << 16) | (off & 0x0Fu);
}

int16_t seg000_measure_string_width_ext(int16_t spacing, const uint8_t *text, uint16_t font_off, uint16_t font_seg) {
    const uint8_t *font = dos_make_far_ptr(font_seg, font_off);
    int16_t total = 0;
    if (!font || !text) return 0;
    while (*text) {
        uint8_t ch = *text++;
        if (ch == 0 || ch > 128) break;
        uint8_t gw = font[2u + (uint16_t)(ch - 1u)];
        if (gw > 0) {
            total = (int16_t)(total + (int16_t)gw);
            if (*text) total = (int16_t)(total + spacing);
        }
    }
    return total;
}

int16_t seg000_render_font_string_ext(uint16_t *surface, int16_t x, int16_t y, int16_t spacing,
                                      const uint8_t *text, uint16_t font_off, uint16_t font_seg) {
    const uint8_t *font = dos_make_far_ptr(font_seg, font_off);
    const uint8_t *pal = g_dos_ds + 0x269Eu;
    uint8_t *surf_base;
    int16_t surf_h, stride, font_h, cur_x = x;
    if (!surface || !font || !text) return x;
    surf_h = (int16_t)surface[0];
    stride = (int16_t)surface[1];
    surf_base = dos_make_far_ptr(surface[3], surface[2]);
    if (!surf_base || stride <= 0 || surf_h <= 0) return x;
    font_h = (int16_t)font[0];
    while (*text) {
        uint8_t ch = *text++;
        if (ch == 0 || ch > 128) break;
        uint8_t idx = (uint8_t)(ch - 1u);
        uint8_t gw = font[2u + idx];
        if (gw == 0) continue;
        uint16_t goff = rd16(font + 0x82u + (uint16_t)idx * 2u);
        const uint8_t *gsrc = font + goff;
        int16_t r;
        int bytes_per_row = (gw + 3) >> 2;
        for (r = 0; r < font_h; ++r) {
            int dy = y + r;
            const uint8_t *row_src = gsrc + r * bytes_per_row;
            int c;
            if (dy < 0 || dy >= surf_h) continue;
            for (c = 0; c < (int)gw; ++c) {
                int dx = cur_x + c;
                uint8_t packed = row_src[c >> 2];
                uint8_t p2 = (uint8_t)((packed >> (6 - ((c & 3) * 2))) & 3u);
                if (p2 != 0 && dx >= 0 && dx < stride) {
                    uint8_t col = pal[p2];
                    if (col != 0xFFu) surf_base[dy * stride + dx] = col;
                }
            }
        }
        cur_x = (int16_t)(cur_x + (int16_t)gw + spacing);
    }
    return cur_x;
}

/* ── Exact 16-bit DOS Surface & RLE Sprite Blitters (seg000 / seg004) ───── */
extern int16_t adjust_tile_index(int16_t tile_idx);

static void hal_copy_tile_16x16(uint16_t src_off, uint16_t src_seg, int16_t tile_idx,
                                const uint16_t *surface, int16_t gx, int16_t gy, int masked_zero) {
    const uint8_t *tiles = dos_make_far_ptr(src_seg, src_off);
    uint8_t *surf_base;
    int16_t surf_h, stride;
    int r, c;
    if (!tiles || !surface || tile_idx < 0) return;
    tile_idx = (int16_t)(uint8_t)adjust_tile_index(tile_idx);
    surf_h = (int16_t)surface[0];
    stride = (int16_t)surface[1];
    surf_base = dos_make_far_ptr(surface[3], surface[2]);
    if (!surf_base || surf_h <= 0 || stride <= 0) return;
    const uint8_t *src = tiles + (size_t)tile_idx * 256u;
    for (r = 0; r < 16; ++r) {
        int dy = (int)gy + r;
        if (dy < 0 || dy >= surf_h) continue;
        uint8_t *dst_row = surf_base + dy * stride;
        const uint8_t *src_row = src + r * 16;
        for (c = 0; c < 16; ++c) {
            int dx = (int)gx + c;
            if (dx < 0 || dx >= stride) continue;
            if (!masked_zero || dst_row[dx] == 0u) {
                dst_row[dx] = src_row[c];
            }
        }
    }
}

void ovl21_copy_tile_16x16(uint16_t off, uint16_t seg, int16_t sprite,
                           const uint16_t *surf, int16_t x, int16_t y) {
    hal_copy_tile_16x16(off, seg, sprite, surf, x, y, 0);
}

void ovl21_copy_tile_16x16_masked(uint16_t off, uint16_t seg, int16_t sprite,
                                  const uint16_t *surf, int16_t x, int16_t y) {
    hal_copy_tile_16x16(off, seg, sprite, surf, x, y, 1);
}

static const uint8_t *hal_skip_rle_row(const uint8_t *src, int row_ended) {
    if (row_ended) return src;
    uint8_t cmd = *src++;
    if (cmd == 0xFFu) return src;
    if (cmd == 0xFDu) {
        for (;;) {
            uint8_t rl = *src++;
            if (rl == 0xFFu) return src;
            src++;
        }
    } else {
        for (;;) {
            uint8_t tok = *src++;
            if (tok == 0xFFu) return src;
            if (tok == 0xFEu) src += 2;
        }
    }
}

static void hal_blit_dos_sprite(int16_t sprite_index, int16_t x_pos, int16_t y_pos,
                                const uint16_t *surface, uint16_t sheet_off, uint16_t sheet_seg,
                                int masked_zero, int solid_color) {
    const uint8_t *tbl = dos_make_far_ptr(sheet_seg, sheet_off);
    uint8_t *surf_base;
    int16_t surf_h, stride;
    int flip = (sprite_index < 0);
    uint16_t idx = (uint16_t)(sprite_index & 0x7FFF);
    uint16_t count, pix_off, pix_seg;
    int16_t sw, sh;
    const uint8_t *entry, *src;
    int r;

    if (!tbl || !surface) return;
    if (tbl + 6 > g_dos_ram + DOS_HAL_RAM_SIZE) return;
    count = rd16(tbl + 4);
    if (idx > count) return;
    entry = tbl + 54u + (size_t)idx * 12u;
    if (entry + 12 > g_dos_ram + DOS_HAL_RAM_SIZE) return;
    pix_off = rd16(entry + 0);
    pix_seg = rd16(entry + 2);
    sw = (int16_t)rd16(entry + 8);
    sh = (int16_t)rd16(entry + 10);
    src = dos_make_far_ptr(pix_seg, pix_off);
    const uint8_t *ram_end = g_dos_ram + DOS_HAL_RAM_SIZE;
    surf_h = (int16_t)surface[0];
    stride = (int16_t)surface[1];
    surf_base = dos_make_far_ptr(surface[3], surface[2]);
    if (!src || !surf_base || sw <= 0 || sh <= 0 || surf_h <= 0 || stride <= 0) return;

    for (r = 0; r < sh; ++r) {
        int dy = (int)y_pos + r;
        int col = 0;
        int row_ended = 0;
        if (src >= ram_end) return;
        uint8_t cmd = *src++;
        if (cmd == 0xFFu) {
            row_ended = 1;
        } else if (cmd == 0xFDu) {
            while (col < sw && src + 1 < ram_end) {
                uint8_t rl = *src++;
                uint8_t px;
                if (rl == 0xFFu) { row_ended = 1; break; }
                px = *src++;
                while (rl-- > 0) {
                    if (dy >= 0 && dy < surf_h && px != 0xFDu) {
                        int dx = flip ? ((int)x_pos + sw - 1 - col) : ((int)x_pos + col);
                        if (dx >= 0 && dx < stride) {
                            uint8_t *dst = surf_base + dy * stride + dx;
                            if (dst >= g_dos_ram && dst < ram_end && (!masked_zero || *dst == 0u)) {
                                *dst = (solid_color >= 0) ? (uint8_t)solid_color : px;
                            }
                        }
                    }
                    col++;
                }
            }
        } else {
            while (col < sw && src < ram_end) {
                uint8_t tok = *src++;
                if (tok == 0xFFu) { row_ended = 1; break; }
                if (tok == 0xFEu) {
                    if (src + 1 >= ram_end) break;
                    uint8_t rl = *src++;
                    uint8_t px = *src++;
                    while (rl-- > 0) {
                        if (dy >= 0 && dy < surf_h && px != 0xFDu) {
                            int dx = flip ? ((int)x_pos + sw - 1 - col) : ((int)x_pos + col);
                            if (dx >= 0 && dx < stride) {
                                uint8_t *dst = surf_base + dy * stride + dx;
                                if (dst >= g_dos_ram && dst < ram_end && (!masked_zero || *dst == 0u)) {
                                    *dst = (solid_color >= 0) ? (uint8_t)solid_color : px;
                                }
                            }
                        }
                        col++;
                    }
                } else {
                    if (dy >= 0 && dy < surf_h && tok != 0xFDu) {
                        int dx = flip ? ((int)x_pos + sw - 1 - col) : ((int)x_pos + col);
                        if (dx >= 0 && dx < stride) {
                            uint8_t *dst = surf_base + dy * stride + dx;
                            if (dst >= g_dos_ram && dst < ram_end && (!masked_zero || *dst == 0u)) {
                                *dst = (solid_color >= 0) ? (uint8_t)solid_color : tok;
                            }
                        }
                    }
                    col++;
                }
            }
        }
        if (!row_ended) {
            while (src < ram_end && *src++ != 0xFFu) {}
        }
    }
}

void ovl21_draw_sprite_clipped(int16_t sprite, int16_t x, const uint16_t *surf, int16_t y,
                               uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite(sprite, x, y, surf, off, seg, 0, -1);
}

void ovl21_blit_sprite_clipped(int16_t sprite, int16_t x, const uint16_t *surf, int16_t y,
                               uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite(sprite, x, y, surf, off, seg, 1, -1);
}

void seg000_draw_sprite_clipped_ext(const uint16_t *surf, int16_t sprite, int16_t x, int16_t y,
                                    uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite(sprite, x, y, surf, off, seg, 0, -1);
}

void seg000_blit_sprite_solid_color_ext(const uint16_t *surf, int16_t sprite, int16_t x, uint8_t color,
                                        int16_t y, uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite(sprite, x, y, surf, off, seg, 0, (int)color);
}

static void hal_blit_dos_sprite_scaled(const uint16_t *surf, int16_t sprite, int16_t cx,
                                       int16_t scale_pct, int16_t bottom_y,
                                       uint16_t off, uint16_t seg, int masked_zero) {
    const uint8_t *tbl = dos_make_far_ptr(seg, off);
    uint16_t idx = (uint16_t)(sprite & 0x7FFF);
    uint16_t count;
    int16_t sw, sh, dw, dh, ox, oy;
    if (!tbl || !surf || scale_pct <= 0) return;
    count = rd16(tbl + 4);
    if (idx > count) return;
    sw = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 8u);
    sh = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 10u);
    if (sw <= 0 || sh <= 0) return;
    if (scale_pct == 100) {
        ox = (int16_t)(cx - (sw >> 1));
        oy = (int16_t)(bottom_y - sh + 1);
        hal_blit_dos_sprite(sprite, ox, oy, surf, off, seg, masked_zero, -1);
        return;
    }
    /* Nearest-neighbor downscale/upscale via temporary unpacked sprite buffer */
    dw = (int16_t)((sw * scale_pct + 50) / 100);
    dh = (int16_t)((sh * scale_pct + 50) / 100);
    if (dw <= 0) dw = 1;
    if (dh <= 0) dh = 1;
    ox = (int16_t)(cx - (dw >> 1));
    oy = (int16_t)(bottom_y - dh + 1);
    /* Decode to small scratch buffer inside stack (sprites <= 128x128) */
    if (sw <= 128 && sh <= 128) {
        uint8_t tmp[128 * 128];
        uint16_t fake_surf[4];
        int r, c;
        uint8_t *surf_base = dos_make_far_ptr(surf[3], surf[2]);
        int16_t surf_h = (int16_t)surf[0], stride = (int16_t)surf[1];
        /* Temporarily decode directly by reusing hal_blit_dos_sprite on a temp buffer?
         * Simpler: decode RLE rows into tmp[sw*sh] filled with 0xFD. */
        const uint8_t *entry = tbl + 54u + (size_t)idx * 12u;
        const uint8_t *src = dos_make_far_ptr(rd16(entry + 2), rd16(entry + 0));
        const uint8_t *ram_end = g_dos_ram + DOS_HAL_RAM_SIZE;
        int flip = (sprite < 0);
        (void)fake_surf;
        if (!src || !surf_base) return;
        memset(tmp, 0xFD, (size_t)sw * (size_t)sh);
        for (r = 0; r < sh && src < ram_end; ++r) {
            int col = 0, ended = 0;
            uint8_t cmd = *src++;
            if (cmd == 0xFFu) ended = 1;
            else if (cmd == 0xFDu) {
                while (col < sw && src < ram_end) {
                    uint8_t rl = *src++;
                    if (rl == 0xFFu) { ended = 1; break; }
                    uint8_t px = *src++;
                    while (rl-- > 0 && col < sw) {
                        tmp[r * sw + (flip ? (sw - 1 - col) : col)] = px;
                        col++;
                    }
                }
            } else {
                while (col < sw && src < ram_end) {
                    uint8_t tok = *src++;
                    if (tok == 0xFFu) { ended = 1; break; }
                    if (tok == 0xFEu && src + 1 < ram_end) {
                        uint8_t rl = *src++, px = *src++;
                        while (rl-- > 0 && col < sw) {
                            tmp[r * sw + (flip ? (sw - 1 - col) : col)] = px;
                            col++;
                        }
                    } else {
                        tmp[r * sw + (flip ? (sw - 1 - col) : col)] = tok;
                        col++;
                    }
                }
            }
            if (!ended) { while (src < ram_end && *src++ != 0xFFu) {} }
        }
        for (r = 0; r < dh; ++r) {
            int dy = oy + r;
            int sr = (r * sh) / dh;
            if (dy < 0 || dy >= surf_h) continue;
            for (c = 0; c < dw; ++c) {
                int dx = ox + c;
                int sc = (c * sw) / dw;
                uint8_t px = tmp[sr * sw + sc];
                if (px != 0xFDu && dx >= 0 && dx < stride) {
                    uint8_t *dst = surf_base + dy * stride + dx;
                    if (!masked_zero || *dst == 0u) *dst = px;
                }
            }
        }
    }
}

void seg000_draw_sprite_scaled_ext(const uint16_t *surf, int16_t sprite, int16_t cx,
                                   int16_t scale_pct, int16_t bottom_y,
                                   uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite_scaled(surf, sprite, cx, scale_pct, bottom_y, off, seg, 0);
}

void ovl21_draw_sprite_scaled(int16_t sprite, const uint16_t *surf, int16_t cx,
                              int16_t scale_pct, int16_t bottom_y, uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite_scaled(surf, sprite, cx, scale_pct, bottom_y, off, seg, 0);
}

void ovl21_blit_sprite_scaled(int16_t sprite, const uint16_t *surf, int16_t cx,
                              int16_t scale_pct, int16_t bottom_y, uint16_t off, uint16_t seg) {
    hal_blit_dos_sprite_scaled(surf, sprite, cx, scale_pct, bottom_y, off, seg, 1);
}

void seg000_scale_sprite_entry_ext(int16_t sprite, int16_t x, int16_t y,
                                   int16_t *out_rect, int16_t scale_pct,
                                   uint16_t off, uint16_t seg) {
    const uint8_t *tbl = dos_make_far_ptr(seg, off);
    uint16_t idx = (uint16_t)(sprite & 0x7FFF);
    int16_t sw, sh, dw, dh;
    if (!tbl || !out_rect || scale_pct <= 0) return;
    if (idx > rd16(tbl + 4)) return;
    sw = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 8u);
    sh = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 10u);
    dw = (int16_t)((sw * scale_pct + 50) / 100);
    dh = (int16_t)((sh * scale_pct + 50) / 100);
    out_rect[0] = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 0u);
    out_rect[1] = (int16_t)rd16(tbl + 54u + (size_t)idx * 12u + 2u);
    out_rect[2] = (int16_t)(x - (dw >> 1));
    out_rect[3] = (int16_t)(y - dh + 1);
    out_rect[4] = dw;
    out_rect[5] = dh;
}

/* Exact reg-args=ax,dx,bx parameter order bridges for seg000 unit & colony renderers */
extern void render_unit_tile(int16_t sprite_x, int16_t render_flags, int16_t unit_ref,
                             int16_t scale_pct, int16_t surface_width, int16_t y_pos);
void render_unit_at_pixel(int16_t unit, int16_t flags, int16_t x,
                          int16_t scale, int16_t width, int16_t y) {
    render_unit_tile(x, flags, unit, scale, width, y);
}

extern void render_colony_tile(int16_t tile_y, int16_t tile_x, int16_t colony_index,
                               int16_t name_flag, int16_t population_flag, int16_t scale_pct,
                               uint16_t sh, uint16_t ss, uint16_t so, uint16_t sseg);
void ovl21_render_colony_tile(int16_t colony_index, int16_t pixel_x, int16_t pixel_y,
                              int16_t show_pop, int16_t show_name, int16_t scale_pct,
                              uint16_t sh, uint16_t ss, uint16_t so, uint16_t sseg) {
    render_colony_tile(pixel_y, pixel_x, colony_index, show_name, show_pop, scale_pct, sh, ss, so, sseg);
}

void seg003_blit_display_descriptor_to_vga(const uint16_t *descriptor, uint16_t src_x, uint16_t src_row,
                                           uint16_t dst_x, uint16_t dst_y, uint16_t width, uint16_t height) {
    uint16_t stride, off, seg, r;
    const uint8_t *src_base;
    if (!descriptor) return;
    stride = descriptor[1];
    off = descriptor[2];
    seg = descriptor[3];
    src_base = dos_make_far_ptr(seg, off);
    if (!src_base) return;
    for (r = 0; r < height; ++r) {
        int dy = (int)dst_y + (int)r;
        if (dy < 0 || dy >= DOS_VGA_H) continue;
        int w = (int)width;
        if ((int)dst_x + w > DOS_VGA_W) w = DOS_VGA_W - (int)dst_x;
        if (w > 0) {
            memcpy(g_dos_ram + DOS_HAL_VGA_BASE + dy * DOS_VGA_W + dst_x,
                   src_base + (size_t)(src_row + r) * stride + src_x, (size_t)w);
        }
    }
    dos_hal_present_vga();
}

uint16_t seg003_crt_atoi(const uint8_t *text) { return text ? (uint16_t)atoi((const char *)text) : 0; }
int16_t parse_dialog_integer(const uint8_t *text) { return text ? (int16_t)atoi((const char *)text) : 0; }
int16_t route_name_count(const uint8_t *text) { return text ? (int16_t)atoi((const char *)text) : 0; }

extern uint16_t crt_fread(uint8_t *dst, uint16_t size, uint16_t count, struct CrtStream *stream);
int16_t seg003_crt_fgetc(struct CrtStream *stream) {
    uint8_t ch = 0;
    if (!stream) return -1;
    if (crt_fread(&ch, 1, 1, stream) != 1) return -1;
    return (int16_t)ch;
}
int16_t seg003_save_slot_delete_path(const uint8_t *path) { (void)path; return 0; }
int32_t seg003_write_save_record(struct CrtStream *stream, uint32_t record_size, uint32_t item_count,
                                 uint16_t buf_off, uint16_t buf_seg) {
    (void)stream; (void)record_size; (void)item_count; (void)buf_off; (void)buf_seg;
    return 0;
}

/* ── seg004 DOS & CRT Runtime Hooks ─────────────────────────────────────── */
int16_t seg004_dos_close_int21(uint16_t handle, uint8_t *out_error) {
    if (out_error) *out_error = 0;
    seg003_dos_close_handle(handle);
    return 0;
}
int16_t seg004_dos_delete_int21(const uint8_t *path, uint8_t *out_error) {
    (void)path;
    if (out_error) *out_error = 0;
    return 0;
}
int16_t seg004_dos_ioctl_get_devinfo(uint16_t handle, uint16_t *out_info) {
    if (out_info) *out_info = (handle < 3) ? 0x0080u : 0x0000u;
    return 0;
}
int32_t seg004_dos_lseek_int21(uint16_t handle, int32_t offset, uint8_t whence, uint8_t *out_error) {
    if (out_error) *out_error = 0;
    if (handle >= DOS_MAX_HANDLES || !s_handles[handle]) {
        if (out_error) *out_error = 6;
        return -1;
    }
    int w = (whence == 0) ? SEEK_SET : ((whence == 1) ? SEEK_CUR : SEEK_END);
    fseek(s_handles[handle], offset, w);
    return (int32_t)ftell(s_handles[handle]);
}
int16_t seg004_dos_read_int21(uint16_t handle, uint8_t *buf, uint16_t count, uint8_t *out_error) {
    if (out_error) *out_error = 0;
    if (handle >= DOS_MAX_HANDLES || !s_handles[handle]) {
        if (out_error) *out_error = 6;
        return -1;
    }
    return (int16_t)fread(buf, 1, count, s_handles[handle]);
}
int16_t seg004_dos_write_int21(uint16_t handle, const uint8_t *buf, uint16_t count, uint8_t *out_error) {
    if (out_error) *out_error = 0;
    if (handle >= DOS_MAX_HANDLES || !s_handles[handle]) {
        if (out_error) *out_error = 6;
        return -1;
    }
    return (int16_t)fwrite(buf, 1, count, s_handles[handle]);
}
int16_t ovl28_dos_write_chunk(int16_t handle, uint16_t buf_off, uint16_t buf_seg,
                              uint16_t count, uint16_t *written_out) {
    const uint8_t *buf;
    size_t n;
    if (written_out) *written_out = 0;
    if (handle < 0 || handle >= DOS_MAX_HANDLES || !s_handles[handle]) return -1;
    buf = dos_make_far_ptr(buf_seg, buf_off);
    if (!buf && count > 0) return -1;
    n = (count > 0) ? fwrite(buf, 1, count, s_handles[handle]) : 0;
    if (written_out) *written_out = (uint16_t)n;
    return (n == (size_t)count) ? 0 : -1;
}
void seg004_dos_set_interrupt_vector(uint8_t irq, void (*handler)(void)) { (void)irq; (void)handler; }
void seg004_dos_terminate(uint8_t exit_code) {
    if (s_in_rollout_child) {
        if (s_child_exit_hook) s_child_exit_hook((int)exit_code);
        _exit(0);
    }
    exit((int)exit_code);
}

void seg004_crt_initialize_stream_buffer(struct CrtStream *stream) {
    if (!stream) return;
    ptrdiff_t idx = stream - crt_streams;
    if (idx < 0 || idx >= 20) return;
    if (!stream->base) {
        stream->base = (uint8_t *)calloc(1, 512);
    }
    stream->current = stream->base;
    stream->remaining = 0;
    stream->flags |= 0x08u; /* owned heap buffer */
    crt_buffer_info[idx].size = 512;
}
uint8_t *seg004_crt_startup_alloc(uint16_t size, uint16_t error_code) {
    (void)error_code;
    return (uint8_t *)calloc(1, size ? size : 1);
}
uint8_t *crt_allocate_buffer(uint16_t size) { return (uint8_t *)calloc(1, size ? size : 1); }
void seg004_crt_free_buffer(uint8_t *ptr) { free(ptr); }
int16_t seg004_crt_signal_cleanup(void) { return 0; }
void crt_init_io(void) {
    memset(crt_streams, 0, sizeof(crt_streams));
    memset(crt_buffer_info, 0, sizeof(crt_buffer_info));
    crt_last_stream = &crt_streams[19];
    crt_dos_handle_limit = DOS_MAX_HANDLES;
}
struct CrtStream *ovl30_open_stream(uint8_t *mode, uint8_t *filename) {
    return fwd_04AE_with_zero(filename, (int8_t *)mode);
}
struct CrtStream *ovl30_open_stream_words(uint8_t *mode, uint8_t *filename, uint16_t segment) {
    (void)segment;
    return fwd_04AE_with_zero(filename, (int8_t *)mode);
}
struct CrtStream *ov25_open_map_file(int8_t *mode, uint8_t *path) {
    return fwd_04AE_with_zero(path, mode);
}
struct CrtStream *ovl20_open_cache(uint8_t *mode, uint8_t *filename) {
    return fwd_04AE_with_zero(filename, (int8_t *)mode);
}
struct CrtStream *ovl24_open_formatted_filename(uint8_t *mode, uint8_t *filename) {
    return fwd_04AE_with_zero(filename, (int8_t *)mode);
}
struct CrtStream *ovl29_open_diagnostic_stream(uint8_t *mode, uint8_t *filename) {
    return fwd_04AE_with_zero(filename, (int8_t *)mode);
}
uint16_t ovl28_open_stream(uint16_t mode_str, uint16_t name_off, uint16_t name_seg) {
    uint8_t *fname = dos_make_far_ptr(name_seg, name_off);
    int8_t *mode = (int8_t *)(g_dos_ds + mode_str);
    struct CrtStream *s = fwd_04AE_with_zero(fname, mode);
    return s ? casm_native_ptr_to_ds16(s) : 0;
}
uint32_t ovl31_allocate_named_local(int16_t size_high, int16_t size_low, uint8_t *name) {
    uint32_t bytes = ((uint32_t)(uint16_t)size_high << 16) | (uint32_t)(uint16_t)size_low;
    uint16_t paras = (uint16_t)((bytes + 15u) >> 4);
    uint16_t seg = dos_alloc_paragraphs(paras ? paras : 1u);
    (void)name;
    return ((uint32_t)seg << 16);
}
int16_t seg005_hal_dos_open(const uint8_t *filename, uint8_t mode_byte, uint16_t *out_error);
int16_t seg005_hal_dos_create(const uint8_t *filename, uint16_t attr, uint16_t *out_error);
int16_t crt_dos_open(const uint8_t *filename, uint16_t mode_bits, uint16_t access_arg, uint16_t perm) {
    uint16_t err = 0;
    int16_t h;
    (void)access_arg; (void)perm;
    if ((mode_bits & 0x0300u) != 0) {
        h = seg005_hal_dos_create(filename, 0, &err);
    } else {
        h = seg005_hal_dos_open(filename, (uint8_t)(mode_bits & 3u), &err);
    }
    if (h >= 0 && h < DOS_MAX_HANDLES) {
        /* Bit 0x80 = text mode when O_TEXT (0x4000) set and O_BINARY (0x8000) clear */
        crt_handle_flags[h] = (uint8_t)(0x01u | (((mode_bits & 0x4000u) && !(mode_bits & 0x8000u)) ? 0x80u : 0x00u));
    }
    return h;
}
uint16_t seg004_heap_available_bytes(void *desc) { (void)desc; return 0x4000u; }
void seg004_heap_scan_stats(void *desc, uint16_t a, uint16_t *b, uint16_t *c, uint16_t *d) {
    (void)desc; (void)a;
    if (b) *b = 0x4000u;
    if (c) *c = 0x4000u;
    if (d) *d = 0;
}
uint8_t *seg004_int_to_string_core(uint32_t value, uint8_t *buf, uint16_t radix, uint8_t is_signed) {
    if (!buf) return NULL;
    if (radix == 16) snprintf((char *)buf, 32, "%x", (unsigned)value);
    else if (is_signed) snprintf((char *)buf, 32, "%d", (int32_t)value);
    else snprintf((char *)buf, 32, "%u", (unsigned)value);
    return buf;
}
int16_t find_first_matching_file(const uint8_t *pat, void *ffblk, uint16_t attr) {
    (void)pat; (void)ffblk; (void)attr;
    return -1;
}
int16_t find_next_matching_file(void *ffblk) { (void)ffblk; return -1; }

/* ── Sound/Music Driver Hooks -> dos_sdl_audio.c ────────────────────────── */
void sound_driver_tick(void) {}
void process_music_tick(void) {}
void seg000_music_release_driver_ext(void) { dos_audio_stop_music(); }

/* ── seg005 HAL (DOS File/Memory/Sound/XMS/EMS/VROOMM) ──────────────────── */
uint8_t *seg005_hal_resolve_near_ptr(uint16_t off) { return g_dos_ds + off; }
uint8_t *seg005_hal_resolve_far_ptr(uint16_t off, uint16_t seg) { return dos_make_far_ptr(seg, off); }
uint16_t seg005_hal_near_offset_of(const void *ptr) { return casm_native_ptr_to_ds16(ptr); }
uint16_t seg005_hal_read_seg_word(uint16_t seg, uint16_t off) { return rd16(g_dos_ram + seg_off_lin(seg, off)); }
void seg005_hal_write_seg_word(uint16_t seg, uint16_t off, uint16_t v) { wr16(g_dos_ram + seg_off_lin(seg, off), v); }
uint8_t seg005_hal_read_seg_byte(uint16_t seg, uint16_t off) { return g_dos_ram[seg_off_lin(seg, off)]; }
void seg005_hal_write_seg_byte(uint16_t seg, uint16_t off, uint8_t v) { g_dos_ram[seg_off_lin(seg, off)] = v; }
int16_t seg005_hal_near_sbrk(uint16_t bytes) { (void)bytes; return -1; }
void seg005_hal_crt_alloc_error(uint16_t ctx) { fprintf(stderr, "[dos_hal] CRT alloc error 0x%04X\n", ctx); }
int16_t seg005_hal_crt_set_dos_errno(uint16_t err) { return (int16_t)(err ? -1 : 0); }
uint16_t seg005_hal_get_stack_pointer(void) { return 0xE400u; }

int16_t seg005_hal_dos_open(const uint8_t *filename, uint8_t mode_byte, uint16_t *out_error) {
    char rel[512];
    const char *mode = ((mode_byte & 3u) == 0) ? "rb" : "r+b";
    const char *norm = normalize_dos_path((const char *)filename, rel, sizeof(rel));
    FILE *fp = (s_in_rollout_child && (mode_byte & 3u) != 0)
                   ? fopen("/dev/null", "wb")
                   : dos_fopen_ci(s_data_dir, norm, mode);
    int h = fp ? alloc_dos_handle_named(fp, ((mode_byte & 3u) == 0) ? norm : NULL) : -1;
    if (out_error) *out_error = (h < 0) ? 2u : 0u;
    return (int16_t)h;
}
int16_t seg005_hal_dos_create(const uint8_t *filename, uint16_t attr, uint16_t *out_error) {
    char rel[512];
    FILE *fp;
    (void)attr;
    fp = s_in_rollout_child
             ? fopen("/dev/null", "wb")
             : dos_fcreate_ci(s_data_dir, normalize_dos_path((const char *)filename, rel, sizeof(rel)));
    int h = fp ? alloc_dos_handle_named(fp, NULL) : -1;
    if (out_error) *out_error = (h < 0) ? 5u : 0u;
    return (int16_t)h;
}
int16_t seg005_hal_dos_close(int16_t handle) {
    if (handle >= 5 && handle < DOS_MAX_HANDLES && s_handles[handle]) {
        fclose(s_handles[handle]);
        s_handles[handle] = NULL;
        s_handle_rel[handle][0] = '\0';
        dos_hal_hydrate_host_structs();
    }
    return 0;
}
int16_t seg005_hal_dos_read(int16_t handle, uint8_t *buf, uint16_t count) {
    if (handle < 0 || handle >= DOS_MAX_HANDLES || !s_handles[handle]) return -1;
    return (int16_t)fread(buf, 1, count, s_handles[handle]);
}
int16_t seg005_hal_dos_write(int16_t handle, const uint8_t *buf, uint16_t count) {
    if (handle < 0 || handle >= DOS_MAX_HANDLES || !s_handles[handle]) return -1;
    return (int16_t)fwrite(buf, 1, count, s_handles[handle]);
}
int32_t seg005_hal_dos_seek(int16_t handle, int32_t offset, uint8_t origin) {
    if (handle < 0 || handle >= DOS_MAX_HANDLES || !s_handles[handle]) return -1;
    int w = (origin == 0) ? SEEK_SET : ((origin == 1) ? SEEK_CUR : SEEK_END);
    fseek(s_handles[handle], offset, w);
    return (int32_t)ftell(s_handles[handle]);
}
int16_t seg005_hal_dos_get_attr(const uint8_t *filename, uint16_t *out_attr) {
    char rel[512];
    FILE *fp = dos_fopen_ci(s_data_dir, normalize_dos_path((const char *)filename, rel, sizeof(rel)), "rb");
    if (!fp) return -1;
    fclose(fp);
    if (out_attr) *out_attr = 0x20u;
    return 0;
}
int16_t seg005_hal_dos_set_attr(const uint8_t *filename, uint16_t attr) { (void)filename; (void)attr; return 0; }
int16_t seg005_hal_dos_ioctl_get_devinfo(int16_t handle, uint16_t *out_devinfo) {
    if (out_devinfo) *out_devinfo = (handle < 3) ? 0x0080u : 0x0000u;
    return 0;
}
int16_t seg005_hal_dos_access(const uint8_t *filename, uint16_t mode) {
    uint16_t attr = 0;
    (void)mode;
    return seg005_hal_dos_get_attr(filename, &attr);
}
void seg005_hal_dos_putch(uint8_t ch) { putchar(ch); }
void ov25_print_exit_value(const uint8_t *s, int16_t v) {
    if (!s_in_rollout_child) {
        fprintf(stderr, "[1994 printf] fmt=%s val=%d\n", s ? (const char *)s : "(null)", (int)v);
    }
}
void ovl20_puts(const uint8_t *s) { ov25_print_exit_value(s, 0); }
void seg000_print_prompt_ext(const uint8_t *s) { ov25_print_exit_value(s, 0); }

uint16_t seg005_hal_dos_probe_max_paragraphs(void) {
    return (s_heap_next_seg < DOS_HAL_HEAP_END) ? (uint16_t)(DOS_HAL_HEAP_END - s_heap_next_seg) : 0;
}
int16_t seg005_hal_dos_alloc_paragraphs(uint16_t paras, uint16_t *out_seg) {
    uint16_t seg = dos_alloc_paragraphs(paras);
    if (out_seg) *out_seg = seg;
    return seg ? 0 : -1;
}
int16_t seg005_hal_dos_free_segment(uint16_t seg) { return (int16_t)free_segment(seg); }
int16_t seg005_hal_dos_resize_block(uint16_t seg, uint16_t paras, uint16_t *out_max) {
    (void)seg; (void)paras;
    if (out_max) *out_max = seg005_hal_dos_probe_max_paragraphs();
    return 0;
}
uint16_t seg005_hal_dos_alloc_chain(uint16_t paras) { return dos_alloc_paragraphs(paras); }
void seg005_hal_dos_free_chain(uint16_t seg) { free_segment(seg); }
uint16_t seg005_hal_dos_get_version(void) { return 0x0005u; }
void seg005_hal_dos_set_interrupt_vector(uint8_t v, uint16_t s, uint16_t o) { (void)v; (void)s; (void)o; }
void seg005_hal_dos_set_handle_count(uint16_t c) { (void)c; }
void seg005_hal_dos_set_dta(uint16_t s, uint16_t o) { s_dta_seg = s; s_dta_off = o; }
uint8_t seg005_hal_dos_parse_fcb(const uint8_t *t, uint16_t p, uint16_t f) { (void)t; (void)p; (void)f; return 0; }
void seg005_hal_dos_stamp_mcb_owner(uint16_t s, const uint8_t n[8]) { (void)s; (void)n; }
uint16_t seg005_hal_dos_walk_mcb_free_tail(uint16_t p, uint16_t *o) { (void)p; if (o) *o = s_heap_next_seg; return 0; }
void seg005_hal_dos_free_owned_mcbs(uint16_t p, uint16_t k) { (void)p; (void)k; }
int16_t seg005_hal_dos_load_overlay(const uint8_t *f, uint16_t l, uint16_t r) { (void)f; (void)l; (void)r; return 0; }
int16_t seg005_hal_dos_exec_child(uint16_t m, const uint8_t *p, uint16_t e, const uint8_t *c, uint16_t ch) {
    (void)m; (void)p; (void)e; (void)c; (void)ch; return 0;
}
void seg005_hal_dos_print_and_abort(const uint8_t *msg) {
    if (s_in_rollout_child) {
        if (s_child_exit_hook) s_child_exit_hook(1);
        _exit(1);
    }
    fprintf(stderr, "[dos_hal] ABORT: %s\n", msg ? (const char *)msg : "(null)");
    exit(1);
}
void seg005_hal_crt_flush_before_exec(void) { fflush(NULL); }

int16_t seg005_hal_dispatch_driver_entry(uint16_t vec, uint16_t arg) {
    /* Route Colonization's GSOUND.COL driver commands directly to dos_sdl_audio.c:
     *   0x00 / 0x01 / 0x03 / 0x05 : reset / fade / stop music
     *   0x08                      : query music playing status (CS:0x145B -> non-zero while active)
     *   0x20..0x3F                : start music track 0..31
     *   0x40..0x62                : play digitized SFX 0..34 from COLDIG.BIN */
    static int s_det_music_playing = 0;
    (void)vec;
    if (arg == 0x08u) {
        if (s_seed_explicit && (hal_script_active() || s_autoplay_enabled) && !s_script_paused) {
            /* Match exact headless/no-audio cmd 0x08 state (1 after play, 0 after stop) so
             * asynchronous SDL audio fade-outs / track endings never alter seg000's RNG calls! */
            return (int16_t)s_det_music_playing;
        }
        return (int16_t)dos_audio_is_music_playing();
    }
    if (arg == 0x00u || arg == 0x01u || arg == 0x03u || arg == 0x05u) {
        s_det_music_playing = 0;
        dos_audio_stop_music();
        return 0;
    }
    if (arg >= 0x20u && arg <= 0x3Fu) {
        s_det_music_playing = 1;
        dos_audio_play_music((int)(arg - 0x20u));
    } else if ((arg >= 0x40u && arg <= 0x62u) || (arg >= 0x8020u && arg <= 0x8026u)) {
        dos_audio_play_sfx_cmd(arg);
    }
    return 0;
}
uint32_t seg005_hal_sound_output_write(struct CrtStream *s, const uint8_t *src, uint16_t cnt) {
    (void)s; (void)src;
    return cnt;
}

/* XMS/EMS/VROOMM stubs (unneeded natively — all 31 overlays are linked in RAM!) */
uint8_t seg005_hal_xms_installed(void) { return 0; }
void seg005_hal_xms_get_entry(uint16_t *o, uint16_t *s) { if (o) *o = 0; if (s) *s = 0; }
uint16_t seg005_hal_xms_get_version(void) { return 0; }
uint8_t seg005_hal_xms_query_largest_umb(uint16_t *p, uint8_t *e) { if (p) *p = 0; if (e) *e = 0xB1; return 0; }
uint8_t seg005_hal_xms_alloc_umb(uint16_t p, uint16_t *s) { (void)p; if (s) *s = 0; return 0; }
uint8_t seg005_hal_xms_free_umb(uint16_t h) { (void)h; return 1; }
uint16_t seg005_hal_xms_query_free_kb(uint8_t *e) { if (e) *e = 0; return 0; }
uint8_t seg005_hal_xms_alloc_emb(uint16_t k, uint16_t *h) { (void)k; if (h) *h = 0; return 0; }
void seg005_hal_xms_free_emb(uint16_t h) { (void)h; }
uint8_t seg005_hal_ems_present(void) { return 0; }
uint16_t seg005_hal_ems_get_free_pages(void) { return 0; }
uint8_t seg005_hal_ems_alloc_pages(uint16_t c, uint16_t *h) { (void)c; if (h) *h = 0; return 0; }
void seg005_hal_ems_release_handle(uint16_t h) { (void)h; }
uint8_t seg005_hal_ems_chain_original(uint16_t a, uint16_t b, uint16_t d) { (void)a; (void)b; (void)d; return 0; }
void seg005_hal_vroomm_build_tables(void) {}
void seg005_hal_vroomm_heap_grow(uint16_t p) { (void)p; }
int16_t seg005_hal_vroomm_heap_shrink(uint16_t p) { (void)p; return 0; }
void seg005_hal_vroomm_decay_lru(void) {}
void seg005_hal_vroomm_release_slot(uint16_t id) { (void)id; }
uint16_t seg005_hal_vroomm_load_slot_from_cache(uint16_t id, uint16_t x) { (void)id; (void)x; return 0; }
uint16_t seg005_hal_vroomm_load_slot_from_disk(uint16_t id, int16_t h) { (void)id; (void)h; return 0; }
void seg005_hal_vroomm_relocate_slot(uint16_t id, uint16_t s) { (void)id; (void)s; }
uint16_t seg005_hal_vroomm_init_swap_pool(uint16_t e, uint16_t p) { (void)e; (void)p; return 0; }

extern uint16_t seg005_fab_decompress_stream(uint32_t *out_size_ptr, uint8_t *dest, const uint8_t *src);
typedef uint16_t (*hal_fab_read_fn)(uint16_t *count_ptr, uint8_t *buffer);
extern uint16_t seg005_fab_decompress_far(uint32_t *out_size_ptr, uint8_t *dest, hal_fab_read_fn read_cb);
extern int16_t seg004_crt_set_stream_unbuffered(struct CrtStream *stream, int16_t unused);

static struct CrtStream *s_fab_read_stream = NULL;
static uint16_t hal_stream_read_raw(struct CrtStream *sp, uint8_t *dst, uint32_t count) {
    uint32_t got = 0;
    if (!sp || !dst || count == 0) return 0;
    /* Drain any buffered bytes in CrtStream first */
    while (got < count && sp->remaining > 0 && sp->current) {
        dst[got++] = *sp->current++;
        sp->remaining--;
    }
    if (got < count) {
        int h = (int)(int8_t)sp->handle;
        if (h >= 0 && h < DOS_MAX_HANDLES && s_handles[h]) {
            size_t n = fread(dst + got, 1, (size_t)(count - got), s_handles[h]);
            got += (uint32_t)n;
        }
    }
    return (uint16_t)got;
}

static uint16_t hal_fab_stream_read_cb(uint16_t *count_ptr, uint8_t *buffer) {
    uint16_t want = count_ptr ? *count_ptr : 0;
    uint16_t got = hal_stream_read_raw(s_fab_read_stream, buffer, want);
    if (count_ptr) *count_ptr = got;
    return got;
}

extern uint16_t ovl31_init_owned_cursor(uint16_t kind, uint8_t *name, uint16_t size_low, uint16_t size_high, struct OverlayMemoryCursor *cursor);
extern void ovl31_release_cursor(struct OverlayMemoryCursor *cursor);

extern int16_t add_text_buffer_entry(uint16_t text_offset, uint16_t text_segment);
extern void ovl24_add_next_token(void);
extern void ovl24_add_next_line(void);
static int16_t s_last_text_entry_idx = 0;

void ovl24_add_text_entry(const void *s) {
    s_last_text_entry_idx = add_text_buffer_entry(dos_ptr_to_off(s), dos_ptr_to_seg(s));
}
int16_t read_resource_token_string(void) {
    ovl24_add_next_token();
    return s_last_text_entry_idx;
}
int16_t read_resource_line_string(void) {
    ovl24_add_next_line();
    return s_last_text_entry_idx;
}

extern uint8_t *crt_far_strcpy(uint8_t *dst, uint8_t *src);
uint8_t *format_copy_string_words(uint16_t dst_off, uint16_t dst_seg, uint16_t src_off, uint16_t src_seg) {
    return crt_far_strcpy(dos_make_far_ptr(dst_seg, dst_off), dos_make_far_ptr(src_seg, src_off));
}
uint8_t *format_join_path_words(uint16_t src_off, uint16_t src_seg, uint16_t dir_off, uint16_t dir_seg, uint16_t dst_off, uint16_t dst_seg) {
    uint8_t *dst = dos_make_far_ptr(dst_seg, dst_off);
    const uint8_t *dir = dos_make_far_ptr(dir_seg, dir_off);
    const uint8_t *src = dos_make_far_ptr(src_seg, src_off);
    if (!dst) return NULL;
    snprintf((char *)dst, 256, "%s%s", dir ? (const char *)dir : "", src ? (const char *)src : "");
    return dst;
}
extern int16_t measure_dialog_text_impl(void *text, void *style);
int16_t tl_measure_buffer_ax(uint16_t live_style_offset, uint8_t *text, uint16_t style_offset, uint16_t style_segment) {
    (void)live_style_offset;
    return measure_dialog_text_impl(text, dos_make_far_ptr(style_segment, style_offset));
}

uint32_t dos_hal_pit_ticks(void) {
    static uint32_t s_fast_ai_pit_bonus = 0;
    static uint32_t s_last_pit_val = 0;
    static int s_same_pit_polls = 0;
    uint32_t val;
    if (s_headless || (s_seed_explicit && (hal_script_active() || s_autoplay_enabled) && !s_script_paused)) {
        return s_headless_ticks++;
    }
    dos_sdl_poll_events();
    hal_dispatch_live_mouse_motion();
    dos_hal_present_vga();
    if (s_fast_ai && hal_in_ai_turn()) {
        s_fast_ai_pit_bonus += 8u;
    }
    val = (uint32_t)(((uint64_t)dos_sdl_ms() * 60ULL) / 1000ULL) + s_fast_ai_pit_bonus;
    if (val == s_last_pit_val) {
        if (++s_same_pit_polls >= 16) {
            s_same_pit_polls = 0;
            dos_sdl_delay(1);
            val = (uint32_t)(((uint64_t)dos_sdl_ms() * 60ULL) / 1000ULL) + s_fast_ai_pit_bonus;
        }
    } else {
        s_last_pit_val = val;
        s_same_pit_polls = 0;
    }
    return val;
}

uint16_t ovl30_load_segment(const uint8_t *path) { (void)path; return 0; }
void opening_prepare(void) {}

extern uint32_t ovl27_load_from_resource_arena(void);
extern uint32_t ovl27_load_resource(int16_t flags, uint8_t *name);
static uint8_t *s_ovl27_arena_name = NULL;
static int16_t s_ovl27_arena_flags = 0;

uint32_t ovl27_load_named_resource_local(uint8_t *name, uint16_t byte_count) {
    s_ovl27_arena_name = name;
    s_ovl27_arena_flags = (int16_t)byte_count;
    return ovl27_load_from_resource_arena();
}
uint32_t ovl27_resource_loader_local(uint16_t byte_count, uint16_t name_offset) {
    s_ovl27_arena_name = g_dos_ds + name_offset;
    s_ovl27_arena_flags = (int16_t)byte_count;
    return ovl27_load_from_resource_arena();
}
uint32_t ovl27_load_from_arena_entry(void) {
    return ovl27_load_resource(s_ovl27_arena_flags, s_ovl27_arena_name);
}

/* External overlay callers of ovl27_load_from_resource_arena pass (name, flags) in registers. */
uint32_t ov06_load_father_sprite(void *name, int16_t mode) {
    return ovl27_load_named_resource_local((uint8_t *)name, (uint16_t)mode);
}
uint32_t ov22_load_woodcut_sprite(void *name, int16_t flags) {
    return ovl27_load_named_resource_local((uint8_t *)name, (uint16_t)flags);
}
uint32_t portrait_load_cached_resource(void *name, uint16_t mode) {
    return ovl27_load_named_resource_local((uint8_t *)name, mode);
}
void *report_load_score_sprite(void *name, int16_t flags) {
    return dos_far_ptr_from_u32(ovl27_load_named_resource_local((uint8_t *)name, (uint16_t)flags));
}
uint32_t royal_load_sprite(void *key, int16_t variant) {
    return ovl27_load_named_resource_local((uint8_t *)key, (uint16_t)variant);
}

extern const uint8_t *seg005_binary_options_arg;
extern int16_t parse_binary_options(void);
uint16_t parse_binary_digits(void *text) {
    seg005_binary_options_arg = (const uint8_t *)text;
    return (uint16_t)parse_binary_options();
}

extern void *seg003_reg_stream;
extern uint8_t *seg003_reg_text;
extern int16_t print_string_chars(void);
uint16_t write_save_signature(void *text, uint16_t stream_off) {
    seg003_reg_text = (uint8_t *)text;
    seg003_reg_stream = casm_native_ds_ptr(stream_off);
    return (uint16_t)print_string_chars();
}

extern uint32_t ovl31_allocate_system_memory(int16_t size_high, int16_t size_low);
uint32_t allocate_terrain_sprite_sheet(int16_t count) {
    int32_t scaled = (int32_t)count << 8;
    return ovl31_allocate_system_memory((int16_t)((uint32_t)scaled >> 16), (int16_t)(uint16_t)scaled);
}

void ovl29_write_diagnostic(int16_t newline, const uint8_t *text) {
    fprintf(stderr, "[1994 DIAG] %s%s", text ? (const char *)text : "(null)", newline ? "\n" : "");
}

void ovl31_invoke_callback_local(uint32_t callback) { (void)callback; }

/* Override 1994 BIOS INT 08h-dependent LFSR dissolve blit (which spins on
 * seg004_bios_motor_flag waiting for a DOS hardware timer interrupt). */
void seg000_copy_vga_blit_ext(uint16_t src_off, uint16_t src_seg,
                              uint16_t dst_off, uint16_t dst_seg, uint16_t mode) {
    const uint8_t *src = dos_make_far_ptr(src_seg, src_off);
    uint8_t *dst = dos_make_far_ptr(dst_seg, dst_off);
    (void)mode;
    if (src && dst) {
        memcpy(dst, src, DOS_VGA_SIZE);
        /* Do NOT call dos_hal_present_vga() here: copy_screen_to_vga() hides the
         * cursor before calling us and calls show_mouse_cursor() immediately after;
         * presenting here would display a cursorless frame and arm the 16ms throttle. */
    }
}

void text_buffer_init_overlay(
    uint16_t mode, uint16_t name_off, uint16_t name_seg,
    uint16_t size_lo, uint16_t size_hi,
    uint16_t *descriptor, uint16_t descriptor_segment
) {
    struct OverlayMemoryCursor *cur = (struct OverlayMemoryCursor *)descriptor;
    (void)descriptor_segment;
    ovl31_init_owned_cursor(
        mode, dos_make_far_ptr(name_seg, name_off),
        size_lo, size_hi, cur
    );
}

void text_buffer_release_overlay(uint16_t *descriptor, uint16_t descriptor_segment) {
    (void)descriptor_segment;
    ovl31_release_cursor((struct OverlayMemoryCursor *)descriptor);
}

int32_t ovl31_query_conventional_local(void) {
    return (int32_t)dos_query_max_conventional_bytes();
}

int32_t ovl28_encode_or_decode(
    int16_t codec, int16_t source, int16_t target,
    int16_t output_offset, int16_t output_segment,
    int16_t input_offset, int16_t input_segment,
    int32_t length
) {
    uint8_t *dst = dos_make_far_ptr((uint16_t)output_segment, (uint16_t)output_offset);
    uint8_t *src = dos_make_far_ptr((uint16_t)input_segment, (uint16_t)input_offset);
    if (codec == 1) { /* PACK_CODEC_ENCODE = FAB LZ77 decompression */
        uint32_t out_sz = 0;
        uint16_t err = 0;
        if (source == 0 && target == 0) { /* MEMORY -> MEMORY */
            if (!src || !dst) return 0;
            err = seg005_fab_decompress_stream(&out_sz, dst, src);
            return (err == 0) ? (int32_t)out_sz : 0;
        }
        if (source == 1 && target == 0) { /* STREAM -> MEMORY */
            if (!src || !dst) return 0;
            s_fab_read_stream = (struct CrtStream *)src;
            err = seg005_fab_decompress_far(&out_sz, dst, hal_fab_stream_read_cb);
            s_fab_read_stream = NULL;
            if (err != 0) fprintf(stderr, "[dos_hal] FAB stream->mem err=0x%04X len=%d\n", err, (int)length);
            return (err == 0) ? (int32_t)out_sz : 0;
        }
        return 0;
    }
    if (codec == 2) { /* PACK_CODEC_RAW_COPY */
        if (length <= 0) return 0;
        if (source == 0 && target == 0) {
            if (!src || !dst) return 0;
            memcpy(dst, src, (size_t)length);
            return length;
        }
        if (source == 1 && target == 0) {
            struct CrtStream *sp = (struct CrtStream *)src;
            uint32_t rem = (uint32_t)length;
            uint32_t total = 0;
            if (!sp || !dst) return 0;
            while (rem > 0) {
                uint32_t chunk = (rem > 32768u) ? 32768u : rem;
                uint16_t got = hal_stream_read_raw(sp, dst + total, chunk);
                if (got == 0) break;
                total += got;
                rem -= got;
            }
            return (int32_t)total;
        }
        if (source == 0 && target == 1) {
            struct CrtStream *sp = (struct CrtStream *)dst;
            int h = sp ? (int)(int8_t)sp->handle : -1;
            if (!src || h < 0 || h >= DOS_MAX_HANDLES || !s_handles[h]) return 0;
            return (int32_t)fwrite(src, 1, (size_t)length, s_handles[h]);
        }
    }
    return 0;
}

/* ── Borland Register/Stack-Staged Bridges & Variadic CRT Wrappers ──────── */
extern void refresh_map_with_dirty_flag(int16_t dirty);
extern void render_viewport_for_nation(int16_t nation);
extern int16_t view_nation;

static int16_t s_staged_map_nation = -1;

void ovl02_tier_thunk_08a4(int16_t tier, int16_t nation) {
    s_staged_map_nation = nation;
    refresh_map_with_dirty_flag(tier);
    s_staged_map_nation = -1;
}

void redraw_map_trampoline(void) {
    int16_t nation = (s_staged_map_nation >= 0) ? s_staged_map_nation : view_nation;
    render_viewport_for_nation(nation);
}

extern int16_t cargo_type_jump_dispatch(int16_t profession);
extern void render_unit_tile_parts(uint16_t y_offset, uint16_t tile_sprite, uint16_t sprite_index, uint16_t flags);

static uint16_t s_staged_unit_parts_flags = 3u;

int16_t sprite_index_with_staged_flags(int16_t unit_type, int16_t flags_for_24a) {
    s_staged_unit_parts_flags = (uint16_t)flags_for_24a;
    return cargo_type_jump_dispatch(unit_type);
}

void render_unit_parts_y_first(int16_t sprite_index, int16_t y_offset, int16_t tile_sprite) {
    render_unit_tile_parts((uint16_t)y_offset, (uint16_t)tile_sprite,
                           (uint16_t)sprite_index, s_staged_unit_parts_flags);
}

void render_unit_parts_staged_flags(int16_t sprite_index, int16_t tile_sprite, int16_t y_offset) {
    render_unit_tile_parts((uint16_t)y_offset, (uint16_t)tile_sprite,
                           (uint16_t)sprite_index, s_staged_unit_parts_flags);
}

extern int16_t read_string_from_stream(struct CrtStream *stream, uint8_t *buffer);

int16_t read_save_signature(uint8_t *buffer, int16_t stream_lo16) {
    uint16_t lo = (uint16_t)stream_lo16;
    if (lo >= HOST_NEAR_OFF_BASE) {
        return read_string_from_stream((struct CrtStream *)casm_native_ds_ptr(lo), buffer);
    }
    for (int i = 0; i < 20; ++i) {
        if ((uint16_t)(uintptr_t)&crt_streams[i] == lo) {
            return read_string_from_stream(&crt_streams[i], buffer);
        }
    }
    return read_string_from_stream((struct CrtStream *)(lo ? (g_dos_ds + lo) : NULL), buffer);
}

int16_t crt_delete_dos_path(uint8_t *path) {
    uint8_t err = 0;
    return seg004_dos_delete_int21(path, &err);
}

static void dos_norm_fmt(char *dst, size_t cap, const uint8_t *src) {
    size_t i = 0;
    if (!src) { dst[0] = '\0'; return; }
    while (*src && i + 1 < cap) {
        if (src[0] == '%' && src[1] == 'F' && src[2] == 's') {
            if (i + 2 >= cap) break;
            dst[i++] = '%'; dst[i++] = 's';
            src += 3;
        } else {
            dst[i++] = (char)*src++;
        }
    }
    dst[i] = '\0';
}

int16_t format_report_population_counts(uint8_t *buffer, uint8_t *format, int16_t displayed, int16_t total) {
    char fmt[128];
    dos_norm_fmt(fmt, sizeof(fmt), format);
    return (int16_t)snprintf((char *)buffer, 256, fmt, (int)displayed, (int)total);
}

int16_t ovl12_format_trade_line(uint8_t *buf, uint16_t fmt_off, uint8_t *name, int16_t b_value, int16_t a_value) {
    char fmt[128];
    dos_norm_fmt(fmt, sizeof(fmt), g_dos_ds + fmt_off);
    return (int16_t)snprintf((char *)buf, 256, fmt, name ? (const char *)name : "", (int)b_value, (int)a_value);
}

int16_t visit_sprintf_far(uint8_t *buffer, uint8_t *format, uint8_t *argument) {
    char fmt[256];
    dos_norm_fmt(fmt, sizeof(fmt), format);
    return (int16_t)snprintf((char *)buffer, 256, fmt, argument ? (const char *)argument : "");
}

int16_t ovl19_format_local_debug_message(
    uint8_t *buffer, uint8_t *format,
    int16_t origin_x, int16_t origin_y, int16_t target_x, int16_t target_y,
    int16_t limit, int16_t direction
) {
    char fmt[128];
    dos_norm_fmt(fmt, sizeof(fmt), format);
    return (int16_t)snprintf((char *)buffer, 256, fmt,
                             (int)origin_x, (int)origin_y, (int)target_x, (int)target_y,
                             (int)limit, (int)direction);
}

int16_t ovl19_format_coarse_debug_message(
    uint8_t *buffer, uint8_t *format,
    int16_t direction, int16_t offset_x, int16_t offset_y,
    int16_t best_x, int16_t best_y, int16_t original_x, int16_t original_y,
    int16_t start_x, int16_t start_y
) {
    char fmt[128];
    dos_norm_fmt(fmt, sizeof(fmt), format);
    return (int16_t)snprintf((char *)buffer, 256, fmt,
                             (int)direction, (int)offset_x, (int)offset_y,
                             (int)best_x, (int)best_y, (int)original_x, (int)original_y,
                             (int)start_x, (int)start_y);
}

void ovl30_log_printf(struct CrtStream *stream, uint8_t *format, int16_t a, int16_t b, int16_t c, int16_t d) {
    (void)stream;
    char fmt[128];
    dos_norm_fmt(fmt, sizeof(fmt), format);
    const char *s = d ? (const char *)(g_dos_ds + (uint16_t)d) : "";
    fprintf(stderr, "[ovl30_log] ");
    fprintf(stderr, fmt, (int)a, (int)b, (int)c, s);
}

extern int16_t seg005_dispatch_driver_slot(uint16_t slot_index, uint16_t arg);

void putenv_stack_check(uint16_t mode) { (void)mode; }
int16_t overlay_dispatch(void) { return seg005_dispatch_driver_slot(0u, 0u); }
int16_t ovl29_read_stack_indicator(void) { return 0; }
void seg000_cleanup_display_ext(void) { }
void seg000_exec_wrapped_lines_ext(uint8_t *first_line, uint8_t **lines) {
    (void)first_line; (void)lines;
}

extern void ov25_program_start(int16_t argc, void *argv);
void seg005_hal_game_main(void) {
    uint8_t arg0[] = "VICEROY.EXE";
    uint8_t *argv[2] = { arg0, NULL };
    ov25_program_start(1, argv);
}
