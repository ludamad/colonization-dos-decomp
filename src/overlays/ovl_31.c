/* VROOMM module 31 — memory management, rectangle preservation, and arena cursors (1,790 bytes). */

#include "overlay_stubs.h"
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
extern void ovl31_read_save_slot_records(int16_t slot_index, uint16_t retain, uint16_t *descriptor, int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c);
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

/* @casm-func addr=0x0000 seg=0x0000 size=189 cc=far-callee reg-args=bx,ax spill-args=saved_bx save-regs=di,si locals="int16_t slot_02" label=ovl_31_thunk_2364 pad-after=1 */
int16_t ovl31_preserve_or_save_rectangle(uint16_t *saved_bx, int16_t mode, int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c) {
  /* @casm frame=enter */
  int16_t slot_02;
  /* @casm loc=si */ int16_t source_offset = mode;
  /* @casm loc=di */ int16_t destination_offset = -3;
  slot_02 = destination_offset;
  /* Keep the initial result store before the deferred frame-address pushes. */
clip_rectangle:
  {
    /* @casm loc=bx */ uint16_t *clip_descriptor = saved_bx;
    /* @casm loc=ax */ int16_t *clip_x = &arg_0c;
    /* @casm loc=dx */ int16_t *clip_y = &arg_0a;
    /* @casm branch=near */ if (/* @casm form=or */ ovl31_clip_rectangle(clip_descriptor, clip_x, clip_y, &arg_06, &arg_08) != 0) goto loc_00AD;
  }
  if (source_offset != -8) goto loc_0086;
  ovl31_alloc_named_desc_bx_ax_dx(/* @casm form=lea */ preserved_rectangle_record, arg_08, arg_06, preserve_allocation_name);
  {
    /* @casm loc=ax form=moffs */ int16_t accumulator = preserved_rectangle_address_high;
    if ((accumulator |= preserved_rectangle_address_low) == 0) goto loc_0086;
  }
  {
    /* @casm loc=bx */ uint16_t *record = saved_bx;
    (/* @casm form=sub-zero */ ovl31_copy_rectangle(arg_0c, arg_0a, 0, arg_06, arg_08, 0, preserved_rectangle.width, preserved_rectangle.height, (uint16_t)preserved_rectangle_address_low, (uint16_t)preserved_rectangle_address_high, record[0], record[1], record[2], record[3]));
  }
  slot_02 = -1;
  /* @casm branch=short */ goto loc_00AD;
loc_0086:
  if (source_offset == -2) goto loc_00B2;
  {
    /* @casm loc=ax */ int16_t accumulator = find_free_save_slot_and_write_bx_first(saved_bx, arg_0c, arg_0a, arg_06, arg_08);
    /* @casm form=dir-r */ source_offset = accumulator;
  }
  /* @casm form=or */ if (source_offset < 0) goto loc_00B2;
  destination_offset = -10;
  /* @casm form=dir-r */ destination_offset -= source_offset;
  slot_02 = destination_offset;
loc_00AD:
  source_offset = slot_02;
  /* @casm branch=short */ goto loc_00B5;
loc_00B2:
  source_offset = -3;
loc_00B5:
  return source_offset;
}

/* @casm-func addr=0x00BE seg=0x0000 size=163 cc=far-callee reg-args=bx,ax spill-args=saved_bx save-regs=si label=ovl_31_thunk_238A pad-after=1 */
void ovl31_restore_rectangle(uint16_t *saved_bx, int16_t mode, int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c) {
  /* @casm frame=enter */
  /* @casm loc=si */ int16_t source_offset = mode;
clip_rectangle:
  {
    /* @casm loc=bx */ uint16_t *clip_descriptor = saved_bx;
    /* @casm loc=ax */ int16_t *clip_x = &arg_0c;
    /* @casm loc=dx */ int16_t *clip_y = &arg_0a;
    if (/* @casm form=or */ ovl31_clip_rectangle(clip_descriptor, clip_x, clip_y, &arg_06, &arg_08) != 0) goto done;
  }
  /* @casm loc=ax form=dir-r */ int16_t disp = source_offset;
  /* @casm form=imm16 */ disp -= -19;
  /* @casm flags=reuse */ if (disp < 0) goto done;
  /* @casm form=imm16 */ disp -= 9;
  /* @casm flags=reuse */ if (disp <= 0) goto restore_slot;
  /* @casm form=imm16 */ disp -= 9;
  /* @casm flags=reuse */ if (disp == 0) goto restore_preserved;
  /* @casm pad=nop */ return;
restore_slot:
  {
    /* @casm loc=ax */ int16_t slot = /* @casm form=lea */ (source_offset + 10);
    slot = ~slot;
    /* @casm form=inc */ ++slot;
    /* @casm loc=bx */ uint16_t *slot_desc = saved_bx;
    /* @casm loc=dx */ uint16_t ret = retain_preserved_rectangle;
    (/* @casm order=rtl stage=after-push */ ovl31_read_save_slot_records(slot, ret, slot_desc, arg_06, arg_08, arg_0a, arg_0c));
  }
  /* @casm pad=nop */ return;
restore_preserved:
  (/* @casm order=rtl form=sub-zero */ ovl31_copy_rectangle(0, 0, arg_0c, arg_06, arg_08, arg_0a, saved_bx[0], saved_bx[1], saved_bx[2], saved_bx[3], preserved_rectangle.width, preserved_rectangle.height, (uint16_t)preserved_rectangle_address_low, (uint16_t)preserved_rectangle_address_high));
  if (retain_preserved_rectangle != 0) goto done;
  (/* @casm form=lea */ release_rectangle_block(preserved_rectangle_record));
done:
  return;
}

/* @casm-func addr=0x0162 seg=0x0000 size=58 cc=far-caller reg-args=dx,ax,bx spill-args=width,height,descriptor save-regs=si label=ovl_31_thunk_2E02 */
uint16_t ovl31_allocate_block_descriptor(uint16_t width, uint16_t height, uint16_t *descriptor) {
  /* @casm frame=bp-r save=si ret=leave */
  /* @casm loc=cx */ uint16_t rows = height;
  /* @casm loc=ax */ uint16_t cols = width;
  /* @casm wide=dx:ax */ uint32_t size = (uint32_t)cols * rows;
  /* @casm loc=si */ uint16_t *block = descriptor;
  /* @casm wide=dx:ax */ uint32_t address = ovl_31_thunk_029A((uint16_t)(size >> 16), (uint16_t)size);
  block[2] = (uint16_t)address;
  block[3] = (uint16_t)(address >> 16);
  {
    /* @casm loc=ax */ uint16_t high = (uint16_t)(address >> 16);
    if ((high | block[2]) == 0) {
      /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
      return zero;
    }
  }
  {
    /* @casm loc=ax */ uint16_t saved_height = height;
    /* @casm loc=bx */ uint16_t *out = descriptor;
    out[1] = saved_height;
    /* @casm loc=ax */ uint16_t saved_width = width;
    out[0] = saved_width;
  }
  return 0xFFFF;
}

/* @casm-func addr=0x019C seg=0x0000 size=66 cc=far-callee reg-args=dx,ax,bx spill-args=width,height,descriptor save-regs=si label=ovl_31_thunk_2FA0 */
uint16_t ovl31_allocate_named_descriptor(uint16_t width, uint16_t height, uint16_t *descriptor, uint8_t *name) {
  /* @casm frame=bp-r save=si ret=leave */
  /* @casm loc=cx */ uint16_t rows = height;
  /* @casm loc=ax */ uint16_t cols = width;
  /* @casm wide=dx:ax */ uint32_t size = (uint32_t)cols * rows;
  /* @casm loc=si */ uint16_t *block = descriptor;
  /* @casm wide=dx:ax */ uint32_t address = (/* @casm order=rtl */ ovl31_allocate_named_far((uint16_t)size, (uint16_t)(size >> 16), (uint8_t far *)name));
  block[2] = (uint16_t)address;
  block[3] = (uint16_t)(address >> 16);
  {
    /* @casm loc=ax */ uint16_t high = (uint16_t)(address >> 16);
    if ((high | block[2]) == 0) {
      /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
      return zero;
    }
  }
  {
    /* @casm loc=ax */ uint16_t saved_height = height;
    /* @casm loc=bx */ uint16_t *out = descriptor;
    out[1] = saved_height;
    /* @casm loc=ax */ uint16_t saved_width = width;
    out[0] = saved_width;
  }
  return 0xFFFF;
}

/* @casm-func addr=0x01DE seg=0x0000 size=55 cc=far-caller reg-args=bx spill-args=descriptor locals="uint16_t released" label=ovl_31_thunk_2F7E pad-after=1 */
uint16_t ovl31_release_block_descriptor(uint16_t *descriptor) {
  /* @casm frame=enter */
  /* @casm loc=stack */ uint16_t released;
  released = 0;
  {
    /* @casm loc=bx */ uint16_t *block = descriptor;
    /* @casm loc=ax */ uint16_t high = block[3];
    if ((high | block[2]) != 0) {
      (/* @casm order=rtl */ ovl_31_thunk_11A8__far_191F_01A8(block[2], block[3]));
      released = 0xFFFF;
    }
  }
  {
    /* @casm loc=bx */ uint16_t *out = descriptor;
    /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
    out[3] = zero;
    out[2] = zero;
    out[1] = zero;
    out[0] = zero;
  }
  return released;
}

/* @casm-func addr=0x0216 seg=0x0000 size=28 cc=far-caller label=ovl_31_thunk_2FAE */
void ovl31_invoke_allocation_callback(void (far *callback)(void)) {
  if (callback == 0) goto done;
  allocation_callback_active = 1;
  callback();
  allocation_callback_active = 0;
done:
  return;
}

/* @casm-func addr=0x0232 seg=0x0000 size=381 cc=far-callee reg-args=dx,ax spill-args=saved_dx,saved_ax locals="int16_t slot_02, int16_t slot_04, int16_t slot_06, int16_t slot_08, int16_t slot_0a, int16_t slot_0c, int16_t slot_0e, int16_t slot_10, int16_t slot_12, int16_t slot_14" label=ovl_31_thunk_2E90 pad-after=1 */
uint32_t ovl31_allocate_named_memory(int16_t saved_dx, int16_t saved_ax, int16_t arg_06, int16_t arg_08) {
  /* @casm frame=enter */
  int16_t slot_02;
  int16_t slot_04;
  int16_t slot_06;
  int16_t slot_08;
  int16_t slot_0a;
  int16_t slot_0c;
  int16_t slot_0e;
  int16_t slot_10;
  int16_t slot_12;
  int16_t slot_14;
  /* @casm loc=cx form=sub-zero */ int16_t zero_cx = 0;
  slot_06 = zero_cx;
  slot_08 = zero_cx;
  {
    /* @casm loc=dx */ int16_t req_hi = saved_dx;
    /* @casm loc=ax */ int16_t req_lo = saved_ax;
    if (/* @casm form=or */ req_hi > 0) goto size_ok;
    /* @casm flags=reuse */ if (req_hi >= 0) goto check_lo;
    /* @casm branch=near */ goto finish;
  check_lo:
    if (/* @casm form=or */ req_lo != 0) goto size_ok;
    /* @casm branch=near */ goto finish;
  }
size_ok:
  {
    /* @casm wide=dx:ax */ uint32_t conventional = ovl_31_thunk_2FC6__far_1A1F_0FC6();
    slot_14 = (int16_t)(uint16_t)conventional;
    slot_12 = (int16_t)(uint16_t)(conventional >> 16);
  }
  {
    /* @casm wide=dx:ax */ uint32_t extended = ovl31_query_extended();
    slot_04 = (int16_t)(uint16_t)extended;
    slot_02 = (int16_t)(uint16_t)(extended >> 16);
  }
  {
    /* @casm wide=dx:ax */ uint32_t req_val = casm_make32((uint16_t)saved_dx, (uint16_t)saved_ax);
    memory_request_bytes = req_val;
  }
  {
    /* @casm loc=cx */ int16_t ext_lo;
    /* @casm loc=bx */ int16_t ext_hi;
    {
      /* @casm loc=ax */ int16_t conv_lo = slot_14;
      /* @casm loc=dx */ int16_t conv_hi = slot_12;
      /* @casm form=moffs */ conventional_free_bytes_low = conv_lo;
      conventional_free_bytes_high = conv_hi;
      ext_lo = slot_04;
      ext_hi = slot_02;
      extended_free_bytes_low = ext_lo;
      extended_free_bytes_high = ext_hi;
      if (conventional_initialized == 0) {
        /* @casm form=moffs */ conventional_initial_free_low = conv_lo;
        conventional_initial_free_high = conv_hi;
        /* @casm form=moffs */ conventional_low_water_low = conv_lo;
        conventional_low_water_high = conv_hi;
        conventional_initialized = 1;
      }
    }
    if (extended_initialized == 0) {
      /* @casm loc=ax */ int16_t e_lo = ext_lo;
      /* @casm loc=dx */ int16_t e_hi = ext_hi;
      /* @casm form=moffs */ extended_initial_free_low = e_lo;
      extended_initial_free_high = e_hi;
      /* @casm form=moffs */ extended_low_water_low = e_lo;
      extended_low_water_high = e_hi;
      extended_initialized = 1;
    }
    {
      /* @casm loc=ax */ int16_t req_lo = saved_ax;
      /* @casm loc=dx */ int16_t req_hi = saved_dx;
      if (ext_hi < req_hi) goto not_fit_1;
      /* @casm flags=reuse */ if (ext_hi > req_hi) goto fit_1;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto not_fit_1;
    fit_1:
      req_lo = 1;
      /* @casm branch=short pad=nop */ goto store_fit_1;
    not_fit_1:
      /* @casm form=sub-zero */ req_lo = 0;
    store_fit_1:
      slot_0a = req_lo;
      req_lo = saved_ax;
      if (ext_hi < req_hi) goto use_conv;
      /* @casm flags=reuse */ if (ext_hi > req_hi) goto use_ext;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto use_conv;
    use_ext:
      /* @casm form=dir-r */ req_lo = ext_lo;
      /* @casm form=dir-r */ req_hi = ext_hi;
      /* @casm branch=short */ goto store_avail;
    use_conv:
      req_lo = slot_14;
      req_hi = slot_12;
    store_avail:
      slot_10 = req_lo;
      slot_0e = req_hi;
    }
    {
      /* @casm loc=ax */ int16_t para = (int16_t)(((int32_t)casm_make32((uint16_t)saved_dx, (uint16_t)saved_ax)) >> 4);
      /* @casm form=inc */ ++para;
      slot_0c = para;
    }
    {
      /* @casm loc=ax */ int16_t req_lo = saved_ax;
      /* @casm loc=dx */ int16_t req_hi = saved_dx;
      if (ext_hi < req_hi) goto try_dos;
      /* @casm flags=reuse */ if (ext_hi > req_hi) goto do_xms;
      if ((uint16_t)ext_lo < (uint16_t)req_lo) goto try_dos;
    do_xms:
      {
        /* @casm wide=dx:ax */ uint32_t xms_addr = ovl31_xms_alloc_block(casm_make32((uint16_t)req_hi, (uint16_t)req_lo));
        slot_08 = (int16_t)(uint16_t)xms_addr;
        slot_06 = (int16_t)(uint16_t)(xms_addr >> 16);
        {
          /* @casm loc=dx */ uint16_t xms_hi = (uint16_t)(xms_addr >> 16);
          if ((xms_hi |= (uint16_t)xms_addr) == 0) goto try_dos;
        }
      }
    }
  }
  {
    /* @casm wide=dx:ax */ int32_t ext_after = ovl31_query_extended();
    slot_04 = (int16_t)(uint16_t)ext_after;
    slot_02 = (int16_t)(uint16_t)((uint32_t)ext_after >> 16);
    slot_10 = (int16_t)(uint16_t)ext_after;
    slot_0e = (int16_t)(uint16_t)((uint32_t)ext_after >> 16);
    if (ext_after >= (int32_t)extended_low_water) goto finish;
    extended_low_water = (uint32_t)ext_after;
    goto finish;
  }
try_dos:
  {
    /* @casm loc=ax */ uint16_t seg = dos_alloc_paragraphs((uint16_t)slot_0c);
    if (seg == 0) goto after_dos;
    slot_08 = 0;
    slot_06 = (int16_t)seg;
    /* @casm branch=short pad=nop */ goto after_dos;
  }
after_dos:
  {
    /* @casm wide=dx:ax */ int32_t conv_after = (int32_t)ovl_31_thunk_2FC6__far_1A1F_0FC6();
    if (conv_after >= (int32_t)conventional_low_water) goto finish;
    conventional_low_water = (uint32_t)conv_after;
  }
finish:
  {
    /* @casm loc=ax */ int16_t hi = slot_06;
    /* @casm loc=al */ uint8_t failed;
    if ((hi |= slot_08) != 0) goto not_failed;
    failed = 1;
    /* @casm branch=short */ goto store_failed;
  not_failed:
    /* @casm form=sub-zero */ failed = 0;
  store_failed:
    /* @casm form=moffs */ allocation_failed = failed;
  }
  return casm_make32((uint16_t)slot_06, (uint16_t)slot_08);
}

/* @casm-func addr=0x03B0 seg=0x0000 size=9 cc=far-caller reg-args=dx,ax no-prologue label=ovl_31_thunk_029A pad-after=1 */
uint32_t ovl31_allocate_system_memory(int16_t size_high, int16_t size_low) {
  /* @casm frame=none */
  return (/* @casm form=far */ ovl31_allocate_named_local(size_high, size_low, (uint8_t __far *)system_allocation_name));
}

/* @casm-func addr=0x03BA seg=0x0000 size=80 cc=far-callee locals="int16_t slot_02, int16_t slot_04, int16_t slot_06" label=ovl_31_thunk_11A8 */
int16_t ovl31_release_memory(uint8_t far *block) {
  /* @casm frame=enter */
  int16_t slot_02;
  int16_t slot_04;
  int16_t slot_06;
  /* @casm loc=ax */ int16_t result;
  slot_04 = (uint16_t)((uint32_t)block >> 16);
  /* @casm form=imm16 */ if ((uint16_t)slot_04 < 0xA000U) goto is_dos;
  result = 1;
  /* @casm branch=short */ goto check_kind;
is_dos:
  /* @casm form=sub-zero */ result = 0;
check_kind:
  slot_02 = result;
  if ((/* @casm form=dec */ --result) != 0) goto free_dos;
  result = (int16_t)xms_free_block((uint16_t)(uint32_t)block, (uint16_t)((uint32_t)block >> 16));
  /* @casm branch=short */ goto done_free;
free_dos:
  result = dos_free_block(block);
done_free:
  slot_06 = result;
  (/* @casm form=far */ ovl31_invoke_callback_local(allocation_callback_address));
  return slot_06;
}

/* @casm-func addr=0x040A seg=0x0000 size=45 cc=far-callee reg-args=dx,ax spill-args=size_high,size_low locals="int16_t paragraphs" pad-after=1 */
int16_t ovl31_resize_conventional_block_local(int16_t size_high, int16_t size_low, uint8_t far *block) {
  /* @casm frame=enter */
  int16_t paragraphs;
  {
    /* @casm wide=dx:ax */ int32_t size = (int32_t)casm_make32((uint16_t)size_high, (uint16_t)size_low);
    size >>= 4;
    /* @casm loc=ax */ int16_t p = (int16_t)(uint16_t)size;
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
  /* @casm frame=none */
  /* @casm wide=dx:ax */ int32_t available = ovl_31_thunk_2FC6__far_1A1F_0FC6();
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

/* Relocated VROOMM tail veneers for local far calls. */
/* @casm-thunk target=0x1a1f:0xe90 label=loc_04A8 */
/* @casm-thunk target=0x1a1f:0xfae label=loc_04AD */

/* @casm-func addr=0x04B2 seg=0x0000 size=28 cc=far-caller label=ovl_31_thunk_2FC6 */
uint32_t ovl31_query_conventional_bytes(void) {
  return dos_query_max_conventional_bytes();
}

/* @casm-func addr=0x04CE seg=0x0000 size=39 cc=far-caller locals="int16_t conventional_high, uint16_t conventional_low, uint16_t frame_words_06[2]" label=ovl_31_thunk_127A pad-after=1 */
int32_t ovl31_max_available_memory(void) {
  int16_t conventional_high;
  uint16_t conventional_low;
  uint16_t frame_words_06[2];
  /* @casm loc=dx */ int16_t high;
  /* @casm loc=ax */ uint16_t low;
  {
    /* @casm wide=dx:ax */ int32_t available = (/* @casm form=far */ ovl31_query_conventional_local());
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
  /* @casm frame=none */
  return;
}

/* @casm-thunk target=0x1a1f:0xfc6 label=loc_04F8 */
/* @casm-pad bytes=1 byte=0x00 */

/* @casm-func addr=0x04FE seg=0x0000 size=143 cc=far-callee reg-args=ax save-regs=si locals="uint16_t failed" label=ovl_31_thunk_0048 pad-after=1 */
uint16_t ovl31_init_owned_cursor(uint16_t kind, uint8_t far *name, uint16_t size_low, uint16_t size_high, struct OverlayMemoryCursor far *cursor) {
  /* @casm frame=enter save=si */
  /* @casm loc=stack */ uint16_t failed;
  /* @casm loc=cx */ uint16_t kind_copy;
  /* @casm loc=si */ uint16_t saved_kind;
  failed = 1;
  kind_copy = kind;
  cursor->kind = (uint8_t)kind;
  saved_kind = kind_copy;
  {
    /* @casm wide=dx:ax */ uint32_t address = (/* @casm order=rtl */ ovl31_allocate_named_far(size_low, size_high, name));
    /* @casm loc=bx */ uint16_t cursor_off = (uint16_t)(uint32_t)cursor;
    dos_set_es((uint16_t)((uint32_t)cursor >> 16));
    dos_es_store16(cursor_off + 2, (uint16_t)address);
    dos_es_store16(cursor_off + 4, (uint16_t)(address >> 16));
    {
      /* @casm loc=ax */ uint16_t high = (uint16_t)(address >> 16);
      if ((high | dos_es_load16(cursor_off + 2)) != 0) goto init_fields;
    }
    (/* @casm order=rtl */ ovl31_report_cursor_error(saved_kind, -60, 2, ovl31_max_available_memory_far(), size_low, size_high));
    /* @casm branch=short */ goto done;
  }
init_fields:
  cursor->owns_block = 1;
  {
    /* @casm wide=dx:ax */ uint32_t base = (/* @casm seg=reuse */ cursor->block_address);
    /* @casm seg=reuse */ cursor->next_address = base;
  }
  {
    /* @casm wide=dx:ax */ uint32_t size = ((uint32_t)size_high << 16) | size_low;
    /* @casm seg=reuse */ cursor->remaining = size;
    /* @casm seg=reuse */ cursor->capacity = size;
  }
  failed = 0;
done:
  return failed;
}

/* @casm-func addr=0x058E seg=0x0000 size=62 cc=far-callee reg-args=ax label=ovl_31_thunk_2356 */
void ovl31_init_borrowed_cursor(uint16_t kind, uint16_t extent_low, uint16_t extent_high, uint16_t address_offset, uint16_t address_segment, struct OverlayMemoryCursor far *cursor) {
  /* @casm frame=bp-r */
  cursor->owns_block = 0;
  /* @casm seg=reuse */ cursor->kind = (uint8_t)kind;
  /* @casm wide=dx:ax */ uint32_t address = ((uint32_t)address_segment << 16) | address_offset;
  /* @casm seg=reuse */ cursor->next_address = address;
  /* @casm seg=reuse */ cursor->block_address = address;
  /* @casm wide=dx:ax */ uint32_t extent = ((uint32_t)extent_high << 16) | extent_low;
  /* @casm seg=reuse */ cursor->remaining = extent;
  /* @casm seg=reuse */ cursor->capacity = extent;
}

/* @casm-func addr=0x05CC seg=0x0000 size=59 cc=far-callee pad-after=1 */
void ovl31_release_cursor(struct OverlayMemoryCursor far *cursor) {
  /* @casm loc=bx */ uint16_t cursor_offset = (uint16_t)(uint32_t)cursor;
  /* @casm loc=ax */ uint16_t zero;
  dos_set_es((uint16_t)((uint32_t)cursor >> 16));
  if (dos_es_load8(cursor_offset + 1) == 0) goto clear_cursor;
  (/* @casm order=rtl */ ovl_31_thunk_11A8__far_191F_01A8(dos_es_load16(cursor_offset + 2), dos_es_load16(cursor_offset + 4)));
clear_cursor:
  cursor_offset = (uint16_t)(uint32_t)cursor;
  dos_set_es((uint16_t)((uint32_t)cursor >> 16));
  /* @casm form=sub-zero */ zero = 0;
  dos_es_store16(cursor_offset + 4, zero);
  dos_es_store16(cursor_offset + 2, zero);
  dos_es_store16(cursor_offset + 16, zero);
  dos_es_store16(cursor_offset + 14, zero);
  dos_es_store16(cursor_offset + 12, zero);
  dos_es_store16(cursor_offset + 10, zero);
  return;
}

/* @casm-func addr=0x0608 seg=0x0000 size=105 cc=far-callee reg-args=dx,ax spill-args=saved_dx,saved_ax locals="int16_t slot_02, int16_t slot_04" label=ovl_31_thunk_002C pad-after=1 */
uint32_t ovl31_reserve_cursor_bytes(int16_t saved_dx, int16_t saved_ax, struct OverlayMemoryCursorWords far *cursor) {
  /* @casm frame=enter save=none */
  int16_t slot_02;
  int16_t slot_04;
  /* @casm loc=cx form=sub-zero */ int16_t zero = 0;
  slot_02 = zero;
  slot_04 = zero;
  {
    /* @casm loc=dx */ int16_t req_hi = saved_dx;
    /* @casm loc=ax */ int16_t req_lo = saved_ax;
    if (/* @casm form=dir-rm */ (int16_t)cursor->remaining_high > req_hi) goto reserve;
    /* @casm flags=reuse */ if (req_hi < req_hi) goto too_small;
    if (cursor->remaining_low >= (uint16_t)req_lo) goto reserve;
  too_small:
    (/* @casm stage=after-push order=rtl */ ovl31_report_cursor_error((uint16_t)cursor->kind, -61, 2, ((struct OverlayMemoryCursor far *)cursor)->remaining, req_lo, req_hi));
    /* @casm branch=short pad=nop */ goto done;
  reserve:
    {
      /* @casm loc=ax */ uint16_t next_lo = /* @casm seg=reuse */ cursor->next_offset;
      /* @casm loc=dx */ uint16_t next_hi = cursor->next_segment;
      slot_04 = (int16_t)next_lo;
      slot_02 = (int16_t)next_hi;
    }
    {
      /* @casm loc=ax */ uint16_t step = (uint16_t)saved_ax;
      cursor->next_offset += step;
    }
    {
      /* @casm wide=dx:ax */ uint32_t req = casm_make32((uint16_t)saved_dx, (uint16_t)saved_ax);
      ((struct OverlayMemoryCursor far *)cursor)->remaining -= req;
    }
  }
done:
  return casm_make32((uint16_t)slot_02, (uint16_t)slot_04);
}

/* @casm-func addr=0x0672 seg=0x0000 size=140 cc=far-callee save-regs=di,si locals="int16_t slot_02, int16_t slot_04, uint8_t far *block_ptr, int16_t slot_0a" label=ovl_31_thunk_003A */
uint32_t ovl31_trim_cursor(struct OverlayMemoryCursorWords far *cursor) {
  /* @casm frame=enter */
  int16_t slot_02;
  int16_t slot_04;
  /* @casm wide=stack */ uint8_t far *block_ptr;
  int16_t slot_0a;
  if ((int16_t)cursor->remaining_high > 0) goto do_trim;
  /* @casm flags=reuse */ if ((int16_t)cursor->remaining_high < 0) goto done;
  if (cursor->remaining_low < 16U) goto done;
do_trim:
  {
    /* @casm loc=ax */ uint16_t used_lo = /* @casm seg=reuse */ cursor->capacity_low;
    /* @casm loc=dx */ uint16_t used_hi = cursor->capacity_high;
    /* @casm wide=dx:ax */ int32_t used = (int32_t)casm_make32(used_hi, used_lo);
    used -= (int32_t)((struct OverlayMemoryCursor far *)cursor)->remaining;
    slot_04 = (int16_t)(uint16_t)used;
    slot_02 = (int16_t)(uint16_t)((uint32_t)used >> 16);
    {
      /* @casm loc=cx */ uint16_t blk_lo = cursor->block_offset;
      /* @casm loc=si */ uint16_t blk_hi = cursor->block_segment;
      block_ptr = (uint8_t far *)dos_make_far_ptr(blk_hi, blk_lo);
    }
    used += 15L;
    used >>= 4;
    slot_0a = (int16_t)(uint16_t)used;
  }
  dos_resize_block(block_ptr, (uint16_t)slot_0a);
  {
    /* @casm loc=ax */ int16_t cap_lo = slot_04;
    /* @casm loc=dx */ int16_t cap_hi = slot_02;
    cursor->capacity_low = (uint16_t)cap_lo;
    cursor->capacity_high = (uint16_t)cap_hi;
    /* @casm form=sub-zero */ cap_lo = 0;
    cursor->remaining_high = (uint16_t)cap_lo;
    cursor->remaining_low = (uint16_t)cap_lo;
  }
done:
  return /* @casm seg=reload */ ((struct OverlayMemoryCursor far *)cursor)->capacity;
}
