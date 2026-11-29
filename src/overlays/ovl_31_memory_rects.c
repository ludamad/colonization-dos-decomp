/* VROOMM module 31 — memory management, rectangle preservation, and arena cursors (1,790 bytes). */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_types.h"

struct OverlayAllocatedBlock {
  uint16_t width;
  uint16_t height;
  uint32_t address;
};

struct OverlayMemoryCursorWords {
  uint8_t kind;
  uint8_t owns_block;
  uint16_t block_offset;
  uint16_t block_segment;
  uint16_t next_offset;
  uint16_t next_segment;
  uint16_t capacity_low;
  uint16_t capacity_high;
  uint16_t remaining_low;
  uint16_t remaining_high;
};

/* Negative modes identify the retained rectangle or a numbered save slot. */
enum Ovl31RectangleMode {
  OVL31_RECT_PRESERVED = -1,
  OVL31_RECT_SKIP_SLOTS = -2,
  OVL31_RECT_FAILED = -3,
  OVL31_RECT_TRY_PRESERVE = -8,
  OVL31_RECT_FIRST_SLOT = -10,
  OVL31_RECT_LAST_SLOT = -19,
  OVL31_RECT_MODE_SPAN = 9
};

enum Ovl31MemoryConst {
  OVL31_PARAGRAPH_BYTES = 16,
  OVL31_PARAGRAPH_SHIFT = 4,
  OVL31_PARAGRAPH_MASK = 15,
  OVL31_CURSOR_ALLOC_ERROR = -60,
  OVL31_CURSOR_RESERVE_ERROR = -61,
  OVL31_MEMORY_ERROR_SEVERITY = 2
};

/* Local overlay stubs and resident helper aliases. */
/* @casm-stub addr=0x04A8 seg=0x0000 cc=far-callee reg-args=dx,ax */
extern uint32_t ovl31_allocate_named_local(int16_t size_high, int16_t size_low, uint8_t far *name);
/* @casm-stub addr=0x1A1F:0x0E90 cc=far-callee reg-args=ax,dx */
extern uint32_t ovl31_allocate_named_far(uint16_t size_low, uint16_t size_high, uint8_t far *name);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern uint16_t ovl31_release_address(uint32_t address);
/* @casm-stub addr=0x04F8 seg=0x0000 cc=far-caller */
extern int32_t ovl31_query_conventional_local(void);
/* @casm-stub addr=0x1A1F:0x0FBC cc=far-caller */
extern int32_t ovl31_query_extended(void);
/* @casm-stub addr=0x04AD seg=0x0000 cc=far-callee */
extern void ovl31_invoke_callback_local(uint32_t callback);
/* @casm-stub addr=0x1A1F:0x0FA0 cc=far-callee reg-args=bx,ax,dx */
extern uint16_t ovl31_alloc_named_desc_bx_ax_dx(uint8_t *descriptor, int16_t height, int16_t width, uint8_t *name);
/* @casm-stub addr=0x191F:0x027A cc=far-caller */
extern uint32_t ovl31_max_available_memory_far(void);
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=bx,ax,dx */
extern void ovl31_report_cursor_error(uint16_t kind, int16_t error_code, int16_t severity, uint32_t available, int16_t requested_low, int16_t requested_high);
/* @casm-stub addr=0x1A1F:0x0F96 cc=far-callee reg-args=bx,ax,dx note="Same resident entry, with the caller staging BX before AX and DX." */
extern int16_t find_free_save_slot_and_write_bx_first(uint16_t *array_descriptor, int16_t array_x, int16_t first_record, int16_t record_count, int16_t record_size);
/* @casm-stub addr=0x181F:0x0ECC cc=far-callee reg-args=bx,ax,dx */
extern int16_t ovl31_clip_rectangle(uint16_t *descriptor, int16_t *x, int16_t *y, int16_t *width, int16_t *height);
/* @casm-stub addr=0x181F:0x033A cc=far-callee reg-args=ax,dx,bx */
extern uint16_t ovl31_copy_rectangle(int16_t x, int16_t y, int16_t offset, int16_t width, int16_t height, int16_t row, uint16_t dw, uint16_t dh, uint16_t dlo, uint16_t dhi, uint16_t sw, uint16_t sh, uint16_t slo, uint16_t shi);
/* @casm-stub addr=0x1A1F:0x0F8C cc=far-callee reg-args=ax,dx,bx */
extern void ovl31_read_save_slot_records(int16_t slot_index, uint16_t retain, uint16_t *descriptor, int16_t width, int16_t height, int16_t y, int16_t x);
/* @casm-stub addr=0x1A1F:0x0FDE cc=far-caller */
extern uint32_t ovl31_xms_alloc_block(uint32_t size);
/* @casm-stub addr=0x1A1F:0x0F7E cc=far-caller reg-args=bx */
extern uint16_t release_rectangle_block(uint8_t *descriptor);

/* DS-resident memory subsystem globals. */
/* @casm-mem addr=0x2662 */
extern uint32_t conventional_low_water;
/* @casm-mem addr=0x266A */
extern uint32_t extended_low_water;
/* @casm-mem addr=0xA64C */
extern uint32_t saved_conventional_low_water;
/* @casm-mem addr=0xA650 */
extern uint32_t saved_extended_low_water;
/* @casm-mem addr=0x2D28 */
extern struct OverlayAllocatedBlock preserved_rectangle;
/* @casm-mem addr=0x2D28 */
extern uint8_t preserved_rectangle_record[8];
/* @casm-mem addr=0x2622 */
extern uint16_t retain_preserved_rectangle;
/* @casm-mem addr=0x2618 */
extern uint8_t preserve_allocation_name[10];
/* @casm-mem addr=0x2674 */
extern uint8_t system_allocation_name[6];
/* @casm-mem addr=0x2672 */
extern uint16_t allocation_callback_active;
/* @casm-mem addr=0x266E */
extern uint32_t allocation_callback_address;
/* @casm-mem addr=0x2652 */
extern uint32_t memory_request_bytes;
/* @casm-mem addr=0x2656 */
extern uint32_t conventional_free_bytes;
/* @casm-mem addr=0x265A */
extern uint32_t extended_free_bytes;
/* @casm-mem addr=0x264D */
extern uint8_t conventional_initialized;
/* @casm-mem addr=0x264E */
extern uint8_t extended_initialized;
/* @casm-mem addr=0x264F */
extern uint8_t allocation_failed;
/* @casm-mem addr=0x265E */
extern uint32_t conventional_initial_free;
/* @casm-mem addr=0x2666 */
extern uint32_t extended_initial_free;

/* Split-word views for 16-bit watermark and address tracking. */
/* @casm-mem addr=0xA64C */
extern int16_t saved_conventional_low_water_low;
/* @casm-mem addr=0xA64E */
extern int16_t saved_conventional_low_water_high;
/* @casm-mem addr=0xA650 */
extern int16_t saved_extended_low_water_low;
/* @casm-mem addr=0xA652 */
extern int16_t saved_extended_low_water_high;
/* @casm-mem addr=0x2662 */
extern int16_t conventional_low_water_low;
/* @casm-mem addr=0x2664 */
extern int16_t conventional_low_water_high;
/* @casm-mem addr=0x266A */
extern int16_t extended_low_water_low;
/* @casm-mem addr=0x266C */
extern int16_t extended_low_water_high;
/* @casm-mem addr=0x2652 */
extern int16_t memory_request_bytes_low;
/* @casm-mem addr=0x2654 */
extern int16_t memory_request_bytes_high;
/* @casm-mem addr=0x2656 */
extern int16_t conventional_free_bytes_low;
/* @casm-mem addr=0x2658 */
extern int16_t conventional_free_bytes_high;
/* @casm-mem addr=0x265A */
extern int16_t extended_free_bytes_low;
/* @casm-mem addr=0x265C */
extern int16_t extended_free_bytes_high;
/* @casm-mem addr=0x265E */
extern int16_t conventional_initial_free_low;
/* @casm-mem addr=0x2660 */
extern int16_t conventional_initial_free_high;
/* @casm-mem addr=0x2666 */
extern int16_t extended_initial_free_low;
/* @casm-mem addr=0x2668 */
extern int16_t extended_initial_free_high;
/* @casm-mem addr=0x2D2C */
extern int16_t preserved_rectangle_address_low;
/* @casm-mem addr=0x2D2E */
extern int16_t preserved_rectangle_address_high;

/* @casm-func addr=0x0000 seg=0x0000 size=189 cc=far-callee reg-args=bx,ax spill-args=descriptor save-regs=di,si locals="int16_t saved_mode" label=ovl_31_thunk_2364 pad-after=1 */
int16_t ovl31_preserve_or_save_rectangle(uint16_t *descriptor, int16_t mode, int16_t width, int16_t height, int16_t y, int16_t x) {
  int16_t saved_mode;
  int16_t requested_mode = mode;
  /* @casm loc=di */ int16_t result_mode = OVL31_RECT_FAILED;
  saved_mode = result_mode;
  /* Keep the initial result store before the deferred frame-address pushes. */
clip_rectangle:
  {
    uint16_t *clip_descriptor = descriptor;
    int16_t *clip_x = &x;
    int16_t *clip_y = &y;
    /* @casm branch=near */ if (/* @casm form=or */ ovl31_clip_rectangle(clip_descriptor, clip_x, clip_y, &width, &height) != 0) goto return_saved_mode;
  }
  if (requested_mode != OVL31_RECT_TRY_PRESERVE) goto try_save_slot;
  ovl31_alloc_named_desc_bx_ax_dx(/* @casm form=lea */ preserved_rectangle_record, height, width, preserve_allocation_name);
  {
    int16_t address_bits = preserved_rectangle_address_high;
    if ((address_bits |= preserved_rectangle_address_low) == 0) goto try_save_slot;
  }
  {
    uint16_t *record = descriptor;
    ovl31_copy_rectangle(x, y, 0, width, height, 0, preserved_rectangle.width, preserved_rectangle.height, (uint16_t)preserved_rectangle_address_low, (uint16_t)preserved_rectangle_address_high, record[0], record[1], record[2], record[3]);
  }
  saved_mode = OVL31_RECT_PRESERVED;
  goto return_saved_mode;
try_save_slot:
  if (requested_mode == OVL31_RECT_SKIP_SLOTS) goto save_failed;
  {
    int16_t slot_index = find_free_save_slot_and_write_bx_first(descriptor, x, y, width, height);
    requested_mode = slot_index;
  }
  /* @casm form=or */ if (requested_mode < 0) goto save_failed;
  result_mode = OVL31_RECT_FIRST_SLOT;
  result_mode -= requested_mode;
  saved_mode = result_mode;
return_saved_mode:
  requested_mode = saved_mode;
  goto return_mode;
save_failed:
  requested_mode = OVL31_RECT_FAILED;
return_mode:
  return requested_mode;
}

/* @casm-func addr=0x00BE seg=0x0000 size=163 cc=far-callee reg-args=bx,ax spill-args=descriptor save-regs=si label=ovl_31_thunk_238A pad-after=1 */
void ovl31_restore_rectangle(uint16_t *descriptor, int16_t mode, int16_t width, int16_t height, int16_t y, int16_t x) {
  int16_t restore_mode = mode;
clip_rectangle:
  {
    uint16_t *clip_descriptor = descriptor;
    int16_t *clip_x = &x;
    int16_t *clip_y = &y;
    if (/* @casm form=or */ ovl31_clip_rectangle(clip_descriptor, clip_x, clip_y, &width, &height) != 0) goto done;
  }
  /* The mode range is dispatched by the original subtract-and-branch chain. */
  int16_t mode_selector = restore_mode;
  mode_selector -= OVL31_RECT_LAST_SLOT;
  /* @casm flags=reuse */ if (mode_selector < 0) goto done;
  mode_selector -= OVL31_RECT_MODE_SPAN;
  /* @casm flags=reuse */ if (mode_selector <= 0) goto restore_slot;
  mode_selector -= OVL31_RECT_MODE_SPAN;
  if (mode_selector == 0) goto restore_preserved;
  /* @casm pad=nop */ return;
restore_slot:
  {
    int16_t slot = /* @casm form=lea */ (restore_mode + 10);
    slot = ~slot;
    /* @casm form=inc */ ++slot;
    uint16_t *slot_desc = descriptor;
    uint16_t retain = retain_preserved_rectangle;
    ovl31_read_save_slot_records(slot, retain, slot_desc, width, height, y, x);
  }
  /* @casm pad=nop */ return;
restore_preserved:
  ovl31_copy_rectangle(0, 0, x, width, height, y, descriptor[0], descriptor[1], descriptor[2], descriptor[3], preserved_rectangle.width, preserved_rectangle.height, (uint16_t)preserved_rectangle_address_low, (uint16_t)preserved_rectangle_address_high);
  if (retain_preserved_rectangle == 0) {
    (/* @casm form=lea */ release_rectangle_block(preserved_rectangle_record));
  }
done:
  return;
}

/* @casm-func addr=0x0162 seg=0x0000 size=58 cc=far-caller reg-args=dx,ax,bx spill-args=width,height,descriptor save-regs=si label=ovl_31_thunk_2E02 */
uint16_t ovl31_allocate_block_descriptor(uint16_t width, uint16_t height, uint16_t *descriptor) {
  /* @casm loc=cx */ uint16_t rows = height;
  uint16_t cols = width;
  uint32_t size = (uint32_t)cols * rows;
  uint16_t *block = descriptor;
  uint32_t address = ovl_31_thunk_029A((uint16_t)(size >> 16), (uint16_t)size);
  block[2] = (uint16_t)address;
  block[3] = (uint16_t)(address >> 16);
  {
    uint16_t high = (uint16_t)(address >> 16);
    if ((high | block[2]) == 0) {
      /* @casm form=sub-zero */ uint16_t zero = 0;
      return zero;
    }
  }
  {
    uint16_t saved_height = height;
    uint16_t *out = descriptor;
    out[1] = saved_height;
    out[0] = width;
  }
  return 0xFFFF;
}

/* @casm-func addr=0x019C seg=0x0000 size=66 cc=far-callee reg-args=dx,ax,bx spill-args=width,height,descriptor save-regs=si label=ovl_31_thunk_2FA0 */
uint16_t ovl31_allocate_named_descriptor(uint16_t width, uint16_t height, uint16_t *descriptor, uint8_t *name) {
  /* @casm loc=cx */ uint16_t rows = height;
  uint16_t cols = width;
  uint32_t size = (uint32_t)cols * rows;
  /* @casm loc=si */ uint16_t *block = descriptor;
  uint32_t address = (/* @casm order=rtl */ ovl31_allocate_named_far((uint16_t)size, (uint16_t)(size >> 16), (uint8_t far *)name));
  block[2] = (uint16_t)address;
  block[3] = (uint16_t)(address >> 16);
  {
    uint16_t high = (uint16_t)(address >> 16);
    if ((high | block[2]) == 0) {
      /* @casm form=sub-zero */ uint16_t zero = 0;
      return zero;
    }
  }
  {
    uint16_t saved_height = height;
    uint16_t *out = descriptor;
    out[1] = saved_height;
    out[0] = width;
  }
  return 0xFFFF;
}

/* @casm-func addr=0x01DE seg=0x0000 size=55 cc=far-caller reg-args=bx spill-args=descriptor locals="uint16_t released" label=ovl_31_thunk_2F7E pad-after=1 */
uint16_t ovl31_release_block_descriptor(uint16_t *descriptor) {
  uint16_t released;
  released = 0;
  {
    uint16_t *block = descriptor;
    uint16_t high = block[3];
    if ((high | block[2]) != 0) {
      (/* @casm order=rtl */ ovl_31_thunk_11A8__far_191F_01A8(block[2], block[3]));
      released = 0xFFFF;
    }
  }
  {
    uint16_t *out = descriptor;
    /* @casm form=sub-zero */ uint16_t zero = 0;
    out[3] = zero;
    out[2] = zero;
    out[1] = zero;
    out[0] = zero;
  }
  return released;
}

/* @casm-func addr=0x0216 seg=0x0000 size=28 cc=far-caller label=ovl_31_thunk_2FAE */
void ovl31_invoke_allocation_callback(void (far *callback)(void)) {
  if (callback != 0) {
    allocation_callback_active = 1;
    callback();
    allocation_callback_active = 0;
  }
  return;
}

/* @casm-func addr=0x0232 seg=0x0000 size=381 cc=far-callee reg-args=dx,ax spill-args=size_high,size_low locals="int16_t extended_high, int16_t extended_low, int16_t address_segment, int16_t address_offset, int16_t fits_extended, int16_t paragraphs, int16_t available_high, int16_t available_low, int16_t conventional_high, int16_t conventional_low" label=ovl_31_thunk_2E90 pad-after=1 */
uint32_t ovl31_allocate_named_memory(int16_t size_high, int16_t size_low, int16_t name_offset, int16_t name_segment) {
  int16_t extended_high;
  int16_t extended_low;
  int16_t address_segment;
  int16_t address_offset;
  int16_t fits_extended; /* Written to the original frame even though not read here. */
  int16_t paragraphs;
  int16_t available_high; /* Selected pool size, high word. */
  int16_t available_low;
  int16_t conventional_high;
  int16_t conventional_low;
  /* @casm loc=cx form=sub-zero */ int16_t empty_address = 0;
  address_segment = empty_address;
  address_offset = empty_address;
  {
    int16_t req_hi = size_high;
    /* @casm loc=ax */ int16_t req_lo = size_low;
    if (/* @casm form=or */ req_hi > 0) goto size_ok;
    /* @casm flags=reuse */ if (req_hi >= 0) goto check_lo;
    /* @casm branch=near */ goto finish;
  check_lo:
    if (/* @casm form=or */ req_lo != 0) goto size_ok;
    /* @casm branch=near */ goto finish;
  }
size_ok:
  {
    uint32_t conventional = ovl_31_thunk_2FC6__far_1A1F_0FC6();
    conventional_low = (int16_t)(uint16_t)conventional;
    conventional_high = (int16_t)(uint16_t)(conventional >> 16);
  }
  {
    uint32_t extended = ovl31_query_extended();
    extended_low = (int16_t)(uint16_t)extended;
    extended_high = (int16_t)(uint16_t)(extended >> 16);
  }
  {
    uint32_t req_val = casm_make32((uint16_t)size_high, (uint16_t)size_low);
    memory_request_bytes = req_val;
  }
  {
    int16_t ext_lo;
    /* @casm loc=bx */ int16_t ext_hi;
    {
      int16_t conv_lo = conventional_low;
      int16_t conv_hi = conventional_high;
      conventional_free_bytes_low = conv_lo;
      conventional_free_bytes_high = conv_hi;
      ext_lo = extended_low;
      ext_hi = extended_high;
      extended_free_bytes_low = ext_lo;
      extended_free_bytes_high = ext_hi;
      if (conventional_initialized == 0) {
        conventional_initial_free_low = conv_lo;
        conventional_initial_free_high = conv_hi;
        conventional_low_water_low = conv_lo;
        conventional_low_water_high = conv_hi;
        conventional_initialized = 1;
      }
    }
    if (extended_initialized == 0) {
      int16_t e_lo = ext_lo;
      int16_t e_hi = ext_hi;
      extended_initial_free_low = e_lo;
      extended_initial_free_high = e_hi;
      extended_low_water_low = e_lo;
      extended_low_water_high = e_hi;
      extended_initialized = 1;
    }
    {
      int16_t req_lo = size_low;
      /* @casm loc=dx */ int16_t req_hi = size_high;
      if (ext_hi < req_hi) goto request_exceeds_extended;
      if (ext_hi > req_hi) goto request_fits_extended;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto request_exceeds_extended;
    request_fits_extended:
      req_lo = 1;
      /* @casm pad=nop */ goto store_extended_fit;
    request_exceeds_extended:
      /* @casm form=sub-zero */ req_lo = 0;
    store_extended_fit:
      fits_extended = req_lo;
      req_lo = size_low;
      if (ext_hi < req_hi) goto use_conv;
      if (ext_hi > req_hi) goto use_ext;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto use_conv;
    use_ext:
      req_lo = ext_lo;
      req_hi = ext_hi;
      goto store_avail;
    use_conv:
      req_lo = conventional_low;
      req_hi = conventional_high;
    store_avail:
      available_low = req_lo;
      available_high = req_hi;
    }
    {
      int16_t para = (int16_t)(((int32_t)casm_make32((uint16_t)size_high, (uint16_t)size_low)) >> OVL31_PARAGRAPH_SHIFT);
      /* @casm form=inc */ ++para;
      paragraphs = para;
    }
    {
      /* @casm loc=ax */ int16_t req_lo = size_low;
      int16_t req_hi = size_high;
      if (ext_hi < req_hi) goto try_dos;
      if (ext_hi > req_hi) goto do_xms;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto try_dos;
    do_xms:
      {
        uint32_t xms_addr = ovl31_xms_alloc_block(casm_make32((uint16_t)req_hi, (uint16_t)req_lo));
        address_offset = (int16_t)(uint16_t)xms_addr;
        address_segment = (int16_t)(uint16_t)(xms_addr >> 16);
        {
          /* @casm loc=dx */ uint16_t xms_hi = (uint16_t)(xms_addr >> 16);
          if ((xms_hi |= (uint16_t)xms_addr) == 0) goto try_dos;
        }
      }
    }
  }
  {
    int32_t ext_after = ovl31_query_extended();
    extended_low = (int16_t)(uint16_t)ext_after;
    extended_high = (int16_t)(uint16_t)((uint32_t)ext_after >> 16);
    available_low = (int16_t)(uint16_t)ext_after;
    available_high = (int16_t)(uint16_t)((uint32_t)ext_after >> 16);
    if (ext_after >= (int32_t)extended_low_water) goto finish;
    extended_low_water = (uint32_t)ext_after;
    goto finish;
  }
try_dos:
  {
    uint16_t seg = dos_alloc_paragraphs((uint16_t)paragraphs);
    if (seg == 0) goto after_dos;
    address_offset = 0;
    address_segment = (int16_t)seg;
    /* @casm pad=nop */ goto after_dos;
  }
after_dos:
  {
    int32_t conv_after = (int32_t)ovl_31_thunk_2FC6__far_1A1F_0FC6();
    if (conv_after >= (int32_t)conventional_low_water) goto finish;
    conventional_low_water = (uint32_t)conv_after;
  }
finish:
  {
    int16_t hi = address_segment;
    uint8_t failed;
    if ((hi |= address_offset) == 0) {
      failed = 1;
    } else {
      /* @casm form=sub-zero */ failed = 0;
    }
    allocation_failed = failed;
  }
  return casm_make32((uint16_t)address_segment, (uint16_t)address_offset);
}

/* @casm-func addr=0x03B0 seg=0x0000 size=9 cc=far-caller reg-args=dx,ax no-prologue label=ovl_31_thunk_029A pad-after=1 */
uint32_t ovl31_allocate_system_memory(int16_t size_high, int16_t size_low) {
  return (ovl31_allocate_named_local(size_high, size_low, (uint8_t __far *)system_allocation_name));
}

/* @casm-func addr=0x03BA seg=0x0000 size=80 cc=far-callee locals="int16_t memory_kind, int16_t block_segment, int16_t release_status" label=ovl_31_thunk_11A8 */
int16_t ovl31_release_memory(uint8_t far *block) {
  int16_t memory_kind;
  int16_t block_segment;
  int16_t release_status;
  int16_t result;
  block_segment = casm_far_segment(block);
  if ((uint16_t)block_segment >= 0xA000U) {
    result = 1;
  } else {
    /* @casm form=sub-zero */ result = 0;
  }
  memory_kind = result;
  if ((/* @casm form=dec */ --result) != 0) goto free_dos;
  result = (int16_t)xms_free_block(casm_far_offset(block), casm_far_segment(block));
  goto done_free;
free_dos:
  result = dos_free_block(block);
done_free:
  release_status = result;
  ovl31_invoke_callback_local(allocation_callback_address);
  return release_status;
}

/* @casm-func addr=0x040A seg=0x0000 size=45 cc=far-callee reg-args=dx,ax spill-args=size_high,size_low locals="int16_t paragraphs" pad-after=1 */
int16_t ovl31_resize_conventional_block_local(int16_t size_high, int16_t size_low, uint8_t far *block) {
  int16_t paragraphs;
  {
    int32_t size = (int32_t)casm_make32((uint16_t)size_high, (uint16_t)size_low);
    size >>= OVL31_PARAGRAPH_SHIFT;
    int16_t p = (int16_t)(uint16_t)size;
    /* @casm form=inc */ ++p;
    paragraphs = p;
  }
  return dos_resize_block(block, (uint16_t)paragraphs);
}

/* @casm-func addr=0x0438 seg=0x0000 size=29 cc=far-caller no-prologue pad-after=1 */
void ovl31_snapshot_low_watermarks(void) {
  saved_conventional_low_water = conventional_low_water;
  saved_extended_low_water = extended_low_water;
  return;
}

/* @casm-func addr=0x0456 seg=0x0000 size=81 cc=far-caller no-prologue pad-after=1 */
void ovl31_restore_low_watermarks(void) {
  int32_t available = ovl_31_thunk_2FC6__far_1A1F_0FC6();
  if (available > (int32_t)saved_conventional_low_water) goto saved_conventional;
  available = ovl_31_thunk_2FC6__far_1A1F_0FC6();
  goto store_conventional;
saved_conventional:
  available = saved_conventional_low_water;
store_conventional:
  conventional_low_water = available;
  available = ovl31_query_extended();
  if (available > (int32_t)saved_extended_low_water) goto saved_extended;
  available = ovl31_query_extended();
  goto store_extended;
saved_extended:
  available = saved_extended_low_water;
store_extended:
  extended_low_water = available;
  return;
}

/* Tail veneers preserve the original overlay call entry points. */
/* @casm-thunk target=0x1a1f:0xe90 label=allocate_named_tail */
/* @casm-thunk target=0x1a1f:0xfae label=invoke_callback_tail */

/* @casm-func addr=0x04B2 seg=0x0000 size=28 cc=far-caller label=ovl_31_thunk_2FC6 */
uint32_t ovl31_query_conventional_bytes(void) {
  return dos_query_max_conventional_bytes();
}

/* @casm-func addr=0x04CE seg=0x0000 size=39 cc=far-caller locals="int16_t conventional_high, uint16_t conventional_low, uint16_t unused_frame_words[2]" label=ovl_31_thunk_127A pad-after=1 */
int32_t ovl31_max_available_memory(void) {
  int16_t conventional_high;
  uint16_t conventional_low;
  uint16_t unused_frame_words[2];
  int16_t high;
  uint16_t low;
  {
    int32_t available = (ovl31_query_conventional_local());
    conventional_low = (uint16_t)available;
    conventional_high = (int16_t)((uint32_t)available >> 16);
    available = ovl31_query_extended();
    high = (int16_t)((uint32_t)available >> 16);
    low = (uint16_t)available;
  }
  if ((int32_t)(((uint32_t)(uint16_t)high << 16) | low) >= (int32_t)(((uint32_t)(uint16_t)conventional_high << 16) | conventional_low)) goto done;
  high = conventional_high;
  low = conventional_low;
done:
  return (int32_t)(((uint32_t)(uint16_t)high << 16) | low);
}

/* @casm-func addr=0x04F6 seg=0x0000 size=1 cc=far-caller no-prologue pad-after=1 */
void ovl31_unused_return_stub(void) {
  return;
}

/* @casm-thunk target=0x1a1f:0xfc6 label=query_conventional_tail */
/* @casm-pad bytes=1 byte=0x00 */

/* @casm-func addr=0x04FE seg=0x0000 size=143 cc=far-callee reg-args=ax save-regs=si locals="uint16_t failed" label=ovl_31_thunk_0048 pad-after=1 */
uint16_t ovl31_init_owned_cursor(uint16_t kind, uint8_t far *name, uint16_t size_low, uint16_t size_high, struct OverlayMemoryCursor far *cursor) {
  uint16_t failed;
  /* @casm loc=cx */ uint16_t kind_copy;
  uint16_t saved_kind;
  failed = 1;
  kind_copy = kind;
  cursor->kind = (uint8_t)kind;
  saved_kind = kind_copy;
  {
    uint32_t address = (/* @casm order=rtl */ ovl31_allocate_named_far(size_low, size_high, name));
    uint16_t cursor_off = casm_far_offset(cursor);
    dos_set_es(casm_far_segment(cursor));
    dos_es_store16(cursor_off + 2, (uint16_t)address);
    dos_es_store16(cursor_off + 4, (uint16_t)(address >> 16));
    {
      uint16_t high = (uint16_t)(address >> 16);
      if ((high | dos_es_load16(cursor_off + 2)) != 0) goto init_fields;
    }
    (/* @casm order=rtl */ ovl31_report_cursor_error(saved_kind, OVL31_CURSOR_ALLOC_ERROR, OVL31_MEMORY_ERROR_SEVERITY, ovl31_max_available_memory_far(), size_low, size_high));
    goto done;
  }
init_fields:
  cursor->owns_block = 1;
  {
    uint32_t base = (cursor->block_address);
    cursor->next_address = base;
  }
  {
    uint32_t size = ((uint32_t)size_high << 16) | size_low;
    cursor->remaining = size;
    cursor->capacity = size;
  }
  failed = 0;
done:
  return failed;
}

/* @casm-func addr=0x058E seg=0x0000 size=62 cc=far-callee reg-args=ax label=ovl_31_thunk_2356 */
void ovl31_init_borrowed_cursor(uint16_t kind, uint16_t extent_low, uint16_t extent_high, uint16_t address_offset, uint16_t address_segment, struct OverlayMemoryCursor far *cursor) {
  cursor->owns_block = 0;
  cursor->kind = (uint8_t)kind;
  uint32_t address = ((uint32_t)address_segment << 16) | address_offset;
  cursor->next_address = address;
  cursor->block_address = address;
  uint32_t extent = ((uint32_t)extent_high << 16) | extent_low;
  cursor->remaining = extent;
  cursor->capacity = extent;
}

/* @casm-func addr=0x05CC seg=0x0000 size=59 cc=far-callee pad-after=1 */
void ovl31_release_cursor(struct OverlayMemoryCursor far *cursor) {
  uint16_t cursor_offset = casm_far_offset(cursor);
  uint16_t zero;
  dos_set_es(casm_far_segment(cursor));
  if (dos_es_load8(cursor_offset + 1) != 0) {
    ovl_31_thunk_11A8__far_191F_01A8(dos_es_load16(cursor_offset + 2), dos_es_load16(cursor_offset + 4));
  }
  cursor_offset = casm_far_offset(cursor);
  dos_set_es(casm_far_segment(cursor));
  /* @casm form=sub-zero */ zero = 0;
  dos_es_store16(cursor_offset + 4, zero);
  dos_es_store16(cursor_offset + 2, zero);
  dos_es_store16(cursor_offset + 16, zero);
  dos_es_store16(cursor_offset + 14, zero);
  dos_es_store16(cursor_offset + 12, zero);
  dos_es_store16(cursor_offset + 10, zero);
  return;
}

/* @casm-func addr=0x0608 seg=0x0000 size=105 cc=far-callee reg-args=dx,ax spill-args=size_high,size_low locals="int16_t reserved_segment, int16_t reserved_offset" label=ovl_31_thunk_002C pad-after=1 */
uint32_t ovl31_reserve_cursor_bytes(int16_t size_high, int16_t size_low, struct OverlayMemoryCursorWords far *cursor) {
  int16_t reserved_segment;
  int16_t reserved_offset;
  /* @casm loc=cx form=sub-zero */ int16_t zero = 0;
  reserved_segment = zero;
  reserved_offset = zero;
  {
    int16_t req_hi = size_high;
    /* @casm loc=ax */ int16_t req_lo = size_low;
    if ((int16_t)cursor->remaining_high > req_hi) goto reserve;
    /* @casm flags=reuse */ if ((int16_t)cursor->remaining_high < req_hi) goto too_small;
    if (cursor->remaining_low >= (uint16_t)req_lo) goto reserve;
  too_small:
    (/* @casm stage=after-push order=rtl */ ovl31_report_cursor_error((uint16_t)cursor->kind, OVL31_CURSOR_RESERVE_ERROR, OVL31_MEMORY_ERROR_SEVERITY, ((struct OverlayMemoryCursor far *)cursor)->remaining, req_lo, req_hi));
    /* @casm pad=nop */ goto done;
  reserve:
    {
      uint16_t next_lo = /* @casm seg=reuse */ cursor->next_offset;
      uint16_t next_hi = cursor->next_segment;
      reserved_offset = (int16_t)next_lo;
      reserved_segment = (int16_t)next_hi;
    }
    {
      uint16_t step = (uint16_t)size_low;
      cursor->next_offset += step;
    }
    {
      uint32_t req = casm_make32((uint16_t)size_high, (uint16_t)size_low);
      ((struct OverlayMemoryCursor far *)cursor)->remaining -= req;
    }
  }
done:
  return casm_make32((uint16_t)reserved_segment, (uint16_t)reserved_offset);
}

/* @casm-func addr=0x0672 seg=0x0000 size=140 cc=far-callee save-regs=di,si locals="int16_t used_high, int16_t used_low, uint8_t far *block_ptr, int16_t used_paragraphs" label=ovl_31_thunk_003A */
uint32_t ovl31_trim_cursor(struct OverlayMemoryCursorWords far *cursor) {
  int16_t used_high;
  int16_t used_low;
  /* @casm wide=stack */ uint8_t far *block_ptr;
  int16_t used_paragraphs;
  if ((int16_t)cursor->remaining_high > 0) goto do_trim;
  /* @casm flags=reuse */ if ((int16_t)cursor->remaining_high < 0) goto done;
  if (cursor->remaining_low < (uint16_t)OVL31_PARAGRAPH_BYTES) goto done;
do_trim:
  {
    uint16_t used_lo = /* @casm seg=reuse */ cursor->capacity_low;
    uint16_t used_hi = cursor->capacity_high;
    int32_t used = (int32_t)casm_make32(used_hi, used_lo);
    used -= (int32_t)((struct OverlayMemoryCursor far *)cursor)->remaining;
    used_low = (int16_t)(uint16_t)used;
    used_high = (int16_t)(uint16_t)((uint32_t)used >> 16);
    {
      uint16_t blk_lo = cursor->block_offset;
      /* @casm loc=si */ uint16_t blk_hi = cursor->block_segment;
      block_ptr = (uint8_t far *)dos_make_far_ptr(blk_hi, blk_lo);
    }
    used += (int32_t)OVL31_PARAGRAPH_MASK;
    used >>= OVL31_PARAGRAPH_SHIFT;
    used_paragraphs = (int16_t)(uint16_t)used;
  }
  dos_resize_block(block_ptr, (uint16_t)used_paragraphs);
  {
    int16_t cap_lo = used_low;
    int16_t cap_hi = used_high;
    cursor->capacity_low = (uint16_t)cap_lo;
    cursor->capacity_high = (uint16_t)cap_hi;
    /* @casm form=sub-zero */ cap_lo = 0;
    cursor->remaining_high = (uint16_t)cap_lo;
    cursor->remaining_low = (uint16_t)cap_lo;
  }
done:
  return ((struct OverlayMemoryCursor far *)cursor)->capacity;
}
