/* Right-hand map status panel: date, treasury, selected unit, terrain,
* settlements and visible units. The DOS renderer retains its graphics
* veneers, register allocation and stack layout for CASM byte identity. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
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

/* Cargo IDs follow the commodity table (src/lua/defs.lua). */
enum PanelCargoConst {
  PANEL_CARGO_HORSES = 8,
  PANEL_CARGO_TOOLS = 14,
  PANEL_CARGO_MUSKETS = 15,
  PANEL_FULL_CARGO_AMOUNT = 100,
  PANEL_SMALL_CARGO_SPRITE_BASE = 39,
  PANEL_FULL_CARGO_SPRITE_BASE = 23,
  PANEL_MAX_STOCK_ICONS = 5
};

enum PanelLayout {
  PANEL_LEFT = 241,
  PANEL_TOP = 50,
  PANEL_WIDTH = 79,
  PANEL_HEIGHT = 150,
  PANEL_TEXT_LEFT = 242,
  PANEL_TEXT_TOP = 51,
  PANEL_BRIGHT_TEXT_COLOR = 15,
  PANEL_NATION_VISIBILITY_BIT = 16
};

enum PanelUnitType {
  PANEL_UNIT_PIONEER = 2,
  PANEL_UNIT_MISSIONARY = 3,
  PANEL_UNIT_SCOUT = 5
};

enum PanelSpriteOffset {
  PANEL_SPRITE_WIDTH_OFFSET = 0x3E,
  PANEL_SPRITE_23_WIDTH_OFFSET = 0x152,
  PANEL_SPRITE_23_HEIGHT_OFFSET = 0x154
};

/* Typed resident veneers: the shared declarations for these calls use
 * raw word arguments or incomplete prototypes. Keep the DOS ABI here. */
/* @casm-stub addr=0x191F:0x0ED0 cc=far-callee reg-args=ax note="Typed view of sorted_insert_words: scoring words and parallel byte indices." */
extern void sort_status_panel_entries(uint16_t count, int16_t far *scores, uint8_t far *indices);
/* @casm-stub addr=0x181F:0x0A2E cc=far-caller */
extern uint8_t *panel_get_colony_row_ptr(int16_t colony_id);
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
/* Sprite descriptor table: typed far-pointer view and split words used
 * by the drawing veneer. */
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
extern struct PanelNativeRecord panel_native_records[];
/* @casm-mem addr=0x8D14 */
extern struct PanelTribeName panel_tribe_names[];
/* @casm-mem addr=0x9634 */
extern struct PanelVillageKind panel_village_kinds[];
/* @casm-mem addr=0x8EA2 */
extern struct PanelProfessionFormat panel_profession_formats[];

#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)) && !defined(__CASM__)
extern int8_t col_patch_village_skill[72];
extern int8_t col_patch_village_wants[72];
extern uint16_t col_patch_village_xy[72];
#endif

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
/* This overlay reads the full word; the shared view_nation is a byte. */
/* @casm-mem addr=0x5396 */
extern uint16_t panel_view_nation;
/* @casm-mem addr=0x5390 */
extern int16_t panel_unit_selection_mode;
/* @casm-mem addr=0x53A2 */
extern uint16_t panel_reveal_mode;
/* @casm-mem addr=0x53A4 */
extern int16_t panel_aux_mode;
/* @casm-mem addr=0x5383 */
extern uint8_t panel_debug_flags;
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
/* Paint the panel background (solid or tiled), then its border. */
void status_panel_background(void) {
  if (panel_pattern == 0) {
    fill_rect_solid(PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, 34, PANEL_HEIGHT, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
    goto outline;
  }
  (/* @casm order=rtl */ blit_tiled_region(panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment,
      panel_pattern->height, panel_pattern->stride, panel_pattern->offset, panel_pattern->segment,
      PANEL_LEFT, PANEL_TOP, PANEL_WIDTH, PANEL_HEIGHT, 0, 0));
outline:
#ifdef __CASM__
  draw_rect_outline(240, 49, VGA_SCREEN_WIDTH, 0, VGA_SCREEN_HEIGHT, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
#else
  /* Preserve the existing native resident stub's byte-parameter ABI.
  * Its conversion of 320 to 64 is intentional here; DOS passes 320. */
  draw_rect_outline(240, 49, (uint8_t)VGA_SCREEN_WIDTH, 0, VGA_SCREEN_HEIGHT, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
#endif
  return;
}

/* @casm-func addr=0x0086 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_09_thunk_22AE pad-after=1 */
/* Copy the off-screen panel rectangle to the display. */
void status_panel_present(void) {
  copy_panel_image(PANEL_LEFT, PANEL_TOP, PANEL_LEFT, PANEL_HEIGHT, PANEL_WIDTH, PANEL_TOP);
}

/* @casm-func addr=0x009C seg=0x0000 size=89 cc=far-caller save-regs=si locals="uint8_t text[80]" label=ovl_09_thunk_22BA pad-after=1 */
/* Format a resource string and advance the vertical text cursor. */
void status_panel_font_line(uint16_t font_id, int16_t *x, int16_t *y) {
  uint8_t text[80];
  text[0] = 0;
  ovl_dispatch_5E(text);
  panel_load_font(text, font_id);
  ovl_dispatch_60(text);
  {
    uint8_t far *text_far = text;
    /* @casm loc=si */ int16_t *x_cursor = x;
    int16_t x_val = *x_cursor;
    int16_t *y_cursor = y;
    int16_t y_val = *y_cursor;
    (/* @casm order=rtl */ panel_draw_text(text_far, x_val, y_val));
  }
  {
    int16_t line_height = (uint8_t)panel_font[0];
    /* @casm form=inc */ ++line_height;
    *y += line_height;
  }
  return;
}

/* @casm-func addr=0x00F6 seg=0x0000 size=95 cc=far-caller save-regs=si locals="uint8_t text[80]" label=ovl_09_thunk_22C6 pad-after=1 */
/* Draw a panel-specific label and advance the text cursor. */
void status_panel_label_line(uint16_t label_index, int16_t *x, int16_t *y) {
  uint8_t text[80];
  text[0] = 0;
  ovl_dispatch_5E(text);
  (/* @casm order=rtl */ panel_append_format(text, panel_label_formats[label_index]));
  ovl_dispatch_60(text);
  {
    uint8_t far *text_far = text;
    /* @casm loc=si */ int16_t *x_cursor = x;
    int16_t x_val = *x_cursor;
    int16_t *y_cursor = y;
    int16_t y_val = *y_cursor;
    (/* @casm order=rtl */ panel_draw_text(text_far, x_val, y_val));
  }
  {
    int16_t line_height = (uint8_t)panel_font[0];
    /* @casm form=inc */ ++line_height;
    *y += line_height;
  }
  return;
}

/* @casm-func addr=0x0156 seg=0x0000 size=83 cc=far-caller locals="int16_t reserved_footer_local" label=ovl_09_thunk_0E46 pad-after=1 */
/* Render the footer, optionally refreshing only its screen rectangle. */
void status_panel_footer(int16_t present) {
  int16_t reserved_footer_local; /* Preserves the original two-byte stack frame. */
  int16_t footer_color = (-(int16_t)(panel_cursor_mode >= 1U)) & PANEL_BRIGHT_TEXT_COLOR;
  (/* @casm order=rtl */ panel_draw_colored_text(
      find_nth_string_in_buf(panel_footer_format),
      PANEL_TEXT_LEFT,
      panel_footer_y,
      footer_color));
  if (present != 0) {
    {
      uint16_t src_x = PANEL_LEFT;
      uint16_t src_y = panel_footer_y;
      (/* @casm order=rtl */ copy_panel_image(src_x, src_y, src_x, (uint8_t)panel_font[0], PANEL_WIDTH, panel_footer_y));
    }
  }
  return;
}

/* @casm-func addr=0x01AA seg=0x0000 size=293 cc=far-caller save-regs=si locals="uint8_t cargo_slots[6], int16_t amount, int16_t weight, int16_t original_cargo_slot, int16_t cargo_index, int16_t sprite_base, int16_t cargo, int16_t cargo_weights[6], int16_t count" label=ovl_09_thunk_228A pad-after=1 */
/* Rank occupied holds by weighted amount and draw their cargo icons. */
void status_panel_draw_cargo(int16_t unit_index, int16_t x, int16_t y) {
  uint8_t cargo_slots[6];
  int16_t amount;
  int16_t weight;
  int16_t original_cargo_slot;
  int16_t cargo_index;
  int16_t sprite_base;
  int16_t cargo;
  int16_t cargo_weights[6];
  int16_t count;
  int16_t saved_record_offset;
  int16_t accumulator;
  int16_t cargo_type;
  {
    uint16_t holds = Unit[unit_index].holds_occupied;
    count = holds;
  }
  cargo_index = 0;
  /* The original loop enters at its bottom test through a padded jump. */
  /* @casm branch=short pad=nop */ goto check_collect;
collect_loop:
  saved_record_offset = accumulator;
  {
    uint8_t slot_byte = (uint8_t)accumulator;
    cargo_slots[saved_record_offset] = slot_byte;
  }
  cargo = get_sorted_pos(unit_index, saved_record_offset);
  amount = get_nibble(unit_index, saved_record_offset);
  accumulator = (uint16_t)(uint8_t)Unit[unit_index].owner & NATION_INDEX_MASK;
  saved_record_offset = accumulator;
  saved_record_offset <<= 4;
  cargo_type = cargo;
  {
    int16_t cargo_weight = panel_cargo_weights[(uint16_t)cargo_type + (uint16_t)saved_record_offset];
    cargo_weight <<= 4;
    weight = cargo_weight;
  }
  if (cargo_type == PANEL_CARGO_MUSKETS) {
    weight = 0;
  }
  if (cargo_type == PANEL_CARGO_TOOLS) {
    weight = 0;
  }
  if (cargo_type == PANEL_CARGO_HORSES) {
    weight = 1;
  }
  {
    int16_t prod = (int16_t)((int32_t)weight * amount);
    cargo_weights[cargo_index] = prod;
  }
  /* @casm form=inc */ ++cargo_index;
check_collect:
  accumulator = cargo_index;
  if (count > accumulator) goto collect_loop;
  sort_status_panel_entries(count, cargo_weights, cargo_slots);
  cargo_index = 0;
  goto check_draw;
choose_small_cargo_sprite:
  accumulator = PANEL_SMALL_CARGO_SPRITE_BASE;
draw_sprite:
  sprite_base = accumulator;
draw_sprite_call:
  {
    int16_t sprite_id = accumulator + cargo;
    int16_t sprite_record_offset = sprite_id;
    (/* @casm order=rtl form=lea */ panel_draw_sprite_clipped(sprite_id, &panel_surface, x, y, panel_sprite_offset, panel_sprite_segment));
    accumulator = sprite_record_offset;
    sprite_record_offset <<= 1;
    sprite_record_offset += accumulator;
    sprite_record_offset <<= 2;
    accumulator = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)sprite_record_offset + PANEL_SPRITE_WIDTH_OFFSET);
    /* @casm form=inc */ ++accumulator;
    x += accumulator;
    /* @casm form=inc */ ++cargo_index;
  }
check_draw:
  accumulator = cargo_index;
  if (count <= accumulator) goto done;
  saved_record_offset = accumulator;
  accumulator = cargo_slots[saved_record_offset];
  cargo = get_sorted_pos(unit_index, original_cargo_slot = accumulator);
  accumulator = get_nibble(unit_index, original_cargo_slot);
  amount = accumulator;
  if (accumulator < PANEL_FULL_CARGO_AMOUNT) goto choose_small_cargo_sprite;
  accumulator = PANEL_FULL_CARGO_SPRITE_BASE;
  goto draw_sprite;
done:
  return;
}

/* @casm-func addr=0x02D0 seg=0x0000 size=182 cc=far-caller label=ovl_09_thunk_1F82 */
/* Prefer a nation or colony name; otherwise format map coordinates. */
void status_panel_format_location(uint8_t *text, int16_t x, int16_t y, int16_t nation, int16_t allow_nation) {
  int16_t in_bounds = /* @casm form=reset-sp */ check_bounds_2d(x, y);
  if (/* @casm form=or */ in_bounds != 0) goto lookup_terrain;
  if (nation < in_bounds) goto format_unknown;
  {
    uint8_t nation_delta = (uint8_t)nation;
    nation_delta -= (uint8_t)x;
    if (nation_delta != 20) goto format_unknown;
  }
format_nation:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_nation_location_formats[nation]));
done_reset:
  return;
format_unknown:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_unknown_location_format));
  goto done_reset;
lookup_terrain:
  {
    int16_t terrain = /* @casm form=reset-sp */ get_terrain_type_ex(x, y);
    if (terrain == TERRAIN_HIGH_SEAS && allow_nation != 0) goto format_nation;
  }
  {
    int16_t colony_index = /* @casm form=reset-sp */ find_colony_at_coords_validated(x, y);
    current_colony_flag_id = colony_index;
    if (/* @casm form=or */ colony_index < 0) goto format_coordinates;
    colony_index *= COLONY_STRIDE;
    crt_strcpy(text, panel_colony_name_bytes + (uint16_t)colony_index);
    goto done_reset;
  }
format_coordinates:
  (/* @casm form=reset-sp */ ovl_dispatch_5E(text));
  (/* @casm form=reset-sp order=rtl */ append_int_to_buf(text, x));
  (/* @casm form=reset-sp */ ovl_dispatch_52(text));
  (/* @casm form=reset-sp order=rtl */ append_int_to_buf(text, y));
  ovl_dispatch_60(text);
  return;
}

/* @casm-func addr=0x0386 seg=0x0000 size=157 cc=far-caller locals="int16_t profession, int16_t unit_type, int16_t format" label=ovl_09_thunk_22A2 pad-after=1 */
/* Append the profession label appropriate to the unit type. */
void status_panel_append_profession(uint8_t *text, int16_t unit_index, int16_t include_all) {
  int16_t profession;
  int16_t unit_type;
  int16_t format;
  /* @casm loc=cx */ int16_t unit_kind;
  int16_t offset = unit_index * UNIT_STRIDE;
  int16_t profession_value = (int8_t)panel_unit_profession_bytes[offset];
  profession = profession_value;
  unit_kind = panel_unit_type_bytes[offset];
  unit_type = unit_kind;
  if (profession_value == 28) {
    profession = 19;
  }
  format = panel_profession_formats[profession].format;
  if (/* @casm form=or */ unit_kind == 0) goto check_unit_type;
  if (include_all != 0) goto check_unit_type;
  if (/* @casm form=or */ unit_type_check_c(profession) != 0) goto check_unit_type;
  format = -1;
check_unit_type:
  if ((unit_type == UNIT_TYPE_SOLDIER || unit_type == UNIT_TYPE_DRAGOON) &&
      profession == 21) {
    format = alternate_profession_format;
  }
  if (unit_type == PANEL_UNIT_SCOUT && profession == 22) {
    format = unknown_profession_format;
  }
  if (unit_type == PANEL_UNIT_MISSIONARY && profession == 24) {
    format = unknown_profession_format;
  }
  if (format >= 0) {
    panel_append_format(text, format);
  }
  return;
}

/* @casm-func addr=0x0424 seg=0x0000 size=4950 cc=far-caller save-regs=di,si locals="int16_t show_selected_unit, int16_t colony_index, int16_t line_height, uint8_t text[80], uint8_t sorted_slots[16], int16_t unit_chain, int16_t stock_amount, int16_t extra_unit_row, int16_t text_x, int16_t stock_weight_or_sprite_base, int16_t text_y, int16_t resource_type, int16_t destination_x, int16_t village_index, int16_t entry_index, int16_t destination_y, int16_t terrain_type, int16_t land_or_settlement_owner, int16_t movement_thirds, int16_t commodity_type, int16_t detail_x, int16_t sort_scores[16], int16_t stock_icons_drawn, int16_t village_kind, int16_t unit_render_flags, int16_t unit_index, int16_t visible, int16_t movement_points, int16_t order_text_y, uint8_t tile_flags[2], int16_t treasure_hundreds, int16_t mission_or_contact_nation, int16_t unit_sprite_y, int16_t reserved_render_word_1, int16_t reserved_render_word_2" label=ovl_09_thunk_055E */
/* Render the complete status panel. The larger sections retain Borland's
 * original branch order, including the padded jumps and shared call tails. */
void status_panel_render(int16_t present, int16_t alternate_nation) {
  int16_t show_selected_unit;
  int16_t colony_index;
  int16_t line_height;
  uint8_t text[80];
  uint8_t sorted_slots[16];
  int16_t unit_chain;
  int16_t stock_amount;
  int16_t extra_unit_row; /* Original frame word retained for the row-spacing branch. */
  int16_t text_x;
  int16_t stock_weight_or_sprite_base;
  int16_t text_y;
  int16_t resource_type;
  int16_t destination_x;
  int16_t village_index;
  int16_t entry_index;
  int16_t destination_y;
  int16_t terrain_type;
  int16_t land_or_settlement_owner;
  int16_t movement_thirds;
  int16_t commodity_type;
  int16_t detail_x;
  int16_t sort_scores[16];
  int16_t stock_icons_drawn;
  int16_t village_kind;
  int16_t unit_render_flags;
  int16_t unit_index;
  int16_t visible;
  int16_t movement_points;
  int16_t order_text_y;
  uint8_t tile_flags[2];
  int16_t treasure_hundreds;
  int16_t mission_or_contact_nation;
  int16_t unit_sprite_y;
  /* Unused words in the original stack frame; keep their positions. */
  int16_t reserved_render_word_1;
  int16_t reserved_render_word_2;
  int16_t saved_record_offset;
  int16_t ax_value;
  int16_t bx_value;
  /* @casm loc=cx */ int16_t cx_value;
  uint8_t viewer;
  int16_t dx_value;
  uint8_t *cached_order_ptr;
  panel_background_veneer();
  ax_value = find_or_report_unit_at_tile(viewport_target_x, viewport_target_y);
  unit_chain = ax_value;
  (/* @casm order=rtl */ evacuate_units_from_tile(ax_value, 0));
  {
    unit_chain = find_unit_chain_tail_a(unit_chain);
    if ((int16_t)panel_view_nation >= EUROPEAN_NATION_COUNT) goto mark_visible;
    uint8_t flags = screen_read_d(viewport_target_x, viewport_target_y);
    ax_value = flags;
  }
  viewer = (uint8_t)panel_view_nation;
  dx_value = PANEL_NATION_VISIBILITY_BIT;
  dx_value <<= viewer;
  if (((dx_value & ax_value)) != 0) goto mark_visible;
  if (panel_reveal_mode == 0) goto mark_hidden;

mark_visible:
  visible = 1;
  goto draw_header;

mark_hidden:
  visible = 0;

draw_header:
  {
    text_y = PANEL_TEXT_TOP;
    text_x = PANEL_TEXT_LEFT;
    {
      int16_t loaded_value = (uint8_t)panel_font[0];
      /* @casm form=inc */ ++loaded_value;
      line_height = loaded_value;
    }
  }
  {
    text[0] = 0;
    {
      /* @casm loc=bx */ uint16_t season = autumn;
      (/* @casm order=rtl */ panel_append_format(text, panel_season_formats[season]));
    }
    ovl_dispatch_50(text);
    append_int_to_buf(text, year);
    panel_draw_text(text, text_x, text_y);
    ax_value = line_height;
    text_y += ax_value;
    {
      text[0] = 0;
      panel_append_format(text, panel_gold_format);
      int16_t nation = alternate_nation != 0 ? display_lookup_primary_index : panel_view_nation;
      int16_t nation_off = nation * 316;
      (/* @casm order=rtl */ panel_append_treasury_words(
          text,
          *(uint16_t *)(panel_nation_treasury_lo_bytes + nation_off),
          *(uint16_t *)(panel_nation_treasury_hi_bytes + nation_off)));
    }
    ovl_dispatch_50(text);
    ovl_dispatch_50(text);
    panel_append_format(text, panel_header_suffix);
    ovl_dispatch_50(text);
    {
      int16_t nation2;
      if (alternate_nation != 0) {
        nation2 = display_lookup_primary_index;
        /* @casm branch=short pad=nop */ goto header_nation_chosen;
      }
      nation2 = panel_view_nation;

header_nation_chosen: ;
      int16_t nation_off2 = nation2 * 316;
      (/* @casm order=rtl */ append_int_to_buf(text, panel_nation_header_bytes[nation_off2]));
    }
    ovl_dispatch_5C(text);
    panel_draw_text(text, text_x, text_y);
    ax_value = line_height;
    text_y += ax_value;
    if (alternate_nation == 0) goto draw_map_details;
    /* @casm branch=near */ goto draw_footer;
  }

draw_map_details:
  ax_value >>= 1;
  text_y += ax_value;
  {
    int16_t selection = ((uint16_t)panel_unit_selection_mode < 1U);
    show_selected_unit = selection;
  }
  {
    uint8_t owner = Unit[active_unit].owner;
    owner &= NATION_INDEX_MASK;
    if (owner == (uint8_t)panel_view_nation) goto check_selected_unit;
    if (panel_reveal_mode != 0) goto check_selected_unit;
    show_selected_unit = 0;
  }

check_selected_unit:
  if (show_selected_unit != 0) goto draw_selected_unit;
  /* @casm branch=near */ goto draw_cursor_location;

/* Selected unit: sprite, moves remaining, location, profession and orders. */
draw_selected_unit:
  {
    int16_t sprite_y = text_y;
    text_y += 2;
    unit_sprite_y = sprite_y;
    unit_index = active_unit;
    /* @casm loc=dx form=sub-zero */ int16_t flags = 0;
    render_unit_tile(text_x, flags, unit_index, 100, 16, sprite_y);
  }
  {
    int16_t computed = text_x;
    computed += 18;
    detail_x = computed;
    text[0] = 0;
    panel_append_format(text, panel_strength_format);
    ovl_dispatch_50(text);
    ax_value = get_unit_combat_strength(unit_index);
  }
  ax_value = (uint8_t)ax_value;
  cx_value = (uint8_t)Unit[unit_index].moves_spent;
  ax_value -= cx_value;
  movement_points = ax_value;
  if (/* @casm form=or */ ax_value < 0) {
    /* @casm form=sub-zero */ ax_value = 0;
  }
  movement_points = ax_value;
  /* @casm loc=cx */ int16_t divisor = 3;
  movement_thirds = ax_value % divisor;
  ax_value = movement_points / divisor;
  movement_points = ax_value;
  if (/* @casm form=or */ ax_value == 0) {
    if (movement_thirds != ax_value) goto format_fraction;
  }
  append_int_to_buf(text, ax_value);
  if (movement_thirds == 0) goto format_fraction;
  ovl_dispatch_50(text);

format_fraction:
  if (movement_thirds != 0) {
    append_int_to_buf(text, movement_thirds);
    crt_strcat(text, panel_fraction_suffix);
  }
  panel_draw_text(text, detail_x, text_y);
  ax_value = line_height;
  text_y += ax_value;
  text[0] = 0;
  panel_append_format(text, panel_location_format);
  ovl_dispatch_50(text);
  ovl_dispatch_5E(text);
  append_int_to_buf(text, viewport_target_x);
  ovl_dispatch_52(text);
  append_int_to_buf(text, viewport_target_y);
  ovl_dispatch_60(text);
  if ((panel_debug_flags & 32) == 0) goto draw_selected_location;
  if (panel_reveal_mode == 0) {
    if (panel_aux_mode == 0) goto draw_selected_location;
  }
  {
    ovl_dispatch_50(text);
    uint16_t nibble = (uint8_t)screen_read_c_nibble(viewport_target_x, viewport_target_y);
    append_int_to_buf(text, nibble);
  }

draw_selected_location:
  {
    panel_draw_text(text, detail_x, text_y);
    {
      int16_t computed = unit_sprite_y;
      computed += 18;
      text_y = computed;
    }
    text[0] = 0;
    if (panel_reveal_mode == 0) goto format_selected_unit_name;
    if ((panel_debug_flags & 32) == 0) goto format_selected_unit_name;
    append_int_to_buf(text, unit_index);
    ovl_dispatch_50(text);
  }

format_selected_unit_name:
  bx_value = unit_index * UNIT_STRIDE;
  ax_value = bx_value;
  bx_value = /* @casm form=imm8 */ ((uint16_t)panel_unit_owner_bytes[bx_value] & NATION_INDEX_MASK);
  bx_value <<= 1;
  {
    /* @casm loc=cx */ uint8_t *buffer;
    saved_record_offset = ax_value;
    (/* @casm order=rtl */ panel_append_format((buffer = text), *(uint16_t *)((uint8_t *)panel_nation_formats + bx_value)));
  }
  {
    ovl_dispatch_50(text);
    /* @casm loc=bl */ uint8_t unit_type = panel_unit_type_bytes[saved_record_offset];
    int16_t display_offset = unit_type;
    /* @casm form=shift-add */ display_offset *= UNIT_TYPE_PROPS_STRIDE;
    (/* @casm order=rtl */ panel_append_format(text, *(uint16_t *)(panel_unit_display_name_bytes + display_offset)));
    panel_draw_text(text, text_x, text_y);
    ax_value = line_height;
    text_y += ax_value;
    if (/* @casm form=or */ get_colony_owner_status(unit_index) < 0) goto check_selected_tools;
    text[0] = 0;
    panel_profession_veneer(text, unit_index, 1);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    ax_value = line_height;
    text_y += ax_value;
  }

check_selected_tools:
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_type_bytes[bx_value] == 2) {
    text[0] = 0;
    saved_record_offset = bx_value;
    (/* @casm order=rtl */ ovl_dispatch_5E(text));
    (/* @casm order=rtl */ append_int_to_buf(text, (uint8_t)panel_unit_cargo4_bytes[saved_record_offset]));
    ovl_dispatch_50(text);
    panel_append_format(text, panel_tools_format);
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    ax_value = line_height;
    text_y += ax_value;
  }
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_type_bytes[bx_value] == UNIT_TYPE_TREASURE) {
    text[0] = 0;
    saved_record_offset = bx_value;
    (/* @casm order=rtl */ ovl_dispatch_5E(text));
    panel_append_format(text, panel_gold_format);
    ovl_dispatch_50(text);
    ax_value = panel_unit_profession_bytes[saved_record_offset];
    treasure_hundreds = ax_value;
    ax_value *= 100;
    append_int_to_buf(text, ax_value);
    ovl_dispatch_60(text);
    (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
    ax_value = line_height;
    text_y += ax_value;
  }
  text[0] = 0;
  bx_value = unit_index * UNIT_STRIDE;
  {
    /* Unit order byte (DS:314C), followed by goto_x and goto_y. */
    /* @casm loc=ax form=lea */ uint8_t *order_ptr = panel_unit_order_bytes + bx_value;
    uint8_t *order_si = order_ptr;
    cx_value = bx_value;
    /* @casm loc=bl */ uint8_t order_byte = *order_si;
    bx_value = order_byte;
    bx_value <<= 1;
    /* @casm loc=dx */ uint8_t *buffer;
    cached_order_ptr = order_ptr;
    saved_record_offset = cx_value;
    (/* @casm order=rtl */ panel_append_format((buffer = text), *(uint16_t *)((uint8_t *)panel_order_formats + bx_value)));
  }
  ovl_dispatch_50(text);
  if (*cached_order_ptr == 3) {
    panel_location_veneer(
        text,
        panel_unit_goto_x_bytes[saved_record_offset],
        panel_unit_goto_y_bytes[saved_record_offset],
        /* @casm form=imm16 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & NATION_INDEX_MASK),
        1);
    /* @casm branch=short pad=nop */ goto draw_selected_order;
  }
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_order_bytes[bx_value] != 2) goto draw_selected_order;
  saved_record_offset = bx_value;
  ax_value = (/* @casm order=rtl */ get_unit_field15_lo(unit_index));
  /* @casm form=inc */ ++ax_value;
  append_int_to_buf(text, ax_value);
  ovl_dispatch_5E(text);
  panel_location_veneer(
      text,
      panel_unit_goto_x_bytes[saved_record_offset],
      panel_unit_goto_y_bytes[saved_record_offset],
      /* @casm form=imm16 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & NATION_INDEX_MASK),
      1);
  ovl_dispatch_60(text);

draw_selected_order:
  (/* @casm order=rtl */ panel_draw_colored_text(text, text_x, text_y, (uint8_t)panel_dim_color));
  goto advance_detail_line;

/* No selected unit: cursor coordinates and land ownership. */
draw_cursor_location:
  text[0] = 0;
  panel_append_format(text, panel_location_format);
  ovl_dispatch_50(text);
  ovl_dispatch_5E(text);
  append_int_to_buf(text, viewport_target_x);
  ovl_dispatch_52(text);
  append_int_to_buf(text, viewport_target_y);
  ovl_dispatch_60(text);
  if (panel_reveal_mode == 0) {
    if (panel_aux_mode == 0) goto draw_cursor_coordinates;
  }
  {
    ovl_dispatch_50(text);
    uint16_t nibble = (uint8_t)screen_read_c_nibble(viewport_target_x, viewport_target_y);
    append_int_to_buf(text, nibble);
  }

draw_cursor_coordinates:
  panel_draw_text(text, text_x, text_y);
  ax_value = line_height;
  text_y += ax_value;
  if (visible != 0) goto check_land_tile;
  /* @casm branch=near */ goto read_tile_flags;

check_land_tile:
  if (/* @casm form=or */ check_tile_is_ocean(viewport_target_x, viewport_target_y) == 0) goto lookup_land_owner;
  /* @casm branch=near */ goto read_tile_flags;

lookup_land_owner:
  text[0] = 0;
  ax_value = (int8_t)read_visitor_nibble_hi(viewport_target_x, viewport_target_y);
  land_or_settlement_owner = ax_value;
  if (/* @casm form=or */ ax_value < 0) {
    (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_unclaimed_format));
    goto draw_land_owner;
  }
  if (ax_value < EUROPEAN_NATION_COUNT) {
    (/* @casm form=shared-call order=rtl */ crt_strcat(text, panel_get_colony_row_ptr(ax_value)));
    goto draw_land_owner;
  }
  bx_value = ax_value;
  bx_value <<= 1;
  bx_value += ax_value;
  bx_value <<= 1;
  /* BX is the scaled offset into PanelNativeName at DS:0x8CFC. */
  (/* @casm order=rtl */ panel_append_format(text, *(uint16_t *)(panel_native_name_bytes + bx_value)));
  ovl_dispatch_50(text);
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_native_land_format));

draw_land_owner:
  panel_draw_text(text, text_x, text_y);

advance_detail_line:
  ax_value = line_height;
  text_y += ax_value;

read_tile_flags:
  tile_flags[0] = (uint8_t)screen_read_a(viewport_target_x, viewport_target_y);
  if (visible == 0) {
    (/* @casm order=rtl */ panel_label_line_veneer(4, &text_x, &text_y));
    goto check_selected_cargo;
  }
  {
    int16_t value = get_terrain_type_ex(viewport_target_x, viewport_target_y);
    terrain_type = value;
    if (value != TERRAIN_OCEAN) goto draw_terrain_name;
    uint8_t nibble = screen_read_c_nibble(viewport_target_x, viewport_target_y);
    if ((/* @casm form=dec */ --nibble) == 0) goto draw_terrain_name;
    terrain_type = -1;
  }

draw_terrain_name:
  {
    /* @casm loc=cx */ int16_t *x_ptr;
    (/* @casm order=rtl */ panel_font_line_veneer(terrain_type, (x_ptr = &text_x), &text_y));
  }
  if ((tile_flags[0] & 64) == 0) goto check_road_or_river;
  if ((tile_flags[0] & 0x80) != 0) {
    (/* @casm form=shared-call order=rtl */ panel_label_line_veneer(2, &text_x, &text_y));
    /* @casm branch=short pad=nop */ goto check_road_or_river;
  }
  (/* @casm form=shared-call order=rtl */ panel_label_line_veneer(3, &text_x, &text_y));

check_road_or_river:
  if (((screen_read_b(viewport_target_x, viewport_target_y) & TILE_FLAG_ROAD_OR_RIVER)) != 0) {
    text[0] = 0;
    ovl_dispatch_5E(text);
    panel_append_format(text, panel_tile_flag_a_format);
    ovl_dispatch_60(text);
    panel_draw_text(text, text_x, text_y);
    ax_value = line_height;
    text_y += ax_value;
  }
  if (((screen_read_b(viewport_target_x, viewport_target_y) & TILE_FLAG_RIVER_MAJOR)) != 0) {
    text[0] = 0;
    ovl_dispatch_5E(text);
    panel_append_format(text, panel_tile_flag_b_format);
    ovl_dispatch_60(text);
    panel_draw_text(text, text_x, text_y);
    ax_value = line_height;
    text_y += ax_value;
  }
  {
    int16_t resource = get_tile_resource_type(viewport_target_x, viewport_target_y);
    resource_type = resource;
    if ((/* @casm form=inc */ ++resource) == 0) goto check_rumor;
  }
  text[0] = 0;
  ovl_dispatch_5E(text);
  (/* @casm order=rtl */ panel_append_format(text, panel_resource_formats[resource_type]));
  ovl_dispatch_60(text);
  panel_draw_text(text, text_x, text_y);
  ax_value = line_height;
  text_y += ax_value;

check_rumor:
  if (/* @casm form=or */ check_tile_has_rumor(viewport_target_x, viewport_target_y) == 0) goto check_selected_cargo;
  text[0] = 0;
  ovl_dispatch_5E(text);
  panel_append_format(text, panel_rumor_format);
  ovl_dispatch_60(text);
  panel_draw_text(text, text_x, text_y);
  ax_value = line_height;
  text_y += ax_value;

check_selected_cargo:
  {
    int16_t computed = line_height;
    computed >>= 1;
    text_y += computed;
    if (show_selected_unit == 0) goto check_tile_visibility;
    bx_value = active_unit * UNIT_STRIDE;
  }
  ax_value = bx_value;
  bx_value = panel_unit_type_bytes[bx_value];
  cx_value = bx_value;
  bx_value <<= 1;
  bx_value += cx_value;
  bx_value <<= 1;
  bx_value += cx_value;
  bx_value <<= 1;
  if (panel_unit_cargo_cap_bytes[bx_value] == 0) goto check_tile_visibility;
  bx_value = ax_value;
  if (panel_unit_holds_bytes[bx_value] == 0) goto check_tile_visibility;
  {
    text[0] = 0;
    panel_append_format(text, panel_cargo_format);
    {
      int16_t cargo_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
      /* @casm form=inc */ ++cargo_x;
      detail_x = cargo_x;
      panel_cargo_veneer(active_unit, cargo_x, text_y);
    }
    {
      int16_t sprite_height = panel_sprite_metrics->sprite23_height;
      /* @casm form=inc */ ++sprite_height;
      text_y += sprite_height;
    }
  }

check_tile_visibility:
  if (visible != 0) goto lookup_tile_colony;
  /* @casm branch=near */ goto finish_tile_details;

lookup_tile_colony:
  ax_value = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
  colony_index = ax_value;
  if (/* @casm form=or */ ax_value >= 0) goto check_colony_visibility;
  /* @casm branch=near */ goto lookup_village;

check_colony_visibility:
  if (/* @casm form=or */ ovl_03_thunk_1996__far_191F_0996(ax_value, panel_view_nation) != 0) goto draw_colony;
  /* @casm branch=near */ goto lookup_village;

/* Visible colony: name, plus stock icons for its owner or in reveal mode. */
draw_colony:
  {
    select_colony(colony_index);
    {
      int16_t computed = text_x;
      computed += 20;
      detail_x = computed;
    }
    /* @casm form=sub-zero */ land_or_settlement_owner = panel_current_colony_detail->owner;
  }
  {
    int16_t draw_x = text_x;
    /* @casm form=inc */ ++draw_x;
    /* @casm form=inc */ ++draw_x;
    int16_t col_id = colony_index;
    render_colony_tile(text_y, draw_x, col_id, 0, 0, 100, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  }
  {
    (/* @casm order=rtl */ panel_draw_text((uint8_t far *)(/* @casm form=inc */ ((uint8_t *)panel_current_colony_detail + 2)), detail_x, text_y + 10));
    {
      int16_t font_height = (uint8_t)panel_font[0];
      font_height += 17;
      text_y += font_height;
      uint8_t viewer = view_nation;
      if (/* @casm form=dir-rm */ panel_current_colony_detail->owner == viewer) goto collect_colony_stock;
      if (panel_reveal_mode != 0) goto collect_colony_stock;
      /* @casm branch=near */ goto lookup_village;
    }
  }

collect_colony_stock:
  {
    text[0] = 0;
    panel_append_format(text, panel_stock_format);
    {
      /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
      stock_icons_drawn = cleared;
      entry_index = cleared;
    }
    /* @casm branch=short pad=nop */ goto check_stock_scoring;
  }

score_stock_entry:
  {
    uint8_t loaded_byte = (uint8_t)entry_index;
    saved_record_offset = entry_index;
    sorted_slots[saved_record_offset] = loaded_byte;
  }
  {
    int16_t nation_offset = land_or_settlement_owner;
    nation_offset <<= 4;
    int16_t cargo_weight = panel_cargo_weights[(uint16_t)nation_offset + (uint16_t)saved_record_offset];
    cargo_weight <<= 4;
    stock_weight_or_sprite_base = cargo_weight;
    if (saved_record_offset == PANEL_CARGO_MUSKETS) {
      stock_weight_or_sprite_base = 1;
    }
  }
  if (entry_index == PANEL_CARGO_TOOLS) {
    stock_weight_or_sprite_base = 1;
  }
  {
    if (entry_index != PANEL_CARGO_HORSES) goto load_stock_amount;
    {
      saved_record_offset = entry_index;
      saved_record_offset <<= 1;
      struct PanelColonyDetail *colony = panel_current_colony_detail;
      if (*(int16_t *)(((struct PanelColonyDetail *)((uint8_t *)colony + saved_record_offset))->stock_bytes) >= 150) goto load_stock_amount;
    }
    stock_weight_or_sprite_base = 0;
  }

load_stock_amount:
  {
    saved_record_offset = entry_index;
    saved_record_offset <<= 1;
    /* @casm loc=bx */ struct PanelColonyDetail *colony = panel_current_colony_detail;
    ax_value = *(int16_t *)(colony->stock_bytes + saved_record_offset);
    if (ax_value > PANEL_FULL_CARGO_AMOUNT) {
      ax_value = PANEL_FULL_CARGO_AMOUNT;
    }
    ax_value = (int16_t)((int32_t)ax_value * stock_weight_or_sprite_base);
  }
  *(int16_t *)((uint8_t *)sort_scores + saved_record_offset) = ax_value;
  /* @casm form=inc */ ++entry_index;

check_stock_scoring:
  if (entry_index < 16) goto score_stock_entry;
  sort_status_panel_entries(16, sort_scores, sorted_slots);
  entry_index = 15;
  /* @casm branch=short pad=nop */ goto check_stock_display;

previous_stock_entry:
  /* @casm form=dec */ --entry_index;

check_stock_display:
  if (entry_index >= 0) goto load_sorted_stock;
  /* @casm branch=near */ goto finish_stock_icons;

load_sorted_stock:
  {
    saved_record_offset = entry_index;
    int16_t cargo_type = (uint8_t)sorted_slots[saved_record_offset];
    saved_record_offset = cargo_type;
    commodity_type = saved_record_offset;
    saved_record_offset <<= 1;
    /* @casm loc=bx */ struct PanelColonyDetail *colony = panel_current_colony_detail;
    stock_amount = *(int16_t *)(colony->stock_bytes + saved_record_offset);
  }

check_stock_amount:
  {
    if (stock_amount <= 0) goto previous_stock_entry;
    if (stock_icons_drawn >= PANEL_MAX_STOCK_ICONS) goto finish_stock_entry;
    if (stock_icons_drawn != 0) goto choose_stock_sprite;
    int16_t stock_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
    /* @casm form=inc */ ++stock_x;
    detail_x = stock_x;
  }

choose_stock_sprite:
  stock_weight_or_sprite_base = PANEL_SMALL_CARGO_SPRITE_BASE;
  if (stock_amount >= PANEL_FULL_CARGO_AMOUNT) {
    stock_weight_or_sprite_base = PANEL_FULL_CARGO_SPRITE_BASE;
  }
  {
    int16_t sprite_id = stock_weight_or_sprite_base;
    sprite_id += commodity_type;
    saved_record_offset = sprite_id;
    (/* @casm order=rtl form=lea */ panel_draw_sprite_clipped(sprite_id, &panel_surface, detail_x, text_y, panel_sprite_offset, panel_sprite_segment));
  }
  ax_value = saved_record_offset;
  saved_record_offset <<= 1;
  saved_record_offset += ax_value;
  saved_record_offset <<= 2;
  ax_value = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)saved_record_offset + PANEL_SPRITE_WIDTH_OFFSET);
  /* @casm form=inc */ ++ax_value;
  detail_x += ax_value;
  /* @casm form=inc */ ++stock_icons_drawn;

finish_stock_entry:
  stock_amount = 0;
  /* @casm branch=near pad=nop */ goto check_stock_amount;

finish_stock_icons:
  {
    if (stock_icons_drawn == 0) goto check_special_cargo;
    int16_t sprite_height = panel_sprite_metrics->sprite23_height;
    /* @casm form=inc */ ++sprite_height;
    text_y += sprite_height;
  }

check_special_cargo:
  if (panel_reveal_mode != 0) goto draw_special_cargo;
  if (panel_aux_mode >= 0) goto draw_special_cargo;
  /* @casm branch=near */ goto lookup_village;

draw_special_cargo:
  {
    if (panel_current_colony_detail->special_cargo < 0) goto lookup_village;
    text[0] = 0;
    panel_append_format(text, panel_colony_special_format);
    int16_t special_x = (/* @casm order=rtl */ panel_draw_text(text, text_x, /* @casm form=inc */ (text_y + 2)));
    /* @casm form=inc */ ++special_x;
    detail_x = special_x;
    ax_value = (int8_t)panel_current_colony_detail->special_cargo;
    commodity_type = ax_value;
  }
  (/* @casm form=lea */ panel_draw_sprite_clipped((ax_value + PANEL_FULL_CARGO_SPRITE_BASE), &panel_surface, detail_x, text_y, panel_sprite_offset, panel_sprite_segment));
  {
    saved_record_offset = commodity_type;
    int16_t index = saved_record_offset;
    saved_record_offset <<= 1;
    saved_record_offset += index;
    saved_record_offset <<= 2;
  }
  ax_value = *(uint16_t far *)(panel_sprite_bytes + (uint16_t)saved_record_offset + PANEL_SPRITE_23_WIDTH_OFFSET);
  /* @casm form=inc */ ++ax_value;
  detail_x += ax_value;
  ax_value = *(uint16_t far *)(panel_sprite_bytes + PANEL_SPRITE_23_HEIGHT_OFFSET);
  /* @casm form=inc */ ++ax_value;
  text_y += ax_value;

/* Native settlement: tribe, village type, mission and contact details. */
lookup_village:
  ax_value = calc_bonuses_inner_18BE0(viewport_target_x, viewport_target_y);
  village_index = ax_value;
  if (/* @casm form=or */ ax_value >= 0) goto draw_village;
  /* @casm branch=near */ goto check_unit_chain;

draw_village:
  cx_value = text_x;
  cx_value += 20;
  detail_x = cx_value;
  bx_value = ax_value * TRIBE_STRIDE;
  cx_value = panel_village_tribe_bytes[bx_value];
  cx_value -= TRIBE_ID_BASE;
  land_or_settlement_owner = cx_value;
  {
    int16_t draw_x = text_x;
    saved_record_offset = bx_value;
    render_tribe_tile(text_y, draw_x, ax_value, 100, panel_surface.height, panel_surface.stride, panel_surface.offset, panel_surface.segment);
  }
  ax_value = panel_native_records[land_or_settlement_owner].kind;
  village_kind = ax_value;
  ax_value =  ((uint16_t)panel_village_mission_bytes[saved_record_offset] & NATION_INDEX_MASK);
  mission_or_contact_nation = ax_value;
  if ((panel_village_state_bytes[saved_record_offset] & TRIBE_STATE_FLAG_CAPITAL) != 0) {
    village_kind = 4;
  }
  {
    (/* @casm order=rtl */ panel_draw_text(
        find_nth_string_in_buf(*(uint16_t *)((uint8_t *)panel_tribe_names + (/* @casm loc=bx form=shift-add */ (land_or_settlement_owner * 6)))),
        detail_x,
        text_y + 4));
    (/* @casm order=rtl */ panel_draw_text(
        find_nth_string_in_buf(*(uint16_t *)((uint8_t *)panel_village_kinds + (/* @casm loc=bx form=shift-add */ (village_kind * 6)))),
        detail_x,
        text_y + 10));
    {
      int16_t font_height = (uint8_t)panel_font[0];
      font_height += 17;
      text_y += font_height;
      if ((int8_t)Tribe[village_index].mission < 0) goto check_village_contact;
      text[0] = 0;
      ax_value = mission_or_contact_nation;
      if (/* @casm form=dir-rm */ panel_view_nation != ax_value) goto format_mission_nation;
      /* @casm branch=near */ goto check_mission_expert;
    }
  }

format_mission_nation:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, get_type_value_a_cached(ax_value)));

draw_mission_relation:
  ovl_dispatch_50(text);
  panel_append_format(text, panel_native_relation_format);
  panel_draw_text(text, text_x, text_y);
  ax_value = line_height;
  text_y += ax_value;

check_village_contact:
  {
    int16_t found = load_string_pool_inner_18506(village_index, 0);
    mission_or_contact_nation = found;
#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)) && !defined(__CASM__)
    if (/* @casm form=or */ found < 0) goto draw_visited_village_info;
#else
    if (/* @casm form=or */ found < 0) goto check_unit_chain;
#endif
    text[0] = 0;
  }
  {
    /* @casm loc=cx */ uint8_t *buffer = text;
    (/* @casm order=rtl */ panel_append_format(buffer, panel_native_other_format));
  }
  ovl_dispatch_50(text);
  panel_append_format(text, get_type_value_a_cached(mission_or_contact_nation));
  panel_draw_text(text, text_x, text_y);
  ax_value = line_height;
  text_y += ax_value;

#if (defined(COL_PATCH_ALL) || defined(COL_PATCH_VISITED_VILLAGES_INFO)) && !defined(__CASM__)
draw_visited_village_info:
  if (village_index >= 0 && village_index < 72 &&
      (panel_village_state_bytes[saved_record_offset] & 0x80U) != 0U) {
    uint16_t xy = (uint16_t)(((uint16_t)Tribe[village_index].x << 8) | (uint16_t)Tribe[village_index].y);
    uint8_t st = panel_village_state_bytes[saved_record_offset];
    int16_t sk = (col_patch_village_xy[village_index] == xy) ? col_patch_village_skill[village_index] : -1;
    int16_t wt = (col_patch_village_xy[village_index] == xy) ? col_patch_village_wants[village_index] : -1;
    int16_t drew_any = 0;
    if (sk >= 0 && sk < 29 && text_y < 190) {
      uint16_t col_c = ((st & 0x02U) != 0U && (st & 0x04U) == 0U) ? 11U : 14U;
      panel_draw_colored_text(
          find_nth_string_in_buf((uint16_t)panel_profession_formats[sk].format),
          text_x, text_y, col_c);
      text_y += line_height;
      drew_any = 1;
    }
    if (wt >= 0 && wt < 16 && text_y < 190) {
      uint16_t cid = *(uint16_t *)(void *)(g_dos_ds + 0x97C0U + (uint16_t)wt * 2U);
      uint8_t *cname = find_nth_string_in_buf(cid);
      text[0] = 'W'; text[1] = 'a'; text[2] = 'n'; text[3] = 't';
      text[4] = 's'; text[5] = ':'; text[6] = ' '; text[7] = 0;
      if (cname) crt_strcat(text, cname);
      panel_draw_colored_text(text, text_x, text_y, 14U);
      text_y += line_height;
      drew_any = 1;
    }
    if (!drew_any && text_y < 190) {
      text[0] = 'V'; text[1] = 'i'; text[2] = 's'; text[3] = 'i';
      text[4] = 't'; text[5] = 'e'; text[6] = 'd'; text[7] = 0;
      panel_draw_colored_text(text, text_x, text_y, 14U);
      text_y += line_height;
    }
  }
#endif

/* Draw the remaining friendly units or a visible foreign unit. */
check_unit_chain:
  detail_x = text_x;
  if (unit_chain >= 0) goto check_chain_owner;
  /* @casm branch=near */ goto finish_tile_details;

check_chain_owner:
  {
    uint8_t owner = Unit[unit_chain].owner;
    owner &= NATION_INDEX_MASK;
    if (owner == (uint8_t)panel_view_nation) goto start_friendly_units;
    if (panel_reveal_mode != 0) goto start_friendly_units;
    /* @casm branch=near */ goto check_foreign_visibility;
  }

start_friendly_units:
  extra_unit_row = 0;
  ax_value = unit_chain;
  goto check_next_unit;

check_mission_expert:
  if ((Tribe[village_index].mission & VILLAGE_MISSION_EXPERT_FLAG) != 0) goto format_expert_mission;
  /* @casm branch=near */ goto format_mission_nation;

format_expert_mission:
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, unknown_profession_format));
  /* @casm branch=near pad=nop */ goto draw_mission_relation;

draw_friendly_unit:
  {
    /* @casm loc=dx form=sub-zero */ int16_t cleared = 0;
    unit_render_flags = cleared;
    int16_t unit_arg = unit_index;
    render_unit_tile(detail_x, cleared, unit_arg, 100, 16, text_y);
  }
  detail_x += 18;
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_type_bytes[bx_value] == PANEL_UNIT_PIONEER) {
    text[0] = 0;
    if (panel_unit_profession_bytes[bx_value] == 20) {
      panel_append_format(text, unknown_profession_format);
      ovl_dispatch_50(text);
    }
    (/* @casm order=rtl */ append_int_to_buf(text, (uint8_t)Unit[unit_index].cargo_hold_5));
    ovl_dispatch_50(text);
    (/* @casm form=shared-call order=rtl */ panel_append_format(text, panel_tools_format));
    goto draw_unit_description;
  }
  if (/* @casm form=or */ get_colony_owner_status(unit_index) >= 0) {
    text[0] = 0;
    (/* @casm form=shared-call order=rtl */ panel_profession_veneer(text, unit_index, 0));
    goto finish_unit_description;
  }
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_type_bytes[bx_value] != UNIT_TYPE_TREASURE) goto check_unit_cargo;
  text[0] = 0;
  saved_record_offset = bx_value;
  (/* @casm order=rtl */ panel_append_format(text, panel_gold_format));
  ovl_dispatch_50(text);
  ax_value = (uint16_t)(uint8_t)100 * panel_unit_profession_bytes[saved_record_offset];
  (/* @casm form=shared-call order=rtl */ append_int_to_buf(text, ax_value));

finish_unit_description:
  goto draw_unit_description;

check_unit_cargo:
  bx_value = unit_index * UNIT_STRIDE;
  ax_value = bx_value;
  bx_value = panel_unit_type_bytes[bx_value];
  cx_value = bx_value;
  bx_value <<= 1;
  bx_value += cx_value;
  bx_value <<= 1;
  bx_value += cx_value;
  bx_value <<= 1;
  if (panel_unit_cargo_cap_bytes[bx_value] == 0) goto format_unit_type;
  bx_value = ax_value;
  if (panel_unit_holds_bytes[bx_value] == 0) goto format_unit_type;
  panel_cargo_veneer(unit_index, detail_x, text_y);
  /* @casm branch=short pad=nop */ goto format_unit_order;

format_unit_type:
  {
    text[0] = 0;
    /* @casm loc=bl */ uint8_t unit_type = Unit[unit_index].type;
    bx_value = unit_type;
    /* @casm form=shift-add */ bx_value *= UNIT_TYPE_PROPS_STRIDE;
  }
  (/* @casm form=shared-call order=rtl */ panel_append_format(text, *(uint16_t *)(panel_unit_display_name_bytes + bx_value)));

draw_unit_description:
  (/* @casm order=rtl */ panel_draw_colored_text(text, detail_x, (text_y + 4), (uint8_t)panel_dim_color));

format_unit_order:
  {
    int16_t footer_space = (uint8_t)panel_font[0];
    footer_space -= text_y;
    footer_space = -footer_space;
    footer_space += 16;
    order_text_y = footer_space;
    bx_value = unit_index * UNIT_STRIDE;
    ax_value = panel_unit_goto_x_bytes[bx_value];
    destination_x = ax_value;
    ax_value = panel_unit_goto_y_bytes[bx_value];
    destination_y = ax_value;
  }
  /* @casm form=dir-rm */ text[0] = 0;
  if (panel_reveal_mode != 0 && (panel_debug_flags & 32) != 0) {
    append_int_to_buf(text, unit_index);
    ovl_dispatch_50(text);
  }
  bx_value = unit_index * UNIT_STRIDE;
  if (panel_unit_order_bytes[bx_value] != 3 && panel_unit_order_bytes[bx_value] != 11 && panel_unit_order_bytes[bx_value] != 12) {
    if (panel_unit_order_bytes[bx_value] != 2) goto format_unit_order_name;
  }
  (/* @casm order=rtl */ panel_location_veneer(text, destination_x, destination_y, /* @casm form=imm16 */ ((uint16_t)Unit[unit_index].owner & NATION_INDEX_MASK), 1));
  goto check_route_turns;

format_unit_order_name:
  {
    /* @casm loc=bl */ uint8_t unit_order = Unit[unit_index].order;
    /* @casm loc=bx form=sub-zero */ int16_t order_idx = unit_order;
    (/* @casm order=rtl */ panel_append_format(text, panel_order_formats[order_idx]));
  }

check_route_turns:
  if (Unit[unit_index].order == 2) {
    ovl_dispatch_50(text);
    ovl_dispatch_5E(text);
    ax_value = get_unit_field15_lo(unit_index);
    /* @casm form=inc */ ++ax_value;
    append_int_to_buf(text, ax_value);
    ovl_dispatch_60(text);
  }
  (/* @casm order=rtl */ panel_draw_colored_text(text, detail_x, order_text_y, (uint8_t)panel_dim_color));
  detail_x = text_x;
  text_y += 18;

next_unit:
  ax_value = get_unit_next_link(unit_index);

check_next_unit:
  unit_index = ax_value;
  if (/* @casm form=or */ ax_value < 0) goto finish_friendly_units;
  {
    if (panel_unit_selection_mode == 1) goto check_panel_space;
    {
      int16_t comparison_value = active_unit;
      if (unit_index == comparison_value) goto next_unit;
    }
  }

check_panel_space:
  if (text_y >= 184) goto draw_overflow;
  /* @casm branch=near */ goto draw_friendly_unit;

draw_overflow:
  (/* @casm order=rtl */ panel_draw_text(find_nth_string_in_buf(panel_overflow_format), text_x, text_y));

finish_friendly_units:
  if (extra_unit_row != 0) goto advance_extra_unit_row;
  /* @casm branch=near */ goto finish_tile_details;

advance_extra_unit_row:
  /* @casm branch=near pad=nop */ goto advance_unit_row;

check_foreign_visibility:
  bx_value = unit_chain * UNIT_STRIDE;
  ax_value = panel_unit_owner_bytes[bx_value];
  viewer = (uint8_t)panel_view_nation;
  dx_value = PANEL_NATION_VISIBILITY_BIT;
  dx_value <<= viewer;
  if (((dx_value & ax_value)) != 0) goto draw_foreign_unit;
  /* @casm branch=near */ goto finish_tile_details;

draw_foreign_unit:
  {
    int16_t flags = 160;
    unit_render_flags = flags;
    int16_t unit_arg = unit_chain;
    saved_record_offset = bx_value;
    render_unit_tile(detail_x, flags, unit_arg, 100, 16, text_y);
  }
  detail_x += 18;
  unit_index = unit_chain;
  cx_value = /* @casm form=imm8 */ ((uint16_t)panel_unit_owner_bytes[saved_record_offset] & NATION_INDEX_MASK);
  land_or_settlement_owner = cx_value;
  text[0] = 0;
  if (panel_unit_type_bytes[saved_record_offset] != UNIT_TYPE_PRIVATEER) {
    panel_append_format(text, get_type_value_b_cached(cx_value));
    (/* @casm order=rtl */ panel_draw_text(text, detail_x, (text_y + 4)));
  }
  (/* @casm order=rtl */ panel_draw_text(
      find_nth_string_in_buf(*(uint16_t *)(panel_unit_display_name_bytes + (/* @casm loc=bx form=shift-add */ ((uint16_t)panel_unit_type_bytes[(unit_index * UNIT_STRIDE)] * UNIT_TYPE_PROPS_STRIDE)))),
      detail_x,
      text_y + 10));

advance_unit_row:
  text_y += 18;

finish_tile_details:
  ax_value = line_height;
  text_y += ax_value;
  if ((panel_show_native_stats & 1) != 0) goto start_native_stats;
  /* @casm branch=near */ goto draw_footer;

start_native_stats:
  entry_index = 0;

  do {
    colony_set_current(entry_index);
    if ((panel_native_records[entry_index].flags & 0x80) == 0) {
      text[0] = 0;
      panel_append_format(text, get_type_value_a_cached(panel_current_native));
      ovl_dispatch_50(text);
      (/* @casm order=rtl */ append_int_to_buf(text, get_2d_table_word(entry_index, panel_view_nation)));
      panel_draw_text(text, text_x, text_y);
      ax_value = line_height;
      text_y += ax_value;
    }
    /* @casm form=inc */ ++entry_index;
  } while (entry_index < 8);

/* Position the footer after the details without running off-screen. */
draw_footer:
  if (panel_show_footer != 0) {
    ax_value = (uint8_t)panel_font[0];
    ax_value -= 198;
    ax_value = -ax_value;
    if (ax_value > text_y) {
      ax_value = text_y;
    }
    text_y = ax_value;
    panel_footer_y = ax_value;
    panel_footer_veneer(0);
  }
  if (present != 0) {
    panel_present_veneer();
  }
  return;
}

/* Relocated VROOMM tail veneers and module-end zero fill. */
/* @casm-thunk target=0x181f:0xe46 label=panel_footer_thunk */
/* @casm-thunk target=0x191f:0xf82 label=panel_location_thunk */
/* @casm-thunk target=0x1a1f:0x28a label=panel_cargo_thunk */
/* @casm-thunk target=0x1a1f:0x296 label=panel_background_thunk */
/* @casm-thunk target=0x1a1f:0x2a2 label=panel_profession_thunk */
/* @casm-thunk target=0x1a1f:0x2ae label=panel_present_thunk */
/* @casm-thunk target=0x1a1f:0x2ba label=panel_font_line_thunk */
/* @casm-thunk target=0x1a1f:0x2c6 label=panel_label_line_thunk */
/* @casm-pad bytes=14 byte=0x00 */
