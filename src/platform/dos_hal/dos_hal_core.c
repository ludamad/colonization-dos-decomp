/* 1 MiB Virtual DOS RAM, MCB Allocator, VGA Ports, INT 10h/16h/1Ah/21h/33h,
 * and seg003/seg004/seg005 HAL implementations backed by SDL2.
 */
#include "dos_hal.h"
#include "portable_casm.h"
struct CrtStream;

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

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
static int s_headless = 0;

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

/* Strip DOS drive prefix ("C:\...") and normalize backslashes */
static const char *normalize_dos_path(const char *dos_path, char *buf, size_t cap) {
    const char *p = dos_path ? dos_path : "";
    size_t i = 0;
    if (p[0] && p[1] == ':') p += 2;
    while (*p == '\\' || *p == '/') p++;
    while (*p && i + 1 < cap) {
        buf[i++] = (*p == '\\') ? '/' : *p;
        p++;
    }
    buf[i] = '\0';
    return buf;
}

static int alloc_dos_handle(FILE *fp) {
    int h;
    for (h = 5; h < DOS_MAX_HANDLES; ++h) {
        if (!s_handles[h]) {
            s_handles[h] = fp;
            return h;
        }
    }
    return -1;
}

/* ── Lifecycle & Loaders ────────────────────────────────────────────────── */
int dos_hal_init(const char *data_dir, const DosSdlConfig *cfg) {
    int i;
    if (data_dir && data_dir[0]) {
        snprintf(s_data_dir, sizeof(s_data_dir), "%s", data_dir);
    }
    for (i = 0; i < DOS_MAX_HANDLES; ++i) s_handles[i] = NULL;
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

void dos_hal_shutdown(void) {
    int i;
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
    /* DGROUP link-time segment is 0x1B5A relative to MZ image start */
    dgroup_off = hdr_bytes + (size_t)0x1B5Au * 16u;
    if (dgroup_off >= sz) {
        free(exe);
        return -2;
    }
    copy_len = sz - dgroup_off;
    if (copy_len > 0x10000u) copy_len = 0x10000u;
    memset(g_dos_ds, 0, 0x10000u);
    memcpy(g_dos_ds, exe + dgroup_off, copy_len);
    free(exe);
    dos_hal_hydrate_host_structs();
    return 0;
}

int dos_hal_load_memdump(const char *memdump_path) {
    FILE *fp = fopen(memdump_path, "rb");
    size_t n;
    if (!fp) return -1;
    n = fread(g_dos_ram, 1, DOS_HAL_RAM_SIZE, fp);
    fclose(fp);
    if (n != DOS_HAL_RAM_SIZE) return -2;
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
    memcpy(dos_vga_ram, g_dos_ram + DOS_HAL_VGA_BASE, DOS_VGA_SIZE);
    dos_vga_present();
}

int dos_hal_save_ppm(const char *path) {
    memcpy(dos_vga_ram, g_dos_ram + DOS_HAL_VGA_BASE, DOS_VGA_SIZE);
    return dos_vga_save_ppm(path);
}

/* External shared pointer slots emitted by gen_ds_layout.S */
extern void *g_dos_ptr_slot_015C __attribute__((weak));
extern void *g_dos_ptr_slot_0160 __attribute__((weak));
extern void *g_dos_ptr_slot_0164 __attribute__((weak));
extern void *g_dos_ptr_slot_082C __attribute__((weak));
extern void *g_dos_ptr_slot_083E __attribute__((weak));
extern void *g_dos_ptr_slot_089E __attribute__((weak));
extern void *g_dos_ptr_slot_268A __attribute__((weak));
extern void *g_dos_ptr_slot_84FC __attribute__((weak));
extern void *g_dos_ptr_slot_8542 __attribute__((weak));
extern void *g_dos_ptr_slot_8D4A __attribute__((weak));
extern void *g_dos_ptr_slot_8D4E __attribute__((weak));

static void sync_far_slot(void **slot, uint16_t ds_off) {
    uint16_t off, seg;
    uint32_t lin;
    if (!slot) return;
    off = rd16(g_dos_ds + ds_off);
    seg = rd16(g_dos_ds + ds_off + 2u);
    lin = seg_off_lin(seg, off);
    *slot = (seg || off) ? (void *)(g_dos_ram + lin) : NULL;
}

static void sync_near_slot(void **slot, uint16_t ds_off) {
    uint16_t off;
    if (!slot) return;
    off = rd16(g_dos_ds + ds_off);
    *slot = off ? (void *)(g_dos_ds + off) : NULL;
}

void dos_hal_sync_ptr_slots_from_ds(void) {
    sync_far_slot(&g_dos_ptr_slot_015C, 0x015Cu);
    sync_far_slot(&g_dos_ptr_slot_0160, 0x0160u);
    sync_far_slot(&g_dos_ptr_slot_0164, 0x0164u);
    sync_far_slot(&g_dos_ptr_slot_082C, 0x082Cu);
    sync_far_slot(&g_dos_ptr_slot_083E, 0x083Eu);
    sync_far_slot(&g_dos_ptr_slot_089E, 0x089Eu);
    sync_far_slot(&g_dos_ptr_slot_268A, 0x268Au);
    sync_near_slot(&g_dos_ptr_slot_84FC, 0x84FCu);
    sync_near_slot(&g_dos_ptr_slot_8542, 0x8542u);
    sync_near_slot(&g_dos_ptr_slot_8D4A, 0x8D4Au);
    sync_near_slot(&g_dos_ptr_slot_8D4E, 0x8D4Eu);
}

/* ── 16-bit Real-Mode Memory & Segment Primitives (dos_* / casm_*) ──────── */
uint8_t *dos_make_far_ptr(uint16_t seg, uint16_t off) {
    if (seg == 0 && off == 0) return NULL;
    return g_dos_ram + seg_off_lin(seg, off);
}

uint8_t *dos_far_ptr_from_u32(uint32_t v) {
    return dos_make_far_ptr((uint16_t)(v >> 16), (uint16_t)(v & 0xFFFFu));
}

uint8_t *casm_native_ds_ptr(uint16_t off) {
    return g_dos_ds + off;
}

uint16_t casm_native_ptr_to_ds16(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t ds_b = (uintptr_t)g_dos_ds;
    if (!p) return 0;
    if (a >= ds_b && a < ds_b + 0x10000u) return (uint16_t)(a - ds_b);
    return (uint16_t)(a & 0xFFFFu);
}

uint16_t dos_load_es_offset(const void *p) {
    uintptr_t a = (uintptr_t)p;
    uintptr_t ram_b = (uintptr_t)g_dos_ram;
    if (!p) {
        s_es_seg = 0;
        return 0;
    }
    if (a >= ram_b && a < ram_b + DOS_HAL_RAM_SIZE) {
        uint32_t lin = (uint32_t)(a - ram_b);
        if (lin >= DOS_HAL_DS_BASE && lin < DOS_HAL_DS_BASE + 0x10000u) {
            s_es_seg = DOS_HAL_DS_SEG;
            return (uint16_t)(lin - DOS_HAL_DS_BASE);
        }
        s_es_seg = (uint16_t)(lin >> 4);
        return (uint16_t)(lin & 0x0Fu);
    }
    s_es_seg = DOS_HAL_DS_SEG;
    return 0;
}

uint16_t dos_get_ds(void) { return s_ds_seg; }
uint16_t dos_get_es(void) { return s_es_seg; }
uint16_t dos_get_ss(void) { return s_ss_seg; }
uint16_t dos_get_cs(void) { return s_cs_seg; }
void dos_set_ds(uint16_t seg) { s_ds_seg = seg; }
void dos_set_es(uint16_t seg) { s_es_seg = seg; }

uint16_t dos_lds_ds(uint16_t off) {
    uint32_t lin = seg_off_lin(s_ds_seg, off);
    uint16_t new_off = rd16(g_dos_ram + lin);
    uint16_t new_seg = rd16(g_dos_ram + ((lin + 2u) & 0xFFFFFu));
    s_ds_seg = new_seg;
    return new_off;
}

uint16_t dos_lds_es(uint16_t off) {
    uint32_t lin = seg_off_lin(s_ds_seg, off);
    uint16_t new_off = rd16(g_dos_ram + lin);
    uint16_t new_seg = rd16(g_dos_ram + ((lin + 2u) & 0xFFFFFu));
    s_es_seg = new_seg;
    return new_off;
}

uint16_t dos_lds_ptr(uint8_t *ptr) {
    uintptr_t a = (uintptr_t)ptr;
    uintptr_t ram_b = (uintptr_t)g_dos_ram;
    if (ptr && a >= ram_b && a < ram_b + DOS_HAL_RAM_SIZE) {
        uint32_t lin = (uint32_t)(a - ram_b);
        s_ds_seg = (uint16_t)(lin >> 4);
        return (uint16_t)(lin & 0x0Fu);
    }
    return 0;
}

uint8_t dos_es_load8(uint16_t off) { return g_dos_ram[seg_off_lin(s_es_seg, off)]; }
uint16_t dos_es_load16(uint16_t off) { return rd16(g_dos_ram + seg_off_lin(s_es_seg, off)); }
void dos_es_store8(uint16_t off, uint8_t v) { g_dos_ram[seg_off_lin(s_es_seg, off)] = v; }
void dos_es_store16(uint16_t off, uint16_t v) { wr16(g_dos_ram + seg_off_lin(s_es_seg, off), v); }

uint8_t dos_ds_load8(uint16_t off) { return g_dos_ram[seg_off_lin(s_ds_seg, off)]; }
uint16_t dos_ds_load16(uint16_t off) { return rd16(g_dos_ram + seg_off_lin(s_ds_seg, off)); }
void dos_ds_store8(uint16_t off, uint8_t v) { g_dos_ram[seg_off_lin(s_ds_seg, off)] = v; }
void dos_ds_store16(uint16_t off, uint16_t v) { wr16(g_dos_ram + seg_off_lin(s_ds_seg, off), v); }

void dos_ds_add32(uint16_t off, uint32_t delta) {
    uint32_t lin = seg_off_lin(s_ds_seg, off);
    wr32(g_dos_ram + lin, rd32(g_dos_ram + lin) + delta);
}

uint8_t dos_ss_load8(uint16_t off) { return g_dos_ram[seg_off_lin(s_ss_seg, off)]; }
uint16_t dos_ss_load16(uint16_t off) { return rd16(g_dos_ram + seg_off_lin(s_ss_seg, off)); }
uint8_t dos_cs_load8(uint16_t off) { return g_dos_ram[seg_off_lin(s_cs_seg, off)]; }
uint16_t dos_cs_load16(uint16_t off) { return rd16(g_dos_ram + seg_off_lin(s_cs_seg, off)); }

uint32_t dos_far_read32(uint16_t seg, uint16_t off) { return rd32(g_dos_ram + seg_off_lin(seg, off)); }
void dos_far_write32(uint16_t seg, uint16_t off, uint32_t v) { wr32(g_dos_ram + seg_off_lin(seg, off), v); }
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
        if ((s_vga_status_polls & 0x3Fu) == 0 && !s_headless) {
            dos_hal_present_vga();
            dos_sdl_poll_events();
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
uint16_t dos_alloc_paragraphs(uint16_t paragraphs) {
    int i;
    if (paragraphs == 0) paragraphs = 1;
    /* First try reusing a freed block of sufficient size */
    for (i = 0; i < s_mcb_count; ++i) {
        if (!s_mcbs[i].in_use && s_mcbs[i].paras >= paragraphs) {
            s_mcbs[i].in_use = 1;
            memset(g_dos_ram + ((uint32_t)s_mcbs[i].seg << 4), 0, (size_t)paragraphs * 16u);
            return s_mcbs[i].seg;
        }
    }
    if ((uint32_t)s_heap_next_seg + (uint32_t)paragraphs > DOS_HAL_HEAP_END) {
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
    (void)block; (void)paragraphs;
    return 0;
}

uint32_t dos_query_max_conventional_bytes(void) {
    if (s_heap_next_seg >= DOS_HAL_HEAP_END) return 0;
    return (uint32_t)(DOS_HAL_HEAP_END - s_heap_next_seg) * 16u;
}

uint16_t dos_get_version(void) { return 0x0005u; /* MS-DOS 5.0 */ }

/* ── Keyboard Scan/ASCII Translation ────────────────────────────────────── */
static uint16_t key_event_to_bios16(const DosKeyEvent *ev) {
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
        case 13:            return 0x1C0Du;
        case 27:            return 0x011Bu;
        case 8:             return 0x0E08u;
        case 9:             return 0x0F09u;
        case ' ':           return 0x3920u;
        default:
            if (ev->key > 0 && ev->key < 128) return (uint16_t)(ev->key & 0xFF);
            return 0;
    }
}

static int s_peeked_valid = 0;
static DosKeyEvent s_peeked_key;

static int hal_key_ready(void) {
    if (s_peeked_valid) return 1;
    dos_sdl_poll_events();
    if (dos_sdl_pop_key(&s_peeked_key)) {
        s_peeked_valid = 1;
        return 1;
    }
    return 0;
}

static uint16_t hal_read_key(void) {
    DosKeyEvent ev;
    if (s_peeked_valid) {
        ev = s_peeked_key;
        s_peeked_valid = 0;
        return key_event_to_bios16(&ev);
    }
    if (s_headless) return 0x1C0Du; /* Enter in headless mode */
    while (dos_sdl_poll_events()) {
        dos_hal_present_vga();
        if (dos_sdl_pop_key(&ev)) {
            return key_event_to_bios16(&ev);
        }
        dos_sdl_delay(16);
    }
    exit(0);
}

/* ── DOS / BIOS Software Interrupt Dispatch (dos_int_ax / dos_int86_ax) ─── */
uint16_t dos_int86_ax(uint8_t irq, uint16_t ax, uint16_t bx, uint16_t cx, uint16_t dx) {
    uint8_t ah = (uint8_t)(ax >> 8);
    uint8_t al = (uint8_t)(ax & 0xFFu);

    if (irq == 0x10u) {
        if (ah == 0x00u && al == 0x13u) {
            memset(g_dos_ram + DOS_HAL_VGA_BASE, 0, DOS_VGA_SIZE);
            dos_hal_present_vga();
            return 0;
        }
        if (ax == 0x1012u) { /* Set block of DAC registers from ES:DX */
            uint16_t i;
            const uint8_t *p = g_dos_ram + seg_off_lin(s_es_seg, dx);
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
        uint32_t t = dos_sdl_bios_ticks();
        wr32(g_dos_ram + 0x046Cu, t);
        return (uint16_t)(t & 0xFFFFu);
    }

    if (irq == 0x33u) {
        if (ax == 0x0000u) return 0xFFFFu; /* Mouse installed */
        return 0;
    }

    if (irq == 0x21u) {
        if (ah == 0x30u) return 0x0005u; /* DOS 5.0 */
        if (ah == 0x3Du) { /* Open existing file DS:DX */
            char rel[512];
            const char *path = (const char *)(g_dos_ram + seg_off_lin(s_ds_seg, dx));
            const char *mode = ((al & 3u) == 0) ? "rb" : (((al & 3u) == 1) ? "wb" : "r+b");
            FILE *fp = dos_fopen_ci(s_data_dir, normalize_dos_path(path, rel, sizeof(rel)), mode);
            int h = fp ? alloc_dos_handle(fp) : -1;
            return (h >= 0) ? (uint16_t)h : 0xFFFFu;
        }
        if (ah == 0x3Cu) { /* Create file DS:DX */
            char rel[512], full[1024];
            const char *path = (const char *)(g_dos_ram + seg_off_lin(s_ds_seg, dx));
            snprintf(full, sizeof(full), "%s/%s", s_data_dir, normalize_dos_path(path, rel, sizeof(rel)));
            FILE *fp = fopen(full, "w+b");
            int h = fp ? alloc_dos_handle(fp) : -1;
            return (h >= 0) ? (uint16_t)h : 0xFFFFu;
        }
        if (ah == 0x3Eu) { /* Close handle BX */
            if (bx >= 5 && bx < DOS_MAX_HANDLES && s_handles[bx]) {
                fclose(s_handles[bx]);
                s_handles[bx] = NULL;
            }
            return 0;
        }
        if (ah == 0x3Fu) { /* Read CX bytes from handle BX into DS:DX */
            if (bx < DOS_MAX_HANDLES && s_handles[bx]) {
                size_t n = fread(g_dos_ram + seg_off_lin(s_ds_seg, dx), 1, cx, s_handles[bx]);
                return (uint16_t)n;
            }
            return 0;
        }
        if (ah == 0x40u) { /* Write CX bytes to handle BX from DS:DX */
            if (bx < DOS_MAX_HANDLES && s_handles[bx]) {
                size_t n = fwrite(g_dos_ram + seg_off_lin(s_ds_seg, dx), 1, cx, s_handles[bx]);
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
        if (ah == 0x4Cu) exit((int)al);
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
uint32_t input_read_bios_ticks(void) { return dos_sdl_bios_ticks(); }
uint32_t input_seed_ticks(void) { return dos_sdl_bios_ticks(); }

void seg003_mouse_query_driver(uint16_t *out_buttons, uint16_t *out_x, uint16_t *out_y) {
    DosMouseState ms;
    dos_sdl_poll_events();
    dos_sdl_get_mouse(&ms);
    if (out_buttons) *out_buttons = ms.buttons;
    if (out_x) *out_x = (uint16_t)(ms.x * 2); /* Colonization uses 640x200 INT 33h scale */
    if (out_y) *out_y = (uint16_t)ms.y;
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
    (void)vec;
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
    count = rd16(tbl + 4);
    if (idx > count) return;
    entry = tbl + 54u + (size_t)idx * 12u;
    pix_off = rd16(entry + 0);
    pix_seg = rd16(entry + 2);
    sw = (int16_t)rd16(entry + 8);
    sh = (int16_t)rd16(entry + 10);
    src = dos_make_far_ptr(pix_seg, pix_off);
    surf_h = (int16_t)surface[0];
    stride = (int16_t)surface[1];
    surf_base = dos_make_far_ptr(surface[3], surface[2]);
    if (!src || !surf_base || sw <= 0 || sh <= 0 || surf_h <= 0 || stride <= 0) return;

    for (r = 0; r < sh; ++r) {
        int dy = (int)y_pos + r;
        int col = 0;
        int row_ended = 0;
        uint8_t cmd = *src++;
        if (cmd == 0xFFu) {
            row_ended = 1;
        } else if (cmd == 0xFDu) {
            while (col < sw) {
                uint8_t rl = *src++;
                uint8_t px;
                if (rl == 0xFFu) { row_ended = 1; break; }
                px = *src++;
                while (rl-- > 0) {
                    if (dy >= 0 && dy < surf_h && px != 0xFDu) {
                        int dx = flip ? ((int)x_pos + sw - 1 - col) : ((int)x_pos + col);
                        if (dx >= 0 && dx < stride) {
                            uint8_t *dst = surf_base + dy * stride + dx;
                            if (!masked_zero || *dst == 0u) {
                                *dst = (solid_color >= 0) ? (uint8_t)solid_color : px;
                            }
                        }
                    }
                    col++;
                }
            }
        } else {
            while (col < sw) {
                uint8_t tok = *src++;
                if (tok == 0xFFu) { row_ended = 1; break; }
                if (tok == 0xFEu) {
                    uint8_t rl = *src++;
                    uint8_t px = *src++;
                    while (rl-- > 0) {
                        if (dy >= 0 && dy < surf_h && px != 0xFDu) {
                            int dx = flip ? ((int)x_pos + sw - 1 - col) : ((int)x_pos + col);
                            if (dx >= 0 && dx < stride) {
                                uint8_t *dst = surf_base + dy * stride + dx;
                                if (!masked_zero || *dst == 0u) {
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
                            if (!masked_zero || *dst == 0u) {
                                *dst = (solid_color >= 0) ? (uint8_t)solid_color : tok;
                            }
                        }
                    }
                    col++;
                }
            }
        }
        if (!row_ended) {
            const uint8_t *ram_end = g_dos_ram + DOS_HAL_RAM_SIZE;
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

int16_t seg003_crt_fgetc(struct CrtStream *stream) { (void)stream; return -1; }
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
int16_t ovl28_dos_write_chunk(uint16_t handle, const uint8_t *buf, uint16_t count) {
    uint8_t err = 0;
    return seg004_dos_write_int21(handle, buf, count, &err);
}
void seg004_dos_set_interrupt_vector(uint8_t irq, void (*handler)(void)) { (void)irq; (void)handler; }
void seg004_dos_terminate(uint8_t exit_code) { exit((int)exit_code); }

void seg004_crt_initialize_stream_buffer(struct CrtStream *stream) { (void)stream; }
uint8_t *seg004_crt_startup_alloc(uint16_t size, uint16_t error_code) {
    (void)error_code;
    return (uint8_t *)calloc(1, size ? size : 1);
}
uint8_t *crt_allocate_buffer(uint16_t size) { return (uint8_t *)calloc(1, size ? size : 1); }
void seg004_crt_free_buffer(uint8_t *ptr) { free(ptr); }
int16_t seg004_crt_signal_cleanup(void) { return 0; }
void crt_init_io(void) {}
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
    const char *mode = ((mode_byte & 3u) == 0) ? "rb" : (((mode_byte & 3u) == 1) ? "wb" : "r+b");
    FILE *fp = dos_fopen_ci(s_data_dir, normalize_dos_path((const char *)filename, rel, sizeof(rel)), mode);
    int h = fp ? alloc_dos_handle(fp) : -1;
    if (out_error) *out_error = (h < 0) ? 2u : 0u;
    return (int16_t)h;
}
int16_t seg005_hal_dos_create(const uint8_t *filename, uint16_t attr, uint16_t *out_error) {
    char rel[512], full[1024];
    (void)attr;
    snprintf(full, sizeof(full), "%s/%s", s_data_dir, normalize_dos_path((const char *)filename, rel, sizeof(rel)));
    FILE *fp = fopen(full, "w+b");
    int h = fp ? alloc_dos_handle(fp) : -1;
    if (out_error) *out_error = (h < 0) ? 5u : 0u;
    return (int16_t)h;
}
int16_t seg005_hal_dos_close(int16_t handle) {
    if (handle >= 5 && handle < DOS_MAX_HANDLES && s_handles[handle]) {
        fclose(s_handles[handle]);
        s_handles[handle] = NULL;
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
    fprintf(stderr, "[dos_hal] ABORT: %s\n", msg ? (const char *)msg : "(null)");
    exit(1);
}
void seg005_hal_crt_flush_before_exec(void) { fflush(NULL); }

int16_t seg005_hal_dispatch_driver_entry(uint16_t vec, uint16_t arg) {
    /* Route Colonization's sound driver commands directly to dos_sdl_audio.c */
    if (arg >= 0x20u && arg <= 0x3Fu) {
        dos_audio_play_music((int)(arg - 0x20u));
    } else if (arg >= 0x40u && arg <= 0x62u) {
        dos_audio_play_sfx((int)(arg - 0x40u));
    }
    (void)vec;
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

extern void ov25_program_start(int16_t argc, void *argv);
void seg005_hal_game_main(void) {
    uint8_t arg0[] = "VICEROY.EXE";
    uint8_t *argv[2] = { arg0, NULL };
    ov25_program_start(1, argv);
}
