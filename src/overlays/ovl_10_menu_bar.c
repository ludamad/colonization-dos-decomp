/* Overlay 10: menu bar, pull-down groups and items, keyboard/mouse selection,
 * and menu palette/font styles. Original payload: 5856 bytes at 0x44540.
 * CASM directives preserve Borland's 8086 register allocation and far-call ABI.
 * Explicit segment accesses and shared branch tails are kept where necessary
 * for the original machine code. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#include "../defs/types.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_types.h"
#include "../defs/viceroy_enums.h"

/* Typed resident-call views. Some addresses need different signatures or
 * register argument orders at different call sites to preserve push staging. */
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void ovl10_solid_rect(int16_t x, int16_t y, int16_t width, uint8_t color, int16_t height,
    uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset,
    uint16_t surface_segment);
/* @casm-stub addr=0x181F:0x00C4 cc=far-caller */
extern void ovl10_blit_tiled_region(uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment, uint16_t pat0, uint16_t pat2, uint16_t pat4,
    uint16_t pat6, int16_t x, int16_t y, int16_t width, int16_t height, int16_t pattern_y,
    int16_t pattern_x);
/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx */
extern void ovl10_report_invalid_bounds(int16_t message, int16_t severity, int16_t kind, int32_t y, int32_t x);
/* @casm-stub addr=0x16A8 seg=0x0000 cc=far-caller */
extern void ovl10_draw_menu_bar_veneer(uint16_t dialog_offset, uint16_t dialog_segment,
    uint16_t highlighted_group_offset, uint16_t highlighted_group_segment, int16_t update_screen);
/* @casm-stub addr=0x16AD seg=0x0000 cc=far-callee */
extern void ovl10_activate_group_veneer(uint16_t group_offset, uint16_t group_segment);
/* @casm-stub addr=0x16B2 seg=0x0000 cc=far-caller */
extern void ovl10_init_text_style_veneer(uint16_t style_offset, uint16_t style_segment,
    uint8_t far *font, uint16_t spacing, uint16_t normal_color, uint16_t solid_color,
    uint16_t accent_color);
/* @casm-stub addr=0x16BC seg=0x0000 cc=far-caller */
extern struct Ovl10Group far *ovl10_find_group_veneer(struct Ovl10Dialog far *dialog, uint16_t id);
/* @casm-stub addr=0x16C1 seg=0x0000 cc=far-caller */
extern struct Ovl10Item far *ovl10_find_item_veneer(struct Ovl10Dialog far *dialog, uint16_t id);
/* @casm-stub addr=0x181F:0x029A cc=far-caller reg-args=dx,ax */
extern uint32_t ovl10_alloc_dialog_memory(uint16_t size_high, uint16_t size_low);
/* @casm-stub addr=0x1A1F:0x0356 cc=far-callee reg-args=ax */
extern void ovl10_init_memory_cursor(uint16_t kind, int32_t extent, uint16_t block_offset,
    uint16_t block_segment, uint16_t cursor_offset, uint16_t cursor_segment);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern int16_t ovl10_free_far_block(uint16_t offset, uint16_t segment);
/* Same font-color entry, with distinct register staging. */
/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=bx,dx,ax */
extern void ovl10_set_font_colors_bx(uint16_t color2, uint16_t color1, uint16_t color0, uint16_t bg_color);
/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=dx,bx,ax */
extern void ovl10_set_font_colors_dx(uint16_t color1, uint16_t color2, uint16_t color0, uint16_t bg_color);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=bx,ax,dx */
extern int16_t ovl10_render_font_string(uint16_t *surface, int16_t x, int16_t y, uint16_t spacing,
    uint8_t far *text, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void ovl10_present_rect(int16_t src_x, int16_t src_y, int16_t dst_x, int16_t height,
    int16_t width, int16_t dst_y);
/* @casm-stub addr=0x181F:0x045C cc=far-callee reg-args=ax,dx */
extern void ovl10_wait_mouse_release(int16_t mode, int16_t running);
/* @casm-stub addr=0x181F:0x0466 cc=far-callee reg-args=ax */
extern void ovl10_poll_mouse(int16_t mode);
/* @casm-stub addr=0x1A1F:0x0364 cc=far-callee reg-args=bx,ax,dx */
extern int16_t ovl10_save_screen_region(uint16_t *surface, int16_t slot_lo, int16_t slot_hi,
    int16_t height, int16_t width, int16_t top, int16_t left);
/* @casm-stub addr=0x1A1F:0x038A cc=far-callee reg-args=bx,ax,dx */
extern void ovl10_restore_screen_region(uint16_t *surface, int16_t saved_region, int16_t flags,
    int16_t height, int16_t width, int16_t top, int16_t left);
/* @casm-stub addr=0x16B7 seg=0x0000 cc=far-caller */
extern void ovl10_measure_group_bounds_veneer(uint16_t group_offset, uint16_t group_segment,
    int16_t *out_x, int16_t *out_y, int16_t *out_width, int16_t *out_height, int16_t *out_content_x,
    int16_t *out_content_y);
/* @casm-mem addr=0x2DA8 */
extern uint16_t ovl10_screen_surface[4];

/* @casm-stub addr=0x16CB seg=0x0000 cc=far-caller */
extern void ovl10_draw_group_words(uint16_t group_offset, uint16_t group_segment,
    uint16_t item_offset, uint16_t item_segment);

/* Split-word view of crt_far_strcpy: both near string offsets use DS. */
/* @casm-stub addr=0x0D1D:0x117E cc=far-caller */
extern void ovl10_copy_split(uint16_t destination_offset, uint16_t destination_segment,
    uint16_t source_offset, uint16_t source_segment);
/* Typed view of calc_string_pixel_width: spacing in AX, then two far pointers. */
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t ovl10_calc_width(uint16_t spacing, uint8_t far *text, uint16_t font_offset, uint16_t font_segment);

/* Word-pair view of ovl10_font_line_height for calls with a live ES base. */
/* @casm-stub addr=0x0000 seg=0x0000 cc=near-caller */
extern uint16_t ovl10_font_height_words(uint16_t offset, uint16_t segment);

/* Split-word and typed-pool views of the same allocator. */
/* @casm-stub addr=0x181F:0x002C cc=far-callee reg-args=ax,dx */
extern uint8_t far *ovl10_pool_alloc_record(uint16_t size, uint16_t size_high,
    uint16_t pool_offset, uint16_t pool_segment);
/* @casm-stub addr=0x181F:0x002C cc=far-callee reg-args=ax,dx */
extern uint8_t far *ovl10_pool_alloc_wide(uint16_t size, uint16_t size_high, uint8_t far *pool);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl10_draw_rect_outline(int16_t x1, int16_t y1, int16_t x2, uint8_t color, int16_t y2,
    uint16_t h, uint16_t stride, uint16_t off, uint16_t seg);
/* @casm-stub addr=0x004A seg=0x0000 cc=near-callee reg-args=ax,bx,dx */
extern void ovl10_fill_rect_bytes_abx(int16_t x, int16_t width, int16_t y, int16_t unused0,
    int16_t unused1, uint8_t pattern_color, uint8_t color, int16_t pattern_width, int16_t pattern_x,
    int16_t pattern_y, int16_t height, uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x16D5 seg=0x0000 cc=far-caller */
extern uint16_t ovl10_label_hotkey_words(uint16_t label_offset, uint16_t label_segment);
/* @casm-stub addr=0x16C6 seg=0x0000 cc=far-caller */
extern int16_t ovl10_measure_label_split(uint16_t style_offset, uint16_t style_segment, uint8_t far *text);

/* Target record layouts: links are four-byte 16:16 far pointers.
 * A disabled group is omitted from the menu bar; items can independently
 * be disabled or hidden. */
#ifdef __CASM__
struct Ovl10TextStyle {
  int16_t spacing;
  uint16_t normal_color;
  uint16_t solid_color;
  uint16_t accent_color;
  uint8_t far *font;
};

struct Ovl10Dialog {
  uint16_t selection;
  uint16_t group_count;
  int16_t bar_y;
  int16_t group_gap;
  int16_t row_gap;
  int16_t bar_text_inset;
  int16_t item_padding;
  uint16_t bar_background;
  uint16_t bar_pattern_color;
  uint16_t panel_background;
  uint16_t panel_pattern_color;
  uint16_t item_highlight;
  uint16_t item_highlight_pattern;
  uint16_t group_highlight;
  uint16_t group_highlight_pattern;
  uint16_t panel_border;
  struct Ovl10TextStyle bar_style;
  struct Ovl10TextStyle item_style;
  struct Ovl10Group far *first_group;
  uint8_t pool[18];
};

struct Ovl10Group {
  uint16_t item_count;
  int16_t left;
  int16_t label_width;
  int16_t panel_width;
  uint16_t hotkey;
  uint16_t id;
  uint16_t flags;
  uint8_t far *label;
  struct Ovl10Dialog far *parent;
  struct Ovl10Group far *next;
  struct Ovl10Group far *prev;
  struct Ovl10Item far *first_item;
};

struct Ovl10Item {
  uint16_t flags;
  uint16_t hotkey;
  uint16_t id;
  uint8_t far *label;
  uint8_t reserved_0a[4];
  struct Ovl10Item far *next;
  struct Ovl10Item far *prev;
};

#endif

/* Menu-local constants for encoded accelerators, flags and target layouts. */
enum Ovl10MenuKey {
  MENU_ACCELERATOR_MARK = 126,
  ASCII_DIGIT_TWO = 50,
  ASCII_DIGIT_EIGHT = 56
};

enum Ovl10MenuFlags {
  MENU_GROUP_DISABLED = 1,
  MENU_ITEM_DISABLED = 1,
  MENU_ITEM_HIDDEN = 2,
  MENU_ITEM_UNAVAILABLE = 3,
  MENU_ENABLE_MASK = 0xfe,
  MENU_ITEM_SHOW_MASK = 0xfd
};

enum Ovl10CharacterClass {
  MENU_CHAR_LOWERCASE = 2,
  MENU_CHAR_DIGIT = 4,
  MENU_CHAR_CLASS_DS_OFFSET = 0x27ed
};

enum Ovl10BiosKeyboard {
  BIOS_DATA_SEGMENT = 0x40,
  BIOS_SHIFT_FLAGS_OFFSET = 0x17,
  BIOS_ALT_PRESSED = 8
};

enum Ovl10RecordLayout {
  MENU_DIALOG_BYTES = 78,
  MENU_DIALOG_POOL_OFFSET = 60,
  MENU_GROUP_BYTES = 34,
  MENU_ITEM_BYTES = 22,
  MENU_RESIDENT_DATA_SEGMENT = 0x1b5a
};

struct Ovl10Pattern {
  uint16_t word0;
  uint16_t word2;
  uint16_t word4;
  uint16_t word6;
};

/* Menu palette and text-classification data in the resident data segment. */
/* @casm-mem addr=0x149C */
extern uint16_t ovl10_bar_background;
/* @casm-mem addr=0x149E */
extern uint16_t ovl10_bar_pattern_color;
/* @casm-mem addr=0x14A0 */
extern uint16_t ovl10_panel_background;
/* @casm-mem addr=0x14A2 */
extern uint16_t ovl10_panel_pattern_color;
/* @casm-mem addr=0x14A4 */
extern uint16_t ovl10_item_highlight;
/* @casm-mem addr=0x14A6 */
extern uint16_t ovl10_item_highlight_pattern;
/* @casm-mem addr=0x14A8 */
extern uint16_t ovl10_group_highlight;
/* @casm-mem addr=0x14AA */
extern uint16_t ovl10_group_highlight_pattern;
/* @casm-mem addr=0x14AC */
extern uint16_t ovl10_panel_border;
/* @casm-mem addr=0x14AE */
extern uint16_t ovl10_item_normal;
/* @casm-mem addr=0x14B0 */
extern uint16_t ovl10_item_solid;
/* @casm-mem addr=0x14B2 */
extern uint16_t ovl10_item_accent;
/* @casm-mem addr=0x14B4 */
extern uint16_t ovl10_bar_normal;
/* @casm-mem addr=0x14B6 */
extern uint16_t ovl10_bar_solid;
/* @casm-mem addr=0x14B8 */
extern uint16_t ovl10_bar_accent;
/* @casm-mem addr=0x14BA */
extern struct Ovl10Pattern *ovl10_pattern;
/* @casm-mem addr=0x14BC note="Start of resource key; total extent not established." */
extern uint8_t ovl10_palette_resource_name;
/* @casm-mem addr=0x27ED */
extern uint8_t ovl10_char_class[256];

/* Font height 6 uses a five-pixel line advance. */
/* @casm-func addr=0x0000 seg=0x0000 size=21 cc=near-caller label=menu_font_height_entry */
uint16_t ovl10_font_line_height(uint8_t far *font) {
  uint16_t offset = (uint16_t)(far_uintptr_t)font;
  dos_set_es((uint16_t)((far_uintptr_t)font >> 16));
  {
    /* @casm loc=bl */ uint8_t first_byte = dos_es_load8(offset);
    /* @casm loc=bx form=sub-zero */ uint16_t height = first_byte;
    if (height == 6) {
      /* @casm form=dec */ --height;
    }
    return height;
  }
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0016 seg=0x0000 size=52 cc=far-caller note="Initialize the Ovl10TextStyle far record; offset/selector pairs represent the original two far-pointer arguments at the exact ABI stack positions. Split words preserve the interleaved loads before setting ES." label=ovl_10_thunk_22DE */
void ovl10_init_text_style(uint16_t style_offset, uint16_t style_segment, uint16_t font_offset,
    uint16_t font_segment, uint16_t spacing, uint16_t normal_color, uint16_t solid_color,
    uint16_t accent_color) {
  uint16_t style = style_offset;
  uint16_t value = spacing;
  dos_set_es(style_segment);
  dos_es_store16(style, value);
  value = normal_color;
  dos_es_store16(style + 2, value);
  value = solid_color;
  dos_es_store16(style + 4, value);
  value = accent_color;
  dos_es_store16(style + 6, value);
  value = font_offset;
  uint16_t font_selector = font_segment;
  dos_es_store16(style + 8, value);
  dos_es_store16(style + 10, font_selector);
  return;
}

/* Fill the region with the optional menu texture or a solid palette color. */
/* @casm-func addr=0x004A seg=0x0000 size=99 cc=near-callee reg-args=ax,dx,bx spill-args=x label=menu_fill_rectangle_entry */
void ovl10_fill_rectangle(int16_t x, int16_t y, int16_t width, int16_t unused0, int16_t unused1,
    uint16_t pattern_color, uint16_t color, int16_t pattern_width, int16_t pattern_x,
    int16_t pattern_y, int16_t height, uint16_t surface_height_arg, uint16_t surface_stride_arg,
    uint16_t surface_offset_arg, uint16_t surface_segment_arg) {
  /* @casm loc=ax init=uninit */ int16_t x_in;
#ifndef __CASM__
  x_in = x;
#endif
  if (ovl10_pattern != 0 && (uint8_t)color == 7) {
    (/* @casm order=rtl form=keep-sp */ ovl10_blit_tiled_region(
        surface_height_arg, surface_stride_arg, surface_offset_arg, surface_segment_arg,
        ovl10_pattern->word0,
        ovl10_pattern->word2,
        ovl10_pattern->word4,
        ovl10_pattern->word6,
        x_in, y, width, height, pattern_y, pattern_x));
    return;
  }
  ovl10_solid_rect(x, y, width, (uint8_t)color, height, surface_height_arg, surface_stride_arg, surface_offset_arg, surface_segment_arg);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Measure the visible label, skipping the accelerator marker. */
/* @casm-func addr=0x00AE seg=0x0000 size=86 cc=far-caller save-regs=si locals="uint8_t local_text[80]" label=ovl_10_thunk_230E */
int16_t ovl10_measure_label(struct Ovl10TextStyle far *style, uint8_t far *text) {
  uint8_t local_text[80];
  /* @casm loc=si */ uint8_t *separator;
  uint16_t style_offset;
  crt_far_strcpy((uint8_t far *)local_text, text);
  /* Remove the accent marker before measuring the displayed label. */
  separator = crt_file_error_check(local_text, MENU_ACCELERATOR_MARK);
  if (/* @casm form=or */ separator != 0) {
    /* @casm loc=ax form=lea */ uint8_t *suffix = separator + 1;
    (/* @casm order=rtl */ ovl10_copy_split((uint16_t)(uintptr_t)separator, dos_get_ds(), (uint16_t)(uintptr_t)suffix, dos_get_ds()));
  }
  style_offset = (uint16_t)(far_uintptr_t)style;
  dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
  return ovl10_calc_width(dos_es_load16(style_offset), (uint8_t far *)local_text,
      dos_es_load16(style_offset + 8), dos_es_load16(style_offset + 10));
}

/* Draw a label, using the accent color for the marked character. */
/* @casm-func addr=0x0104 seg=0x0000 size=313 cc=far-caller save-regs=di,si locals="uint16_t text_seg, uint16_t unused_04, uint8_t character[2], uint16_t saved1_seg, uint16_t saved1_off, uint16_t saved2_seg, uint16_t saved2_off" label=ovl_10_thunk_2332 */
int16_t ovl10_render_label(struct Ovl10TextStyle far *style, uint8_t far *text, int16_t x, int16_t y, int16_t solid) {
  uint16_t text_seg;
  uint16_t unused_04;
  uint8_t character[2];
  uint16_t saved1_seg;
  uint16_t saved1_off;
  uint16_t saved2_seg;
  uint16_t saved2_off;
  uint16_t cursor;
  uint16_t style_off;
  uint16_t ptr;
  int16_t work;
  if (solid == 0) goto multi_char;
  cursor = (uint16_t)(far_uintptr_t)style;
solid_style_es:
  dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
solid_color_call:
  {
    /* @casm loc=bx */ uint16_t solid_color = dos_es_load16(cursor + 4);
    style_off = dos_get_es();
    ovl10_set_font_colors_bx(solid_color, solid_color, 0xffff, dos_es_load16(cursor + 4));
  }
  dos_set_es(style_off);
  style_off = dos_get_es();
  work = ovl10_render_font_string((/* @casm form=lea */ &ovl10_screen_surface[0]), x, y, dos_es_load16(cursor), text, dos_es_load16(cursor + 8), dos_es_load16(cursor + 10));
  dos_set_es(style_off);
  work += dos_es_load16(cursor + 0);
  x = work;
  /* @casm branch=near pad=nop */ goto done;
multi_char:
  style_off = (uint16_t)(far_uintptr_t)style;
  character[1] = 0;
  dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
normal_color_call:
  {
    uint16_t normal_color = dos_es_load16(style_off + 2);
    ovl10_set_font_colors_dx(normal_color, normal_color, 0xffff, dos_es_load16(style_off + 2));
  }
  ptr = (uint16_t)(far_uintptr_t)text;
  dos_set_es((uint16_t)((far_uintptr_t)text >> 16));
  cursor = ptr;
  text_seg = dos_get_es();
  if (dos_es_load8(ptr) != 0) goto next_char;
  /* @casm branch=near */ goto done;
next_char:
  if (dos_es_load8(cursor) != MENU_ACCELERATOR_MARK) goto plain_char;
  dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
accent_color_call:
  {
    /* @casm loc=bx */ uint16_t accent_color = dos_es_load16(style_off + 6);
    saved1_off = style_off;
    saved1_seg = dos_get_es();
    (/* @casm order=rtl */ ovl10_set_font_colors_bx(accent_color, accent_color, 0xffff, dos_es_load16(style_off + 6)));
  }
  dos_set_es(text_seg);
  /* @casm form=inc */ ++cursor;
  character[0] = dos_es_load8(cursor);
  ptr = saved1_off;
  dos_set_es(saved1_seg);
accent_render_call:
  work = ovl10_render_font_string((/* @casm form=lea */ &ovl10_screen_surface[0]), x, y, dos_es_load16(ptr), (uint8_t far *)character, dos_es_load16(ptr + 8), dos_es_load16(ptr + 10));
  ptr = saved1_off;
  dos_set_es(saved1_seg);
  work += dos_es_load16(ptr + 0);
  x = work;
  {
    /* @casm loc=bx */ uint16_t norm = dos_es_load16(ptr + 2);
    (/* @casm order=rtl */ ovl10_set_font_colors_bx(norm, norm, 0xffff, dos_es_load16(ptr + 2)));
  }
  /* @casm branch=short pad=nop */ goto advance_char;
plain_char:
  character[0] = dos_es_load8(cursor);
  dos_set_es((uint16_t)((far_uintptr_t)style >> 16));
  saved2_off = style_off;
  saved2_seg = dos_get_es();
  work = (/* @casm order=rtl */ ovl10_render_font_string((/* @casm form=lea */ &ovl10_screen_surface[0]), x, y, dos_es_load16(style_off), (uint8_t far *)character, dos_es_load16(style_off + 8), dos_es_load16(style_off + 10)));
  ptr = saved2_off;
  dos_set_es(saved2_seg);
  work += dos_es_load16(ptr + 0);
  x = work;
advance_char:
  dos_set_es(text_seg);
  /* @casm form=inc */ ++cursor;
  if (dos_es_load8(cursor) == 0) goto done;
  /* @casm branch=near */ goto next_char;
done:
  return x;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Decode ordinary accelerators and specially marked function-key labels. */
/* @casm-func addr=0x023E seg=0x0000 size=183 cc=far-caller save-regs=di,si locals="uint16_t last_seg, uint16_t unused_04[3], uint16_t default_key, uint16_t unused_0c" label=ovl_10_thunk_234A */
uint16_t ovl10_label_hotkey(uint8_t far *text) {
  uint16_t last_seg;
  uint16_t unused_04[3];
  uint16_t default_key;
  uint16_t unused_0c;
  uint16_t work;
  /* @casm loc=bx */ uint16_t ch;
  /* @casm loc=cx */ uint16_t result;
  uint16_t seg_tmp;
  uint16_t last_off;
  uint8_t *first_off;
  default_key = 0;
  {
    uint8_t far *last = crt_far_strrchr(text, MENU_ACCELERATOR_MARK);
    last_off = (uint16_t)(far_uintptr_t)last;
    last_seg = (uint16_t)((far_uintptr_t)last >> 16);
  }
  {
    uint8_t far *first = crt_far_strchr_and_helpers(text, MENU_ACCELERATOR_MARK);
    first_off = (uint8_t *)(uintptr_t)(uint16_t)(far_uintptr_t)first;
    result = last_seg;
    work = (uint16_t)(far_uintptr_t)first;
    seg_tmp = (uint16_t)((far_uintptr_t)first >> 16);
    if (work != last_off) goto check_fn;
    if (seg_tmp == result) goto fallback;
  }
check_fn:
  dos_set_ds(seg_tmp);
  if (first_off[1] != 'F') goto fallback;
  dos_set_es(last_seg);
  {
    /* @casm loc=bl */ uint8_t ch_lo = dos_es_load8((uint16_t)(last_off + 1));
    ch = ch_lo;
  }
  if ((dos_ss_load8((uint16_t)(ch + MENU_CHAR_CLASS_DS_OFFSET)) & MENU_CHAR_DIGIT) == 0) goto fallback;
  result = 315;
  first_off += 3;
  if (first_off[0] == ASCII_DIGIT_ZERO) {
    result = 340;
    if (first_off[2] == ASCII_DIGIT_ZERO) {
      result = 350;
    }
  }
  if (dos_es_load8((uint16_t)(last_off + (-1))) == ASCII_DIGIT_ONE) {
    result += 9;
    /* @casm branch=short pad=nop */ goto done;
  }
  work = ch;
  work -= ASCII_DIGIT_ONE;
  result += work;
  /* @casm branch=short pad=nop */ goto done;
fallback:
  work = last_seg;
  if ((work |= last_off) != 0) {
    dos_set_es(last_seg);
    {
      /* @casm loc=bl */ uint8_t ch_lo = dos_es_load8((uint16_t)(last_off + 1));
      ch = ch_lo;
    }
    if ((dos_ss_load8((uint16_t)(ch + MENU_CHAR_CLASS_DS_OFFSET)) & MENU_CHAR_LOWERCASE) == 0) goto plain_char;
    result = ch;
    result -= ASCII_SPACE;
    /* @casm branch=short pad=nop */ goto done;
  }
  result = default_key;
  /* @casm branch=short pad=nop */ goto done;
plain_char:
  result = ch;
done:
  work = result;
  result = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds(result);
  return work;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Allocate the dialog and its trailing pool; initialize layout and styles. */
/* @casm-func addr=0x02F6 seg=0x0000 size=328 cc=far-caller save-regs=di,si locals="uint16_t dialog_seg_copy, uint16_t unused_04[3], uint16_t result_seg, uint16_t result_off, uint16_t alloc_seg, uint16_t unused_10, uint16_t cursor_seg, uint16_t cursor_off, uint16_t unused_16[2], uint16_t saved1_seg, uint16_t saved1_off, uint16_t saved2_seg, uint16_t saved2_off" label=ovl_10_thunk_22D2 */
struct Ovl10Dialog far *ovl10_create_dialog(uint16_t pool_bytes, uint8_t far *font) {
  uint16_t dialog_seg_copy;
  uint16_t unused_04[3];
  uint16_t result_seg;
  uint16_t result_off;
  uint16_t alloc_seg;
  uint16_t unused_10;
  uint16_t cursor_seg;
  uint16_t cursor_off;
  uint16_t unused_16[2];
  uint16_t saved1_seg;
  uint16_t saved1_off;
  uint16_t saved2_seg;
  uint16_t saved2_off;
  /* @casm loc=ax */ uint16_t work_value;
  uint16_t record_offset;
  /* @casm loc=cx */ uint16_t count_value;
  /* @casm loc=dx */ uint16_t other_value;
  uint16_t source_offset;
  uint16_t destination_offset;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t cleared = 0;
    result_seg = cleared;
    result_off = cleared;
  }
  {
    int32_t alloc_size = (int32_t)(int16_t)(pool_bytes + MENU_DIALOG_BYTES);
    uint32_t block = ovl10_alloc_dialog_memory((uint16_t)(alloc_size >> 16), (uint16_t)alloc_size);
    destination_offset = (uint16_t)block;
    alloc_seg = (uint16_t)(block >> 16);
    other_value = (uint16_t)(block >> 16);
    if ((other_value |= (uint16_t)block) == 0) {
      /* @casm branch=near */ goto cleanup;
    }
  }
  work_value = alloc_seg;
  count_value = destination_offset;
  record_offset = work_value;
  source_offset = count_value;
  dialog_seg_copy = work_value;
  cursor_off = count_value;
  cursor_seg = record_offset;
  count_value += MENU_DIALOG_POOL_OFFSET;
  {
    int32_t extent = (int32_t)(int16_t)pool_bytes;
    work_value = cursor_off;
    other_value = record_offset;
    work_value += MENU_DIALOG_BYTES;
    (/* @casm order=rtl */ ovl10_init_memory_cursor(
        40,
        extent,
        work_value, other_value,
        count_value, record_offset));
  }
  record_offset = cursor_off;
  dos_set_es(cursor_seg);
  /* @casm form=sub-zero */ work_value = 0;
  dos_es_store16(record_offset + 58, work_value);
  dos_es_store16(record_offset + 56, work_value);
  dos_es_store16(record_offset + 2, work_value);
  dos_es_store16(record_offset + 6, 12);
  dos_es_store16(record_offset + 8, 3);
  dos_es_store16(record_offset + 12, 4);
  work_value = 1;
  dos_es_store16(record_offset + 4, work_value);
  dos_es_store16(record_offset + 10, work_value);
  work_value = ovl10_bar_background;
  dos_set_es(dialog_seg_copy);
  dos_es_store16(source_offset + 14, work_value);
  work_value = ovl10_bar_pattern_color;
  dos_es_store16(source_offset + 16, work_value);
  {
    /* @casm loc=ax form=lea */ uint16_t bar_style_off = source_offset + 32;
    saved1_off = source_offset;
    saved1_seg = dos_get_es();
    (/* @casm order=rtl form=far */ ovl10_init_text_style_veneer(
        bar_style_off, dos_get_es(),
        font, 0, ovl10_bar_normal, ovl10_bar_solid, ovl10_bar_accent));
  }
  work_value = ovl10_group_highlight;
  record_offset = saved1_off;
  dos_set_es(saved1_seg);
  dos_es_store16(record_offset + 26, work_value);
  work_value = ovl10_group_highlight_pattern;
  dos_es_store16(record_offset + 28, work_value);
  work_value = ovl10_panel_background;
  dos_set_es(dialog_seg_copy);
  dos_es_store16(source_offset + 18, work_value);
  work_value = ovl10_panel_pattern_color;
  dos_es_store16(source_offset + 20, work_value);
  work_value = ovl10_item_highlight;
  dos_es_store16(source_offset + 22, work_value);
  work_value = ovl10_item_highlight_pattern;
  dos_es_store16(source_offset + 24, work_value);
  work_value = ovl10_panel_border;
  dos_es_store16(source_offset + 30, work_value);
  {
    /* @casm loc=ax form=lea */ uint16_t item_style_off = source_offset + 44;
    saved2_off = source_offset;
    saved2_seg = dos_get_es();
    (/* @casm order=rtl form=far */ ovl10_init_text_style_veneer(
        item_style_off, dos_get_es(),
        font, 0, ovl10_item_normal, ovl10_item_solid, ovl10_item_accent));
  }
  work_value = saved2_off;
  other_value = saved2_seg;
  result_off = work_value;
  result_seg = other_value;
cleanup:
  work_value = alloc_seg;
  if ((work_value |= destination_offset) == 0) goto done;
  work_value = alloc_seg;
  if (destination_offset == result_off) {
    if (work_value == result_seg) goto done;
  }
  ovl10_free_far_block(destination_offset, work_value);
done:
  return (struct Ovl10Dialog far *)(far_uintptr_t)(((uint32_t)result_seg << 16) | result_off);
}

/* Search the dialog's linked list of menu groups by command ID. */
/* @casm-func addr=0x043E seg=0x0000 size=69 cc=far-caller save-regs=di,si locals="uint16_t result_seg, uint16_t unused_04" label=ovl_10_thunk_22F6 */
struct Ovl10Group far *ovl10_find_group(struct Ovl10Dialog far *dialog, uint16_t id) {
  uint16_t result_seg;
  uint16_t unused_04;
  /* @casm loc=cx form=sub-zero */ uint16_t found = 0;
  /* @casm loc=ax form=sub-zero */ int16_t work = 0;
  int32_t zero = (int32_t)work;
  uint16_t result_off = (uint16_t)zero;
  /* @casm loc=si */ uint16_t dlg_off;
  struct Ovl10Group *grp;
  result_seg = (uint16_t)(zero >> 16);
  dlg_off = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  grp = (struct Ovl10Group *)(uintptr_t)dos_lds_es((uint16_t)(dlg_off + 56));
next_group:
  work = (int16_t)dos_get_ds();
  if ((work |= (int16_t)(uint16_t)(uintptr_t)grp) == 0) goto done;
  work = (int16_t)id;
  if (/* @casm form=dir-rm */ grp->id == (uint16_t)work) {
    found = 1;
    result_off = (uint16_t)(uintptr_t)grp;
    result_seg = dos_get_ds();
    /* @casm branch=short pad=nop */ goto check;
  }
  grp = (struct Ovl10Group *)(uintptr_t)dos_lds_ds((uint16_t)((uint16_t)(uintptr_t)grp + 22));
check:
  if (/* @casm form=or */ found == 0) goto next_group;
done:
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
  return (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)result_seg << 16) | result_off);
}
/* @casm-pad bytes=1 byte=0x90 */

/* Search all groups for an item with the requested command ID. */
/* @casm-func addr=0x0484 seg=0x0000 size=149 cc=far-caller save-regs=di,si locals="uint16_t unused[2], uint16_t item_segment, uint16_t unused2[3], uint16_t group_segment, uint16_t saved_group, uint16_t unused3[2], uint16_t result_segment, uint16_t result_offset" label=ovl_10_thunk_2302 */
struct Ovl10Item far *ovl10_find_item(struct Ovl10Dialog far *dialog, uint16_t id) {
  uint16_t unused[2];
  uint16_t item_segment;
  uint16_t unused2[3];
  uint16_t group_segment;
  uint16_t saved_group;
  uint16_t unused3[2];
  uint16_t result_segment;
  uint16_t result_offset;
  /* @casm loc=cx form=sub-zero */ uint16_t found = 0;
  /* @casm loc=ax form=sub-zero */ uint16_t scratch = 0;
  uint16_t segment;
  uint16_t cursor;
  /* @casm loc=di */ uint16_t first_item;
  uint16_t group;
  result_segment = scratch;
  result_offset = scratch;
  cursor = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  scratch = dos_es_load16(cursor + 56);
  segment = dos_es_load16(cursor + 58);
  group = scratch;
  group_segment = segment;
next_group:
  scratch = segment;
  if ((scratch |= group) == 0) goto done;
  dos_set_es(segment);
  scratch = dos_es_load16(group + 30);
  segment = dos_es_load16(group + 32);
  first_item = scratch;
  item_segment = segment;
  if (/* @casm form=or */ found != 0) goto advance_group;
  saved_group = group;
  cursor = scratch;
  group = result_offset;
next_item:
  scratch = item_segment;
  if ((scratch |= cursor) == 0) goto save_result;
  scratch = id;
  dos_set_es(item_segment);
  if (dos_es_load16(cursor + 4) == scratch) {
    found = 1;
    scratch = dos_get_es();
    group = cursor;
    result_segment = scratch;
    goto check_item;
  }
  scratch = dos_es_load16(cursor + 14);
  segment = dos_es_load16(cursor + 16);
  cursor = scratch;
  item_segment = segment;
check_item:
  if (/* @casm form=or */ found == 0) goto next_item;
save_result:
  result_offset = group;
  group = saved_group;
advance_group:
  dos_set_es(group_segment);
  scratch = dos_es_load16(group + 22);
  segment = dos_es_load16(group + 24);
  group = scratch;
  group_segment = segment;
  if (/* @casm form=or */ found == 0) goto next_group;
done:
  return (struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)result_segment << 16) | result_offset);
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x051A seg=0x0000 size=56 cc=far-caller save-regs=si locals="uint16_t group_segment, uint16_t reserved" label=ovl_10_thunk_145C */
void ovl10_set_group_disabled(struct Ovl10Dialog far *dialog, uint16_t id, int16_t disabled) {
  uint16_t group_segment;
  uint16_t reserved;
  /* @casm wide=dx:ax */ struct Ovl10Group far *group = (ovl10_find_group_veneer(dialog, id));
  /* @casm loc=si form=dir-r */ uint16_t offset = (uint16_t)(far_uintptr_t)group;
  uint16_t nonnull;
  group_segment = (uint16_t)((far_uintptr_t)group >> 16);
  nonnull = (uint16_t)((far_uintptr_t)group >> 16);
  if ((nonnull |= (uint16_t)(far_uintptr_t)group) != 0) {
    dos_set_es(group_segment);
    if (disabled != 0) {
      dos_es_store8(offset + 12, dos_es_load8(offset + 12) | MENU_GROUP_DISABLED);
      /* @casm pad=nop */ return;
    }
    dos_es_store8(offset + 12, dos_es_load8(offset + 12) & MENU_ENABLE_MASK);
  }
  return;
}
/* @casm-func addr=0x0552 seg=0x0000 size=47 cc=far-caller save-regs=si locals=4 label=ovl_10_thunk_1146 */
void ovl10_set_item_disabled(struct Ovl10Dialog far *dialog, uint16_t id, int16_t disabled) {
  struct Ovl10Item far *item = (ovl10_find_item_veneer(dialog, id));
  /* @casm loc=si form=dir-r */ uint16_t offset = (uint16_t)(far_uintptr_t)item;
  if (disabled != 0) {
    dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
    dos_es_store8(offset, dos_es_load8(offset) | MENU_ITEM_DISABLED);
    return;
  }
  dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
  dos_es_store8(offset, dos_es_load8(offset) & MENU_ENABLE_MASK);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Enable every item in every group, including hidden items. */
/* @casm-func addr=0x0582 seg=0x0000 size=68 cc=far-caller save-regs=di locals="uint16_t unused_02, uint16_t unused_04, uint16_t grp_seg, uint16_t unused_08" label=ovl_10_thunk_115E */
void ovl10_enable_all_items(struct Ovl10Dialog far *dialog) {
  uint16_t unused_02;
  uint16_t unused_04;
  uint16_t grp_seg;
  uint16_t unused_08;
  uint16_t ptr = (uint16_t)(far_uintptr_t)dialog;
  uint16_t work;
  uint16_t seg;
  uint16_t grp;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = dos_es_load16((uint16_t)(ptr + 56));
  seg = dos_es_load16((uint16_t)(ptr + 58));
  grp = work;
  grp_seg = seg;
  if ((seg |= work) == 0) goto done;
  dos_set_es(grp_seg);
next_group:
  ptr = dos_lds_es((uint16_t)(grp + 30));
  work = dos_get_ds();
  if ((work |= ptr) == 0) goto group_done;
  do {
    *(uint8_t *)(uintptr_t)ptr &= MENU_ENABLE_MASK;
    ptr = dos_lds_ds((uint16_t)(ptr + 14));
    work = dos_get_ds();
  } while ((work |= ptr) != 0);
group_done:
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds(work);
  {
    uint16_t next_seg = dos_es_load16((uint16_t)(grp + 24));
    grp = dos_es_load16((uint16_t)(grp + 22));
    dos_set_es(next_seg);
  }
  work = dos_get_es();
  if ((work |= grp) != 0) goto next_group;
done:
  return;
}
/* @casm-func addr=0x05C6 seg=0x0000 size=47 cc=far-caller save-regs=si locals=4 label=ovl_10_thunk_113A */
void ovl10_set_item_hidden(struct Ovl10Dialog far *dialog, uint16_t id, int16_t hidden) {
  struct Ovl10Item far *item = (ovl10_find_item_veneer(dialog, id));
  /* @casm loc=si form=dir-r */ uint16_t offset = (uint16_t)(far_uintptr_t)item;
  if (hidden != 0) {
    dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
    dos_es_store8(offset, dos_es_load8(offset) | MENU_ITEM_HIDDEN);
    return;
  }
  dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
  dos_es_store8(offset, dos_es_load8(offset) & MENU_ITEM_SHOW_MASK);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Clear the hidden flag on all items, preserving their enabled state. */
/* @casm-func addr=0x05F6 seg=0x0000 size=68 cc=far-caller save-regs=di locals="uint16_t unused_02, uint16_t unused_04, uint16_t grp_seg, uint16_t unused_08" label=ovl_10_thunk_1152 */
void ovl10_show_all_items(struct Ovl10Dialog far *dialog) {
  uint16_t unused_02;
  uint16_t unused_04;
  uint16_t grp_seg;
  uint16_t unused_08;
  uint16_t ptr = (uint16_t)(far_uintptr_t)dialog;
  uint16_t work;
  uint16_t seg;
  uint16_t grp;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = dos_es_load16((uint16_t)(ptr + 56));
  seg = dos_es_load16((uint16_t)(ptr + 58));
  grp = work;
  grp_seg = seg;
  if ((seg |= work) == 0) goto done;
  dos_set_es(grp_seg);
next_group:
  ptr = dos_lds_es((uint16_t)(grp + 30));
  work = dos_get_ds();
  if ((work |= ptr) == 0) goto group_done;
  do {
    *(uint8_t *)(uintptr_t)ptr &= MENU_ITEM_SHOW_MASK;
    ptr = dos_lds_ds((uint16_t)(ptr + 14));
    work = dos_get_ds();
  } while ((work |= ptr) != 0);
group_done:
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds(work);
  {
    uint16_t next_seg = dos_es_load16((uint16_t)(grp + 24));
    grp = dos_es_load16((uint16_t)(grp + 22));
    dos_set_es(next_seg);
  }
  work = dos_get_es();
  if ((work |= grp) != 0) goto next_group;
done:
  return;
}

/* Append a group to the menu bar and compute its horizontal extent. */
/* @casm-func addr=0x063A seg=0x0000 size=411 cc=far-caller save-regs=di,si locals="int16_t unused_02[2], int16_t group_left, uint16_t group_seg, uint16_t unused_0a, uint16_t prev_seg, uint16_t prev_off, struct Ovl10Dialog far *saved_dlg, struct Ovl10Group far *saved_grp" label=ovl_10_thunk_231A */
struct Ovl10Group far *ovl10_append_group(struct Ovl10Dialog far *dialog, uint8_t far *label,
    uint16_t id, int16_t right_align) {
  int16_t unused_02[2];
  int16_t group_left;
  uint16_t group_seg;
  uint16_t unused_0a;
  uint16_t prev_seg;
  uint16_t prev_off;
  struct Ovl10Dialog far *saved_dlg;
  struct Ovl10Group far *saved_grp;
  int16_t work;
  uint16_t ptr;
  uint16_t acc_left;
  uint16_t other;
  uint16_t grp;
  /* @casm loc=di */ uint16_t dlg_or_prev;
  group_left = 0;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 56);
  other = dos_es_load16(ptr + 58);
  dlg_or_prev = (uint16_t)work;
  prev_seg = other;
  acc_left = (uint16_t)work;
  grp = other;
  ptr = (uint16_t)work;
  group_seg = other;
  if ((grp |= acc_left) == 0) goto empty_list;
  dos_set_ds(other);
  do {
    acc_left = dos_ds_load16(ptr + 2);
    acc_left += dos_ds_load16(ptr + 4);
    work = (int16_t)dos_get_ds();
    dlg_or_prev = ptr;
    dos_set_es((uint16_t)work);
    ptr = dos_lds_ds(ptr + 22);
    work = (int16_t)dos_get_ds();
  } while ((work |= (int16_t)ptr) != 0);
  prev_seg = dos_get_es();
  group_left = (int16_t)acc_left;
  prev_off = dlg_or_prev;
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
allocate:
  /* @casm form=dir-r */ dlg_or_prev = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(dlg_or_prev + 6);
  group_left += work;
  {
    uint16_t pool_off = /* @casm form=lea */ (dlg_or_prev + MENU_DIALOG_POOL_OFFSET);
    uint8_t far *fresh = (/* @casm order=rtl form=cwd */ ovl10_pool_alloc_record(MENU_GROUP_BYTES, 0, pool_off, dos_get_es()));
    grp = (uint16_t)(far_uintptr_t)fresh;
    other = (uint16_t)((far_uintptr_t)fresh >> 16);
  }
  group_seg = other;
  work = (int16_t)prev_seg;
  if ((work |= (int16_t)prev_off) == 0) goto first_group;
  work = (int16_t)other;
  ptr = prev_off;
  dos_set_es(prev_seg);
  dos_es_store16(ptr + 22, grp);
  dos_es_store16(ptr + 24, (uint16_t)work);
  goto link_group;
empty_list:
  prev_off = dlg_or_prev;
  /* @casm branch=short pad=nop */ goto allocate;
first_group:
  work = (int16_t)other;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(dlg_or_prev + 56, grp);
  dos_es_store16(dlg_or_prev + 58, (uint16_t)work);
link_group:
  work = (int16_t)prev_off;
  other = prev_seg;
  dos_set_es(group_seg);
  dos_es_store16(grp + 26, (uint16_t)work);
  dos_es_store16(grp + 28, other);
  /* @casm form=sub-zero */ work = 0;
  dos_es_store16(grp + 24, (uint16_t)work);
  dos_es_store16(grp + 22, (uint16_t)work);
  dos_es_store16(grp + 32, (uint16_t)work);
  dos_es_store16(grp + 30, (uint16_t)work);
  dos_es_store16(grp, (uint16_t)work);
  {
    uint16_t p_off = dlg_or_prev;
    uint16_t p_seg = (uint16_t)((far_uintptr_t)dialog >> 16);
    uint16_t d_off = p_off;
    uint16_t d_seg = p_seg;
    p_off += MENU_DIALOG_POOL_OFFSET;
    saved_dlg = (struct Ovl10Dialog far *)(far_uintptr_t)(((uint32_t)d_seg << 16) | d_off);
    saved_grp = (struct Ovl10Group far *)(far_uintptr_t)(((far_uintptr_t)dos_get_es() << 16) | grp);
    (/* @casm order=rtl stage=after-push */ crt_far_strcpy(
      (saved_grp->label =
        (/* @casm order=rtl form=sub-zero stage=after-push */ ovl10_pool_alloc_wide(
          (/* @casm form=inc */ (crt_far_strlen_and_helpers(label) + 1)),
          0,
          (uint8_t far *)(far_uintptr_t)(((uint32_t)p_seg << 16) | p_off)))),
      label));
  }
  work = (int16_t)ovl10_label_hotkey_words((uint16_t)(far_uintptr_t)label, (uint16_t)((far_uintptr_t)label >> 16));
  ptr = (uint16_t)(far_uintptr_t)saved_grp;
  dos_set_es((uint16_t)((far_uintptr_t)saved_grp >> 16));
  dos_es_store16(ptr + 8, (uint16_t)work);
  dos_es_store16(ptr + 6, 10);
  work = group_left;
  dos_es_store16(ptr + 2, (uint16_t)work);
  {
    /* @casm loc=ax */ uint16_t style_off = (uint16_t)(far_uintptr_t)saved_dlg;
    /* @casm loc=dx */ uint16_t style_seg = (uint16_t)((far_uintptr_t)saved_dlg >> 16);
    style_off += 32;
    work = (int16_t)(/* @casm order=rtl form=far */ ovl10_measure_label_split(style_off, style_seg, label));
  }
  ptr = (uint16_t)(far_uintptr_t)saved_dlg;
  dos_set_es((uint16_t)((far_uintptr_t)saved_dlg >> 16));
  acc_left = dos_es_load16(ptr + 10);
  acc_left <<= 1;
  work += (int16_t)acc_left;
  ptr = (uint16_t)(far_uintptr_t)saved_grp;
  dos_set_es((uint16_t)((far_uintptr_t)saved_grp >> 16));
  dos_es_store16(ptr + 4, (uint16_t)work);
  if (right_align != 0) {
    work = VGA_SCREEN_WIDTH;
    dos_set_es(group_seg);
    work -= (int16_t)dos_es_load16(grp + 4);
    acc_left = dos_get_es();
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    work -= (int16_t)dos_es_load16(dlg_or_prev + 6);
    dos_set_es(acc_left);
    dos_es_store16(grp + 2, (uint16_t)work);
  }
  work = (int16_t)((far_uintptr_t)dialog >> 16);
  dos_set_es(group_seg);
  dos_es_store16(grp + 18, dlg_or_prev);
  dos_es_store16(grp + 20, (uint16_t)work);
  acc_left = id;
  dos_es_store16(grp + 10, acc_left);
  dos_es_store16(grp + 12, 0);
  other = dos_get_es();
  dos_set_es((uint16_t)work);
  /* @casm form=inc */ dos_es_store16(dlg_or_prev + 2, (uint16_t)(dos_es_load16(dlg_or_prev + 2) + 1));
  return (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other << 16) | grp);
}
/* @casm-pad bytes=1 byte=0x90 */

/* Append an item from the dialog pool; empty labels are separators. */
/* @casm-func addr=0x07D6 seg=0x0000 size=357 cc=far-caller save-regs=di,si locals="int16_t label_width, uint16_t unused_04, uint16_t item_segment, uint16_t unused_08[3], uint16_t prev_segment, uint16_t unused_10, struct Ovl10Group far *group" label=ovl_10_thunk_233E */
struct Ovl10Item far *ovl10_append_item(struct Ovl10Dialog far *dialog, uint16_t group_id,
    uint8_t far *label, uint16_t id) {
  int16_t label_width;
  uint16_t unused_04;
  uint16_t item_segment;
  uint16_t unused_08[3];
  uint16_t prev_segment;
  uint16_t unused_10;
  struct Ovl10Group far *group;
  int16_t work;
  uint16_t ptr;
  uint16_t other;
  uint16_t tail;
  uint16_t item;
  /* @casm loc=di */ uint16_t prev;
  /* @casm form=sub-zero */ work = 0;
  {
    int32_t zero = (int32_t)work;
    item = (uint16_t)zero;
    item_segment = (uint16_t)(zero >> 16);
  }
  {
    struct Ovl10Group far *found = (ovl10_find_group_veneer(dialog, group_id));
    work = (int16_t)(uint16_t)(far_uintptr_t)found;
    other = (uint16_t)((far_uintptr_t)found >> 16);
  }
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
  if ((other |= (uint16_t)work) == 0) {
    /* @casm branch=near */ goto done;
  }
  /* @casm form=sub-zero */ work = 0;
  {
    int32_t zero = (int32_t)work;
    tail = (uint16_t)zero;
    prev_segment = (uint16_t)(zero >> 16);
  }
  item = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(item + 30);
  other = dos_es_load16(item + 32);
  ptr = (uint16_t)work;
  item_segment = other;
  if ((other |= (uint16_t)work) != 0) goto walk_items;
  prev = tail;
allocate:
  {
    uint16_t pool_offset = (uint16_t)(far_uintptr_t)dialog;
    uint16_t pool_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    pool_offset += MENU_DIALOG_POOL_OFFSET;
    {
      uint8_t far *fresh = (ovl10_pool_alloc_record(MENU_ITEM_BYTES, 0, pool_offset, pool_segment));
      item = (uint16_t)(far_uintptr_t)fresh;
      other = (uint16_t)((far_uintptr_t)fresh >> 16);
    }
  }
  item_segment = other;
  work = (int16_t)prev_segment;
  if ((work |= (int16_t)prev) == 0) goto first_item;
  work = (int16_t)other;
  dos_set_es(prev_segment);
  dos_es_store16(prev + 14, item);
  dos_es_store16(prev + 16, (uint16_t)work);
  goto link_item;
walk_items:
  dos_set_ds(item_segment);
  do {
    prev = ptr;
    dos_set_es(dos_get_ds());
    ptr = dos_lds_es(ptr + 14);
    work = (int16_t)dos_get_ds();
  } while ((work |= (int16_t)ptr) != 0);
  prev_segment = dos_get_es();
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
  /* @casm branch=short pad=nop */ goto allocate;
first_item:
  work = (int16_t)other;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  dos_es_store16(ptr + 30, item);
  dos_es_store16(ptr + 32, (uint16_t)work);
link_item:
  work = (int16_t)prev_segment;
  dos_set_es(other);
  dos_es_store16(item + 18, prev);
  dos_es_store16(item + 20, (uint16_t)work);
  /* @casm form=sub-zero */ work = 0;
  dos_es_store16(item + 16, (uint16_t)work);
  dos_es_store16(item + 14, (uint16_t)work);
  dos_es_store16(item, (uint16_t)work);
  prev = dos_get_es();
  (/* @casm order=rtl stage=after-push */ crt_far_strcpy(
    (((struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)prev << 16) | item))->label =
      (/* @casm order=rtl form=sub-zero stage=after-push */ ovl10_pool_alloc_wide((/* @casm form=inc */ (crt_far_strlen_and_helpers(label) + 1)), 0, (uint8_t far *)dialog + MENU_DIALOG_POOL_OFFSET))),
    label));
  ptr = (uint16_t)(far_uintptr_t)label;
  dos_set_es((uint16_t)((far_uintptr_t)label >> 16));
  if (dos_es_load8(ptr) == 0) {
    dos_set_es(prev);
    dos_es_store8(item, (uint8_t)(dos_es_load8(item) | MENU_ITEM_DISABLED));
  }
  work = (int16_t)id;
  dos_set_es(prev);
  dos_es_store16(item + 4, (uint16_t)work);
  work = (int16_t)(ovl10_label_hotkey_words(ptr, (uint16_t)((far_uintptr_t)label >> 16)));
  dos_set_es(prev);
  dos_es_store16(item + 2, (uint16_t)work);
  {
    /* @casm loc=ax */ uint16_t style_offset = (uint16_t)(far_uintptr_t)dialog;
    /* @casm loc=dx */ uint16_t style_segment = (uint16_t)((far_uintptr_t)dialog >> 16);
    style_offset += 44;
    work = (int16_t)(/* @casm order=rtl form=far */ ovl10_measure_label_split(style_offset, style_segment, label));
  }
  label_width = work;
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 12);
  work <<= 1;
  work += label_width;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  if (work < (int16_t)dos_es_load16(ptr + 6)) {
    work = (int16_t)dos_es_load16(ptr + 6);
  }
  dos_es_store16(ptr + 6, (uint16_t)work);
  /* @casm form=inc */ dos_es_store16(ptr, (uint16_t)(dos_es_load16(ptr) + 1));
done:
  return (struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)item_segment << 16) | item);
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-stub addr=0x004A seg=0x0000 cc=near-callee reg-args=ax,dx,bx */
extern void ovl10_fill_rect_bytes(int16_t x, int16_t y, int16_t width, int16_t unused0,
    int16_t unused1, uint8_t pattern_color, uint8_t color, int16_t pattern_width, int16_t pattern_x,
    int16_t pattern_y, int16_t height, uint16_t surface_height, uint16_t surface_stride,
    uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x16D0 seg=0x0000 cc=far-caller */
extern int16_t ovl10_render_label_far(uint8_t far *style, uint16_t text_offset,
    uint16_t text_segment, int16_t x, int16_t y, int16_t solid);

/* Paint visible menu groups and optionally present the menu bar. */
/* @casm-func addr=0x093C seg=0x0000 size=296 cc=far-caller save-regs=si locals="int16_t label_x, uint16_t unused_04[2], int16_t bar_height, struct Ovl10Group far *group" label=ovl_10_thunk_0E52 */
void ovl10_draw_menu_bar(struct Ovl10Dialog far *dialog, struct Ovl10Group far *highlight, int16_t update_screen) {
  int16_t label_x;
  uint16_t unused_04[2];
  int16_t bar_height;
  struct Ovl10Group far *group;
  int16_t work;
  uint16_t ptr;
  uint16_t other;
  work = (int16_t)(/* @casm order=rtl */ ovl10_font_height_words(((uint16_t far *)dialog)[20], ((uint16_t far *)dialog)[21]));
  work += dialog->bar_y;
  /* @casm form=inc */ ++work;
  bar_height = work;
  (/* @casm order=rtl */ ovl10_fill_rect_bytes(0, 0, VGA_SCREEN_WIDTH, 0, 0,
      ((uint8_t far *)dialog)[16], ((uint8_t far *)dialog)[14], VGA_SCREEN_WIDTH, 0, 0, work,
      ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
  ptr = (uint16_t)(far_uintptr_t)dialog;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  work = (int16_t)dos_es_load16(ptr + 56);
  other = dos_es_load16(ptr + 58);
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
  if ((other |= (uint16_t)work) != 0) goto next_group;
  /* @casm branch=near */ goto update;
next_group:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  if ((dos_es_load8(ptr + 12) & MENU_GROUP_DISABLED) != 0) {
    /* @casm branch=near */ goto advance;
  }
  work = (int16_t)dos_es_load16(ptr + 2);
  label_x = work;
  work = (int16_t)dos_get_es();
  if (ptr == (uint16_t)(far_uintptr_t)highlight) {
    if ((uint16_t)work == (uint16_t)((far_uintptr_t)highlight >> 16)) {
      {
        int16_t width = dialog->bar_text_inset;
        width <<= 1;
        width += group->label_width;
        (/* @casm order=rtl stage=after-push */ ovl10_fill_rect_bytes(label_x, 0, width, 0, 0,
          ((uint8_t far *)dialog)[28], ((uint8_t far *)dialog)[26], VGA_SCREEN_WIDTH, 0, 0, bar_height,
          ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
      }
    }
  }
  (/* @casm order=rtl form=far */ ovl10_render_label_far(
      (uint8_t far *)dialog + 32,
      ((uint16_t far *)group)[7], ((uint16_t far *)group)[8],
      dialog->bar_text_inset + label_x,
      dialog->bar_y, 0));
advance:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 22);
  other = dos_es_load16(ptr + 24);
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
  if ((other |= (uint16_t)work) == 0) goto update;
  /* @casm branch=near */ goto next_group;
update:
  if (update_screen != 0) {
    ovl10_present_rect(0, 0, 0, bar_height, VGA_SCREEN_WIDTH, 0);
  }
  return;
}


/* Size and position the pull-down panel using visible rows. */
/* @casm-func addr=0x0A64 seg=0x0000 size=278 cc=far-caller save-regs=di,si locals="int16_t bottom_edge, uint16_t unused_04, int16_t visible_items, int16_t right_edge, uint16_t unused_0a[3], uint16_t parent_segment, uint16_t parent_offset" label=ovl_10_thunk_22EA */
void ovl10_measure_group_bounds(struct Ovl10Group far *group, int16_t *out_x, int16_t *out_y,
    int16_t *out_width, int16_t *out_height, int16_t *out_content_x, int16_t *out_content_y) {
  int16_t bottom_edge;
  uint16_t unused_04;
  int16_t visible_items;
  int16_t right_edge;
  uint16_t unused_0a[3];
  uint16_t parent_segment;
  uint16_t parent_offset;
  uint16_t grp_off = (uint16_t)(far_uintptr_t)group;
  int16_t work;
  uint16_t ptr;
  uint16_t saved_es;
  /* @casm loc=cx */ int16_t count;
load_group_es:
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16((uint16_t)(grp_off + 2));
  *out_x = work;
  work = (int16_t)dos_get_es();
  {
    uint16_t p_seg = dos_es_load16((uint16_t)(grp_off + 20));
    ptr = dos_es_load16((uint16_t)(grp_off + 18));
    dos_set_es(p_seg);
  }
  parent_offset = ptr;
  parent_segment = dos_get_es();
  saved_es = (uint16_t)work;
  work = (int16_t)(/* @casm order=rtl */ ovl10_font_height_words(dos_es_load16((uint16_t)(ptr + 40)), dos_es_load16((uint16_t)(ptr + 42))));
  ptr = parent_offset;
  dos_set_es(parent_segment);
  work += (int16_t)dos_es_load16((uint16_t)(ptr + 4));
  work += 3;
  *out_y = work;
  visible_items = 0;
  dos_set_es(saved_es);
  work = (int16_t)dos_es_load16((uint16_t)(grp_off + 30));
  {
    uint16_t it_seg = dos_es_load16((uint16_t)(grp_off + 32));
    right_edge = (int16_t)it_seg;
    if ((it_seg |= (uint16_t)work) == 0) goto after_count;
  }
  ptr = (uint16_t)work;
  count = visible_items;
  dos_set_ds((uint16_t)right_edge);
  do {
    if ((*(uint8_t *)(uintptr_t)ptr & MENU_ITEM_HIDDEN) == 0) {
      /* @casm form=inc */ ++count;
    }
    ptr = dos_lds_ds((uint16_t)(ptr + 14));
    work = (int16_t)dos_get_ds();
  } while ((work |= (int16_t)ptr) != 0);
  visible_items = count;
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
after_count:
  {
    int16_t *x_ptr = out_x;
    int16_t *y_ptr = out_y;
    ptr = (uint16_t)(far_uintptr_t)group;
    dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
    work = (int16_t)dos_es_load16((uint16_t)(ptr + 6));
    /* @casm form=inc */ ++work;
    /* @casm form=inc */ ++work;
    *out_width = work;
    work += *x_ptr;
    /* @casm form=dec */ --work;
    right_edge = work;
    ptr = parent_offset;
    dos_set_es(parent_segment);
    work = (int16_t)ovl10_font_height_words(dos_es_load16((uint16_t)(ptr + 52)), dos_es_load16((uint16_t)(ptr + 54)));
    ptr = parent_offset;
    dos_set_es(parent_segment);
    work += (int16_t)dos_es_load16((uint16_t)(ptr + 8));
    work *= visible_items;
    work += (int16_t)dos_es_load16((uint16_t)(ptr + 8));
    /* @casm form=inc */ ++work;
    /* @casm form=inc */ ++work;
    *out_height = work;
    work += *y_ptr;
    /* @casm form=dec */ --work;
    bottom_edge = work;
    if (right_edge >= 318) {
      work = 317;
      work -= right_edge;
      *x_ptr += work;
    }
    if (bottom_edge >= 198) {
      work = 199;
      work -= bottom_edge;
      *y_ptr += work;
    }
    work = *x_ptr;
    /* @casm form=inc */ ++work;
    *out_content_x = work;
    ptr = parent_offset;
    work = (int16_t)dos_es_load16((uint16_t)(ptr + 8));
    work += *y_ptr;
    /* @casm form=inc */ ++work;
    *out_content_y = work;
    if (*x_ptr >= 0) {
      if (*y_ptr >= 0) goto done;
    }
    (/* @casm order=rtl */ ovl10_report_invalid_bounds(-80, 2, 40, (int32_t)*y_ptr, (int32_t)*x_ptr));
  }
done:
  return;
}

/* Draw the panel border, item highlights, separators and labels. */
/* @casm-func addr=0x0B7A seg=0x0000 size=537 cc=far-caller save-regs=di,si locals="int16_t unused_02[4], int16_t separator_y, int16_t item_y, int16_t inner_width, int16_t item_x, struct Ovl10Item far *item, struct Ovl10Dialog far *dialog, int16_t outer_y, int16_t outer_x, int16_t outer_width, int16_t inner_x, int16_t outer_height, int16_t inner_y" label=ovl_10_thunk_2326 */
void ovl10_draw_group(struct Ovl10Group far *group, struct Ovl10Item far *highlight) {
  int16_t unused_02[4];
  int16_t separator_y;
  int16_t item_y;
  int16_t inner_width;
  int16_t item_x;
  struct Ovl10Item far *item;
  struct Ovl10Dialog far *dialog;
  int16_t outer_y;
  int16_t outer_x;
  int16_t outer_width;
  int16_t inner_x;
  int16_t outer_height;
  int16_t inner_y;
  int16_t work;
  uint16_t ptr;
  uint16_t other;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 18);
  other = dos_es_load16(ptr + 20);
  dialog = (struct Ovl10Dialog far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
  {
    int16_t *p_ox;
    /* @casm loc=di */ int16_t *p_oy;
    /* @casm loc=si */ int16_t *p_ow;
    /* @casm loc=dx */ int16_t *p_oh;
    /* @casm loc=cx */ int16_t *p_ix;
    int16_t *p_iy;
    (/* @casm order=rtl form=far */ ovl10_measure_group_bounds_veneer(
      ptr, dos_get_es(),
      (p_ox = &outer_x), (p_oy = &outer_y), (p_ow = &outer_width),
      (p_oh = &outer_height), (p_ix = &inner_x), (p_iy = &inner_y)));
  }
  {
    int16_t left_edge = outer_x;
    /* @casm loc=bx */ int16_t right_sum = outer_width;
    right_sum += left_edge;
    int16_t right_edge = /* @casm form=lea */ (right_sum + -1);
    int16_t top_edge = outer_y;
    (/* @casm order=rtl stage=after-push */ ovl10_draw_rect_outline(
      left_edge, top_edge, right_edge,
      ((uint8_t far *)dialog)[30],
      (/* @casm form=dec */ ((outer_height + outer_y) - 1)),
      ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
  }
  {
    int16_t x_in = outer_x;
    /* @casm form=inc */ ++x_in;
    inner_x = x_in;
    int16_t y_in = outer_y;
    /* @casm form=inc */ ++y_in;
    inner_y = y_in;
    /* @casm loc=dx */ int16_t w_in = outer_width;
    /* @casm form=dec */ --w_in;
    /* @casm form=dec */ --w_in;
    inner_width = w_in;
    int16_t saved_x;
    int16_t saved_y;
    (/* @casm order=rtl stage=before-push */ ovl10_fill_rect_bytes(
      (saved_x = x_in), (saved_y = y_in), w_in, 0, 0,
      ((uint8_t far *)dialog)[20], ((uint8_t far *)dialog)[18],
      outer_width, outer_y, outer_x,
      (/* @casm form=dec */ ((/* @casm form=dec */ (outer_height - 1)) - 1)),
      ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
    ptr = (uint16_t)(far_uintptr_t)group;
    dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
    work = (int16_t)dos_es_load16(ptr + 30);
    other = dos_es_load16(ptr + 32);
    item = (struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
    ptr = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    saved_x += (int16_t)dos_es_load16(ptr + 12);
    item_x = saved_x;
    saved_y += (int16_t)dos_es_load16(ptr + 8);
    item_y = saved_y;
  }
  if ((other |= (uint16_t)work) != 0) goto loop_body;
  /* @casm branch=near */ goto present;
loop_body:
  ptr = (uint16_t)(far_uintptr_t)item;
  dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
  if ((dos_es_load8(ptr) & MENU_ITEM_HIDDEN) != 0) {
    /* @casm branch=near */ goto next_item;
  }
  other = dos_get_es();
  if ((uint16_t)(far_uintptr_t)highlight == (uint16_t)work) {
    if ((uint16_t)((far_uintptr_t)highlight >> 16) == other) {
      {
        int16_t hl_x = inner_x;
        /* @casm form=inc */ ++hl_x;
        int16_t hl_w = group->panel_width;
        /* @casm form=dec */ --hl_w;
        /* @casm form=dec */ --hl_w;
        int16_t hl_y = item_y;
        /* @casm form=dec */ --hl_y;
        (/* @casm order=rtl stage=after-push */ ovl10_fill_rect_bytes_abx(
          hl_x, hl_w, hl_y, 0, 0,
          ((uint8_t far *)dialog)[24], ((uint8_t far *)dialog)[22],
          outer_width, outer_y, outer_x,
          (/* @casm form=inc */ ((/* @casm form=inc */ ((/* @casm order=rtl */ ovl10_font_height_words(((uint16_t far *)dialog)[26], ((uint16_t far *)dialog)[27])) + 1)) + 1)),
          ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
      }
    }
  }
  {
    uint16_t cur = (uint16_t)(far_uintptr_t)item;
    dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
    uint16_t next_seg = dos_es_load16((uint16_t)(cur + 8));
    cur = dos_es_load16((uint16_t)(cur + 6));
    dos_set_es(next_seg);
    if (dos_es_load8(cur) != 0) goto draw_text;
  }
  work = (int16_t)(/* @casm order=rtl */ ovl10_font_height_words(((uint16_t far *)dialog)[26], ((uint16_t far *)dialog)[27]));
  work >>= 1;
  work += item_y;
  separator_y = work;
  (/* @casm order=rtl stage=before-push */ ovl10_solid_rect(
    inner_x, separator_y, inner_width,
    ((uint8_t far *)dialog)[46], 1,
    ovl10_screen_surface[0], ovl10_screen_surface[1], ovl10_screen_surface[2], ovl10_screen_surface[3]));
  goto advance_y;
draw_text:
  {
    uint16_t style_off = (uint16_t)(far_uintptr_t)dialog;
    uint16_t style_seg = (uint16_t)((far_uintptr_t)dialog >> 16);
    style_off += 44;
    (/* @casm order=rtl form=far */ ovl10_render_label_far(
      (uint8_t far *)(far_uintptr_t)(((uint32_t)style_seg << 16) | style_off),
      ((uint16_t far *)item)[3], ((uint16_t far *)item)[4],
      item_x, item_y, (/* @casm form=imm16 */ ((uint16_t)((uint8_t far *)item)[0] & MENU_ITEM_DISABLED))));
  }
advance_y:
  work = (int16_t)(/* @casm order=rtl */ ovl10_font_height_words(((uint16_t far *)dialog)[26], ((uint16_t far *)dialog)[27]));
  work += dialog->row_gap;
  item_y += work;
next_item:
  ptr = (uint16_t)(far_uintptr_t)item;
  dos_set_es((uint16_t)((far_uintptr_t)item >> 16));
  work = (int16_t)dos_es_load16(ptr + 14);
  other = dos_es_load16(ptr + 16);
  item = (struct Ovl10Item far *)(far_uintptr_t)(((uint32_t)other << 16) | (uint16_t)work);
  if ((other |= (uint16_t)work) == 0) goto present;
  /* @casm branch=near */ goto loop_body;
present:
  {
    int16_t px = outer_x;
    int16_t py = outer_y;
    int16_t px2 = px;
    ovl10_present_rect(px, py, px2, outer_height, outer_width, outer_y);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Run the modal pull-down menu. Shared branch tails preserve the original
 * keyboard/mouse dispatch layout and restore the saved screen region. */
/* @casm-func addr=0x0D94 seg=0x0000 size=1559 cc=far-callee save-regs=si locals="int16_t group_left, uint16_t hit_group_segment, uint16_t hit_group_offset, int16_t item_stride, int16_t running, uint16_t dialog_segment, uint16_t dialog_offset, int16_t content_x, int16_t item_y, int16_t group_changed, int16_t saved_region, int16_t content_y, int16_t alt_before, int16_t left, int16_t top, int16_t mouse_started, int16_t group_right, int16_t mouse_mode, int16_t width, uint16_t selection_segment, uint16_t selection_offset, int16_t height, int16_t hit, int16_t redraw, uint16_t walk_segment, uint16_t walk_offset, int16_t alt_now, int16_t wrapped, int16_t visited, int16_t key" label=ovl_10_thunk_1472 */
void ovl10_run_menu(struct Ovl10Group far *group) {
  int16_t group_left;
  /* @casm init=uninit */ uint16_t hit_group_segment;
  /* @casm init=uninit */ uint16_t hit_group_offset;
  int16_t item_stride;
  int16_t running;
  uint16_t dialog_segment;
  uint16_t dialog_offset;
  int16_t content_x;
  int16_t item_y;
  int16_t group_changed;
  int16_t saved_region;
  int16_t content_y;
  int16_t alt_before;
  int16_t left;
  int16_t top;
  int16_t mouse_started;
  int16_t group_right;
  int16_t mouse_mode;
  int16_t width;
  uint16_t selection_segment;
  uint16_t selection_offset;
  int16_t height;
  int16_t hit;
  int16_t redraw;
  uint16_t walk_segment;
  uint16_t walk_offset;
  int16_t alt_now;
  int16_t wrapped;
  int16_t visited;
  int16_t key;
  int16_t work;
  uint16_t ptr;
  uint16_t other_value;

  mouse_started = 0;
  /* @casm form=sub-zero */ work = 0;
  selection_segment = (uint16_t)work;
  selection_offset = (uint16_t)work;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 18);
  other_value = dos_es_load16(ptr + 20);
  dialog_offset = (uint16_t)work;
  dialog_segment = other_value;
  running = 1;
  ptr = BIOS_DATA_SEGMENT;
  dos_set_es(ptr);
  ptr = BIOS_SHIFT_FLAGS_OFFSET;
  {
    uint8_t shift_byte = dos_es_load8(ptr);
    work = (int16_t)((uint16_t)shift_byte & BIOS_ALT_PRESSED);
  }
  alt_before = work;

/* Start a new pull-down panel, retaining the current selection state. */
open_group:
  group_changed = 0;
  redraw = 1;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 32);
  if ((work |= (int16_t)dos_es_load16(ptr + 30)) == 0) {
    /* @casm branch=near */ goto restore_menu_bar;
  }
  (/* @casm order=rtl form=far */ ovl10_draw_menu_bar_veneer(dialog_offset, dialog_segment, ptr, dos_get_es(), 1));
  {
    /* @casm loc=cx init=uninit */ int16_t *p_width;
    /* @casm loc=dx init=uninit */ int16_t *p_top;
    /* @casm loc=bx init=uninit */ int16_t *p_left;
    (/* @casm order=rtl form=far */ ovl10_measure_group_bounds_veneer(
        (uint16_t)(far_uintptr_t)group, (uint16_t)((far_uintptr_t)group >> 16),
        (p_left = &left), (p_top = &top), (p_width = &width), &height, &content_x, &content_y));
  }
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work = (int16_t)ovl10_font_height_words(dos_es_load16(ptr + 52), dos_es_load16(ptr + 54));
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work += (int16_t)dos_es_load16(ptr + 8);
  item_stride = work;
  work = ovl10_save_screen_region((/* @casm form=lea */ &ovl10_screen_surface[0]), -8, -1, height, width, top, left);
  saved_region = work;
  work = mouse_previous_buttons;
  mouse_mode = work;
  if (/* @casm form=or */ work != 0) goto poll_menu_input;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 30);
  other_value = dos_es_load16(ptr + 32);
  selection_offset = (uint16_t)work;
  selection_segment = other_value;

/* Update mouse and keyboard state until a command or group change. */
poll_menu_input:
  select_music_for_state();
  /* @casm form=sub-zero */ work = 0;
  ovl10_poll_mouse(work);
  if (mouse_any_event == 0) {
    /* @casm branch=near */ goto poll_keyboard;
  }
  hit = 0;
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work = (int16_t)ovl10_font_height_words(dos_es_load16(ptr + 40), dos_es_load16(ptr + 42));
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work += (int16_t)dos_es_load16(ptr + 4);
  /* @casm form=inc */ ++work;
  if (work < mouse_y) goto finish_group_hit_test;
  work = (int16_t)dos_es_load16(ptr + 56);
  other_value = dos_es_load16(ptr + 58);

load_hit_group:
  hit_group_offset = (uint16_t)work;
  hit_group_segment = other_value;

/* Scan enabled top-level groups on mouse movement. */
test_hit_group:
  work = (int16_t)hit_group_segment;
  if ((work |= (int16_t)hit_group_offset) == 0) goto finish_group_hit_test;
  if (hit != 0) goto finish_group_hit_test;
  ptr = hit_group_offset;
  dos_set_es(hit_group_segment);
  work = (int16_t)dos_es_load16(ptr + 2);
  group_left = work;
  work += (int16_t)dos_es_load16(ptr + 4);
  group_right = work;
  if (work < mouse_x) goto advance_hit_group;
  if ((dos_es_load8(ptr + 12) & MENU_GROUP_DISABLED) != 0) goto advance_hit_group;
  work = (int16_t)dos_get_es();
  if ((uint16_t)(far_uintptr_t)group == ptr) {
    if ((uint16_t)((far_uintptr_t)group >> 16) == (uint16_t)work) goto clear_hit_group;
  }
  hit = 1;
  goto test_hit_group;

clear_hit_group:
  /* @casm form=sub-zero */ work = 0;
  hit_group_segment = (uint16_t)work;
  hit_group_offset = (uint16_t)work;
  goto test_hit_group;

advance_hit_group:
  work = (int16_t)dos_es_load16(ptr + 22);
  other_value = dos_es_load16(ptr + 24);
  goto load_hit_group;

finish_group_hit_test:
  if (hit != 0) {
    work = (int16_t)hit_group_offset;
    other_value = hit_group_segment;
    group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other_value << 16) | (uint16_t)work);
    group_changed = 1;
    mouse_started = 0;
    /* @casm branch=near pad=nop */ goto poll_keyboard;
  }
  work = top;
  if (mouse_y >= work) {
    work += height;
    /* @casm form=dec */ --work;
    if (work >= mouse_y) {
      work = left;
      if (mouse_x >= work) {
        work += width;
        /* @casm form=dec */ --work;
        if (work >= mouse_x) goto find_mouse_item;
      }
    }
  }
  redraw = 1;
  /* @casm form=sub-zero */ work = 0;
  selection_segment = (uint16_t)work;
  selection_offset = (uint16_t)work;
  mouse_started = work;
  /* @casm branch=near pad=nop */ goto poll_keyboard;

/* Scan the visible item rows, excluding separators and disabled commands. */
find_mouse_item:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 30);
  other_value = dos_es_load16(ptr + 32);
  walk_offset = (uint16_t)work;
  walk_segment = other_value;
  hit = 0;
  work = content_y;
  item_y = work;
  goto check_mouse_hit;

test_mouse_item:
  work = (int16_t)walk_segment;
  if ((work |= (int16_t)walk_offset) == 0) goto poll_keyboard;
  ptr = walk_offset;
  dos_set_es(walk_segment);
  work = (int16_t)dos_es_load16(ptr);
  {
    /* @casm loc=cx */ int16_t item_flags = work;
    if (((uint8_t)work & MENU_ITEM_HIDDEN) != 0) goto advance_mouse_item;
    work = item_y;
    /* @casm form=dec */ --work;
    if (work > mouse_y) goto advance_mouse_row;
    work = item_stride;
    work += item_y;
    /* @casm form=dec */ --work;
    if (work <= mouse_y) goto advance_mouse_row;
    {
      /* @casm loc=cl */ uint8_t flags_low = (uint8_t)item_flags;
      if ((flags_low & MENU_ITEM_DISABLED) != 0) goto advance_mouse_row;
    }
    {
      uint16_t label_segment = dos_es_load16(ptr + 8);
      uint16_t label_offset = dos_es_load16(ptr + 6);
      dos_set_es(label_segment);
      if (dos_es_load8(label_offset) == 0) goto advance_mouse_row;
    }
  }
  work = (int16_t)ptr;
  other_value = walk_segment;
  selection_offset = (uint16_t)work;
  selection_segment = other_value;
  work = 1;
  hit = work;
  redraw = work;
  mouse_started = 0;

advance_mouse_row:
  work = item_stride;
  item_y += work;

advance_mouse_item:
  dos_set_es(walk_segment);
  work = (int16_t)dos_es_load16(ptr + 14);
  other_value = dos_es_load16(ptr + 16);
  walk_offset = (uint16_t)work;
  walk_segment = other_value;

check_mouse_hit:
  if (hit == 0) goto test_mouse_item;

/* Process a pending key only while this group remains active. */
poll_keyboard:
  work = keyboard_buffer_has_key();
  if (/* @casm form=or */ work == 0) {
    /* @casm branch=near */ goto check_alt_state;
  }
  if (running == 0) {
    /* @casm branch=near */ goto check_alt_state;
  }
  if (group_changed != 0) {
    /* @casm branch=near */ goto check_alt_state;
  }
  work = read_key();
  key = work;
  if (work < 256) {
    ptr = (uint16_t)work;
    if ((ovl10_char_class[ptr] & MENU_CHAR_LOWERCASE) != 0) {
      work -= ASCII_SPACE;
      key = work;
    }
  }
  mouse_started = 0;
  if (work == ASCII_DIGIT_EIGHT) goto begin_previous_item;
  if (work > ASCII_DIGIT_EIGHT) {
    /* @casm branch=near */ goto dispatch_extended_key;
  }
  if (work == ASCII_DIGIT_TWO) {
    /* @casm branch=near */ goto begin_next_item;
  }
  if ((uint16_t)work > ASCII_DIGIT_TWO) {
    /* @casm branch=near */ goto find_item_hotkey;
  }
  {
    uint8_t key_lo = (uint8_t)work;
    if ((key_lo -= KEY_ENTER) == 0) {
      /* @casm branch=near */ goto accept_selection;
    }
    if ((key_lo -= 14) == 0) {
      /* @casm branch=near */ goto cancel_selection;
    }
    /* @casm branch=near pad=nop */ goto find_item_hotkey;
  }

/* Up arrow / numpad 8: wrap backward over eligible items. */
begin_previous_item:
  /* @casm form=sub-zero */ work = 0;
  wrapped = work;
  visited = work;

previous_item:
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) != 0) {
    ptr = selection_offset;
    dos_set_es(selection_segment);
    work = (int16_t)dos_es_load16(ptr + 18);
    other_value = dos_es_load16(ptr + 20);
    selection_offset = (uint16_t)work;
    selection_segment = other_value;
  }
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) != 0) goto test_previous_item;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 30);
  other_value = dos_es_load16(ptr + 32);

walk_to_last_item:
  selection_offset = (uint16_t)work;
  selection_segment = other_value;
  ptr = selection_offset;
  dos_set_es(selection_segment);
  work = (int16_t)dos_es_load16(ptr + 16);
  if ((work |= (int16_t)dos_es_load16(ptr + 14)) != 0) {
    work = (int16_t)dos_es_load16(ptr + 14);
    other_value = dos_es_load16(ptr + 16);
    /* @casm branch=short pad=nop */ goto walk_to_last_item;
  }
  if (visited != 0) {
    wrapped = 1;
  }
  visited = 1;

test_previous_item:
  ptr = selection_offset;
  dos_set_es(selection_segment);
  if ((dos_es_load8(ptr) & MENU_ITEM_UNAVAILABLE) == 0) {
    {
      uint16_t label_segment = dos_es_load16(ptr + 8);
      ptr = dos_es_load16(ptr + 6);
      dos_set_es(label_segment);
    }
    if (dos_es_load8(ptr) != 0) goto request_redraw;
  }
  if (wrapped == 0) goto previous_item;

request_redraw:
  redraw = 1;

/* Track Alt transitions and mouse-style menu activation. */
check_alt_state:
  ptr = BIOS_DATA_SEGMENT;
  dos_set_es(ptr);
  ptr = BIOS_SHIFT_FLAGS_OFFSET;
  {
    uint8_t shift_byte = dos_es_load8(ptr);
    work = (int16_t)((uint16_t)shift_byte & BIOS_ALT_PRESSED);
  }
  alt_now = work;
  if (mouse_started != 0) {
    if (/* @casm form=or */ work == 0) {
      if (alt_before == work) {
        running = work;
      }
      alt_before = 0;
    }
  }
  if (/* @casm form=or */ work == 0) {
    /* @casm branch=near */ goto clear_alt_selection;
  }
  if (redraw != 0) {
    /* @casm branch=near */ goto clear_alt_selection;
  }
  if (group_changed != 0) {
    /* @casm branch=near */ goto clear_alt_selection;
  }
  mouse_started = 1;
  /* @casm branch=near pad=nop */ goto redraw_menu;

/* Down arrow / numpad 2: wrap forward over eligible items. */
begin_next_item:
  /* @casm form=sub-zero */ work = 0;
  wrapped = work;
  visited = work;

next_item:
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) != 0) {
    ptr = selection_offset;
    dos_set_es(selection_segment);
    work = (int16_t)dos_es_load16(ptr + 14);
    other_value = dos_es_load16(ptr + 16);
    selection_offset = (uint16_t)work;
    selection_segment = other_value;
  }
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) == 0) {
    ptr = (uint16_t)(far_uintptr_t)group;
    dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
    work = (int16_t)dos_es_load16(ptr + 30);
    other_value = dos_es_load16(ptr + 32);
    selection_offset = (uint16_t)work;
    selection_segment = other_value;
    if (visited != 0) {
      wrapped = 1;
    }
    visited = 1;
  }
  ptr = selection_offset;
  dos_set_es(selection_segment);
  if ((dos_es_load8(ptr) & MENU_ITEM_UNAVAILABLE) == 0) {
    {
      uint16_t label_segment = dos_es_load16(ptr + 8);
      ptr = dos_es_load16(ptr + 6);
      dos_set_es(label_segment);
    }
    if (dos_es_load8(ptr) != 0) {
      /* @casm branch=near */ goto request_redraw;
    }
  }
  if (wrapped == 0) goto next_item;
  /* @casm branch=near pad=nop */ goto request_redraw;

/* Left arrow: select the preceding enabled group, wrapping at the start. */
previous_group:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 26);
  other_value = dos_es_load16(ptr + 28);
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other_value << 16) | (uint16_t)work);
  if ((other_value |= (uint16_t)work) != 0) goto test_previous_group;
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work = (int16_t)dos_es_load16(ptr + 56);
  other_value = dos_es_load16(ptr + 58);

walk_to_last_group:
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other_value << 16) | (uint16_t)work);
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 24);
  if ((work |= (int16_t)dos_es_load16(ptr + 22)) == 0) goto test_previous_group;
  work = (int16_t)dos_es_load16(ptr + 22);
  other_value = dos_es_load16(ptr + 24);
  /* @casm branch=short pad=nop */ goto walk_to_last_group;

test_previous_group:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  if ((dos_es_load8(ptr + 12) & MENU_GROUP_DISABLED) != 0) goto previous_group;

mark_group_changed:
  group_changed = 1;
  goto check_alt_state;

/* Right arrow: select the following enabled group, wrapping at the end. */
next_group:
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 22);
  other_value = dos_es_load16(ptr + 24);
  group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other_value << 16) | (uint16_t)work);
  if ((other_value |= (uint16_t)work) == 0) {
    ptr = dialog_offset;
    dos_set_es(dialog_segment);
    work = (int16_t)dos_es_load16(ptr + 56);
    other_value = dos_es_load16(ptr + 58);
    group = (struct Ovl10Group far *)(far_uintptr_t)(((uint32_t)other_value << 16) | (uint16_t)work);
  }
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  if ((dos_es_load8(ptr + 12) & MENU_GROUP_DISABLED) != 0) goto next_group;
  goto mark_group_changed;

accept_selection:
  running = 0;
  goto check_alt_state;

cancel_selection:
  running = 0;
  /* @casm form=sub-zero */ work = 0;
  selection_segment = (uint16_t)work;
  selection_offset = (uint16_t)work;
  goto check_alt_state;

test_item_hotkey:
  work = (int16_t)walk_segment;
  if ((work |= (int16_t)walk_offset) == 0) goto finish_hotkey_search;
  work = key;
  ptr = walk_offset;
  dos_set_es(walk_segment);
  if ((int16_t)dos_es_load16(ptr + 2) == work) {
    if ((dos_es_load8(ptr) & MENU_ITEM_UNAVAILABLE) == 0) {
      hit = 1;
      /* @casm branch=short pad=nop */ goto check_hotkey_match;
    }
  }
  work = (int16_t)dos_es_load16(ptr + 14);
  other_value = dos_es_load16(ptr + 16);

load_hotkey_item:
  walk_offset = (uint16_t)work;
  walk_segment = other_value;

check_hotkey_match:
  if (hit == 0) goto test_item_hotkey;

finish_hotkey_search:
  if (hit == 0) {
    /* @casm branch=near */ goto check_alt_state;
  }
  work = (int16_t)walk_offset;
  other_value = walk_segment;
  selection_offset = (uint16_t)work;
  selection_segment = other_value;
  running = 0;
  /* @casm branch=near pad=nop */ goto request_redraw;

dispatch_extended_key:
  if ((work -= KEY_UP) == 0) {
    /* @casm branch=near */ goto begin_previous_item;
  }
  if ((work -= 3) == 0) {
    /* @casm branch=near */ goto previous_group;
  }
  /* @casm form=dec */ --work;
  /* @casm form=dec */ --work;
  if (work == 0) {
    /* @casm branch=near */ goto next_group;
  }
  if ((work -= 3) == 0) {
    /* @casm branch=near */ goto begin_next_item;
  }

/* Search this group for a matching accelerator. */
find_item_hotkey:
  hit = 0;
  ptr = (uint16_t)(far_uintptr_t)group;
  dos_set_es((uint16_t)((far_uintptr_t)group >> 16));
  work = (int16_t)dos_es_load16(ptr + 30);
  other_value = dos_es_load16(ptr + 32);
  /* @casm branch=short pad=nop */ goto load_hotkey_item;

clear_alt_selection:
  mouse_started = 0;

redraw_menu:
  if (redraw != 0) {
    if (group_changed == 0) {
      ovl10_draw_group_words((uint16_t)(far_uintptr_t)group, (uint16_t)((far_uintptr_t)group >> 16), selection_offset, selection_segment);
      redraw = 0;
    }
  }
  if (mouse_click_event == 0) goto wait_for_release;
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) == 0) goto handle_click_without_item;

finish_menu:
  running = 0;

clear_mouse_mode:
  mouse_mode = 0;

wait_for_release:
  /* @casm form=sub-zero */ work = 0;
  ovl10_wait_mouse_release(work, running);
  if (running == 0) goto restore_panel;
  if (group_changed != 0) { goto restore_panel; }

  /* @casm branch=near */ goto poll_menu_input;

/* Restore the saved region before changing groups or leaving the menu. */
restore_panel:
  ovl10_restore_screen_region((/* @casm form=lea */ &ovl10_screen_surface[0]), saved_region, -1, height, width, top, left);
  work = left;
  ovl10_present_rect(work, top, work, height, width, top);
  if (running != 0) {
    /* @casm branch=near */ goto open_group;
  }
  work = (int16_t)selection_segment;
  if ((work |= (int16_t)selection_offset) == 0) goto clear_selection;
  ptr = selection_offset;
  dos_set_es(selection_segment);
  work = (int16_t)dos_es_load16(ptr + 4);
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  dos_es_store16(ptr, (uint16_t)work);
  goto restore_menu_bar;

handle_click_without_item:
  if (mouse_mode == 0) goto finish_menu;
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work = (int16_t)ovl10_font_height_words(dos_es_load16(ptr + 40), dos_es_load16(ptr + 42));
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  work += (int16_t)dos_es_load16(ptr + 4);
  /* @casm form=inc */ ++work;
  if (work >= mouse_y) {
    /* @casm branch=near */ goto clear_mouse_mode;
  }
  /* @casm branch=near pad=nop */ goto finish_menu;

clear_selection:
  ptr = dialog_offset;
  dos_set_es(dialog_segment);
  dos_es_store16(ptr, 0);

/* Clear the active-group highlight and refresh the menu bar. */
restore_menu_bar:
  set_music_driver();
  ovl10_draw_menu_bar_veneer(dialog_offset, dialog_segment, 0, 0, 1);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Find the enabled group under the mouse; optionally open it. */
/* @casm-func addr=0x13AC seg=0x0000 size=158 cc=far-callee reg-args=ax spill-args=activate save-regs=di,si locals="uint16_t grp_seg, uint16_t unused_04, int16_t result" label=ovl_10_thunk_147E */
int16_t ovl10_mouse_select_group(int16_t activate, struct Ovl10Dialog far *dialog) {
  uint16_t grp_seg;
  uint16_t unused_04;
  int16_t result;
  uint16_t dlg = (uint16_t)(far_uintptr_t)dialog;
  /* @casm loc=ax form=sub-zero */ int16_t work = 0;
  struct Ovl10Group *grp;
  /* @casm loc=cx */ uint16_t found;
  /* @casm loc=bx */ int16_t mx;
  result = work;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  dos_es_store16(dlg, (uint16_t)work);
  if (/* @casm form=dir-rm */ mouse_new_press == work) goto done;
  grp = (struct Ovl10Group *)(uintptr_t)dos_get_es();
  work = (int16_t)(ovl10_font_height_words(dos_es_load16((uint16_t)(dlg + 40)), dos_es_load16((uint16_t)(dlg + 42))));
  dos_set_es((uint16_t)(uintptr_t)grp);
  {
    /* @casm loc=si */ int16_t bar_bottom = (int16_t)dos_es_load16((uint16_t)(dlg + 4));
    bar_bottom += work;
    /* @casm form=inc */ ++bar_bottom;
    if (bar_bottom < mouse_y) goto done;
  }
  /* @casm form=sub-zero */ found = 0;
  grp = (struct Ovl10Group *)(uintptr_t)dos_lds_es((uint16_t)(dlg + 56));
  work = (int16_t)dos_get_ds();
  if ((work |= (int16_t)(uint16_t)(uintptr_t)grp) == 0) goto loop_done;
  mx = (int16_t)dos_ss_load16(0x7e8);
next_group:
  if (/* @casm form=or */ found != 0) goto loop_done;
  work = grp->left;
  work += grp->label_width;
  if (work < mx) goto advance;
  if ((((uint8_t *)grp)[12] & MENU_GROUP_DISABLED) != 0) goto advance;
  found = 1;
  /* @casm branch=short pad=nop2 */ goto check_more;
advance:
  grp = (struct Ovl10Group *)(uintptr_t)dos_lds_ds((uint16_t)((uint16_t)(uintptr_t)grp + 22));
check_more:
  work = (int16_t)dos_get_ds();
  if ((work |= (int16_t)(uint16_t)(uintptr_t)grp) != 0) goto next_group;
loop_done:
  if (/* @casm form=or */ found != 0) goto matched;
restore_done:
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
  goto done;
matched:
  result = 1;
  if (activate == 0) goto restore_done;
  grp_seg = dos_get_ds();
  work = MENU_RESIDENT_DATA_SEGMENT;
  dos_set_ds((uint16_t)work);
  ovl10_activate_group_veneer((uint16_t)(uintptr_t)grp, grp_seg);
done:
  return result;
}
/* @casm-stub addr=0x1A1F:0x0380 cc=far-caller reg-args=ax */
extern uint16_t ovl10_translate_scancode(uint16_t scan_code);

/* Match the translated key to an enabled menu group. */
/* @casm-func addr=0x144A seg=0x0000 size=147 cc=far-callee reg-args=ax save-regs=di,si locals="uint16_t ascii_key, uint16_t initial_found, uint16_t initial_result, uint16_t group_segment, uint16_t reserved" label=ovl_10_thunk_1496 */
int16_t ovl10_key_select_group(uint16_t scan_code, struct Ovl10Dialog far *dialog) {
  uint16_t ascii_key;
  uint16_t initial_found;
  uint16_t initial_result;
  uint16_t group_segment;
  uint16_t reserved;
  uint16_t result = scan_code;
  uint16_t offset = (uint16_t)(far_uintptr_t)dialog;
  /* @casm loc=cx */ uint16_t found;
  uint16_t group;
  uint16_t segment;
load_dialog_segment:
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  scan_code = dos_es_load16(offset + 56);
  segment = dos_es_load16(offset + 58);
  group = scan_code;
  group_segment = segment;
  scan_code -= scan_code;
  initial_result = scan_code;
  dos_es_store16(offset, scan_code);
  initial_found = scan_code;
  scan_code = result;
  scan_code = ovl10_translate_scancode(scan_code);
  ascii_key = scan_code;
  if (scan_code == result) goto no_match;
  scan_code = group_segment;
  if ((scan_code |= group) == 0) goto no_match;
  found = initial_found;
  offset = ascii_key;
next_group:
  if (/* @casm form=or */ found != 0) goto finish;
  dos_set_es(group_segment);
  if (dos_es_load16(group + 8) != offset) goto advance;
  if ((dos_es_load8(group + 12) & MENU_GROUP_DISABLED) != 0) goto advance;
  found = 1;
  goto check_group;
no_match:
  found = initial_found;
  /* @casm branch=short pad=nop */ goto finish;
advance:
  scan_code = dos_es_load16(group + 22);
  segment = dos_es_load16(group + 24);
  group = scan_code;
  group_segment = segment;
check_group:
  scan_code = group_segment;
  if ((scan_code |= group) != 0) goto next_group;
finish:
  result = initial_result;
  if (/* @casm form=or */ found != 0) {
    ovl10_activate_group_veneer(group, group_segment);
    result = 1;
  }
  set_music_driver();
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */

/* Find an enabled, visible item with the specified accelerator. */
/* @casm-func addr=0x14DE seg=0x0000 size=198 cc=far-callee reg-args=ax spill-args=key save-regs=di,si locals="uint16_t reserved[2], uint16_t found_slot, uint16_t reserved2[2], uint16_t item_segment, uint16_t selected_item, uint16_t group_segment, uint16_t saved_group, uint16_t initial_result" label=ovl_10_thunk_148A */
uint16_t ovl10_key_select_item(uint16_t key, struct Ovl10Dialog far *dialog) {
  uint16_t reserved[2];
  uint16_t found_slot;
  uint16_t reserved2[2];
  uint16_t item_segment;
  uint16_t selected_item;
  uint16_t group_segment;
  uint16_t saved_group;
  uint16_t initial_result;
  uint16_t item = (uint16_t)(far_uintptr_t)dialog;
  uint16_t value;
  int32_t zero;
  uint16_t found;
  uint16_t segment;
  uint16_t group;
  uint16_t result;
  dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
  /* @casm form=sub-zero */ value = 0;
  zero = (int32_t)(int16_t)value;
  found = (uint16_t)zero;
  item_segment = (uint16_t)(zero >> 16);
  value = dos_es_load16(item + 56);
  segment = dos_es_load16(item + 58);
  group = value;
  group_segment = segment;
  /* @casm form=sub-zero */ result = 0;
  initial_result = result;
  dos_es_store16(item, result);
  found_slot = result;
  selected_item = found;
  if ((segment |= value) == 0) goto finish;
  item = found;
next_group:
  found = found_slot;
  if (/* @casm form=or */ found != 0) goto save_item;
  dos_set_es(group_segment);
  if ((dos_es_load8(group + 12) & MENU_GROUP_DISABLED) != 0) goto advance_group;
  value = dos_es_load16(group + 30);
  segment = dos_es_load16(group + 32);
  item = value;
  item_segment = segment;
  if ((segment |= value) == 0) goto advance_group;
  saved_group = group;
  group = key;
next_item:
  if (/* @casm form=or */ found != 0) goto restore_group;
  dos_set_es(item_segment);
  if (dos_es_load16(item + 2) != group) goto advance_item;
  if ((dos_es_load8(item) & MENU_ITEM_UNAVAILABLE) != 0) goto advance_item;
  found = 1;
  /* @casm branch=short pad=nop */ goto check_item;
advance_item:
  value = dos_es_load16(item + 14);
  segment = dos_es_load16(item + 16);
  item = value;
  item_segment = segment;
check_item:
  value = item_segment;
  if ((value |= item) != 0) goto next_item;
restore_group:
  found_slot = found;
  group = saved_group;
advance_group:
  dos_set_es(group_segment);
  value = dos_es_load16(group + 22);
  segment = dos_es_load16(group + 24);
  group = value;
  group_segment = segment;
  if ((segment |= value) != 0) goto next_group;
save_item:
  selected_item = item;
finish:
  group = initial_result;
  result = selected_item;
  if (found_slot != 0) {
    dos_set_es(item_segment);
    group = dos_es_load16(result + 4);
    item = (uint16_t)(far_uintptr_t)dialog;
    dos_set_es((uint16_t)((far_uintptr_t)dialog >> 16));
    dos_es_store16(item, group);
  }
  return group;
}
/* @casm-stub addr=0x1A1F:0x0372 cc=far-caller reg-args=ax,bx */
extern uint32_t ovl10_load_palette_resource(uint16_t flags, uint8_t *name);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void ovl10_read_palette_pixel(uint16_t x, uint16_t *sample_surface, uint16_t y,
    uint16_t sprite, uint16_t resource_offset, uint16_t resource_segment);

/* Sample the palette resource into menu backgrounds and text colors. */
/* @casm-func addr=0x15A4 seg=0x0000 size=259 cc=far-caller save-regs=di,si locals="uint8_t color_sample @bp-0x01, uint8_t sample_padding @bp-0x02, uint16_t resource_segment, uint16_t unused_06, uint16_t sample_segment, uint16_t sample_offset, uint16_t sample_surface[2]" */
void ovl10_load_menu_palette(void) {
  uint8_t color_sample;
  uint8_t sample_padding;
  uint16_t resource_segment;
  uint16_t unused_06;
  uint16_t sample_segment;
  uint16_t sample_offset;
  uint16_t sample_surface[2];
  uint16_t value = 1;
  uint16_t resource_offset;
  uint16_t active_segment;
  uint16_t segment_result;
  uint8_t *resource_name;
  /* @casm wide=dx:ax */ uint32_t resource;
  sample_surface[1] = value;
  sample_surface[0] = value;
  value = (uint16_t)(uintptr_t)&color_sample;
  sample_offset = value;
  sample_segment = dos_get_ss();
  /* @casm form=lea */ resource_name = &ovl10_palette_resource_name;
  value -= value;
  resource = ovl10_load_palette_resource(value, resource_name);
  resource_offset = (uint16_t)resource;
  segment_result = (uint16_t)(resource >> 16);
  resource_segment = segment_result;
  if ((segment_result |= (uint16_t)resource) == 0) {
    /* @casm branch=near */ goto finish_palette;
  }
  value = resource_segment;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(1, sample_surface, 0, 0, resource_offset, (active_segment = value)));
  value = color_sample;
  ovl10_bar_background = value;
  ovl10_panel_background = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(2, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_bar_pattern_color = value;
  ovl10_panel_pattern_color = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(3, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_group_highlight = value;
  ovl10_item_highlight = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(4, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_group_highlight_pattern = value;
  ovl10_item_highlight_pattern = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(5, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_bar_normal = value;
  ovl10_item_normal = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(6, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_bar_accent = value;
  ovl10_item_accent = value;
  (/* @casm order=rtl form=sub-zero */ ovl10_read_palette_pixel(7, sample_surface, 0, 0, resource_offset, active_segment));
  value = color_sample;
  ovl10_bar_normal = value;
  ovl10_item_solid = value;
  ovl10_free_far_block(resource_offset, active_segment);
finish_palette:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-thunk target=0x181f:0xe52 label=menu_draw_bar_thunk */
/* @casm-thunk target=0x191f:0x472 label=menu_run_group_thunk */
/* @casm-thunk target=0x1a1f:0x2de label=menu_text_style_thunk */
/* @casm-thunk target=0x1a1f:0x2ea label=menu_measure_bounds_thunk */
/* @casm-thunk target=0x1a1f:0x2f6 label=menu_find_group_thunk */
/* @casm-thunk target=0x1a1f:0x302 label=menu_find_item_thunk */
/* @casm-thunk target=0x1a1f:0x30e label=menu_measure_label_thunk */
/* @casm-thunk target=0x1a1f:0x326 label=menu_draw_group_thunk */
/* @casm-thunk target=0x1a1f:0x332 label=menu_render_label_thunk */
/* @casm-thunk target=0x1a1f:0x34a label=menu_label_hotkey_thunk */
/* @casm-pad bytes=6 byte=0x00 */
