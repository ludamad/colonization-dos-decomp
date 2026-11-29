/* Readable standalone C89/C99 source for ovl_30.c (palette and debug utilities).
 * Original module payload: 1,744 bytes. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

/* VGA DAC channels and vertical-retrace timing. */
enum Ovl30PaletteConst {
  OVL30_PALETTE_BYTES = 768,
  OVL30_VGA_COLORS = 256,
  OVL30_RETRACE_SAMPLES = 32,
  OVL30_MAX_CALIBRATION_ATTEMPTS = 64,
  OVL30_CYCLE_TABLE_BYTES = 34,
  OVL30_RETRACE_MASK = 0x08,
  OVL30_PIT_COUNTER_PORT = 0x40,
  OVL30_PIT_CONTROL_PORT = 0x43,
  OVL30_VGA_DAC_READ_PORT = 0x3C7,
  OVL30_VGA_DAC_WRITE_PORT = 0x3C8,
  OVL30_VGA_DAC_DATA_PORT = 0x3C9,
  OVL30_VGA_STATUS_PORT = 0x3DA
};

#ifndef __CASM__
/* Portable declarations for target-specific segment and string primitives. */
#define dos_in8 casm_in8
#define dos_out8 casm_out8
extern uint16_t dos_lds_ptr(uint8_t far *ptr);
extern uint8_t dos_ss_load8(uint16_t offset);
extern uint32_t casm_lodsb8(uint16_t offset);
extern uint16_t casm_stosb(uint16_t offset, uint8_t value);
extern uint16_t casm_outsb(uint16_t port, uint16_t offset);
extern uint16_t casm_rep_outsb(uint16_t port, uint16_t offset, uint16_t count);
extern uint16_t casm_insb(uint16_t port, uint16_t offset);
#endif
/* @casm-mem addr=0x0184 */
extern uint8_t ovl30_tile_shift;

/* Module-local memory names and exact call-site ABI refinements. */
/* @casm-mem addr=0x9CB0 */
extern int32_t ovl30_debug_value_x;
/* @casm-mem addr=0x9CB4 */
extern int32_t ovl30_debug_value_y;
/* @casm-mem addr=0x9CB8 */
extern int32_t ovl30_debug_value_z;
/* @casm-mem addr=0x929E */
extern uint8_t ovl30_cycle_table[34];
/* @casm-mem addr=0x2604 */
extern uint16_t ovl30_loaded_segment;

/* @casm-mem addr=0x0184 */
extern int16_t ovl30_word_0184;
/* @casm-mem addr=0x0800 */
extern int16_t ovl30_word_0800; /* Retrace budget has been calibrated. */
/* @casm-mem addr=0x0802 */
extern int16_t ovl30_word_0802; /* Mean PIT ticks during vertical retrace. */
/* @casm-mem addr=0x0804 */
extern int16_t ovl30_word_0804; /* Calibrated palette upload budget. */
/* @casm-mem addr=0x0806 */
extern int16_t ovl30_word_0806; /* Derived three-channel upload budget. */
/* @casm-mem addr=0x080A */
extern int16_t ovl30_word_080a; /* Word view of ovl30_use_fast_ports. */
/* @casm-mem addr=0x832A */
extern int16_t ovl30_word_832a; /* Horizontal tile label origin adjustment. */
/* @casm-mem addr=0x832C */
extern int16_t ovl30_word_832c; /* Vertical tile label origin adjustment. */

/* @casm-stub addr=0x181F:0x0E7C cc=far-caller */
extern void ovl30_format_path(uint8_t far *destination, uint8_t far *source);
/* @casm-stub addr=0x1A1F:0x0F6A cc=far-caller */
extern uint16_t ovl30_load_segment(uint8_t far *path);
/* @casm-stub addr=0x1A1F:0x0F56 cc=far-caller */
extern int16_t ovl30_dispatch_resource(int16_t selector, int16_t arg5, int16_t arg4, int16_t arg3, int16_t arg2, int16_t arg1, int16_t arg0);
/* @casm-stub addr=0x0672 seg=0x0000 cc=far-caller */
extern void ovl30_release_segment_local(void);
/* @casm-mem addr=0x2606 */
extern int16_t ovl30_use_literal_path;

/* @casm-mem addr=0x0808 */
extern uint16_t ovl30_palette_update_active;

/* @casm-mem addr=0x080A */
extern uint16_t ovl30_use_fast_ports;

/* @casm-mem addr=0x5AD4 */
extern int16_t ovl30_tile_width;

/* @casm-mem addr=0x8326 */
extern int16_t ovl30_tile_height;

/* @casm-mem addr=0x25AC */
extern uint16_t ovl30_label_surface_descriptor;
/* @casm-mem addr=0x25AC */
extern uint16_t ovl30_label_surface_words[4];

/* @casm-mem addr=0x089E */
extern uint16_t ovl30_font_offset;

/* @casm-mem addr=0x08A0 */
extern uint16_t ovl30_font_segment;

/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ovl30_set_palette(int16_t palette_offset, int16_t palette_segment);
/* @casm-stub addr=0x1A1F:0x0A78 cc=far-callee */
extern void ovl30_read_vga_palette_far(uint8_t far *palette);
/* @casm-stub addr=0x0192 seg=0x0000 cc=far-callee reg-args=dx,ax */
extern uint16_t ovl30_measure_palette_upload_local(int16_t color_count, int16_t first_color, uint8_t far *palette);

/* @casm-stub addr=0x181F:0x06FA cc=far-caller */
extern int16_t ovl30_check_viewport(int16_t x, int16_t y);

/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t ovl30_measure_text(int16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);

/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void ovl30_fill_rect(int16_t x, int16_t y, int16_t width, int16_t color, int16_t height, uint16_t surf0, uint16_t surf1, uint16_t surf2, uint16_t surf3);

/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=ax,dx,bx */
extern void ovl30_set_text_colors(int16_t bg_color, int16_t fg_color, int16_t shadow_color, int16_t highlight_color);

/* @casm-stub addr=0x0D1D:0x04DA cc=far-caller */
extern struct CrtStream *ovl30_fopen(uint8_t *filename, uint8_t *mode);

/* @casm-stub addr=0x0D1D:0x03F4 cc=far-callee */
extern int16_t ovl30_close_stream(struct CrtStream *stream);

/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=bx,ax,dx */
extern void ovl30_render_text(uint16_t *surface, int16_t x, int16_t y, int16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);

/* @casm-mem addr=0x25C1 */
extern uint8_t ovl30_log_create_mode[3];

/* @casm-mem addr=0x25C4 */
extern uint8_t ovl30_log_create_filename[12];

/* @casm-mem addr=0x25D0 */
extern uint8_t ovl30_log_append_mode[3];

/* @casm-mem addr=0x25D3 */
extern uint8_t ovl30_log_append_filename[12];

/* @casm-mem addr=0x25F0 */
extern uint8_t ovl30_log_written;

/* @casm-mem addr=0x25DF */
extern uint8_t ovl30_log_format[17];

/* @casm-stub addr=0x0D1D:0x04F0 cc=far-caller */
extern void ovl30_log_printf(struct CrtStream *stream, uint8_t *format, int16_t a, int16_t b, int16_t c, int16_t d);

/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ovl30_open_stream_words(uint8_t *mode, uint8_t *filename, uint16_t segment);

/* @casm-mem addr=0x25F2 */
extern uint8_t ovl30_palette_mode[4];

/* @casm-mem addr=0x25F6 */
extern uint8_t ovl30_cycle_mode[3];

/* @casm-mem addr=0x25F9 */
extern uint8_t ovl30_cycle_filename[10];

/* @casm-stub addr=0x181F:0x0E86 cc=far-callee reg-args=bx */
extern struct CrtStream *ovl30_open_stream(uint8_t *mode, uint8_t far *filename);

/* @casm-mem addr=0x929E */
extern uint16_t ovl30_cycle_table_header;

/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ovl30_request_debug_section(uint8_t *section, uint8_t *file, uint16_t variant);

/* @casm-mem addr=0x25BB */
extern uint8_t ovl30_debug_section[6];
/* @casm-mem addr=0x25B4 */
extern uint8_t ovl30_debug_file[7];

/* @casm-func addr=0x0000 seg=0x0000 size=106 cc=far-callee reg-args=dx,ax spill-args=color_count,first_color save-regs=si locals="int16_t first_byte, int16_t byte_count" label=ovl_30_thunk_2F30 */
uint16_t ovl30_measure_palette_upload(int16_t color_count, int16_t first_color, uint8_t far *palette) {
  int16_t first_byte;
  int16_t byte_count;
  int16_t acc;
  /* @casm loc=cx */ uint16_t count;
  /* @casm loc=dx */ uint16_t port;
  /* @casm loc=si */ uint16_t src;
  uint8_t status;
  uint8_t start_tick_low;
  /* @casm loc=bh */ uint8_t start_tick_high;
  uint8_t end_tick_low;
  /* @casm loc=dh */ uint8_t end_tick_high;
  /* @casm loc=bx */ uint16_t start_ticks;
  /* @casm loc=dx */ uint16_t end_ticks;

  acc = first_color;
  count = (uint16_t)acc;
  acc <<= 1;
  acc += (int16_t)count;
  first_byte = acc;
  int16_t rgb_byte_count = color_count;
  acc = rgb_byte_count;
  rgb_byte_count <<= 1;
  rgb_byte_count += acc;
  byte_count = rgb_byte_count;

  dos_push_ds();
  src = dos_lds_ptr(palette);
  src += (uint16_t)first_byte;
  casm_cli();
  /* @casm form=xor-zero */ status = 0;
  dos_out8(OVL30_PIT_CONTROL_PORT, status);
  /* Short jumps separate the PIT port reads for I/O timing. */
  /* @casm branch=short */ goto delay_start_lo;
delay_start_lo:
  status = dos_in8(OVL30_PIT_COUNTER_PORT);
  start_tick_low = status;
  /* @casm branch=short */ goto delay_start_hi;
delay_start_hi:
  status = dos_in8(OVL30_PIT_COUNTER_PORT);
  start_tick_high = status;

  port = OVL30_VGA_DAC_WRITE_PORT;
  acc = first_color;
  dos_out8(port, (uint8_t)acc);
  /* @casm form=inc */ ++port;
  count = (uint16_t)byte_count;
  if (dos_ds_load16(0x080A) != 0) {
    src = (/* @casm form=no-cld */ casm_rep_outsb(port, src, count));
    /* @casm pad=nop */ goto read_end_timer;
  }
  /* @casm loop=bottom-test */ do {
    src = (/* @casm form=no-cld */ casm_outsb(port, src));
    /* @casm branch=short */ goto delay_out_1;
  delay_out_1:
    /* @casm branch=short */ goto delay_out_2;
  delay_out_2:
    ;
  } while ((/* @casm form=dec */ --count) != 0);
read_end_timer:
  /* @casm form=xor-zero */ status = 0;
  dos_out8(OVL30_PIT_CONTROL_PORT, status);
  /* @casm branch=short */ goto delay_end_lo;
delay_end_lo:
  status = dos_in8(OVL30_PIT_COUNTER_PORT);
  end_tick_low = status;
  /* @casm branch=short */ goto delay_end_hi;
delay_end_hi:
  status = dos_in8(OVL30_PIT_COUNTER_PORT);
  end_tick_high = status;
  casm_sti();
  start_ticks = casm_make16(start_tick_high, start_tick_low);
  end_ticks = casm_make16(end_tick_high, end_tick_low);
  start_ticks -= end_ticks;
  acc = (int16_t)start_ticks;
  dos_pop_ds();
  return (uint16_t)acc;
}
/* PIT sampling must preserve the byte-lane reads and short I/O delays. */
/* @casm-func addr=0x006A seg=0x0000 size=296 cc=far-caller save-regs=di locals="uint8_t palette[768], int16_t color_count, int16_t attempt_count, int16_t within_budget, int16_t upload_ticks, int16_t step_size" label=ovl_30_thunk_2E40 */
void ovl30_calibrate_retrace_budget(void) {
  uint8_t palette[768];
  int16_t color_count;
  int16_t attempt_count;
  int16_t within_budget;
  int16_t upload_ticks;
  int16_t step_size;
  uint16_t total_ticks;
  uint16_t sample_count;
  uint16_t port;
  /* @casm loc=ah */ uint8_t retrace_mask;
  uint8_t status;
  uint8_t start_tick_low;
  /* @casm loc=bh */ uint8_t start_tick_high;
  uint8_t end_tick_low;
  /* @casm loc=dh */ uint8_t end_tick_high;
  /* @casm loc=bx */ uint16_t start_ticks;
  /* @casm loc=dx */ uint16_t end_ticks;
  int16_t acc;
  /* @casm loc=cx */ int16_t budget_factor;

  ovl30_use_fast_ports = 0;
  /* @casm form=xor-zero */ total_ticks = 0;
  sample_count = OVL30_RETRACE_SAMPLES;
  /* @casm loop=bottom-test */ do {
    casm_cli();
    port = OVL30_VGA_STATUS_PORT;
    retrace_mask = OVL30_RETRACE_MASK;
  wait_active:
    status = dos_in8(port);
    status &= retrace_mask;
    if (status != 0) goto wait_active;
  wait_retrace:
    status = dos_in8(port);
    status &= retrace_mask;
    if (status == 0) goto wait_retrace;
    /* @casm form=xor-zero */ status = 0;
    dos_out8(OVL30_PIT_CONTROL_PORT, status);
    /* @casm branch=short */ goto delay_start_lo;
  delay_start_lo:
    status = dos_in8(OVL30_PIT_COUNTER_PORT);
    start_tick_low = status;
    /* @casm branch=short */ goto delay_start_hi;
  delay_start_hi:
    status = dos_in8(OVL30_PIT_COUNTER_PORT);
    start_tick_high = status;
    port = OVL30_VGA_STATUS_PORT;
    retrace_mask = OVL30_RETRACE_MASK;
  wait_retrace_end:
    status = dos_in8(port);
    status &= retrace_mask;
    if (status != 0) goto wait_retrace_end;
    /* @casm form=xor-zero */ status = 0;
    dos_out8(OVL30_PIT_CONTROL_PORT, status);
    /* @casm branch=short */ goto delay_end_lo;
  delay_end_lo:
    status = dos_in8(OVL30_PIT_COUNTER_PORT);
    end_tick_low = status;
    /* @casm branch=short */ goto delay_end_hi;
  delay_end_hi:
    status = dos_in8(OVL30_PIT_COUNTER_PORT);
    end_tick_high = status;
    casm_sti();
    start_ticks = casm_make16(start_tick_high, start_tick_low);
    end_ticks = casm_make16(end_tick_high, end_tick_low);
    start_ticks -= end_ticks;
    total_ticks += start_ticks;
  } while ((/* @casm form=dec */ --sample_count) != 0);

  total_ticks >>= 5;
  ovl30_word_0802 = (int16_t)total_ticks;
  ovl30_read_vga_palette_far(palette);
  step_size = 64;
  color_count = 128;
  /* @casm form=sub-zero */ acc = 0;
  within_budget = acc;
  attempt_count = acc;
search_loop:
  if (step_size <= 2) {
    if (within_budget != 0) goto finish_search;
  }
  if (attempt_count >= OVL30_MAX_CALIBRATION_ATTEMPTS) goto finish_search;
  /* @casm form=sub-zero */ acc = 0;
  acc = (int16_t)ovl30_measure_palette_upload_local(color_count, acc, palette);
  upload_ticks = acc;
  if ((uint16_t)ovl30_word_0802 < (uint16_t)acc) goto shrink_count;
  acc = color_count;
  acc += step_size;
  if (acc > OVL30_VGA_COLORS) {
    acc = OVL30_VGA_COLORS;
  }
  color_count = acc;
  within_budget = 1;
  goto next_step;
shrink_count:
  acc = color_count;
  acc -= step_size;
  if (acc < 1) {
    acc = 1;
  }
  color_count = acc;
  within_budget = 0;
next_step:
  if (step_size > 2) {
    step_size >>= 1;
  }
  /* @casm form=inc */ ++attempt_count;
  /* @casm pad=nop */ goto search_loop;
finish_search:
  if (within_budget == 0) {
    ovl30_word_0804 = 32;
    /* @casm pad=nop */ goto store_derived;
  }
  acc = color_count;
  budget_factor = acc;
  acc <<= 1;
  acc += budget_factor;
  acc <<= 1;
  acc += budget_factor;
  acc <<= 1;
  ovl30_word_0804 = acc;
store_derived:
  acc = ovl30_word_0804;
  budget_factor = acc;
  acc <<= 1;
  acc += budget_factor;
  ovl30_word_0806 = acc;
  ovl30_word_0800 = 1;
  return;
}
/* @casm-thunk target=0x1a1f:0xf30 label=measure_palette_upload_thunk,.measure_palette_upload_thunk */
/* @casm-pad bytes=1 byte=0x00 */
/* @casm-func addr=0x0198 seg=0x0019 size=217 cc=far-caller locals="uint8_t label[80], int16_t screen_x, int16_t screen_y, int16_t label_width" label=ovl_30_thunk_112C pad-after=1 */
void ovl30_draw_tile_label(int16_t tile_x, int16_t tile_y, int16_t label_value, int16_t text_color) {
  uint8_t label[80];
  int16_t screen_x;
  int16_t screen_y;
  int16_t label_width;
  /* @casm branch=near */ if (/* @casm form=or */ ovl30_check_viewport(tile_x, tile_y) == 0) goto done;
  {
    int16_t col = ovl30_word_832a;
    col -= viewport_left;
    col += tile_x;
    int32_t col_px = (int32_t)col * ovl30_tile_width;
    screen_x = (int16_t)col_px;
  }
  {
    int16_t row = ovl30_word_832c;
    row -= viewport_top;
    row += tile_y;
    int32_t row_px = (int32_t)row * ovl30_tile_height;
    int16_t row_y = (int16_t)row_px;
    row_y += 8;
    screen_y = row_y;
  }
  label[0] = 0;
  append_int_to_buf(label, label_value);
  {
    int16_t width = (/* @casm form=sub-zero */ ovl30_measure_text(0, label, ovl30_font_offset, ovl30_font_segment));
    /* @casm form=inc */ ++width;
    label_width = width;
  }
  {
    /* @casm loc=cl */ uint8_t shift_count = ovl30_tile_shift;
    int16_t label_x_offset = 7;
    label_x_offset >>= shift_count;
    screen_x += label_x_offset;
    int16_t label_y_offset = 6;
    label_y_offset >>= shift_count;
    screen_y += label_y_offset;
  }
  if (ovl30_word_0184 == 0) {
    ovl30_fill_rect(/* @casm form=dec */ (screen_x - 1), /* @casm form=dec */ (screen_y - 1), label_width, 0, 7, ovl30_label_surface_words[0], ovl30_label_surface_words[1], ovl30_label_surface_words[2], ovl30_label_surface_words[3]);
  }
  {
    int16_t bg = -1;
    int16_t fg = text_color;
    ovl30_set_text_colors(bg, fg, fg, text_color);
  }
  (/* @casm form=lea */ ovl30_render_text(&ovl30_label_surface_descriptor, screen_x, screen_y, 0, label, ovl30_font_offset, ovl30_font_segment));
done:
  return;
}
/* @casm-func addr=0x0272 seg=0x0019 size=66 cc=far-caller label=ovl_30_thunk_077E */
void ovl30_show_debug_dialog(uint8_t *message, int16_t x, int16_t y, int16_t z) {
  (/* @casm form=reset-sp */ ovl_23_thunk_0416(0, message));
  ovl30_debug_value_x = (int32_t)x;
  ovl30_debug_value_y = (int32_t)y;
  ovl30_debug_value_z = (int32_t)z;
  {
    /* @casm form=lea */ uint8_t *section = ovl30_debug_section;
    /* @casm form=lea */ uint8_t *file = ovl30_debug_file;
    /* @casm form=sub-zero */ uint16_t variant = 0;
    ovl30_request_debug_section(section, file, variant);
  }
  return;
}
/* Local logging helper; ENTER/LEAVE/RETF boundaries decoded from the preserved bytes. */
/* No resident thunk or confirmed caller is known. */
/* @casm-func addr=0x02B4 seg=0x0019 size=90 cc=far-caller locals="struct CrtStream *stream" */
void ovl30_write_debug_log(int16_t a, int16_t b, int16_t c, int16_t d) {
  struct CrtStream *stream;
  struct CrtStream *opened;
  stream = 0;
  if (ovl30_log_written == 0) {
    opened = (/* @casm form=shared-call order=rtl */ ovl30_fopen(ovl30_log_create_filename, ovl30_log_create_mode));
    goto opened_log;
  }
  opened = (/* @casm form=shared-call order=rtl */ ovl30_fopen(ovl30_log_append_filename, ovl30_log_append_mode));
opened_log:
  stream = opened;
  if (/* @casm form=or */ opened != 0) {
    ovl30_log_written = 1;
    ovl30_log_printf(opened, ovl30_log_format, a, b, c, d);
  }
  if (stream != 0) (ovl30_close_stream(stream));
  return;
}
/* @casm-func addr=0x030E seg=0x0030 size=100 cc=far-callee reg-args=bx spill-args=filename save-regs=si locals="int16_t status, uint8_t palette[768]" label=ovl_30_thunk_2E28 */
int16_t ovl30_read_palette_file(uint8_t *filename, uint8_t far *destination) {
  int16_t status;
  uint8_t palette[768];
  struct CrtStream *stream;
  status = 1;
  stream = (/* @casm form=lea */ ovl30_open_stream(ovl30_palette_mode, filename));
  if (/* @casm form=or */ stream == 0) goto done;
  if (/* @casm form=or */ crt_fread(palette, OVL30_PALETTE_BYTES, 1, stream) == 0) goto done;
  crt_far_memcpy(destination, palette, OVL30_PALETTE_BYTES);
  status = 0;
done:
  if (/* @casm form=or */ stream != 0) file_close_impl(stream);
  return status;
}
/* Builds a per-channel fade step: destination[i] = max(1, round(source[i] >> shift_count)). */
/* F39a casm_shr_round8 lowers to the original push cx / shr al,cl / pop cx / adc al,0. */
/* @casm-func addr=0x0372 seg=0x0000 size=39 cc=far-caller save-regs=di,si label=ovl_30_thunk_2F3E pad-after=1 */
void ovl30_prepare_palette_delta(uint8_t far *source, uint8_t far *destination, uint16_t shift_count) {
  /* @casm loc=di */ uint16_t dst;
  uint16_t src;
  /* @casm loc=cx */ uint16_t count;
  uint8_t value;
  uint32_t pair;
  dos_push_ds();
  dst = casm_far_offset(destination);
  dos_set_es(casm_far_segment(destination));
  src = dos_lds_ptr(source);
  count = OVL30_PALETTE_BYTES;
  /* @casm loop=bottom-test */ do {
    pair = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(pair >> 16);
    value = (uint8_t)pair;
    /* Round to nearest: add back the last bit shifted out (CF). */
    value = casm_shr_round8(value, shift_count);
    /* A non-zero delta guarantees each fade step makes progress. */
    if (/* @casm form=or */ value == 0) /* @casm form=inc */ ++value;
    dst = (/* @casm form=no-cld */ casm_stosb(dst, value));
  } while ((/* @casm form=dec */ --count) != 0);
  dos_pop_ds();
  return;
}
/* Fades the live palette toward black by a per-channel delta (1/8 of each */
/* channel, rounded, at least 1) per frame_delay vsync ticks. */
/* Reuse the borrow flag from subtraction to clamp the channel to zero. */
/* @casm-stub addr=0x050E seg=0x0000 cc=far-caller */
extern void ovl30_prepare_palette_delta_local(uint8_t far *source, uint8_t far *destination, uint16_t shift_count);
/* @casm-func addr=0x039A seg=0x0000 size=176 cc=far-callee reg-args=ax spill-args=frame_delay save-regs=di,si locals="uint16_t delta_segment, uint16_t delta_offset, uint8_t far *source, int16_t colors_remaining, uint8_t palette_delta[768], int32_t deadline, int32_t observed" label=ovl_30_thunk_2A6A */
void ovl30_fade_palette_out(int16_t frame_delay, uint8_t far *palette) {
  uint16_t delta_segment;
  uint16_t delta_offset;
  uint8_t far *source;
  int16_t colors_remaining;
  uint8_t palette_delta[768];
  int32_t deadline;
  /* @casm wide=stack */ int32_t observed;
  uint16_t delta_address;
  uint16_t count;
  uint16_t delta_cursor;
  /* @casm loc=di */ uint16_t dst;
  uint16_t src;
  uint8_t value;
  /* @casm loc=dl */ uint8_t step;
  uint32_t pair;

#ifdef __CASM__
  delta_address = (uint16_t)palette_delta;
#else
  delta_address = (uint16_t)(uintptr_t)palette_delta;
#endif
  delta_offset = delta_address;
  delta_segment = dos_get_ss();
  /* @casm form=sub-zero */ count = 0;
  raw_timer_tick_hi = count;
  raw_timer_tick_lo = count;
  (/* @casm order=rtl */ ovl30_prepare_palette_delta_local((source = palette), dos_make_far_ptr(dos_get_ss(), delta_address), 3));
fade_step:
  colors_remaining = 0;
  {
    uint32_t now = get_vsync_timer_count();
    uint16_t now_low = (uint16_t)now;
    int16_t delay = frame_delay;
    uint16_t now_high = (uint16_t)(now >> 16);
    int32_t sum = (int32_t)delay;
    sum += (int32_t)casm_make32(now_high, now_low);
    deadline = sum;
  }
  dos_push_ds();
  delta_cursor = delta_offset;
  dos_set_es(delta_segment);
  dst = casm_far_offset(source);
  dos_set_es(casm_far_segment(source));
  src = dos_lds_ptr(source);
  count = OVL30_PALETTE_BYTES;
  /* @casm loop=bottom-test */ do {
    pair = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(pair >> 16);
    value = (uint8_t)pair;
    step = dos_ss_load8(delta_cursor);
    /* @casm form=inc */ ++delta_cursor;
    value -= step;
    /* SUB's CF: the step borrowed iff the wrapped result exceeds 0xFF - step. */
    if (/* @casm flags=reuse */ (uint8_t)(step ^ 0xFF) < value) {
      /* @casm form=xor-zero */ value = 0;
    }
    dst = (/* @casm form=no-cld */ casm_stosb(dst, value));
    if (/* @casm flags=reuse */ value != 0) colors_remaining = 1;
  } while ((/* @casm form=dec */ --count) != 0);
  dos_pop_ds();
  ovl30_set_palette((int16_t)casm_far_offset(palette), (int16_t)casm_far_segment(palette));
wait_frame:
  observed = (int32_t)get_vsync_timer_count();
  {
    int32_t limit = deadline;
    if (observed < limit) goto wait_frame;
  }
  if (colors_remaining != 0) goto fade_step;
  return;
}
/* @casm-func addr=0x044A seg=0x0000 size=195 cc=far-callee reg-args=ax spill-args=frame_delay save-regs=di,si locals="uint8_t far *destination, uint16_t delta_segment, uint16_t delta_offset, uint8_t far *source, int16_t colors_remaining, uint8_t palette_delta[768], int32_t deadline, int32_t observed" pad-after=1 */
void ovl30_fade_palette_in_local(int16_t frame_delay, uint8_t far *palette) {
  uint8_t far *destination;
  uint16_t delta_segment;
  uint16_t delta_offset;
  uint8_t far *source;
  int16_t colors_remaining;
  uint8_t palette_delta[768];
  int32_t deadline;
  /* @casm wide=stack */ int32_t observed;
  uint16_t delta_address;
  uint16_t count;
  uint16_t delta_cursor;
  /* @casm loc=di */ uint16_t dst;
  uint16_t src;
  /* @casm loc=al */ uint8_t level;
  /* @casm loc=ah */ uint8_t goal;
  /* @casm loc=dl */ uint8_t step;
  uint32_t pair;

#ifdef __CASM__
  delta_address = (uint16_t)palette_delta;
#else
  delta_address = (uint16_t)(uintptr_t)palette_delta;
#endif
  delta_offset = delta_address;
  delta_segment = dos_get_ss();
  {
    /* @casm wide=dx:cx */ uint8_t far *palette_pair = palette;
    destination = palette_pair;
  }
  /* @casm form=sub-zero */ count = 0;
  raw_timer_tick_hi = count;
  raw_timer_tick_lo = count;
  (/* @casm order=rtl */ ovl30_prepare_palette_delta_local((source = casm_far_ptr_from_u32(0xA000FC00UL)), dos_make_far_ptr(dos_get_ss(), delta_address), 3));
fade_step:
  colors_remaining = 0;
  {
    uint32_t now = get_vsync_timer_count();
    uint16_t now_low = (uint16_t)now;
    int16_t delay = frame_delay;
    uint16_t now_high = (uint16_t)(now >> 16);
    int32_t sum = (int32_t)delay;
    sum += (int32_t)casm_make32(now_high, now_low);
    deadline = sum;
  }
  dos_push_ds();
  delta_cursor = delta_offset;
  dos_set_es(delta_segment);
  dst = casm_far_offset(destination);
  dos_set_es(casm_far_segment(destination));
  src = dos_lds_ptr(source);
  count = OVL30_PALETTE_BYTES;
  /* @casm loop=bottom-test */ do {
    pair = (/* @casm form=no-cld */ casm_lodsb8(src));
    src = (uint16_t)(pair >> 16);
    level = (uint8_t)pair;
    goal = dos_es_load8(dst);
    {
      uint16_t lanes = casm_xchg_al_ah(casm_make16(goal, level));
      level = (uint8_t)lanes;
      goal = (uint8_t)(lanes >> 8);
    }
    step = dos_ss_load8(delta_cursor);
    /* @casm form=inc */ ++delta_cursor;
    level += step;
    if (level > goal) level = goal;
    else colors_remaining = 1;
    dst = (/* @casm form=no-cld */ casm_stosb(dst, level));
  } while ((/* @casm form=dec */ --count) != 0);
  dos_pop_ds();
  ovl30_set_palette((int16_t)casm_far_offset(palette), (int16_t)casm_far_segment(palette));
wait_frame:
  observed = (int32_t)get_vsync_timer_count();
  {
    int32_t limit = deadline;
    if (observed < limit) goto wait_frame;
  }
  if (colors_remaining != 0) goto fade_step;
  return;
}
/* @casm-thunk target=0x1a1f:0xf3e label=prepare_palette_delta_thunk,.prepare_palette_delta_thunk */
/* @casm-pad bytes=1 byte=0x00 */
/* @casm-func addr=0x0514 seg=0x0000 size=62 cc=far-caller locals="struct CrtStream *stream" label=ovl_30_thunk_2E5C */
void ovl30_load_cycle_table(void) {
  struct CrtStream *stream;
  struct CrtStream *opened;
  ovl30_cycle_table_header = 0;
  opened = (/* @casm form=lea */ ovl30_open_stream(ovl30_cycle_mode, ovl30_cycle_filename));
  stream = opened;
  if (/* @casm form=or */ opened != 0) crt_fread(ovl30_cycle_table, OVL30_CYCLE_TABLE_BYTES, 1, opened);
  if (stream != 0) ovl30_close_stream(stream);
  return;
}
/* @casm-stub addr=0x181F:0x04DE cc=far-caller */
extern void ovl30_atexit_push_or_dispatch(int16_t flag);
/* @casm-func addr=0x0552 seg=0x0055 size=56 cc=far-caller no-prologue label=ovl_30_thunk_2E4E */
void ovl30_release_loaded_segment(void) {
  if (ovl30_loaded_segment != 0) {
    ovl30_atexit_push_or_dispatch(0);
    set_word_92F6(0);
    overlay_dispatch();
    free_dos_memory(ovl30_loaded_segment);
    init_interrupt_vectors();
  }
  ovl30_loaded_segment = 0;
  return;
}
/* @casm-func addr=0x058A seg=0x0000 size=232 cc=far-callee reg-args=dx,ax,bx spill-args=selector,replacement,template save-regs=di,si locals="uint8_t path[80], uint8_t expanded[80]" label=ovl_30_thunk_2E6A */
uint16_t ovl30_load_dispatch_resource(int16_t selector, int16_t replacement, uint8_t *template, int16_t arg0, int16_t arg1, int16_t arg2, int16_t arg3, int16_t arg4, int16_t arg5) {
  uint8_t path[80];
  uint8_t expanded[80];
  int16_t dispatch_selector = selector;
  {
    /* @casm loc=cx */ uint8_t *source = template;
    crt_strcpy(path, source);
  }
  {
    /* @casm loc=si */ uint8_t *cursor = path;
    if (*cursor == 0) goto expand_path;
    selector = dispatch_selector;
replace_marker:
    if (*cursor == '#') {
      *cursor = (uint8_t)replacement;
    }
    /* @casm form=inc */ ++cursor;
    if (*cursor != 0) goto replace_marker;
  }
expand_path:
  if (ovl30_use_literal_path != 0) {
    crt_strcpy(expanded, path);
    /* @casm pad=nop */ goto load_resource;
  }
  ovl30_format_path(expanded, path);
load_resource:
  ovl30_release_segment_local();
  {
    uint16_t segment = ovl30_load_segment(expanded);
    ovl30_loaded_segment = segment;
    if (/* @casm form=or */ segment == 0) goto reset_vectors;
    {
      int16_t first_arg = arg0;
      copy_interrupt_vectors(segment);
      if (/* @casm form=or */ ovl30_dispatch_resource(dispatch_selector, arg5, arg4, arg3, arg2, arg1, first_arg) == 0) goto done;
      selector = dispatch_selector;
      dispatch_selector = arg1;
      /* Repeat dispatch until the resource handler reports completion. */
      do {
        /* The handler runs in the loop condition. */
      } while (/* @casm form=or */ ovl30_dispatch_resource(selector, arg5, arg4, arg3, arg2, dispatch_selector, first_arg) != 0);
      goto done;
    }
  }
reset_vectors:
  init_interrupt_vectors();
done:
  set_word_92F6(ovl30_loaded_segment);
  return ovl30_loaded_segment;
}
/* @casm-thunk target=0x1a1f:0xe4e label=release_loaded_segment_thunk,.release_loaded_segment_thunk */
/* @casm-pad bytes=1 byte=0x00 */
/* @casm-func addr=0x0678 seg=0x0000 size=80 cc=far-callee save-regs=di,si label=ovl_30_thunk_2A78 */
void ovl30_read_vga_palette(uint8_t far *palette) {
  uint16_t batch;
  /* @casm loc=si */ uint16_t remaining;
  /* @casm loc=di */ uint16_t dst;
  uint16_t port;
  /* @casm loc=cx */ uint16_t count;
  uint8_t status;
  /* @casm loc=ah */ uint8_t retrace_mask;

  ovl30_palette_update_active = 1;
  batch = 64;
  remaining = OVL30_PALETTE_BYTES;
  dst = casm_far_offset(palette);
  dos_set_es(casm_far_segment(palette));
  port = OVL30_VGA_DAC_READ_PORT;
  /* @casm form=xor-zero */ status = 0;
  dos_out8(port, status);
next_batch:
  port = OVL30_VGA_STATUS_PORT;
  retrace_mask = OVL30_RETRACE_MASK;
wait_active:
  status = dos_in8(port);
  status &= retrace_mask;
  if (status != 0) goto wait_active;
wait_retrace:
  status = dos_in8(port);
  status &= retrace_mask;
  if (status == 0) goto wait_retrace;
  casm_cli();
  port = OVL30_VGA_DAC_DATA_PORT;
  count = remaining;
  if (count > batch) {
    count = batch;
  }
  dos_stack_push16(count);
  /* Read a retrace-sized batch with delays between DAC accesses. */
  /* @casm loop=bottom-test */ do {
    dst = (/* @casm form=no-cld */ casm_insb(port, dst));
    /* @casm pad=nop */ goto delay_1;
  delay_1:
    /* @casm branch=short */ goto delay_2;
  delay_2:
    ;
  } while ((/* @casm form=dec */ --count) != 0);
  casm_sti();
  count = dos_stack_pop16();
  remaining -= count;
  if (remaining != 0) goto next_batch;
  ovl30_palette_update_active = 0;
  return;
}
/* @casm-pad bytes=8 byte=0x00 */
