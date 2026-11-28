/* Resident segment 7 (image 0x15F4A..0x1803B) —
 * .RTLink/Plus VMM conventional/UMB memory pool allocator, overlay segment
 * table, RTVM/RTOV memory budget configurator, environment/option parser,
 * fatal error & exit-hook runtime, file-path searcher, and DOS version check:
 *   - seg007_heap_bss (0x15F4A..0x160B4): BSS + RTVMEXP/RTVMEXT/RTVMEXPLOW
 *   - crt_heap_manager (0x160B5..0x16E5F): conventional + UMB arena pool,
 *     LRU/priority eviction, block splitting/coalescing, pinning/locking.
 *   - seg007_overlay_table (0x16E60..0x175CF): 31 overlay descriptors +
 *     VICEROY.EXE filename + embedded 10-byte far thunk helper.
 *   - crt_overlay_manager (0x175D0..0x17A5E): RTVM/RTOV memory budget &
 *     environment-override decoding and clamping.
 *   - seg007_cmd_line_preamble + parse_command_line_args (0x17A5F..0x17E82):
 *     environment option parsing, decimal parser, fatal error reporter, and
 *     PSP/atexit callback dispatcher.
 *   - search_environment_variable (0x17E83..0x18024): PSP environment scan,
 *     multi-strategy file path searcher (C,P,EPATH,A), current dir helper.
 *   - check_dos_version (0x18025..0x1803B): DOS 3.0+ version check.
 *
 * Portable C99 source; byte-verified CASM disassembly remains in
 * src/viceroy/seg007.casm and its five included routine CASM files. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* -------------------------------------------------------------------------
 * Typed structures for seg007 pool, overlay table, budgets, and exit hooks
 * ------------------------------------------------------------------------- */

/* 16-byte paragraph header for every free or allocated pool block. */
struct Seg007PoolBlock {
    uint8_t flags;         /* +0x00: bit0=free, bit1=in_addr_chain, bit2=locked,
                            *        bit3=re_rank_pending, bit4=pinned_top,
                            *        bit5=end_sentinel (0x22) */
    uint8_t reserved_01;   /* +0x01 */
    uint16_t size_paras;   /* +0x02: allocated payload paragraphs (0xFFFF if free) */
    uint16_t owner_id;     /* +0x04: 1-based overlay page id (0 if raw block) */
    uint16_t prio_or_lock; /* +0x06: LRU priority (unlocked) or lock count (locked) */
    uint16_t next_addr;    /* +0x08: next block segment in address order (0=end) */
    uint16_t prev_addr;    /* +0x0A: previous block segment in address order */
    uint16_t lru_prev;     /* +0x0C: previous block in circular free or LRU list */
    uint16_t lru_next;     /* +0x0E: next block in circular free or LRU list */
};

/* 16-byte DOS / UMB arena header linked from seg007_heap_arena_head. */
struct Seg007ArenaHeader {
    uint16_t next_arena;   /* +0x00: next arena segment in address-sorted chain */
    uint16_t prev_arena;   /* +0x02: previous arena segment */
    uint16_t para_size;    /* +0x04: total paragraphs in this arena */
    uint8_t kind;          /* +0x06: 0=conventional, 1=DOS UMB, 2=XMS UMB */
    uint8_t reserved_07;   /* +0x07 */
    uint16_t self_seg;     /* +0x08: arena header segment */
    uint16_t link_off;     /* +0x0A: 0x0008 when chained, 0x0000 at tail */
    uint16_t link_seg;     /* +0x0C: next arena segment copy */
    uint16_t reserved_0e;  /* +0x0E */
};

/* 32-byte overlay descriptor in seg007_overlay_table (0x16EE0..0x172BF). */
struct Seg007OverlayEntry {
    uint16_t runtime_state[8]; /* +0x00..+0x0F: initialized to 0 */
    uint16_t flags;            /* +0x10: 0x0040 or 0x0000 */
    uint16_t reserved_12;      /* +0x12 */
    uint16_t para_size;        /* +0x14: overlay payload paragraphs */
    uint16_t reserved_16;      /* +0x16 */
    uint32_t file_offset;      /* +0x18: byte offset in VICEROY.EXE */
    uint16_t reserved_1c;      /* +0x1C */
    uint16_t module_id;        /* +0x1E: 0x0002..0x0020 (31 overlays) */
};

/* RTVM memory budget configuration record (ES:DI in crt_overlay_manager). */
struct Seg007RtvmBudgetConfig {
    uint16_t reserved_00[3];  /* +0x00..+0x05 */
    uint16_t ems_min_limit;   /* +0x06 */
    uint16_t ems_max_limit;   /* +0x08 */
    uint16_t xms_min_limit;   /* +0x0A */
    uint16_t xms_max_limit;   /* +0x0C */
    uint16_t reserved_0e;     /* +0x0E */
    uint16_t pct_flags;       /* +0x10: bitmask selecting % vs absolute bounds */
    uint16_t conv_min_both;   /* +0x12 */
    uint16_t conv_max_both;   /* +0x14 */
    uint16_t reserved_16[2];  /* +0x16..+0x19 */
    uint16_t conv_min_none;   /* +0x1A */
    uint16_t conv_max_none;   /* +0x1C */
    uint16_t conv_min_xms;    /* +0x1E */
    uint16_t conv_max_xms;    /* +0x20 */
};

/* RTVM/RTOV available-and-selected memory sizes (DS:SI / ES:DI). */
struct Seg007MemorySizes {
    uint16_t conv_size;       /* +0x00: conventional pool size (paragraphs or 128B units) */
    uint16_t ems_size;        /* +0x02: EMS budget (KB or 16KB pages) */
    uint16_t xms_size;        /* +0x04: XMS budget */
    uint16_t xms_alt_size;    /* +0x06: alternate XMS budget when EMS == 0 */
};

/* Registered atexit / terminate callback entry (6 bytes in CS:0x0758..0x079F). */
typedef void (*Seg007ExitCallback)(void);

struct Seg007ExitHookEntry {
    Seg007ExitCallback fn;
    uint8_t mask;             /* bit0=normal exit, bit1=PSP terminate, bit2=abort */
};

/* Fatal error handler function signature. */
typedef void (*Seg007FatalHandler)(const uint8_t **msg_vec, uint16_t err_code, uint16_t err_flags);

/* -------------------------------------------------------------------------
 * Inline data block 1: seg007_heap_bss (0x15F4A, 363 bytes)
 * BSS + RTVMEXP / RTVMEXT / RTVMEXPLOW strings
 * ------------------------------------------------------------------------- */

static const uint8_t seg007_str_rtvmexp[]    = "RTVMEXP";
static const uint8_t seg007_str_rtvmext[]    = "RTVMEXT";
const uint8_t seg007_str_rtvmexplow[]        = "RTVMEXPLOW";

/* Heap manager state variables (CS:0x5D91..0x5DCF, DS=CS in crt_heap_manager). */
extern uint16_t seg007_heap_pool_start;        /* CS:0x5D91 */
extern uint16_t seg007_heap_pool_size;         /* CS:0x5D93 */
extern uint16_t seg007_heap_arena_head;        /* CS:0x5D95 */
extern uint16_t seg007_heap_arena_tail;        /* CS:0x5D97 */
extern uint16_t seg007_heap_total_arena_paras; /* CS:0x5D99 */
extern uint16_t seg007_heap_umb_arena_paras;   /* CS:0x5D9B */
extern uint16_t seg007_heap_owner_flag_off;    /* CS:0x5D9D */
extern uint16_t seg007_heap_owner_table_seg;   /* CS:0x5D9F */
extern uint16_t seg007_heap_owner_flag_mask;   /* CS:0x5DA1 */
extern uint16_t seg007_heap_primary_base;      /* CS:0x5DA3 */
extern uint16_t seg007_heap_primary_size;      /* CS:0x5DA5 */
extern uint16_t seg007_heap_primary_min_size;  /* CS:0x5DA7 */
extern uint16_t seg007_heap_initial_size;      /* CS:0x5DA9 */
extern uint16_t seg007_heap_locked_paras;      /* CS:0x5DAB */
extern uint16_t seg007_heap_max_free_paras;    /* CS:0x5DAD */
extern uint16_t seg007_heap_free_list_head;    /* CS:0x5DAF */
extern uint16_t seg007_heap_top_block;         /* CS:0x5DB1 */
extern uint16_t seg007_heap_pinned_watermark;  /* CS:0x5DB3 */
extern uint16_t seg007_heap_selected_block;    /* CS:0x5DB5 */
extern uint16_t seg007_heap_lru_head;          /* CS:0x5DB7 */
extern uint16_t seg007_heap_lru_tail;          /* CS:0x5DB9 */
extern uint16_t seg007_heap_prio_shift;        /* CS:0x5DBB */
extern uint16_t seg007_heap_prio_lo_mask;      /* CS:0x5DBD */
extern uint16_t seg007_heap_prio_hi_mask;      /* CS:0x5DBF */
extern uint16_t seg007_heap_req_paras;         /* CS:0x5DC1 */
extern uint16_t seg007_heap_req_owner;         /* CS:0x5DC3 */
extern uint16_t seg007_heap_req_prio;          /* CS:0x5DC5 */
extern uint8_t seg007_heap_rerank_dirty;       /* CS:0x5DC7 */
extern uint8_t seg007_umb_probed;              /* CS:0x5DC8 */
extern uint8_t seg007_umb_available;           /* CS:0x5DC9 */
extern uint8_t seg007_umb_use_dos5;            /* CS:0x5DCA */
extern uint8_t seg007_umb_prev_link_state;     /* CS:0x5DCB */
extern uint16_t seg007_dos_saved_strategy;     /* CS:0x5DCC */
extern uint16_t seg007_dos_saved_umb_link;     /* CS:0x5DCE */

/* Shared VMM fields in seg006 referenced by crt_heap_manager. */
extern uint16_t seg006_vm_stack_top;           /* CS:0x3952 */
extern uint16_t seg006_vm_stack_seg;           /* CS:0x3954 */
extern uint16_t seg006_current_page_id;        /* CS:0x3958 */
extern uint16_t seg006_current_page_desc_seg;  /* CS:0x395A */
extern uint16_t seg006_stack_scan_ceiling;     /* CS:0x395C */
extern uint16_t seg006_caller_frame_sp;        /* CS:0x3983 */
extern uint16_t seg006_arena_link_off;         /* CS:0x39C5 */
extern uint16_t seg006_arena_link_seg;         /* CS:0x39C7 */
extern uint8_t seg006_vmm_avail_flags;         /* CS:0x39DD */
extern uint8_t seg006_vmm_mode_flags;          /* CS:0x39DF */

/* -------------------------------------------------------------------------
 * Inline data block 2: seg007_overlay_table (0x16E60, 1904 bytes)
 * Exact 31-entry VROOMM/.RTLink overlay descriptor table + VICEROY.EXE name
 * ------------------------------------------------------------------------- */

const struct Seg007OverlayEntry seg007_overlay_segment_table[31] = {
    { { 0 }, 0x0000u, 0u, 0x03D1u, 0u, 0x00020670u, 0u, 0x0002u },
    { { 0 }, 0x0000u, 0u, 0x0720u, 0u, 0x00024BF0u, 0u, 0x0003u },
    { { 0 }, 0x0040u, 0u, 0x02B2u, 0u, 0x0002CB00u, 0u, 0x0004u },
    { { 0 }, 0x0040u, 0u, 0x0644u, 0u, 0x0002FAF0u, 0u, 0x0005u },
    { { 0 }, 0x0040u, 0u, 0x0404u, 0u, 0x00036990u, 0u, 0x0006u },
    { { 0 }, 0x0040u, 0u, 0x0316u, 0u, 0x0003B380u, 0u, 0x0007u },
    { { 0 }, 0x0040u, 0u, 0x0140u, 0u, 0x0003EA60u, 0u, 0x0008u },
    { { 0 }, 0x0040u, 0u, 0x0242u, 0u, 0x000400F0u, 0u, 0x0009u },
    { { 0 }, 0x0000u, 0u, 0x017Bu, 0u, 0x000428D0u, 0u, 0x000Au },
    { { 0 }, 0x0000u, 0u, 0x016Eu, 0u, 0x00044400u, 0u, 0x000Bu },
    { { 0 }, 0x0000u, 0u, 0x0090u, 0u, 0x00045C20u, 0u, 0x000Cu },
    { { 0 }, 0x0000u, 0u, 0x04C7u, 0u, 0x00046600u, 0u, 0x000Du },
    { { 0 }, 0x0000u, 0u, 0x0735u, 0u, 0x0004BA50u, 0u, 0x000Eu },
    { { 0 }, 0x0000u, 0u, 0x02A9u, 0u, 0x00053540u, 0u, 0x000Fu },
    { { 0 }, 0x0040u, 0u, 0x03F4u, 0u, 0x000562B0u, 0u, 0x0010u },
    { { 0 }, 0x0000u, 0u, 0x037Du, 0u, 0x0005A950u, 0u, 0x0011u },
    { { 0 }, 0x0000u, 0u, 0x0112u, 0u, 0x0005E740u, 0u, 0x0012u },
    { { 0 }, 0x0040u, 0u, 0x01E4u, 0u, 0x0005FAD0u, 0u, 0x0013u },
    { { 0 }, 0x0000u, 0u, 0x015Du, 0u, 0x00061CA0u, 0u, 0x0014u },
    { { 0 }, 0x0040u, 0u, 0x02E0u, 0u, 0x000633E0u, 0u, 0x0015u },
    { { 0 }, 0x0040u, 0u, 0x0213u, 0u, 0x00066680u, 0u, 0x0016u },
    { { 0 }, 0x0040u, 0u, 0x02C2u, 0u, 0x00068980u, 0u, 0x0017u },
    { { 0 }, 0x0000u, 0u, 0x03A0u, 0u, 0x0006BB00u, 0u, 0x0018u },
    { { 0 }, 0x0000u, 0u, 0x0026u, 0u, 0x0006F850u, 0u, 0x0019u },
    { { 0 }, 0x0040u, 0u, 0x016Au, 0u, 0x0006FB40u, 0u, 0x001Au },
    { { 0 }, 0x0040u, 0u, 0x0434u, 0u, 0x00071490u, 0u, 0x001Bu },
    { { 0 }, 0x0040u, 0u, 0x008Au, 0u, 0x000763D0u, 0u, 0x001Cu },
    { { 0 }, 0x0040u, 0u, 0x00A3u, 0u, 0x00076D70u, 0u, 0x001Du },
    { { 0 }, 0x0000u, 0u, 0x0047u, 0u, 0x00077880u, 0u, 0x001Eu },
    { { 0 }, 0x0040u, 0u, 0x006Du, 0u, 0x00077E00u, 0u, 0x001Fu },
    { { 0 }, 0x0040u, 0u, 0x0070u, 0u, 0x000785A0u, 0u, 0x0020u }
};

const uint8_t seg007_vm_exe_filename[] = "VICEROY.EXE";

/* 0x16EA0 (embedded 10-byte far thunk inside seg007_overlay_table:
 * `mov bx, 0xFFFF; mov dx, cs; mov ax, 0x5DD8; retf`). */
void seg007_overlay_table_thunk_16ea0(uint16_t *out_ax, uint16_t *out_bx, uint16_t *out_dx);

/* -------------------------------------------------------------------------
 * crt_overlay_manager / parse_command_line_args / exit-hook CS=0x175D state
 * ------------------------------------------------------------------------- */

static const uint8_t seg007_str_rtvmconv[]  = "RTVMCONV";
static const uint8_t seg007_str_rtovexp[]   = "RTOVEXP";
static const uint8_t seg007_str_rtovext[]   = "RTOVEXT";
static const uint8_t seg007_str_rtovconv[]  = "RTOVCONV";
const uint8_t seg007_str_path_env[]         = "PATH";

static const uint8_t seg007_err_eov0010[]   = "eov0010: ";
static const uint8_t seg007_err_evm0019[]   = "evm0019: ";
static const uint8_t seg007_err_env_pre[]   = "Environment syntax error -- ";
static const uint8_t seg007_err_env_eq[]    = " = ";
static const uint8_t seg007_err_env_post[]  = "\r\n    (last char is erroneous)\r\n";

static const uint8_t seg007_str_fatal_hdr[] = "Fatal Error ";
static const uint8_t seg007_str_press_key[] = "\r\nPress any key to terminate.";
static const uint8_t seg007_err_ege0001[]   = "ege0001: ";
static const uint8_t seg007_err_internal[]  = "Internal error in .RTLink(R)/Plus run-time code.\r\n";

/* Runtime state variables in CS=0x175D (offsets noted in comments). */
extern struct Seg007RtvmBudgetConfig *seg007_active_budget_cfg; /* CS:0x0112 */
extern uint8_t seg007_ovl_mem_source;           /* CS:0x0217: 'N', 'E', or 'C' */
extern uint16_t seg007_ovl_best_cache_kb;       /* CS:0x0218 */
extern uint16_t seg007_saved_psp_seg;           /* CS:0x021A */
extern uint8_t seg007_parsed_env_flags;         /* CS:0x0235 */
extern uint16_t seg007_parsed_env_val1;         /* CS:0x0236 */
extern uint16_t seg007_parsed_env_val2;         /* CS:0x0238 */
extern uint16_t seg007_apply_is_conv;           /* CS:0x0441 */

extern uint8_t seg007_env_value_buf[40];        /* CS:0x0547 */
extern uint8_t seg007_opt_parse_flags;          /* CS:0x056F */
extern uint16_t seg007_opt_parse_val2;          /* CS:0x0570 */
extern uint16_t seg007_opt_parse_val1;          /* CS:0x0572 */
extern uint8_t seg007_bad_env_name_buf[17];     /* CS:0x05CE */
extern const uint8_t *seg007_env_err_vec[7];    /* CS:0x05DF */

extern Seg007FatalHandler seg007_fatal_handler; /* CS:0x0656 */
extern uint16_t seg007_saved_psp_term_off;      /* CS:0x065A */
extern uint16_t seg007_saved_psp_term_seg;      /* CS:0x065C */
extern uint16_t seg007_atexit_psp_seg;          /* CS:0x065E */
extern uint16_t seg007_psp_hook_installed;      /* CS:0x0713 */
extern struct Seg007ExitHookEntry seg007_exit_hooks[12]; /* CS:0x0758..0x079F */
extern const uint8_t *seg007_internal_err_vec[3]; /* CS:0x07CF */
extern uint8_t seg007_file_search_prompted;     /* CS:0x0B08 */

/* Active call-context slots for parameterless C ABI entry wrappers matching
 * src/overlays/overlay_stubs.h (`parse_command_line_args_body` &
 * `search_environment_variable_body`). */
extern const uint8_t *seg007_ctx_env_name;      /* DS:SI caller arg */
extern uint16_t seg007_ctx_psp_seg;             /* AX caller arg */
extern uint8_t seg007_ctx_is_vm_err;            /* BL caller arg */
extern uint8_t *seg007_ctx_env_out_buf;         /* ES:DI caller arg */

/* -------------------------------------------------------------------------
 * HAL externs for DOS interrupts, segment-addressed memory, and seg006 hooks
 * ------------------------------------------------------------------------- */

extern struct Seg007PoolBlock *seg007_hal_pool_block(uint16_t seg);
extern struct Seg007ArenaHeader *seg007_hal_arena_hdr(uint16_t seg);
extern uint16_t seg007_hal_far_read16(uint16_t seg, uint16_t off);
extern void seg007_hal_far_write16(uint16_t seg, uint16_t off, uint16_t value);
extern uint16_t seg007_hal_get_cs(void);
extern uint16_t seg007_hal_get_bp(void);

/* DOS INT 21h / INT 10h / XMM HAL operations. */
extern uint16_t seg007_hal_dos_get_version_exact(void);
extern int16_t seg007_hal_dos_get_umb_link(uint8_t *out_state);
extern int16_t seg007_hal_dos_set_umb_link(uint16_t state);
extern uint16_t seg007_hal_dos_get_alloc_strategy(void);
extern void seg007_hal_dos_set_alloc_strategy(uint16_t strategy);
extern int16_t seg007_hal_dos_alloc_paras(uint16_t paras, uint16_t *out_seg, uint16_t *out_max);
extern void seg007_hal_dos_free_block(uint16_t seg);
extern int16_t seg007_hal_xms_alloc_umb(uint16_t paras, uint16_t *out_seg, uint16_t *out_max);
extern void seg007_hal_xms_free_umb(uint16_t seg);
extern void seg007_hal_dos_dup2(uint16_t src_handle, uint16_t dst_handle);
extern void seg007_hal_dos_print_str(const uint8_t *str);
extern void seg007_hal_dos_putchar(uint8_t ch);
extern uint8_t seg007_hal_bios_get_video_mode(void);
extern uint8_t seg007_hal_dos_getch_noecho(void);
extern void seg007_hal_dos_exit(uint8_t exit_code);
extern uint8_t seg007_hal_dos_get_drive(void);
extern void seg007_hal_dos_get_cwd(uint8_t drive, uint8_t *dst_buf);
extern uint16_t seg007_hal_psp_get_env_seg(uint16_t psp_seg);
extern const uint8_t *seg007_hal_env_block_ptr(uint16_t env_seg);
extern void seg007_hal_psp_get_terminate_vec(uint16_t psp_seg, uint16_t *out_seg, uint16_t *out_off);
extern void seg007_hal_psp_set_terminate_vec(uint16_t psp_seg, uint16_t seg, uint16_t off);
extern void seg007_hal_chain_psp_terminate(uint16_t seg, uint16_t off);
extern int16_t seg007_hal_try_open_file_in_dir(const uint8_t *dir_path, const uint8_t *filename,
                                               uint8_t open_mode, uint8_t *out_full_path,
                                               uint16_t *out_handle);
extern int16_t seg007_hal_prompt_file_path(const uint8_t *filename, uint8_t *out_dir_buf);
extern int16_t seg007_hal_get_program_path_dos3(uint16_t psp_seg, uint8_t *out_path,
                                                uint16_t *out_dir_len);

/* seg006 cross-segment routines called by crt_heap_manager. */
extern int16_t seg006_xms_probe_driver(void);
extern uint16_t seg006_scan_stack_top_overlay(uint16_t start_si, uint16_t start_bx,
                                              uint16_t stack_limit, uint16_t *out_desc_seg);
extern uint16_t seg006_scan_and_vector_bp_chain(uint16_t start_si, uint16_t start_bx,
                                                uint16_t stack_limit, uint16_t page_desc_seg,
                                                uint16_t *out_sp_slots, uint16_t *out_page_ids,
                                                uint16_t *out_count, uint16_t max_entries);
extern void seg006_vector_all_stack_returns(uint16_t start_si, uint16_t start_bx,
                                            uint16_t stack_limit, uint16_t page_desc_seg);
extern void seg006_swap_out_page(uint16_t page_desc_seg, uint16_t hdr_seg,
                                 uint16_t code_seg, uint16_t data_seg);

/* Forward declarations for internal seg007 calls. */
void seg007_heap_lru_insert(uint16_t blk_seg);
void seg007_heap_lru_remove(uint16_t blk_seg);
void seg007_heap_notify_evict(uint16_t blk_seg);
void seg007_heap_mark_owner_resident(uint16_t blk_seg);
void seg007_heap_free_list_insert(uint16_t blk_seg);
uint16_t seg007_heap_block_size(uint16_t blk_seg);
void seg007_heap_split_free_block(uint16_t blk_seg, uint16_t split_seg);
void seg007_heap_recompute_max_free(void);
uint16_t seg007_heap_coalesce_free(uint16_t blk_seg, uint16_t *out_merged_seg);
void seg007_heap_restore_evicted_block(uint16_t blk_seg);
int16_t seg007_heap_prefer_high_split(uint16_t blk_seg);
void seg007_heap_rescale_priorities(void);
void seg007_dos_enable_umb_strategy(void);
void seg007_dos_restore_umb_strategy(void);
uint16_t crt_heap_manager_entry_163a3(void);
void crt_heap_manager_entry_164cd(uint16_t first_blk_seg);
int16_t crt_heap_manager_entry_169c7(uint16_t blk_seg);
uint16_t crt_overlay_manager_value_decode(uint16_t avail, uint8_t mode,
                                          const uint16_t **io_table_ptr);
void seg007_apply_env_budget(const uint8_t *env_name, uint16_t field_offset,
                             uint16_t flag_mask, uint16_t is_conv);
uint16_t seg007_clamp_budget_range(uint16_t avail, uint16_t max_val,
                                   uint16_t min_val, uint16_t pct_mask);
uint8_t seg007_parse_command_line_args(const uint8_t *var_name, uint16_t psp_seg,
                                       uint8_t is_vm_err, uint16_t *out_val1,
                                       uint16_t *out_val2);
void seg007_report_env_syntax_error(const uint8_t *var_name, uint8_t *bad_char_ptr,
                                    uint8_t is_vm_err);
uint16_t seg007_parse_decimal_uint16(const uint8_t **io_cursor, int16_t *out_has_percent);
void seg007_skip_spaces(const uint8_t **io_cursor);
void seg007_copy_str_bounded(uint8_t *dst, const uint8_t *src, uint16_t max_len);
void seg007_fatal_error_print_and_exit(const uint8_t **msg_vec, uint16_t err_code,
                                       uint16_t err_flags);
void seg007_report_internal_error(void);
void seg007_atexit_dispatch(uint8_t trigger_mask);
int16_t seg007_search_environment_variable(uint16_t psp_seg, const uint8_t *name,
                                           uint8_t *out_buf);
void seg007_get_current_dir_path(uint8_t drive, uint8_t *dst_buf);
int16_t seg007_get_program_path(uint16_t psp_seg, uint8_t *out_path, uint16_t *out_dir_len);
int16_t check_dos_version(uint16_t input);

/* =========================================================================
 * ROUTINE 1: crt_heap_manager.casm (0x160B5 .. 0x16E5F)
 * ========================================================================= */

/* 0x160B5..0x16157:
 * Initialize the VMM conventional memory pool and priority-shift bitmasks. */
void seg007_heap_init(uint16_t base_seg, uint16_t total_paras,
                      uint16_t page_table_seg, uint16_t shift_bits,
                      uint16_t flag_mask) {
    uint16_t hi_mask;

    seg007_heap_owner_flag_off = 0;
    seg007_heap_owner_table_seg = page_table_seg;
    seg007_heap_owner_flag_mask = flag_mask;
    seg007_heap_primary_size = total_paras;
    seg007_heap_initial_size = total_paras;
    seg007_heap_prio_shift = shift_bits;

    seg007_heap_locked_paras = 0;
    seg007_heap_arena_head = 0;
    seg007_heap_arena_tail = 0;
    seg007_heap_total_arena_paras = 0;
    seg007_heap_umb_arena_paras = 0;

    if (total_paras != 0) {
        struct Seg007PoolBlock *blk = seg007_hal_pool_block(base_seg);
        seg007_heap_pool_size = total_paras;
        seg007_heap_max_free_paras = (uint16_t)(total_paras - 1u);
        seg007_heap_free_list_head = base_seg;
        seg007_heap_top_block = base_seg;
        seg007_heap_primary_base = base_seg;
        seg007_heap_pool_start = base_seg;
        seg007_heap_pinned_watermark = base_seg;

        blk->flags = 0x03u; /* free + in address chain */
        blk->size_paras = 0xFFFFu;
        blk->next_addr = 0;
        blk->prev_addr = 0;
        blk->lru_prev = base_seg;
        blk->lru_next = base_seg;
    }

    seg007_heap_lru_head = 0;
    seg007_heap_lru_tail = 0;
    seg007_heap_rerank_dirty = 0;

    hi_mask = (uint16_t)(0xFFFFu << (shift_bits & 0x0Fu));
    seg007_heap_prio_hi_mask = hi_mask;
    seg007_heap_prio_lo_mask = (uint16_t)(~hi_mask);
}

/* 0x1615B..0x16316:
 * Add a newly allocated conventional or UMB arena (`arena_seg`, `para_size`,
 * `kind`: 0=conv, 1=DOS UMB, 2=XMS UMB) to the pool and sorted arena chain. */
void seg007_heap_add_arena(uint16_t arena_seg, uint16_t para_size, uint8_t kind) {
    struct Seg007ArenaHeader *hdr;

    if (seg007_heap_primary_size == 0 && seg007_heap_total_arena_paras == 0) {
        /* First arena initializes primary pool directly at arena_seg + 1. */
        uint16_t first_blk = (uint16_t)(arena_seg + 1u);
        struct Seg007PoolBlock *blk = seg007_hal_pool_block(first_blk);

        seg007_heap_max_free_paras = (uint16_t)(para_size - 2u);
        seg007_heap_pool_size = (uint16_t)(para_size - 1u);
        seg007_heap_free_list_head = first_blk;
        seg007_heap_top_block = first_blk;
        seg007_heap_primary_base = first_blk;
        seg007_heap_pool_start = first_blk;
        seg007_heap_pinned_watermark = first_blk;

        blk->flags = 0x03u;
        blk->size_paras = 0xFFFFu;
        blk->next_addr = 0;
        blk->prev_addr = 0;
        blk->lru_prev = first_blk;
        blk->lru_next = first_blk;

        hdr = seg007_hal_arena_hdr(arena_seg);
        seg007_heap_arena_head = arena_seg;
        seg007_heap_arena_tail = arena_seg;
        seg006_arena_link_seg = arena_seg;
        seg006_arena_link_off = 0x0008u;

        hdr->self_seg = arena_seg;
        hdr->link_off = 0;
        hdr->link_seg = 0;
        hdr->next_arena = 0;
        hdr->prev_arena = 0;
    } else {
        /* Create a leading free block + trailing 0x22 sentinel block inside the arena. */
        uint16_t free_seg = (uint16_t)(arena_seg + 1u);
        uint16_t end_seg = (uint16_t)(free_seg + para_size - 2u);
        struct Seg007PoolBlock *fblk = seg007_hal_pool_block(free_seg);
        struct Seg007PoolBlock *eblk = seg007_hal_pool_block(end_seg);

        fblk->flags = 0x03u;
        fblk->size_paras = 0xFFFFu;
        fblk->next_addr = end_seg;
        fblk->prev_addr = 0;

        eblk->flags = 0x22u; /* end-of-arena sentinel */
        eblk->size_paras = 0;
        eblk->owner_id = 0;
        eblk->prio_or_lock = 0;
        eblk->prev_addr = free_seg;
        eblk->next_addr = 0;
        eblk->lru_prev = arena_seg;
        eblk->lru_next = arena_seg;

        seg007_heap_free_list_insert(free_seg);

        hdr = seg007_hal_arena_hdr(arena_seg);
        if (seg007_heap_total_arena_paras == 0) {
            seg007_heap_arena_head = arena_seg;
            seg007_heap_arena_tail = arena_seg;
            seg006_arena_link_seg = arena_seg;
            seg006_arena_link_off = 0x0008u;
            hdr->self_seg = arena_seg;
            hdr->link_off = 0;
            hdr->link_seg = 0;
            hdr->next_arena = 0;
            hdr->prev_arena = 0;
        } else if (seg007_heap_arena_head > arena_seg) {
            /* Insert at head of address-sorted arena list. */
            uint16_t old_head = seg007_heap_arena_head;
            seg007_hal_arena_hdr(old_head)->prev_arena = arena_seg;
            seg007_heap_arena_head = arena_seg;
            seg006_arena_link_seg = arena_seg;
            hdr->next_arena = old_head;
            hdr->link_seg = old_head;
            hdr->self_seg = arena_seg;
            hdr->link_off = 0x0008u;
            hdr->prev_arena = 0;
        } else {
            /* Insert in ascending segment order. */
            uint16_t cur = seg007_heap_arena_head;
            for (;;) {
                struct Seg007ArenaHeader *chdr = seg007_hal_arena_hdr(cur);
                uint16_t next = chdr->next_arena;
                if (next == 0) {
                    /* Append at tail. */
                    chdr->next_arena = arena_seg;
                    chdr->link_seg = arena_seg;
                    chdr->link_off = 0x0008u;
                    seg007_heap_arena_tail = arena_seg;
                    hdr->self_seg = arena_seg;
                    hdr->prev_arena = cur;
                    hdr->next_arena = 0;
                    hdr->link_off = 0;
                    hdr->link_seg = 0;
                    break;
                }
                if (next >= arena_seg) {
                    /* Insert between cur and next. */
                    chdr->next_arena = arena_seg;
                    chdr->link_seg = arena_seg;
                    seg007_hal_arena_hdr(next)->prev_arena = arena_seg;
                    hdr->next_arena = next;
                    hdr->prev_arena = cur;
                    hdr->self_seg = arena_seg;
                    hdr->link_seg = next;
                    hdr->link_off = 0x0008u;
                    break;
                }
                cur = next;
            }
        }
    }

    hdr->para_size = para_size;
    hdr->kind = kind;
    seg007_heap_total_arena_paras = (uint16_t)(seg007_heap_total_arena_paras + para_size);
    if (kind != 0) {
        seg007_heap_umb_arena_paras = (uint16_t)(seg007_heap_umb_arena_paras + para_size);
    }
}

/* 0x16317..0x16375:
 * Detect whether DOS 5.0+ UMBs or XMS UMBs are available. */
uint8_t seg007_umb_detect_support(void) {
    if (seg007_umb_probed == 0) {
        uint8_t dos_major = (uint8_t)(seg007_hal_dos_get_version_exact() & 0xFFu);
        if (dos_major < 3u) {
            seg007_umb_available = 0;
        } else if (dos_major >= 5u) {
            uint8_t link_state = 0;
            seg007_hal_dos_get_umb_link(&link_state);
            seg007_umb_prev_link_state = link_state;
            if (seg007_hal_dos_set_umb_link(link_state)) {
                if (link_state != 0) {
                    seg007_umb_available = 0;
                } else {
                    seg007_umb_use_dos5 = 1u;
                    seg007_umb_available = 1u;
                }
            } else {
                seg007_umb_use_dos5 = 0;
                seg007_umb_available = seg006_xms_probe_driver() ? 1u : 0u;
            }
        } else {
            seg007_umb_use_dos5 = 0;
            seg007_umb_available = seg006_xms_probe_driver() ? 1u : 0u;
        }
        seg007_umb_probed = 1u;
    }
    return seg007_umb_available;
}

/* 0x16376..0x163A2:
 * Query the largest available UMB block in paragraphs (0 if unavailable). */
uint16_t seg007_umb_query_max_paras(void) {
    if (seg007_umb_available == 0) {
        return 0;
    }
    if (seg007_umb_use_dos5 == 0) {
        uint16_t seg = 0;
        uint16_t max_avail = 0;
        seg007_hal_xms_alloc_umb(0xFFFFu, &seg, &max_avail);
        return max_avail;
    }
    {
        uint16_t max_avail;
        seg007_dos_enable_umb_strategy();
        max_avail = crt_heap_manager_entry_163a3();
        seg007_dos_restore_umb_strategy();
        return max_avail;
    }
}

/* 0x163A3 (crt_heap_manager_entry_163a3):
 * Query largest available DOS memory block via INT 21h AH=48h BX=0xFFFF. */
uint16_t crt_heap_manager_entry_163a3(void) {
    uint16_t seg = 0;
    uint16_t max_avail = 0;
    seg007_hal_dos_alloc_paras(0xFFFFu, &seg, &max_avail);
    return max_avail;
}

/* 0x16408..0x1642B:
 * Allocate a conventional DOS memory block of size in `[min_paras, max_paras]`. */
static int16_t seg007_conv_alloc_block(uint16_t min_paras, uint16_t max_paras,
                                       uint16_t *out_seg, uint16_t *out_size,
                                       uint8_t *out_kind) {
    uint16_t dummy_seg = 0;
    uint16_t avail = 0;
    uint16_t req;

    seg007_hal_dos_alloc_paras(0xFFFFu, &dummy_seg, &avail);
    if (avail < min_paras) {
        return 0;
    }
    req = avail;
    if (req >= max_paras) {
        uint16_t capped = (uint16_t)(max_paras - min_paras);
        if (capped <= 3u) {
            return 0;
        }
        req = capped;
    }
    if (!seg007_hal_dos_alloc_paras(req, out_seg, &avail)) {
        return 0;
    }
    *out_size = req;
    *out_kind = 0;
    return 1;
}

/* 0x163AF..0x16407:
 * Allocate a UMB memory block of size in `[min_paras, max_paras]` via XMS or DOS 5+. */
static int16_t seg007_umb_alloc_block(uint16_t min_paras, uint16_t max_paras,
                                      uint16_t *out_seg, uint16_t *out_size,
                                      uint8_t *out_kind) {
    if (seg007_umb_available == 0) {
        return 0;
    }
    if (seg007_umb_use_dos5 == 0) {
        uint16_t dummy_seg = 0;
        uint16_t avail = 0;
        uint16_t req;

        seg007_hal_xms_alloc_umb(0xFFFFu, &dummy_seg, &avail);
        if (avail < min_paras) {
            return 0;
        }
        req = avail;
        if (req >= max_paras) {
            uint16_t capped = (uint16_t)(max_paras - min_paras);
            if (capped <= 3u) {
                return 0;
            }
            req = capped;
        }
        if (!seg007_hal_xms_alloc_umb(req, out_seg, &avail)) {
            return 0;
        }
        *out_size = req;
        *out_kind = 2u; /* XMS UMB */
        return 1;
    }
    {
        int16_t ok;
        seg007_dos_enable_umb_strategy();
        ok = seg007_conv_alloc_block(min_paras, max_paras, out_seg, out_size, out_kind);
        if (ok) {
            *out_kind = 1u; /* DOS 5.0 UMB */
        }
        seg007_dos_restore_umb_strategy();
        return ok;
    }
}

/* 0x1642C..0x1645B:
 * Allocate UMB or conventional arenas until `target_paras` is met or exhausted. */
static void seg007_heap_alloc_arenas_loop(uint16_t target_paras, uint16_t min_paras,
                                          int16_t use_umb) {
    int16_t remaining = (int16_t)target_paras;

    while (remaining > (int16_t)min_paras) {
        uint16_t seg = 0;
        uint16_t got = 0;
        uint8_t kind = 0;
        uint16_t max_req = (uint16_t)((uint16_t)remaining + min_paras);
        int16_t ok = use_umb
                         ? seg007_umb_alloc_block(min_paras, max_req, &seg, &got, &kind)
                         : seg007_conv_alloc_block(min_paras, max_req, &seg, &got, &kind);
        if (!ok) {
            break;
        }
        seg007_heap_add_arena(seg, got, kind);
        remaining = (int16_t)(remaining - (int16_t)got);
    }
}

void seg007_heap_alloc_umb_arenas(uint16_t target_paras, uint16_t min_paras) {
    seg007_heap_alloc_arenas_loop(target_paras, min_paras, 1);
}

void seg007_heap_alloc_conv_arenas(uint16_t target_paras, uint16_t min_paras) {
    seg007_heap_alloc_arenas_loop(target_paras, min_paras, 0);
}

/* 0x1645C..0x1649D:
 * Save and switch DOS allocation strategy to high-only UMB (0x0040 / link=1),
 * and restore original settings afterward. */
void seg007_dos_enable_umb_strategy(void) {
    uint8_t link_state = 0;
    seg007_dos_saved_strategy = seg007_hal_dos_get_alloc_strategy();
    seg007_hal_dos_get_umb_link(&link_state);
    seg007_dos_saved_umb_link = (uint16_t)link_state;
    seg007_hal_dos_set_alloc_strategy(0x0040u);
    seg007_hal_dos_set_umb_link(1u);
}

void seg007_dos_restore_umb_strategy(void) {
    seg007_hal_dos_set_alloc_strategy(seg007_dos_saved_strategy);
    seg007_hal_dos_set_umb_link(seg007_dos_saved_umb_link);
}

/* 0x1649E (crt_heap_manager_entry_1649e):
 * Evict all allocated blocks across the primary pool and every extra arena. */
void crt_heap_manager_entry_1649e(void) {
    uint16_t arena_seg;

    if (seg007_heap_primary_size != 0) {
        crt_heap_manager_entry_164cd(seg007_heap_primary_base);
    }
    arena_seg = seg007_heap_arena_head;
    while (arena_seg != 0) {
        uint16_t next = seg007_hal_arena_hdr(arena_seg)->next_arena;
        crt_heap_manager_entry_164cd((uint16_t)(arena_seg + 1u));
        arena_seg = next;
    }
}

/* 0x164CD (crt_heap_manager_entry_164cd):
 * Walk an arena's address chain starting at `first_blk_seg`, evicting and
 * coalescing every allocated block. */
void crt_heap_manager_entry_164cd(uint16_t first_blk_seg) {
    uint16_t cur = first_blk_seg;

    while (cur != 0) {
        struct Seg007PoolBlock *blk = seg007_hal_pool_block(cur);
        uint16_t next = blk->next_addr;
        if ((blk->flags & 0x01u) == 0) {
            uint16_t merged_seg = 0;
            seg007_heap_notify_evict(cur);
            seg007_heap_lru_remove(cur);
            seg007_heap_free_list_insert(cur);
            seg007_heap_coalesce_free(cur, &merged_seg);
        }
        cur = next;
    }
}

/* 0x164EE..0x1652E:
 * Free all dynamically allocated DOS/UMB arenas back to DOS or XMS. */
void seg007_heap_release_all_arenas(void) {
    uint16_t cur = seg007_heap_arena_head;

    while (cur != 0) {
        struct Seg007ArenaHeader *hdr = seg007_hal_arena_hdr(cur);
        uint16_t next = hdr->next_arena;
        if (hdr->kind <= 1u) {
            seg007_hal_dos_free_block(cur);
        } else {
            seg007_hal_xms_free_umb(cur);
        }
        cur = next;
    }
    seg007_heap_arena_head = 0;
    seg007_heap_arena_tail = 0;
}

/* 0x1652F (crt_heap_manager_entry_1652f):
 * Shrink the primary conventional pool by `shrink_paras` from the top,
 * evicting any blocks that extend past the new top boundary. Returns 1 on
 * success, 0 if shrinking would violate minimum or locked size constraints. */
int16_t crt_heap_manager_entry_1652f(uint16_t shrink_paras) {
    uint16_t new_size;
    uint16_t new_top_seg;
    uint16_t cur;

    if (shrink_paras > (uint16_t)(seg007_heap_primary_size - seg007_heap_primary_min_size) ||
        shrink_paras > (uint16_t)(seg007_heap_primary_size - seg007_heap_locked_paras)) {
        return 0;
    }

    new_size = (uint16_t)(seg007_heap_primary_size - shrink_paras);
    new_top_seg = (uint16_t)(seg007_heap_primary_base + new_size);
    cur = seg007_heap_top_block;

    for (;;) {
        struct Seg007PoolBlock *blk = seg007_hal_pool_block(cur);
        seg007_heap_lru_remove(cur);
        if ((blk->flags & 0x01u) == 0) {
            seg007_heap_notify_evict(cur);
        }
        if (cur > new_top_seg) {
            cur = blk->prev_addr;
            continue;
        }
        if (cur == new_top_seg) {
            cur = blk->prev_addr;
        } else {
            seg007_heap_free_list_insert(cur);
        }
        break;
    }

    seg007_heap_top_block = cur;
    seg007_hal_pool_block(cur)->next_addr = 0;
    seg007_heap_primary_size = new_size;
    seg007_heap_recompute_max_free();
    return 1;
}

/* 0x165A0 (crt_heap_manager_entry_165a0):
 * Grow the primary conventional pool by `grow_paras`, appending a free block
 * at the old ceiling and coalescing it with the trailing block. */
void crt_heap_manager_entry_165a0(uint16_t grow_paras) {
    uint16_t old_size = seg007_heap_primary_size;
    uint16_t new_blk_seg = (uint16_t)(seg007_heap_primary_base + old_size);
    uint16_t old_top = seg007_heap_top_block;
    struct Seg007PoolBlock *nblk = seg007_hal_pool_block(new_blk_seg);
    uint16_t merged_seg = 0;

    nblk->flags = 0x03u;
    nblk->size_paras = 0;
    nblk->owner_id = 0;
    nblk->prio_or_lock = 0;
    nblk->next_addr = 0;
    nblk->prev_addr = old_top;

    seg007_hal_pool_block(old_top)->next_addr = new_blk_seg;
    seg007_heap_top_block = new_blk_seg;
    seg007_heap_primary_size = (uint16_t)(old_size + grow_paras);

    seg007_heap_free_list_insert(new_blk_seg);
    seg007_heap_coalesce_free(new_blk_seg, &merged_seg);
    seg007_heap_recompute_max_free();
}

/* 0x165FC..0x16768:
 * Main VMM conventional/UMB block allocator. Finds or evicts LRU blocks to
 * obtain `para_size` contiguous payload paragraphs, marks the block owned by
 * `owner_id` with initial priority `prio`, and returns payload segment
 * (`header_seg + 1`). Sets `*out_ok = 1` on success, `0` on failure. */
uint16_t seg007_heap_alloc(uint16_t para_size, uint16_t owner_id,
                           uint16_t prio, int16_t *out_ok) {
    uint16_t blk_seg = 0;

    seg006_vmm_mode_flags |= 0x08u;
    seg007_heap_req_paras = para_size;
    seg007_heap_req_owner = owner_id;
    seg007_heap_req_prio = prio;

    if (para_size <= seg007_heap_max_free_paras) {
        /* Fast path: walk circular free list for a free block >= para_size. */
        uint16_t cur = seg007_heap_free_list_head;
        for (;;) {
            if (seg007_heap_block_size(cur) >= para_size) {
                blk_seg = cur;
                break;
            }
            cur = seg007_hal_pool_block(cur)->lru_prev;
        }
        seg007_heap_selected_block = blk_seg;
    } else {
        /* Need eviction: check total unlocked capacity first. */
        if ((uint16_t)(para_size + seg007_heap_locked_paras + 1u) > seg007_heap_primary_size) {
            seg006_vmm_mode_flags &= 0xF7u;
            *out_ok = 0;
            return 0;
        }

        /* Re-insert any blocks whose priority changed since last sort. */
        if (seg007_heap_rerank_dirty != 0) {
            uint16_t cur = seg007_heap_lru_head;
            seg007_heap_rerank_dirty = 0;
            while (cur != 0) {
                struct Seg007PoolBlock *b = seg007_hal_pool_block(cur);
                uint16_t next = b->lru_next;
                if ((b->flags & 0x08u) != 0) {
                    seg007_heap_lru_remove(cur);
                    seg007_heap_lru_insert(cur);
                }
                cur = next;
            }
        }

        seg007_heap_max_free_paras = 0xFFFFu;

        /* Evict from LRU tail until a coalesced free region >= para_size forms. */
        {
            uint16_t victim = seg007_heap_lru_tail;
            uint16_t merged_seg = 0;
            uint16_t merged_size;

            for (;;) {
                merged_size = seg007_heap_coalesce_free(victim, &merged_seg);
                if (merged_size >= para_size) {
                    break;
                }
                victim = seg007_hal_pool_block(victim)->lru_prev;
            }
            seg007_heap_selected_block = merged_seg;

            /* Walk from victim toward LRU head: finalize eviction of overlapping
             * blocks and restore non-overlapping blocks that were merged. */
            while (victim != 0) {
                struct Seg007PoolBlock *vb = seg007_hal_pool_block(victim);
                uint16_t next_v = vb->lru_next;
                int16_t inside = 0;

                if (victim >= merged_seg) {
                    if (victim == merged_seg || (uint16_t)(victim - merged_seg - 1u) < para_size) {
                        inside = 1;
                    }
                }
                if (inside) {
                    seg007_heap_notify_evict(victim);
                    seg007_heap_lru_remove(victim);
                    if ((vb->flags & 0x02u) != 0) {
                        seg007_heap_free_list_insert(victim);
                    }
                } else {
                    seg007_heap_restore_evicted_block(victim);
                }
                victim = next_v;
            }
            blk_seg = seg007_heap_selected_block;
        }
    }

    /* Split from either low end or high end based on neighbor LRU heuristic. */
    if (!seg007_heap_prefer_high_split(blk_seg)) {
        uint16_t split_seg = (uint16_t)(blk_seg + para_size + 1u);
        seg007_heap_split_free_block(blk_seg, split_seg);
    } else {
        uint16_t blk_sz = seg007_heap_block_size(blk_seg);
        uint16_t split_seg = (uint16_t)(blk_seg + (uint16_t)(blk_sz - para_size));
        seg007_heap_split_free_block(blk_seg, split_seg);
        blk_seg = split_seg;
    }

    /* Clear temporary pinned-top flag on current LRU head if set. */
    if (seg007_heap_lru_head != 0) {
        struct Seg007PoolBlock *hb = seg007_hal_pool_block(seg007_heap_lru_head);
        if ((hb->flags & 0x10u) != 0) {
            hb->flags &= 0xEFu;
            seg007_heap_lru_remove(seg007_heap_lru_head);
            seg007_heap_lru_insert(seg007_heap_lru_head);
        }
    }

    /* Finalize allocated block header and link into LRU list. */
    {
        struct Seg007PoolBlock *ab = seg007_hal_pool_block(blk_seg);
        ab->owner_id = owner_id;
        if (prio != 0) {
            ab->flags |= 0x10u;
            ab->prio_or_lock = 0xFFFFu;
        } else {
            ab->prio_or_lock = 0;
        }
        ab->size_paras = para_size;
        ab->flags &= 0xFEu; /* clear free bit */
        seg007_heap_mark_owner_resident(blk_seg);
        seg007_heap_lru_remove(blk_seg);
        seg007_heap_lru_insert(blk_seg);
        ab->prio_or_lock = prio;
    }

    if (seg007_heap_max_free_paras == 0xFFFFu) {
        seg007_heap_recompute_max_free();
    }

    seg006_vmm_mode_flags &= 0xF7u;
    *out_ok = 1;
    return (uint16_t)(blk_seg + 1u);
}

/* 0x16769..0x167B4:
 * Move block `payload_seg` to the LRU tail (lowest priority, first to evict). */
void seg007_heap_move_to_lru_tail(uint16_t payload_seg) {
    uint16_t blk_seg = (uint16_t)(payload_seg - 1u);
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t old_tail;

    blk->flags &= 0xEFu;
    if (blk_seg == seg007_heap_lru_tail) {
        return;
    }

    blk->prio_or_lock = 0;
    seg007_heap_lru_remove(blk_seg);

    blk->lru_next = 0;
    old_tail = seg007_heap_lru_tail;
    blk->lru_prev = old_tail;
    seg007_heap_lru_tail = blk_seg;

    if (old_tail != 0) {
        seg007_hal_pool_block(old_tail)->lru_next = blk_seg;
    } else {
        seg007_heap_lru_head = blk_seg;
    }
}

/* 0x167B5..0x167E2:
 * Increment a block's LRU priority (rescaling all blocks on 16-bit overflow)
 * and flag it for deferred re-ranking. */
void seg007_heap_boost_priority(uint16_t payload_seg) {
    uint16_t blk_seg = (uint16_t)(payload_seg - 1u);
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);

    blk->prio_or_lock = (uint16_t)(blk->prio_or_lock + 1u);
    if (blk->prio_or_lock == 0) {
        seg007_heap_rescale_priorities();
        blk->prio_or_lock = 0x1000u;
    }
    blk->flags |= 0x08u;
    blk->flags &= 0xEFu;
    seg007_heap_rerank_dirty = 0xFFu;
}

/* 0x167E3..0x168D7:
 * Allocate a locked/pinned block directly at the low pinned watermark
 * (`seg007_heap_pinned_watermark`), evicting any overlapping blocks. */
uint16_t seg007_heap_alloc_pinned(uint16_t para_size, uint16_t owner_id, int16_t *out_ok) {
    uint16_t base;
    uint16_t end_seg;
    uint16_t cur;
    struct Seg007PoolBlock *blk;

    seg007_heap_req_paras = para_size;
    seg007_heap_req_owner = owner_id;

    if ((uint16_t)(seg007_heap_pool_size - seg007_heap_locked_paras) < (uint16_t)(para_size + 1u)) {
        *out_ok = 0;
        return 0;
    }

    base = seg007_heap_pinned_watermark;
    end_seg = (uint16_t)(base + para_size + 1u);
    cur = base;

    while (cur < end_seg) {
        struct Seg007PoolBlock *cb = seg007_hal_pool_block(cur);
        uint16_t next = cb->next_addr;
        if ((cb->flags & 0x01u) == 0) {
            seg007_heap_notify_evict(cur);
        } else if (seg007_heap_block_size(cur) == seg007_heap_max_free_paras) {
            seg007_heap_max_free_paras = 0xFFFFu;
        }
        seg007_heap_lru_remove(cur);
        cur = next;
        if (cur == 0) {
            break;
        }
    }

    blk = seg007_hal_pool_block(base);
    blk->next_addr = cur;
    if (cur != 0) {
        seg007_hal_pool_block(cur)->prev_addr = base;
    } else {
        seg007_heap_top_block = base;
    }

    seg007_heap_free_list_insert(base);
    seg007_heap_split_free_block(base, end_seg);
    seg007_heap_pinned_watermark = end_seg;
    seg007_heap_lru_remove(base);

    blk->flags = 0x06u; /* locked + in address chain */
    blk->owner_id = owner_id;
    blk->lru_prev = base;
    blk->lru_next = base;
    blk->prio_or_lock = 1u;
    blk->size_paras = para_size;
    seg007_heap_locked_paras = (uint16_t)(seg007_heap_locked_paras + para_size + 1u);
    seg007_heap_mark_owner_resident(base);

    /* If trailing split remainder and its successor are both free, coalesce them. */
    {
        struct Seg007PoolBlock *rem = seg007_hal_pool_block(end_seg);
        if ((rem->flags & 0x01u) != 0 && rem->next_addr != 0) {
            struct Seg007PoolBlock *after = seg007_hal_pool_block(rem->next_addr);
            if ((after->flags & 0x01u) != 0) {
                uint16_t merged_seg = 0;
                uint16_t merged_sz = seg007_heap_coalesce_free(rem->next_addr, &merged_seg);
                if (merged_sz > seg007_heap_max_free_paras) {
                    seg007_heap_max_free_paras = merged_sz;
                }
            }
        }
    }

    if (seg007_heap_max_free_paras == 0xFFFFu) {
        seg007_heap_recompute_max_free();
    }

    *out_ok = 1;
    return (uint16_t)(base + 1u);
}

/* 0x168D8..0x16925:
 * Pin/lock an allocated block (incrementing lock count if already locked). */
void seg007_heap_lock_block(uint16_t payload_seg) {
    uint16_t blk_seg = (uint16_t)(payload_seg - 1u);
    struct Seg007PoolBlock *blk;

    if (!crt_heap_manager_entry_169c7(blk_seg)) {
        return;
    }
    blk = seg007_hal_pool_block(blk_seg);
    if ((blk->flags & 0x04u) != 0) {
        blk->prio_or_lock = (uint16_t)(blk->prio_or_lock + 1u);
        return;
    }

    blk->flags |= 0x04u;
    blk->prio_or_lock = 1u;
    seg007_heap_lru_remove(blk_seg);
    blk->lru_next = blk_seg;
    blk->lru_prev = blk_seg;

    if (blk->next_addr > seg007_heap_pinned_watermark) {
        uint16_t delta = (uint16_t)(blk->next_addr - seg007_heap_pinned_watermark);
        seg007_heap_locked_paras = (uint16_t)(seg007_heap_locked_paras + delta);
        seg007_heap_pinned_watermark = (uint16_t)(seg007_heap_pinned_watermark + delta);
    }
}

/* 0x16926 (crt_heap_manager_entry_16926):
 * Unlock a pinned block; when lock count reaches 0, return it to the LRU list
 * with boosted priority `4 * prio` and pull back the pinned watermark. */
int16_t crt_heap_manager_entry_16926(uint16_t payload_seg, uint16_t prio) {
    uint16_t blk_seg = (uint16_t)(payload_seg - 1u);
    struct Seg007PoolBlock *blk;

    if (!crt_heap_manager_entry_169c7(blk_seg)) {
        return 0;
    }
    blk = seg007_hal_pool_block(blk_seg);
    if ((blk->flags & 0x04u) == 0) {
        return 0;
    }
    blk->prio_or_lock = (uint16_t)(blk->prio_or_lock - 1u);
    if (blk->prio_or_lock != 0) {
        return 1;
    }

    blk->flags &= 0xFBu;
    blk->prio_or_lock = prio;
    seg007_heap_lru_insert(blk_seg);
    blk->prio_or_lock = (uint16_t)(prio << 2);

    if (blk->next_addr == seg007_heap_pinned_watermark) {
        uint16_t cur = blk_seg;
        for (;;) {
            struct Seg007PoolBlock *cb = seg007_hal_pool_block(cur);
            uint16_t sz = seg007_heap_block_size(cur);
            seg007_heap_locked_paras = (uint16_t)(seg007_heap_locked_paras - (uint16_t)(sz + 1u));
            if (cb->prev_addr == 0) {
                seg007_heap_pinned_watermark = cur;
                break;
            }
            cur = cb->prev_addr;
            if ((seg007_hal_pool_block(cur)->flags & 0x04u) != 0) {
                seg007_heap_pinned_watermark = seg007_hal_pool_block(cur)->next_addr;
                break;
            }
        }
    }
    return 1;
}

void seg007_heap_unlock_block(uint16_t block_seg, uint16_t prio) {
    crt_heap_manager_entry_16926(block_seg, prio);
}

/* 0x16992..0x169C6:
 * Scale down all unlocked allocated blocks' LRU priorities (`(p + 15) >> 4`). */
void seg007_heap_rescale_priorities(void) {
    uint16_t cur = seg007_heap_lru_tail;
    while (cur != 0) {
        struct Seg007PoolBlock *blk = seg007_hal_pool_block(cur);
        if ((blk->flags & 0x05u) == 0) {
            blk->prio_or_lock = (uint16_t)((blk->prio_or_lock + 15u) >> 4);
        }
        cur = blk->lru_prev;
    }
}

/* 0x169C7 (crt_heap_manager_entry_169c7):
 * Block validation hook (always returns valid = 1). */
int16_t crt_heap_manager_entry_169c7(uint16_t blk_seg) {
    (void)blk_seg;
    return 1;
}

/* 0x169C9..0x16A4E:
 * Insert `blk_seg` into the priority-sorted doubly-linked LRU list. */
void seg007_heap_lru_insert(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t raw_prio;
    uint16_t shift;
    uint16_t rot_prio;
    uint16_t next_s;
    uint16_t prev_s;

    blk->flags &= 0xF7u; /* clear re-rank dirty bit */
    raw_prio = blk->prio_or_lock;
    shift = (uint16_t)(seg007_heap_prio_shift & 0x0Fu);
    rot_prio = (shift == 0)
                   ? raw_prio
                   : (uint16_t)((raw_prio << shift) | (raw_prio >> (16u - shift)));

    next_s = seg007_heap_lru_head;
    if ((rot_prio & seg007_heap_prio_lo_mask) == 0) {
        uint16_t cmp_key = (uint16_t)(rot_prio & seg007_heap_prio_hi_mask);
        while (next_s != 0) {
            struct Seg007PoolBlock *nb = seg007_hal_pool_block(next_s);
            if ((nb->flags & 0x10u) == 0 && cmp_key >= nb->prio_or_lock) {
                break;
            }
            next_s = nb->lru_next;
        }
    }

    prev_s = (next_s == 0) ? seg007_heap_lru_tail : seg007_hal_pool_block(next_s)->lru_prev;
    blk->lru_next = next_s;
    blk->lru_prev = prev_s;

    if (next_s == 0) {
        seg007_heap_lru_tail = blk_seg;
    } else {
        seg007_hal_pool_block(next_s)->lru_prev = blk_seg;
    }
    if (prev_s == 0) {
        seg007_heap_lru_head = blk_seg;
    } else {
        seg007_hal_pool_block(prev_s)->lru_next = blk_seg;
    }
}

/* 0x16A4F..0x16A9A:
 * Unlink `blk_seg` from either the doubly-linked LRU list or circular free list. */
void seg007_heap_lru_remove(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t prev_s = blk->lru_prev;
    uint16_t next_s = blk->lru_next;

    if (prev_s == 0) {
        seg007_heap_lru_head = next_s;
    } else {
        seg007_hal_pool_block(prev_s)->lru_next = next_s;
    }
    if (next_s == 0) {
        seg007_heap_lru_tail = prev_s;
    } else {
        seg007_hal_pool_block(next_s)->lru_prev = prev_s;
    }
    if (blk_seg == seg007_heap_free_list_head) {
        seg007_heap_free_list_head = (next_s == seg007_heap_free_list_head) ? 0u : next_s;
    }
}

/* 0x16A9B..0x16B45:
 * Notify the overlay page descriptor that `blk_seg` is being evicted: clear its
 * resident bit, vector any stack return frames pointing into the page, and
 * trigger EMS/XMS swap-out if the page has not yet been backed up. */
void seg007_heap_notify_evict(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t owner = blk->owner_id;
    uint16_t desc_seg;
    uint16_t flags_word;

    if (owner == 0) {
        return;
    }
    desc_seg = (uint16_t)(seg007_heap_owner_table_seg + (uint16_t)((owner - 1u) << 1));
    flags_word = (uint16_t)(seg007_hal_far_read16(desc_seg, seg007_heap_owner_flag_off) &
                            (uint16_t)(~seg007_heap_owner_flag_mask));
    seg007_hal_far_write16(desc_seg, seg007_heap_owner_flag_off, flags_word);

    if ((seg006_vmm_mode_flags & 0x01u) != 0) {
        uint16_t start_si = ((seg006_vmm_avail_flags & 0x40u) != 0) ? seg006_caller_frame_sp : 0u;
        uint16_t bp_val = seg007_hal_get_bp();
        uint16_t hit_si = seg006_scan_and_vector_bp_chain(
            start_si, bp_val, seg006_stack_scan_ceiling, desc_seg, 0, 0, 0, 0);
        if (hit_si != 0) {
            uint16_t top_desc = 0;
            uint16_t top_pid;
            seg006_vector_all_stack_returns(hit_si, bp_val, seg006_stack_scan_ceiling, desc_seg);
            top_pid = seg006_scan_stack_top_overlay(start_si, bp_val, seg006_stack_scan_ceiling, &top_desc);
            seg006_current_page_id = top_pid;
            seg006_current_page_desc_seg = top_desc;
            /* Mark the top VM stack frame as eviction-vectored (bit14 = 0x4000). */
            {
                uint16_t off = (uint16_t)(seg006_vm_stack_top - 6u);
                uint16_t f = seg007_hal_far_read16(seg006_vm_stack_seg, off);
                seg007_hal_far_write16(seg006_vm_stack_seg, off, (uint16_t)(f | 0x4000u));
            }
        }
    }

    if ((flags_word & 0x4000u) == 0 && (flags_word & 0x8800u) != 0x0800u) {
        uint16_t hdr_seg = (uint16_t)(blk_seg + 1u);
        uint16_t code_seg = (uint16_t)(hdr_seg + 1u);
        uint16_t code_paras = seg007_hal_far_read16(hdr_seg, 0x0002u);
        uint16_t data_seg = (uint16_t)(hdr_seg + code_paras);
        seg006_swap_out_page(desc_seg, hdr_seg, code_seg, data_seg);
    }
}

/* 0x16B46..0x16B6C:
 * Set the resident flag bit on the owning overlay page descriptor. */
void seg007_heap_mark_owner_resident(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t owner = blk->owner_id;
    uint16_t desc_seg;
    uint16_t flags_word;

    if (owner == 0) {
        return;
    }
    desc_seg = (uint16_t)(seg007_heap_owner_table_seg + (uint16_t)((owner - 1u) << 1));
    flags_word = seg007_hal_far_read16(desc_seg, seg007_heap_owner_flag_off);
    seg007_hal_far_write16(desc_seg, seg007_heap_owner_flag_off,
                           (uint16_t)(flags_word | seg007_heap_owner_flag_mask));
}

/* 0x16B6D..0x16BCB:
 * Insert `blk_seg` into the circular free list and update `max_free_paras`. */
void seg007_heap_free_list_insert(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t head = seg007_heap_free_list_head;
    uint16_t prev_s;
    uint16_t sz;

    if (head == 0) {
        seg007_heap_free_list_head = blk_seg;
        head = blk_seg;
        prev_s = blk_seg;
    } else {
        prev_s = seg007_hal_pool_block(head)->lru_prev;
    }

    blk->lru_next = head;
    blk->lru_prev = prev_s;
    blk->size_paras = 0xFFFFu;

    seg007_hal_pool_block(head)->lru_prev = blk_seg;
    seg007_hal_pool_block(prev_s)->lru_next = blk_seg;

    blk->flags |= 0x01u;
    blk->flags &= 0xEFu;

    sz = seg007_heap_block_size(blk_seg);
    if (sz > seg007_heap_max_free_paras) {
        seg007_heap_max_free_paras = sz;
    }
}

/* 0x16BCC..0x16BF5:
 * Return the usable paragraph size of `blk_seg`. */
uint16_t seg007_heap_block_size(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t next;

    if ((blk->flags & 0x01u) == 0) {
        return blk->size_paras;
    }
    next = blk->next_addr;
    if (next == 0) {
        next = (uint16_t)(seg007_heap_pool_start + seg007_heap_pool_size);
    }
    return (uint16_t)(next - blk_seg - 1u);
}

/* 0x16BF6..0x16C6C:
 * Split free block `blk_seg` at `split_seg` into two adjacent free blocks. */
void seg007_heap_split_free_block(uint16_t blk_seg, uint16_t split_seg) {
    uint16_t old_size = seg007_heap_block_size(blk_seg);

    if (blk_seg < split_seg && split_seg < (uint16_t)(blk_seg + old_size + 1u)) {
        struct Seg007PoolBlock *left = seg007_hal_pool_block(blk_seg);
        struct Seg007PoolBlock *right = seg007_hal_pool_block(split_seg);
        uint16_t old_lru_prev = left->lru_prev;
        uint16_t old_next_addr = left->next_addr;

        left->lru_prev = split_seg;
        left->next_addr = split_seg;

        right->lru_next = blk_seg;
        right->prev_addr = blk_seg;
        right->lru_prev = old_lru_prev;
        right->next_addr = old_next_addr;
        right->size_paras = 0xFFFFu;
        right->flags = 0x03u;

        if (old_next_addr != 0) {
            seg007_hal_pool_block(old_next_addr)->prev_addr = split_seg;
        } else {
            seg007_heap_top_block = split_seg;
        }
        seg007_hal_pool_block(old_lru_prev)->lru_next = split_seg;
    }

    if (old_size == seg007_heap_max_free_paras) {
        seg007_heap_max_free_paras = 0xFFFFu;
    }
}

/* 0x16C6D..0x16C9A:
 * Walk the circular free list and recompute `seg007_heap_max_free_paras`. */
void seg007_heap_recompute_max_free(void) {
    uint16_t best = 0;
    uint16_t head = seg007_heap_free_list_head;
    uint16_t cur = head;

    if (head != 0) {
        do {
            uint16_t sz = seg007_heap_block_size(cur);
            if (sz >= best) {
                best = sz;
            }
            cur = seg007_hal_pool_block(cur)->lru_prev;
        } while (cur != head);
    }
    seg007_heap_max_free_paras = best;
}

/* 0x16C9B..0x16D6D:
 * Mark `blk_seg` free and coalesce with adjacent free predecessor and/or
 * successor in the address chain. Returns merged paragraph size and writes
 * the resulting merged block segment to `*out_merged_seg`. */
uint16_t seg007_heap_coalesce_free(uint16_t blk_seg, uint16_t *out_merged_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t prev_s;
    uint16_t next_s;
    uint16_t merged = blk_seg;
    uint16_t after_s;

    blk->flags = (uint8_t)((blk->flags & 0xEFu) | 0x01u);
    prev_s = blk->prev_addr;
    next_s = blk->next_addr;

    if (prev_s != 0 && (seg007_hal_pool_block(prev_s)->flags & 0x01u) != 0) {
        if (next_s != 0 && (seg007_hal_pool_block(next_s)->flags & 0x01u) != 0) {
            struct Seg007PoolBlock *nb = seg007_hal_pool_block(next_s);
            after_s = nb->next_addr;
            nb->flags &= 0xFDu;
            blk->flags &= 0xFDu;
            if (nb->size_paras == 0xFFFFu) {
                seg007_heap_lru_remove(next_s);
            }
            if (blk->size_paras == 0xFFFFu) {
                seg007_heap_lru_remove(blk_seg);
            }
            merged = prev_s;
        } else {
            after_s = blk->next_addr;
            blk->flags &= 0xFDu;
            if (blk->size_paras == 0xFFFFu) {
                seg007_heap_lru_remove(blk_seg);
            }
            merged = prev_s;
        }
    } else if (next_s != 0 && (seg007_hal_pool_block(next_s)->flags & 0x01u) != 0) {
        struct Seg007PoolBlock *nb = seg007_hal_pool_block(next_s);
        after_s = nb->next_addr;
        nb->flags &= 0xFDu;
        if (nb->size_paras == 0xFFFFu) {
            seg007_heap_lru_remove(next_s);
        }
        merged = blk_seg;
    } else {
        after_s = next_s;
    }

    seg007_hal_pool_block(merged)->next_addr = after_s;
    if (after_s != 0) {
        seg007_hal_pool_block(after_s)->prev_addr = merged;
    } else {
        seg007_heap_top_block = merged;
        after_s = (uint16_t)(seg007_heap_pool_start + seg007_heap_pool_size);
    }

    if (out_merged_seg != 0) {
        *out_merged_seg = merged;
    }
    return (uint16_t)(after_s - merged - 1u);
}

/* 0x16D6E..0x16E18:
 * Restore a block temporarily merged during an eviction scan back into the
 * address chain, splitting off any trailing unallocated gap as a free block. */
void seg007_heap_restore_evicted_block(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t end_seg;
    uint16_t next_s;

    blk->flags &= 0xFEu; /* clear free bit */
    if ((blk->flags & 0x02u) == 0) {
        uint16_t anc = blk_seg;
        do {
            anc = seg007_hal_pool_block(anc)->prev_addr;
        } while ((seg007_hal_pool_block(anc)->flags & 0x02u) == 0);

        {
            struct Seg007PoolBlock *ab = seg007_hal_pool_block(anc);
            uint16_t old_next = ab->next_addr;
            ab->next_addr = blk_seg;
            blk->prev_addr = anc;
            blk->next_addr = old_next;
            blk->flags |= 0x02u;
            if (old_next != 0) {
                seg007_hal_pool_block(old_next)->prev_addr = blk_seg;
            } else {
                seg007_heap_top_block = blk_seg;
            }
        }
    }

    end_seg = (uint16_t)(blk_seg + blk->size_paras + 1u);
    next_s = blk->next_addr;
    if (end_seg == next_s ||
        (uint16_t)(end_seg - seg007_heap_pool_start) == seg007_heap_pool_size) {
        return;
    }

    {
        struct Seg007PoolBlock *gap = seg007_hal_pool_block(end_seg);
        gap->next_addr = next_s;
        gap->prev_addr = blk_seg;
        gap->flags = 0x03u;
        if (gap->size_paras == 0xFFFFu) {
            seg007_heap_free_list_insert(end_seg);
        }
        blk->next_addr = end_seg;
        if (next_s != 0) {
            seg007_hal_pool_block(next_s)->prev_addr = end_seg;
        } else {
            seg007_heap_top_block = next_s;
        }
    }
}

/* 0x16E19..0x16E5F:
 * Heuristic deciding whether to allocate from the high end (1) or low end (0)
 * of free block `blk_seg`, placing the new block next to the higher-priority
 * neighbor to minimize fragmentation. */
int16_t seg007_heap_prefer_high_split(uint16_t blk_seg) {
    struct Seg007PoolBlock *blk = seg007_hal_pool_block(blk_seg);
    uint16_t next_s = blk->next_addr;
    uint16_t prev_s = blk->prev_addr;

    if (next_s == 0) {
        return 0;
    }
    if (prev_s == 0) {
        return 1;
    }
    if (next_s == seg007_heap_lru_head) {
        return 0;
    }
    if (prev_s == seg007_heap_lru_head) {
        return 1;
    }
    if (next_s == seg007_heap_lru_tail) {
        return 1;
    }
    if (prev_s == seg007_heap_lru_tail) {
        return 0;
    }
    return (seg007_hal_pool_block(prev_s)->prio_or_lock <
            seg007_hal_pool_block(next_s)->prio_or_lock)
               ? 1
               : 0;
}

/* =========================================================================
 * INLINE HELPER FROM seg007_overlay_table (0x16EA0)
 * ========================================================================= */

void seg007_overlay_table_thunk_16ea0(uint16_t *out_ax, uint16_t *out_bx, uint16_t *out_dx) {
    *out_ax = 0x5DD8u;
    *out_bx = 0xFFFFu;
    *out_dx = seg007_hal_get_cs();
}

/* =========================================================================
 * ROUTINE 2: crt_overlay_manager.casm (0x175D0 .. 0x17A5E)
 * ========================================================================= */

/* 0x175D0..0x176C8:
 * Entry point (bx == 1) for RTVM virtual-memory budget configuration: reads
 * RTVMEXP, RTVMEXT, and RTVMCONV overrides, clamps EMS/XMS/conventional
 * budgets against `avail_total`, and updates `sizes`. */
uint16_t seg007_configure_memory_budgets(uint16_t psp_seg, uint16_t avail_total,
                                         struct Seg007RtvmBudgetConfig *cfg,
                                         struct Seg007MemorySizes *sizes) {
    uint16_t ems_pages;
    uint16_t xms_pages;
    uint16_t conv_max;
    uint16_t conv_min;
    uint16_t conv_mask;
    uint16_t rem = avail_total;

    seg007_saved_psp_seg = psp_seg;
    seg007_active_budget_cfg = cfg;

    seg007_apply_env_budget(seg007_str_rtvmexp, 0x0008u, 0x0002u, 0u);
    seg007_apply_env_budget(seg007_str_rtvmext, 0x000Cu, 0x0008u, 0u);
    seg007_apply_env_budget(seg007_str_rtvmconv, 0u, 0x1220u, 0xFFFFu);

    /* Clamp EMS budget (16KB pages = KB >> 4). */
    ems_pages = seg007_clamp_budget_range((uint16_t)(sizes->ems_size >> 4),
                                          cfg->ems_max_limit, cfg->ems_min_limit,
                                          (uint16_t)(cfg->pct_flags & 0x0003u));
    sizes->ems_size = (uint16_t)(ems_pages << 4);

    /* Clamp XMS budget (uses xms_alt_size when EMS == 0). */
    {
        uint16_t xms_in = (sizes->ems_size == 0) ? sizes->xms_alt_size : sizes->xms_size;
        xms_pages = seg007_clamp_budget_range((uint16_t)(xms_in >> 4),
                                              cfg->xms_max_limit, cfg->xms_min_limit,
                                              (uint16_t)(cfg->pct_flags & 0x000Cu));
        sizes->xms_size = (uint16_t)(xms_pages << 4);
    }

    /* Clamp conventional budget using the (EMS, XMS) presence bucket. */
    if (sizes->ems_size != 0) {
        conv_max = cfg->conv_max_both;
        conv_min = cfg->conv_min_both;
        conv_mask = (uint16_t)(cfg->pct_flags & 0x0030u);
    } else if (sizes->xms_size != 0) {
        conv_max = cfg->conv_max_xms;
        conv_min = cfg->conv_min_xms;
        conv_mask = (uint16_t)(cfg->pct_flags & 0x1800u);
    } else {
        conv_max = cfg->conv_max_none;
        conv_min = cfg->conv_min_none;
        conv_mask = (uint16_t)(cfg->pct_flags & 0x0300u);
    }
    sizes->conv_size = seg007_clamp_budget_range(sizes->conv_size, conv_max, conv_min, conv_mask);

    /* Cap EMS + XMS combined total to `avail_total`. */
    if (sizes->ems_size >= rem) {
        sizes->ems_size = rem;
        sizes->xms_size = 0;
    }
    rem = (uint16_t)(rem - sizes->ems_size);
    if (sizes->xms_size >= rem) {
        sizes->xms_size = rem;
    }
    return 1u;
}

/* 0x1780A..0x17881:
 * Parse an RTOV* environment override and compute the clamped cache size from
 * available memory `avail` and embedded 2-bit-mode table `io_table_ptr`. */
static uint16_t seg007_eval_overlay_env_limit(const uint8_t *env_name, uint16_t avail,
                                              uint8_t mode_nibble,
                                              const uint16_t **io_table_ptr) {
    uint16_t v1 = 0;
    uint16_t v2 = 0;
    uint16_t max_lim;
    uint16_t reserve;
    int16_t allowed;

    seg007_parsed_env_flags = seg007_parse_command_line_args(
        env_name, seg007_saved_psp_seg, 0u, &v1, &v2);
    seg007_parsed_env_val1 = v1;
    seg007_parsed_env_val2 = v2;

    if (avail == 0) {
        /* Still advance the default-table cursor past both fields. */
        crt_overlay_manager_value_decode(0u, (uint8_t)(mode_nibble & 0x03u), io_table_ptr);
        crt_overlay_manager_value_decode(0u, (uint8_t)((mode_nibble >> 2) & 0x03u), io_table_ptr);
        return 0;
    }

    max_lim = crt_overlay_manager_value_decode(avail, (uint8_t)(mode_nibble & 0x03u), io_table_ptr);
    reserve = crt_overlay_manager_value_decode(avail, (uint8_t)((mode_nibble >> 2) & 0x03u), io_table_ptr);

    allowed = (int16_t)(avail - reserve);
    if (allowed < 0) {
        allowed = 0;
    }
    if ((uint16_t)allowed > avail) {
        allowed = (int16_t)avail;
    }
    if ((uint16_t)allowed > max_lim) {
        allowed = (int16_t)max_lim;
    }
    return (uint16_t)allowed;
}

/* 0x176E6..0x177E6:
 * Entry point (bx != 1) for RTOV overlay-cache budget configuration. Selects
 * between EMS ('E'), conventional ('C'), or disabled ('N'), updating `sizes`. */
uint16_t seg007_configure_overlay_budgets(uint16_t psp_seg, uint16_t min_required_kb,
                                          uint16_t total_ovl_kb, const uint16_t *default_table,
                                          struct Seg007MemorySizes *sizes) {
    const uint16_t *tbl_ptr = default_table;
    uint16_t mode_word;
    uint16_t ems_half;
    uint16_t xms_half;
    uint16_t conv_half;
    uint16_t min_half = (uint16_t)(min_required_kb >> 1);
    uint16_t conv_reserve = (uint16_t)(min_half << 1);
    uint16_t rem = total_ovl_kb;

    seg007_saved_psp_seg = psp_seg;
    seg007_ovl_mem_source = 'N';
    seg007_ovl_best_cache_kb = 0;

    mode_word = *tbl_ptr++;

    /* EMS cache budget (quantized to multiples of 8 half-KB = 16KB pages). */
    ems_half = (uint16_t)(seg007_eval_overlay_env_limit(
                              seg007_str_rtovexp, (uint16_t)(sizes->ems_size >> 1),
                              (uint8_t)(mode_word & 0x0Fu), &tbl_ptr) & 0xFFF8u);
    if (ems_half >= min_half) {
        seg007_ovl_mem_source = 'E';
    }
    seg007_ovl_best_cache_kb = ems_half;
    sizes->ems_size = (uint16_t)(ems_half << 1);

    /* XMS cache budget. */
    {
        uint16_t xms_in = (sizes->ems_size == 0) ? sizes->xms_alt_size : sizes->xms_size;
        mode_word >>= 4;
        xms_half = seg007_eval_overlay_env_limit(
            seg007_str_rtovext, (uint16_t)(xms_in >> 1),
            (uint8_t)(mode_word & 0x0Fu), &tbl_ptr);
        sizes->xms_size = (uint16_t)(xms_half << 1);
    }

    /* Skip unused mode nibble if both EMS and XMS are zero. */
    if ((sizes->ems_size | sizes->xms_size) == 0) {
        mode_word >>= 4;
        seg007_eval_overlay_env_limit(seg007_str_rtovconv, 0u,
                                      (uint8_t)(mode_word & 0x0Fu), &tbl_ptr);
    }

    /* Conventional cache budget (in 128-byte units -> >> 7). */
    mode_word >>= 4;
    conv_half = seg007_eval_overlay_env_limit(
        seg007_str_rtovconv, (uint16_t)(sizes->conv_size >> 7),
        (uint8_t)(mode_word & 0x0Fu), &tbl_ptr);
    if (conv_half > seg007_ovl_best_cache_kb) {
        seg007_ovl_best_cache_kb = conv_half;
        if (conv_half >= min_half) {
            seg007_ovl_mem_source = 'C';
        }
    }
    sizes->conv_size = (uint16_t)(conv_half << 7);

    if (seg007_ovl_mem_source == 'N') {
        sizes->conv_size = 0;
        sizes->xms_size = 0;
        sizes->ems_size = 0;
    } else {
        if (seg007_ovl_mem_source == 'C') {
            rem = (uint16_t)(rem - conv_reserve);
        } else {
            conv_reserve = 0;
        }
        if (sizes->ems_size > rem) {
            sizes->ems_size = (uint16_t)((uint16_t)(rem + 15u) & 0xFFF0u);
            rem = sizes->ems_size;
        }
        rem = (uint16_t)(rem - sizes->ems_size);
        if (sizes->xms_size > rem) {
            sizes->xms_size = rem;
        }
        rem = (uint16_t)((uint16_t)(rem - sizes->xms_size) + conv_reserve);
        if (rem < 0x0280u) {
            uint16_t cap_paras = (uint16_t)(rem << 6);
            if (sizes->conv_size > cap_paras) {
                sizes->conv_size = cap_paras;
            }
        }
    }

    return (uint16_t)(seg007_ovl_best_cache_kb << 1);
}

/* 0x17882 (crt_overlay_manager_value_decode):
 * Decode a single memory limit from either the parsed environment variable
 * override (`seg007_parsed_env_flags` bit0) or the embedded default table. */
uint16_t crt_overlay_manager_value_decode(uint16_t avail, uint8_t mode,
                                          const uint16_t **io_table_ptr) {
    uint16_t result;
    uint8_t m = (uint8_t)(mode & 0x03u);

    if ((seg007_parsed_env_flags & 0x01u) != 0) {
        /* Advance table cursor even when overridden by env var. */
        if (m == 1u || m == 2u) {
            (*io_table_ptr) += 1;
        } else if (m == 3u) {
            (*io_table_ptr) += 2;
        }

        {
            uint16_t val = seg007_parsed_env_val1;
            if ((seg007_parsed_env_flags & 0x02u) != 0) {
                result = (val >= 100u) ? avail : (uint16_t)(((uint32_t)val * (uint32_t)avail) / 100u);
            } else {
                uint32_t scaled = ((uint32_t)val) << 6;
                uint16_t hi = (uint16_t)(scaled >> 16);
                result = (hi >= 0x0080u) ? 0xFFFFu : (uint16_t)(scaled / 0x0080u);
            }
        }
    } else if (m == 0u) {
        result = 0;
    } else if (m == 1u) {
        uint16_t pct = *(*io_table_ptr)++;
        result = (pct >= 100u) ? avail : (uint16_t)(((uint32_t)pct * (uint32_t)avail) / 100u);
    } else if (m == 2u) {
        uint16_t raw = *(*io_table_ptr)++;
        result = (uint16_t)(raw / 0x0080u);
    } else {
        uint16_t lo = *(*io_table_ptr)++;
        uint16_t hi = *(*io_table_ptr)++;
        result = (hi >= 0x0080u)
                     ? 0xFFFFu
                     : (uint16_t)(casm_make32(hi, lo) / 0x0080u);
    }

    seg007_parsed_env_val1 = seg007_parsed_env_val2;
    seg007_parsed_env_flags >>= 2;
    return result;
}

/* 0x1790A..0x17A10:
 * Parse an RTVM* environment variable and patch min/max fields & percentage
 * mode bits inside `seg007_active_budget_cfg`. */
void seg007_apply_env_budget(const uint8_t *env_name, uint16_t field_offset,
                             uint16_t flag_mask, uint16_t is_conv) {
    struct Seg007RtvmBudgetConfig *cfg = seg007_active_budget_cfg;
    uint16_t v1 = 0;
    uint16_t v2 = 0;
    uint8_t flags;

    seg007_apply_is_conv = is_conv;
    flags = seg007_parse_command_line_args(env_name, seg007_saved_psp_seg, 1u, &v1, &v2);
    seg007_parsed_env_flags = flags;
    seg007_parsed_env_val1 = v1;
    seg007_parsed_env_val2 = v2;

    if ((flags & 0x01u) != 0) {
        uint16_t val = v1;
        cfg->pct_flags &= (uint16_t)(~flag_mask);
        if (is_conv != 0) {
            if ((flags & 0x02u) != 0) {
                cfg->pct_flags |= flag_mask;
            } else {
                val = (val >= 0x0400u) ? 0xFFFFu : (uint16_t)(val << 6);
            }
            cfg->conv_max_both = val;
            cfg->conv_max_none = val;
            cfg->conv_max_xms = val;
        } else {
            if ((flags & 0x02u) != 0) {
                cfg->pct_flags |= flag_mask;
            } else {
                val >>= 4;
            }
            if (field_offset == 0x0008u) {
                cfg->ems_max_limit = val;
            } else {
                cfg->xms_max_limit = val;
            }
        }
    }

    if ((flags & 0x04u) != 0) {
        uint16_t min_mask = (uint16_t)(flag_mask >> 1);
        uint16_t val = v2;
        cfg->pct_flags &= (uint16_t)(~min_mask);
        if (is_conv != 0) {
            if ((flags & 0x08u) != 0) {
                cfg->pct_flags |= min_mask;
            } else {
                val = (val >= 0x0400u) ? 0xFFFFu : (uint16_t)(val << 6);
            }
            cfg->conv_min_both = val;
            cfg->conv_min_none = val;
            cfg->conv_min_xms = val;
        } else {
            if ((flags & 0x08u) != 0) {
                cfg->pct_flags |= min_mask;
            } else {
                val = (uint16_t)((uint16_t)(val + 15u) >> 4);
            }
            if (field_offset == 0x0008u) {
                cfg->ems_min_limit = val;
            } else {
                cfg->xms_min_limit = val;
            }
        }
    }
}

/* 0x17A13..0x17A5E:
 * Clamp `avail` using optional percentage-scaled `max_val` and `min_val` reserve. */
uint16_t seg007_clamp_budget_range(uint16_t avail, uint16_t max_val,
                                   uint16_t min_val, uint16_t pct_mask) {
    uint16_t eff_max = max_val;
    uint16_t eff_min = min_val;
    uint16_t res = avail;

    if ((pct_mask & 0x122Au) != 0) {
        eff_max = (uint16_t)(((uint32_t)avail * (uint32_t)(eff_max & 0x00FFu) + 50u) / 100u);
    }
    if ((pct_mask & 0x0915u) != 0) {
        eff_min = (uint16_t)(((uint32_t)avail * (uint32_t)(eff_min & 0x00FFu) + 50u) / 100u);
    }

    if (eff_min >= avail) {
        return 0;
    }
    {
        uint16_t upper = (uint16_t)(avail - eff_min);
        if (res > upper) {
            res = upper;
        }
        if (res > eff_max) {
            res = eff_max;
        }
    }
    return res;
}

/* =========================================================================
 * INLINE DATA BLOCK 3 + ROUTINE 3:
 * seg007_cmd_line_preamble (0x17A5F) + parse_command_line_args (0x17A64..0x17E82)
 * ========================================================================= */

/* 0x17A5F..0x17ADC (full entry including 5-byte register-save preamble):
 * Look up `var_name` in the DOS environment and parse `[num1[%]][,num2[%]]`.
 * Returns bitflags: bit0=val1 present, bit1=val1 %, bit2=val2 present, bit3=val2 %. */
uint8_t seg007_parse_command_line_args(const uint8_t *var_name, uint16_t psp_seg,
                                       uint8_t is_vm_err, uint16_t *out_val1,
                                       uint16_t *out_val2) {
    const uint8_t *cursor;
    int16_t has_pct = 0;

    seg007_opt_parse_flags = 0;

    if (!seg007_search_environment_variable(psp_seg, var_name, seg007_env_value_buf)) {
        if (out_val1 != 0) {
            *out_val1 = seg007_opt_parse_val1;
        }
        if (out_val2 != 0) {
            *out_val2 = seg007_opt_parse_val2;
        }
        return seg007_opt_parse_flags;
    }

    cursor = seg007_env_value_buf;
    seg007_skip_spaces(&cursor);

    if (*cursor != ',') {
        seg007_opt_parse_flags |= 0x01u;
        seg007_opt_parse_val1 = seg007_parse_decimal_uint16(&cursor, &has_pct);
        if (has_pct) {
            seg007_opt_parse_flags |= 0x02u;
        }
    }

    seg007_skip_spaces(&cursor);
    if (*cursor == ',') {
        ++cursor;
        seg007_opt_parse_flags |= 0x04u;
        seg007_opt_parse_val2 = seg007_parse_decimal_uint16(&cursor, &has_pct);
        if (has_pct) {
            seg007_opt_parse_flags |= 0x08u;
        }
        seg007_skip_spaces(&cursor);
        if (*cursor != 0) {
            uint16_t bad_idx = (uint16_t)(cursor - seg007_env_value_buf);
            seg007_report_env_syntax_error(var_name, &seg007_env_value_buf[bad_idx + 1u], is_vm_err);
        }
    } else if (*cursor != 0) {
        uint16_t bad_idx = (uint16_t)(cursor - seg007_env_value_buf);
        seg007_report_env_syntax_error(var_name, &seg007_env_value_buf[bad_idx + 1u], is_vm_err);
    }

    if (out_val1 != 0) {
        *out_val1 = seg007_opt_parse_val1;
    }
    if (out_val2 != 0) {
        *out_val2 = seg007_opt_parse_val2;
    }
    return seg007_opt_parse_flags;
}

/* 0x17A64 (parse_command_line_args_body — exact prototype in overlay_stubs.h):
 * Invokes the environment option parser using the active register-context slots. */
int16_t parse_command_line_args_body(void) {
    uint16_t v1 = 0;
    uint16_t v2 = 0;
    uint8_t flags = seg007_parse_command_line_args(
        seg007_ctx_env_name, seg007_ctx_psp_seg, seg007_ctx_is_vm_err, &v1, &v2);
    return (int16_t)flags;
}

/* 0x17ADD..0x17B16:
 * Report an environment-variable syntax error (`eov0010:` or `evm0019:`) and
 * transfer control to the installed fatal error handler. */
void seg007_report_env_syntax_error(const uint8_t *var_name, uint8_t *bad_char_ptr,
                                    uint8_t is_vm_err) {
    seg007_copy_str_bounded(seg007_bad_env_name_buf, var_name, 16u);
    *bad_char_ptr = 0;

    seg007_env_err_vec[0] = (is_vm_err != 0) ? seg007_err_evm0019 : seg007_err_eov0010;
    seg007_env_err_vec[1] = seg007_err_env_pre;
    seg007_env_err_vec[2] = seg007_bad_env_name_buf;
    seg007_env_err_vec[3] = seg007_err_env_eq;
    seg007_env_err_vec[4] = seg007_env_value_buf;
    seg007_env_err_vec[5] = seg007_err_env_post;
    seg007_env_err_vec[6] = 0;

    if (seg007_fatal_handler != 0) {
        seg007_fatal_handler(seg007_env_err_vec, 0x0514u, 0x0004u);
    } else {
        seg007_fatal_error_print_and_exit(seg007_env_err_vec, 0x0514u, 0x0004u);
    }
}

/* 0x17BBD..0x17BF3:
 * Skip leading spaces, parse an unsigned 16-bit decimal integer (saturating to
 * 0xFFFF on overflow), and consume optional trailing `'%'` suffix. */
uint16_t seg007_parse_decimal_uint16(const uint8_t **io_cursor, int16_t *out_has_percent) {
    const uint8_t *p;
    uint16_t acc = 0;

    seg007_skip_spaces(io_cursor);
    p = *io_cursor;

    while (*p >= '0' && *p <= '9') {
        uint32_t next = (uint32_t)acc * 10u;
        if (next > 0xFFFFu) {
            acc = 0xFFFFu;
        } else {
            acc = (uint16_t)((uint16_t)next + (uint16_t)(*p - '0'));
        }
        ++p;
    }

    if (*p == '%') {
        ++p;
        *out_has_percent = 1;
    } else {
        *out_has_percent = 0;
    }
    *io_cursor = p;
    return acc;
}

/* 0x17BF4..0x17BFC:
 * Advance `*io_cursor` past ASCII space (`0x20`) characters. */
void seg007_skip_spaces(const uint8_t **io_cursor) {
    const uint8_t *p = *io_cursor;
    while (*p == ' ') {
        ++p;
    }
    *io_cursor = p;
}

/* 0x17BFD..0x17C10:
 * Copy up to `max_len` bytes from `src` to `dst`, always NUL-terminating. */
void seg007_copy_str_bounded(uint8_t *dst, const uint8_t *src, uint16_t max_len) {
    uint16_t i;
    for (i = 0; i < max_len; ++i) {
        uint8_t ch = src[i];
        dst[i] = ch;
        if (ch == 0) {
            return;
        }
    }
    dst[max_len] = 0;
}

/* 0x17C15..0x17C25:
 * Swap the installed fatal error handler, returning the previous handler. */
Seg007FatalHandler seg007_swap_fatal_error_handler(Seg007FatalHandler new_handler) {
    Seg007FatalHandler prev = seg007_fatal_handler;
    seg007_fatal_handler = new_handler;
    return prev;
}

/* 0x17C30..0x17C82:
 * Default fatal error reporter: redirects stdout to stderr, prints "Fatal Error "
 * followed by all strings in `msg_vec`, prompts for a keypress if in graphics
 * mode, and terminates via DOS INT 21h AX=4C01h. */
void seg007_fatal_error_print_and_exit(const uint8_t **msg_vec, uint16_t err_code,
                                       uint16_t err_flags) {
    uint16_t idx = 0;
    uint8_t vmode;

    (void)err_code;
    (void)err_flags;

    seg007_hal_dos_dup2(2u, 1u);
    seg007_hal_dos_print_str(seg007_str_fatal_hdr);

    while (msg_vec != 0 && msg_vec[idx] != 0) {
        const uint8_t *s = msg_vec[idx];
        while (*s != 0) {
            seg007_hal_dos_putchar(*s++);
        }
        ++idx;
    }

    vmode = seg007_hal_bios_get_video_mode();
    if (vmode > 3u && vmode != 7u) {
        seg007_hal_dos_print_str(seg007_str_press_key);
        seg007_hal_dos_getch_noecho();
    }
    seg007_hal_dos_exit(1u);
}

/* 0x17C83..0x17CAA:
 * Normal-exit cleanup: dispatch hooks with bit0 (`0x01`), restore PSP terminate
 * vector (`PSP:0x000A`), and clear hook-installed flag. */
void seg007_atexit_run_normal(void) {
    seg007_atexit_dispatch(0x01u);
    casm_cli();
    seg007_hal_psp_set_terminate_vec(seg007_atexit_psp_seg,
                                     seg007_saved_psp_term_seg,
                                     seg007_saved_psp_term_off);
    seg007_psp_hook_installed = 0;
    casm_sti();
}

/* 0x17CAB..0x17CCF:
 * Save the original PSP terminate vector (`PSP:0x000A..0x000D`) on first call. */
void seg007_atexit_init_psp_hook(uint16_t psp_seg) {
    seg007_atexit_psp_seg = psp_seg;
    if ((seg007_saved_psp_term_off | seg007_saved_psp_term_seg) == 0) {
        casm_cli();
        seg007_hal_psp_get_terminate_vec(psp_seg,
                                         &seg007_saved_psp_term_seg,
                                         &seg007_saved_psp_term_off);
        casm_sti();
    }
}

/* 0x17CD0..0x17D27:
 * Register an exit callback `(fn, mask)` into the 12-entry hook table.
 * Installs the PSP terminate trampoline if `mask & 0x02` is set; aborts with
 * `ege0001` if the table is full. */
void seg007_atexit_register(Seg007ExitCallback fn, uint8_t mask) {
    uint16_t slot = 0;

    while (slot < 12u && seg007_exit_hooks[slot].fn != 0) {
        ++slot;
    }

    if ((seg007_psp_hook_installed & 0x00FFu) == 0 && (mask & 0x02u) != 0) {
        seg007_psp_hook_installed = 0x00FFu;
        casm_cli();
        seg007_hal_psp_set_terminate_vec(seg007_atexit_psp_seg, seg007_hal_get_cs(), 0x07E3u);
        casm_sti();
    }

    if (slot >= 12u) {
        seg007_report_internal_error();
        return;
    }

    seg007_exit_hooks[slot].fn = fn;
    seg007_exit_hooks[slot].mask = mask;
}

/* 0x17D74..0x17D9E:
 * Report `ege0001: Internal error in .RTLink(R)/Plus run-time code.`. */
void seg007_report_internal_error(void) {
    seg007_internal_err_vec[0] = seg007_err_ege0001;
    seg007_internal_err_vec[1] = seg007_err_internal;
    seg007_internal_err_vec[2] = 0;

    if (seg007_fatal_handler != 0) {
        seg007_fatal_handler(seg007_internal_err_vec, 0x0601u, 0u);
    } else {
        seg007_fatal_error_print_and_exit(seg007_internal_err_vec, 0x0601u, 0u);
    }
}

/* 0x17DA5..0x17DDE:
 * Abort-exit (mask=0x04), generic-mask, and PSP-terminate (mask=0x02) dispatchers. */
void seg007_atexit_run_abort(void) {
    seg007_atexit_dispatch(0x04u);
}

void seg007_atexit_run_mask(uint8_t mask) {
    seg007_atexit_dispatch(mask);
}

void seg007_atexit_psp_terminate_trampoline(void) {
    seg007_atexit_dispatch(0x02u);
    casm_cli();
    seg007_hal_psp_set_terminate_vec(seg007_atexit_psp_seg,
                                     seg007_saved_psp_term_seg,
                                     seg007_saved_psp_term_off);
    seg007_psp_hook_installed = 0;
    casm_sti();
    seg007_hal_chain_psp_terminate(seg007_saved_psp_term_seg, seg007_saved_psp_term_off);
}

/* 0x17DDF..0x17DFF:
 * Invoke all registered exit callbacks whose mask intersects `trigger_mask`. */
void seg007_atexit_dispatch(uint8_t trigger_mask) {
    uint16_t i;
    for (i = 0; i < 12u && seg007_exit_hooks[i].fn != 0; ++i) {
        if ((seg007_exit_hooks[i].mask & trigger_mask) != 0) {
            seg007_exit_hooks[i].fn();
        }
    }
}

/* 0x17E00..0x17E0C:
 * Default far callback thunks returning -1 (AX), -1 (CX), or 0 (DX:AX). */
uint16_t seg007_default_ret_ffff_ax(void) {
    return 0xFFFFu;
}

uint16_t seg007_default_ret_ffff_cx(void) {
    return 0xFFFFu;
}

uint32_t seg007_default_ret_zero(void) {
    return 0u;
}

/* =========================================================================
 * ROUTINE 4: search_environment_variable.casm (0x17E83 .. 0x18024)
 * ========================================================================= */

/* 0x17E7D..0x17ED8:
 * Search the DOS PSP environment block for `name=VALUE`. If found, copy VALUE
 * into `out_buf` and return 1; otherwise return 0. */
int16_t seg007_search_environment_variable(uint16_t psp_seg, const uint8_t *name,
                                           uint8_t *out_buf) {
    uint16_t env_seg = seg007_hal_psp_get_env_seg(psp_seg);
    const uint8_t *env;
    uint16_t pos = 0;

    if (env_seg == 0) {
        return 0;
    }
    env = seg007_hal_env_block_ptr(env_seg);
    if (env == 0) {
        return 0;
    }

    while (env[pos] != 0) {
        uint16_t k = 0;
        while (name[k] != 0 && env[pos] == name[k]) {
            ++pos;
            ++k;
        }
        if (name[k] == 0 && env[pos] == '=') {
            uint16_t dst_i = 0;
            ++pos;
            for (;;) {
                uint8_t ch = env[pos++];
                out_buf[dst_i++] = ch;
                if (ch == 0) {
                    return 1;
                }
            }
        }
        /* Skip to the NUL terminator of this environment entry. */
        while (env[pos] != 0) {
            ++pos;
        }
        ++pos;
    }
    return 0;
}

/* 0x17E83 (search_environment_variable_body — exact prototype in overlay_stubs.h):
 * Invokes environment search using the active register-context slots. */
int16_t search_environment_variable_body(void) {
    return seg007_search_environment_variable(
        seg007_ctx_psp_seg, seg007_ctx_env_name, seg007_ctx_env_out_buf);
}

/* 0x17F35..0x17F42: Directive 'C' — try opening `filename` in current directory. */
static int16_t seg007_search_current_dir(const uint8_t *filename, uint8_t open_mode,
                                         uint8_t *out_path, uint16_t *out_handle) {
    uint8_t dir_buf[80];
    seg007_get_current_dir_path(0u, dir_buf);
    return seg007_hal_try_open_file_in_dir(dir_buf, filename, open_mode, out_path, out_handle);
}

/* 0x17F43..0x17FA2:
 * Directive 'E[ENVVAR]' — look up semicolon-delimited directory list in the
 * named environment variable and try opening `filename` in each directory. */
static int16_t seg007_search_env_path_list(uint16_t psp_seg, const uint8_t *var_spec,
                                           const uint8_t *filename, uint8_t open_mode,
                                           uint8_t *out_path, uint16_t *out_handle) {
    uint8_t env_name[64];
    uint8_t env_val[256];
    uint16_t n = 0;
    uint16_t pos = 0;

    while (n < 63u && var_spec[n] != 0 && var_spec[n] != ',') {
        env_name[n] = var_spec[n];
        ++n;
    }
    env_name[n] = 0;

    if (!seg007_search_environment_variable(psp_seg, env_name, env_val)) {
        return 0;
    }

    for (;;) {
        uint8_t dir_buf[128];
        uint16_t len = 0;
        uint8_t last_ch = 0;
        uint8_t sep;

        while (len < 125u) {
            uint8_t ch = env_val[pos++];
            if (ch == 0 || ch == ';') {
                sep = ch;
                goto try_dir;
            }
            dir_buf[len++] = ch;
            last_ch = ch;
        }
        sep = 0;

    try_dir:
        if (len != 0) {
            if (last_ch != '\\' && last_ch != ':') {
                dir_buf[len++] = '\\';
            }
            dir_buf[len] = 0;
            if (seg007_hal_try_open_file_in_dir(dir_buf, filename, open_mode, out_path, out_handle)) {
                return 1;
            }
        }
        if (sep == 0) {
            return 0;
        }
    }
}

/* 0x17FA3..0x17FD4:
 * Directive 'P' — try opening `filename` in the executable's own directory
 * (requires DOS >= 3.0). */
static int16_t seg007_search_program_dir(uint16_t psp_seg, const uint8_t *filename,
                                         uint8_t open_mode, uint8_t *out_path,
                                         uint16_t *out_handle) {
    uint8_t prog_path[128];
    uint8_t dir_buf[128];
    uint16_t dir_len = 0;
    uint16_t i;

    if (!check_dos_version(psp_seg)) {
        return 0;
    }
    if (!seg007_get_program_path(psp_seg, prog_path, &dir_len) || dir_len == 0xFFFFu) {
        return 0;
    }
    if (dir_len > 127u) {
        dir_len = 127u;
    }
    for (i = 0; i < dir_len; ++i) {
        dir_buf[i] = prog_path[i];
    }
    dir_buf[dir_len] = 0;
    return seg007_hal_try_open_file_in_dir(dir_buf, filename, open_mode, out_path, out_handle);
}

/* 0x17FD5..0x17FE0:
 * Directive 'A' — repeatedly prompt the user for a directory until the file
 * opens or the user cancels. */
static int16_t seg007_search_prompt_user(const uint8_t *filename, uint8_t open_mode,
                                         uint8_t *out_path, uint16_t *out_handle) {
    uint8_t dir_buf[128];
    while (seg007_hal_prompt_file_path(filename, dir_buf)) {
        seg007_file_search_prompted = 1u;
        if (seg007_hal_try_open_file_in_dir(dir_buf, filename, open_mode, out_path, out_handle)) {
            return 1;
        }
    }
    return 0;
}

/* 0x17ED9..0x17F34:
 * Execute comma-separated file-search directives (`'C'`, `'E[var]'`, `'P'`,
 * `'A'`) in order until `filename` is successfully opened. */
int16_t seg007_search_file_on_path(uint16_t psp_seg, const uint8_t *directives,
                                   const uint8_t *filename, uint8_t open_mode,
                                   uint8_t *out_path, uint16_t *out_handle) {
    const uint8_t *p = directives;

    seg007_file_search_prompted = 0;

    while (*p != 0) {
        uint8_t cmd = *p++;
        int16_t found = 0;

        if (cmd == 'C') {
            found = seg007_search_current_dir(filename, open_mode, out_path, out_handle);
        } else if (cmd == 'E') {
            found = seg007_search_env_path_list(psp_seg, p, filename, open_mode, out_path, out_handle);
        } else if (cmd == 'P') {
            found = seg007_search_program_dir(psp_seg, filename, open_mode, out_path, out_handle);
        } else if (cmd == 'A') {
            found = seg007_search_prompt_user(filename, open_mode, out_path, out_handle);
        } else {
            continue;
        }

        if (found) {
            return 1;
        }

        /* Advance past the current directive up to the next comma or NUL. */
        while (*p != 0 && *p != ',') {
            ++p;
        }
        if (*p == ',') {
            ++p;
        }
    }
    return 0;
}

/* 0x17FE1..0x1801E:
 * Format `"X:\\cwd\\"` for `drive` (0 = current drive via INT 21h AH=19h)
 * into `dst_buf` using INT 21h AH=47h, guaranteeing a trailing backslash. */
void seg007_get_current_dir_path(uint8_t drive, uint8_t *dst_buf) {
    uint8_t drv = drive;
    uint16_t len;

    if (drv == 0) {
        drv = (uint8_t)(seg007_hal_dos_get_drive() + 1u);
    }
    dst_buf[0] = (uint8_t)(drv + 0x40u); /* 1 -> 'A', 2 -> 'B', ... */
    dst_buf[1] = ':';
    dst_buf[2] = '\\';
    seg007_hal_dos_get_cwd(drv, &dst_buf[3]);

    len = 3u;
    while (len < 67u && dst_buf[len] != 0) {
        ++len;
    }
    if (dst_buf[len - 1u] != '\\') {
        dst_buf[len++] = '\\';
    }
    dst_buf[len] = 0;
}

/* 0x1801F..0x18024 (register-save entry preceding check_dos_version):
 * Retrieve the full executable path and directory prefix length under DOS 3.0+. */
int16_t seg007_get_program_path(uint16_t psp_seg, uint8_t *out_path, uint16_t *out_dir_len) {
    if (!check_dos_version(psp_seg)) {
        return 0;
    }
    return seg007_hal_get_program_path_dos3(psp_seg, out_path, out_dir_len);
}

/* =========================================================================
 * ROUTINE 5: check_dos_version.casm (0x18025 .. 0x1803B)
 * ========================================================================= */

/* 0x18025 (check_dos_version):
 * Query DOS version via INT 21h AX=0x3000. Returns 1 (CF=0) if DOS major
 * version >= 3, or 0 (CF=1) if DOS < 3.0. */
int16_t check_dos_version(uint16_t input) {
    uint16_t saved_input = input;
    uint16_t dos_ver = seg007_hal_dos_get_version_exact();
    uint8_t major = (uint8_t)(dos_ver & 0xFFu);

    (void)saved_input;
    return (major >= 3u) ? 1 : 0;
}
