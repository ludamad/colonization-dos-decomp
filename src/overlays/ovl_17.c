/* Readable standalone C89 source for ovl_17.c (combat comparison dialog).
 * Verified 100% byte-identical against VICEROY.EXE via CASM v2. */

#include "overlay_stubs.h"
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

enum Ovl17Const {
  OVL17_ROW_HEIGHT = 20,
  OVL17_DIALOG_PADDING_Y = 6,
  OVL17_SCREEN_MID_Y = 100,
  OVL17_WINDOW_LEFT = 53,
  OVL17_DIALOG_WIDTH = 214,
  OVL17_CONTENT_LEFT = 56,
  OVL17_HEADING_WIDTH = 208,
  OVL17_CONTENT_PAD_Y = 3,
  OVL17_TEXT_BASELINE_OFFSET = 6,
  OVL17_VALUE_COL_OFFSET = 80,
  OVL17_RIGHT_COL_OFFSET = 104,
  OVL17_LEFT_COL_DELTA = -102,
  OVL17_UNIT_ICON_ADVANCE = 17,
  OVL17_MUSKET_ICON_ADVANCE = 8,
  OVL17_BOMBARD_ICON_ADVANCE = 16,
  OVL17_TERRAIN_ICON_ADVANCE = 17,
  OVL17_SETTLEMENT_ICON_ADVANCE = 20,
  OVL17_MUSKET_SPRITE_ID = 38,
  OVL17_SPRITE_SCALE_FULL = 100,
  OVL17_PASS_COUNT = 2,
  OVL17_MOD0_ATTACK_BONUS = 0x01,
  OVL17_MOD0_VETERAN = 0x02,
  OVL17_MOD0_CARGO_PENALTY = 0x04,
  OVL17_MOD0_TRIBE_DEFENSE = 0x08,
  OVL17_MOD0_TRIBE_STRONG = 0x10,
  OVL17_MOD0_TRIBE_CAPITAL = 0x20,
  OVL17_MOD0_COLONY_DEFENSE = 0x40,
  OVL17_MOD0_TERRAIN_BONUS = 0x80,
  OVL17_MOD0_CLEAR_TERRAIN = 0x7F,
  OVL17_MOD1_FATIGUE_LIGHT = 0x01,
  OVL17_MOD1_PROFESSION_BASE = 0x02,
  OVL17_MOD1_MUSKETS = 0x04,
  OVL17_MOD1_ARTILLERY_OPEN = 0x08,
  OVL17_MOD1_SPAIN_BONUS = 0x10,
  OVL17_MOD1_FORTIFIED = 0x20,
  OVL17_MOD1_DRAKE_BONUS = 0x40,
  OVL17_MOD1_BOMBARD = 0x80,
  OVL17_EXTRA0_ARTILLERY_RAID = 0x01,
  OVL17_EXTRA0_TORY_UNREST = 0x02,
  OVL17_EXTRA0_REBEL_UNREST = 0x04,
  OVL17_EXTRA0_FATIGUE_HEAVY = 0x08,
  OVL17_OPT_SHOW_TOTALS = 0x20,
  OVL17_COLONY_BOMBARD_FLAG = 0x40,
  OVL17_PROF_VETERAN_SOLDIER = 21,
  OVL17_PCT_TERRAIN_STEP = 25,
  OVL17_PCT_FATIGUE_LIGHT = 33,
  OVL17_PCT_STANDARD_BONUS = 50,
  OVL17_PCT_FATIGUE_HEAVY = 66,
  OVL17_PCT_ARTILLERY_OPEN = 75,
  OVL17_PCT_FULL = 100
};

/* Resource IDs resolved from the NUL-delimited string buffer at DS:2D42. */
/* @casm-mem addr=0x2E50 */
extern uint16_t combat_analysis_title;
/* @casm-mem addr=0x97DE */
extern uint16_t muskets_label;
/* @casm-mem addr=0x2E3C */
extern uint16_t veteran_label;
/* @casm-mem addr=0x2E36 */
extern uint16_t cargo_label;
/* @casm-mem addr=0x2E52 */
extern uint16_t fatigue_label;
/* @casm-mem addr=0x2E54 */
extern uint16_t attack_bonus_label;
/* @casm-mem addr=0x2E8A */
extern uint16_t bombard_label;
/* @casm-mem addr=0x2EC2 */
extern uint16_t tory_unrest_label;
/* @casm-mem addr=0x2EC4 */
extern uint16_t rebel_unrest_label;
/* @casm-mem addr=0x2E56 */
extern uint16_t ambush_label;
/* @casm-mem addr=0x2E58 */
extern uint16_t terrain_label;
/* @casm-mem addr=0x2E5A */
extern uint16_t colony_label;
/* @casm-mem addr=0x964C */
extern uint16_t capital_label;
/* @casm-mem addr=0x2E62 */
extern uint16_t artillery_open_label;
/* @casm-mem addr=0x2EBC */
extern uint16_t artillery_raid_label;
/* @casm-mem addr=0x2E5C */
extern uint16_t fortified_label;
/* @casm-mem addr=0x2E5E */
extern uint16_t spain_bonus_label;
/* @casm-mem addr=0x2E6E */
extern uint16_t drake_label;

/* Combat comparison inputs, tables, and renderer state in DS. */
/* @casm-mem addr=0x0830 */
extern uint8_t comparison_foreground;
/* @casm-mem addr=0x0831 */
extern uint8_t comparison_value_color;
/* @casm-mem addr=0x8D06 */
extern int16_t base_firepower_by_side[2];
/* @casm-mem addr=0x8D00 */
extern uint8_t combat_flags_bytes[];
/* @casm-mem addr=0xA156 */
extern uint8_t combat_extra_flags_bytes[];
/* @casm-mem addr=0x8D02 */
extern uint8_t defender_modifier_low;
/* @casm-mem addr=0x5383 */
extern uint8_t combat_analysis_options;
/* @casm-mem addr=0x532E */
extern uint8_t bombard_sprite;
/* @casm-mem addr=0x52CC */
extern uint8_t alternate_bombard_sprite;
/* @casm-mem addr=0x083E */
extern uint16_t sprite_data_offset;
/* @casm-mem addr=0x0840 */
extern uint16_t sprite_data_segment;
/* @casm-mem addr=0x2DA8 */
extern uint16_t comparison_surface;
/* @casm-mem addr=0x2DAC */
extern uint16_t comparison_surface_offset;
/* @casm-mem addr=0x2DAE */
extern uint16_t comparison_surface_segment;
/* @casm-mem addr=0x839E */
extern uint16_t terrain_source_height;
/* @casm-mem addr=0x83A0 */
extern uint16_t terrain_source_stride;
/* @casm-mem addr=0x83A2 */
extern uint16_t terrain_source_offset;
/* @casm-mem addr=0x83A4 */
extern uint16_t terrain_source_segment;
/* @casm-mem addr=0x5AD4 */
extern uint16_t tile_pixel_width;
/* @casm-mem addr=0x8326 */
extern uint16_t tile_pixel_height;
/* @casm-mem addr=0x832A */
extern int16_t viewport_tile_x_adjust;
/* @casm-mem addr=0x832C */
extern int16_t viewport_tile_y_adjust;
/* @casm-mem addr=0x3146 */
extern uint8_t ovl17_unit_type_by_offset[];
/* @casm-mem addr=0x3150 */
extern uint8_t ovl17_unit_holds_by_offset[];
/* @casm-mem addr=0x2F77 */
extern uint8_t ovl17_terrain_bonus_by_offset[];
/* @casm-mem addr=0x5230 */
extern uint8_t ovl17_unit_name_table[];
/* @casm-mem addr=0x8F82 */
extern uint8_t ovl17_building_name_table[];
/* @casm-mem addr=0x8D4E */
extern uint8_t *ovl17_current_tribe_row;
/* @casm-mem addr=0x9634 */
extern uint8_t ovl17_tribe_name_table[];

/* Resident string-formatting and rendering stubs. */
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void append_combat_label(uint8_t *destination, uint16_t resource_id);
/* @casm-stub addr=0x181F:0x0146 cc=far-caller */
extern uint8_t *append_plus(uint8_t *destination);
/* @casm-stub addr=0x181F:0x015A cc=far-caller */
extern uint8_t *append_minus(uint8_t *destination);
/* @casm-stub addr=0x181F:0x010A cc=far-caller */
extern uint8_t *append_percent(uint8_t *destination);
/* @casm-stub addr=0x181F:0x01BE cc=far-caller */
extern uint8_t *append_colon(uint8_t *destination);
/* @casm-stub addr=0x181F:0x0178 cc=far-caller */
extern uint8_t *append_space(uint8_t *destination);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t draw_combat_label(uint8_t __far *text, int16_t x, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x0150 cc=far-caller */
extern int16_t draw_combat_value(uint8_t __far *text, int16_t x, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void draw_combat_heading(uint8_t __far *text, int16_t x, uint16_t width, int16_t y, uint16_t color);
/* @casm-stub addr=0x1A1F:0x0710 cc=far-caller */
extern void draw_combat_window(uint16_t descriptor_offset, uint16_t descriptor_segment, int16_t x, int16_t y, uint16_t width, uint16_t height);
/* @casm-stub addr=0x181F:0x02A8 cc=far-callee reg-args=ax,dx,bx */
extern void render_comparison_colony(int16_t colony_index, int16_t tile_x, int16_t tile_y, int16_t name_flag, int16_t population_flag, int16_t scale_pct, uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x181F:0x02B2 cc=far-callee reg-args=ax,dx,bx */
extern void render_comparison_tribe(int16_t tribe_index, int16_t tile_x, int16_t tile_y, int16_t scale_pct, uint16_t surface_height, uint16_t surface_stride, uint16_t surface_offset, uint16_t surface_segment);
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=bx,ax,dx */
extern void render_comparison_unit(int16_t x, int16_t unit, int16_t flags, int16_t scale, int16_t surface, int16_t y);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void draw_comparison_sprite(uint16_t sprite, uint16_t *surface, int16_t x, int16_t y, uint16_t offset, uint16_t segment);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void restore_comparison_clip(int16_t x, int16_t y, int16_t mode, int16_t height, int16_t width, int16_t flag);

static inline void ovl17_draw_modifier_row(uint8_t *label_buf, uint8_t *value_buf, int16_t label_x, int16_t col_x, int16_t y) {
  /* @casm loc=si */ int16_t baseline_y;
  {
    /* @casm loc=ax */ int16_t draw_y;
    /* @casm loc=cx */ uint8_t *label_address = label_buf;
    (/* @casm order=rtl */ draw_combat_label(dos_make_far_ptr(dos_get_ss(), (uint16_t)label_address), label_x, (baseline_y = (draw_y = y + OVL17_TEXT_BASELINE_OFFSET)), (uint16_t)comparison_foreground));
  }
  (/* @casm order=rtl */ draw_combat_value(value_buf, col_x + OVL17_VALUE_COL_OFFSET, baseline_y, (uint16_t)comparison_value_color));
}

/* Combat Analysis dialog: pass 0 counts visible modifier rows for each
 * combatant; pass 1 sizes the dialog to the taller column and draws both
 * columns, then restores the clip, waits for input, and redraws the map. */
/* @casm-func addr=0x0000 seg=0x0000 size=4371 cc=far-caller save-regs=si locals="row_value, dialog_x, dialog_y, bonus_factor, row_start_y, column_x, row_y, window_left, use_default_sprite, int16_t row_counts[2], side, dialog_top, drawing_pass, uint8_t label_text[80], dialog_width, terrain_type, dialog_height, text_x, uint8_t modifiers[2], unit_index, uint8_t value_text[80], participant_nation, uint8_t extras[2]" label=ovl_17_thunk_2704 */
void show_combat_comparison(int16_t first_unit, int16_t second_unit, int16_t context_a, int16_t context_b, int16_t target_x, int16_t target_y, int16_t first_nation, int16_t second_nation, int16_t colony_index, int16_t tribe_index, int16_t first_total, int16_t second_total, int16_t combined_total) {
  /* @casm frame=enter save=si */
  int16_t row_value;
  int16_t dialog_x;
  int16_t dialog_y;
  int16_t bonus_factor;
  int16_t row_start_y;
  int16_t column_x;
  int16_t row_y;
  int16_t window_left;
  int16_t use_default_sprite;
  int16_t row_counts[2];
  int16_t side;
  int16_t dialog_top;
  int16_t drawing_pass;
  uint8_t label_text[80];
  int16_t dialog_width;
  int16_t terrain_type;
  int16_t dialog_height;
  int16_t text_x;
  uint8_t modifiers[2];
  int16_t unit_index;
  uint8_t value_text[80];
  int16_t participant_nation;
  uint8_t extras[2];
  /* @casm loc=si */ int16_t saved_position;
  /* @casm loc=ax */ int16_t pending_value;
  /* @casm loc=bx */ int16_t pending_index;

  if (colony_index >= 0) select_colony(colony_index);
  if (tribe_index >= 0) set_colony_by_route(tribe_index);

  {
    /* @casm loc=ax form=sub-zero */ int16_t cleared = 0;
    dialog_x = cleared;
    dialog_y = cleared;
    row_counts[0] = cleared;
    row_counts[1] = cleared;
    drawing_pass = cleared;
    /* @casm branch=near pad=nop */ goto check_pass;
  }

render_dialog_frame:
  {
    /* @casm loc=ax */ int16_t rows = row_counts[1];
    if (rows < row_counts[0]) rows = row_counts[0];
    rows *= OVL17_ROW_HEIGHT;
    rows += OVL17_DIALOG_PADDING_Y;
    dialog_height = rows;
    /* @casm loc=cx */ int16_t height = rows;
    rows >>= 1;
    rows -= OVL17_SCREEN_MID_Y;
    rows = -rows;
    dialog_top = rows;
    saved_position = rows;
    {
      /* @casm loc=cx */ int16_t win_l = OVL17_WINDOW_LEFT;
      window_left = win_l;
      /* @casm loc=cx */ int16_t win_w = OVL17_DIALOG_WIDTH;
      dialog_width = win_w;
      (/* @casm order=rtl */ draw_combat_window(0, 0, win_l, rows, win_w, height));
    }
    {
      /* @casm loc=ax form=lea */ int16_t origin_y = saved_position + OVL17_CONTENT_PAD_Y;
      dialog_y = origin_y;
      /* @casm loc=cx */ int16_t fg = (uint8_t)comparison_foreground;
      /* @casm loc=cx */ int16_t heading_y;
      (/* @casm order=rtl */ draw_combat_heading(find_nth_string_in_buf(combat_analysis_title), (column_x = dialog_x = OVL17_CONTENT_LEFT), OVL17_HEADING_WIDTH, /* @casm form=imm16 */ ((saved_position = (heading_y = origin_y)) + OVL17_TEXT_BASELINE_OFFSET), fg));
    }
    /* @casm loc=ax form=lea */ int16_t first_row = saved_position + OVL17_ROW_HEIGHT;
    row_y = first_row;
  }

start_sides:
  row_start_y = row_y;
  side = 0;
  /* @casm branch=near */ goto check_side;

select_second_unit:
  pending_value = second_unit;

begin_side_rows:
  unit_index = pending_value;
  if (side != 0) goto select_second_nation;
  pending_value = first_nation;
  /* @casm branch=short pad=nop */ goto store_side_nation;
select_second_nation:
  pending_value = second_nation;
store_side_nation:
  participant_nation = pending_value;
  pending_value = column_x;
  text_x = pending_value;
  if (drawing_pass != 0) {
    (/* @casm order=rtl */ render_comparison_unit(pending_value, unit_index, 0, OVL17_SPRITE_SCALE_FULL, 0, row_y));
  }

  /* Base unit or profession firepower row. */
  text_x += OVL17_UNIT_ICON_ADVANCE;
  if ((modifiers[1] & OVL17_MOD1_PROFESSION_BASE) == 0) goto use_unit_type_name;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, get_unit_table_a((int8_t)Unit[unit_index].profession));
  row_value = 1;
  goto format_base_row;

use_unit_type_name:
  label_text[0] = ASCII_NUL;
  {
    /* @casm loc=bl */ uint8_t raw_unit_type = Unit[unit_index].type;
    /* @casm loc=bx */ int16_t unit_type = raw_unit_type;
    /* @casm form=shift-add */ unit_type *= UNIT_TYPE_PROPS_STRIDE;
    (/* @casm order=rtl */ append_combat_label(label_text, *(uint16_t *)(ovl17_unit_name_table + (uint16_t)unit_type)));
  }
  row_value = base_firepower_by_side[side];

format_base_row:
  value_text[0] = ASCII_NUL;
  append_int_to_buf(value_text, row_value);
  if (drawing_pass == 0) goto count_base_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_muskets_row;
count_base_row:
  /* @casm form=inc */ ++row_counts[side];

check_muskets_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_MUSKETS) == 0) goto check_veteran_row;
  if (drawing_pass != 0) {
    (/* @casm order=rtl */ draw_comparison_sprite(OVL17_MUSKET_SPRITE_ID, /* @casm form=lea */ &comparison_surface, text_x, /* @casm form=inc */ (row_y + 2), sprite_data_offset, sprite_data_segment));
  }
  text_x += OVL17_MUSKET_ICON_ADVANCE;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, muskets_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, 1);
  if (drawing_pass == 0) goto count_muskets_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_veteran_row;
count_muskets_row:
  /* @casm form=inc */ ++row_counts[side];

check_veteran_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_VETERAN) == 0) goto check_cargo_row;
  {
    /* @casm loc=bx form=imul */ int16_t scaled = unit_index * UNIT_STRIDE;
    if (ovl17_unit_type_by_offset[(uint16_t)scaled] == UNIT_TYPE_SOLDIER) goto check_veteran_prof;
    if (ovl17_unit_type_by_offset[(uint16_t)scaled] == UNIT_TYPE_DRAGOON) goto check_veteran_prof;
  }
  /* @casm branch=near */ goto check_cargo_row;
check_veteran_prof:
  if (Unit[unit_index].profession == OVL17_PROF_VETERAN_SOLDIER) goto emit_veteran_row;
  /* @casm branch=near */ goto check_cargo_row;
emit_veteran_row:
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, veteran_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_veteran_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_cargo_row;
count_veteran_row:
  /* @casm form=inc */ ++row_counts[side];

check_cargo_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_CARGO_PENALTY) == 0) goto check_fatigue_light_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, cargo_label);
  append_colon(label_text);
  append_space(label_text);
  {
    /* @casm form=imul */ pending_index = unit_index * UNIT_STRIDE;
    /* @casm loc=ax */ int16_t holds = ovl17_unit_holds_by_offset[(uint16_t)pending_index];
    saved_position = pending_index;
    (/* @casm order=rtl */ append_int_to_buf(label_text, holds));
  }
  value_text[0] = ASCII_NUL;
  ovl_dispatch_68(value_text);
  (/* @casm order=rtl */ append_int_to_buf(value_text, (int16_t)((uint8_t)OVL17_PCT_FULL * ovl17_unit_holds_by_offset[(uint16_t)saved_position]) >> 3));
  ovl_dispatch_5C(value_text);
  if (drawing_pass == 0) goto count_cargo_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_fatigue_light_row;
count_cargo_row:
  /* @casm form=inc */ ++row_counts[side];

check_fatigue_light_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_FATIGUE_LIGHT) == 0) goto check_fatigue_heavy_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, fatigue_label);
  value_text[0] = ASCII_NUL;
  append_minus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_FATIGUE_LIGHT);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_fatigue_light_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_fatigue_heavy_row;
count_fatigue_light_row:
  /* @casm form=inc */ ++row_counts[side];

check_fatigue_heavy_row:
  /* @casm branch=near */ if ((extras[0] & OVL17_EXTRA0_FATIGUE_HEAVY) == 0) goto check_attack_bonus_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, fatigue_label);
  value_text[0] = ASCII_NUL;
  append_minus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_FATIGUE_HEAVY);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_fatigue_heavy_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_attack_bonus_row;
count_fatigue_heavy_row:
  /* @casm form=inc */ ++row_counts[side];

check_attack_bonus_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_ATTACK_BONUS) == 0) goto check_bombard_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, attack_bonus_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_attack_bonus_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_bombard_row;
count_attack_bonus_row:
  /* @casm form=inc */ ++row_counts[side];

check_bombard_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_BOMBARD) == 0) goto check_tory_unrest_row;
  {
    /* @casm loc=ax */ int16_t found;
    use_default_sprite = 1;
    found = find_colony_at_coords_validated(target_x, target_y);
    colony_index = found;
    if (/* @casm form=or */ found < 0) goto draw_bombard_icon;
    if ((Colony[found].production_bonus_flags & OVL17_COLONY_BOMBARD_FLAG) != 0) goto draw_bombard_icon;
    use_default_sprite = 0;
  }
draw_bombard_icon:
  if (drawing_pass == 0) goto format_bombard_row;
  if (use_default_sprite == 0) goto draw_alt_bombard_icon;
  (/* @casm form=shared-call order=rtl */ draw_comparison_sprite((uint16_t)bombard_sprite, /* @casm form=lea */ &comparison_surface, text_x, row_y, sprite_data_offset, sprite_data_segment));
  /* @casm branch=short pad=nop */ goto format_bombard_row;
draw_alt_bombard_icon:
  (/* @casm form=shared-call order=rtl */ draw_comparison_sprite((uint16_t)alternate_bombard_sprite, /* @casm form=lea */ &comparison_surface, text_x, row_y, sprite_data_offset, sprite_data_segment));
format_bombard_row:
  text_x += OVL17_BOMBARD_ICON_ADVANCE;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, bombard_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_bombard_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_tory_unrest_row;
count_bombard_row:
  /* @casm form=inc */ ++row_counts[side];

check_tory_unrest_row:
  /* @casm branch=near */ if ((extras[0] & OVL17_EXTRA0_TORY_UNREST) == 0) goto check_rebel_unrest_row;
  {
    /* @casm loc=ax */ int16_t found = find_colony_at_coords_validated(target_x, target_y);
    colony_index = found;
    select_colony(found);
    label_text[0] = ASCII_NUL;
    append_combat_label(label_text, tory_unrest_label);
    value_text[0] = ASCII_NUL;
    append_plus(value_text);
    {
      /* @casm loc=ax */ int16_t percent = calc_colony_rebel_percent();
      percent -= OVL17_PCT_FULL;
      percent = -percent;
      (/* @casm order=rtl */ append_int_to_buf(value_text, percent));
    }
    append_percent(value_text);
    if (drawing_pass == 0) goto count_tory_unrest_row;
    ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
    row_y += OVL17_ROW_HEIGHT;
    text_x = column_x;
    /* @casm pad=nop */ goto check_rebel_unrest_row;
  }
count_tory_unrest_row:
  /* @casm form=inc */ ++row_counts[side];

check_rebel_unrest_row:
  /* @casm branch=near */ if ((extras[0] & OVL17_EXTRA0_REBEL_UNREST) == 0) goto check_terrain_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, rebel_unrest_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  (/* @casm order=rtl */ append_int_to_buf(value_text, calc_colony_rebel_percent()));
  append_percent(value_text);
  if (drawing_pass == 0) goto count_rebel_unrest_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_terrain_row;
count_rebel_unrest_row:
  /* @casm form=inc */ ++row_counts[side];

check_terrain_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_TERRAIN_BONUS) == 0) goto check_colony_row;
  if (side == 0) defender_modifier_low &= OVL17_MOD0_CLEAR_TERRAIN;
  {
    /* @casm loc=bx */ int16_t terrain = get_terrain_type_ex(target_x, target_y);
    terrain_type = terrain;
    terrain <<= TERRAIN_TABLE_SHIFT;
    /* @casm loc=ax */ int16_t quarters = ovl17_terrain_bonus_by_offset[(uint16_t)terrain];
    bonus_factor = quarters;
    /* @casm branch=near */ if (/* @casm form=or */ quarters == 0) goto check_colony_row;
  }
  if (drawing_pass != 0) {
    /* @casm loc=ax */ int16_t pixel = target_y;
    pixel -= viewport_top;
    pixel += viewport_tile_y_adjust;
    pixel = (int16_t)((int32_t)pixel * (int32_t)(int16_t)tile_pixel_height);
    /* @casm loc=dx */ int16_t pixel_y = pixel;
    pixel = target_x;
    pixel -= viewport_left;
    pixel += viewport_tile_x_adjust;
    /* @casm loc=cx */ int16_t preserved_y = pixel_y;
    pixel = (int16_t)((int32_t)pixel * (int32_t)(int16_t)tile_pixel_width);
    pixel_y = preserved_y;
    copy_huge_memory_block(text_x, pixel_y, pixel, tile_pixel_height, tile_pixel_width, row_y, comparison_surface, screen_width, comparison_surface_offset, comparison_surface_segment, terrain_source_height, terrain_source_stride, terrain_source_offset, terrain_source_segment);
  }
  {
    text_x += OVL17_TERRAIN_ICON_ADVANCE;
    if (side != 0) goto use_terrain_label;
    label_text[0] = ASCII_NUL;
    (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, ambush_label));
    /* @casm branch=short pad=nop */ goto format_terrain_bonus;
use_terrain_label:
    label_text[0] = ASCII_NUL;
    (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, terrain_label));
format_terrain_bonus:
    value_text[0] = ASCII_NUL;
    append_plus(value_text);
    /* @casm loc=ax form=imul */ int16_t bonus_percent = bonus_factor * OVL17_PCT_TERRAIN_STEP;
    (/* @casm order=rtl */ append_int_to_buf(value_text, bonus_percent));
    append_percent(value_text);
    if (drawing_pass == 0) goto count_terrain_row;
    ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
    row_y += OVL17_ROW_HEIGHT;
    text_x = column_x;
    /* @casm pad=nop */ goto check_colony_row;
  }
count_terrain_row:
  /* @casm form=inc */ ++row_counts[side];

check_colony_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_COLONY_DEFENSE) == 0) goto check_tribe_row;
  if (drawing_pass != 0) {
    render_comparison_colony(colony_index, text_x, row_y, 0, 0, OVL17_SPRITE_SCALE_FULL, screen_height, screen_width, comparison_surface_offset, comparison_surface_segment);
  }
  text_x += OVL17_SETTLEMENT_ICON_ADVANCE;
  if (/* @casm form=or */ get_colony_flag_bit_cur(0) == 0) goto use_plain_colony_label;
  label_text[0] = ASCII_NUL;
  {
    /* @casm loc=ax */ int16_t building = find_chain_tail(0);
    /* @casm loc=bx */ int16_t building_offset = building;
    building_offset <<= 1;
    building_offset += building;
    building_offset <<= 2;
    (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, *(uint16_t *)(ovl17_building_name_table + (uint16_t)building_offset)));
  }
  /* @casm branch=short */ goto format_colony_bonus;
use_plain_colony_label:
  label_text[0] = ASCII_NUL;
  (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, colony_label));
format_colony_bonus:
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  {
    /* @casm loc=ax */ int16_t percent = count_active_european_powers();
    /* @casm form=inc */ ++percent;
    percent *= OVL17_PCT_STANDARD_BONUS;
    (/* @casm order=rtl */ append_int_to_buf(value_text, percent));
  }
  append_percent(value_text);
  if (drawing_pass == 0) goto count_colony_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_tribe_row;
count_colony_row:
  /* @casm form=inc */ ++row_counts[side];

check_tribe_row:
  /* @casm branch=near */ if ((modifiers[0] & OVL17_MOD0_TRIBE_DEFENSE) == 0) goto check_artillery_open_row;
  if (drawing_pass != 0) {
    render_comparison_tribe(tribe_index, text_x, row_y, OVL17_SPRITE_SCALE_FULL, screen_height, screen_width, comparison_surface_offset, comparison_surface_segment);
  }
  text_x += OVL17_SETTLEMENT_ICON_ADVANCE;
  bonus_factor = 1;
  if ((modifiers[0] & OVL17_MOD0_TRIBE_STRONG) != 0) bonus_factor = 2;
  if ((modifiers[0] & OVL17_MOD0_TRIBE_CAPITAL) == 0) goto use_tribe_name_label;
  bonus_factor <<= 1;
  label_text[0] = ASCII_NUL;
  (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, capital_label));
  /* @casm branch=short */ goto format_tribe_bonus;
use_tribe_name_label:
  label_text[0] = ASCII_NUL;
  {
    /* @casm loc=bx */ uint8_t *tribe_row = ovl17_current_tribe_row;
    /* @casm loc=bl */ uint8_t raw_tribe_name = tribe_row[2];
    /* @casm loc=bx */ int16_t index_offset = raw_tribe_name;
    /* @casm loc=ax */ int16_t value = index_offset;
    index_offset <<= 1;
    index_offset += value;
    index_offset <<= 1;
    (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, *(uint16_t *)(ovl17_tribe_name_table + (uint16_t)index_offset)));
  }
format_tribe_bonus:
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  {
    /* @casm loc=ax form=imul */ int16_t tribe_bonus_percent = bonus_factor * OVL17_PCT_STANDARD_BONUS;
    (/* @casm order=rtl */ append_int_to_buf(value_text, tribe_bonus_percent));
  }
  append_percent(value_text);
  if (drawing_pass == 0) goto count_tribe_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_artillery_open_row;
count_tribe_row:
  /* @casm form=inc */ ++row_counts[side];

check_artillery_open_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_ARTILLERY_OPEN) == 0) goto check_artillery_raid_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, artillery_open_label);
  value_text[0] = ASCII_NUL;
  append_minus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_ARTILLERY_OPEN);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_artillery_open_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_artillery_raid_row;
count_artillery_open_row:
  /* @casm form=inc */ ++row_counts[side];

check_artillery_raid_row:
  /* @casm branch=near */ if ((extras[0] & OVL17_EXTRA0_ARTILLERY_RAID) == 0) goto check_fortified_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, artillery_raid_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_FULL);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_artillery_raid_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto check_fortified_row;
count_artillery_raid_row:
  /* @casm form=inc */ ++row_counts[side];

check_fortified_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_FORTIFIED) == 0) goto check_spain_bonus_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, fortified_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_fortified_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_spain_bonus_row;
count_fortified_row:
  /* @casm form=inc */ ++row_counts[side];

check_spain_bonus_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_SPAIN_BONUS) == 0) goto check_drake_row;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, spain_bonus_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_spain_bonus_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_drake_row;
count_spain_bonus_row:
  /* @casm form=inc */ ++row_counts[side];

check_drake_row:
  /* @casm branch=near */ if ((modifiers[1] & OVL17_MOD1_DRAKE_BONUS) == 0) goto check_totals_rows;
  label_text[0] = ASCII_NUL;
  append_combat_label(label_text, drake_label);
  value_text[0] = ASCII_NUL;
  append_plus(value_text);
  append_int_to_buf(value_text, OVL17_PCT_STANDARD_BONUS);
  append_percent(value_text);
  if (drawing_pass == 0) goto count_drake_row;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  /* @casm pad=nop */ goto check_totals_rows;
count_drake_row:
  /* @casm form=inc */ ++row_counts[side];

check_totals_rows:
  /* @casm branch=near */ if ((combat_analysis_options & OVL17_OPT_SHOW_TOTALS) == 0) goto next_side;
  if ((modifiers[1] & OVL17_MOD1_PROFESSION_BASE) == 0) goto use_total_unit_name;
  label_text[0] = ASCII_NUL;
  (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, get_unit_table_a((int8_t)Unit[unit_index].profession)));
  /* @casm branch=short pad=nop */ goto format_side_total;
use_total_unit_name:
  label_text[0] = ASCII_NUL;
  {
    /* @casm loc=bl */ uint8_t raw_total_unit_type = Unit[unit_index].type;
    /* @casm loc=bx */ int16_t total_unit_type = raw_total_unit_type;
    /* @casm form=shift-add */ total_unit_type *= UNIT_TYPE_PROPS_STRIDE;
    (/* @casm form=shared-call order=rtl */ append_combat_label(label_text, *(uint16_t *)(ovl17_unit_name_table + (uint16_t)total_unit_type)));
  }
format_side_total:
  if (side != 0) goto format_second_total;
  value_text[0] = ASCII_NUL;
  ovl_dispatch_66(value_text);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf(value_text, first_total));
  /* @casm branch=short pad=nop */ goto emit_side_total;
format_second_total:
  value_text[0] = ASCII_NUL;
  ovl_dispatch_66(value_text);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf(value_text, second_total));
emit_side_total:
  if (drawing_pass == 0) goto count_side_total;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto format_combined_total;
count_side_total:
  /* @casm form=inc */ ++row_counts[side];

format_combined_total:
  if (side != 0) goto format_sum_total;
  value_text[0] = ASCII_NUL;
  ovl_dispatch_66(value_text);
  (/* @casm form=shared-call order=rtl */ append_int_to_buf(value_text, combined_total));
  /* @casm branch=short pad=nop */ goto emit_combined_total;
format_sum_total:
  value_text[0] = ASCII_NUL;
  ovl_dispatch_66(value_text);
  {
    /* @casm loc=ax */ int16_t value = second_total;
    value += first_total;
    (/* @casm form=shared-call order=rtl */ append_int_to_buf(value_text, value));
  }
emit_combined_total:
  label_text[0] = ASCII_NUL;
  if (drawing_pass == 0) goto count_combined_total;
  ovl17_draw_modifier_row(label_text, value_text, text_x, column_x, row_y);
  row_y += OVL17_ROW_HEIGHT;
  text_x = column_x;
  goto next_side;
count_combined_total:
  /* @casm form=inc */ ++row_counts[side];

next_side:
  /* @casm form=inc */ ++side;
check_side:
  if (side > 1) goto next_pass;
  row_y = row_start_y;
  {
    /* @casm loc=bx */ int16_t index_offset = side;
    index_offset <<= 1;
    /* @casm loc=ax */ int16_t value = *(uint16_t *)(combat_flags_bytes + (uint16_t)index_offset);
    *(uint16_t *)modifiers = value;
    pending_value = *(uint16_t *)(combat_extra_flags_bytes + (uint16_t)index_offset);
    *(uint16_t *)extras = pending_value;
  }
  pending_value = branchless_select_if_zero_imm8_i16((uint16_t)side, OVL17_LEFT_COL_DELTA, OVL17_RIGHT_COL_OFFSET);
  pending_value += dialog_x;
  column_x = pending_value;
  if (side == 0) goto select_first_unit;
  /* @casm branch=near */ goto select_second_unit;
select_first_unit:
  pending_value = first_unit;
  /* @casm branch=near pad=nop */ goto begin_side_rows;

next_pass:
  /* @casm form=inc */ ++drawing_pass;
check_pass:
  if (drawing_pass >= OVL17_PASS_COUNT) goto finish_dialog;
  column_x = dialog_x;
  row_y = dialog_y;
  /* @casm branch=near */ if (drawing_pass != 0) goto render_dialog_frame;
  /* @casm form=inc */ ++row_counts[0];
  /* @casm form=inc */ ++row_counts[1];
  /* @casm branch=near pad=nop */ goto start_sides;

finish_dialog:
  restore_comparison_clip(0, 0, 0, VGA_SCREEN_HEIGHT, VGA_SCREEN_WIDTH, 0);
  wait_for_input_event();
  init_display_and_redraw();
  return;
}

/* @casm-pad bytes=1 byte=0x90 */
/* @casm-pad bytes=12 byte=0x00 */
