/* Resident segment 6 (CS=0x110D, image 0x1345D..0x15F49) —
 * .RTLink/Plus Virtual Memory Manager (VMM) core:
 *   - overlay_manager_core (0x1345D..0x13C72): relocation helper, stack-frame
 *     return-segment patching, page lookup, BP-chain scanning & vectoring,
 *     internal VM return stack, page pin/unpin, debugger notifications.
 *   - heap_alloc_block (0x13C73..0x15F49): EMS/XMS swap pool management,
 *     overlay eviction & loading, EXE paragraph I/O, call-site opcode
 *     disassembly/verification, EXEC suspend/resume, EMS/XMS driver probing
 *     and hardware page-map management.
 *
 * Portable C99 source; byte-verified CASM disassembly remains in
 * src/viceroy/seg006.casm, src/routines/overlay_manager_core.casm, and
 * src/routines/heap_alloc_block.casm. */

#include "portable_casm.h"
#include "overlay_stubs.h"

/* -------------------------------------------------------------------------
 * Typed VMM data structures (16-bit logical layouts lifted to portable C)
 * ------------------------------------------------------------------------- */

/* Per-overlay page descriptor (32 bytes / 2 paragraphs in the segment table). */
struct Seg006PageDesc {
    uint16_t flags;        /* +0x00: bit0=resident, bit1=EMS, bit2=XMS,
                            *        bit5=locked, bit6=has_vec_off, bit7=accessed,
                            *        bit9=ems_pref, bit10=xms_pref, bit11=swap_dirty,
                            *        bit13=high_prio, bit14=loaded_once,
                            *        bit15=stack_active */
    uint16_t loaded_seg;   /* +0x02: current resident segment (paragraphs) */
    uint16_t para_size;    /* +0x04: page size in paragraphs */
    uint16_t access_count; /* +0x06: access counter / priority */
    uint16_t reserved_08;  /* +0x08 */
    uint16_t reserved_0a;  /* +0x0A */
    uint16_t reserved_0c;  /* +0x0C */
    uint16_t page_num;     /* +0x0E: logical page number */
    uint16_t reserved_10;  /* +0x10 */
    uint16_t saved_seg;    /* +0x12: saved segment before swap-out */
    uint16_t reserved_14;  /* +0x14 */
    uint16_t reserved_16;  /* +0x16 */
    uint16_t backing_seg;  /* +0x18: conventional heap block segment */
    uint16_t reserved_1a;  /* +0x1A */
    uint16_t reserved_1c;  /* +0x1C */
    uint16_t reserved_1e;  /* +0x1E */
};

/* Per-overlay swap-slot descriptor (16 bytes in EMS/XMS swap table). */
struct Seg006SwapDesc {
    uint16_t start_offset; /* +0x00: starting paragraph offset within first 16KB page */
    uint16_t first_page;   /* +0x02: first 16KB logical page index */
    uint16_t para_count;   /* +0x04: stored payload size in paragraphs */
    uint16_t next_slot;    /* +0x06: next slot sharing a page (segment id, 0 if none) */
    uint16_t prev_slot;    /* +0x08: previous slot sharing a page (segment id, 0 if none) */
    uint16_t free_tail;    /* +0x0A: trailing free paragraphs after this slot */
    uint16_t lru_prev;     /* +0x0C: previous swap descriptor in LRU chain */
    uint16_t lru_next;     /* +0x0E: next swap descriptor in LRU chain */
};

/* Overlay image header (first 16 bytes of a loaded overlay page). */
struct Seg006OverlayImageHdr {
    uint16_t total_paras;  /* +0x00: total paragraphs including reloc & data */
    uint16_t code_paras;   /* +0x02: header + code paragraphs */
    uint16_t reserved_04;  /* +0x04 */
    uint16_t reloc_count;  /* +0x06: relocation entries count */
    uint16_t extra_relocs; /* +0x08: extra fixup count */
    uint16_t reserved_0a;  /* +0x0A */
    uint16_t reserved_0c;  /* +0x0C */
    uint16_t reserved_0e;  /* +0x0E */
};

/* Conventional memory pool block header (matches seg007 pool header layout). */
struct Seg006ConvBlockHdr {
    uint8_t flags;         /* +0x00: bit0=free, bit2=locked */
    uint8_t reserved_01;   /* +0x01 */
    uint16_t size_paras;   /* +0x02: allocated size in paragraphs */
    uint16_t owner_id;     /* +0x04: 1-based overlay page id */
    uint16_t lock_or_prio; /* +0x06: lock count or LRU priority */
    uint16_t next_block;   /* +0x08: next block segment in arena */
};

/* Conventional/UMB arena header. */
struct Seg006ArenaHdr {
    uint16_t next_arena;   /* +0x00 */
    uint16_t prev_arena;   /* +0x02 */
    uint16_t para_size;    /* +0x04 */
    uint8_t kind;          /* +0x06 */
    uint8_t reserved_07;   /* +0x07 */
};

/* VMM configuration header pointed to by CS:0x3999. */
struct Seg006VmConfigHdr {
    uint16_t base_load_seg;   /* +0x00: program load segment base */
    uint16_t min_conv_paras;  /* +0x02: minimum conventional pool paragraphs */
    uint16_t reserved_04[6];  /* +0x04..+0x0F */
    uint16_t hook_flags;      /* +0x10: bit7=no int67 hook, bit15/7=no int21 hook */
    uint16_t reserved_12[2];  /* +0x12..+0x15 */
    uint16_t exe_seg_span;    /* +0x16: resident EXE segment span */
    uint16_t page_count;      /* +0x18: number of overlay pages */
    uint16_t reserved_1a[6];  /* +0x1A..+0x25 */
    uint16_t open_flags;      /* +0x26: bit5=skip program-path EXE probe */
    uint16_t reserved_28[2];  /* +0x28..+0x2B */
    uint16_t extra_arenas_en; /* +0x2C: nonzero if extra DOS/UMB arenas enabled */
    uint16_t extra_min_paras; /* +0x2E: minimum paragraphs per extra arena */
};

/* Internal VM vectored return-stack entry (10 bytes). */
struct Seg006ReturnFrame {
    uint16_t ret_off;        /* +0x00: original return IP */
    uint16_t ret_seg;        /* +0x02: original return CS */
    uint16_t page_flags;     /* +0x04: page id | 0x4000 (evict) | 0x8000 (prev active) */
    uint16_t prev_stack_top; /* +0x06: previous CS:0x395C stack scan ceiling */
    uint16_t old_base_seg;   /* +0x08: page loaded_seg when frame was vectored */
};

/* EMS/XMS swap pool control header (stored at segment CS:0x39A1 or CS:0x39A5). */
struct Seg006SwapPool {
    uint8_t flags;           /* +0x00: bit0=EMS(1)/XMS(0), bit1=mid_dirty,
                              *        bit2=head_dirty, bit3=tail_dirty,
                              *        bit4=access_sweep_needed */
    uint8_t reserved_01;     /* +0x01 */
    uint16_t total_pages;    /* +0x02: total 16KB pages allocated */
    uint16_t reserved_04;    /* +0x04: initial pages / reserved */
    uint16_t free_pages;     /* +0x06: free 16KB pages currently available */
    uint16_t free_page_head; /* +0x08: head index in page_links[] free list */
    uint16_t max_mid_slack;  /* +0x0A: largest middle gap (paragraphs) */
    uint16_t max_mid_slot;   /* +0x0C: swap desc segment owning max_mid_slack */
    uint16_t max_head_slack; /* +0x0E: largest leading gap (paragraphs) */
    uint16_t max_head_slot;  /* +0x10: swap desc segment owning max_head_slack */
    uint16_t max_tail_slack; /* +0x12: largest trailing gap (paragraphs) */
    uint16_t max_tail_slot;  /* +0x14: swap desc segment owning max_tail_slack */
    uint16_t lru_tail;       /* +0x16: least-recently-used swap desc segment */
    uint16_t mru_head;       /* +0x18: most-recently-used swap desc segment */
    uint16_t cur_offset;     /* +0x1A: streaming cursor paragraph offset in page */
    uint16_t cur_page;       /* +0x1C: streaming cursor logical page index */
    uint16_t cur_remaining;  /* +0x1E: streaming cursor remaining paragraphs */
    uint16_t page_links[1];  /* +0x20: singly-linked 16KB page next-index table */
};

/* EMS 4.0 Move Memory Region parameter block (18 bytes at CS:0x46FD). */
struct Seg006EmsMoveParams {
    uint32_t byte_length;    /* +0x00 */
    uint8_t src_type;        /* +0x04: 0=conv, 1=EMS */
    uint16_t src_handle;     /* +0x05 */
    uint16_t src_offset;     /* +0x07 */
    uint16_t src_seg_or_pg;  /* +0x09 */
    uint8_t dst_type;        /* +0x0B: 0=conv, 1=EMS */
    uint16_t dst_handle;     /* +0x0C */
    uint16_t dst_offset;     /* +0x0E */
    uint16_t dst_seg_or_pg;  /* +0x10 */
};

/* XMS Move Extended Memory Block parameter block (16 bytes at CS:0x46FD). */
struct Seg006XmsMoveParams {
    uint32_t byte_length;    /* +0x00 */
    uint16_t src_handle;     /* +0x04 */
    uint32_t src_offset;     /* +0x06 */
    uint16_t dst_handle;     /* +0x0A */
    uint32_t dst_offset;     /* +0x0C */
};

/* Saved call-frame registers inspected during indirect call disassembly. */
struct Seg006CallFrameRegs {
    uint16_t saved_bp;       /* [bp+0x00] */
    uint16_t saved_di;       /* [bp+0x02] */
    uint16_t saved_si;       /* [bp+0x04] */
    uint16_t saved_es;       /* [bp+0x06] */
    uint16_t saved_ds;       /* [bp+0x08] */
    uint16_t saved_dx;       /* [bp+0x0A] */
    uint16_t saved_cx;       /* [bp+0x0C] */
    uint16_t saved_bx;       /* [bp+0x0E] */
    uint16_t saved_ax;       /* [bp+0x10] */
    uint16_t reserved_12[3]; /* [bp+0x12..0x16] */
    uint16_t ret_off;        /* [bp+0x18] */
    uint16_t ret_seg;        /* [bp+0x1A] */
};

/* Relocation fixup entry (4 bytes). */
struct Seg006RelocEntry {
    uint16_t offset;
    uint16_t seg_offset;
};

/* Physical EMS page descriptor returned by EMS 4.0 AH=58h. */
struct Seg006EmsPhysPageEntry {
    uint16_t segment;
    uint16_t phys_page_num;
};

/* Logical-to-physical EMS mapping pair for EMS 4.0 AH=50h. */
struct Seg006EmsMapPair {
    uint16_t logical_page;
    uint16_t phys_seg_or_num;
};

/* -------------------------------------------------------------------------
 * Resident CS/DS state variables (original offsets in CS=0x110D / DS noted)
 * ------------------------------------------------------------------------- */

extern uint16_t seg006_int67_orig_off;           /* CS:0x0000 */
extern uint16_t seg006_int67_orig_seg;           /* CS:0x0002 */
extern uint16_t seg006_int21_orig_off;           /* CS:0x056C */
extern uint16_t seg006_int21_orig_seg;           /* CS:0x056E */
extern uint16_t seg006_saved_bp_ptr;             /* CS:0x155E */

/* Indirect call scratchpad (DS/CS:0x2FC6..0x2FD1). */
extern uint16_t seg006_ea_offset;                /* CS:0x2FC6 */
extern uint16_t seg006_ea_segment;               /* CS:0x2FC8 */
extern uint16_t seg006_cand1_off;                /* CS:0x2FCA */
extern uint16_t seg006_cand1_seg;                /* CS:0x2FCC */
extern uint16_t seg006_cand2_off;                /* CS:0x2FCE */
extern uint16_t seg006_cand2_seg;                /* CS:0x2FD0 */

/* Error message tables and scratch buffers. */
extern const uint8_t *seg006_error_msg_vec[4];   /* CS:0x37CD..0x37D3 */
extern uint8_t seg006_vec_map_fallback_flag;     /* CS:0x3876 */
extern uint8_t seg006_vec_call_msg_buf[98];      /* CS:0x3877 */
extern const uint8_t *seg006_file_err_vec[5];    /* CS:0x390E..0x3916 */
extern uint8_t seg006_vm_filename_copy[128];     /* CS:0x3ADA */

/* Internal VM stack and active-frame state (CS:0x3952..0x39F2). */
extern uint16_t seg006_vm_stack_top;             /* CS:0x3952 */
extern uint16_t seg006_vm_stack_seg;             /* CS:0x3954 */
extern uint16_t seg006_vm_stack_limit;           /* CS:0x3956 */
extern uint16_t seg006_current_page_id;          /* CS:0x3958 */
extern uint16_t seg006_current_page_desc_seg;    /* CS:0x395A */
extern uint16_t seg006_stack_scan_ceiling;       /* CS:0x395C */
extern uint8_t seg006_shutdown_flags;            /* CS:0x396C */
extern uint16_t seg006_ems_version_bcd;          /* CS:0x396D */
extern uint16_t seg006_vm_filename_off;          /* CS:0x3973 */
extern uint16_t seg006_vm_file_handle;           /* CS:0x3975 */
extern uint16_t seg006_temp_hdr_seg;             /* CS:0x3977 */
extern uint16_t seg006_load_code_seg;            /* CS:0x3979 */
extern uint16_t seg006_load_data_seg;            /* CS:0x397B */
extern uint16_t seg006_target_vec_off;           /* CS:0x397D */
extern uint16_t seg006_target_vec_seg;           /* CS:0x397F */
extern uint16_t seg006_target_call_off;          /* CS:0x3981 */
extern uint16_t seg006_caller_frame_sp;          /* CS:0x3983 */
extern uint16_t seg006_vector_saved_sp;          /* CS:0x3989 */
extern uint16_t seg006_vector_found_page;        /* CS:0x398B */
extern uint16_t seg006_top_ovl_page_id;          /* CS:0x398D */
extern uint16_t seg006_top_ovl_desc_seg;         /* CS:0x398F */
extern uint16_t seg006_cached_page_id;           /* CS:0x3991 */
extern uint16_t seg006_psp_segment;              /* CS:0x3995 */
extern uint16_t seg006_config_hdr_seg;           /* CS:0x3999 */
extern uint16_t seg006_page_table_seg;           /* CS:0x399B */
extern uint16_t seg006_swap_table_seg;           /* CS:0x399F */
extern uint16_t seg006_ems_pool_seg;             /* CS:0x39A1 */
extern uint16_t seg006_ems_target_pages;         /* CS:0x39A3 */
extern uint16_t seg006_xms_pool_seg;             /* CS:0x39A5 */
extern uint16_t seg006_xms_target_pages;         /* CS:0x39A7 */
extern uint16_t seg006_exec_reloc_delta;         /* CS:0x39A9 */
extern uint16_t seg006_exec_tbl_a_seg;           /* CS:0x39AD */
extern uint16_t seg006_exec_tbl_b_seg;           /* CS:0x39AF */
extern uint16_t seg006_conv_pool_base_seg;       /* CS:0x39B5 */
extern uint16_t seg006_conv_pool_paras;          /* CS:0x39B7 */
extern uint16_t seg006_conv_pool_reserve_paras;  /* CS:0x39B9 */
extern uint16_t seg006_saved_total_arena_paras;  /* CS:0x39BB */
extern uint16_t seg006_saved_umb_arena_paras;    /* CS:0x39BD */
extern uint16_t seg006_dos_block_ptr_off;        /* CS:0x39BF */
extern uint16_t seg006_dos_block_ptr_seg;        /* CS:0x39C1 */
extern uint16_t seg006_dos_block_seg;            /* CS:0x39C3 */
extern uint16_t seg006_dos_alloc_min_paras;      /* CS:0x39C9 */
extern uint16_t seg006_dos_alloc_saved_paras;    /* CS:0x39CB */
extern uint16_t seg006_dos_alloc_max_paras;      /* CS:0x39CD */
extern uint16_t seg006_orig_psp_top_seg;         /* CS:0x39CF */
extern uint16_t seg006_reloc_overhead_paras;     /* CS:0x39D1 */
extern uint16_t seg006_debug_watch_seg;          /* CS:0x39D7 */
extern uint8_t seg006_vmm_avail_flags;           /* CS:0x39DD */
extern uint8_t seg006_vmm_runtime_flags;         /* CS:0x39DE */
extern uint8_t seg006_vmm_mode_flags;            /* CS:0x39DF */
extern uint8_t seg006_vmm_vectored_flag;         /* CS:0x39E0 */
extern uint8_t seg006_vmm_suspend_flags;         /* CS:0x39E2 */
extern uint8_t seg006_vmm_ready_sentinel;        /* CS:0x39E3 */
extern uint8_t seg006_vmm_allow_umb_shrink;      /* CS:0x39F2 */
extern uint16_t seg006_vm_open_path_off;         /* CS:0x3A05 */
extern uint8_t seg006_vm_open_mode;              /* CS:0x3C3A */

/* Swap driver state (CS:0x3ED2, CS:0x46FD..0x4FE4). */
extern uint8_t seg006_swap_alloc_retry_flag;     /* CS:0x3ED2 */
extern struct Seg006EmsMoveParams seg006_ems_move_buf; /* CS:0x46FD */
extern struct Seg006XmsMoveParams seg006_xms_move_buf; /* CS:0x46FD (shared) */
extern struct Seg006EmsMapPair seg006_ems_map_buf[16]; /* CS:0x46FD (shared) */
extern uint16_t seg006_sel_page_id;              /* CS:0x4E7A */
extern uint16_t seg006_sel_page_desc_seg;        /* CS:0x4E7C */
extern uint16_t seg006_sel_swap_desc_seg;        /* CS:0x4E7E */
extern uint16_t seg006_sel_page_count;           /* CS:0x4E80 */
extern uint16_t seg006_sel_tail_paras;           /* CS:0x4E82 */
extern uint16_t seg006_xms_entry_off;            /* CS:0x4E84 */
extern uint16_t seg006_xms_entry_seg;            /* CS:0x4E86 */
extern uint16_t seg006_xms_handle_ptr_off;       /* CS:0x4E88 */
extern uint16_t seg006_xms_handle_ptr_seg;       /* CS:0x4E8A */
extern uint16_t seg006_xms_handle;               /* CS:0x4E8C */
extern uint16_t seg006_ems_handle_ptr_off;       /* CS:0x4E92 */
extern uint16_t seg006_ems_handle_ptr_seg;       /* CS:0x4E94 */
extern uint16_t seg006_ems_handle;               /* CS:0x4E96 */
extern uint8_t seg006_ems_phys_page_map[24];     /* CS:0x4E9C..0x4EB3 */
extern uint8_t seg006_ems_avail_bitmap[3];       /* CS:0x4EB4..0x4EB6 */
extern uint8_t seg006_ems_saved_bitmap[3];       /* CS:0x4EB7..0x4EB9 */
extern uint16_t seg006_ems_cached_win_seg;       /* CS:0x4EBE */
extern uint8_t seg006_ems_cached_win_pages;      /* CS:0x4EC0 */
extern uint8_t seg006_ems_scratch_buf[256];      /* CS:0x4EC1 */
extern uint16_t seg006_ems_page_frame_seg;       /* CS:0x4FC1 */
extern uint16_t seg006_ems_bitmap_base;          /* CS:0x4FC3 */
extern uint8_t seg006_ems_bitmap_shift;          /* CS:0x4FC5 */
extern uint8_t seg006_ems_hw_initialized;        /* CS:0x4FC6 */
extern uint16_t seg006_ems_min_frame_offset;     /* CS:0x4FD7 */
extern uint8_t seg006_xms_driver_ready;          /* CS:0x4FE4 */

/* Shared heap pool globals owned by seg007 (CS:0x5D95..0x5DAB). */
extern uint16_t seg007_heap_arena_head;          /* CS:0x5D95 */
extern uint16_t seg007_heap_total_arena_paras;   /* CS:0x5D99 */
extern uint16_t seg007_heap_umb_arena_paras;     /* CS:0x5D9B */
extern uint16_t seg007_heap_primary_base;        /* CS:0x5DA3 */
extern uint16_t seg007_heap_primary_size;        /* CS:0x5DA5 */
extern uint16_t seg007_heap_locked_paras;        /* CS:0x5DAB */

/* -------------------------------------------------------------------------
 * Embedded lookup tables and diagnostic strings (verified from VICEROY.EXE)
 * ------------------------------------------------------------------------- */

/* Saved-register frame offsets indexed by x86 3-bit reg code (AX..DI) @ 0x14241. */
static const int8_t seg006_reg_frame_offsets[8] = {
    0x10, 0x04, 0x0C, 0x0E, -1, 0x00, 0x0A, 0x02
};

/* ModRM 16-bit addressing base-register offsets ([BP+off]) @ 0x14284. */
static const int8_t seg006_rm_base_offsets[8] = {
    0x0E, 0x0E, 0x00, 0x00, -1, -1, 0x00, 0x0E
};

/* ModRM 16-bit addressing index-register offsets ([BP+off]) @ 0x1428C. */
static const int8_t seg006_rm_index_offsets[8] = {
    0x0A, 0x02, 0x0A, 0x02, 0x0A, 0x02, -1, -1
};

static const uint8_t seg006_str_search_order[]  = "C,P,EPATH,A";
static const uint8_t seg006_str_rtvmexp[]       = "RTVMEXP";
static const uint8_t seg006_str_rtvmext[]       = "RTVMEXT";
static const uint8_t seg006_str_rtvmexplow[]    = "RTVMEXPLOW";
static const uint8_t seg006_str_emm_sig[8]      = { 'E', 'M', 'M', 'X', 'X', 'X', 'X', '0' };
static const uint8_t seg006_str_file_suffix[]   = "\".\r\n";

static const uint8_t seg006_err_evm0003_code[]  = "evm0003: ";
static const uint8_t seg006_err_evm0003_msg[]   = "Read error on VM file \"";
static const uint8_t seg006_err_evm0004_code[]  = "evm0004: ";
static const uint8_t seg006_err_evm0004_msg[]   = "VM Manager Internal Stack Overflow.\r\n";
static const uint8_t seg006_err_evm0007_code[]  = "evm0007: ";
static const uint8_t seg006_err_evm0007_msg[]   = "VM Internal error.\r\n";
static const uint8_t seg006_err_evm0008_code[]  = "evm0008: ";
static const uint8_t seg006_err_evm0008_msg[]   = "Out of conventional memory.\r\n";
static const uint8_t seg006_err_evm0009_code[]  = "evm0009: ";
static const uint8_t seg006_err_evm0010_code[]  = "evm0010: ";
static const uint8_t seg006_err_evm0011_code[]  = "evm0011: ";
static const uint8_t seg006_err_evm0011_msg[]   = "Insufficient memory after EXEC.\r\n";
static const uint8_t seg006_err_evm0022_code[]  = "evm0022: ";

static uint8_t seg006_err_evm0022_buf[] =
    "Smart vectoring failed.  BP-chain destroyed.\r\n"
    "   Detected during call to Vector xxxx:xxxx near xxxx:xxxx in Page xxxxH\r\n"
    "   Last vectored return to xxxx:xxxx in Page xxxxH\r\n";

static uint8_t seg006_err_emm_buf[] =
    "EMM error: error = xx, function = xxxx.\r\n";

static uint8_t seg006_err_xmm_buf[] =
    "XMM error: error = xx, function = xx.\r\n";

static uint8_t seg006_err_disable_hint_buf[] =
    "Use 'SET RTVMEXP=0' to disable this usage of Expanded Memory.\r\n";

static const uint8_t seg006_vec_call_template[] =
    "  Vectored call to Page xxxxH (page address xxxx:xxxx)\r\n"
    "    occurs near map address xxxx:xxxx.\r\n";

/* -------------------------------------------------------------------------
 * HAL externs for DOS interrupts, segment-addressed memory, and cross-segment
 * runtime hooks (portable 64-bit abstraction — zero raw pointer casts).
 * ------------------------------------------------------------------------- */

extern struct Seg006PageDesc *seg006_hal_page_desc(uint16_t desc_seg);
extern struct Seg006SwapDesc *seg006_hal_swap_desc(uint16_t desc_seg);
extern struct Seg006SwapPool *seg006_hal_swap_pool(uint16_t pool_seg);
extern struct Seg006VmConfigHdr *seg006_hal_config_hdr(uint16_t cfg_seg);
extern struct Seg006OverlayImageHdr *seg006_hal_overlay_hdr(uint16_t seg);
extern struct Seg006ConvBlockHdr *seg006_hal_conv_block(uint16_t seg);
extern struct Seg006ArenaHdr *seg006_hal_arena_hdr(uint16_t seg);
extern struct Seg006CallFrameRegs *seg006_hal_call_frame(uint16_t bp_off);
extern uint16_t seg006_hal_ss_read16(uint16_t off);
extern void seg006_hal_ss_write16(uint16_t off, uint16_t value);
extern uint8_t seg006_hal_far_read8(uint16_t seg, uint16_t off);
extern uint16_t seg006_hal_far_read16(uint16_t seg, uint16_t off);
extern void seg006_hal_far_write16(uint16_t seg, uint16_t off, uint16_t value);
extern void seg006_hal_far_copy_bytes(uint16_t dst_seg, uint16_t dst_off,
                                      uint16_t src_seg, uint16_t src_off,
                                      uint16_t byte_count);
extern uint16_t seg006_hal_get_sp(void);
extern uint16_t seg006_hal_get_bp(void);
extern uint16_t seg006_hal_get_ss(void);
extern uint16_t seg006_hal_get_cs(void);
extern void seg006_hal_set_psp_top_seg(uint16_t psp_seg, uint16_t top_seg);
extern uint16_t seg006_hal_get_psp_top_seg(uint16_t psp_seg);
extern struct Seg006ReturnFrame *seg006_hal_vm_stack_frame(uint16_t seg, uint16_t off);
extern uint16_t seg006_hal_vm_stack_read16(uint16_t seg, uint16_t off);
extern void seg006_hal_vm_stack_write16(uint16_t seg, uint16_t off, uint16_t value);

/* DOS INT 21h / INT 67h / INT 2Fh / XMM HAL operations. */
extern uint16_t seg006_hal_dos_get_version(void);
extern uint16_t seg006_hal_dos_alloc_paras(uint16_t paras, uint16_t *out_max_avail);
extern void seg006_hal_dos_free_block(uint16_t seg);
extern void seg006_hal_dos_resize_block(uint16_t seg, uint16_t new_paras);
extern uint32_t seg006_hal_dos_seek_cur(uint16_t handle, int32_t offset);
extern int16_t seg006_hal_dos_read_to_seg(uint16_t handle, uint16_t dst_seg,
                                          uint16_t dst_off, uint16_t byte_count);
extern int16_t seg006_hal_dos_open_file(const uint8_t *path, uint8_t mode,
                                        uint16_t *out_handle);
extern void seg006_hal_dos_get_vec(uint8_t irq, uint16_t *out_seg, uint16_t *out_off);
extern void seg006_hal_dos_set_vec(uint8_t irq, uint16_t seg, uint16_t off);
extern uint8_t seg006_hal_ems_call(uint16_t ax_func, uint16_t *bx, uint16_t *cx,
                                   uint16_t *dx, void *buf);
extern uint8_t seg006_hal_ems_direct_int67(uint16_t ax_func, uint16_t *bx, uint16_t *dx);
extern int16_t seg006_hal_xms_detect(uint16_t *out_seg, uint16_t *out_off);
extern uint16_t seg006_hal_xms_call(uint16_t ax_func, uint16_t *bx, uint16_t *dx,
                                    const void *move_params);
extern void seg006_hal_scan_bitmap_first_zero(const uint8_t *bitmap, uint16_t *out_off,
                                              uint8_t *out_shift);

/* Cross-module resident hooks (seg007 and VMM core callbacks). */
extern void seg006_hal_fatal_exit(const uint8_t **msg_vec, uint16_t err_code, uint16_t err_flags);
extern void seg006_hal_debugger_notify(uint16_t seg_plus_delta);
extern uint16_t seg006_hal_reload_page_for_debug(uint16_t page_id, uint16_t ret_seg,
                                                 struct Seg006PageDesc **out_desc);
extern void seg006_hal_vmm_service_dispatch(uint8_t mode);
extern void seg006_hal_vmm_close_file(void);
extern void seg006_hal_vmm_notify_exec_shrink(uint16_t delta_paras);
extern void seg006_hal_vmm_stack_underflow(void);
extern void seg006_hal_copy_vm_filename(uint8_t *dst, uint16_t name_off);

/* seg007 heap & environment routines called by seg006. */
extern void seg007_heap_init(uint16_t base_seg, uint16_t total_paras,
                             uint16_t page_table_seg, uint16_t shift_bits,
                             uint16_t flag_mask);
extern uint16_t seg007_umb_query_max_paras(void);
extern void seg007_heap_alloc_umb_arenas(uint16_t target_paras, uint16_t min_paras);
extern void seg007_heap_alloc_conv_arenas(uint16_t target_paras, uint16_t min_paras);
extern void seg007_heap_release_all_arenas(void);
extern uint16_t seg007_heap_alloc(uint16_t para_size, uint16_t owner_id,
                                  uint16_t prio, int16_t *out_ok);
extern void seg007_heap_move_to_lru_tail(uint16_t block_seg);
extern void seg007_heap_boost_priority(uint16_t block_seg);
extern uint16_t seg007_heap_alloc_pinned(uint16_t para_size, uint16_t owner_id,
                                         int16_t *out_ok);
extern void seg007_heap_lock_block(uint16_t block_seg);
extern void seg007_heap_unlock_block(uint16_t block_seg, uint16_t prio);
extern uint8_t seg007_parse_command_line_args(const uint8_t *var_name, uint16_t psp_seg,
                                              uint8_t is_vm_err, uint16_t *out_val1,
                                              uint16_t *out_val2);
extern int16_t seg007_search_environment_variable(uint16_t psp_seg, const uint8_t *name,
                                                  uint8_t *out_buf);
extern int16_t seg007_get_program_path(uint16_t psp_seg, uint8_t *out_path,
                                       uint16_t *out_dir_len);
extern int16_t seg007_search_file_on_path(uint16_t psp_seg, const uint8_t *directives,
                                          const uint8_t *filename, uint8_t open_mode,
                                          uint8_t *out_path, uint16_t *out_handle);

/* Forward declarations for internal seg006 calls. */
void seg006_fatal_error_2(const uint8_t *code_str, const uint8_t *msg_str,
                          uint16_t err_code, uint16_t err_flags);
void seg006_fatal_error_3(const uint8_t *code_str, const uint8_t *msg_str,
                          const uint8_t *hint_str, uint16_t err_code, uint16_t err_flags);
void seg006_fatal_file_error(const uint8_t *code_str, const uint8_t *msg_str,
                             uint16_t err_code, uint16_t err_flags);
void seg006_format_hex16(uint8_t *dst, uint16_t value);
void seg006_format_hex8(uint8_t *dst, uint8_t value);
void seg006_format_hex4(uint8_t *dst, uint8_t nibble);
void seg006_format_vector_location(uint8_t *dst, uint16_t off, uint16_t seg, uint16_t page_id);
void seg006_touch_page_lru(struct Seg006PageDesc *desc, uint16_t desc_seg);
void seg006_lock_page_block(struct Seg006PageDesc *desc);
void seg006_unlock_page_block(struct Seg006PageDesc *desc, uint16_t desc_seg);
void seg006_install_return_thunk(uint16_t stack_slot_off, uint16_t page_flags);
uint16_t seg006_scan_and_vector_bp_chain(uint16_t start_si, uint16_t start_bx,
                                         uint16_t stack_limit, uint16_t page_desc_seg,
                                         uint16_t *out_sp_slots, uint16_t *out_page_ids,
                                         uint16_t *out_count, uint16_t max_entries);
void seg006_prepare_swap_slot(uint16_t hdr_seg, uint16_t page_desc_seg);
void seg006_swap_seek_slot(struct Seg006SwapPool *pool, uint16_t page_id);
int16_t seg006_swap_write_paras(struct Seg006SwapPool *pool, uint16_t src_seg,
                                uint16_t src_off, uint16_t para_count);
int16_t seg006_swap_alloc_pages(struct Seg006SwapPool *pool, uint16_t page_id);
int16_t seg006_swap_init_pool(struct Seg006SwapPool *pool, uint16_t requested_pages,
                              uint8_t is_ems);
void seg006_swap_release_pool(struct Seg006SwapPool *pool);
void seg006_swap_select_slot(uint16_t page_id);
void seg006_swap_promote_accessed_slots(struct Seg006SwapPool *pool);
int16_t seg006_swap_evict_lru(struct Seg006SwapPool *pool);
void seg006_swap_transfer_to_pool(struct Seg006SwapPool *pool, uint16_t *conv_seg,
                                  uint16_t conv_off, uint16_t *pool_off,
                                  uint16_t *pool_page, uint16_t para_count);
void seg006_swap_transfer_from_pool(struct Seg006SwapPool *pool, uint16_t *conv_seg,
                                    uint16_t conv_off, uint16_t *pool_off,
                                    uint16_t *pool_page, uint16_t para_count);
void seg006_ems_save_page_map(struct Seg006SwapPool *pool);
void seg006_ems_restore_page_map(struct Seg006SwapPool *pool);
void seg006_ems_map_multiple(const struct Seg006EmsMapPair *pairs, uint16_t count,
                             uint16_t ems_handle);
int16_t seg006_ems_probe_driver(void);
int16_t seg006_xms_probe_driver(void);
int16_t seg006_ems_init_hardware(void);
int16_t seg006_ems_find_contiguous_window(uint8_t page_count, uint16_t *out_seg);
void seg006_ems_call(uint16_t ax_func, uint16_t *bx, uint16_t *cx,
                     uint16_t *dx, void *buf);
void seg006_xms_call(uint16_t ax_func, uint16_t *bx, uint16_t *dx,
                     const void *move_params);
int16_t seg006_target_matches_vector(uint16_t off, uint16_t seg);

/* =========================================================================
 * PART A: overlay_manager_core.casm (0x1345D .. 0x13C72)
 * ========================================================================= */

/* 0x1345E (overlay_manager_core_entry_1345e):
 * Relocate a 16-bit segment word in-place if it is nonzero. */
void overlay_manager_core_entry_1345e(uint16_t *word_ptr, uint16_t delta) {
    uint16_t val = *word_ptr;
    if (val != 0) {
        *word_ptr = (uint16_t)(val + delta);
    }
}

/* Shared helper for 0x134D2..0x13548 and 0x13817..0x138C4:
 * Inspect x86 opcode bytes preceding `(seg:ret_ip)` to test whether the
 * instruction could be a far call or far-call trampoline. */
static int16_t seg006_is_far_call_return_site(uint16_t seg, uint16_t ret_ip,
                                              int16_t check_push_retf) {
    uint16_t w;

    if (ret_ip > 5 && seg006_hal_far_read8(seg, (uint16_t)(ret_ip - 5)) == 0x9A) {
        return 1; /* CALL ptr16:16 */
    }
    if (ret_ip > 4) {
        w = seg006_hal_far_read16(seg, (uint16_t)(ret_ip - 4));
        if (w == 0xE80E || (check_push_retf && w == 0xE8CC) || w == 0x1EFF) {
            return 1; /* PUSH CS/CALL near, INT3/CALL, or CALL FAR [disp16] */
        }
        if ((uint16_t)(w & 0xF8FFu) == 0x98FFu) {
            return 1; /* CALL FAR [reg+disp16] */
        }
    }
    if (ret_ip > 3) {
        w = seg006_hal_far_read16(seg, (uint16_t)(ret_ip - 3));
        if ((uint16_t)(w & 0xF8FFu) == 0x58FFu) {
            return 1; /* CALL FAR [reg+disp8] */
        }
        if (check_push_retf && (uint16_t)(w & 0xF8F8u) == 0x5050u) {
            /* PUSH r1; PUSH r2; RETF trampoline */
            if (seg006_hal_far_read8(seg, (uint16_t)(ret_ip - 1)) == 0xCB) {
                if (seg006_hal_far_read8(seg, (uint16_t)(ret_ip - 7)) == 0x0E &&
                    seg006_hal_far_read16(seg, (uint16_t)(ret_ip - 5)) == ret_ip) {
                    return 1;
                }
                if (seg006_hal_far_read8(seg, (uint16_t)(ret_ip - 8)) == 0x0E &&
                    seg006_hal_far_read16(seg, (uint16_t)(ret_ip - 6)) == ret_ip) {
                    return 1;
                }
            }
        }
    }
    if (ret_ip > 2) {
        w = seg006_hal_far_read16(seg, (uint16_t)(ret_ip - 2));
        if ((uint16_t)(w & 0xF8FFu) == 0x18FFu) {
            return 1; /* CALL FAR [reg] */
        }
    }
    return 0;
}

/* 0x1346D..0x13561:
 * When a resident overlay page is relocated by `seg_delta` paragraphs, patch
 * matching return-segment words along the caller's BP chain. */
void seg006_patch_stack_return_segments(uint16_t page_desc_seg, uint16_t seg_delta,
                                        uint16_t caller_bp) {
    struct Seg006PageDesc *desc = seg006_hal_page_desc(page_desc_seg);
    uint16_t saved_bp = seg006_saved_bp_ptr;
    uint16_t dx;
    uint16_t si;
    uint16_t bx;

    /* First check the top saved frame at CS:0x155E. */
    dx = (uint16_t)(seg006_hal_ss_read16((uint16_t)(saved_bp + 2)) + seg_delta - desc->loaded_seg);
    if (dx < desc->para_size) {
        seg006_hal_ss_write16((uint16_t)(saved_bp + 2), (uint16_t)(dx + desc->loaded_seg));
    }

    si = caller_bp;
    bx = (uint16_t)(si - 2);
    seg006_vmm_runtime_flags &= 0xBFu;

    for (;;) {
        si &= 0xFFFEu;
        if (si <= bx) {
            break;
        }
        bx = si;
        for (;;) {
            si = (uint16_t)(si + 2);
            if (si == 0 || si >= seg006_stack_scan_ceiling) {
                return;
            }
            {
                uint16_t ret_ip = seg006_hal_ss_read16(si);
                uint16_t ret_cs = seg006_hal_ss_read16((uint16_t)(si + 2));
                uint16_t rel = (uint16_t)(ret_cs + seg_delta - desc->loaded_seg);
                if (rel < desc->para_size) {
                    uint16_t patched_cs = (uint16_t)(rel + desc->loaded_seg);
                    if (seg006_is_far_call_return_site(patched_cs, ret_ip, 1)) {
                        seg006_hal_ss_write16((uint16_t)(si + 2), patched_cs);
                        seg006_vmm_runtime_flags &= 0xBFu;
                        si = seg006_hal_ss_read16(bx);
                        break;
                    }
                }
            }
            if ((seg006_vmm_runtime_flags & 0x60u) != 0) {
                seg006_vmm_runtime_flags &= 0xBFu;
                si = seg006_hal_ss_read16(bx);
                break;
            }
            seg006_vmm_runtime_flags |= 0x40u;
        }
    }
}

/* 0x13562..0x1365E:
 * Map a far code pointer `(seg:off)` to a 1-based overlay page ID and its
 * page descriptor segment. Returns 0 if the address is not in any overlay. */
uint16_t seg006_find_page_for_far_ptr(uint16_t seg, uint16_t off, uint16_t *out_desc_seg) {
    uint16_t para = (uint16_t)(seg + (off >> 4));
    uint16_t page_id;
    uint16_t desc_seg;

    /* Fast path: check cached last-matched page (CS:0x3991). */
    page_id = seg006_cached_page_id;
    if (page_id != 0) {
        struct Seg006PageDesc *desc;
        desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((page_id - 1u) << 1));
        desc = seg006_hal_page_desc(desc_seg);
        if ((uint16_t)(para - desc->loaded_seg) < desc->para_size) {
            if (out_desc_seg != 0) {
                *out_desc_seg = desc_seg;
            }
            return page_id;
        }
    }

    /* Check primary conventional pool or extra arenas. */
    {
        uint16_t block_seg = 0;
        if (para > seg007_heap_primary_base &&
            para < (uint16_t)(seg007_heap_primary_base + seg007_heap_primary_size)) {
            block_seg = seg007_heap_primary_base;
        } else {
            uint16_t arena_seg = seg007_heap_arena_head;
            while (arena_seg != 0) {
                struct Seg006ArenaHdr *arena = seg006_hal_arena_hdr(arena_seg);
                uint16_t start = (uint16_t)(arena_seg + 1u);
                if (para <= start) {
                    return 0;
                }
                if (para <= (uint16_t)(start + arena->para_size - 1u)) {
                    block_seg = start;
                    break;
                }
                arena_seg = arena->next_arena;
            }
            if (block_seg == 0) {
                return 0;
            }
        }

        /* Linear table scan fallback when pool is mid-allocation (mode bit3). */
        if ((seg006_vmm_mode_flags & 0x08u) != 0) {
            struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
            uint16_t count = cfg->page_count;
            uint16_t cur = seg006_page_table_seg;
            uint16_t i;
            for (i = 0; i < count; ++i) {
                struct Seg006PageDesc *d = seg006_hal_page_desc(cur);
                if ((d->flags & 0x0001u) != 0 &&
                    (uint16_t)(para - d->loaded_seg) < d->para_size) {
                    if (out_desc_seg != 0) {
                        *out_desc_seg = cur;
                    }
                    return (uint16_t)(((cur - seg006_page_table_seg) >> 1) + 1u);
                }
                cur = (uint16_t)(cur + 2u);
            }
            return 0;
        }

        /* Walk conventional blocks within the matched arena. */
        while (block_seg != 0) {
            struct Seg006ConvBlockHdr *blk = seg006_hal_conv_block(block_seg);
            if ((blk->flags & 0x01u) == 0) {
                uint16_t payload_start = (uint16_t)(block_seg + 1u);
                if (para < payload_start) {
                    return 0;
                }
                if ((uint16_t)(para - payload_start) < blk->size_paras) {
                    if (blk->owner_id == 0) {
                        return 0;
                    }
                    page_id = blk->owner_id;
                    desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((page_id - 1u) << 1));
                    if (out_desc_seg != 0) {
                        *out_desc_seg = desc_seg;
                    }
                    return page_id;
                }
            }
            block_seg = blk->next_block;
        }
    }
    return 0;
}

/* 0x13660..0x136D6:
 * Walk the BP chain up to `stack_limit`, finding the outermost return address
 * inside an overlay page. Records result in CS:0x398D / CS:0x398F. */
uint16_t seg006_scan_stack_top_overlay(uint16_t start_si, uint16_t start_bx,
                                       uint16_t stack_limit, uint16_t *out_desc_seg) {
    uint16_t si = start_si;
    uint16_t bx = start_bx;
    uint16_t cur_sp = seg006_hal_get_sp();
    uint16_t matched_desc = 0;

    seg006_top_ovl_page_id = 0;

    if (si != 0) {
        uint16_t off = seg006_hal_ss_read16(si);
        uint16_t seg = seg006_hal_ss_read16((uint16_t)(si + 2));
        uint16_t pid = seg006_find_page_for_far_ptr(seg, off, &matched_desc);
        if (pid != 0) {
            seg006_top_ovl_page_id = pid;
            seg006_top_ovl_desc_seg = matched_desc;
        }
    }

    seg006_vmm_runtime_flags &= 0xBFu;
    bx &= 0xFFFEu;
    si = (uint16_t)(bx + 2u);

    while (stack_limit > si && si >= cur_sp) {
        uint16_t off = seg006_hal_ss_read16(si);
        uint16_t seg = seg006_hal_ss_read16((uint16_t)(si + 2));
        uint16_t pid = seg006_find_page_for_far_ptr(seg, off, &matched_desc);
        if (pid != 0) {
            seg006_top_ovl_page_id = pid;
            seg006_top_ovl_desc_seg = matched_desc;
            seg006_vmm_runtime_flags |= 0x40u;
        }
        if ((seg006_vmm_runtime_flags & 0x60u) != 0) {
            uint16_t next_bp = seg006_hal_ss_read16(bx);
            if ((uint16_t)(next_bp - 2u) < bx) {
                break;
            }
            bx = next_bp & 0xFFFEu;
            seg006_vmm_runtime_flags &= 0xBFu;
            si = (uint16_t)(bx + 2u);
        } else {
            seg006_vmm_runtime_flags |= 0x40u;
            si = (uint16_t)(si + 2u);
        }
    }

    if (out_desc_seg != 0) {
        *out_desc_seg = seg006_top_ovl_desc_seg;
    }
    return seg006_top_ovl_page_id;
}

/* 0x136D7..0x13729:
 * Walk the BP chain from `(start_si, start_bx)` up to `stack_limit` and return
 * the first overlay page encountered (along with updated `si` and `desc_seg`). */
uint16_t seg006_scan_stack_next_overlay(uint16_t *io_si, uint16_t start_bx,
                                        uint16_t stack_limit, uint16_t *out_desc_seg) {
    uint16_t si = *io_si;
    uint16_t bx = start_bx;
    uint16_t cur_sp = seg006_hal_get_sp();
    uint16_t desc_seg = 0;

    if (si != 0) {
        uint16_t off = seg006_hal_ss_read16(si);
        uint16_t seg = seg006_hal_ss_read16((uint16_t)(si + 2));
        uint16_t pid = seg006_find_page_for_far_ptr(seg, off, &desc_seg);
        if (pid != 0) {
            if (out_desc_seg != 0) {
                *out_desc_seg = desc_seg;
            }
            return pid;
        }
    }

    seg006_vmm_runtime_flags &= 0xBFu;
    bx &= 0xFFFEu;
    si = (uint16_t)(bx + 2u);

    while (stack_limit > si && si >= cur_sp) {
        uint16_t off = seg006_hal_ss_read16(si);
        uint16_t seg = seg006_hal_ss_read16((uint16_t)(si + 2));
        uint16_t pid = seg006_find_page_for_far_ptr(seg, off, &desc_seg);
        if (pid != 0) {
            *io_si = si;
            if (out_desc_seg != 0) {
                *out_desc_seg = desc_seg;
            }
            return pid;
        }
        if ((seg006_vmm_runtime_flags & 0x60u) != 0) {
            uint16_t next_bp = seg006_hal_ss_read16(bx);
            if ((uint16_t)(next_bp - 2u) < bx) {
                break;
            }
            bx = next_bp & 0xFFFEu;
            seg006_vmm_runtime_flags &= 0xBFu;
            si = (uint16_t)(bx + 2u);
        } else {
            seg006_vmm_runtime_flags |= 0x40u;
            si = (uint16_t)(si + 2u);
        }
    }

    *io_si = 0;
    return 0;
}

/* 0x138E8..0x13992:
 * Format and emit fatal error evm0022 when smart vectoring detects a broken BP
 * chain during an eviction sweep. */
static void seg006_report_bp_chain_error(void) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint16_t vm_off = seg006_vm_stack_top;
    uint16_t bx = seg006_caller_frame_sp;
    uint16_t vec_seg;
    uint16_t vec_off;
    uint16_t call_off;
    uint16_t call_seg;
    uint16_t call_page = 0;
    uint16_t call_desc = 0;

    /* Walk back past 0xFFFF pin markers on the VM stack to check last return. */
    while (vm_off != 0 && seg006_hal_vm_stack_read16(seg006_vm_stack_seg, (uint16_t)(vm_off - 2u)) == 0xFFFFu) {
        if (vm_off <= 4u) {
            return;
        }
        vm_off = (uint16_t)(vm_off - 4u);
    }
    if (vm_off < 10u) {
        return;
    }
    vm_off = (uint16_t)(vm_off - 10u);
    {
        struct Seg006ReturnFrame *last_frame = seg006_hal_vm_stack_frame(seg006_vm_stack_seg, vm_off);
        if ((last_frame->page_flags & 0x4000u) == 0) {
            return;
        }
    }

    /* Format target vector segment:offset relative to load base. */
    vec_seg = (uint16_t)(seg006_hal_ss_read16((uint16_t)(bx - 2u)) - cfg->base_load_seg);
    seg006_format_hex16(&seg006_err_evm0022_buf[0x5A], vec_seg);

    vec_off = (uint16_t)(seg006_hal_ss_read16((uint16_t)(bx - 4u)) - 5u);
    seg006_format_hex16(&seg006_err_evm0022_buf[0x5F], vec_off);

    /* Format caller address and page. */
    call_off = seg006_hal_ss_read16(bx);
    call_seg = seg006_hal_ss_read16((uint16_t)(bx + 2u));
    call_page = seg006_find_page_for_far_ptr(call_seg, call_off, &call_desc);
    if (call_page != 0) {
        struct Seg006PageDesc *cd = seg006_hal_page_desc(call_desc);
        call_seg = (uint16_t)(call_seg - cd->loaded_seg);
    }
    seg006_format_vector_location(&seg006_err_evm0022_buf[0x69], call_off, call_seg, call_page);

    /* Format last vectored return address and page. */
    {
        struct Seg006ReturnFrame *rf = seg006_hal_vm_stack_frame(seg006_vm_stack_seg, vm_off);
        uint16_t rpage = (uint16_t)(rf->page_flags & 0x3FFFu);
        uint16_t rseg = rf->ret_seg;
        if (rf->page_flags != 0) {
            rseg = (uint16_t)(rseg - rf->old_base_seg);
        }
        seg006_format_vector_location(&seg006_err_evm0022_buf[0x9D], rf->ret_off, rseg, rpage);
    }

    seg006_fatal_error_2(seg006_err_evm0022_code, seg006_err_evm0022_buf, 0x0516, 0x0006);
}

/* 0x13754..0x138E5:
 * Scan the BP chain for return frames belonging to `page_desc_seg` (or to all
 * active overlays when mode bit2 `0x04` is set). Returns the first matched stack
 * offset in non-vectoring mode, or appends `(slot_off, page_id)` pairs into
 * `out_sp_slots`/`out_page_ids` in vectoring mode. */
uint16_t seg006_scan_and_vector_bp_chain(uint16_t start_si, uint16_t start_bx,
                                         uint16_t stack_limit, uint16_t page_desc_seg,
                                         uint16_t *out_sp_slots, uint16_t *out_page_ids,
                                         uint16_t *out_count, uint16_t max_entries) {
    uint16_t si = start_si;
    uint16_t bx = start_bx;
    uint16_t cur_sp = seg006_hal_get_sp();
    uint16_t cur_desc_seg = page_desc_seg;
    struct Seg006PageDesc *desc = seg006_hal_page_desc(cur_desc_seg);
    int16_t vector_mode = (seg006_vmm_mode_flags & 0x04u) != 0;

    seg006_vmm_runtime_flags &= 0xBFu;

    if (vector_mode) {
        uint16_t init_pid = (uint16_t)(((cur_desc_seg - seg006_page_table_seg) >> 1) + 1u);
        if (out_count != 0 && *out_count < max_entries) {
            out_sp_slots[*out_count] = si;
            out_page_ids[*out_count] = init_pid;
            (*out_count)++;
        }
    } else if (si != 0) {
        uint16_t ret_cs = seg006_hal_ss_read16((uint16_t)(si + 2u));
        if (((seg006_vmm_runtime_flags & 0x10u) != 0 && ret_cs == seg006_debug_watch_seg) ||
            (uint16_t)(ret_cs - desc->loaded_seg) < desc->para_size) {
            return si;
        }
    }

    bx &= 0xFFFEu;
    si = (uint16_t)(bx + 2u);

    while (stack_limit > si && si >= cur_sp) {
        uint16_t ret_ip = seg006_hal_ss_read16(si);
        uint16_t ret_cs = seg006_hal_ss_read16((uint16_t)(si + 2u));
        int16_t matched = 0;

        if ((seg006_vmm_runtime_flags & 0x10u) != 0 && ret_cs == seg006_debug_watch_seg) {
            matched = 1;
        } else if (vector_mode) {
            if ((uint16_t)(ret_cs - desc->loaded_seg) >= desc->para_size) {
                uint16_t found_desc = 0;
                uint16_t found_pid = seg006_find_page_for_far_ptr(ret_cs, ret_ip, &found_desc);
                if (found_pid != 0) {
                    cur_desc_seg = found_desc;
                    desc = seg006_hal_page_desc(cur_desc_seg);
                    seg006_vector_found_page = found_pid;
                    if (seg006_is_far_call_return_site(ret_cs, ret_ip, 0)) {
                        matched = 1;
                    }
                }
            }
        } else {
            if ((uint16_t)(ret_cs - desc->loaded_seg) < desc->para_size) {
                if (seg006_is_far_call_return_site(ret_cs, ret_ip, 0)) {
                    matched = 1;
                }
            }
        }

        if (matched) {
            if (!vector_mode) {
                return si;
            }
            if (out_count != 0 && *out_count < max_entries) {
                out_sp_slots[*out_count] = si;
                out_page_ids[*out_count] = (uint16_t)(seg006_vector_found_page | 0x4000u);
                (*out_count)++;
            }
            if ((uint16_t)(bx + 2u) != si) {
                bx &= 0xFFFEu;
                si = (uint16_t)(bx + 2u);
                continue;
            }
        }

        if ((seg006_vmm_runtime_flags & 0x60u) != 0 ||
            seg006_is_far_call_return_site(ret_cs, ret_ip, 0)) {
            uint16_t next_bp;
            seg006_vmm_runtime_flags &= 0xBFu;
            next_bp = seg006_hal_ss_read16(bx);
            if ((uint16_t)(next_bp - 2u) < bx) {
                if (vector_mode) {
                    seg006_report_bp_chain_error();
                }
                return 0;
            }
            bx = next_bp & 0xFFFEu;
            si = (uint16_t)(bx + 2u);
        } else {
            seg006_vmm_runtime_flags |= 0x40u;
            si = (uint16_t)(si + 2u);
        }
    }

    return 0;
}

/* 0x1372A..0x13753:
 * Collect every active overlay return frame along the BP chain and replace
 * them in LIFO order with VMM return thunks via seg006_install_return_thunk. */
void seg006_vector_all_stack_returns(uint16_t start_si, uint16_t start_bx,
                                     uint16_t stack_limit, uint16_t page_desc_seg) {
    uint16_t sp_slots[64];
    uint16_t page_ids[64];
    uint16_t count = 0;

    seg006_vector_saved_sp = seg006_hal_get_sp();
    seg006_vmm_mode_flags |= 0x04u;
    seg006_scan_and_vector_bp_chain(start_si, start_bx, stack_limit, page_desc_seg,
                                    sp_slots, page_ids, &count, 64u);
    while (count > 0) {
        --count;
        seg006_install_return_thunk(sp_slots[count], page_ids[count]);
    }
    seg006_vmm_mode_flags &= 0xFBu;
}

/* 0x13A4A..0x13ACE:
 * Patch the far return address at `SS:stack_slot_off` to point to the VMM
 * return thunk (`CS:0x1554`), pushing a 10-byte Seg006ReturnFrame onto the
 * internal VM stack (`CS:0x3952`). */
void seg006_install_return_thunk(uint16_t stack_slot_off, uint16_t page_flags) {
    uint16_t cs_seg = seg006_hal_get_cs();
    uint16_t cur_off = seg006_hal_ss_read16(stack_slot_off);
    uint16_t cur_seg = seg006_hal_ss_read16((uint16_t)(stack_slot_off + 2u));
    uint16_t base_seg = 0;
    uint16_t updated_flags = page_flags;
    struct Seg006ReturnFrame *frame;

    /* Already vectored? */
    if (cur_seg == cs_seg && cur_off == 0x1554u) {
        return;
    }

    seg006_vmm_vectored_flag = 0xFFu;
    if (page_flags != 0) {
        uint16_t pid = (uint16_t)(page_flags & 0x3FFFu);
        uint16_t desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((pid - 1u) << 1));
        struct Seg006PageDesc *desc = seg006_hal_page_desc(desc_seg);
        uint16_t flipped = (uint16_t)((desc->flags & 0x8000u) ^ 0x8000u);
        desc->flags |= flipped;
        updated_flags |= flipped;
        base_seg = desc->loaded_seg;
    }

    frame = seg006_hal_vm_stack_frame(seg006_vm_stack_seg, seg006_vm_stack_top);
    frame->old_base_seg = base_seg;
    frame->page_flags = updated_flags;

    /* Exchange caller stack return address with VMM return thunk CS:0x1554. */
    seg006_hal_ss_write16(stack_slot_off, 0x1554u);
    seg006_hal_ss_write16((uint16_t)(stack_slot_off + 2u), cs_seg);
    frame->ret_off = cur_off;
    frame->ret_seg = cur_seg;

    frame->prev_stack_top = seg006_stack_scan_ceiling;
    seg006_stack_scan_ceiling = stack_slot_off;

    seg006_vm_stack_top = (uint16_t)(seg006_vm_stack_top + 10u);
    if (seg006_vm_stack_top >= seg006_vm_stack_limit) {
        seg006_fatal_error_2(seg006_err_evm0004_code, seg006_err_evm0004_msg, 0x0508, 0x0005);
    }
}

/* 0x13ADE..0x13B17:
 * Push a 4-byte page-pin marker `(page_id | stack_bit, 0xFFFF)` onto the
 * internal VM stack and lock the page's backing conventional block. */
void seg006_push_page_pin_marker(struct Seg006PageDesc *desc) {
    uint16_t stack_bit = (uint16_t)((desc->flags & 0x8000u) ^ 0x8000u);
    uint16_t marker;

    desc->flags |= stack_bit;
    marker = (uint16_t)(stack_bit | seg006_current_page_id);

    seg006_hal_vm_stack_write16(seg006_vm_stack_seg, seg006_vm_stack_top, marker);
    seg006_hal_vm_stack_write16(seg006_vm_stack_seg, (uint16_t)(seg006_vm_stack_top + 2u), 0xFFFFu);
    seg006_vm_stack_top = (uint16_t)(seg006_vm_stack_top + 4u);
    if (seg006_vm_stack_top >= seg006_vm_stack_limit) {
        seg006_fatal_error_2(seg006_err_evm0004_code, seg006_err_evm0004_msg, 0x0508, 0x0005);
    }
    seg006_lock_page_block(desc);
}

/* 0x13B18 (overlay_manager_core_entry_13b18):
 * Lock a resident page's conventional memory block (twice if newly locked so
 * the caller's frame holds an extra pin count). */
void overlay_manager_core_entry_13b18(struct Seg006PageDesc *desc) {
    uint16_t blk_seg;
    struct Seg006ConvBlockHdr *blk;

    if ((desc->flags & 0x0001u) == 0) {
        return;
    }
    blk_seg = desc->backing_seg;
    if (blk_seg == 0) {
        return;
    }
    blk = seg006_hal_conv_block(blk_seg);
    if ((blk->flags & 0x04u) == 0) {
        seg007_heap_lock_block(blk_seg);
    }
    seg007_heap_lock_block(blk_seg);
}

void seg006_lock_page_block(struct Seg006PageDesc *desc) {
    overlay_manager_core_entry_13b18(desc);
}

/* 0x13B3E (overlay_manager_core_entry_13b3e):
 * Walk back over 0xFFFF pin markers on the VM stack and notify the debugger
 * callback `[CS:0x39D9]` of the resumed return frame. */
void overlay_manager_core_entry_13b3e(uint16_t vm_off) {
    struct Seg006ReturnFrame *frame;
    uint16_t page_id;
    struct Seg006PageDesc *desc = 0;
    uint16_t reloaded_seg;
    uint16_t rel;

    while (seg006_hal_vm_stack_read16(seg006_vm_stack_seg, (uint16_t)(vm_off - 2u)) == 0xFFFFu) {
        vm_off = (uint16_t)(vm_off - 4u);
    }
    vm_off = (uint16_t)(vm_off - 10u);
    frame = seg006_hal_vm_stack_frame(seg006_vm_stack_seg, vm_off);
    if (frame->page_flags == 0) {
        return;
    }
    page_id = (uint16_t)(frame->page_flags & 0x3FFFu);
    reloaded_seg = seg006_hal_reload_page_for_debug(page_id, frame->ret_seg, &desc);
    rel = (uint16_t)(frame->ret_seg - frame->old_base_seg);
    if (desc != 0 && rel < desc->para_size) {
        seg006_hal_debugger_notify((uint16_t)(reloaded_seg + rel));
    }
}

/* 0x13B75..0x13BB4:
 * Check debugger watchpoint and update LRU state for the current overlay page. */
void seg006_check_debug_and_touch_page(void) {
    uint16_t pid;

    if ((seg006_vmm_runtime_flags & 0x10u) != 0) {
        uint16_t vm_off = (uint16_t)(seg006_vm_stack_top - 10u);
        struct Seg006ReturnFrame *frame = seg006_hal_vm_stack_frame(seg006_vm_stack_seg, vm_off);
        if (frame->ret_seg == seg006_debug_watch_seg) {
            overlay_manager_core_entry_13b3e(seg006_vm_stack_top);
        }
    }

    pid = seg006_current_page_id;
    if (pid != 0) {
        uint16_t desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((pid - 1u) << 1));
        struct Seg006PageDesc *desc = seg006_hal_page_desc(desc_seg);
        if ((desc->flags & 0x0020u) == 0) {
            seg006_touch_page_lru(desc, desc_seg);
        }
    }
}

/* 0x13BB5 (overlay_manager_core_entry_13bb5):
 * Unlock a resident locked page's backing block, touching LRU when the lock
 * count drops to the unlock threshold. */
void overlay_manager_core_entry_13bb5(struct Seg006PageDesc *desc, uint16_t desc_seg) {
    uint16_t blk_seg;
    struct Seg006ConvBlockHdr *blk;

    if ((desc->flags & 0x0021u) != 0x0021u) {
        return;
    }
    blk_seg = desc->backing_seg;
    blk = seg006_hal_conv_block((uint16_t)(blk_seg - 1u));
    if (blk->lock_or_prio > 2u) {
        seg007_heap_unlock_block(blk_seg, desc->access_count);
    } else if (blk->lock_or_prio == 2u) {
        seg007_heap_unlock_block(blk_seg, desc->access_count);
        seg007_heap_unlock_block(blk_seg, desc->access_count);
        seg006_touch_page_lru(desc, desc_seg);
    } else if ((desc->flags & 0x8000u) == 0) {
        seg007_heap_unlock_block(blk_seg, desc->access_count);
        seg006_touch_page_lru(desc, desc_seg);
    }
}

void seg006_unlock_page_block(struct Seg006PageDesc *desc, uint16_t desc_seg) {
    overlay_manager_core_entry_13bb5(desc, desc_seg);
}

/* 0x13BF2..0x13C4C:
 * Pop all trailing 4-byte 0xFFFF pin markers above `min_vm_off` from the
 * internal VM stack, restoring each page's stack-active bit and unlocking it. */
void seg006_pop_page_pin_markers(uint16_t min_vm_off) {
    uint16_t vm_off = seg006_vm_stack_top;

    if (seg006_hal_vm_stack_read16(seg006_vm_stack_seg, (uint16_t)(vm_off - 2u)) != 0xFFFFu) {
        return;
    }

    while (vm_off > min_vm_off &&
           seg006_hal_vm_stack_read16(seg006_vm_stack_seg, (uint16_t)(vm_off - 2u)) == 0xFFFFu) {
        uint16_t marker = seg006_hal_vm_stack_read16(seg006_vm_stack_seg, (uint16_t)(vm_off - 4u));
        uint16_t pid = (uint16_t)(marker & 0x3FFFu);
        uint16_t desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((pid - 1u) << 1));
        struct Seg006PageDesc *desc = seg006_hal_page_desc(desc_seg);

        desc->flags ^= (uint16_t)(marker & 0x8000u);
        seg006_unlock_page_block(desc, desc_seg);

        if (vm_off < 4u) {
            seg006_hal_vmm_stack_underflow();
            return;
        }
        vm_off = (uint16_t)(vm_off - 4u);
    }

    seg006_vm_stack_top = vm_off;
}

/* 0x13C4D..0x13C64:
 * Vector the current BP frame for `seg006_current_page_id` and clear it. */
void seg006_vector_current_frame(uint16_t frame_bp) {
    seg006_install_return_thunk(frame_bp, seg006_current_page_id);
    seg006_current_page_id = 0;
}

/* =========================================================================
 * PART B: heap_alloc_block.casm (0x13C73 .. 0x15F49)
 * ========================================================================= */

/* 0x13C6B..0x13D26:
 * Evict/swap a resident overlay page out to its EMS or XMS backing pool. */
void seg006_swap_out_page(uint16_t page_desc_seg, uint16_t hdr_seg,
                          uint16_t code_seg, uint16_t data_seg) {
    struct Seg006PageDesc *desc = seg006_hal_page_desc(page_desc_seg);
    struct Seg006OverlayImageHdr *tmp_hdr;
    struct Seg006SwapPool *pool;
    uint16_t page_id;
    uint16_t pool_seg;
    uint16_t code_body_paras;
    uint16_t data_paras;

    seg006_prepare_swap_slot(hdr_seg, page_desc_seg);
    if ((desc->flags & 0x0006u) == 0) {
        return; /* Conventional-only: no EMS/XMS backing pool available. */
    }

    page_id = (uint16_t)(((page_desc_seg - seg006_page_table_seg) >> 1) + 1u);
    desc->saved_seg = desc->loaded_seg;
    pool_seg = ((desc->flags & 0x0002u) != 0) ? seg006_ems_pool_seg : seg006_xms_pool_seg;
    pool = seg006_hal_swap_pool(pool_seg);

    /* Copy 16-byte overlay header into staging paragraph (temp_hdr_seg + 1)
     * and subtract relocation-table paragraph overhead. */
    seg006_hal_far_copy_bytes((uint16_t)(seg006_temp_hdr_seg + 1u), 0, hdr_seg, 0, 16u);
    tmp_hdr = seg006_hal_overlay_hdr((uint16_t)(seg006_temp_hdr_seg + 1u));
    tmp_hdr->code_paras = (uint16_t)(tmp_hdr->code_paras - seg006_reloc_overhead_paras);
    tmp_hdr->total_paras = (uint16_t)(tmp_hdr->total_paras - seg006_reloc_overhead_paras);
    tmp_hdr->extra_relocs = 0;
    tmp_hdr->reloc_count = 0;

    /* Seek to the page's swap slot and write header (1 para), code, and data. */
    seg006_swap_seek_slot(pool, page_id);
    seg006_swap_write_paras(pool, (uint16_t)(seg006_temp_hdr_seg + 1u), 0, 1u);

    code_body_paras = (uint16_t)(tmp_hdr->code_paras - 1u);
    if (code_body_paras != 0) {
        seg006_swap_write_paras(pool, (uint16_t)(code_seg + seg006_reloc_overhead_paras),
                                0, code_body_paras);
    }

    data_paras = (uint16_t)(tmp_hdr->total_paras - tmp_hdr->code_paras);
    seg006_swap_write_paras(pool, data_seg, 0, data_paras);

    desc->flags |= 0x4000u;
}

/* 0x13D27..0x13E29:
 * Compute relocation overhead for an overlay image and reserve a swap slot in
 * either the EMS or XMS backing pool if not already assigned. */
void seg006_prepare_swap_slot(uint16_t hdr_seg, uint16_t page_desc_seg) {
    struct Seg006PageDesc *desc = seg006_hal_page_desc(page_desc_seg);
    struct Seg006OverlayImageHdr *hdr = seg006_hal_overlay_hdr(hdr_seg);
    uint16_t page_id = (uint16_t)(((page_desc_seg - seg006_page_table_seg) >> 1) + 1u);

    seg006_vmm_avail_flags &= 0xF7u;

    for (;;) {
        uint16_t reloc_paras = (uint16_t)((hdr->reloc_count + hdr->extra_relocs + 3u) >> 2);
        uint16_t payload_paras;
        uint16_t pages_needed;
        uint16_t swap_desc_seg;
        struct Seg006SwapDesc *sdesc;
        int16_t use_xms = 0;

        seg006_reloc_overhead_paras = reloc_paras;

        if ((seg006_vmm_avail_flags & 0x03u) == 0 || (desc->flags & 0x0006u) != 0) {
            return;
        }

        payload_paras = (uint16_t)(hdr->total_paras - reloc_paras);
        swap_desc_seg = (uint16_t)(seg006_swap_table_seg + ((page_desc_seg - seg006_page_table_seg) >> 1));
        sdesc = seg006_hal_swap_desc(swap_desc_seg);
        sdesc->para_count = payload_paras;

        /* Convert paragraphs to 16KB (0x400-paragraph) pages, rounded up. */
        pages_needed = (uint16_t)((uint16_t)(payload_paras + 0x03FFu) >> 10);

        if ((seg006_vmm_avail_flags & 0x01u) == 0) {
            use_xms = 1;
        } else if ((seg006_vmm_avail_flags & 0x02u) != 0 && (desc->flags & 0x0400u) != 0) {
            use_xms = 1;
        } else {
            struct Seg006SwapPool *ems = seg006_hal_swap_pool(seg006_ems_pool_seg);
            if (pages_needed > ems->total_pages) {
                use_xms = 1;
            } else if ((desc->flags & 0x0200u) == 0) {
                uint16_t ems_avail = (uint16_t)(ems->total_pages + ems->free_pages - ems->reserved_04);
                if (pages_needed > ems_avail && (seg006_vmm_avail_flags & 0x02u) != 0) {
                    struct Seg006SwapPool *xms = seg006_hal_swap_pool(seg006_xms_pool_seg);
                    int16_t diff = (int16_t)(ems_avail - xms->free_pages - xms->total_pages + xms->reserved_04);
                    if (diff < 0) {
                        use_xms = 1;
                    }
                }
            }
        }

        if (!use_xms) {
            struct Seg006SwapPool *ems = seg006_hal_swap_pool(seg006_ems_pool_seg);
            if (seg006_swap_alloc_pages(ems, page_id)) {
                return;
            }
        } else {
            struct Seg006SwapPool *xms;
            if ((seg006_vmm_avail_flags & 0x02u) == 0) {
                return;
            }
            xms = seg006_hal_swap_pool(seg006_xms_pool_seg);
            if (pages_needed > xms->total_pages) {
                return;
            }
            if (seg006_swap_alloc_pages(xms, page_id)) {
                return;
            }
        }

        /* Retry once unless bit3 (0x08) marks a repeated internal fault. */
        if ((seg006_vmm_avail_flags & 0x08u) != 0) {
            seg006_fatal_error_2(seg006_err_evm0007_code, seg006_err_evm0007_msg, 0x050A, 0x0006);
            return;
        }
    }
}

/* 0x13E2A..0x13F28:
 * Update LRU / eviction priority for an overlay page on access or return. */
void seg006_touch_page_lru(struct Seg006PageDesc *desc, uint16_t desc_seg) {
    if ((desc->flags & 0x3800u) == 0) {
        return;
    }

    if ((desc->flags & 0x2000u) != 0) {
        /* High-priority resident page: boost conventional block priority. */
        if ((desc->flags & 0x0001u) != 0 && desc->backing_seg != 0) {
            struct Seg006ConvBlockHdr *blk = seg006_hal_conv_block((uint16_t)(desc->backing_seg - 1u));
            if ((blk->flags & 0x04u) == 0) {
                blk->lock_or_prio = 0x1000u;
                seg007_heap_boost_priority(desc->backing_seg);
            }
        }
        return;
    }

    if ((desc->flags & 0x0800u) != 0) {
        if ((desc->flags & 0x0006u) != 0) {
            /* Move swap descriptor to the tail (most evictable / accessed end). */
            uint16_t pool_seg = ((desc->flags & 0x0002u) != 0)
                                    ? seg006_ems_pool_seg
                                    : seg006_xms_pool_seg;
            struct Seg006SwapPool *pool = seg006_hal_swap_pool(pool_seg);
            uint16_t sseg = (uint16_t)(seg006_swap_table_seg +
                                       ((desc_seg - seg006_page_table_seg) >> 1));
            if (sseg != pool->lru_tail) {
                struct Seg006SwapDesc *sd = seg006_hal_swap_desc(sseg);
                uint16_t next_s = sd->lru_next;
                uint16_t prev_s = sd->lru_prev;
                uint16_t old_tail = pool->lru_tail;

                seg006_hal_swap_desc(next_s)->lru_prev = prev_s;
                if (prev_s != 0) {
                    seg006_hal_swap_desc(prev_s)->lru_next = next_s;
                } else {
                    pool->mru_head = next_s;
                }
                pool->lru_tail = sseg;
                sd->lru_next = 0;
                sd->lru_prev = old_tail;
                seg006_hal_swap_desc(old_tail)->lru_next = sseg;
            }
        } else {
            desc->flags |= 0x0800u;
        }
    }

    desc->access_count = 0;
    if ((desc->flags & 0x0001u) != 0 && (desc->flags & 0x0020u) == 0 && desc->backing_seg != 0) {
        seg007_heap_move_to_lru_tail(desc->backing_seg);
    }
}

/* 0x13F29..0x13F44:
 * Apply `count` segment relocation fixups starting at `relocs[start_index]`. */
void seg006_apply_relocations(const struct Seg006RelocEntry *relocs, uint16_t start_index,
                              uint16_t count, uint16_t base_seg, uint16_t seg_delta) {
    uint16_t i;
    for (i = 0; i < count; ++i) {
        const struct Seg006RelocEntry *e = &relocs[start_index + i];
        uint16_t target_seg = (uint16_t)(base_seg + e->seg_offset);
        uint16_t cur = seg006_hal_far_read16(target_seg, e->offset);
        seg006_hal_far_write16(target_seg, e->offset, (uint16_t)(cur + seg_delta));
    }
}

/* 0x13F45..0x14011:
 * Allocate conventional memory for loading the overlay described by
 * `seg006_current_page_desc_seg` and its staged header at `seg006_temp_hdr_seg`. */
void seg006_alloc_overlay_memory(void) {
    struct Seg006OverlayImageHdr *hdr = seg006_hal_overlay_hdr(seg006_temp_hdr_seg);
    uint16_t desc_seg = seg006_current_page_desc_seg;
    struct Seg006PageDesc *desc = seg006_hal_page_desc(desc_seg);
    uint16_t page_id = (uint16_t)(((desc_seg - seg006_page_table_seg) >> 1) + 1u);
    uint16_t total_paras = hdr->total_paras;
    uint16_t data_paras = (uint16_t)(total_paras - hdr->code_paras);
    uint16_t prio = (uint16_t)((desc->access_count >> 1) + 1u);
    int16_t ok = 0;

    desc->access_count = prio;

    if ((desc->flags & 0x4000u) == 0) {
        /* First-time load: allocate one contiguous block for code + data. */
        uint16_t blk = seg007_heap_alloc(total_paras, page_id, prio, &ok);
        if (!ok) {
            seg006_fatal_error_2(seg006_err_evm0008_code, seg006_err_evm0008_msg, 0x050B, 0x0006);
            return;
        }
        desc->backing_seg = blk;
        seg006_load_code_seg = (uint16_t)(blk + 1u);
        seg006_load_data_seg = (uint16_t)(blk + hdr->code_paras);
        return;
    }

    /* Reload of previously swapped page: allocate data block, then optional code block. */
    {
        uint16_t data_blk;
        if ((desc->flags & 0x0020u) != 0) {
            data_blk = seg007_heap_alloc_pinned(data_paras, page_id, &ok);
        } else {
            data_blk = seg007_heap_alloc(data_paras, page_id, prio, &ok);
        }
        if (!ok) {
            seg006_fatal_error_2(seg006_err_evm0008_code, seg006_err_evm0008_msg, 0x050B, 0x0006);
            return;
        }
        seg006_load_data_seg = data_blk;
        desc->backing_seg = data_blk;

        if (hdr->code_paras > 1u) {
            uint16_t code_blk = seg007_heap_alloc((uint16_t)(hdr->code_paras - 1u), 0u, 0u, &ok);
            if (!ok || (desc->flags & 0x0001u) == 0) {
                seg006_fatal_error_2(seg006_err_evm0008_code, seg006_err_evm0008_msg, 0x050B, 0x0006);
                return;
            }
            seg006_load_code_seg = code_blk;
        }
    }
}

/* 0x14012..0x14094:
 * Read `para_count` paragraphs from the open VM/EXE file handle into
 * `(dest_seg:dest_off)`, chunking across 64KB boundaries with 2KB initial
 * alignment. Aborts with evm0003 on DOS read failure. */
void seg006_read_exe_paragraphs(uint16_t dest_seg, uint16_t dest_off, uint16_t para_count) {
    uint32_t remaining = ((uint32_t)para_count) << 4;
    uint16_t cur_seg = dest_seg;
    uint16_t cur_off = dest_off;
    int16_t first_chunk = 1;

    while (remaining != 0) {
        uint16_t chunk;
        if (remaining > 0xFFFFu) {
            if (first_chunk) {
                uint32_t cur_pos = seg006_hal_dos_seek_cur(seg006_vm_file_handle, 0);
                chunk = (uint16_t)(~((uint16_t)((cur_pos - 1u) & 0x07FFu)));
            } else {
                chunk = 0xF800u;
            }
        } else {
            chunk = (uint16_t)remaining;
        }
        first_chunk = 0;

        if (!seg006_hal_dos_read_to_seg(seg006_vm_file_handle, cur_seg, cur_off, chunk)) {
            seg006_fatal_file_error(seg006_err_evm0003_code, seg006_err_evm0003_msg, 0x0500, 0x013F);
            return;
        }

        cur_off = (uint16_t)(cur_off + (chunk & 0x000Fu));
        cur_seg = (uint16_t)(cur_seg + ((uint16_t)(chunk - (chunk & 0x000Fu)) >> 4));
        remaining -= chunk;
    }
}

/* 0x14150 (heap_alloc_block_entry_14150):
 * Compare an IVT interrupt vector entry at `0000:ivt_off` against the target vector. */
int16_t heap_alloc_block_entry_14150(uint16_t ivt_off) {
    uint16_t off = seg006_hal_far_read16(0u, ivt_off);
    uint16_t seg = seg006_hal_far_read16(0u, (uint16_t)(ivt_off + 2u));
    return seg006_target_matches_vector(off, seg);
}

/* 0x14217..0x14248:
 * Evaluate register-direct `CALL r16` target from saved caller frame registers. */
static void seg006_eval_modrm_reg(uint8_t modrm, const struct Seg006CallFrameRegs *frame) {
    int8_t off = seg006_reg_frame_offsets[modrm & 0x07u];
    uint16_t reg_val = 0;

    if (off >= 0) {
        reg_val = seg006_hal_ss_read16((uint16_t)(seg006_hal_get_bp() + (uint16_t)off));
    }
    (void)frame;
    seg006_cand1_off = reg_val;
    seg006_cand1_seg = seg006_target_vec_seg;
    seg006_cand2_off = 0;
    seg006_cand2_seg = 0xFFFFu;
}

/* 0x14249 (heap_alloc_block_entry_14249):
 * Compute 16-bit ModRM effective address (`seg006_ea_offset`, `seg006_ea_segment`)
 * from base + index registers in the caller's saved frame. */
void heap_alloc_block_entry_14249(uint8_t modrm, uint16_t bp_off) {
    uint8_t rm = (uint8_t)(modrm & 0x07u);
    int8_t base_off = seg006_rm_base_offsets[rm];
    int8_t idx_off = seg006_rm_index_offsets[rm];

    if (base_off >= 0) {
        seg006_ea_offset = (uint16_t)(seg006_ea_offset +
                                      seg006_hal_ss_read16((uint16_t)(bp_off + (uint16_t)base_off)));
    }
    if (idx_off >= 0) {
        seg006_ea_offset = (uint16_t)(seg006_ea_offset +
                                      seg006_hal_ss_read16((uint16_t)(bp_off + (uint16_t)idx_off)));
    }
    /* [BP+SI], [BP+DI], and [BP+disp] default to SS. */
    if (rm == 2u || rm == 3u || rm == 6u) {
        seg006_ea_segment = seg006_hal_get_ss();
    }
}

/* 0x142FC..0x14323:
 * Read a 16-bit near or 32-bit far call target from `(seg006_ea_segment:seg006_ea_offset)`. */
static void seg006_load_indirect_target(uint8_t modrm, uint16_t *out_off, uint16_t *out_seg) {
    *out_off = seg006_hal_far_read16(seg006_ea_segment, seg006_ea_offset);
    if ((modrm & 0x08u) != 0) {
        *out_seg = seg006_hal_far_read16(seg006_ea_segment, (uint16_t)(seg006_ea_offset + 2u));
    } else {
        *out_seg = seg006_target_vec_seg;
    }
}

/* 0x14294..0x142FB:
 * Load default indirect target into candidate 1, then check for a segment
 * override prefix (`ES:`/`CS:`/`SS:`/`DS:`) and load alternate target into candidate 2. */
static void seg006_eval_seg_override_and_load(uint16_t code_seg, uint16_t code_off,
                                              int16_t instr_rel, uint8_t modrm,
                                              const struct Seg006CallFrameRegs *frame) {
    uint8_t prefix;

    seg006_load_indirect_target(modrm, &seg006_cand1_off, &seg006_cand1_seg);
    seg006_cand2_off = 0;
    seg006_cand2_seg = 0xFFFFu;

    prefix = seg006_hal_far_read8(code_seg, (uint16_t)(code_off + (uint16_t)instr_rel - 1u));
    if ((prefix & 0xE7u) != 0x26u) {
        return;
    }
    switch (prefix & 0x18u) {
    case 0x00u: /* ES: */
        seg006_ea_segment = frame->saved_es;
        break;
    case 0x08u: /* CS: */
        seg006_ea_segment = ((modrm & 0x08u) != 0) ? frame->ret_seg : seg006_target_vec_seg;
        break;
    case 0x10u: /* SS: */
        seg006_ea_segment = seg006_hal_get_ss();
        break;
    default:    /* DS: */
        seg006_ea_segment = frame->saved_ds;
        break;
    }
    seg006_load_indirect_target(modrm, &seg006_cand2_off, &seg006_cand2_seg);
}

/* 0x14324..0x143F1:
 * Return 1 if `(off, seg)` matches the active VMM vector `(seg006_target_call_off,
 * seg006_target_vec_seg)`, following chains of `JMP FAR` (`0xEA`), `CALL` stubs,
 * and compiler stack-switch thunks. */
int16_t seg006_target_matches_vector(uint16_t off, uint16_t seg) {
    uint16_t cur_off = off;
    uint16_t cur_seg = seg;
    uint16_t depth;

    for (depth = 0; depth < 16u; ++depth) {
        uint8_t op;
        if (cur_seg == 0 && cur_off == 0) {
            return 0;
        }
        if (cur_off == seg006_target_call_off && cur_seg == seg006_target_vec_seg) {
            return 1;
        }

        op = seg006_hal_far_read8(cur_seg, cur_off);
        if (op == 0x9Au) {
            cur_off = (uint16_t)(cur_off + 5u);
            op = seg006_hal_far_read8(cur_seg, cur_off);
        } else if (op == 0xE8u) {
            cur_off = (uint16_t)(cur_off + 3u);
            op = seg006_hal_far_read8(cur_seg, cur_off);
        } else {
            uint16_t w4 = seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 4u));
            if (w4 == 0x0447u) {
                uint16_t w0 = seg006_hal_far_read16(cur_seg, cur_off);
                if (w0 == 0xE389u || w0 == 0xDC8Bu) {
                    uint16_t w2 = seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 2u));
                    if (w2 == 0x8136u) {
                        cur_off = (uint16_t)(cur_off + 8u);
                        op = seg006_hal_far_read8(cur_seg, cur_off);
                    } else if (w2 == 0x8336u) {
                        cur_off = (uint16_t)(cur_off + 7u);
                        op = seg006_hal_far_read8(cur_seg, cur_off);
                    } else {
                        return 0;
                    }
                }
            } else if (w4 == 0x045Fu) {
                uint16_t w0 = seg006_hal_far_read16(cur_seg, cur_off);
                if (w0 == 0xE389u || w0 == 0xDC8Bu) {
                    uint16_t i;
                    if (seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 2u)) != 0xC436u ||
                        seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 6u)) != 0x8B26u) {
                        return 0;
                    }
                    cur_off = (uint16_t)(cur_off + 8u);
                    for (i = 0; i < 8u; ++i) {
                        if (seg006_hal_far_read8(cur_seg, cur_off) == 0x8Bu) {
                            cur_off = (uint16_t)(cur_off + 2u);
                            break;
                        }
                        cur_off = (uint16_t)(cur_off + 1u);
                    }
                    if (i == 8u ||
                        seg006_hal_far_read16(cur_seg, cur_off) != 0x0136u ||
                        seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 2u)) != 0x0447u) {
                        return 0;
                    }
                    cur_off = (uint16_t)(cur_off + 4u);
                    op = seg006_hal_far_read8(cur_seg, cur_off);
                }
            }
        }

        if (op != 0xEAu) {
            return 0;
        }
        {
            uint16_t next_off = seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 1u));
            uint16_t next_seg = seg006_hal_far_read16(cur_seg, (uint16_t)(cur_off + 3u));
            cur_off = next_off;
            cur_seg = next_seg;
        }
    }
    return 0;
}

/* 0x14164..0x14216:
 * Check whether an indirect `0xFF /2` or `0xFF /3` call instruction ends at
 * `(code_seg:ret_ip)` and targets the active vector. */
static int16_t seg006_match_indirect_ff_call(uint16_t code_seg, uint16_t ret_ip,
                                             uint16_t bp_off,
                                             const struct Seg006CallFrameRegs *frame) {
    int16_t rel;

    for (rel = -2; rel >= -4; --rel) {
        uint8_t op = seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip + (uint16_t)rel));
        uint8_t modrm;
        uint8_t mod;

        if (op != 0xFFu) {
            continue;
        }
        modrm = seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip + (uint16_t)rel + 1u));
        if ((modrm & 0x30u) != 0x10u) {
            continue;
        }
        seg006_ea_segment = frame->saved_ds;

        if ((modrm & 0xC7u) == 0x06u) {
            if (rel != -4) {
                continue;
            }
            seg006_ea_offset = seg006_hal_far_read16(code_seg, (uint16_t)(ret_ip - 2u));
            seg006_eval_seg_override_and_load(code_seg, ret_ip, rel, modrm, frame);
        } else {
            mod = (uint8_t)(modrm & 0xC0u);
            if (mod == 0xC0u) {
                if (rel != -2 || (modrm & 0x08u) != 0) {
                    continue;
                }
                seg006_eval_modrm_reg(modrm, frame);
            } else {
                if (mod == 0x00u) {
                    if (rel != -2) {
                        continue;
                    }
                    seg006_ea_offset = 0;
                } else if (mod == 0x40u) {
                    if (rel != -3) {
                        continue;
                    }
                    seg006_ea_offset = (uint16_t)(int16_t)(int8_t)seg006_hal_far_read8(
                        code_seg, (uint16_t)(ret_ip - 1u));
                } else {
                    if (rel != -4) {
                        continue;
                    }
                    seg006_ea_offset = seg006_hal_far_read16(code_seg, (uint16_t)(ret_ip - 2u));
                }
                heap_alloc_block_entry_14249(modrm, bp_off);
                seg006_eval_seg_override_and_load(code_seg, ret_ip, rel, modrm, frame);
            }
        }

        if (seg006_target_matches_vector(seg006_cand1_off, seg006_cand1_seg) ||
            seg006_target_matches_vector(seg006_cand2_off, seg006_cand2_seg)) {
            return 1;
        }
    }
    return 0;
}

/* 0x143F2 (heap_alloc_block_entry_143f2):
 * Match `ES:`-prefixed indirect call sequence (`26 8B xx ... FF /3`). */
int16_t heap_alloc_block_entry_143f2(uint16_t code_seg, uint16_t ret_ip) {
    uint16_t di = ret_ip;
    uint16_t i;

    for (i = 0; i < 4u; ++i) {
        if (seg006_hal_far_read16(code_seg, (uint16_t)(di - 5u)) == 0x8B26u) {
            uint8_t modrm = seg006_hal_far_read8(code_seg, (uint16_t)(di - 3u));
            uint16_t tail;
            if ((modrm & 0x3Fu) != 0x1Fu) {
                return 0;
            }
            if (modrm == 0x5Fu) {
                di = (uint16_t)(di + 1u);
            } else if (modrm == 0x9Fu) {
                di = (uint16_t)(di + 2u);
            } else if (modrm != 0x1Fu) {
                return 0;
            }
            tail = seg006_hal_far_read16(code_seg, (uint16_t)(di - 2u));
            if ((uint8_t)(tail >> 8) == 0xDFu) {
                return 0;
            }
            return ((tail & 0x3FFFu) == 0x1FFFu) ? 1 : 0;
        }
        di = (uint16_t)(di - 1u);
    }
    return 0;
}

/* 0x14437 (heap_alloc_block_entry_14437):
 * Match `PUSH CS / PUSH imm16 / PUSH r1 / PUSH r2 / RETF` call trampoline
 * and verify `(r1:r2)` targets the active vector. */
int16_t heap_alloc_block_entry_14437(uint16_t code_seg, uint16_t ret_ip, uint16_t bp_off) {
    uint16_t pushes;
    uint8_t r_hi;
    uint8_t r_lo;
    uint16_t target_seg;
    uint16_t target_off;

    if (seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 1u)) != 0xCBu) {
        return 0;
    }
    pushes = seg006_hal_far_read16(code_seg, (uint16_t)(ret_ip - 3u));
    if ((pushes & 0xF8F8u) != 0x5050u) {
        return 0;
    }

    if (seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 7u)) == 0x0Eu &&
        seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 6u)) == 0x68u &&
        seg006_hal_far_read16(code_seg, (uint16_t)(ret_ip - 5u)) == ret_ip) {
        /* 80186+ PUSH imm16 form */
    } else if (seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 8u)) == 0x0Eu &&
               seg006_hal_far_read16(code_seg, (uint16_t)(ret_ip - 6u)) == ret_ip) {
        uint8_t push_op = seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 4u));
        uint8_t mov_op = (uint8_t)((push_op & 0x07u) | 0xB8u);
        if ((push_op & 0xF8u) != 0x50u ||
            seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 7u)) != mov_op) {
            return 0;
        }
    } else {
        return 0;
    }

    r_hi = (uint8_t)(seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 3u)) & 0x07u);
    r_lo = (uint8_t)(seg006_hal_far_read8(code_seg, (uint16_t)(ret_ip - 2u)) & 0x07u);
    if (r_hi == 4u || r_lo == 4u) {
        return 0;
    }
    target_seg = seg006_hal_ss_read16((uint16_t)(bp_off + (uint16_t)(uint8_t)seg006_reg_frame_offsets[r_hi]));
    target_off = seg006_hal_ss_read16((uint16_t)(bp_off + (uint16_t)(uint8_t)seg006_reg_frame_offsets[r_lo]));
    return seg006_target_matches_vector(target_off, target_seg);
}

/* 0x140A2..0x1414F:
 * Verify whether the instruction immediately before the caller's return address
 * in `frame` validly invokes the active VMM vector. Returns 0 if valid, 0xFFFF
 * if unrecognized. */
uint16_t seg006_classify_call_instruction(uint16_t bp_off) {
    struct Seg006CallFrameRegs *frame = seg006_hal_call_frame(bp_off);
    uint16_t ret_seg = frame->ret_seg;
    uint16_t ret_ip = frame->ret_off;

    seg006_target_call_off = (uint16_t)(seg006_target_vec_off - 5u);

    /* Direct return from VMM thunk CS:0x1554. */
    if (ret_seg == seg006_hal_get_cs() && ret_ip == 0x1554u) {
        return 0;
    }

    /* 0x140FE: Direct FAR CALL (9A off16 seg16). */
    if (seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 5u)) == 0x9Au) {
        uint16_t off = seg006_hal_far_read16(ret_seg, (uint16_t)(ret_ip - 4u));
        uint16_t seg = seg006_hal_far_read16(ret_seg, (uint16_t)(ret_ip - 2u));
        if (seg006_target_matches_vector(off, seg)) {
            return 0;
        }
    }

    /* 0x140E8: Direct NEAR CALL (E8 rel16). */
    if (seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 3u)) == 0xE8u) {
        uint16_t target_off = (uint16_t)(seg006_hal_far_read16(ret_seg, (uint16_t)(ret_ip - 2u)) + ret_ip);
        if (seg006_target_matches_vector(target_off, ret_seg)) {
            return 0;
        }
    }

    /* 0x14164: Indirect CALL (FF /2, FF /3). */
    if (seg006_match_indirect_ff_call(ret_seg, ret_ip, bp_off, frame)) {
        return 0;
    }

    /* 0x14116: Software interrupts (INT 3 / INTO / INT imm8). */
    if (seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 1u)) == 0xCCu &&
        heap_alloc_block_entry_14150(0x000Cu)) {
        return 0;
    }
    if (seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 1u)) == 0xCEu &&
        heap_alloc_block_entry_14150(0x0010u)) {
        return 0;
    }
    if (seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 2u)) == 0xCDu) {
        uint16_t ivt_off = (uint16_t)((uint16_t)seg006_hal_far_read8(ret_seg, (uint16_t)(ret_ip - 1u)) << 2);
        if (heap_alloc_block_entry_14150(ivt_off)) {
            return 0;
        }
    }

    /* 0x14437: PUSH CS / PUSH imm16 / PUSH r1 / PUSH r2 / RETF trampoline. */
    if (heap_alloc_block_entry_14437(ret_seg, ret_ip, bp_off)) {
        return 0;
    }

    /* 0x143F2: ES:-prefixed indirect call thunk. */
    if (heap_alloc_block_entry_143f2(ret_seg, ret_ip)) {
        return 0;
    }

    return 0xFFFFu;
}

/* 0x144B3..0x144E8:
 * Age all overlay page access counters (`count = (count + 15) >> 4`). */
void seg006_decay_all_page_counters(void) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint16_t count = cfg->page_count;
    uint16_t cur = seg006_page_table_seg;
    uint16_t i;

    for (i = 0; i < count; ++i) {
        struct Seg006PageDesc *d = seg006_hal_page_desc(cur);
        d->access_count = (uint16_t)((d->access_count + 15u) >> 4);
        cur = (uint16_t)(cur + 2u);
    }
}

/* 0x144E9..0x14506:
 * Dispatch VMM runtime control flag bits (`0x08`/`0x10`/`0x20`/`0x40`). */
void seg006_dispatch_vmm_flags(uint8_t flags) {
    if ((flags & 0x08u) != 0) {
        seg006_hal_vmm_service_dispatch(0x08u);
    } else if ((flags & 0x10u) != 0) {
        seg006_hal_vmm_service_dispatch(0x10u);
    } else if ((flags & 0x20u) != 0) {
        seg006_hal_vmm_service_dispatch(0x20u);
    } else if ((flags & 0x40u) != 0) {
        seg006_hal_vmm_service_dispatch(0x40u);
    }
}

/* 0x14507..0x145F4:
 * Suspend the VMM prior to DOS EXEC or program termination: release EMS/XMS
 * pools, clear non-pinned page descriptors, free conventional & UMB blocks,
 * restore PSP top-of-memory and INT 21h vector. */
void seg006_suspend_vmm_for_exec(void) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint16_t clear_mask = 0xBF78u;

    if ((seg006_vmm_avail_flags & 0x01u) != 0) {
        seg006_swap_release_pool(seg006_hal_swap_pool(seg006_ems_pool_seg));
        seg006_cached_page_id = 0;
    }
    if ((seg006_vmm_avail_flags & 0x02u) != 0) {
        seg006_swap_release_pool(seg006_hal_swap_pool(seg006_xms_pool_seg));
    }

    if ((seg006_shutdown_flags & 0x01u) != 0 || seg006_vmm_ready_sentinel == 0) {
        uint16_t count = cfg->page_count;
        uint16_t cur = seg006_page_table_seg;
        uint16_t i;
        if ((seg006_shutdown_flags & 0x01u) == 0 && seg007_heap_locked_paras != 0) {
            clear_mask |= 0x0001u;
        }
        for (i = 0; i < count; ++i) {
            seg006_hal_page_desc(cur)->flags &= clear_mask;
            cur = (uint16_t)(cur + 2u);
        }
        if ((seg006_shutdown_flags & 0x01u) != 0 || seg007_heap_locked_paras == 0) {
            if ((seg006_vmm_avail_flags & 0x04u) != 0) {
                seg006_vmm_avail_flags &= 0xFBu;
                seg006_hal_dos_free_block(seg006_dos_block_seg);
            }
            seg006_dos_block_ptr_off = 0;
            seg006_dos_block_ptr_seg = 0;
            seg006_hal_set_psp_top_seg(seg006_psp_segment, seg006_orig_psp_top_seg);
        }
    }

    seg007_heap_release_all_arenas();

    if ((cfg->hook_flags & 0x8080u) == 0) {
        casm_cli();
        seg006_hal_far_write16(0u, 0x0084u, seg006_int21_orig_off);
        seg006_hal_far_write16(0u, 0x0086u, seg006_int21_orig_seg);
        casm_sti();
    }

    if (seg006_vmm_ready_sentinel == 0 || (seg006_shutdown_flags & 0x01u) != 0) {
        seg006_hal_vmm_close_file();
    }
    seg006_vmm_suspend_flags |= 0x06u;
}

/* 0x145F5..0x14860:
 * Resume the VMM after DOS EXEC: re-allocate conventional/UMB memory, relocate
 * pool segment pointers, re-initialize EMS/XMS swap pools, and re-hook INT 21h. */
void seg006_resume_vmm_after_exec(void) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);

    if ((seg006_vmm_avail_flags & 0x04u) == 0) {
        uint16_t max_avail = 0;
        uint16_t blk_seg;
        uint16_t final_seg;

        if (seg006_vmm_allow_umb_shrink != 0) {
            uint16_t umb_max = seg007_umb_query_max_paras();
            if (umb_max < 3u || (uint16_t)(umb_max - 3u) <= cfg->min_conv_paras) {
                seg006_vmm_allow_umb_shrink = 0;
                seg006_dos_alloc_min_paras = (uint16_t)(seg006_dos_alloc_min_paras + seg006_conv_pool_reserve_paras);
                seg006_dos_alloc_max_paras = (uint16_t)(seg006_dos_alloc_max_paras + seg006_conv_pool_reserve_paras);
                seg006_conv_pool_paras = seg006_conv_pool_reserve_paras;
            }
        }

        seg006_dos_alloc_saved_paras = seg006_dos_alloc_min_paras;
        seg006_hal_dos_alloc_paras(0xFFFFu, &max_avail);
        blk_seg = seg006_hal_dos_alloc_paras(max_avail, &max_avail);
        final_seg = blk_seg;

        if (max_avail < seg006_dos_alloc_min_paras) {
            uint16_t required_min = (uint16_t)(seg006_dos_alloc_min_paras - seg006_conv_pool_paras + cfg->min_conv_paras);
            if (required_min > max_avail) {
                seg006_vmm_runtime_flags |= 0x08u;
                seg006_fatal_error_2(seg006_err_evm0011_code, seg006_err_evm0011_msg, 0x050C, 0x0006);
                return;
            }
            seg006_conv_pool_paras = (uint16_t)(seg006_conv_pool_paras - (seg006_dos_alloc_min_paras - max_avail));
            seg006_dos_alloc_min_paras = max_avail;
        } else if (max_avail > seg006_dos_alloc_min_paras) {
            uint16_t surplus = (uint16_t)(max_avail - seg006_dos_alloc_min_paras);
            uint16_t grow_room = (uint16_t)(seg006_dos_alloc_max_paras - seg006_dos_alloc_min_paras);
            if (grow_room != 0) {
                uint16_t add_p = (surplus <= grow_room) ? surplus : grow_room;
                seg006_conv_pool_paras = (uint16_t)(seg006_conv_pool_paras + add_p);
                seg006_dos_alloc_min_paras = (uint16_t)(seg006_dos_alloc_min_paras + add_p);
                surplus = (uint16_t)(surplus - add_p);
            }
            if (surplus != 0) {
                /* Shrink leading block and re-allocate pool at top of conventional RAM. */
                seg006_hal_dos_resize_block(blk_seg, (uint16_t)(surplus - 1u));
                final_seg = seg006_hal_dos_alloc_paras(seg006_dos_alloc_min_paras, &max_avail);
                seg006_hal_dos_resize_block(blk_seg, 1u);
                seg006_hal_dos_free_block(blk_seg);
            }
        }

        seg006_dos_block_ptr_off = 0x39C3u;
        seg006_dos_block_ptr_seg = seg006_hal_get_cs();
        {
            uint16_t delta = (uint16_t)(final_seg - seg006_dos_block_seg);
            seg006_dos_block_seg = final_seg;
            if ((uint16_t)(final_seg - 1u) < seg006_hal_get_psp_top_seg(seg006_psp_segment)) {
                seg006_hal_set_psp_top_seg(seg006_psp_segment, (uint16_t)(final_seg - 1u));
            }
            seg006_swap_table_seg = (uint16_t)(seg006_swap_table_seg + delta);
            seg006_ems_pool_seg = (uint16_t)(seg006_ems_pool_seg + delta);
            seg006_xms_pool_seg = (uint16_t)(seg006_xms_pool_seg + delta);
            seg006_conv_pool_base_seg = (uint16_t)(seg006_conv_pool_base_seg + delta);
            seg006_exec_tbl_b_seg = (uint16_t)(seg006_exec_tbl_b_seg + delta);
            seg006_exec_tbl_a_seg = (uint16_t)(seg006_exec_tbl_a_seg + delta);
            seg006_exec_reloc_delta = delta;
        }

        seg006_saved_total_arena_paras = seg007_heap_total_arena_paras;
        seg006_saved_umb_arena_paras = seg007_heap_umb_arena_paras;

        seg007_heap_init(seg006_conv_pool_base_seg, seg006_conv_pool_paras,
                         seg006_page_table_seg, 1u, 1u);

        if (seg006_dos_alloc_saved_paras < seg006_dos_alloc_min_paras) {
            seg006_hal_vmm_notify_exec_shrink(
                (uint16_t)(seg006_dos_alloc_saved_paras - seg006_dos_alloc_min_paras));
        }

        if (cfg->extra_arenas_en != 0) {
            seg007_heap_alloc_umb_arenas(seg006_saved_umb_arena_paras, cfg->extra_min_paras);
            seg007_heap_alloc_conv_arenas(
                (uint16_t)(seg006_saved_total_arena_paras - seg006_saved_umb_arena_paras),
                cfg->extra_min_paras);
        }
        seg006_vmm_avail_flags |= 0x04u;
    }

    if ((seg006_vmm_suspend_flags & 0x02u) != 0) {
        if ((seg006_vmm_avail_flags & 0x01u) != 0) {
            seg006_swap_init_pool(seg006_hal_swap_pool(seg006_ems_pool_seg),
                                  seg006_ems_target_pages, 1u);
        }
        if ((seg006_vmm_avail_flags & 0x02u) != 0) {
            seg006_swap_init_pool(seg006_hal_swap_pool(seg006_xms_pool_seg),
                                  seg006_xms_target_pages, 0u);
        }
    } else if ((seg006_vmm_avail_flags & 0x03u) != 0) {
        /* Relocate segment pointers inside swap descriptors after block move. */
        uint16_t delta = seg006_exec_reloc_delta;
        uint16_t count = cfg->page_count;
        uint16_t cur = seg006_swap_table_seg;
        uint16_t i;
        for (i = 0; i < count; ++i) {
            struct Seg006SwapDesc *sd = seg006_hal_swap_desc(cur);
            overlay_manager_core_entry_1345e(&sd->next_slot, delta);
            overlay_manager_core_entry_1345e(&sd->prev_slot, delta);
            overlay_manager_core_entry_1345e(&sd->lru_prev, delta);
            overlay_manager_core_entry_1345e(&sd->lru_next, delta);
            cur = (uint16_t)(cur + 1u);
        }
    }

    if ((cfg->hook_flags & 0x8080u) == 0) {
        seg006_hal_dos_set_vec(0x21u, seg006_hal_get_cs(), 0x0574u);
    }
    seg006_vmm_suspend_flags &= 0xF9u;
}

/* 0x14861..0x148A4:
 * Fatal error helpers populating 2-string or 3-string error message arrays. */
void seg006_fatal_error_2(const uint8_t *code_str, const uint8_t *msg_str,
                          uint16_t err_code, uint16_t err_flags) {
    seg006_error_msg_vec[0] = code_str;
    seg006_error_msg_vec[1] = msg_str;
    seg006_error_msg_vec[2] = 0;
    seg006_hal_fatal_exit(seg006_error_msg_vec, err_code, err_flags);
}

void seg006_fatal_error_3(const uint8_t *code_str, const uint8_t *msg_str,
                          const uint8_t *hint_str, uint16_t err_code, uint16_t err_flags) {
    seg006_error_msg_vec[0] = code_str;
    seg006_error_msg_vec[1] = msg_str;
    seg006_error_msg_vec[2] = hint_str;
    seg006_error_msg_vec[3] = 0;
    seg006_hal_fatal_exit(seg006_error_msg_vec, err_code, err_flags);
}

/* 0x148A9..0x14945:
 * Format diagnostic detail line for a vectored call fault and return pointer
 * to the formatted message buffer. */
uint8_t *seg006_format_vectored_call_info(void) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint16_t vec_seg = seg006_target_vec_seg;
    uint16_t vec_off = (uint16_t)(seg006_target_vec_off + 5u);
    uint16_t target_off = seg006_hal_far_read16(vec_seg, (uint16_t)(vec_off - 4u));
    uint16_t target_seg_off = seg006_hal_far_read16(vec_seg, (uint16_t)(vec_off + 2u));
    uint16_t raw_page = seg006_hal_far_read16(vec_seg, vec_off);
    uint16_t page_id = (uint16_t)(raw_page & 0x3FFFu);
    struct Seg006PageDesc *desc = seg006_hal_page_desc(
        (uint16_t)(seg006_page_table_seg + (uint16_t)((page_id - 1u) << 1)));
    uint16_t caller_sp = seg006_caller_frame_sp;
    uint16_t map_seg;
    uint16_t map_off;
    uint16_t i;

    for (i = 0; i < sizeof(seg006_vec_call_template); ++i) {
        seg006_vec_call_msg_buf[i] = seg006_vec_call_template[i];
    }

    seg006_vec_map_fallback_flag = 0;
    seg006_format_hex16(&seg006_vec_call_msg_buf[0x31], target_off);
    if ((desc->flags & 0x0040u) == 0) {
        target_seg_off = 0;
    }
    seg006_format_hex16(&seg006_vec_call_msg_buf[0x2C], target_seg_off);
    seg006_format_hex16(&seg006_vec_call_msg_buf[0x18], desc->page_num);

    map_seg = (uint16_t)(seg006_hal_ss_read16((uint16_t)(caller_sp + 2u)) - cfg->base_load_seg);
    if (map_seg >= cfg->exe_seg_span) {
        map_seg = (uint16_t)(map_seg + cfg->base_load_seg);
        seg006_vec_map_fallback_flag = 0xFFu;
    }
    seg006_format_hex16(&seg006_vec_call_msg_buf[0x54], map_seg);

    map_off = (uint16_t)(seg006_hal_ss_read16(caller_sp) - 5u);
    seg006_format_hex16(&seg006_vec_call_msg_buf[0x59], map_off);

    /* If map_seg fell outside EXE span, strip "map " from the message. */
    if (seg006_vec_map_fallback_flag != 0) {
        for (i = 0; i < 21u; ++i) {
            seg006_vec_call_msg_buf[0x48u + i] = seg006_vec_call_msg_buf[0x4Cu + i];
        }
    }
    return seg006_vec_call_msg_buf;
}

/* 0x149A8..0x149DD:
 * Copy the VM filename and invoke the fatal error handler with a file message. */
void seg006_fatal_file_error(const uint8_t *code_str, const uint8_t *msg_str,
                             uint16_t err_code, uint16_t err_flags) {
    seg006_hal_copy_vm_filename(seg006_vm_filename_copy, (uint16_t)(seg006_vm_filename_off + 1u));
    seg006_file_err_vec[0] = code_str;
    seg006_file_err_vec[1] = msg_str;
    seg006_file_err_vec[2] = seg006_vm_filename_copy;
    seg006_file_err_vec[3] = seg006_str_file_suffix;
    seg006_file_err_vec[4] = 0;
    seg006_hal_fatal_exit(seg006_file_err_vec, err_code, err_flags);
}

/* 0x149ED..0x14A20:
 * Format `seg:off` and 1-based page number into an error message template
 * ("xxxx:xxxx in Page xxxxH"). */
void seg006_format_vector_location(uint8_t *dst, uint16_t off, uint16_t seg, uint16_t page_id) {
    uint16_t display_seg = seg;
    uint16_t page_num = 1u;

    if (page_id == 0) {
        struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
        display_seg = (uint16_t)(display_seg - cfg->base_load_seg);
    } else {
        uint16_t desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)((page_id - 1u) << 1));
        page_num = seg006_hal_page_desc(desc_seg)->page_num;
    }

    seg006_format_hex16(dst, display_seg);
    seg006_format_hex16(&dst[5], off);
    seg006_format_hex16(&dst[18], page_num);
}

/* 0x14AE2..0x14B9D:
 * Locate and open the VM executable file (`VICEROY.EXE`), probing the DOS 3+
 * program path first for `.EXE` files, then falling back to `"C,P,EPATH,A"`. */
int16_t seg006_open_vm_file(uint8_t *filename_buf, uint16_t *out_handle) {
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint8_t resolved[128];
    uint16_t len = 0;
    uint16_t i;

    while (len < 127u && filename_buf[len] != 0) {
        ++len;
    }

    if ((cfg->open_flags & 0x0020u) == 0 && len >= 4u) {
        uint8_t c0 = filename_buf[len - 4u];
        uint8_t c1 = (uint8_t)(filename_buf[len - 3u] | 0x20u);
        uint8_t c2 = (uint8_t)(filename_buf[len - 2u] | 0x20u);
        uint8_t c3 = (uint8_t)(filename_buf[len - 1u] | 0x20u);
        if (c0 == '.' && c1 == 'e' && c2 == 'x' && c3 == 'e') {
            uint16_t dir_len = 0;
            if (seg007_get_program_path(seg006_psp_segment, resolved, &dir_len)) {
                if (dir_len != 0xFFFFu) {
                    if (seg006_hal_dos_open_file(resolved, seg006_vm_open_mode, out_handle)) {
                        for (i = 0; i < 128u; ++i) {
                            filename_buf[i] = resolved[i];
                            if (resolved[i] == 0) {
                                break;
                            }
                        }
                        return 1;
                    }
                } else {
                    for (i = 0; i < 128u; ++i) {
                        filename_buf[i] = resolved[i];
                        if (resolved[i] == 0) {
                            break;
                        }
                    }
                }
            }
        }
    }

    if (seg007_search_file_on_path(seg006_psp_segment, seg006_str_search_order,
                                   filename_buf, seg006_vm_open_mode,
                                   resolved, out_handle)) {
        for (i = 0; i < 128u; ++i) {
            filename_buf[i] = resolved[i];
            if (resolved[i] == 0) {
                break;
            }
        }
        return 1;
    }
    return 0;
}

/* 0x14E6B..0x14FA1:
 * Initialize an EMS (`is_ems != 0`) or XMS (`is_ems == 0`) swap pool and build
 * its free 16KB page singly-linked list. Returns 1 on success, 0 on failure. */
int16_t seg006_swap_init_pool(struct Seg006SwapPool *pool, uint16_t requested_pages,
                              uint8_t is_ems) {
    uint16_t alloc_pages = requested_pages;
    uint16_t i;

    pool->flags = is_ems;
    seg006_swap_alloc_retry_flag = 0xFFu;

    if (is_ems != 0) {
        if (!seg006_ems_init_hardware()) {
            return 0;
        }
        for (;;) {
            uint16_t bx = 0;
            uint16_t cx = 0;
            uint16_t dx = 0;
            uint8_t status;

            seg006_ems_call(0x4200u, &bx, &cx, &dx, 0); /* Get unallocated page count */
            if (bx < alloc_pages) {
                alloc_pages = bx;
            }
            if (alloc_pages == 0) {
                return 0;
            }
            bx = alloc_pages;
            status = seg006_hal_ems_call(0x4300u, &bx, &cx, &dx, 0); /* Allocate pages */
            if (status == 0) {
                seg006_ems_handle = dx;
                seg006_ems_handle_ptr_off = 0x4E96u;
                seg006_ems_handle_ptr_seg = seg006_hal_get_cs();
                break;
            }
            if (seg006_swap_alloc_retry_flag == 0) {
                return 0;
            }
            seg006_swap_alloc_retry_flag = 0;
        }
    } else {
        if (!seg006_xms_probe_driver()) {
            return 0;
        }
        for (;;) {
            uint16_t bx = 0;
            uint16_t dx = 0;
            uint16_t avail_kb = seg006_hal_xms_call(0x0800u, &bx, &dx, 0);
            uint16_t avail_pages;
            uint16_t res;

            if ((uint8_t)bx == 0xA0u) {
                avail_kb = 0;
            }
            avail_pages = (uint16_t)(avail_kb >> 4);
            if (avail_pages < alloc_pages) {
                alloc_pages = avail_pages;
            }
            if (alloc_pages == 0) {
                return 0;
            }
            dx = (uint16_t)(alloc_pages << 4); /* 16KB pages -> KB */
            res = seg006_hal_xms_call(0x0900u, &bx, &dx, 0);
            if (res == 1u) {
                seg006_xms_handle = dx;
                seg006_xms_handle_ptr_off = 0x4E8Cu;
                seg006_xms_handle_ptr_seg = seg006_hal_get_cs();
                break;
            }
            if (seg006_swap_alloc_retry_flag == 0) {
                return 0;
            }
            seg006_swap_alloc_retry_flag = 0;
        }
    }

    /* Populate free page link list: 0 -> 1 -> 2 -> ... -> (alloc_pages - 1) -> 0xFFFF. */
    for (i = 0; i + 1u < alloc_pages; ++i) {
        pool->page_links[i] = (uint16_t)(i + 1u);
    }
    pool->page_links[alloc_pages - 1u] = 0xFFFFu;

    pool->total_pages = alloc_pages;
    pool->reserved_04 = alloc_pages;
    pool->free_pages = alloc_pages;
    pool->free_page_head = 0;
    pool->max_mid_slack = 0;
    pool->max_head_slack = 0;
    pool->max_tail_slack = 0;
    pool->lru_tail = 0;
    pool->mru_head = 0;
    return 1;
}

/* 0x14FA2..0x15015:
 * Release EMS or XMS backing memory handle and restore INT 67h if EMS. */
void seg006_swap_release_pool(struct Seg006SwapPool *pool) {
    uint16_t bx = 0;
    uint16_t cx = 0;
    uint16_t dx;

    if ((pool->flags & 0x01u) != 0) {
        dx = seg006_ems_handle;
        for (;;) {
            uint8_t status = seg006_hal_ems_call(0x4500u, &bx, &cx, &dx, 0);
            if (status == 0x86u) {
                /* Context still saved on handle: restore before freeing. */
                seg006_hal_ems_call(0x4800u, &bx, &cx, &dx, 0);
                continue;
            }
            break;
        }
        seg006_ems_handle = 0;
        seg006_ems_handle_ptr_off = 0;
        seg006_ems_handle_ptr_seg = 0;
        seg006_hal_dos_set_vec(0x67u, seg006_int67_orig_seg, seg006_int67_orig_off);
    } else {
        dx = seg006_xms_handle;
        seg006_hal_xms_call(0x0A00u, &bx, &dx, 0);
        seg006_xms_handle_ptr_off = 0;
        seg006_xms_handle_ptr_seg = 0;
    }
}

/* 0x15016..0x15086:
 * Test whether the selected slot (`seg006_sel_page_count`, `seg006_sel_tail_paras`)
 * fits in `pool` without eviction. Returns 1 if it fits, 0 if eviction or slack
 * recomputation is needed (`*out_recompute_slack` set when dirty slack bits apply). */
static int16_t seg006_swap_check_fit(const struct Seg006SwapPool *pool,
                                     int16_t *out_recompute_slack) {
    uint16_t pages = seg006_sel_page_count;
    uint16_t tail = seg006_sel_tail_paras;

    *out_recompute_slack = 0;

    if (pages == 0 || pages <= pool->free_pages) {
        return 1;
    }
    if (pages == 1u) {
        if (tail <= pool->max_mid_slack ||
            tail <= pool->max_tail_slack ||
            tail <= pool->max_head_slack ||
            pool->free_pages != 0) {
            return 1;
        }
        *out_recompute_slack = ((pool->flags & 0x0Eu) != 0) ? 1 : 0;
        return 0;
    }

    /* Multi-page request: need (pages - 1) full pages or slack across 2 edges. */
    if ((uint16_t)(pages - 1u) == pool->free_pages) {
        if (tail <= pool->max_head_slack || tail <= pool->max_tail_slack) {
            return 1;
        }
        *out_recompute_slack = ((pool->flags & 0x0Cu) != 0) ? 1 : 0;
        return 0;
    }
    if ((uint16_t)(pages - 2u) == pool->free_pages) {
        if ((uint16_t)(pool->max_head_slack + pool->max_tail_slack) >= (uint16_t)(tail + 0x0400u)) {
            return 1;
        }
        *out_recompute_slack = ((pool->flags & 0x0Cu) != 0) ? 1 : 0;
        return 0;
    }
    return 0;
}

/* 0x15087 (heap_alloc_block_entry_15087):
 * Recompute max head, middle, and tail free slack across all slots in `pool`. */
void heap_alloc_block_entry_15087(struct Seg006SwapPool *pool) {
    uint16_t cur;

    if ((pool->flags & 0x0Eu) == 0) {
        return;
    }

    cur = pool->lru_tail;
    while (cur != 0) {
        struct Seg006SwapDesc *sd = seg006_hal_swap_desc(cur);
        if ((pool->flags & 0x04u) != 0 && sd->prev_slot == 0) {
            if (sd->start_offset > pool->max_head_slack) {
                pool->max_head_slack = sd->start_offset;
                pool->max_head_slot = cur;
            }
        }
        if ((pool->flags & 0x0Au) != 0) {
            if (sd->next_slot != 0) {
                if (sd->free_tail > pool->max_mid_slack) {
                    pool->max_mid_slack = sd->free_tail;
                    pool->max_mid_slot = cur;
                }
            } else {
                if (sd->free_tail > pool->max_mid_slack) {
                    pool->max_tail_slack = sd->free_tail;
                    pool->max_tail_slot = cur;
                }
            }
        }
        cur = sd->lru_prev;
    }

    pool->flags &= 0xF1u;
}

/* 0x150FF..0x15121:
 * Position the pool's streaming cursor at the start of overlay `page_id`. */
void seg006_swap_seek_slot(struct Seg006SwapPool *pool, uint16_t page_id) {
    uint16_t sseg = (uint16_t)(seg006_swap_table_seg + (page_id - 1u));
    struct Seg006SwapDesc *sd = seg006_hal_swap_desc(sseg);

    pool->cur_offset = sd->start_offset;
    pool->cur_page = sd->first_page;
    pool->cur_remaining = sd->para_count;
}

/* 0x15122 (heap_alloc_block_entry_15122):
 * Stream `para_count` paragraphs from `pool` into conventional `(dst_seg:dst_off)`.
 * Returns 1 on full read, 0 if request exceeded remaining paragraphs. */
int16_t heap_alloc_block_entry_15122(struct Seg006SwapPool *pool, uint16_t dst_seg,
                                     uint16_t dst_off, uint16_t para_count) {
    uint16_t cur_seg = dst_seg;
    uint16_t rem;
    uint16_t cur_off;
    uint16_t cur_pg;

    if (para_count > pool->cur_remaining) {
        heap_alloc_block_entry_15122(pool, dst_seg, dst_off, pool->cur_remaining);
        return 0;
    }

    seg006_ems_save_page_map(pool);
    cur_pg = pool->cur_page;
    cur_off = pool->cur_offset;
    rem = para_count;

    while (rem != 0) {
        uint16_t page_avail = (uint16_t)(0x0400u - cur_off);
        uint16_t chunk = (rem < page_avail) ? rem : page_avail;
        seg006_swap_transfer_from_pool(pool, &cur_seg, dst_off, &cur_off, &cur_pg, chunk);
        rem = (uint16_t)(rem - chunk);
    }

    pool->cur_page = cur_pg;
    pool->cur_offset = cur_off;
    seg006_ems_restore_page_map(pool);
    pool->cur_remaining = (uint16_t)(pool->cur_remaining - para_count);
    return 1;
}

/* 0x1516C..0x151B5:
 * Stream `para_count` paragraphs from conventional `(src_seg:src_off)` into `pool`. */
int16_t seg006_swap_write_paras(struct Seg006SwapPool *pool, uint16_t src_seg,
                                uint16_t src_off, uint16_t para_count) {
    uint16_t cur_seg = src_seg;
    uint16_t rem;
    uint16_t cur_off;
    uint16_t cur_pg;

    if (para_count > pool->cur_remaining) {
        seg006_swap_write_paras(pool, src_seg, src_off, pool->cur_remaining);
        return 0;
    }

    seg006_ems_save_page_map(pool);
    cur_pg = pool->cur_page;
    cur_off = pool->cur_offset;
    rem = para_count;

    while (rem != 0) {
        uint16_t page_avail = (uint16_t)(0x0400u - cur_off);
        uint16_t chunk = (rem < page_avail) ? rem : page_avail;
        seg006_swap_transfer_to_pool(pool, &cur_seg, src_off, &cur_off, &cur_pg, chunk);
        rem = (uint16_t)(rem - chunk);
    }

    pool->cur_page = cur_pg;
    pool->cur_offset = cur_off;
    seg006_ems_restore_page_map(pool);
    pool->cur_remaining = (uint16_t)(pool->cur_remaining - para_count);
    return 1;
}

/* 0x15A93 (heap_alloc_block_entry_15a93):
 * Advance `(page, para_off)` along `pool->page_links[]` by `para_off >> 10` pages. */
void heap_alloc_block_entry_15a93(const struct Seg006SwapPool *pool,
                                  uint16_t *io_page, uint16_t *io_para_off) {
    uint16_t hops = (uint16_t)(*io_para_off >> 10);
    uint16_t pg = *io_page;

    while (hops > 0) {
        pg = pool->page_links[pg];
        --hops;
    }
    *io_page = pg;
    *io_para_off &= 0x03FFu;
}

/* Internal helper: detach `count` pages from `pool->free_page_head`, linking
 * them onto `sd->first_page` and terminating the chain with `tail_link`. */
static void seg006_swap_take_free_pages(struct Seg006SwapPool *pool,
                                        struct Seg006SwapDesc *sd,
                                        uint16_t count, uint16_t tail_link) {
    uint16_t head;
    uint16_t cur;
    uint16_t last = 0;
    uint16_t i;

    if (count == 0) {
        return;
    }

    head = sd->first_page;
    cur = pool->free_page_head;
    pool->free_pages = (uint16_t)(pool->free_pages - count);
    if (cur != head) {
        pool->page_links[head] = cur;
    }
    for (i = 0; i < count; ++i) {
        last = cur;
        cur = pool->page_links[cur];
    }
    pool->free_page_head = cur;
    pool->page_links[last] = tail_link;
}

/* 0x151B6..0x154BF:
 * Allocate swap-pool storage for overlay `page_id`, packing into middle/head/tail
 * page slack or taking fresh 16KB pages (evicting LRU slots if needed). */
int16_t seg006_swap_alloc_pages(struct Seg006SwapPool *pool, uint16_t page_id) {
    int16_t recompute = 0;
    uint16_t sseg;
    struct Seg006SwapDesc *sd;
    struct Seg006PageDesc *pdesc;
    uint16_t pages;
    uint16_t tail;
    uint16_t old_mru;

    seg006_swap_select_slot(page_id);
    if (pool->total_pages < seg006_sel_page_count) {
        return 0;
    }

    if (!seg006_swap_check_fit(pool, &recompute)) {
        if (recompute) {
            heap_alloc_block_entry_15087(pool);
            if (!seg006_swap_check_fit(pool, &recompute)) {
                seg006_swap_promote_accessed_slots(pool);
                while (!seg006_swap_check_fit(pool, &recompute)) {
                    if (!seg006_swap_evict_lru(pool)) {
                        return 0;
                    }
                }
            }
        } else {
            seg006_swap_promote_accessed_slots(pool);
            while (!seg006_swap_check_fit(pool, &recompute)) {
                if (!seg006_swap_evict_lru(pool)) {
                    return 0;
                }
            }
        }
    }

    sseg = seg006_sel_swap_desc_seg;
    sd = seg006_hal_swap_desc(sseg);
    pages = seg006_sel_page_count;
    tail = seg006_sel_tail_paras;

    if (pages == 1u && tail <= pool->max_mid_slack) {
        /* Case 1: Pack inside an existing middle gap between two neighbor slots. */
        uint16_t left_s = pool->max_mid_slot;
        struct Seg006SwapDesc *left = seg006_hal_swap_desc(left_s);
        uint16_t right_s = left->next_slot;
        struct Seg006SwapDesc *right = seg006_hal_swap_desc(right_s);
        uint16_t new_off = (uint16_t)((left->start_offset + left->para_count) & 0x03FFu);
        uint16_t rem_slack = (uint16_t)(pool->max_mid_slack - sd->para_count);

        left->next_slot = sseg;
        left->free_tail = 0;
        sd->next_slot = right_s;
        sd->prev_slot = left_s;
        right->prev_slot = sseg;
        sd->first_page = right->first_page;
        sd->start_offset = new_off;
        sd->free_tail = rem_slack;
        pool->max_mid_slack = rem_slack;
        pool->max_mid_slot = sseg;
        pool->flags |= 0x02u;
    } else if ((uint16_t)(pages - 1u) > pool->free_pages) {
        /* Case 2: Span from tail slack through 0+ full pages into head slack. */
        uint16_t full_pages = (uint16_t)(pages - 2u);
        uint16_t tail_s = pool->max_tail_slot;
        uint16_t head_s = pool->max_head_slot;
        struct Seg006SwapDesc *tail_sd = seg006_hal_swap_desc(tail_s);
        struct Seg006SwapDesc *head_sd = seg006_hal_swap_desc(head_s);
        uint16_t start_pg = tail_sd->first_page;
        uint16_t start_off = (uint16_t)(tail_sd->start_offset + tail_sd->para_count);
        uint16_t rem_mid;

        sd->prev_slot = tail_s;
        tail_sd->next_slot = sseg;
        tail_sd->free_tail = 0;
        heap_alloc_block_entry_15a93(pool, &start_pg, &start_off);
        sd->start_offset = start_off;
        sd->first_page = start_pg;

        rem_mid = (uint16_t)(pool->max_tail_slack + pool->max_head_slack -
                             ((sd->para_count & 0x03FFu) + 0x0400u));
        sd->free_tail = rem_mid;
        sd->next_slot = head_s;
        head_sd->prev_slot = sseg;
        pool->max_head_slack = 0;
        pool->max_tail_slack = 0;
        pool->flags |= 0x0Cu;
        if (rem_mid > pool->max_mid_slack) {
            pool->max_mid_slack = rem_mid;
            pool->max_mid_slot = sseg;
        }
        if (full_pages == 0) {
            pool->page_links[sd->first_page] = head_sd->first_page;
        } else {
            seg006_swap_take_free_pages(pool, sd, full_pages, head_sd->first_page);
        }
    } else if (tail <= pool->max_head_slack) {
        /* Case 3: End inside head slack of `max_head_slot`. */
        uint16_t full_pages = (uint16_t)(pages - 1u);
        uint16_t head_s = pool->max_head_slot;
        struct Seg006SwapDesc *head_sd = seg006_hal_swap_desc(head_s);
        uint16_t new_head_slack = (uint16_t)(pool->max_head_slack - (sd->para_count & 0x03FFu));

        sd->first_page = pool->free_page_head;
        sd->free_tail = 0;
        sd->prev_slot = 0;
        sd->next_slot = head_s;
        head_sd->prev_slot = sseg;
        sd->start_offset = new_head_slack;
        pool->max_head_slack = new_head_slack;
        pool->max_head_slot = sseg;
        pool->flags |= 0x04u;

        if (full_pages == 0) {
            sd->first_page = head_sd->first_page;
        } else {
            seg006_swap_take_free_pages(pool, sd, full_pages, head_sd->first_page);
        }
    } else if (tail <= pool->max_tail_slack) {
        /* Case 4: Start inside tail slack of `max_tail_slot`. */
        uint16_t full_pages = (uint16_t)(pages - 1u);
        uint16_t tail_s = pool->max_tail_slot;
        struct Seg006SwapDesc *tail_sd = seg006_hal_swap_desc(tail_s);
        uint16_t start_pg = tail_sd->first_page;
        uint16_t start_off = (uint16_t)(tail_sd->start_offset + tail_sd->para_count);
        uint16_t new_tail_slack = (uint16_t)(pool->max_tail_slack - (sd->para_count & 0x03FFu));

        tail_sd->next_slot = sseg;
        tail_sd->free_tail = 0;
        heap_alloc_block_entry_15a93(pool, &start_pg, &start_off);
        sd->first_page = start_pg;
        sd->start_offset = start_off;
        sd->prev_slot = tail_s;
        sd->next_slot = 0;
        sd->free_tail = new_tail_slack;
        pool->max_tail_slack = new_tail_slack;
        pool->max_tail_slot = sseg;
        pool->flags |= 0x08u;

        if (full_pages != 0) {
            seg006_swap_take_free_pages(pool, sd, full_pages, 0xFFFFu);
        }
    } else {
        /* Case 5: Allocate fresh whole pages directly from `pool->free_page_head`. */
        uint16_t slack = (uint16_t)(0x0400u - tail);
        uint16_t start_off = 0;
        uint16_t tail_slack = slack;

        sd->prev_slot = 0;
        sd->next_slot = 0;
        if (pool->max_head_slack < slack) {
            start_off = slack;
            tail_slack = 0;
            pool->max_head_slack = slack;
            pool->max_head_slot = sseg;
        } else if (pool->max_tail_slack < slack) {
            pool->max_tail_slack = slack;
            pool->max_tail_slot = sseg;
        }
        sd->start_offset = start_off;
        sd->free_tail = tail_slack;
        sd->first_page = pool->free_page_head;
        seg006_swap_take_free_pages(pool, sd, pages, 0xFFFFu);
    }

    /* Insert at MRU head of pool's LRU list. */
    old_mru = pool->mru_head;
    pool->mru_head = sseg;
    sd->lru_next = old_mru;
    sd->lru_prev = 0;
    if (old_mru != 0) {
        seg006_hal_swap_desc(old_mru)->lru_prev = sseg;
    } else {
        pool->lru_tail = sseg;
    }

    /* Update overlay page descriptor backing flags (EMS bit1 / XMS bit2). */
    pdesc = seg006_hal_page_desc(seg006_sel_page_desc_seg);
    pdesc->flags &= 0xFF7Fu;
    pdesc->flags |= ((pool->flags & 0x01u) != 0) ? 0x0002u : 0x0004u;
    return 1;
}

/* 0x154C0..0x15523:
 * Map an EMS swap slot's logical pages into a contiguous physical page window
 * and return the effective segment address of the slot payload. */
int16_t seg006_ems_map_slot_pages(struct Seg006SwapPool *pool, uint16_t page_id,
                                  uint16_t *out_seg) {
    uint16_t win_seg = 0;
    uint16_t count;
    uint16_t pg;
    uint16_t cur_seg;
    uint16_t i;
    struct Seg006SwapDesc *sd;

    if ((pool->flags & 0x01u) == 0) {
        return 0;
    }
    seg006_swap_select_slot(page_id);
    count = seg006_sel_page_count;
    if (!seg006_ems_find_contiguous_window((uint8_t)count, &win_seg)) {
        return 0;
    }

    sd = seg006_hal_swap_desc(seg006_sel_swap_desc_seg);
    pg = sd->first_page;
    cur_seg = win_seg;
    for (i = 0; i < count && i < 16u; ++i) {
        seg006_ems_map_buf[i].logical_page = pg;
        seg006_ems_map_buf[i].phys_seg_or_num = cur_seg;
        cur_seg = (uint16_t)(cur_seg + 0x0400u);
        pg = pool->page_links[pg];
    }
    seg006_ems_map_multiple(seg006_ems_map_buf, count, seg006_ems_handle);
    *out_seg = (uint16_t)(win_seg + sd->start_offset);
    return 1;
}

/* 0x15524..0x155A9:
 * Invoke EMS driver; abort with formatted evm0009 diagnostic on error. */
void seg006_ems_call(uint16_t ax_func, uint16_t *bx, uint16_t *cx,
                     uint16_t *dx, void *buf) {
    uint8_t status = seg006_hal_ems_call(ax_func, bx, cx, dx, buf);
    if (status == 0) {
        return;
    }

    seg006_format_hex8(&seg006_err_emm_buf[19], status);
    seg006_format_hex8(&seg006_err_emm_buf[34], (uint8_t)(ax_func >> 8));
    seg006_format_hex8(&seg006_err_emm_buf[36], (uint8_t)(ax_func & 0xFFu));

    seg006_err_disable_hint_buf[15] = 'P';
    seg006_err_disable_hint_buf[47] = 'p';
    seg006_err_disable_hint_buf[48] = 'a';

    seg006_fatal_error_3(seg006_err_evm0009_code, seg006_err_emm_buf,
                         seg006_err_disable_hint_buf,
                         (uint16_t)(0x0500u | status),
                         (uint16_t)(0x0200u | (uint8_t)(ax_func >> 8)));
}

/* 0x155AB..0x1566D:
 * Invoke XMS driver; abort with formatted evm0010 diagnostic on error. */
void seg006_xms_call(uint16_t ax_func, uint16_t *bx, uint16_t *dx,
                     const void *move_params) {
    uint16_t res = seg006_hal_xms_call((uint16_t)(ax_func & 0xFF00u), bx, dx, move_params);
    if (res == 1u) {
        return;
    }

    seg006_format_hex8(&seg006_err_xmm_buf[19], (uint8_t)(*bx & 0xFFu));
    seg006_format_hex8(&seg006_err_xmm_buf[34], (uint8_t)(ax_func >> 8));

    seg006_err_disable_hint_buf[15] = 'T';
    seg006_err_disable_hint_buf[47] = 't';
    seg006_err_disable_hint_buf[48] = 'e';

    seg006_fatal_error_3(seg006_err_evm0010_code, seg006_err_xmm_buf,
                         seg006_err_disable_hint_buf,
                         (uint16_t)(0x0500u | (uint8_t)(*bx & 0xFFu)),
                         (uint16_t)(0x0300u | (uint8_t)(ax_func >> 8)));
}

/* 0x1566E..0x156A2:
 * Return 1 if `swap_desc_seg` is backed by `pool` (EMS vs XMS flag match). */
int16_t seg006_swap_slot_matches_pool(const struct Seg006SwapPool *pool, uint16_t swap_desc_seg) {
    uint16_t pdesc_seg = (uint16_t)(seg006_page_table_seg +
                                    (uint16_t)((swap_desc_seg - seg006_swap_table_seg) << 1));
    struct Seg006PageDesc *pd = seg006_hal_page_desc(pdesc_seg);
    uint16_t bit = ((pool->flags & 0x01u) != 0) ? 0x0002u : 0x0004u;
    return ((pd->flags & bit) != 0) ? 1 : 0;
}

/* 0x156A3..0x156C0 (including heap_alloc_block_entry_156b7):
 * Format 16-bit, 8-bit, and 4-bit hex values into ASCII digits. */
void heap_alloc_block_entry_156b7(uint8_t *dst, uint8_t nibble) {
    uint8_t d = (uint8_t)(nibble & 0x0Fu);
    dst[0] = (uint8_t)((d < 10u) ? ('0' + d) : ('A' + (d - 10u)));
}

void seg006_format_hex4(uint8_t *dst, uint8_t nibble) {
    heap_alloc_block_entry_156b7(dst, nibble);
}

void seg006_format_hex8(uint8_t *dst, uint8_t value) {
    heap_alloc_block_entry_156b7(&dst[0], (uint8_t)(value >> 4));
    heap_alloc_block_entry_156b7(&dst[1], value);
}

void seg006_format_hex16(uint8_t *dst, uint16_t value) {
    seg006_format_hex8(&dst[0], (uint8_t)(value >> 8));
    seg006_format_hex8(&dst[2], (uint8_t)(value & 0xFFu));
}

/* 0x157DF..0x15820:
 * Build EMS transfer parameter block (source=EMS, dest=conventional). */
static void seg006_build_ems_move_struct(uint16_t conv_seg, uint16_t conv_off,
                                         uint16_t pool_off, uint16_t pool_page,
                                         uint16_t para_count) {
    seg006_ems_move_buf.byte_length = ((uint32_t)para_count) << 4;
    seg006_ems_move_buf.src_type = 1u;
    seg006_ems_move_buf.src_handle = seg006_ems_handle;
    seg006_ems_move_buf.src_offset = (uint16_t)(pool_off << 4);
    seg006_ems_move_buf.src_seg_or_pg = pool_page;
    seg006_ems_move_buf.dst_type = 0u;
    seg006_ems_move_buf.dst_handle = 0u;
    seg006_ems_move_buf.dst_offset = conv_off;
    seg006_ems_move_buf.dst_seg_or_pg = conv_seg;
}

/* 0x15821..0x1586C:
 * Build XMS transfer parameter block (source=XMS, dest=conventional). */
static void seg006_build_xms_move_struct(uint16_t conv_seg, uint16_t conv_off,
                                         uint16_t pool_off, uint16_t pool_page,
                                         uint16_t para_count) {
    uint32_t xms_off = (((uint32_t)pool_page) << 14) + (((uint32_t)pool_off) << 4);

    seg006_xms_move_buf.byte_length = ((uint32_t)para_count) << 4;
    seg006_xms_move_buf.src_handle = seg006_xms_handle;
    seg006_xms_move_buf.src_offset = xms_off;
    seg006_xms_move_buf.dst_handle = 0u;
    seg006_xms_move_buf.dst_offset = casm_make32(conv_seg, conv_off);
}

/* Internal helper: execute the prepared EMS page-frame copy or XMM 0x0B move
 * and advance `(conv_seg, pool_off, pool_page)` by `para_count`. */
static void seg006_swap_execute_and_advance(const struct Seg006SwapPool *pool,
                                            uint16_t *conv_seg,
                                            uint16_t *pool_off,
                                            uint16_t *pool_page,
                                            uint16_t para_count) {
    if ((pool->flags & 0x01u) != 0) {
        uint16_t bx;
        uint16_t cx = 0;
        uint16_t dx = seg006_ems_handle;
        uint16_t src_seg;
        uint16_t dst_seg;

        if (seg006_ems_move_buf.dst_type != 0) {
            /* Conventional -> EMS page frame */
            bx = seg006_ems_move_buf.dst_seg_or_pg;
            src_seg = seg006_ems_move_buf.src_seg_or_pg;
            dst_seg = seg006_ems_page_frame_seg;
        } else {
            /* EMS page frame -> Conventional */
            bx = seg006_ems_move_buf.src_seg_or_pg;
            src_seg = seg006_ems_page_frame_seg;
            dst_seg = seg006_ems_move_buf.dst_seg_or_pg;
        }
        seg006_ems_call(0x4400u, &bx, &cx, &dx, 0);
        seg006_hal_far_copy_bytes(dst_seg, seg006_ems_move_buf.dst_offset,
                                  src_seg, seg006_ems_move_buf.src_offset,
                                  (uint16_t)seg006_ems_move_buf.byte_length);
    } else {
        uint16_t bx = 0;
        uint16_t dx = 0;
        seg006_xms_call(0x0B00u, &bx, &dx, &seg006_xms_move_buf);
    }

    *conv_seg = (uint16_t)(*conv_seg + para_count);
    *pool_off = (uint16_t)(*pool_off + para_count);
    if (*pool_off >= 0x0400u) {
        *pool_off = (uint16_t)(*pool_off - 0x0400u);
        *pool_page = pool->page_links[*pool_page];
    }
}

/* 0x156C1..0x1573D:
 * Transfer `para_count` paragraphs from conventional memory to EMS/XMS pool. */
void seg006_swap_transfer_to_pool(struct Seg006SwapPool *pool, uint16_t *conv_seg,
                                  uint16_t conv_off, uint16_t *pool_off,
                                  uint16_t *pool_page, uint16_t para_count) {
    if ((pool->flags & 0x01u) != 0) {
        uint8_t tmp_t;
        uint16_t tmp_h;
        uint16_t tmp_o;
        uint16_t tmp_s;

        seg006_build_ems_move_struct(*conv_seg, conv_off, *pool_off, *pool_page, para_count);
        /* Swap source and destination fields so direction is conventional -> EMS. */
        tmp_t = seg006_ems_move_buf.src_type;
        seg006_ems_move_buf.src_type = seg006_ems_move_buf.dst_type;
        seg006_ems_move_buf.dst_type = tmp_t;
        tmp_h = seg006_ems_move_buf.src_handle;
        seg006_ems_move_buf.src_handle = seg006_ems_move_buf.dst_handle;
        seg006_ems_move_buf.dst_handle = tmp_h;
        tmp_o = seg006_ems_move_buf.src_offset;
        seg006_ems_move_buf.src_offset = seg006_ems_move_buf.dst_offset;
        seg006_ems_move_buf.dst_offset = tmp_o;
        tmp_s = seg006_ems_move_buf.src_seg_or_pg;
        seg006_ems_move_buf.src_seg_or_pg = seg006_ems_move_buf.dst_seg_or_pg;
        seg006_ems_move_buf.dst_seg_or_pg = tmp_s;
    } else {
        uint16_t tmp_h;
        uint32_t tmp_o;

        seg006_build_xms_move_struct(*conv_seg, conv_off, *pool_off, *pool_page, para_count);
        /* Swap source and destination handles/offsets for conventional -> XMS. */
        tmp_h = seg006_xms_move_buf.src_handle;
        seg006_xms_move_buf.src_handle = seg006_xms_move_buf.dst_handle;
        seg006_xms_move_buf.dst_handle = tmp_h;
        tmp_o = seg006_xms_move_buf.src_offset;
        seg006_xms_move_buf.src_offset = seg006_xms_move_buf.dst_offset;
        seg006_xms_move_buf.dst_offset = tmp_o;
    }
    seg006_swap_execute_and_advance(pool, conv_seg, pool_off, pool_page, para_count);
}

/* 0x1573E..0x157CC:
 * Transfer `para_count` paragraphs from EMS/XMS pool to conventional memory. */
void seg006_swap_transfer_from_pool(struct Seg006SwapPool *pool, uint16_t *conv_seg,
                                    uint16_t conv_off, uint16_t *pool_off,
                                    uint16_t *pool_page, uint16_t para_count) {
    if ((pool->flags & 0x01u) != 0) {
        seg006_build_ems_move_struct(*conv_seg, conv_off, *pool_off, *pool_page, para_count);
    } else {
        seg006_build_xms_move_struct(*conv_seg, conv_off, *pool_off, *pool_page, para_count);
    }
    seg006_swap_execute_and_advance(pool, conv_seg, pool_off, pool_page, para_count);
}

/* 0x1586D..0x15A92:
 * Evict the least-recently-used slot from `pool->lru_tail`, returning its
 * slack to adjacent slots and any completely freed 16KB pages back to
 * `pool->free_page_head`. Returns 1 if a slot was evicted, 0 if pool is empty. */
int16_t seg006_swap_evict_lru(struct Seg006SwapPool *pool) {
    uint16_t victim_s = pool->lru_tail;
    struct Seg006SwapDesc *victim;
    uint16_t pdesc_seg;
    uint16_t next_lru;
    uint16_t next_s;
    uint16_t prev_s;

    if (victim_s == 0) {
        return 0;
    }

    /* Clear EMS/XMS/accessed bits on the evicted overlay page descriptor. */
    pdesc_seg = (uint16_t)(seg006_page_table_seg +
                           (uint16_t)((victim_s - seg006_swap_table_seg) << 1));
    seg006_hal_page_desc(pdesc_seg)->flags &= 0xFF79u;

    /* Unlink from LRU tail. */
    victim = seg006_hal_swap_desc(victim_s);
    next_lru = victim->lru_prev;
    pool->lru_tail = next_lru;
    if (next_lru != 0) {
        seg006_hal_swap_desc(next_lru)->lru_next = 0;
    } else {
        pool->mru_head = 0;
    }

    next_s = victim->next_slot;
    prev_s = victim->prev_slot;

    if ((next_s | prev_s) != 0 &&
        victim->start_offset != 0 &&
        ((victim->start_offset + victim->para_count) & 0xFC00u) == 0) {
        /* Victim resides strictly inside a single shared page with neighbor(s). */
        if (next_s == 0) {
            uint16_t added = (uint16_t)(victim->para_count + victim->free_tail);
            struct Seg006SwapDesc *prev = seg006_hal_swap_desc(prev_s);
            uint16_t new_tail = (uint16_t)(prev->free_tail + added);
            prev->free_tail = new_tail;
            prev->next_slot = 0;
            if (new_tail >= pool->max_tail_slack) {
                pool->max_tail_slack = new_tail;
                pool->max_tail_slot = prev_s;
            }
            if (pool->max_mid_slot == prev_s) {
                pool->max_mid_slack = 0;
                pool->flags |= 0x02u;
            }
        } else if (prev_s == 0) {
            struct Seg006SwapDesc *next = seg006_hal_swap_desc(next_s);
            next->prev_slot = 0;
            if (next->start_offset >= pool->max_head_slack) {
                pool->max_head_slack = next->start_offset;
                pool->max_head_slot = next_s;
            }
        } else {
            struct Seg006SwapDesc *prev = seg006_hal_swap_desc(prev_s);
            struct Seg006SwapDesc *next = seg006_hal_swap_desc(next_s);
            uint16_t new_mid = (uint16_t)(prev->free_tail + victim->para_count + victim->free_tail);
            prev->next_slot = next_s;
            prev->free_tail = new_mid;
            next->prev_slot = prev_s;
            if (new_mid >= pool->max_mid_slack) {
                pool->max_mid_slack = new_mid;
                pool->max_mid_slot = prev_s;
            }
        }
    } else {
        /* Victim spans one or more pages: unlink neighbors and reclaim whole pages. */
        if (next_s != 0) {
            struct Seg006SwapDesc *next = seg006_hal_swap_desc(next_s);
            next->prev_slot = 0;
            if (next->start_offset >= pool->max_head_slack) {
                pool->max_head_slack = next->start_offset;
                pool->max_head_slot = next_s;
            }
        }

        {
            uint16_t span = (uint16_t)(victim->para_count + victim->start_offset + victim->free_tail);
            if (span != 0) {
                int16_t page_span = (int16_t)((uint16_t)(span - 1u) >> 10);
                uint16_t rem_paras = (uint16_t)(span - 1u);
                uint16_t pg = victim->first_page;

                if (prev_s != 0) {
                    uint16_t step = 0x0400u;
                    --page_span;
                    rem_paras = (uint16_t)(rem_paras - 0x0400u);
                    heap_alloc_block_entry_15a93(pool, &pg, &step);
                }
                if (next_s != 0) {
                    --page_span;
                    rem_paras = (uint16_t)(rem_paras - 0x0400u);
                }
                if (page_span >= 0) {
                    uint16_t reclaimed = (uint16_t)(page_span + 1);
                    uint16_t first_free = pg;
                    uint16_t last_free = pg;
                    uint16_t off_arg = rem_paras;
                    pool->free_pages = (uint16_t)(pool->free_pages + reclaimed);
                    heap_alloc_block_entry_15a93(pool, &last_free, &off_arg);
                    pool->page_links[last_free] = pool->free_page_head;
                    pool->free_page_head = first_free;
                }
            }
        }

        if (prev_s != 0) {
            struct Seg006SwapDesc *prev = seg006_hal_swap_desc(prev_s);
            uint16_t gained = (uint16_t)(0x0400u - victim->start_offset);
            uint16_t new_tail;
            if (pool->max_mid_slot == prev_s) {
                pool->max_mid_slack = 0;
                pool->flags |= 0x02u;
            }
            prev->next_slot = 0;
            new_tail = (uint16_t)(prev->free_tail + gained);
            prev->free_tail = new_tail;
            if (new_tail >= pool->max_tail_slack) {
                pool->max_tail_slack = new_tail;
                pool->max_tail_slot = prev_s;
            }
        }
    }

    /* Invalidate cached max-slack pointers if they pointed at the evicted slot. */
    if (pool->max_head_slot == victim_s) {
        pool->max_head_slack = 0;
        pool->flags |= 0x04u;
    }
    if (pool->max_tail_slot == victim_s) {
        pool->max_tail_slack = 0;
        pool->flags |= 0x08u;
    }
    if (pool->max_mid_slot == victim_s) {
        pool->max_mid_slack = 0;
        pool->flags |= 0x02u;
    }
    return 1;
}

/* 0x15AAB..0x15B18:
 * Find `page_count` (<= 8) contiguous physical EMS 16KB page slots in the
 * 24-bit availability bitmap (`0xA000..0xFFFF`). */
int16_t seg006_ems_find_contiguous_window(uint8_t page_count, uint16_t *out_seg) {
    uint8_t mask;
    uint32_t bits;
    uint8_t idx;

    if (page_count > 8u) {
        return 0;
    }
    if (page_count <= seg006_ems_cached_win_pages) {
        *out_seg = seg006_ems_cached_win_seg;
        return 1;
    }

    mask = (uint8_t)(~((uint8_t)(0xFFu << page_count)));
    bits = (uint32_t)seg006_ems_avail_bitmap[0] |
           ((uint32_t)seg006_ems_avail_bitmap[1] << 8) |
           ((uint32_t)seg006_ems_avail_bitmap[2] << 16);

    for (idx = 0; idx <= (uint8_t)(24u - page_count); ++idx) {
        if (((uint8_t)(bits & 0xFFu) & mask) == 0) {
            uint16_t seg = (uint16_t)(0xA000u + ((uint16_t)idx << 10));
            uint8_t run = 0;
            uint8_t rem = (uint8_t)(bits & 0xFFu);
            while (run < 8u && (rem & 1u) == 0) {
                ++run;
                rem >>= 1;
            }
            seg006_ems_cached_win_seg = seg;
            seg006_ems_cached_win_pages = run;
            *out_seg = seg;
            return 1;
        }
        bits >>= 1;
    }
    return 0;
}

/* 0x15D53..0x15DB2:
 * Probe EMS driver presence (INT 67h EMMXXXX0 signature, version >= 3.2,
 * page frame present), honoring `SET RTVMEXP=0` disable override. */
int16_t seg006_ems_probe_driver(void) {
    uint16_t val1 = 0;
    uint16_t val2 = 0;
    uint8_t flags;
    uint16_t vec_seg = 0;
    uint16_t vec_off = 0;
    uint16_t bx = 0;
    uint16_t dx = 0;
    uint8_t ver;
    uint16_t i;

    flags = seg007_parse_command_line_args(seg006_str_rtvmexp, seg006_psp_segment, 1u, &val1, &val2);
    if ((flags & 0x01u) != 0 && val1 == 0) {
        return 0; /* Disabled via RTVMEXP=0 */
    }

    seg006_hal_dos_get_vec(0x67u, &vec_seg, &vec_off);
    for (i = 0; i < 8u; ++i) {
        if (seg006_hal_far_read8(vec_seg, (uint16_t)(0x000Au + i)) != seg006_str_emm_sig[i]) {
            return 0;
        }
    }

    ver = seg006_hal_ems_direct_int67(0x4600u, &bx, &dx);
    if (ver < 0x32u) {
        return 0;
    }
    if (ver > 0x40u) {
        ver = 0x40u;
    }
    seg006_ems_version_bcd = (uint16_t)ver;

    if (seg006_hal_ems_direct_int67(0x4100u, &bx, &dx) != 0) {
        return 0;
    }
    return 1;
}

/* 0x15DB3..0x15E1D:
 * Probe XMS 2.0+ driver via INT 2Fh AX=4300h/4310h, honoring `SET RTVMEXT=0`. */
int16_t seg006_xms_probe_driver(void) {
    uint16_t val1 = 0;
    uint16_t val2 = 0;
    uint8_t flags;
    uint16_t xms_seg = 0;
    uint16_t xms_off = 0;
    uint16_t bx = 0;
    uint16_t dx = 0;
    uint16_t ver;

    if (seg006_xms_driver_ready != 0) {
        return 1;
    }

    flags = seg007_parse_command_line_args(seg006_str_rtvmext, seg006_psp_segment, 1u, &val1, &val2);
    if ((flags & 0x01u) != 0 && val1 == 0) {
        return 0; /* Disabled via RTVMEXT=0 */
    }

    if ((uint8_t)(seg006_hal_dos_get_version() & 0xFFu) < 3u) {
        return 0;
    }
    if (!seg006_hal_xms_detect(&xms_seg, &xms_off)) {
        return 0;
    }
    seg006_xms_entry_off = xms_off;
    seg006_xms_entry_seg = xms_seg;

    ver = seg006_hal_xms_call(0x0000u, &bx, &dx, 0);
    if (ver >= 0x0200u) {
        seg006_xms_driver_ready = (uint8_t)(((uint8_t)dx << 1) | 1u);
    }
    return 1;
}

/* 0x15B1C..0x15CA1:
 * Initialize EMS hardware mapping tables, honoring `RTVMEXPLOW` lower segment
 * bound and supporting both EMS 4.0 (AH=58h) and EMS 3.2 (AH=41h) drivers. */
int16_t seg006_ems_init_hardware(void) {
    uint16_t vec_seg = 0;
    uint16_t vec_off = 0;
    uint16_t cs_seg = seg006_hal_get_cs();
    struct Seg006VmConfigHdr *cfg = seg006_hal_config_hdr(seg006_config_hdr_seg);
    uint16_t i;

    if (!seg006_ems_probe_driver()) {
        return 0;
    }

    seg006_hal_dos_get_vec(0x67u, &vec_seg, &vec_off);
    if (vec_seg != cs_seg) {
        seg006_int67_orig_off = vec_off;
        seg006_int67_orig_seg = vec_seg;
        if ((cfg->hook_flags & 0x0080u) == 0) {
            seg006_hal_dos_set_vec(0x67u, cs_seg, 0x004Eu);
        }
    }

    if (seg006_ems_hw_initialized != 0) {
        seg006_ems_avail_bitmap[0] = seg006_ems_saved_bitmap[0];
        seg006_ems_avail_bitmap[1] = seg006_ems_saved_bitmap[1];
        seg006_ems_avail_bitmap[2] = seg006_ems_saved_bitmap[2];
    } else {
        if (seg006_ems_min_frame_offset == 0xFFFFu) {
            seg006_ems_min_frame_offset = 0x2000u; /* Default C000h (A000 + 2000) */
            if (seg007_search_environment_variable(seg006_psp_segment, seg006_str_rtvmexplow,
                                                   seg006_ems_scratch_buf)) {
                uint16_t pos = 0;
                uint8_t ch;
                while (pos < 255u && seg006_ems_scratch_buf[pos] == ' ') {
                    ++pos;
                }
                ch = seg006_ems_scratch_buf[pos];
                if (ch >= 'a' && ch <= 'f') {
                    ch = (uint8_t)(ch - 0x20u);
                }
                if (ch >= 'A' && ch <= 'F') {
                    seg006_ems_min_frame_offset = (uint16_t)((uint16_t)(ch - 'A') << 12);
                }
            }
        }

        seg006_ems_avail_bitmap[0] = 0xFFu;
        seg006_ems_avail_bitmap[1] = 0xFFu;
        seg006_ems_avail_bitmap[2] = 0xFFu;
        for (i = 0; i < 24u; ++i) {
            seg006_ems_phys_page_map[i] = 0xFFu;
        }

        if ((uint8_t)seg006_ems_version_bcd >= 0x40u) {
            struct Seg006EmsPhysPageEntry entries[64];
            uint16_t bx = 0;
            uint16_t cx = 0;
            uint16_t dx = 0;
            uint16_t map_count = 0;
            struct Seg006EmsMapPair unmap_pairs[24];

            seg006_ems_call(0x5800u, &bx, &cx, &dx, entries);
            for (i = 0; i < cx && i < 64u; ++i) {
                uint16_t seg = entries[i].segment;
                uint8_t pnum = (uint8_t)entries[i].phys_page_num;
                if (pnum == 0) {
                    seg006_ems_page_frame_seg = seg;
                }
                if (seg >= 0xA000u && (uint16_t)(seg - 0xA000u) >= seg006_ems_min_frame_offset) {
                    uint16_t slot = (uint16_t)((uint16_t)(seg - 0xA000u) >> 10);
                    if (slot < 24u) {
                        seg006_ems_phys_page_map[slot] = pnum;
                        seg006_ems_avail_bitmap[slot >> 3] &= (uint8_t)(~(1u << (slot & 7u)));
                    }
                }
            }

            /* Test unmapping physical pages via EMS 4.0 AH=50h. */
            for (i = 0; i < 24u; ++i) {
                if (seg006_ems_phys_page_map[i] != 0xFFu) {
                    unmap_pairs[map_count].logical_page = 0xFFFFu;
                    unmap_pairs[map_count].phys_seg_or_num = (uint16_t)seg006_ems_phys_page_map[i];
                    ++map_count;
                }
            }
            if (map_count != 0) {
                uint16_t hdx = 0;
                uint16_t hbx = 0;
                uint8_t st = seg006_hal_ems_call(0x5000u, &hbx, &map_count, &hdx, unmap_pairs);
                if (st != 0) {
                    /* Allocate a 1-page dummy handle to test unmapping if handle 0 rejected. */
                    hbx = 1u;
                    if (seg006_hal_ems_call(0x4300u, &hbx, &map_count, &hdx, 0) == 0) {
                        seg006_hal_ems_call(0x5000u, &hbx, &map_count, &hdx, unmap_pairs);
                        seg006_hal_ems_call(0x4500u, &hbx, &map_count, &hdx, 0);
                    }
                }
            }
        } else {
            /* EMS 3.2 path: single 4-page 64KB page frame from AH=41h. */
            uint16_t bx = 0;
            uint16_t cx = 0;
            uint16_t dx = 0;
            uint16_t slot;

            seg006_ems_call(0x4100u, &bx, &cx, &dx, 0);
            seg006_ems_page_frame_seg = bx;
            if (bx < 0xA000u || (uint16_t)(bx - 0xA000u) < seg006_ems_min_frame_offset) {
                return 0;
            }
            slot = (uint16_t)((uint16_t)(bx - 0xA000u) >> 10);
            for (i = 0; i < 4u && (uint16_t)(slot + i) < 24u; ++i) {
                uint16_t unmap_bx = 0xFFFFu;
                uint16_t unmap_cx = 0;
                uint16_t unmap_dx = dx;
                seg006_ems_phys_page_map[slot + i] = (uint8_t)i;
                if (seg006_hal_ems_call((uint16_t)(0x4400u | i), &unmap_bx, &unmap_cx, &unmap_dx, 0) != 0) {
                    if (dx == 0) {
                        uint16_t abx = 1u;
                        if (seg006_hal_ems_call(0x4300u, &abx, &unmap_cx, &dx, 0) == 0) {
                            seg006_hal_ems_call((uint16_t)(0x4400u | i), &unmap_bx, &unmap_cx, &dx, 0);
                        }
                    }
                }
            }
            if (slot <= 20u) {
                for (i = 0; i < 4u; ++i) {
                    uint16_t s = (uint16_t)(slot + i);
                    seg006_ems_avail_bitmap[s >> 3] &= (uint8_t)(~(1u << (s & 7u)));
                }
            }
            if (dx != 0) {
                seg006_hal_ems_call(0x4500u, &bx, &cx, &dx, 0);
            }
        }
    }

    seg006_ems_saved_bitmap[0] = seg006_ems_avail_bitmap[0];
    seg006_ems_saved_bitmap[1] = seg006_ems_avail_bitmap[1];
    seg006_ems_saved_bitmap[2] = seg006_ems_avail_bitmap[2];
    seg006_ems_cached_win_pages = 0;
    seg006_hal_scan_bitmap_first_zero(seg006_ems_avail_bitmap,
                                      &seg006_ems_bitmap_base,
                                      &seg006_ems_bitmap_shift);
    seg006_ems_hw_initialized = 0xFFu;
    return 1;
}

/* 0x15E1E..0x15EB2:
 * Sweep the swap pool LRU list and promote every slot whose page descriptor
 * has the accessed bit (`0x0080`) set to `pool->mru_head`. */
void seg006_swap_promote_accessed_slots(struct Seg006SwapPool *pool) {
    uint16_t cur;

    if ((pool->flags & 0x10u) == 0) {
        return;
    }
    pool->flags &= 0xEFu;

    cur = pool->mru_head;
    if (cur == 0) {
        return;
    }
    cur = seg006_hal_swap_desc(cur)->lru_next;

    while (cur != 0) {
        struct Seg006SwapDesc *sd = seg006_hal_swap_desc(cur);
        uint16_t next_s = sd->lru_next;
        uint16_t pdesc_seg = (uint16_t)(seg006_page_table_seg +
                                        (uint16_t)((cur - seg006_swap_table_seg) << 1));
        struct Seg006PageDesc *pd = seg006_hal_page_desc(pdesc_seg);

        if ((pd->flags & 0x0080u) != 0) {
            uint16_t prev_s = sd->lru_prev;
            uint16_t old_mru;

            pd->flags &= 0xFF7Fu;
            if (next_s != 0) {
                seg006_hal_swap_desc(next_s)->lru_prev = prev_s;
            } else {
                pool->lru_tail = prev_s;
            }
            seg006_hal_swap_desc(prev_s)->lru_next = next_s;

            old_mru = pool->mru_head;
            pool->mru_head = cur;
            sd->lru_next = old_mru;
            sd->lru_prev = 0;
            seg006_hal_swap_desc(old_mru)->lru_prev = cur;
        }
        cur = next_s;
    }
}

/* 0x15EB3..0x15EF7:
 * Precompute descriptor addresses and 16KB page/tail-paragraph counts for
 * 1-based overlay `page_id`. */
void seg006_swap_select_slot(uint16_t page_id) {
    uint16_t idx = (uint16_t)(page_id - 1u);
    uint16_t sseg;
    uint16_t paras;

    seg006_sel_page_id = page_id;
    seg006_sel_page_desc_seg = (uint16_t)(seg006_page_table_seg + (uint16_t)(idx << 1));
    sseg = (uint16_t)(seg006_swap_table_seg + idx);
    seg006_sel_swap_desc_seg = sseg;

    paras = seg006_hal_swap_desc(sseg)->para_count;
    seg006_sel_page_count = (uint16_t)((uint16_t)(paras + 0x03FFu) >> 10);
    seg006_sel_tail_paras = (uint16_t)(((uint16_t)(paras - 1u) & 0x03FFu) + 1u);
}

/* 0x15EF8..0x15F0A: Save EMS page mapping context (AH=47h) if pool is EMS. */
void seg006_ems_save_page_map(struct Seg006SwapPool *pool) {
    if ((pool->flags & 0x01u) != 0) {
        uint16_t bx = 0;
        uint16_t cx = 0;
        uint16_t dx = seg006_ems_handle;
        seg006_ems_call(0x4700u, &bx, &cx, &dx, 0);
    }
}

/* 0x15F0B..0x15F1D: Restore EMS page mapping context (AH=48h) if pool is EMS. */
void seg006_ems_restore_page_map(struct Seg006SwapPool *pool) {
    if ((pool->flags & 0x01u) != 0) {
        uint16_t bx = 0;
        uint16_t cx = 0;
        uint16_t dx = seg006_ems_handle;
        seg006_ems_call(0x4800u, &bx, &cx, &dx, 0);
    }
}

/* 0x15F1E..0x15F48:
 * Map `count` logical-to-physical EMS page pairs using EMS 4.0 AX=5001h or
 * falling back to EMS 3.2 AH=44h loop. */
void seg006_ems_map_multiple(const struct Seg006EmsMapPair *pairs, uint16_t count,
                             uint16_t ems_handle) {
    if ((uint8_t)seg006_ems_version_bcd >= 0x40u) {
        uint16_t bx = 0;
        uint16_t cx = count;
        uint16_t dx = ems_handle;
        seg006_ems_call(0x5001u, &bx, &cx, &dx, (void *)pairs);
    } else {
        uint16_t i;
        for (i = 0; i < count; ++i) {
            uint16_t bx = pairs[i].logical_page;
            uint16_t cx = 0;
            uint16_t dx = ems_handle;
            uint8_t phys_idx = (uint8_t)((uint16_t)(pairs[i].phys_seg_or_num - seg006_ems_page_frame_seg) >> 10);
            seg006_ems_call((uint16_t)(0x4400u | phys_idx), &bx, &cx, &dx, 0);
        }
    }
}
