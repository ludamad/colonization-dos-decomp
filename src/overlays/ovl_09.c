/* Readable standalone C89 source for ovl_09.c (right-hand status panel rendering).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

struct PanelSurface {
  uint16_t height;
  uint16_t stride;
  uint16_t offset;
  uint16_t segment;
};

struct PanelNativeRecord {
  uint8_t pad_00[2];
  uint8_t kind;
  uint8_t flags;
  uint8_t pad_04[74];
};

struct PanelTribeName {
  uint16_t format;
  uint8_t pad_02[4];
};

struct PanelVillageKind {
  uint16_t format;
  uint8_t pad_02[4];
};

struct PanelColonyDetail {
  uint8_t pad_00[2];
  uint8_t name[24];
  uint8_t owner;
  uint8_t pad_1b[114];
  int8_t special_cargo;
  uint8_t pad_8e[12];
  uint8_t stock_bytes[32];
  uint8_t pad_ba[16];
};

struct PanelProfessionFormat {
  int16_t format;
  uint8_t pad_02[6];
};

struct PanelSpriteMetrics {
  uint8_t pad_00[340];
  uint16_t sprite23_height;
};

enum PanelSpriteOffset {
  PANEL_SPRITE_WIDTH_OFFSET = 0x3E,
  PANEL_SPRITE_23_WIDTH_OFFSET = 0x152,
  PANEL_SPRITE_23_HEIGHT_OFFSET = 0x154
};

/* Resident and overlay veneer declarations. */
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax note="Typed view of sorted_insert_words: scoring words and parallel byte indices." */
extern void sort_status_panel_entries(uint16_t count, int16_t far *scores, uint8_t far *indices);
/* @casm-stub addr=0x181F:0x0182 cc=far-caller */
extern void panel_append_int_words(uint8_t *destination, uint16_t destination_segment, int16_t number);
/* @casm-stub addr=0x181F:0x0A2E cc=far-caller */
extern uint8_t *panel_get_colony_row_ptr(int16_t colony_id);
/* @casm-stub addr=0x191F:0x0996 cc=far-caller */
extern int16_t panel_check_colony_visibility(int16_t colony, int16_t viewer);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void copy_panel_image(uint16_t source_x, uint16_t source_row, uint16_t destination_x, uint16_t height, uint16_t width, uint16_t destination_y);
/* @casm-stub addr=0x181F:0x00D8 cc=far-caller */
extern void panel_append_treasury_words(uint8_t far *text, uint16_t treasury_lo, uint16_t treasury_hi);
/* @casm-stub addr=0x181F:0x01E6 cc=far-caller */
extern void panel_load_font(uint8_t *buffer, uint16_t font_id);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void panel_append_format(uint8_t *buffer, uint16_t format_id);
/* @casm-stub addr=0x181F:0x0132 cc=far-caller */
extern int16_t panel_draw_text(uint8_t far *text, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t panel_draw_colored_text(uint8_t far *text, int16_t x, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void panel_draw_sprite_clipped(int16_t sprite_index, struct PanelSurface *surface, int16_t x_pos, int16_t y_pos, uint16_t dest_off, uint16_t dest_seg);
/* @casm-stub addr=0x0D1D:0x07E4 cc=far-caller */
extern uint8_t *panel_copy_location_name(uint8_t *text, uint8_t *name_ptr);

/* Local tail veneers emitted at 0x177A..0x179D. */
/* @casm-stub addr=0x177A seg=0x0000 cc=far-caller */
extern void panel_footer_veneer(int16_t present);
/* @casm-stub addr=0x177F seg=0x0000 cc=far-caller */
extern void panel_location_veneer(uint8_t *text, int16_t x, int16_t y, int16_t nation, int16_t allow_nation);
/* @casm-stub addr=0x1784 seg=0x0000 cc=far-caller */
extern void panel_cargo_veneer(int16_t unit_index, int16_t x, int16_t y);
/* @casm-stub addr=0x1789 seg=0x0000 cc=far-caller */
extern void panel_background_veneer(void);
/* @casm-stub addr=0x178E seg=0x0000 cc=far-caller */
extern void panel_profession_veneer(uint8_t *text, int16_t unit_index, int16_t include_all);
/* @casm-stub addr=0x1793 seg=0x0000 cc=far-caller */
extern void panel_present_veneer(void);
/* @casm-stub addr=0x1798 seg=0x0000 cc=far-caller */
extern void panel_font_line_veneer(uint16_t font_id, int16_t *x, int16_t *y);
/* @casm-stub addr=0x179D seg=0x0000 cc=far-caller */
extern void panel_label_line_veneer(uint16_t label_index, int16_t *x, int16_t *y);

/* Status panel DS globals and table aliases. */
/* @casm-mem addr=0x2DA8 */
extern struct PanelSurface panel_surface;
/* @casm-mem addr=0x082C */
extern struct PanelSurface *panel_pattern;
/* @casm-mem addr=0x089E */
extern uint8_t far *panel_font;
/* @casm-mem addr=0x083E */
extern uint8_t far *panel_sprite_bytes;
/* @casm-mem addr=0x083E address-space=far */
extern struct PanelSpriteMetrics *panel_sprite_metrics;
/* @casm-mem addr=0x083E */
extern uint16_t panel_sprite_offset;
/* @casm-mem addr=0x0840 */
extern uint16_t panel_sprite_segment;
/* @casm-mem addr=0x1498 */
extern uint8_t panel_fraction_suffix[];
/* @casm-mem addr=0x8542 */
extern struct PanelColonyDetail *panel_current_colony_detail;
/* @casm-mem addr=0x5AD6 */
extern struct PanelNativeRecord PanelNativeRecord[];
/* @casm-mem addr=0x8D14 */
extern struct PanelTribeName PanelTribeName[];
/* @casm-mem addr=0x9634 */
extern struct PanelVillageKind PanelVillageKind[];
/* @casm-mem addr=0x8EA2 */
extern struct PanelProfessionFormat panel_profession_formats[];

/* @casm-mem addr=0x2DB0 */
extern uint16_t panel_label_formats[];
/* @casm-mem addr=0x2E3C */
extern uint16_t alternate_profession_format;
/* @casm-mem addr=0x2DC2 */
extern uint16_t unknown_profession_format;
/* @casm-mem addr=0x929C */
extern uint16_t panel_cursor_mode;
/* @casm-mem addr=0x9E56 */
extern int16_t panel_footer_y;
/* @casm-mem addr=0x2DBE */
extern uint16_t panel_footer_format;
/* @casm-mem addr=0x5D48 */
extern uint8_t panel_colony_name_bytes[];
/* @casm-mem addr=0x2E32 */
extern uint16_t panel_unknown_location_format;
/* @casm-mem addr=0x838C */
extern uint16_t panel_nation_location_formats[];
/* @casm-mem addr=0x5396 */
extern uint16_t panel_view_nation;
/* @casm-mem addr=0x5398 */
extern uint16_t panel_other_nation;
/* @casm-mem addr=0x5390 */
extern int16_t panel_unit_selection_mode;
/* @casm-mem addr=0x5392 */
extern int16_t panel_selected_unit;
/* @casm-mem addr=0x53A2 */
extern uint16_t panel_reveal_mode;
/* @casm-mem addr=0x53A4 */
extern int16_t panel_aux_mode;
/* @casm-mem addr=0x5383 */
extern uint8_t panel_debug_flags;
/* @casm-mem addr=0x538A */
extern int16_t panel_year;
/* @casm-mem addr=0x538C */
extern uint16_t panel_season;
/* @casm-mem addr=0x8540 */
extern int16_t panel_tile_x;
/* @casm-mem addr=0x853E */
extern int16_t panel_tile_y;
/* @casm-mem addr=0x9800 */
extern uint16_t panel_season_formats[];
/* @casm-mem addr=0x97F0 */
extern uint16_t panel_nation_formats[];
/* @casm-mem addr=0x9804 */
extern uint16_t panel_order_formats[];
/* @casm-mem addr=0x93A0 */
extern uint16_t panel_gold_format;
/* @casm-mem addr=0x93B0 */
extern uint16_t panel_header_suffix;
/* @casm-mem addr=0x96F4 */
extern uint16_t panel_strength_format;
/* @casm-mem addr=0x96F6 */
extern uint16_t panel_location_format;
/* @casm-mem addr=0x96F8 */
extern uint16_t panel_cargo_format;
/* @casm-mem addr=0x96FA */
extern uint16_t panel_stock_format;
/* @casm-mem addr=0x97DC */
extern uint16_t panel_tools_format;
/* @casm-mem addr=0x0836 */
extern uint8_t panel_dim_color;
/* @casm-mem addr=0x2DDC */
extern uint16_t panel_unclaimed_format;
/* @casm-mem addr=0x2DDE */
extern uint16_t panel_native_land_format;
/* @casm-mem addr=0x2DF8 */
extern uint16_t panel_tile_flag_a_format;
/* @casm-mem addr=0x2E60 */
extern uint16_t panel_tile_flag_b_format;
/* @casm-mem addr=0x930C */
extern uint16_t panel_resource_formats[];
/* @casm-mem addr=0x2DD8 */
extern uint16_t panel_rumor_format;
/* @casm-mem addr=0x2E42 */
extern uint16_t panel_colony_special_format;
/* @casm-mem addr=0x2DF0 */
extern uint16_t panel_native_relation_format;
/* @casm-mem addr=0x2E08 */
extern uint16_t panel_native_other_format;
/* @casm-mem addr=0x2E8C */
extern uint16_t panel_overflow_format;
/* @casm-mem addr=0x0894 */
extern uint8_t panel_show_native_stats;
/* @casm-mem addr=0x53C6 */
extern uint16_t panel_show_footer;
/* @casm-mem addr=0x8D50 */
extern uint16_t panel_current_native;

/* Scaled byte-offset views for cached record-stride addressing. */
/* @casm-mem addr=0x3146 */
extern uint8_t panel_unit_type_bytes[];
/* @casm-mem addr=0x3147 */
extern uint8_t panel_unit_owner_bytes[];
/* @casm-mem addr=0x314C */
extern uint8_t panel_unit_order_bytes[];
/* @casm-mem addr=0x314D */
extern uint8_t panel_unit_goto_x_bytes[];
/* @casm-mem addr=0x314E */
extern uint8_t panel_unit_goto_y_bytes[];
/* @casm-mem addr=0x3150 */
extern uint8_t panel_unit_holds_bytes[];
/* @casm-mem addr=0x315B */
extern uint8_t panel_unit_profession_bytes[];
/* @casm-mem addr=0x3159 */
extern uint8_t panel_unit_cargo4_bytes[];
/* @casm-mem addr=0x5230 */
extern uint8_t panel_unit_display_name_bytes[];
/* @casm-mem addr=0x5237 */
extern uint8_t panel_unit_cargo_cap_bytes[];
/* @casm-mem addr=0x54EE */
extern uint8_t panel_village_tribe_bytes[];
/* @casm-mem addr=0x54EF */
extern uint8_t panel_village_state_bytes[];
/* @casm-mem addr=0x54F1 */
extern uint8_t panel_village_mission_bytes[];
/* @casm-mem addr=0x84BC */
extern uint8_t panel_cargo_weights[];
/* @casm-mem addr=0x8809 */
extern int8_t panel_nation_header_bytes[];
/* @casm-mem addr=0x8832 */
extern uint8_t panel_nation_treasury_lo_bytes[];
/* @casm-mem addr=0x8834 */
extern uint8_t panel_nation_treasury_hi_bytes[];
/* @casm-mem addr=0x8CFC */
extern uint8_t panel_native_name_bytes[];

/* @casm-func addr=0x0000 seg=0x0000 size=133 cc=far-caller no-prologue label=ovl_09_thunk_2296 pad-after=1 */
void status_panel_background(void) {
  /* @casm frame=none */
  if (panel_pattern != 0) goto patterned;
  fill_rect_solid(241, 50, 79, 34, 150, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  /* @casm branch=short */ goto outline;
patterned:
  (/* @casm order=rtl */ blit_tiled_region(panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment,
      panel_pattern->height, panel_pattern->stride, panel_pattern->offset, panel_pattern->segment,
      241, 50, 79, 150, 0, 0));
outline:
  draw_rect_outline(240, 49, 320, 0, 200, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  return;
}

/* @casm-func addr=0x0086 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_09_thunk_22AE pad-after=1 */
void status_panel_present(void) {
  /* Original far CALL 181F:00E2; RELOC +0x0098. */
  copy_panel_image(241, 50, 241, 150, 79, 50);
}

/* @casm-func addr=0x009C seg=0x0000 size=89 cc=far-caller save-regs=si locals="uint8_t text[80]" label=ovl_09_thunk_22BA pad-after=1 */
void status_panel_font_line(uint16_t font_id, int16_t *x, int16_t *y) {
  /* @casm frame=enter ret=leave */
  uint8_t text[80];
  text[0] = 0;
  ovl_dispatch_5E(text);
  panel_load_font(text, font_id);
  ovl_dispatch_60(text);
  {
    uint8_t far *text_far = text;
    /* @casm loc=si */ int16_t *x_cursor = x;
    int16_t x_val = *x_cursor;
    /* @casm loc=bx */ int16_t *y_cursor = y;
    int16_t y_val = *y_cursor;
    (/* @casm order=rtl */ panel_draw_text(text_far, x_val, y_val));
  }
  {
    /* @casm loc=ax */ int16_t line_height = (uint8_t)/* @casm seg=es */ panel_font[0];
    /* @casm form=inc */ ++line_height;
    *y += line_height;
  }
  return;
}

/* @casm-func addr=0x00F6 seg=0x0000 size=95 cc=far-caller save-regs=si locals="uint8_t text[80]" label=ovl_09_thunk_22C6 pad-after=1 */
void status_panel_label_line(uint16_t label_index, int16_t *x, int16_t *y) {
  /* @casm frame=enter ret=leave */
  uint8_t text[80];
  text[0] = 0;
  ovl_dispatch_5E(text);
  (/* @casm order=rtl */ panel_append_format(text, panel_label_formats[label_index]));
  ovl_dispatch_60(text);
  {
    uint8_t far *text_far = text;
    /* @casm loc=si */ int16_t *x_cursor = x;
    int16_t x_val = *x_cursor;
    /* @casm loc=bx */ int16_t *y_cursor = y;
    int16_t y_val = *y_cursor;
    (/* @casm order=rtl */ panel_draw_text(text_far, x_val, y_val));
  }
  {
    /* @casm loc=ax */ int16_t line_height = (uint8_t)/* @casm seg=es */ panel_font[0];
    /* @casm form=inc */ ++line_height;
    *y += line_height;
  }
  return;
}

/* @casm-func addr=0x0156 seg=0x0000 size=83 cc=far-caller locals="int16_t slot_02" label=ovl_09_thunk_0E46 pad-after=1 */
void status_panel_footer(int16_t present) {
  /* @casm frame=enter ret=leave */
  int16_t slot_02;
  /* @casm loc=ax */ int16_t footer_color = (-(int16_t)(panel_cursor_mode >= 1U)) & 15;
  (/* @casm order=rtl */ panel_draw_colored_text(
      find_nth_string_in_buf(panel_footer_format),
      242,
      panel_footer_y,
      footer_color));
  if (present == 0) goto done;
  {
    /* @casm loc=ax */ uint16_t src_x = 241;
    /* @casm loc=dx */ uint16_t src_y = panel_footer_y;
    (/* @casm order=rtl */ copy_panel_image(src_x, src_y, src_x, (uint8_t)/* @casm seg=es */ panel_font[0], 79, panel_footer_y));
  }
done:
  return;
}

/* @casm-func addr=0x01AA seg=0x0000 size=293 cc=far-caller save-regs=si locals="uint8_t cargo_slots[6], int16_t amount, int16_t weight, int16_t slot_0c, int16_t cargo_index, int16_t sprite_base, int16_t cargo, int16_t cargo_weights[6], int16_t count" label=ovl_09_thunk_228A pad-after=1 */
void status_panel_draw_cargo(int16_t unit_index, int16_t x, int16_t y) {
  /* @casm frame=enter ret=leave */
  uint8_t cargo_slots[6];
  int16_t amount;
  int16_t weight;
  int16_t slot_0c;
  int16_t cargo_index;
  int16_t sprite_base;
  int16_t cargo;
  int16_t cargo_weights[6];
  int16_t count;
  /* @casm loc=si */ int16_t saved_record_offset;
  /* @casm loc=ax */ int16_t accumulator;
  /* @casm loc=bx */ int16_t cargo_type;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t holds = Unit[unit_index].holds_occupied;
    count = holds;
  }
  cargo_index = 0;
  /* @casm branch=short pad=nop */ goto check_collect;
collect_loop:
  /* @casm form=dir-r */ saved_record_offset = accumulator;
  {
    /* @casm loc=al */ uint8_t slot_byte = (uint8_t)accumulator;
    cargo_slots[saved_record_offset] = slot_byte;
  }
  cargo = get_sorted_pos(unit_index, saved_record_offset);
  amount = get_nibble(unit_index, saved_record_offset);
  accumulator = (uint16_t)(uint8_t)Unit[unit_index].owner & 15;
  /* @casm form=dir-r */ saved_record_offset = accumulator;
  saved_record_offset <<= 4;
  cargo_type = cargo;
  {
    /* @casm loc=ax */ int16_t cargo_weight = panel_cargo_weights[(uint16_t)cargo_type + (uint16_t)saved_record_offset];
    cargo_weight <<= 4;
    weight = cargo_weight;
  }
  if (cargo_type != 15) goto check_cargo_14;
  weight = 0;
check_cargo_14:
  if (cargo_type != 14) goto check_cargo_8;
  weight = 0;
check_cargo_8:
  if (cargo_type != 8) goto store_weight;
  weight = 1;
store_weight:
  {
    /* @casm loc=ax */ int16_t prod = (int16_t)((int32_t)weight * amount);
    cargo_weights[cargo_index] = prod;
  }
  /* @casm form=inc */ ++cargo_index;
check_collect:
  accumulator = cargo_index;
  if (count > accumulator) goto collect_loop;
  sort_status_panel_entries(count, cargo_weights, cargo_slots);
  cargo_index = 0;
  /* @casm branch=short */ goto check_draw;
set_base_39:
  accumulator = 39;
draw_sprite:
  sprite_base = accumulator;
draw_sprite_call:
  {
    /* @casm loc=ax */ int16_t sprite_id = accumulator + cargo;
    /* @casm loc=si */ int16_t si_reg = sprite_id;
    (/* @casm order=rtl form=lea */ panel_draw_sprite_clipped(sprite_id, &panel_surface, x, y, panel_sprite_offset, panel_sprite_segment));
    accumulator = si_reg;
    si_reg <<= 1;
    /* @casm form=dir-r */ si_reg += accumulator;
    si_reg <<= 2;
    accumulator = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)si_reg + PANEL_SPRITE_WIDTH_OFFSET);
    /* @casm form=inc */ ++accumulator;
    x += accumulator;
    /* @casm form=inc */ ++cargo_index;
  }
check_draw:
  accumulator = cargo_index;
  if (count <= accumulator) goto done;
  /* @casm form=dir-r */ saved_record_offset = accumulator;
  /* @casm form=sub-zero */ accumulator = cargo_slots[saved_record_offset];
  cargo = get_sorted_pos(unit_index, slot_0c = accumulator);
  accumulator = get_nibble(unit_index, slot_0c);
  amount = accumulator;
  if (/* @casm form=imm16 */ accumulator < 100) goto set_base_39;
  accumulator = 23;
  /* @casm branch=short */ goto draw_sprite;
done:
  return;
}

/* @casm-func addr=0x02D0 seg=0x0000 size=182 cc=far-caller label=ovl_09_thunk_1F82 */
void status_panel_format_location(uint8_t *text, int16_t x, int16_t y, int16_t nation, int16_t allow_nation) {
  /* @casm frame=bp */
  /* @casm loc=ax */ int16_t in_bounds = /* @casm form=reset-sp */ check_bounds_2d(x, y);
  if (/* @casm form=or */ in_bounds != 0) goto loc_030E;
  if (nation < in_bounds) goto loc_0308;
  {
    /* @casm loc=al */ uint8_t nation_delta = (uint8_t)nation;
    nation_delta -= (uint8_t)x;
    if (nation_delta != 20) goto loc_0308;
  }
loc_02F3:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_nation_location_formats[nation]));
done_reset:
  return;
loc_0308:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_unknown_location_format));
  goto done_reset;
loc_030E:
  {
    /* @casm loc=ax */ int16_t terrain = /* @casm form=reset-sp */ get_terrain_type_ex(x, y);
    if (/* @casm form=imm16 */ terrain != 26) goto loc_0326;
    if (allow_nation != 0) goto loc_02F3;
  }
loc_0326:
  {
    /* @casm loc=ax */ int16_t colony_index = /* @casm form=reset-sp */ find_colony_at_coords_validated(x, y);
    current_colony_flag_id = colony_index;
    if (/* @casm form=or */ colony_index < 0) goto loc_034C;
    /* @casm form=imul */ colony_index *= 202;
    panel_copy_location_name(text, panel_colony_name_bytes + (uint16_t)colony_index);
    goto done_reset;
  }
loc_034C:
  (/* @casm form=reset-sp */ ovl_dispatch_5E(text));
  (/* @casm form=reset-sp order=rtl */ panel_append_int_words(text, dos_get_ds(), x));
  (/* @casm form=reset-sp */ ovl_dispatch_52(text));
  (/* @casm form=reset-sp order=rtl */ panel_append_int_words(text, dos_get_ds(), y));
  (/* @casm form=reset-sp */ ovl_dispatch_60(text));
  return;
}
/* @casm-func addr=0x0386 seg=0x0000 size=157 cc=far-caller locals="int16_t profession, int16_t unit_type, int16_t format" label=ovl_09_thunk_22A2 pad-after=1 */
void status_panel_append_profession(uint8_t *text, int16_t unit_index, int16_t include_all) {
  /* @casm frame=enter ret=leave */
  int16_t profession;
  int16_t unit_type;
  int16_t format;
  /* @casm loc=cx */ int16_t unit_kind;
  /* @casm loc=bx form=imul */ int16_t offset = unit_index * 28;
  /* @casm loc=ax */ int16_t profession_value = (int8_t)panel_unit_profession_bytes[offset];
  profession = profession_value;
  /* @casm form=sub-zero */ unit_kind = panel_unit_type_bytes[offset];
  unit_type = unit_kind;
  /* @casm form=imm16 */ if (profession_value != 28) goto select_format;
  profession = 19;
select_format:
  format = panel_profession_formats[profession].format;
  if (/* @casm form=or */ unit_kind == 0) goto check_unit_type;
  if (include_all != 0) goto check_unit_type;
  if (/* @casm form=or */ unit_type_check_c(profession) != 0) goto check_unit_type;
  format = -1;
check_unit_type:
  if (unit_type == 1) goto check_special_profession;
  if (unit_type != 4) goto check_type_five;
check_special_profession:
  if (profession != 21) goto check_type_five;
  format = alternate_profession_format;
check_type_five:
  if (unit_type != 5) goto check_type_three;
  if (profession != 22) goto check_type_three;
  format = unknown_profession_format;
check_type_three:
  if (unit_type != 3) goto append_format;
  if (profession != 24) goto append_format;
  format = unknown_profession_format;
append_format:
  if (format < 0) goto done;
  (/* @casm form=reset-sp */ panel_append_format(text, format));
done:
  return;
}

/* @casm-func addr=0x0424 seg=0x0000 size=4950 cc=far-caller save-regs=di,si locals="int16_t slot_02, int16_t slot_04, int16_t line_height, uint8_t text[80], uint8_t sorted_slots[16], int16_t unit_chain, int16_t slot_6a, int16_t slot_6c, int16_t text_x, int16_t slot_70, int16_t text_y, int16_t slot_74, int16_t slot_76, int16_t slot_78, int16_t slot_7a, int16_t slot_7c, int16_t slot_7e, int16_t slot_80, int16_t slot_82, int16_t slot_84, int16_t slot_86, int16_t sort_scores[16], int16_t slot_a8, int16_t slot_aa, int16_t slot_ac, int16_t slot_ae, int16_t visible, int16_t slot_b2, int16_t slot_b4, uint8_t slot_b6[2], int16_t slot_b8, int16_t slot_ba, int16_t slot_bc, int16_t slot_be, int16_t slot_c0" label=ovl_09_thunk_055E */
void status_panel_render(int16_t present, int16_t alternate_nation) {
  /* @casm frame=enter ret=leave */
  int16_t slot_02;
  int16_t slot_04;
  int16_t line_height;
  uint8_t text[80];
  uint8_t sorted_slots[16];
  int16_t unit_chain;
  int16_t slot_6a;
  int16_t slot_6c;
  int16_t text_x;
  int16_t slot_70;
  int16_t text_y;
  int16_t slot_74;
  int16_t slot_76;
  int16_t slot_78;
  int16_t slot_7a;
  int16_t slot_7c;
  int16_t slot_7e;
  int16_t slot_80;
  int16_t slot_82;
  int16_t slot_84;
  int16_t slot_86;
  int16_t sort_scores[16];
  int16_t slot_a8;
  int16_t slot_aa;
  int16_t slot_ac;
  int16_t slot_ae;
  int16_t visible;
  int16_t slot_b2;
  int16_t slot_b4;
  uint8_t slot_b6[2];
  int16_t slot_b8;
  int16_t slot_ba;
  int16_t slot_bc;
  int16_t slot_be;
  int16_t slot_c0;
  /* @casm loc=si */ int16_t saved_record_offset;
  /* @casm loc=ax */ int16_t ax_value;
  /* @casm loc=bx */ int16_t bx_value;
  /* @casm loc=cx */ int16_t cx_value;
  /* @casm loc=cl */ uint8_t viewer;
  /* @casm loc=dx */ int16_t dx_value;
  /* @casm loc=di */ uint8_t *cached_order_ptr;
  {
    panel_background_veneer();
  }
  {
    ax_value = find_or_report_unit_at_tile(panel_tile_x, panel_tile_y);
    unit_chain = ax_value;
    (/* @casm order=rtl */ evacuate_units_from_tile(ax_value, 0));
  }
  {
    unit_chain = find_unit_chain_tail_a(unit_chain);
    if ((int16_t)panel_view_nation >= 4) goto loc_0480;
    /* @casm loc=al */ uint8_t flags = screen_read_d(panel_tile_x, panel_tile_y);
    ax_value = flags;
  }
  {
    viewer = (uint8_t)panel_view_nation;
  }
  {
    dx_value = 16;
  }
  {
    dx_value <<= viewer;
    if (((dx_value & ax_value)) != 0) goto loc_0480;
  }
  {
    if (panel_reveal_mode == 0) goto loc_0488;
  }

loc_0480:
  {
    visible = 1;
    /* @casm branch=short */ goto loc_048E;
  }

loc_0488:
  {
    visible = 0;
  }

loc_048E:
  {
    text_y = 51;
    text_x = 242;
    {
      /* @casm loc=ax */ int16_t loaded_value = (uint8_t)/* @casm seg=es */ panel_font[0];
      /* @casm form=inc */ ++loaded_value;
      line_height = loaded_value;
    }
  }
  {
    text[0] = 0;
    {
      /* @casm loc=bx */ uint16_t season = panel_season;
      (/* @casm order=rtl */ panel_append_format(text, panel_season_formats[season]));
    }
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ append_int_to_buf(text, panel_year));
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
    {
      text[0] = 0;
      (/* @casm order=rtl */ panel_append_format(text, panel_gold_format));
      /* @casm loc=ax */ int16_t nation = alternate_nation != 0 ? panel_other_nation : panel_view_nation;
      /* @casm loc=bx form=imul */ int16_t nation_off = nation * 316;
      (/* @casm order=rtl */ panel_append_treasury_words(
          text,
          *(uint16_t *)(panel_nation_treasury_lo_bytes + nation_off),
          *(uint16_t *)(panel_nation_treasury_hi_bytes + nation_off)));
    }
    ovl_dispatch_50(text);
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_header_suffix));
    ovl_dispatch_50(text);
    {
      /* @casm loc=ax */ int16_t nation2;
      if (alternate_nation == 0) goto loc_0570;
      nation2 = panel_other_nation;
      /* @casm branch=short pad=nop */ goto loc_0573;

loc_0570:
      nation2 = panel_view_nation;

loc_0573:
      /* @casm loc=bx form=imul */ int16_t nation_off2 = nation2 * 316;
      (/* @casm order=rtl */ append_int_to_buf(text, panel_nation_header_bytes[nation_off2]));
    }
    ovl_dispatch_5C(text);
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
    if (alternate_nation == 0) goto loc_05B8;
    /* @casm branch=near */ goto loc_1740;
  }

loc_05B8:
  {
    ax_value >>= 1;
    text_y += ax_value;
  }
  {
    /* @casm loc=ax */ int16_t selection = ((uint16_t)panel_unit_selection_mode < 1U);
    slot_02 = selection;
  }
  {
    /* @casm loc=al */ uint8_t owner = Unit[panel_selected_unit].owner;
    owner &= 15;
    if (owner == (uint8_t)panel_view_nation) goto loc_05E6;
    if (panel_reveal_mode != 0) goto loc_05E6;
    slot_02 = 0;
  }

loc_05E6:
  {
    if (slot_02 != 0) goto loc_05EF;
    /* @casm branch=near */ goto loc_0A5C;
  }

loc_05EF:
  {
    /* @casm loc=ax */ int16_t sprite_y = text_y;
    text_y += 2;
    slot_bc = sprite_y;
    slot_ae = panel_selected_unit;
    /* @casm loc=dx form=sub-zero */ int16_t flags = 0;
    (/* @casm order=rtl */ render_unit_tile(text_x, flags, slot_ae, 100, 16, sprite_y));
  }
  {
    /* @casm loc=ax */ int16_t computed = text_x;
    computed += 18;
    slot_86 = computed;
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_strength_format));
    ovl_dispatch_50(text);
    ax_value = get_unit_combat_strength(slot_ae);
  }
  {
    /* @casm form=sub-zero */ ax_value = (uint8_t)ax_value;
  }
  {
    cx_value = (uint8_t)Unit[slot_ae].moves_spent;
  }
  {
    ax_value -= cx_value;
    slot_b2 = ax_value;
  }
  {
    if (/* @casm form=or */ ax_value >= 0) goto loc_065F;
    /* @casm form=sub-zero */ ax_value = 0;
  }

loc_065F:
  {
    slot_b2 = ax_value;
  }
  /* @casm loc=cx */ int16_t divisor = 3;
  slot_82 = ax_value % divisor;
  ax_value = slot_b2 / divisor;
  slot_b2 = ax_value;
  if (/* @casm form=or */ ax_value != 0) goto loc_0682;
  if (slot_82 != ax_value) goto loc_06A3;

loc_0682:
  (/* @casm order=rtl */ append_int_to_buf(text, ax_value));
  {
    if (slot_82 == 0) goto loc_06A3;
    ovl_dispatch_50(text);
  }

loc_06A3:
  {
    if (slot_82 == 0) goto loc_06CA;
    (/* @casm order=rtl */ append_int_to_buf(text, slot_82));
    crt_strcat(text, panel_fraction_suffix);
  }

loc_06CA:
  {
    (/* @casm order=rtl */ panel_draw_text(text, slot_86, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_location_format));
    ovl_dispatch_50(text);
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ append_int_to_buf(text, panel_tile_x));
    ovl_dispatch_52(text);
    (/* @casm order=rtl */ append_int_to_buf(text, panel_tile_y));
    ovl_dispatch_60(text);
    if ((panel_debug_flags & 32) == 0) goto loc_078B;
    if (panel_reveal_mode != 0) goto loc_075F;
    if (panel_aux_mode == 0) goto loc_078B;
  }

loc_075F:
  {
    ovl_dispatch_50(text);
    /* @casm loc=ax form=sub-zero */ uint16_t nibble = (uint8_t)screen_read_c_nibble(panel_tile_x, panel_tile_y);
    (/* @casm order=rtl */ append_int_to_buf(text, nibble));
  }

loc_078B:
  {
    (/* @casm order=rtl */ panel_draw_text(text, slot_86, text_y));
    {
      /* @casm loc=ax */ int16_t computed = slot_bc;
      computed += 18;
      text_y = computed;
    }
    text[0] = 0;
    if (panel_reveal_mode == 0) goto loc_07D8;
    if ((panel_debug_flags & 32) == 0) goto loc_07D8;
    (/* @casm order=rtl */ append_int_to_buf(text, slot_ae));
    ovl_dispatch_50(text);
  }

loc_07D8:
  {
    /* @casm form=imul */ bx_value = slot_ae * 28;
  }
  {
    ax_value = bx_value;
  }
  bx_value = /* @casm form=imm8 */ ((uint16_t)panel_unit_owner_bytes[bx_value] & 15);
  bx_value <<= 1;
  {
    /* @casm loc=cx */ uint8_t *buffer;
    saved_record_offset = ax_value;
    (/* @casm order=rtl */ panel_append_format((buffer = text), *(uint16_t *)((uint8_t *)panel_nation_formats + bx_value)));
  }
  {
    ovl_dispatch_50(text);
    /* @casm loc=bl */ uint8_t unit_type = panel_unit_type_bytes[saved_record_offset];
    /* @casm loc=bx form=sub-zero */ int16_t display_offset = unit_type;
    /* @casm form=shift-add */ display_offset *= 14;
    (/* @casm order=rtl */ panel_append_format(text, *(uint16_t *)(panel_unit_display_name_bytes + display_offset)));
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
    if (/* @casm form=or */ get_colony_owner_status(slot_ae) < 0) goto loc_0885;
    text[0] = 0;
    panel_profession_veneer(text, slot_ae, 1);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_0885:
  /* @casm form=imul */ bx_value = slot_ae * 28;
  if (panel_unit_type_bytes[bx_value] != 2) goto loc_08FE;
  text[0] = 0;
  saved_record_offset = bx_value;
  (/* @casm order=rtl */ ovl_dispatch_5E(text));
  {
    (/* @casm order=rtl */ append_int_to_buf(text, (uint8_t)panel_unit_cargo4_bytes[saved_record_offset]));
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_tools_format));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_08FE:
  /* @casm form=imul */ bx_value = slot_ae * 28;
  if (panel_unit_type_bytes[bx_value] != 10) goto loc_097E;
  text[0] = 0;
  saved_record_offset = bx_value;
  (/* @casm order=rtl */ ovl_dispatch_5E(text));
  {
    (/* @casm order=rtl */ panel_append_format(text, panel_gold_format));
    ovl_dispatch_50(text);
    /* @casm form=sub-zero */ ax_value = panel_unit_profession_bytes[saved_record_offset];
    slot_b8 = ax_value;
    /* @casm form=imul */ ax_value *= 100;
    (/* @casm order=rtl */ append_int_to_buf(text, ax_value));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_097E:
  {
    text[0] = 0;
    /* @casm form=imul */ bx_value = slot_ae * 28;
  }
  {
    /* Unit order byte (DS:314C), followed by goto_x and goto_y. */
    /* @casm loc=ax form=lea */ uint8_t *order_ptr = panel_unit_order_bytes + bx_value;
    /* @casm loc=si */ uint8_t *order_si = order_ptr;
    cx_value = bx_value;
    /* @casm loc=bl */ uint8_t order_byte = *order_si;
    /* @casm form=sub-zero */ bx_value = order_byte;
    bx_value <<= 1;
    /* @casm loc=dx */ uint8_t *buffer;
    cached_order_ptr = order_ptr;
    saved_record_offset = cx_value;
    (/* @casm order=rtl */ panel_append_format((buffer = text), *(uint16_t *)((uint8_t *)panel_order_formats + bx_value)));
  }
  {
    ovl_dispatch_50(text);
  }
  {
    if (*cached_order_ptr != 3) goto loc_09DE;
  }
  {
    (/* @casm order=rtl */ panel_location_veneer(
        text,
        panel_unit_goto_x_bytes[saved_record_offset],
        panel_unit_goto_y_bytes[saved_record_offset],
        /* @casm form=imm16 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & 15),
        1));
  }
  {
    /* @casm branch=short pad=nop */ goto loc_0A40;
  }

loc_09DE:
  {
    /* @casm form=imul */ bx_value = slot_ae * 28;
    if (panel_unit_order_bytes[bx_value] != 2) goto loc_0A40;
  }
  saved_record_offset = bx_value;
  ax_value = (/* @casm order=rtl */ get_unit_field15_lo(slot_ae));
  /* @casm form=inc */ ++ax_value;
  (/* @casm order=rtl */ append_int_to_buf(text, ax_value));
  ovl_dispatch_5E(text);
  {
    (/* @casm order=rtl */ panel_location_veneer(
        text,
        panel_unit_goto_x_bytes[saved_record_offset],
        panel_unit_goto_y_bytes[saved_record_offset],
        /* @casm form=imm16 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & 15),
        1));
  }
  ovl_dispatch_60(text);

loc_0A40:
  {
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    /* @casm branch=near */ goto loc_0BB9;
  }

loc_0A5C:
  {
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_location_format));
    ovl_dispatch_50(text);
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ append_int_to_buf(text, panel_tile_x));
    ovl_dispatch_52(text);
    (/* @casm order=rtl */ append_int_to_buf(text, panel_tile_y));
    ovl_dispatch_60(text);
    if (panel_reveal_mode != 0) goto loc_0AD0;
    if (panel_aux_mode == 0) goto loc_0AFC;
  }

loc_0AD0:
  {
    ovl_dispatch_50(text);
    /* @casm loc=ax form=sub-zero */ uint16_t nibble = (uint8_t)screen_read_c_nibble(panel_tile_x, panel_tile_y);
    (/* @casm order=rtl */ append_int_to_buf(text, nibble));
  }

loc_0AFC:
  {
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
    if (visible != 0) goto loc_0B1F;
    /* @casm branch=near */ goto loc_0BBF;
  }

loc_0B1F:
  {
    if (/* @casm form=or */ check_tile_is_ocean(panel_tile_x, panel_tile_y) == 0) goto loc_0B36;
    /* @casm branch=near */ goto loc_0BBF;
  }

loc_0B36:
  {
    text[0] = 0;
    ax_value = (int8_t)read_visitor_nibble_hi(panel_tile_x, panel_tile_y);
    slot_80 = ax_value;
    if (/* @casm form=or */ ax_value >= 0) goto loc_0B58;
  }
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_unclaimed_format));
  /* @casm branch=short */ goto loc_0BA6;

loc_0B58:
  if (/* @casm form=imm16 */ ax_value >= 4) goto loc_0B72;
  (/* @casm form=shared-call order=rtl */ crt_strcat(text, panel_get_colony_row_ptr(ax_value)));
  /* @casm branch=short */ goto loc_0BA6;

loc_0B72:
  {
    bx_value = ax_value;
    bx_value <<= 1;
    /* @casm form=dir-r */ bx_value += ax_value;
    bx_value <<= 1;
  }
  {
    /* BX is the scaled offset into PanelNativeName at DS:0x8CFC. */
    (/* @casm order=rtl */ panel_append_format(text, *(uint16_t *)(panel_native_name_bytes + bx_value)));
  }
  {
    ovl_dispatch_50(text);
  }
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_native_land_format));

loc_0BA6:
  {
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
  }

loc_0BB9:
  {
    ax_value = line_height;
    text_y += ax_value;
  }

loc_0BBF:
  {
    slot_b6[0] = (uint8_t)screen_read_a(panel_tile_x, panel_tile_y);
    if (visible != 0) goto loc_0BEE;
    (/* @casm order=rtl */ panel_label_line_veneer(4, &text_x, &text_y));
    /* @casm branch=near */ goto loc_0DC8;
  }

loc_0BEE:
  {
    /* @casm loc=ax */ int16_t value = get_terrain_type_ex(panel_tile_x, panel_tile_y);
    slot_7e = value;
    if (/* @casm form=imm16 */ value != 25) goto loc_0C1F;
    /* @casm loc=al */ uint8_t nibble = screen_read_c_nibble(panel_tile_x, panel_tile_y);
    if ((/* @casm form=dec */ --nibble) == 0) goto loc_0C1F;
    slot_7e = -1;
  }

loc_0C1F:
  {
    /* @casm loc=cx */ int16_t *x_ptr;
    (/* @casm order=rtl */ panel_font_line_veneer(slot_7e, (x_ptr = &text_x), &text_y));
  }
  if ((slot_b6[0] & 64) == 0) goto loc_0C5D;
  if ((slot_b6[0] & 0x80) == 0) goto loc_0C4C;
  (/* @casm form=shared-call order=rtl */ panel_label_line_veneer(2, &text_x, &text_y));
  /* @casm branch=short pad=nop */ goto loc_0C5D;

loc_0C4C:
  (/* @casm form=shared-call order=rtl */ panel_label_line_veneer(3, &text_x, &text_y));

loc_0C5D:
  {
    if (((screen_read_b(panel_tile_x, panel_tile_y) & 10)) == 0) goto loc_0CB6;
    text[0] = 0;
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_tile_flag_a_format));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_0CB6:
  {
    if (((screen_read_b(panel_tile_x, panel_tile_y) & 64)) == 0) goto loc_0D0F;
    text[0] = 0;
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_tile_flag_b_format));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_0D0F:
  {
    /* @casm loc=ax */ int16_t resource = get_tile_resource_type(panel_tile_x, panel_tile_y);
    slot_74 = resource;
    if ((/* @casm form=inc */ ++resource) == 0) goto loc_0D6F;
  }
  {
    text[0] = 0;
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_resource_formats[slot_74]));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_0D6F:
  {
    if (/* @casm form=or */ check_tile_has_rumor(panel_tile_x, panel_tile_y) == 0) goto loc_0DC8;
    text[0] = 0;
    ovl_dispatch_5E(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_rumor_format));
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_0DC8:
  {
    /* @casm loc=ax */ int16_t computed = line_height;
    computed >>= 1;
    text_y += computed;
    if (slot_02 == 0) goto loc_0E4A;
    /* @casm form=imul */ bx_value = panel_selected_unit * 28;
  }
  {
    ax_value = bx_value;
    /* @casm form=sub-zero */ bx_value = panel_unit_type_bytes[bx_value];
    cx_value = bx_value;
    bx_value <<= 1;
    /* @casm form=dir-r */ bx_value += cx_value;
    bx_value <<= 1;
    /* @casm form=dir-r */ bx_value += cx_value;
    bx_value <<= 1;
    if (panel_unit_cargo_cap_bytes[bx_value] == 0) goto loc_0E4A;
    bx_value = ax_value;
    if (panel_unit_holds_bytes[bx_value] == 0) goto loc_0E4A;
  }
  {
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_cargo_format));
    {
      /* @casm loc=ax */ int16_t cargo_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
      /* @casm form=inc */ ++cargo_x;
      slot_86 = cargo_x;
      panel_cargo_veneer(panel_selected_unit, cargo_x, text_y);
    }
    {
      /* @casm loc=ax */ int16_t sprite_height = panel_sprite_metrics->sprite23_height;
      /* @casm form=inc */ ++sprite_height;
      text_y += sprite_height;
    }
  }

loc_0E4A:
  {
    if (visible != 0) goto loc_0E54;
    /* @casm branch=near */ goto loc_16AD;
  }

loc_0E54:
  {
    ax_value = find_colony_at_coords_validated(panel_tile_x, panel_tile_y);
    slot_04 = ax_value;
    if (/* @casm form=or */ ax_value >= 0) goto loc_0E6E;
    /* @casm branch=near */ goto loc_1109;
  }

loc_0E6E:
  {
    if (/* @casm form=or */ panel_check_colony_visibility(ax_value, panel_view_nation) != 0) goto loc_0E82;
  }
  {
    /* @casm branch=near */ goto loc_1109;
  }

loc_0E82:
  {
    select_colony(slot_04);
    {
      /* @casm loc=ax */ int16_t computed = text_x;
      computed += 20;
      slot_86 = computed;
    }
    /* @casm form=sub-zero */ slot_80 = panel_current_colony_detail->owner;
  }
  {
    /* @casm loc=dx */ int16_t draw_x = text_x;
    /* @casm form=inc */ ++draw_x;
    /* @casm form=inc */ ++draw_x;
    /* @casm loc=ax */ int16_t col_id = slot_04;
    render_colony_tile(text_y, draw_x, col_id, 0, 0, 100, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  }
  {
    (/* @casm order=rtl */ panel_draw_text((uint8_t far *)(/* @casm form=inc */ ((uint8_t *)panel_current_colony_detail + 2)), slot_86, text_y + 10));
    {
      /* @casm loc=ax */ int16_t font_height = (uint8_t)/* @casm seg=es */ panel_font[0];
      /* @casm form=imm16 */ font_height += 17;
      text_y += font_height;
      /* @casm loc=al */ uint8_t viewer = view_nation;
      if (/* @casm form=dir-rm */ panel_current_colony_detail->owner == viewer) goto loc_0F08;
      if (panel_reveal_mode != 0) goto loc_0F08;
      /* @casm branch=near */ goto loc_1109;
    }
  }

loc_0F08:
  {
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_stock_format));
    {
      /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
      slot_a8 = cleared;
      slot_7a = cleared;
    }
    /* @casm branch=short pad=nop */ goto loc_0F93;
  }

loc_0F28:
  {
    /* @casm loc=al */ uint8_t loaded_byte = (uint8_t)slot_7a;
    saved_record_offset = slot_7a;
    sorted_slots[saved_record_offset] = loaded_byte;
  }
  {
    /* @casm loc=bx */ int16_t nation_offset = slot_80;
    nation_offset <<= 4;
    /* @casm loc=ax */ int16_t cargo_weight = panel_cargo_weights[(uint16_t)nation_offset + (uint16_t)saved_record_offset];
    cargo_weight <<= 4;
    slot_70 = cargo_weight;
    if (saved_record_offset != 15) goto loc_0F4D;
    slot_70 = 1;
  }

loc_0F4D:
  {
    if (slot_7a != 14) goto loc_0F58;
    slot_70 = 1;
  }

loc_0F58:
  {
    if (slot_7a != 8) goto loc_0F74;
    {
      saved_record_offset = slot_7a;
      saved_record_offset <<= 1;
      /* @casm loc=bx */ struct PanelColonyDetail *colony = panel_current_colony_detail;
      if (*(int16_t *)(((struct PanelColonyDetail *)((uint8_t *)colony + saved_record_offset))->stock_bytes) >= 150) goto loc_0F74;
    }
    slot_70 = 0;
  }

loc_0F74:
  {
    saved_record_offset = slot_7a;
    saved_record_offset <<= 1;
    /* @casm loc=bx */ struct PanelColonyDetail *colony = panel_current_colony_detail;
    ax_value = *(int16_t *)(colony->stock_bytes + saved_record_offset);
    if (/* @casm form=imm16 */ ax_value <= 100) goto loc_0F89;
    ax_value = 100;

loc_0F89:
    ax_value = (int16_t)((int32_t)ax_value * slot_70);
  }
  *(int16_t *)((uint8_t *)sort_scores + saved_record_offset) = ax_value;
  {
    /* @casm form=inc */ ++slot_7a;
  }

loc_0F93:
  {
    if (slot_7a < 16) goto loc_0F28;
    sort_status_panel_entries(16, sort_scores, sorted_slots);
    slot_7a = 15;
    /* @casm branch=short pad=nop */ goto loc_0FB7;
  }

loc_0FB4:
  {
    /* @casm form=dec */ --slot_7a;
  }

loc_0FB7:
  {
    if (slot_7a >= 0) goto loc_0FC0;
    /* @casm branch=near */ goto loc_105E;
  }

loc_0FC0:
  {
    saved_record_offset = slot_7a;
    /* @casm loc=ax */ int16_t cargo_type = (uint8_t)sorted_slots[saved_record_offset];
    saved_record_offset = cargo_type;
    slot_84 = saved_record_offset;
    saved_record_offset <<= 1;
    /* @casm loc=bx */ struct PanelColonyDetail *colony = panel_current_colony_detail;
    slot_6a = *(int16_t *)(colony->stock_bytes + saved_record_offset);
  }

loc_0FDB:
  {
    if (slot_6a <= 0) goto loc_0FB4;
    if (slot_a8 >= 5) goto loc_1055;
    if (slot_a8 != 0) goto loc_100A;
    /* @casm loc=ax */ int16_t stock_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
    /* @casm form=inc */ ++stock_x;
    slot_86 = stock_x;
  }

loc_100A:
  {
    slot_70 = 39;
    if (slot_6a < 100) goto loc_101A;
    slot_70 = 23;
  }

loc_101A:
  {
    /* @casm loc=ax */ int16_t sprite_id = slot_70;
    sprite_id += slot_84;
    saved_record_offset = sprite_id;
    (/* @casm order=rtl form=lea */ panel_draw_sprite_clipped(sprite_id, &panel_surface, slot_86, text_y, panel_sprite_offset, panel_sprite_segment));
  }
  {
    ax_value = saved_record_offset;
    saved_record_offset <<= 1;
    /* @casm form=dir-r */ saved_record_offset += ax_value;
    saved_record_offset <<= 2;
    ax_value = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)saved_record_offset + PANEL_SPRITE_WIDTH_OFFSET);
    /* @casm form=inc */ ++ax_value;
    slot_86 += ax_value;
  }
  {
    /* @casm form=inc */ ++slot_a8;
  }

loc_1055:
  {
    slot_6a = 0;
    /* @casm branch=near pad=nop */ goto loc_0FDB;
  }

loc_105E:
  {
    if (slot_a8 == 0) goto loc_1072;
    /* @casm loc=ax */ int16_t sprite_height = panel_sprite_metrics->sprite23_height;
    /* @casm form=inc */ ++sprite_height;
    text_y += sprite_height;
  }

loc_1072:
  {
    if (panel_reveal_mode != 0) goto loc_1083;
    if (panel_aux_mode >= 0) goto loc_1083;
    /* @casm branch=near */ goto loc_1109;
  }

loc_1083:
  {
    if (panel_current_colony_detail->special_cargo < 0) goto loc_1109;
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, panel_colony_special_format));
    /* @casm loc=ax */ int16_t special_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
    /* @casm form=inc */ ++special_x;
    slot_86 = special_x;
    ax_value = (int8_t)panel_current_colony_detail->special_cargo;
    slot_84 = ax_value;
  }
  (/* @casm form=lea */ panel_draw_sprite_clipped(/* @casm form=imm16 */ (ax_value + 23), &panel_surface, slot_86, text_y, panel_sprite_offset, panel_sprite_segment));
  {
    saved_record_offset = slot_84;
    /* @casm loc=ax */ int16_t index = saved_record_offset;
    saved_record_offset <<= 1;
    /* @casm form=dir-r */ saved_record_offset += index;
    saved_record_offset <<= 2;
  }
  {
    ax_value = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)saved_record_offset + PANEL_SPRITE_23_WIDTH_OFFSET);
    /* @casm form=inc */ ++ax_value;
    slot_86 += ax_value;
    ax_value = *(uint16_t far *)(panel_sprite_bytes + PANEL_SPRITE_23_HEIGHT_OFFSET);
    /* @casm form=inc */ ++ax_value;
    text_y += ax_value;
  }

loc_1109:
  {
    ax_value = calc_bonuses_inner_18BE0(panel_tile_x, panel_tile_y);
    slot_78 = ax_value;
    if (/* @casm form=or */ ax_value >= 0) goto loc_1123;
    /* @casm branch=near */ goto loc_12B7;
  }

loc_1123:
  {
    cx_value = text_x;
    cx_value += 20;
    slot_86 = cx_value;
    /* @casm form=imul */ bx_value = ax_value * 18;
    /* @casm form=sub-zero */ cx_value = panel_village_tribe_bytes[bx_value];
    cx_value -= 4;
    slot_80 = cx_value;
  }
  {
    /* @casm loc=dx */ int16_t draw_x = text_x;
    saved_record_offset = bx_value;
    render_tribe_tile(text_y, draw_x, ax_value, 100, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  }
  {
    /* @casm form=sub-zero */ ax_value = PanelNativeRecord[slot_80].kind;
    slot_aa = ax_value;
  }
  {
    ax_value = /* @casm form=imm16 */ ((uint16_t)panel_village_mission_bytes[saved_record_offset] & 15);
    slot_ba = ax_value;
    if ((panel_village_state_bytes[saved_record_offset] & 4) == 0) goto loc_1181;
    slot_aa = 4;
  }

loc_1181:
  {
    (/* @casm order=rtl */ panel_draw_text(
        find_nth_string_in_buf(*(uint16_t *)((uint8_t *)PanelTribeName + (/* @casm loc=bx form=shift-add */ (slot_80 * 6)))),
        slot_86,
        text_y + 4));
    (/* @casm order=rtl */ panel_draw_text(
        find_nth_string_in_buf(*(uint16_t *)((uint8_t *)PanelVillageKind + (/* @casm loc=bx form=shift-add */ (slot_aa * 6)))),
        slot_86,
        text_y + 10));
    {
      /* @casm loc=ax */ int16_t font_height = (uint8_t)/* @casm seg=es */ panel_font[0];
      /* @casm form=imm16 */ font_height += 17;
      text_y += font_height;
      if ((int8_t)Tribe[slot_78].mission < 0) goto loc_1250;
      text[0] = 0;
      {
        ax_value = slot_ba;
        if (/* @casm form=dir-rm */ panel_view_nation != ax_value) goto loc_1205;
      }
      /* @casm branch=near */ goto loc_12EC;
    }
  }

loc_1205:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, get_type_value_a_cached(ax_value)));

loc_121B:
  {
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ panel_append_format(text, panel_native_relation_format));
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_1250:
  {
    /* @casm loc=ax */ int16_t found = load_string_pool_inner_18506(slot_78, 0);
    slot_ba = found;
    if (/* @casm form=or */ found < 0) goto loc_12B7;
    text[0] = 0;
  }
  {
    /* @casm loc=cx */ uint8_t *buffer = text;
    (/* @casm order=rtl */ panel_append_format(buffer, panel_native_other_format));
  }
  {
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ panel_append_format(text, get_type_value_a_cached(slot_ba)));
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_12B7:
  {
    slot_86 = text_x;
    if (unit_chain >= 0) goto loc_12C7;
    /* @casm branch=near */ goto loc_16AD;
  }

loc_12C7:
  {
    /* @casm loc=al */ uint8_t owner = Unit[unit_chain].owner;
    owner &= 15;
    if (owner == (uint8_t)panel_view_nation) goto loc_12E1;
    if (panel_reveal_mode != 0) goto loc_12E1;
    /* @casm branch=near */ goto loc_15EC;
  }

loc_12E1:
  {
    slot_6c = 0;
    {
      ax_value = unit_chain;
      /* @casm branch=near */ goto loc_15A1;
    }
  }

loc_12EC:
  {
    if ((Tribe[slot_78].mission & 16) != 0) goto loc_12FA;
    /* @casm branch=near */ goto loc_1205;
  }

loc_12FA:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, unknown_profession_format));
  /* @casm branch=near pad=nop */ goto loc_121B;

loc_1302:
  {
    /* @casm loc=dx form=sub-zero */ int16_t cleared = 0;
    slot_ac = cleared;
    /* @casm loc=ax */ int16_t unit_arg = slot_ae;
    (/* @casm order=rtl */ render_unit_tile(slot_86, cleared, unit_arg, 100, 16, text_y));
  }
  {
    slot_86 += 18;
    /* @casm form=imul */ bx_value = slot_ae * 28;
    if (panel_unit_type_bytes[bx_value] != 2) goto loc_1380;
    text[0] = 0;
    if (panel_unit_profession_bytes[bx_value] != 20) goto loc_1354;
    (/* @casm order=rtl */ panel_append_format(text, unknown_profession_format));
    ovl_dispatch_50(text);
  }

loc_1354:
  {
    (/* @casm order=rtl */ append_int_to_buf(text, (uint8_t)Unit[slot_ae].cargo_hold_5));
    ovl_dispatch_50(text);
  }
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_tools_format));
  /* @casm branch=near */ goto loc_1451;

loc_1380:
  {
    if (/* @casm form=or */ get_colony_owner_status(slot_ae) < 0) goto loc_13A4;
    text[0] = 0;
  }
  (/* @casm form=shared-call order=rtl */ panel_profession_veneer(text, slot_ae, 0));
  /* @casm branch=short */ goto loc_13E6;

loc_13A4:
  {
    /* @casm form=imul */ bx_value = slot_ae * 28;
    if (panel_unit_type_bytes[bx_value] != 10) goto loc_13E8;
    text[0] = 0;
  }
  saved_record_offset = bx_value;
  (/* @casm order=rtl */ panel_append_format(text, panel_gold_format));
  {
    ovl_dispatch_50(text);
    ax_value = (uint16_t)(uint8_t)100 * panel_unit_profession_bytes[saved_record_offset];
  }
  (/* @casm form=shared-call order=rtl */ append_int_to_buf(text, ax_value));

loc_13E6:
  /* @casm branch=short */ goto loc_1451;

loc_13E8:
  {
    /* @casm form=imul */ bx_value = slot_ae * 28;
  }
  {
    ax_value = bx_value;
    /* @casm form=sub-zero */ bx_value = panel_unit_type_bytes[bx_value];
    cx_value = bx_value;
    bx_value <<= 1;
    /* @casm form=dir-r */ bx_value += cx_value;
    bx_value <<= 1;
    /* @casm form=dir-r */ bx_value += cx_value;
    bx_value <<= 1;
    if (panel_unit_cargo_cap_bytes[bx_value] == 0) goto loc_1426;
    bx_value = ax_value;
    if (panel_unit_holds_bytes[bx_value] == 0) goto loc_1426;
  }
  {
    panel_cargo_veneer(slot_ae, slot_86, text_y);
    /* @casm branch=short pad=nop */ goto loc_146F;
  }

loc_1426:
  {
    text[0] = 0;
    /* @casm loc=bl */ uint8_t unit_type = Unit[slot_ae].type;
    /* @casm form=sub-zero */ bx_value = unit_type;
    /* @casm form=shift-add */ bx_value *= 14;
  }
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, *(uint16_t *)(panel_unit_display_name_bytes + bx_value)));

loc_1451:
  {
    (/* @casm order=rtl */ panel_draw_colored_text(text, slot_86, (text_y + 4), (uint8_t)panel_dim_color));
  }

loc_146F:
  {
    /* @casm loc=ax */ int16_t footer_space = (uint8_t)/* @casm seg=es */ panel_font[0];
    footer_space -= text_y;
    footer_space = -footer_space;
    /* @casm form=imm16 */ footer_space += 16;
    slot_b4 = footer_space;
    /* @casm form=imul */ bx_value = slot_ae * 28;
    ax_value = panel_unit_goto_x_bytes[bx_value];
    slot_76 = ax_value;
    ax_value = panel_unit_goto_y_bytes[bx_value];
    slot_7c = ax_value;
  }
  /* @casm form=dir-rm */ text[0] = 0;
  {
    if (panel_reveal_mode == 0) goto loc_14C7;
    if ((panel_debug_flags & 32) == 0) goto loc_14C7;
    (/* @casm order=rtl */ append_int_to_buf(text, slot_ae));
    ovl_dispatch_50(text);
  }

loc_14C7:
  {
    /* @casm form=imul */ bx_value = slot_ae * 28;
    if (panel_unit_order_bytes[bx_value] == 3) goto loc_14E8;
    if (panel_unit_order_bytes[bx_value] == 11) goto loc_14E8;
    if (panel_unit_order_bytes[bx_value] == 12) goto loc_14E8;
    if (panel_unit_order_bytes[bx_value] != 2) goto loc_150A;
  }

loc_14E8:
  (/* @casm order=rtl */ panel_location_veneer(text, slot_76, slot_7c, /* @casm form=imm16 */ ((uint16_t)Unit[slot_ae].owner & 15), 1));
  {
    /* @casm branch=short */ goto loc_1527;
  }

loc_150A:
  {
    /* @casm loc=bl */ uint8_t unit_order = Unit[slot_ae].order;
    /* @casm loc=bx form=sub-zero */ int16_t order_idx = unit_order;
    (/* @casm order=rtl */ panel_append_format(text, panel_order_formats[order_idx]));
  }

loc_1527:
  {
    if (Unit[slot_ae].order != 2) goto loc_1572;
    ovl_dispatch_50(text);
    ovl_dispatch_5E(text);
    ax_value = get_unit_field15_lo(slot_ae);
    /* @casm form=inc */ ++ax_value;
    (/* @casm order=rtl */ append_int_to_buf(text, ax_value));
    ovl_dispatch_60(text);
  }

loc_1572:
  {
    (/* @casm order=rtl */ panel_draw_colored_text(text, slot_86, slot_b4, (uint8_t)panel_dim_color));
    slot_86 = text_x;
    text_y += 18;
  }

loc_1598:
  {
    ax_value = get_unit_next_link(slot_ae);
  }

loc_15A1:
  {
    slot_ae = ax_value;
    if (/* @casm form=or */ ax_value < 0) goto loc_15DF;
  }
  {
    if (panel_unit_selection_mode == 1) goto loc_15B9;
    {
      /* @casm loc=ax */ int16_t comparison_value = panel_selected_unit;
      if (slot_ae == comparison_value) goto loc_1598;
    }
  }

loc_15B9:
  {
    if (text_y >= 184) goto loc_15C3;
    /* @casm branch=near */ goto loc_1302;
  }

loc_15C3:
  {
    (/* @casm order=rtl */ panel_draw_text(find_nth_string_in_buf(panel_overflow_format), text_x, text_y));
  }

loc_15DF:
  {
    if (slot_6c != 0) goto loc_15E8;
    /* @casm branch=near */ goto loc_16AD;
  }

loc_15E8:
  {
    /* @casm branch=near pad=nop */ goto loc_16A9;
  }

loc_15EC:
  {
    /* @casm form=imul */ bx_value = unit_chain * 28;
    ax_value = panel_unit_owner_bytes[bx_value];
  }
  {
    viewer = (uint8_t)panel_view_nation;
  }
  {
    dx_value = 16;
  }
  {
    dx_value <<= viewer;
    if (((dx_value & ax_value)) != 0) goto loc_1606;
  }
  {
    /* @casm branch=near */ goto loc_16AD;
  }

loc_1606:
  {
    /* @casm loc=dx */ int16_t flags = 160;
    slot_ac = flags;
    /* @casm loc=ax */ int16_t unit_arg = unit_chain;
    saved_record_offset = bx_value;
    render_unit_tile(slot_86, flags, unit_arg, 100, 16, text_y);
  }
  {
    slot_86 += 18;
    slot_ae = unit_chain;
  }
  {
    cx_value = /* @casm form=imm8 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & 15);
    slot_80 = cx_value;
    text[0] = 0;
    if (panel_unit_type_bytes[saved_record_offset] == 16) goto loc_1671;
  }
  {
    (/* @casm order=rtl */ panel_append_format(text, get_type_value_b_cached(cx_value)));
  }
  {
    (/* @casm order=rtl */ panel_draw_text(text, slot_86, (text_y + 4)));
  }

loc_1671:
  (/* @casm order=rtl */ panel_draw_text(
      find_nth_string_in_buf(*(uint16_t *)(panel_unit_display_name_bytes + (/* @casm loc=bx form=shift-add */ ((uint16_t)panel_unit_type_bytes[/* @casm loc=bx form=imul */ (slot_ae * 28)] * 14)))),
      slot_86,
      text_y + 10));

loc_16A9:
  {
    text_y += 18;
  }

loc_16AD:
  {
    ax_value = line_height;
    text_y += ax_value;
    if ((panel_show_native_stats & 1) != 0) goto loc_16BD;
    /* @casm branch=near */ goto loc_1740;
  }

loc_16BD:
  {
    slot_7a = 0;
  }

loc_16C2:
  {
    colony_set_current(slot_7a);
    if ((PanelNativeRecord[slot_7a].flags & 0x80) != 0) goto loc_1737;
    text[0] = 0;
    (/* @casm order=rtl */ panel_append_format(text, get_type_value_a_cached(panel_current_native)));
    ovl_dispatch_50(text);
    (/* @casm order=rtl */ append_int_to_buf(text, get_2d_table_word(slot_7a, panel_view_nation)));
    (/* @casm order=rtl */ panel_draw_text(text, text_x, text_y));
    {
      ax_value = line_height;
      text_y += ax_value;
    }
  }

loc_1737:
  {
    /* @casm form=inc */ ++slot_7a;
    if (slot_7a < 8) goto loc_16C2;
  }

loc_1740:
  {
    if (panel_show_footer == 0) goto loc_176C;
    ax_value = (uint8_t)/* @casm seg=es */ panel_font[0];
    /* @casm form=imm16 */ ax_value -= 198;
    ax_value = -ax_value;
    if (ax_value <= text_y) goto loc_175D;
    ax_value = text_y;
  }

loc_175D:
  {
    text_y = ax_value;
    panel_footer_y = ax_value;
  }
  {
    panel_footer_veneer(0);
  }

loc_176C:
  {
    if (present == 0) goto loc_1776;
    panel_present_veneer();
  }

loc_1776:
  {
    return;
  }
}


/* Relocated VROOMM tail veneers and module-end zero fill. */
/* @casm-thunk target=0x181f:0xe46 label=loc_177A */
/* @casm-thunk target=0x191f:0xf82 label=loc_177F */
/* @casm-thunk target=0x1a1f:0x28a label=loc_1784 */
/* @casm-thunk target=0x1a1f:0x296 label=loc_1789 */
/* @casm-thunk target=0x1a1f:0x2a2 label=loc_178E */
/* @casm-thunk target=0x1a1f:0x2ae label=loc_1793 */
/* @casm-thunk target=0x1a1f:0x2ba label=loc_1798 */
/* @casm-thunk target=0x1a1f:0x2c6 label=loc_179D */
/* @casm-pad bytes=14 byte=0x00 */
