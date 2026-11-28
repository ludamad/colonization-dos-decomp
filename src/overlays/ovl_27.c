/* Mechanically extracted readable C89 source for ovl_27.c.
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* @casm-mem addr=0x23C6 */
extern uint32_t resource_arena_base;
/* @casm-mem addr=0x23C6 */
extern uint16_t resource_arena_base_low;
/* @casm-mem addr=0x23CA */
extern uint32_t resource_arena_remaining;
/* @casm-mem addr=0xA616 */
extern uint32_t resource_arena_cursor;
/* @casm-mem addr=0x23CA */
extern uint16_t resource_arena_remaining_low;
/* @casm-mem addr=0x23CC */
extern uint16_t resource_arena_remaining_high;
/* @casm-mem addr=0x23CE */
extern uint16_t resource_arena_load_count;
/* @casm-stub addr=0x181F:0x029A cc=far-caller reg-args=ax,dx */
extern uint32_t ovl27_allocate_system_arena(uint16_t byte_count_low, uint16_t byte_count_high);
/* @casm-stub addr=0x016D seg=0x0000 cc=far-caller */
extern void ovl27_reset_resource_arena_local(void);
/* @casm-stub addr=0x0168 seg=0x0000 cc=far-caller reg-args=ax,bx */
extern uint32_t ovl27_resource_loader_local(uint16_t byte_count, uint16_t name_offset);
/* @casm-stub addr=0x1A1F:0x0EAC cc=far-callee */
extern int16_t ovl27_close_resource_file(uint16_t far *file);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern int16_t ovl27_release_buffer(uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void ovl27_report_load_failure(int16_t error_code, int16_t flags, int16_t category, int16_t bytes_low, int16_t bytes_high, int16_t space_low, int16_t space_high);
/* @casm-stub addr=0x1A1F:0x0A94 cc=far-callee */
extern void ovl27_append_extension(uint8_t far *extension, uint8_t far *filename);
/* @casm-stub addr=0x1A1F:0x0E9E cc=far-callee reg-args=bx,ax */
extern int16_t ovl27_open_resource_file(uint8_t *mode, int16_t flags, uint8_t far *filename, uint8_t far *file_record);
/* @casm-stub addr=0x1A1F:0x0E82 cc=far-callee reg-args=ax,dx */
extern uint32_t ovl27_read_resource_file(int16_t bytes_lo, int16_t bytes_hi, uint8_t far *file_record, int16_t count_lo, int16_t count_hi, uint8_t far *dst);
/* @casm-stub addr=0x1A1F:0x0E82 cc=far-callee reg-args=ax,dx */
extern uint32_t ovl27_read_resource_file_segoff(int16_t bytes_lo, int16_t bytes_hi, uint8_t far *file_record, int16_t count_lo, int16_t count_hi, uint16_t dst_off, uint16_t dst_seg);
/* @casm-stub addr=0x1A1F:0x0E90 cc=far-callee reg-args=ax,dx */
extern uint32_t ovl27_alloc_named_memory(int16_t bytes_lo, int16_t bytes_hi, uint8_t far *name);
/* @casm-stub addr=0x181F:0x0290 cc=far-caller reg-args=ax,dx,bx */
extern uint32_t ovl27_calc_array_elem_addr(int16_t col, int16_t row, uint16_t *descriptor);
/* @casm-stub addr=0x0D1D:0x09A2 cc=far-caller */
extern int16_t ovl27_fgetpos(uint16_t stream, int32_t *pos);
/* @casm-stub addr=0x0D1D:0x0A3E cc=far-caller */
extern int16_t ovl27_fseek(uint16_t stream, int32_t offset, int16_t origin);
/* @casm-stub addr=0x1A1F:0x0372 cc=far-caller */
extern uint32_t ovl27_load_from_arena_entry(void);
/* @casm-stub addr=0x0168 seg=0x0000 cc=far-caller reg-args=bx,ax */
extern uint32_t ovl27_load_named_resource_local(uint8_t *name, uint16_t byte_count);
/* @casm-mem addr=0x23F6 */
extern uint32_t resource_arena_offer;
/* @casm-mem addr=0xA61E */
extern uint32_t resource_arena_offer_size;
/* @casm-mem addr=0xA61A */
extern uint32_t resource_requested_bytes;
/* @casm-mem addr=0x23F0 */
extern int16_t resource_load_status;
/* @casm-mem addr=0x23F2 */
extern uint32_t resource_palette_destination;
/* @casm-mem addr=0x0174 */
extern uint32_t resource_phys0_address;
/* @casm-mem addr=0x0178 */
extern uint32_t resource_phys0_default;
/* @casm-mem addr=0x083E */
extern uint32_t resource_icons_address;
/* @casm-mem addr=0x0842 */
extern uint32_t resource_building_address;
/* @casm-mem addr=0x2650 */
extern uint16_t resource_context_code;
/* @casm-mem addr=0x23D0 */
extern uint8_t resource_phys0_name[6];
/* @casm-mem addr=0x23D6 */
extern uint8_t resource_icons_name[6];
/* @casm-mem addr=0x23DC */
extern uint8_t resource_building_name[9];
/* @casm-mem addr=0x23E6 */
extern uint8_t resource_default_extension[4];
/* @casm-mem addr=0x23EA */
extern uint8_t resource_allocation_prefix[3];
/* @casm-mem addr=0x23ED */
extern uint8_t resource_read_mode[3];
/* @casm-mem addr=0x23FA */
extern uint8_t resource_table_extension[4];
/* @casm-mem addr=0x23FE */
extern uint8_t resource_table_mode[4];
/* @casm-mem addr=0x2402 */
extern uint8_t resource_palette_extension[4];
/* @casm-mem addr=0x2406 */
extern uint8_t resource_palette_mode[4];
/* @casm-mem addr=0x2682 */
extern uint8_t resource_blob_extension[4];
/* @casm-mem addr=0x2686 */
extern uint8_t resource_blob_mode[4];

enum Ovl27ResHeaderOffset {
  OVL27_RES_HDR_SIZE = 152,
  OVL27_RES_HDR_MODE = 0x00,
  OVL27_RES_HDR_CLASS_FLAG = 0x02,
  OVL27_RES_HDR_CATEGORY = 0x04,
  OVL27_RES_HDR_TABLE = 0x06,
  OVL27_RES_HDR_PRESENT_FLAG = 0x0C,
  OVL27_RES_HDR_ENTRY_COUNT = 0x26,
  OVL27_RES_HDR_WORD_90 = 0x90,
  OVL27_RES_HDR_WORD_92 = 0x92,
  OVL27_RES_HDR_DATA_BYTES = 0x94,
  OVL27_RES_HDR_DATA_BYTES_HI = 0x96
};

enum Ovl27ResBlockOffset {
  OVL27_RES_BLK_SIMPLE_CLASS = 0,
  OVL27_RES_BLK_CATEGORY = 2,
  OVL27_RES_BLK_ENTRY_COUNT = 4,
  OVL27_RES_BLK_TABLE = 8,
  OVL27_RES_BLK_WORD_28 = 40,
  OVL27_RES_BLK_WORD_2A = 42,
  OVL27_RES_BLK_MODE = 44,
  OVL27_RES_BLK_SCRATCH_0 = 46,
  OVL27_RES_BLK_SCRATCH_1 = 48,
  OVL27_RES_BLK_SCRATCH_2 = 50,
  OVL27_RES_BLK_SCRATCH_3 = 52,
  OVL27_RES_BLK_SCRATCH_4 = 54,
  OVL27_RES_BLK_SCRATCH_5 = 56,
  OVL27_RES_BLK_SCRATCH_6 = 58,
  OVL27_RES_BLK_SCRATCH_7 = 60,
  OVL27_RES_BLK_SCRATCH_8 = 62,
  OVL27_RES_BLK_SCRATCH_9 = 64,
  OVL27_RES_BLK_HEADER_SIZE = 66,
  OVL27_RES_BLK_ENTRY_ADDR_LO = 66,
  OVL27_RES_BLK_ENTRY_ADDR_HI = 68,
  OVL27_RES_BLK_ENTRY_WORD_04 = 70,
  OVL27_RES_BLK_ENTRY_WORD_06 = 72,
  OVL27_RES_BLK_ENTRY_WORD_08 = 74,
  OVL27_RES_BLK_ENTRY_WORD_0A = 76
};

enum Ovl27ResInputEntryOffset {
  OVL27_RES_IN_DATA_BYTES = 4,
  OVL27_RES_IN_WORD_08 = 8,
  OVL27_RES_IN_WORD_0A = 10,
  OVL27_RES_IN_WORD_0C = 12,
  OVL27_RES_IN_WORD_0E = 14
};

enum Ovl27Const {
  OVL27_ARENA_SIZE_LO = 0x3880,
  OVL27_ARENA_SIZE_HI = 1,
  OVL27_INITIAL_RESOURCE_BYTES = 16384,
  OVL27_INITIAL_RESOURCE_COUNT = 3,
  OVL27_RES_TABLE_WORDS = 16,
  OVL27_PALETTE_BYTES = 768,
  OVL27_TABLE_HEADER_BYTES = 8,
  OVL27_RES_FLAG_HEADER_ONLY = 2,
  OVL27_SIMPLE_CATEGORY_LIMIT = 4,
  OVL27_CTX_LOAD_RESOURCE = 13,
  OVL27_CTX_LOAD_BLOB = 15,
  OVL27_ERR_OPEN_FAILED = -1,
  OVL27_ERR_READ_FAILED = -2,
  OVL27_ERR_ALLOC_FAILED = -4,
  OVL27_CHAR_STAR = 42,
  OVL27_CHAR_DOT = 46,
  OVL27_CHAR_M = 77,
  OVL27_CHAR_R = 82
};

static inline void ovl27_clear_block_scratch(uint8_t __far *block, int16_t zero) {
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_9) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_8) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_5) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_4) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_1) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_0) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_3) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_2) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_7) = (uint16_t)zero;
  *(uint16_t __far *)(block + OVL27_RES_BLK_SCRATCH_6) = (uint16_t)zero;
}

static inline void ovl27_copy_es_word_dx(uint16_t src_seg, uint16_t src_base, uint16_t src_off, uint16_t dst_seg, uint16_t dst_base, uint16_t dst_off) {
  dos_set_es(src_seg);
  /* @casm loc=dx */ uint16_t word_val = es_load16_off(src_base, src_off);
  dos_set_es(dst_seg);
  es_store16_off(dst_base, dst_off, word_val);
}

/* @casm-mem addr=0x0174 */
extern int16_t resource_phys0_address_low;
/* @casm-mem addr=0x0176 */
extern int16_t resource_phys0_address_high;
/* @casm-mem addr=0x0178 */
extern int16_t resource_phys0_default_low;
/* @casm-mem addr=0x017A */
extern int16_t resource_phys0_default_high;
/* @casm-mem addr=0x083E */
extern int16_t resource_icons_address_low;
/* @casm-mem addr=0x0840 */
extern int16_t resource_icons_address_high;
/* @casm-mem addr=0x0842 */
extern int16_t resource_building_address_low;
/* @casm-mem addr=0x0844 */
extern int16_t resource_building_address_high;
/* @casm-mem addr=0x23F2 */
extern int16_t resource_palette_destination_low;
/* @casm-mem addr=0x23F4 */
extern int16_t resource_palette_destination_high;
/* @casm-mem addr=0x23F6 */
extern int16_t resource_arena_offer_low;
/* @casm-mem addr=0x23F8 */
extern int16_t resource_arena_offer_high;
/* @casm-mem addr=0xA616 */
extern int16_t resource_arena_cursor_low;
/* @casm-mem addr=0xA618 */
extern int16_t resource_arena_cursor_high;
/* @casm-mem addr=0xA61A */
extern int16_t resource_requested_bytes_low;
/* @casm-mem addr=0xA61C */
extern int16_t resource_requested_bytes_high;
/* @casm-mem addr=0xA61E */
extern int16_t resource_arena_offer_size_low;
/* @casm-mem addr=0xA620 */
extern int16_t resource_arena_offer_size_high;

/* @casm-func addr=0x0000 seg=0x0000 size=33 cc=far-caller no-prologue label=ovl_27_thunk_1FDE pad-after=1 */
void ovl27_reset_resource_arena(void) {
  resource_arena_load_count = 0;
  resource_arena_cursor = resource_arena_base;
  resource_arena_remaining_low = OVL27_ARENA_SIZE_LO;
  resource_arena_remaining_high = OVL27_ARENA_SIZE_HI;
  return;
}

/* @casm-func addr=0x0022 seg=0x0000 size=49 cc=far-caller locals="uint16_t status" label=ovl_27_thunk_2E10 pad-after=1 */
uint16_t ovl27_allocate_resource_arena(void) {
  /* @casm frame=enter ret=leave */
  uint16_t status;
  status = 1;
  /* @casm wide=dx:ax */ uint32_t arena = (/* @casm form=far */ ovl27_allocate_system_arena(OVL27_ARENA_SIZE_LO, OVL27_ARENA_SIZE_HI));
  resource_arena_base = arena;
  /* @casm loc=ax */ uint16_t non_null = (uint16_t)(arena >> 16) | resource_arena_base_low;
  if (non_null != 0) {
    (/* @casm form=far */ ovl27_reset_resource_arena_local());
    status = 0;
  }
  return status;
}

/* @casm-func addr=0x0054 seg=0x0000 size=111 cc=far-caller locals="uint32_t result_addr, int16_t pad_06" label=ovl_27_thunk_1FD0 pad-after=1 */
uint32_t ovl27_load_from_resource_arena(void) {
  /* @casm frame=enter ret=leave */
  uint32_t result_addr;
  {
    /* @casm loc=cx */ int16_t lo = resource_arena_cursor_low;
    /* @casm loc=dx */ int16_t hi = resource_arena_cursor_high;
    resource_arena_offer_low = lo;
    resource_arena_offer_high = hi;
    lo = resource_arena_remaining_low;
    hi = resource_arena_remaining_high;
    resource_arena_offer_size_low = lo;
    resource_arena_offer_size_high = hi;
  }
  /* @casm wide=dx:ax */ uint32_t loaded = (/* @casm form=far */ ovl27_load_from_arena_entry());
  result_addr = loaded;
  if (/* @casm form=or */ loaded == 0) goto clear_offer;
  {
    /* @casm wide=dx:ax */ int32_t rem = (int32_t)resource_arena_remaining;
    if ((int32_t)resource_requested_bytes > rem) goto clear_offer;
  }
  /* @casm form=inc */ ++resource_arena_load_count;
  {
    /* @casm loc=ax form=moffs */ int16_t req_lo = resource_requested_bytes_low;
    resource_arena_cursor_low += req_lo;
    /* @casm loc=dx */ int16_t req_hi = resource_requested_bytes_high;
    resource_arena_remaining -= (((uint32_t)(uint16_t)req_hi << 16) | (uint16_t)req_lo);
  }
clear_offer:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    /* @casm form=moffs */ resource_arena_offer_high = zero;
    /* @casm form=moffs */ resource_arena_offer_low = zero;
  }
  return result_addr;
}

/* @casm-func addr=0x00C4 seg=0x0000 size=164 cc=far-caller locals="int16_t status" label=ovl_27_thunk_1AAC */
uint16_t ovl27_load_initial_resource_set(void) {
  /* @casm frame=enter ret=leave */
  int16_t status;
  status = 1;
  (/* @casm form=far */ ovl27_reset_resource_arena_local());
  {
    /* @casm loc=bx form=lea */ uint8_t *phys0 = resource_phys0_name;
    /* @casm wide=dx:ax */ uint32_t res = (/* @casm form=far */ ovl27_load_named_resource_local(phys0, OVL27_INITIAL_RESOURCE_BYTES));
    resource_phys0_address = res;
    /* @casm loc=dx */ int16_t res_hi = (int16_t)(res >> 16);
    if (((uint16_t)res_hi | (uint16_t)resource_phys0_address_low) == 0) goto done;
    if (/* @casm order=rtl */ resource_phys0_default == 0) {
      /* @casm loc=ax form=moffs */ int16_t lo = resource_phys0_address_low;
      /* @casm form=moffs */ resource_phys0_default_low = lo;
      resource_phys0_default_high = res_hi;
    }
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *icons = resource_icons_name;
    /* @casm wide=dx:ax */ uint32_t res = (/* @casm form=far */ ovl27_load_named_resource_local(icons, OVL27_INITIAL_RESOURCE_BYTES));
    resource_icons_address = res;
    if ((((uint16_t)(res >> 16)) | (uint16_t)resource_icons_address_low) == 0) goto done;
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *building = resource_building_name;
    /* @casm wide=dx:ax */ uint32_t res = (/* @casm form=far */ ovl27_load_named_resource_local(building, OVL27_INITIAL_RESOURCE_BYTES));
    resource_building_address = res;
    if ((((uint16_t)(res >> 16)) | (uint16_t)resource_building_address_low) == 0) goto done;
  }
  if ((int16_t)resource_arena_load_count < OVL27_INITIAL_RESOURCE_COUNT) {
    ovl27_report_load_failure(-82, 2, 42, resource_requested_bytes_low, resource_requested_bytes_high, resource_arena_remaining_low, resource_arena_remaining_high);
    /* @casm pad=nop2 */ return (uint16_t)status;
  }
  status = 0;
done:
  return (uint16_t)status;
}

/* @casm-thunk target=0x191f:0xfd0 label=loc_0168,.loc_0168 */
/* @casm-thunk target=0x191f:0xfde label=loc_016D,.loc_016D */

/* @casm-func addr=0x0172 seg=0x0000 size=1194 cc=far-caller reg-args=ax,bx spill-args=flags,name save-regs=di,si locals="int16_t input_table_bytes, uint8_t filename[80], int16_t prev_record_idx, int32_t file_pos, uint32_t pal_dst, uint8_t far *resource_block, uint8_t far *input_entries, int32_t hdr_size_copy, uint32_t data_cursor, uint16_t pad_6e[8], uint8_t header_buf[152], int32_t block_hdr_size, uint32_t temp_buf, uint8_t file_record[202], uint8_t *short_name, uint8_t allocation_name[20], uint32_t data_base, uint32_t rec_bytes, uint32_t result_block, int32_t req_bytes, int16_t header_read_len" label=ovl_27_thunk_2372 */
uint32_t ovl27_load_resource(int16_t flags, uint8_t *name) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t input_table_bytes;
  uint8_t filename[80];
  int16_t prev_record_idx;
  int32_t file_pos;
  uint32_t pal_dst;
  uint8_t far *resource_block;
  uint8_t far *input_entries;
  int32_t hdr_size_copy;
  uint32_t data_cursor;
  uint8_t header_buf[152];
  int32_t block_hdr_size;
  uint32_t temp_buf;
  uint8_t file_record[202];
  uint8_t *short_name;
  uint8_t allocation_name[20];
  uint32_t data_base;
  uint32_t rec_bytes;
  uint32_t result_block;
  int32_t req_bytes;
  int16_t header_read_len;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    (/* @casm order=rtl */ (input_entries = casm_far_ptr_from_u32(((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero)));
    (/* @casm order=rtl */ (resource_block = casm_far_ptr_from_u32(((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero)));
    (/* @casm order=rtl */ (result_block = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
    (/* @casm order=rtl */ (temp_buf = ((uint32_t)(uint16_t)zero << 16) | (uint16_t)zero));
    resource_context_code = OVL27_CTX_LOAD_RESOURCE;
    *(uint16_t *)file_record = (uint16_t)zero;
  }
  crt_strcpy(filename, name);
  if (/* @casm form=or */ crt_file_error_check(filename, OVL27_CHAR_DOT) == 0) {
    crt_strcat(filename, resource_default_extension);
  }
  crt_strcpy(allocation_name, resource_allocation_prefix);
  {
    /* @casm loc=ax */ uint8_t *sn = filename;
    short_name = sn;
    crt_strupr(sn);
  }
  if (filename[0] == OVL27_CHAR_STAR) {
    short_name = &filename[1];
  }
  {
    /* @casm loc=bx */ uint8_t *sn = short_name;
    if (sn[0] == OVL27_CHAR_R && sn[1] == OVL27_CHAR_M) {
      short_name += 2;
    }
  }
  crt_strncat(allocation_name, short_name, 6);
  if (/* @casm form=or */ (/* @casm form=lea */ ovl27_open_resource_file(resource_read_mode, 1, (uint8_t __far *)filename, (uint8_t __far *)file_record)) != 0) {
    resource_load_status = OVL27_ERR_OPEN_FAILED;
    /* @casm branch=near */ goto cleanup;
  }
  resource_load_status = OVL27_ERR_READ_FAILED;
  header_read_len = OVL27_RES_HDR_SIZE;
  if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(OVL27_RES_HDR_SIZE, 0, (uint8_t __far *)file_record, 1, 0, (uint8_t __far *)header_buf)) == 0) {
    /* @casm branch=near */ goto cleanup;
  }
  {
    /* @casm loc=ax */ int16_t count = *(int16_t *)(header_buf + OVL27_RES_HDR_ENTRY_COUNT);
    count <<= 4;
    input_table_bytes = count;
    count = *(int16_t *)(header_buf + OVL27_RES_HDR_ENTRY_COUNT);
    /* @casm loc=cx */ int16_t c_save = count;
    count = (count << 1) + c_save;
    count <<= 2;
    /* @casm form=imm16 */ count += OVL27_RES_BLK_HEADER_SIZE;
    /* @casm wide=dx:ax */ int32_t hdr_bytes = (int32_t)count;
    block_hdr_size = hdr_bytes;
    hdr_size_copy = hdr_bytes;
    req_bytes = hdr_bytes;
    if (((uint8_t)flags & OVL27_RES_FLAG_HEADER_ONLY) == 0 && header_buf[OVL27_RES_HDR_MODE] == 0) {
      hdr_bytes += *(int32_t *)(header_buf + OVL27_RES_HDR_DATA_BYTES);
      req_bytes = hdr_bytes;
    }
  }
  if (/* @casm order=rtl */ resource_arena_offer != 0) {
    /* @casm wide=dx:ax */ int32_t offer_sz = (int32_t)resource_arena_offer_size;
    if (req_bytes > offer_sz) goto after_offer;
    {
      /* @casm wide=dx:ax */ uint32_t offer = resource_arena_offer;
      resource_block = casm_far_ptr_from_u32(offer);
    }
  }
after_offer:
  {
    /* @casm wide=dx:ax */ int32_t req = req_bytes;
    resource_requested_bytes = (uint32_t)req;
    if (/* @casm form=or */ resource_block == 0) {
      /* @casm wide=dx:ax */ uint32_t alloc_rb = (/* @casm form=far */ ovl27_alloc_named_memory((int16_t)req, (int16_t)(req >> 16), (uint8_t __far *)allocation_name));
      resource_block = casm_far_ptr_from_u32(alloc_rb);
    }
  }
  if (/* @casm form=or */ resource_block == 0) {
alloc_fail:
    resource_load_status = OVL27_ERR_ALLOC_FAILED;
    /* @casm branch=near pad=nop */ goto cleanup;
  }
  {
    /* @casm wide=dx:ax */ int32_t tbl_sz = (int32_t)input_table_bytes;
    /* @casm wide=dx:ax */ uint32_t buf = (/* @casm form=far */ ovl27_allocate_system_arena((uint16_t)tbl_sz, (uint16_t)(tbl_sz >> 16)));
    input_entries = casm_far_ptr_from_u32(buf);
    if (/* @casm form=or */ buf == 0) goto alloc_fail;
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    ovl27_clear_block_scratch(resource_block, zero);
    if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(input_table_bytes, (int16_t)((int32_t)input_table_bytes >> 16), (uint8_t __far *)file_record, 1, zero, input_entries)) == 0) {
      resource_load_status = OVL27_ERR_READ_FAILED;
      /* @casm branch=near pad=nop */ goto cleanup;
    }
  }
  if (*(int16_t *)(header_buf + OVL27_RES_HDR_PRESENT_FLAG) == 0) {
    ovl27_report_load_failure(-7, 2, OVL27_CTX_LOAD_RESOURCE, 0, 0, 0, 0);
    /* @casm branch=near */ goto cleanup;
  }
  {
    /* @casm loc=di */ int16_t rec_off = *(int16_t *)(file_record + PACK_HDR_ITEM_POS);
    /* @casm loc=ax */ int16_t tmp = rec_off;
    rec_off <<= 2;
    rec_off += tmp;
    rec_off <<= 1;
    rec_bytes = *(uint32_t *)(file_record + PACK_HDR_FIRST_LOGICAL_SIZE_LO + rec_off);
  }
  if (/* @casm order=rtl */ resource_palette_destination != 0) {
    /* @casm wide=dx:ax */ uint32_t pd = resource_palette_destination;
    pal_dst = pd;
    /* @casm loc=cx form=sub-zero */ int16_t zero_cx = 0;
    (/* @casm order=rtl */ (temp_buf = ((uint32_t)(uint16_t)zero_cx << 16) | (uint16_t)zero_cx));
    if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(OVL27_PALETTE_BYTES, 0, (uint8_t __far *)file_record, 1, zero_cx, casm_far_ptr_from_u32(pd))) == 0) {
      /* @casm branch=near */ goto cleanup;
    }
  } else {
    (/* @casm order=rtl */ ovl27_fgetpos(*(uint16_t *)(file_record + PACK_HDR_STREAM), &file_pos));
    {
      /* @casm loc=di */ int16_t rec_idx = *(int16_t *)(file_record + PACK_HDR_ITEM_POS);
      /* @casm form=inc */ ++(*(int16_t *)(file_record + PACK_HDR_ITEM_POS));
      prev_record_idx = rec_idx;
      /* @casm loc=ax */ int16_t tmp = rec_idx;
      rec_idx <<= 2;
      rec_idx += tmp;
      rec_idx <<= 1;
      /* @casm wide=dx:ax */ int32_t seek_off = *(int32_t *)(file_record + PACK_HDR_FIRST_STORED_SIZE_LO + rec_idx);
      seek_off += file_pos;
      (/* @casm order=rtl */ ovl27_fseek(*(uint16_t *)(file_record + PACK_HDR_STREAM), seek_off, 0));
    }
  }
  *(uint8_t __far *)(resource_block + OVL27_RES_BLK_MODE) = header_buf[OVL27_RES_HDR_MODE];
  if (*(int16_t *)(header_buf + OVL27_RES_HDR_CLASS_FLAG) != 0 && *(int16_t *)(header_buf + OVL27_RES_HDR_CATEGORY) < OVL27_SIMPLE_CATEGORY_LIMIT) {
    *(uint16_t __far *)resource_block = 1;
  } else {
    *(uint16_t __far *)resource_block = 0;
  }
  *(uint16_t __far *)(resource_block + OVL27_RES_BLK_CATEGORY) = *(uint16_t *)(header_buf + OVL27_RES_HDR_CATEGORY);
  *(uint16_t __far *)(resource_block + OVL27_RES_BLK_ENTRY_COUNT) = *(uint16_t *)(header_buf + OVL27_RES_HDR_ENTRY_COUNT);
  *(uint16_t __far *)(resource_block + OVL27_RES_BLK_WORD_28) = *(uint16_t *)(header_buf + OVL27_RES_HDR_WORD_90);
  *(uint16_t __far *)(resource_block + OVL27_RES_BLK_WORD_2A) = *(uint16_t *)(header_buf + OVL27_RES_HDR_WORD_92);
  {
    /* @casm loc=si form=sub-zero */ int16_t i = 0;
    dos_set_es((uint16_t)((uint32_t)resource_block >> 16));
    do {
      /* @casm loc=di */ int16_t off2 = i << 1;
      /* @casm loc=ax */ uint16_t val = *(uint16_t *)(header_buf + OVL27_RES_HDR_TABLE + off2);
      /* @casm loc=bx */ uint16_t blk_off = (uint16_t)(uint32_t)resource_block;
      es_store16_off((uint16_t)(blk_off + (uint16_t)off2), OVL27_RES_BLK_TABLE, val);
      /* @casm form=inc */ ++i;
    } while (i < OVL27_RES_TABLE_WORDS);
  }
  {
    /* @casm loc=ax */ uint16_t base_off = (uint16_t)block_hdr_size + (uint16_t)(uint32_t)resource_block;
    /* @casm loc=dx */ uint16_t base_seg = (uint16_t)((uint32_t)resource_block >> 16);
    /* @casm wide=dx:ax */ uint32_t norm = normalize_far_pointer(base_off, base_seg);
    data_base = norm;
    data_cursor = norm;
  }
  {
    /* @casm loc=si form=sub-zero */ int16_t i = 0;
    /* @casm branch=short */ goto entry_cond;
entry_clear:
    {
      /* @casm loc=di */ uint16_t clr_off = (uint16_t)i;
      clr_off <<= 1;
      clr_off += (uint16_t)i;
      clr_off <<= 2;
      /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
      *(uint16_t __far *)(resource_block + clr_off + OVL27_RES_BLK_ENTRY_ADDR_HI) = zero;
      *(uint16_t __far *)(resource_block + clr_off + OVL27_RES_BLK_ENTRY_ADDR_LO) = zero;
    }
entry_next:
    /* @casm form=inc */ ++i;
entry_cond:
    if (/* @casm form=dir-rm */ *(int16_t __far *)(resource_block + OVL27_RES_BLK_ENTRY_COUNT) <= i) goto entry_done;
    {
      /* @casm loc=di */ uint16_t in_off = (uint16_t)i;
      in_off <<= 4;
      in_off += (uint16_t)(uint32_t)input_entries;
      dos_set_es((uint16_t)((uint32_t)input_entries >> 16));
      /* @casm loc=ax */ uint16_t w8 = es_load16_off(in_off, OVL27_RES_IN_WORD_08);
      /* @casm loc=bx */ uint16_t out_off = (uint16_t)i;
      out_off <<= 1;
      out_off += (uint16_t)i;
      out_off <<= 2;
      /* @casm loc=cx */ uint16_t in_seg = dos_get_es();
      out_off += (uint16_t)(uint32_t)resource_block;
      dos_set_es((uint16_t)((uint32_t)resource_block >> 16));
      es_store16_off(out_off, OVL27_RES_BLK_ENTRY_WORD_04, w8);
      /* @casm loc=ax */ uint16_t out_seg = dos_get_es();
      ovl27_copy_es_word_dx(in_seg, in_off, OVL27_RES_IN_WORD_0A, out_seg, out_off, OVL27_RES_BLK_ENTRY_WORD_06);
      ovl27_copy_es_word_dx(in_seg, in_off, OVL27_RES_IN_WORD_0C, out_seg, out_off, OVL27_RES_BLK_ENTRY_WORD_08);
      ovl27_copy_es_word_dx(in_seg, in_off, OVL27_RES_IN_WORD_0E, out_seg, out_off, OVL27_RES_BLK_ENTRY_WORD_0A);
      if (((uint8_t)flags & OVL27_RES_FLAG_HEADER_ONLY) != 0 || header_buf[OVL27_RES_HDR_MODE] != 0) goto entry_clear;
      {
        /* @casm wide=dx:ax */ uint32_t cur = data_cursor;
        es_store16_off(out_off, OVL27_RES_BLK_ENTRY_ADDR_LO, (uint16_t)cur);
        es_store16_off(out_off, OVL27_RES_BLK_ENTRY_ADDR_HI, (uint16_t)(cur >> 16));
        dos_set_es(in_seg);
        /* @casm loc=ax */ uint16_t next_off = (uint16_t)cur + es_load16_off(in_off, OVL27_RES_IN_DATA_BYTES);
        /* @casm loc=dx */ uint16_t cur_seg = (uint16_t)(cur >> 16);
        data_cursor = normalize_far_pointer(next_off, cur_seg);
      }
      /* @casm branch=near pad=nop2 */ goto entry_next;
    }
entry_done: ;
  }
  if (((uint8_t)flags & OVL27_RES_FLAG_HEADER_ONLY) == 0 && header_buf[OVL27_RES_HDR_MODE] == 0) {
    if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(*(int16_t *)(header_buf + OVL27_RES_HDR_DATA_BYTES), *(int16_t *)(header_buf + OVL27_RES_HDR_DATA_BYTES_HI), (uint8_t __far *)file_record, 1, 0, casm_far_ptr_from_u32(data_base))) == 0) {
      goto cleanup;
    }
  }
  {
    /* @casm wide=dx:ax */ uint32_t rb = (uint32_t)resource_block;
    result_block = rb;
  }
cleanup:
  if (*(uint16_t *)file_record != 0) {
    ovl27_close_resource_file((uint16_t __far *)file_record);
  }
  if (/* @casm form=or */ temp_buf != 0) {
    ovl27_release_buffer((uint16_t)temp_buf, (uint16_t)(temp_buf >> 16));
  }
  if (/* @casm form=or */ input_entries != 0) {
    (/* @casm order=rtl */ ovl27_release_buffer((uint16_t)(uint32_t)input_entries, (uint16_t)((uint32_t)input_entries >> 16)));
  }
  if (/* @casm form=or */ resource_block != 0) {
    /* @casm wide=dx:ax */ uint32_t rb = (uint32_t)resource_block;
    if ((/* @casm form=dir-rm */ resource_arena_offer != rb) && /* @casm form=or */ result_block == 0) {
      (/* @casm order=rtl */ ovl27_release_buffer((uint16_t)rb, (uint16_t)(rb >> 16)));
    }
  }
  return result_block;
}

/* @casm-func addr=0x061C seg=0x0000 size=178 cc=far-caller save-regs=di,si locals="int16_t dst_seg, uint16_t header_pad[1], uint16_t header_words[4], uint8_t filename[80], uint8_t file_record[202]" label=ovl_27_thunk_187A */
uint16_t ovl27_load_resource_table(uint8_t *name, int16_t max_rows, int16_t arg_0a, uint16_t dst_off_arg, uint16_t dst_seg_arg, int16_t flip_rows) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t dst_seg;
  uint16_t header_words[4];
  uint8_t filename[80];
  uint8_t file_record[202];
  /* @casm loc=si */ uint16_t status = 1;
  crt_strcpy(filename, name);
  ovl27_append_extension(resource_table_extension, filename);
  if (/* @casm form=or */ (/* @casm form=lea */ ovl27_open_resource_file(resource_table_mode, 0, (uint8_t __far *)filename, (uint8_t __far *)file_record)) != 0) goto done;
  if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(OVL27_TABLE_HEADER_BYTES, 0, (uint8_t __far *)file_record, 1, 0, (uint8_t __far *)header_words)) == 0) goto done;
  /* @casm loc=di */ uint16_t dst_off;
  {
    /* @casm loc=ax */ uint16_t off_in = dst_off_arg;
    /* @casm loc=dx */ uint16_t seg_in = dst_seg_arg;
    dst_off = off_in;
    dst_seg = (int16_t)seg_in;
  }
  if (flip_rows != 0) {
    /* @casm loc=dx */ int16_t row = max_rows;
    row -= (int16_t)header_words[0];
    /* @casm wide=dx:ax */ uint32_t addr = (/* @casm form=sub-zero */ ovl27_calc_array_elem_addr(0, row, (uint16_t *)&max_rows));
    dst_off = (uint16_t)addr;
    dst_seg = (int16_t)(addr >> 16);
  }
  {
    /* @casm wide=dx:ax */ int32_t total_bytes = (int32_t)(int16_t)header_words[1] * (int32_t)(int16_t)header_words[0];
    if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file_segoff((int16_t)total_bytes, (int16_t)(total_bytes >> 16), (uint8_t __far *)file_record, 1, 0, dst_off, (uint16_t)dst_seg)) == 0) goto done;
  }
  ovl27_close_resource_file((uint16_t __far *)file_record);
  /* @casm form=sub-zero */ status = 0;
done:
  return status;
}

/* @casm-func addr=0x06CE seg=0x0000 size=210 cc=far-caller save-regs=di,si locals="int16_t dst_seg, uint16_t header_pad[1], uint16_t header_words[4], uint8_t filename[80], uint8_t file_record[202]" label=ovl_27_thunk_044E */
uint16_t ovl27_load_resource_table_and_palette(uint8_t *name, int16_t max_rows, int16_t arg_0a, uint16_t dst_off_arg, uint16_t dst_seg_arg, int16_t flip_rows, uint16_t pal_off, uint16_t pal_seg) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t dst_seg;
  uint16_t header_words[4];
  uint8_t filename[80];
  uint8_t file_record[202];
  /* @casm loc=si */ uint16_t status = 1;
  crt_strcpy(filename, name);
  ovl27_append_extension(resource_palette_extension, filename);
  /* @casm branch=near */ if (/* @casm form=or */ (/* @casm form=lea */ ovl27_open_resource_file(resource_palette_mode, 0, (uint8_t __far *)filename, (uint8_t __far *)file_record)) != 0) goto done;
  if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file(OVL27_TABLE_HEADER_BYTES, 0, (uint8_t __far *)file_record, 1, 0, (uint8_t __far *)header_words)) == 0) goto done;
  /* @casm loc=di */ uint16_t dst_off;
  {
    /* @casm loc=ax */ uint16_t off_in = dst_off_arg;
    /* @casm loc=dx */ uint16_t seg_in = dst_seg_arg;
    dst_off = off_in;
    dst_seg = (int16_t)seg_in;
  }
  if (flip_rows != 0) {
    /* @casm loc=dx */ int16_t row = max_rows;
    row -= (int16_t)header_words[0];
    /* @casm wide=dx:ax */ uint32_t addr = (/* @casm form=sub-zero */ ovl27_calc_array_elem_addr(0, row, (uint16_t *)&max_rows));
    dst_off = (uint16_t)addr;
    dst_seg = (int16_t)(addr >> 16);
  }
  {
    /* @casm wide=dx:ax */ int32_t total_bytes = (int32_t)(int16_t)header_words[1] * (int32_t)(int16_t)header_words[0];
    if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file_segoff((int16_t)total_bytes, (int16_t)(total_bytes >> 16), (uint8_t __far *)file_record, 1, 0, dst_off, (uint16_t)dst_seg)) == 0) goto done;
  }
  if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file_segoff(OVL27_PALETTE_BYTES, 0, (uint8_t __far *)file_record, 1, 0, pal_off, pal_seg)) == 0) goto done;
  ovl27_close_resource_file((uint16_t __far *)file_record);
  /* @casm form=sub-zero */ status = 0;
done:
  return status;
}

/* @casm-func addr=0x07A0 seg=0x0000 size=254 cc=far-caller reg-args=bx spill-args=name save-regs=di,si locals="uint16_t pad_02[2], int16_t blob_size_hi, int16_t blob_size_lo, int16_t alloc_seg, int16_t pad_0c, int16_t ret_seg, int16_t ret_off, uint8_t name_field[20], uint8_t filename[80], uint8_t file_record[202]" label=ovl_27_thunk_2A86 */
uint32_t ovl27_load_named_blob(uint8_t *name) {
  /* @casm frame=enter save=di,si ret=leave */
  int16_t blob_size_hi;
  int16_t blob_size_lo;
  int16_t alloc_seg;
  int16_t ret_seg;
  int16_t ret_off;
  uint8_t name_field[20];
  uint8_t filename[80];
  uint8_t file_record[202];
  /* @casm loc=si */ uint16_t alloc_off;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    /* @casm wide=dx:ax */ int32_t zero_wide = (int32_t)zero;
    alloc_off = (uint16_t)zero_wide;
    alloc_seg = (int16_t)(zero_wide >> 16);
    ret_seg = (int16_t)zero_wide;
    ret_off = (int16_t)zero_wide;
    resource_context_code = OVL27_CTX_LOAD_BLOB;
    *(uint16_t *)file_record = (uint16_t)zero_wide;
  }
  crt_strcpy(filename, name);
  if (/* @casm form=or */ crt_file_error_check(filename, OVL27_CHAR_DOT) == 0) {
    crt_strcat(filename, resource_blob_extension);
  }
  {
    /* @casm loc=di */ uint8_t *short_name = filename;
    if (*short_name == OVL27_CHAR_STAR) short_name = &filename[1];
    crt_strncpy(name_field, short_name, 8);
  }
  if (/* @casm form=or */ (/* @casm form=lea */ ovl27_open_resource_file(resource_blob_mode, -1, (uint8_t __far *)filename, (uint8_t __far *)file_record)) != 0) goto cleanup;
  {
    /* @casm loc=ax */ int16_t sz_lo = *(int16_t *)(file_record + PACK_HDR_FIRST_LOGICAL_SIZE_LO);
    /* @casm loc=dx */ int16_t sz_hi = *(int16_t *)(file_record + PACK_HDR_FIRST_LOGICAL_SIZE_HI);
    blob_size_lo = sz_lo;
    blob_size_hi = sz_hi;
    /* @casm wide=dx:ax */ uint32_t alloc = (/* @casm form=far */ ovl27_alloc_named_memory(sz_lo, sz_hi, (uint8_t __far *)name_field));
    alloc_off = (uint16_t)alloc;
    alloc_seg = (int16_t)(alloc >> 16);
    if (/* @casm form=or */ alloc == 0) goto cleanup;
  }
  if (/* @casm form=or */ (/* @casm form=far */ ovl27_read_resource_file_segoff(blob_size_lo, blob_size_hi, (uint8_t __far *)file_record, 1, 0, alloc_off, (uint16_t)alloc_seg)) != 0) {
    /* @casm loc=ax */ int16_t seg = alloc_seg;
    ret_off = (int16_t)alloc_off;
    ret_seg = seg;
  }
cleanup:
  if (((uint16_t)alloc_seg | alloc_off) != 0 && ((uint16_t)ret_seg | (uint16_t)ret_off) == 0) {
    /* @casm loc=ax */ int16_t seg = alloc_seg;
    (/* @casm order=rtl */ ovl27_release_buffer(alloc_off, (uint16_t)seg));
  }
  if (*(uint16_t *)file_record != 0) {
    ovl27_close_resource_file((uint16_t __far *)file_record);
  }
  return ((uint32_t)(uint16_t)ret_seg << 16) | (uint16_t)ret_off;
}
