/* Standalone C99 source for overlay 01 (main map turn loop, keyboard/mouse
 * dispatch, unit orders, tutorials, options dialogs, and debug commands).
 * Original module payload: 15,632 bytes at file offset 0x20EE0.
 * CASM directives retain the original 8086 encodings and link addresses.
 * Register temporaries and shared branch tails are retained where required. */

#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/viceroy_enums.h"
#include "../defs/viceroy_types.h"

#ifndef __CASM__
/* The flag-taking resident entry is also used by overlay 30. */
extern void ovl30_atexit_push_or_dispatch(int16_t flag);
#endif

/* @casm-mem addr=0x3144 */
extern uint8_t unit_x_by_offset[];

/* @casm-mem addr=0x3145 */
extern uint8_t unit_y_by_offset[];

/* @casm-mem addr=0x97C0 */
extern int16_t cargo_name_table[];

/* @casm-stub addr=0x0070 seg=0x0000 cc=near-caller */
extern void ovl01_show_unit_tutorial_near(void);

/* Unit order values stored in Unit.order and dispatched by the turn loop. */
enum Ovl01UnitOrder {
  OVL01_ORDER_NONE = 0,
  OVL01_ORDER_WAIT = 1,
  OVL01_ORDER_TRADE_ROUTE = 2,
  OVL01_ORDER_MOVE_TO = 3,
  OVL01_ORDER_FORTIFY = 5,
  OVL01_ORDER_BUILD_COLONY = 7,
  OVL01_ORDER_CLEAR_FOREST = 8,
  OVL01_ORDER_BUILD_ROAD = 9
};

/* DS string addresses used by the build-version display. */
/* @casm-mem addr=0x080C */
extern uint8_t build_version_text[];
/* @casm-mem addr=0x0810 */
extern uint8_t build_date_text[];

/* @casm-mem addr=0x00A4 */
extern int16_t ovl01_audio_option_3;

/* @casm-mem addr=0x017C */
extern int16_t ovl01_scroll_x_tile;

/* @casm-mem addr=0x017E */
extern int16_t ovl01_scroll_y_tile;

/* @casm-mem addr=0x0188 */
extern int16_t ovl01_scroll_page_step;

/* @casm-mem addr=0x0826 */
extern int16_t ovl01_quit_to_title_flag;

/* @casm-mem addr=0x083A */
extern int16_t ovl01_cursor_sprite_lo;

/* @casm-mem addr=0x083C */
extern int16_t ovl01_cursor_sprite_hi;

/* @casm-mem addr=0x083E */
extern int16_t ovl01_unit_sprite_sheet_lo;

/* @casm-mem addr=0x0840 */
extern int16_t ovl01_unit_sprite_sheet_hi;

/* @casm-mem addr=0x0896 */
extern int16_t menu_dialog_offset;

/* @casm-mem addr=0x0898 */
extern int16_t menu_dialog_segment;

/* @casm-mem addr=0x0B92 */
extern int16_t ovl01_cheat_key_stage;

/* @casm-mem addr=0x0B94 */
extern uint8_t ovl01_drag_move_active;

/* @casm-mem addr=0x0B96 */
extern int16_t ovl01_alt_tap_armed;

/* @casm-mem addr=0x1EA2 */
extern int16_t ovl01_unit_flash_enabled;

/* @casm-mem addr=0x1F5C */
extern int16_t ovl01_dialog_tribe_context;

/* @casm-mem addr=0x1F5E */
extern int16_t status_message_index;

/* @casm-mem addr=0x268A */
extern int16_t ovl01_dialog_theme_ptr_lo;

/* @casm-mem addr=0x268C */
extern int16_t ovl01_dialog_theme_ptr_hi;

/* @casm-mem addr=0x27B2 */
extern int16_t ovl01_heap_mark_27b2;

/* @casm-mem addr=0x2DC0 */
extern int16_t ovl01_str_id_free_colonist;

/* @casm-mem addr=0x2DC2 */
extern int16_t ovl01_str_id_specialist;

/* @casm-mem addr=0x2DFA */
extern int16_t ovl01_str_id_cancel;

/* @casm-mem addr=0x5380 */
extern uint8_t ovl01_tutorial_flags_0;

/* @casm-mem addr=0x5382 */
extern uint8_t ovl01_options_lo;

/* @casm-mem addr=0x5383 */
extern uint8_t ovl01_options_hi;

/* @casm-mem addr=0x5384 */
extern uint8_t ovl01_colony_options_lo;

/* @casm-mem addr=0x5384 */
extern int16_t ovl01_colony_options_word;

/* @casm-mem addr=0x5385 */
extern uint8_t ovl01_colony_options_hi;

/* @casm-mem addr=0x5386 */
extern uint8_t ovl01_tutorial_flags_6;

/* @casm-mem addr=0x5387 */
extern uint8_t ovl01_tutorial_flags_7;

/* @casm-mem addr=0x5390 */
extern int16_t unit_selection_mode;

/* @casm-mem addr=0x5394 */
extern int16_t ovl01_active_nation_word;

/* @casm-mem addr=0x5396 */
extern int16_t ovl01_view_nation_word;

/* @casm-mem addr=0x53A2 */
extern int16_t ovl01_debug_reveal_all;

/* @casm-mem addr=0x53C2 */
extern int16_t session_active;

/* @casm-mem addr=0x53C4 */
extern int16_t turn_processing;

/* @casm-mem addr=0x53C6 */
extern int16_t ovl01_end_of_turn_flag;

/* @casm-mem addr=0x8542 */
extern int16_t selected_colony_offset;

/* @casm-mem addr=0x8550 */
extern int16_t ovl01_map_pixel_width;

/* @casm-mem addr=0x8552 */
extern int16_t ovl01_map_pixel_height;

/* @casm-mem addr=0x8D4C */
extern int16_t ovl01_current_village_index;

/* @casm-mem addr=0x929C */
extern int16_t ovl01_cursor_visible;

/* @casm-mem addr=0x930A */
extern int16_t ovl01_key_handled;

/* @casm-mem addr=0x9328 */
extern int16_t ovl01_mouse_press_region;

/* @casm-mem addr=0x97B0 */
extern int16_t ovl01_had_active_unit_this_turn;

/* @casm-mem addr=0x97EA */
extern int16_t ovl01_current_tick_hi;

/* @casm-mem addr=0x981E */
extern int16_t ovl01_last_key;

/* @casm-mem addr=0x9CBA */
extern int16_t ovl01_debug_memory_heap_hi;

/* @casm-mem addr=0x9CC0 */
extern int16_t ovl01_debug_memory_work_lo;

/* @casm-mem addr=0x9CC2 */
extern int16_t ovl01_debug_memory_work_hi;

/* @casm-mem addr=0x97B */
extern uint8_t dialog_key_europenotleave_97b[15];

/* @casm-mem addr=0x9E5 */
extern uint8_t dialog_key_toomanycolonies_9e5[16];

/* @casm-mem addr=0xA01 */
extern uint8_t dialog_key_suredisband_a01[12];

/* @casm-mem addr=0xA0D */
extern uint8_t dialog_key_suredisband_a0d[12];

/* @casm-mem addr=0xA1E */
extern uint8_t dialog_key_europenotleave_a1e[15];

/* @casm-mem addr=0xA5A */
extern uint8_t dialog_key_nocity_a5a[7];

/* @casm-mem addr=0xA61 */
extern uint8_t dialog_key_gameoptions_a61[12];

/* @casm-mem addr=0xA6D */
extern uint8_t dialog_key_colonyoptions_a6d[14];

/* @casm-mem addr=0xA7B */
extern uint8_t dialog_key_soundoptions_a7b[13];

/* @casm-mem addr=0xB8B */
extern uint8_t dialog_key_dosyes_b8b[7];

/* @casm-stub addr=0x191F:0x013A cc=far-caller */
extern void menu_set_item_hidden(uint16_t dialog_offset, uint16_t dialog_segment, uint16_t item_id, int16_t hidden);

/* @casm-stub addr=0x191F:0x0146 cc=far-caller */
extern void menu_set_item_disabled(uint16_t dialog_offset, uint16_t dialog_segment, uint16_t item_id, int16_t disabled);

/* @casm-stub addr=0x191F:0x0152 cc=far-caller */
extern void menu_show_all_items(uint16_t dialog_offset, uint16_t dialog_segment);

/* @casm-stub addr=0x191F:0x015E cc=far-caller */
extern void menu_enable_all_items(uint16_t dialog_offset, uint16_t dialog_segment);

/* @casm-stub addr=0x191F:0x018E cc=far-caller */
extern void ovl01_call_calculate_viewport_geometry_191f(void);

/* @casm-stub addr=0x3C48 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f24_veneer(void);

/* @casm-stub addr=0x3C57 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f54_veneer(void);

/* @casm-stub addr=0x3C6B seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f90_veneer(int16_t tile_x, int16_t tile_y);

/* @casm-stub addr=0x3C70 seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_0f9c_veneer(int16_t force_next);

/* @casm-stub addr=0x3C75 seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_0fa8_veneer(void);

/* @casm-stub addr=0x3C84 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0fcc_veneer(void);

/* @casm-stub addr=0x3C93 seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_0ff0_veneer(void);

/* @casm-stub addr=0x3CA2 seg=0x0000 cc=far-caller */
extern void ovl01_dispatch_active_unit_order_veneer(void);

/* @casm-stub addr=0x3CAC seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_1030_veneer(void);

/* @casm-stub addr=0x3CB6 seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_1048_veneer(void);

/* @casm-stub addr=0x3CC5 seg=0x0000 cc=far-caller */
extern void ovl01_configure_unit_menu_items_veneer(void);

/* @casm-stub addr=0x3CCF seg=0x0000 cc=far-caller */
extern void ovl01_routine_1084_veneer(int16_t cursor_id);

/* @casm-stub addr=0x3CD4 seg=0x0000 cc=far-caller */
extern void ovl01_routine_1090_veneer(void);

/* @casm-stub addr=0x3CDE seg=0x0000 cc=far-caller */
extern void ovl01_routine_10a8_veneer(void);

/* @casm-stub addr=0x3CED seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_10cc_veneer(void);

/* @casm-stub addr=0x3CF7 seg=0x0000 cc=far-caller */
extern void ovl01_routine_10e4_veneer(void);

/* @casm-stub addr=0x3CFC seg=0x0000 cc=far-caller */
extern void ovl01_routine_10f0_veneer(void);

/* @casm-stub addr=0x3D06 seg=0x0000 cc=far-caller */
extern void ovl01_routine_1108_veneer(void);

/* @casm-mem addr=0x0184 */
extern uint8_t ovl01_tile_shift;
/* @casm-mem addr=0x0A19 */
extern uint8_t ovl01_str_open_paren[];
/* @casm-mem addr=0x0A1C */
extern uint8_t ovl01_str_close_paren[];
/* @casm-mem addr=0x0A37 */
extern uint8_t ovl01_key_pick_route[];
/* @casm-mem addr=0x9820 */
extern uint8_t ovl01_dialog_input_buf[];
/* @casm-mem addr=0x0894 */
extern int16_t ovl01_debug_option_mask;
/* @casm-mem addr=0x832A */
extern int16_t ovl01_viewport_origin_x;
/* @casm-mem addr=0x933E */
extern int16_t ovl01_mouse_hover_region;
/* @casm-mem addr=0x97EE */
extern int16_t ds_word_97ee;
/* @casm-mem addr=0x9CCA */
extern int16_t ovl01_minimap_origin_y;
/* @casm-mem addr=0x9CCC */
extern int16_t ovl01_minimap_origin_x;

/* @casm-mem addr=0x5381 */
extern uint8_t ovl01_tutorial_flags_1;
/* @casm-mem addr=0x0184 */
extern int16_t ovl01_zoom_level;
/* @casm-mem addr=0x53A4 */
extern int16_t ovl01_debug_reveal_nation;
/* @casm-mem addr=0x53D0 */
extern int16_t ovl01_rebel_percent_word;
/* @casm-mem addr=0x9CB8 */
extern int16_t ovl01_debug_memory_heap_lo;
/* @casm-mem addr=0x9CC8 */
extern int16_t ovl01_debug_sound_id;

/* @casm-mem addr=0x5D60 */
extern uint8_t colony_nation_by_offset[];

/* @casm-mem addr=0x08A2 */
extern uint8_t ovl01_key_landho[];
/* @casm-mem addr=0x087C */
extern uint8_t city_search_section[];
/* @casm-mem addr=0x0A51 */
extern uint8_t city_search_key[];
/* @casm-mem addr=0x0A50 */
extern uint8_t city_search_text[];
/* @casm-mem addr=0x8542 */
extern uint8_t *ovl01_selected_colony;
/* @casm-stub addr=0x191F:0x0120 cc=far-callee reg-args=bx,ax,dx */
extern int16_t ovl01_read_city_search(uint8_t *section, uint8_t *key, uint8_t *text, int16_t extra);

/* @casm-mem addr=0x3146 */
extern uint8_t unit_type_by_offset[];
/* @casm-mem addr=0x314C */
extern uint8_t unit_order_by_offset[];
/* @casm-mem addr=0x315A */
extern uint8_t unit_cycle_by_offset[];
/* @casm-mem addr=0x883C */
extern uint8_t tribe_policy_bytes[];
/* @casm-stub addr=0x181F:0x0652 cc=far-caller */
extern int16_t ovl01_status_text_dialog(uint16_t text_offset, int16_t mode);

/* @casm-func addr=0x0000 seg=0x0000 size=29 cc=far-caller no-prologue label=ovl_01_thunk_0F3C pad-after=1 */
void ovl01_publish_build_version(void) {
  ovl_23_thunk_0416(0, (uint8_t __far *)build_version_text);
  ovl_23_thunk_0416(1, (uint8_t __far *)build_date_text);
  return;
}

/* @casm-func addr=0x001E seg=0x0000 size=81 cc=far-caller no-prologue label=ovl_01_thunk_0F6C pad-after=1 */
void ovl01_show_landfall_message(void) {
  dispatch_flag_action(1);
  status_message_index = 0;
  {
    /* @casm loc=dx form=imul */ int16_t country_offset = ovl01_active_nation_word * PLAYER_STRIDE;
    country_offset += 0x5426;
    /* @casm loc=bx form=lea */ uint8_t *section = city_search_section;
    /* @casm loc=ax form=lea */ uint8_t *key = ovl01_key_landho;
#ifdef __CASM__
    (/* @casm order=rtl */ ovl_23_thunk_1120__far_191F_0120(key, (uint8_t *)country_offset, section, 23));
#else
    ovl_23_thunk_1120__far_191F_0120(key, (uint8_t *)(uintptr_t)(uint16_t)country_offset, section, 23);
#endif
  }
  {
    /* @casm loc=ax form=imul */ int16_t country_offset = ovl01_active_nation_word * PLAYER_STRIDE;
    country_offset += 0x5426;
#ifdef __CASM__
    (/* @casm order=rtl */ crt_strcpy((uint8_t *)country_offset, ovl01_dialog_input_buf));
#else
    crt_strcpy((uint8_t *)(uintptr_t)(uint16_t)country_offset, ovl01_dialog_input_buf);
#endif
  }
  if ((ovl01_options_lo & 0x80) != 0) {
    ovl_23_thunk_0652(0x8a9, 0);
  }
  return;
}
/* @casm-struct size=14 base=0x5230 count=23 */
struct Ovl01UnitTypeDesc {
  /* @casm-field offset=0x00 size=2 type=uint16 */ uint16_t name_id;
#ifndef __CASM__
  uint8_t reserved_02[12];
#endif
};
#ifndef __CASM__
extern struct Ovl01UnitTypeDesc Ovl01UnitTypeDesc[23];
#endif
/* @casm-struct size=1 base=0x3144 count=28 note="Unit record fields addressed through a precomputed unit_index * UNIT_STRIDE byte offset." */
struct Ovl01UnitRow {
#ifndef __CASM__
  uint8_t reserved_00[2];
#endif
  /* @casm-field offset=0x02 size=1 type=uint8 */ uint8_t type;
#ifndef __CASM__
  uint8_t reserved_03[9];
#endif
  /* @casm-field offset=0x0C size=1 type=uint8 */ uint8_t holds_occupied;
#ifndef __CASM__
  uint8_t reserved_0d[11];
#endif
  /* @casm-field offset=0x18 size=2 type=int16 */ int16_t next_unit_idx;
  /* @casm-field offset=0x1A size=2 type=int16 */ int16_t prev_unit_idx;
};
#ifndef __CASM__
extern uint8_t Ovl01UnitRow[];
#endif
/* @casm-struct size=8 base=0x8EA2 count=32 */
struct Ovl01ProfessionName {
  /* @casm-field offset=0x00 size=2 type=uint16 */ uint16_t name_id;
#ifndef __CASM__
  uint8_t reserved_02[6];
#endif
};
#ifndef __CASM__
extern struct Ovl01ProfessionName Ovl01ProfessionName[32];
#endif
/* @casm-mem addr=0x315B */
extern uint8_t unit_profession_by_offset[];
/* @casm-mem addr=0x2F7B */
extern uint8_t terrain_has_yield_by_offset[];
/* @casm-mem addr=0x838C */
extern int16_t nation_name_ids[];
/* @casm-mem addr=0x85C8 */
extern int16_t ovl01_region_tile_counts[];

/* Show one contextual tutorial hint for the current unit, if eligible. */
/* @casm-func addr=0x0070 seg=0x0000 size=1714 cc=near-caller save-regs=si locals="int16_t nx, int16_t site_ok, int16_t pad_06, int16_t ny, int16_t forest_count, int16_t pad_0c, int16_t clear_ok, int16_t pad_10, int16_t i, int16_t pad_14, int16_t resource, int16_t good_tiles, int16_t ux, int16_t uy, int16_t profession, int16_t terrain, int16_t best_cargo, int16_t pad_24, int16_t unit_idx, int16_t pad_28, int16_t nation" label=show_unit_tutorial_entry */
void ovl01_show_unit_tutorial(void) {
  int16_t nx;
  int16_t site_ok;
  int16_t pad_06;
  int16_t ny;
  int16_t forest_count;
  int16_t pad_0c;
  int16_t clear_ok;
  int16_t pad_10;
  int16_t i;
  int16_t pad_14;
  int16_t resource;
  int16_t good_tiles;
  int16_t ux;
  int16_t uy;
  int16_t profession;
  int16_t terrain;
  int16_t best_cargo;
  int16_t pad_24;
  int16_t unit_idx;
  int16_t pad_28;
  int16_t nation;
  int16_t work;
  work = active_unit;
  unit_idx = work;
  {
    int16_t offset = work * UNIT_STRIDE;
    if (unit_order_by_offset[offset] == OVL01_ORDER_NONE) goto check_index;
  }
  /* @casm branch=near */ goto done;
check_index:
  if (/* @casm form=or */ work >= 0) goto check_count;
  /* @casm branch=near */ goto done;
check_count:
  if (/* @casm form=dir-rm */ (int16_t)unit_count > work) goto check_owner;
  /* @casm branch=near */ goto done;
check_owner:
  {
    int16_t offset = work * UNIT_STRIDE;
    work = ((uint16_t)unit_field_1[offset] & NATION_INDEX_MASK);
  }
  nation = work;
  if (work == display_lookup_primary_index) goto load_position;
  /* @casm branch=near */ goto done;
load_position:
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[offset];
    ux = x;
    /* @casm loc=cx form=sub-zero */ uint16_t y = unit_y_by_offset[offset];
    uy = y;
    if (/* @casm form=or */ check_bounds_2d(x, y) != 0) goto first_turn_tip;
  }
  /* @casm branch=near */ goto done;
first_turn_tip:
  if (turn != 0) goto ship_tip;
  if (difficulty != 0) goto ship_tip;
  if ((ovl01_tutorial_flags_6 & 16) != 0) goto ship_tip;
  {
    int16_t record_offset = unit_idx * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t unit_type = unit_type_by_offset[record_offset];
    /* @casm loc=bx form=sub-zero */ uint16_t type_index = unit_type;
    (/* @casm order=rtl */ draw_related_18628(0, /* @casm form=shift-add */ Ovl01UnitTypeDesc[type_index].name_id));
  }
  ovl_23_thunk_0652(0x8b3, 0);
  ovl01_tutorial_flags_6 |= 16;
  /* @casm pad=nop */ return;
ship_tip:
  if ((ovl01_tutorial_flags_7 & 64) != 0) goto pioneer_tip;
  if ((int16_t)turn >= 20) goto pioneer_tip;
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
#ifdef __CASM__
    if (Ovl01UnitRow[offset].type < 13) goto pioneer_tip;
    if (Ovl01UnitRow[offset].type > 18) goto pioneer_tip;
    if (Ovl01UnitRow[offset].holds_occupied != 0) goto pioneer_tip;
    if (Ovl01UnitRow[offset].next_unit_idx >= 0) goto pioneer_tip;
    if (Ovl01UnitRow[offset].prev_unit_idx >= 0) goto pioneer_tip;
#else
    /* CASM uses a byte stride for this view; the native struct has a record stride. */
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->type < 13) goto pioneer_tip;
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->type > 18) goto pioneer_tip;
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->holds_occupied != 0) goto pioneer_tip;
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->next_unit_idx >= 0) goto pioneer_tip;
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->prev_unit_idx >= 0) goto pioneer_tip;
#endif
    {
#ifdef __CASM__
      /* @casm loc=bl */ uint8_t unit_type = Ovl01UnitRow[offset].type;
#else
      /* @casm loc=bl */ uint8_t unit_type = ((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->type;
#endif
      /* @casm loc=bx form=sub-zero */ uint16_t type_index = unit_type;
      (/* @casm order=rtl */ draw_related_18628(0, /* @casm form=shift-add */ Ovl01UnitTypeDesc[type_index].name_id));
    }
  }
  (/* @casm order=rtl */ draw_related_18628(1, nation_name_ids[nation]));
  ovl_23_thunk_0652(0x8bd, 0);
  ovl01_tutorial_flags_7 |= 64;
  /* @casm pad=nop */ return;
pioneer_tip:
  if ((ovl01_tutorial_flags_0 & 1) != 0) goto soldier_tip;
  if ((int16_t)turn >= 20) goto soldier_tip;
  if (Unit[unit_idx].type != 2) goto soldier_tip;
  {
    /* @casm loc=bx */ int16_t nation_index = nation;
    if (wagon_train_limit_by_nation[(uint16_t)nation_index] != 0) goto soldier_tip;
  }
  if (/* @casm form=or */ check_tile_is_ocean(ux, uy) != 0) goto soldier_tip;
  ovl_23_thunk_0652(0x8c8, 3);
  ovl01_tutorial_flags_0 |= 1;
  return;
soldier_tip:
  if ((ovl01_tutorial_flags_0 & 2) != 0) goto colonist_tip;
  if ((int16_t)turn >= 20) goto colonist_tip;
  if (/* @casm form=or */ check_tile_is_ocean(ux, uy) != 0) goto colonist_tip;
  if (Unit[unit_idx].type != 1) goto colonist_tip;
  ovl_23_thunk_0652(0x8d3, 1);
  ovl01_tutorial_flags_0 |= 2;
  return;
colonist_tip:
  if ((int16_t)turn >= 40) goto site_tip;
  if ((ovl01_tutorial_flags_0 & 8) != 0) goto site_tip;
  if (Unit[unit_idx].type != 0) goto site_tip;
  work = find_colony_at_coords_validated(ux, uy);
  if (/* @casm form=or */ work < 0) goto site_tip;
  ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), work * 202 + 0x5D48));
  ovl_23_thunk_0652(0x8de, 5);
  ovl01_tutorial_flags_0 |= 8;
  /* @casm pad=nop */ return;
site_tip:
  if ((ovl01_tutorial_flags_6 & 64) == 0) goto site_wagon;
  /* @casm branch=near */ goto expert_tip;
site_wagon:
  {
    /* @casm loc=bx */ int16_t nation_index = nation;
    if (wagon_train_limit_by_nation[(uint16_t)nation_index] == 0) goto site_unit;
  }
  /* @casm branch=near */ goto expert_tip;
site_unit:
  if (Unit[unit_idx].type == 2) goto site_terrain;
  /* @casm branch=near */ goto expert_tip;
site_terrain:
  site_ok = 1;
  work = get_terrain_type_ex(ux, uy);
  terrain = work;
  if (work == TERRAIN_OCEAN) goto site_bad_terrain;
  if (work == TERRAIN_HIGH_SEAS) goto site_bad_terrain;
  if (work == 27) goto site_bad_terrain;
  if (work != 28) goto site_near_colony;
site_bad_terrain:
  site_ok = 0;
site_near_colony:
  if (/* @casm form=or */ (/* @casm order=rtl */ find_nearest_colony(
      Unit[unit_idx].x,
      (Unit[unit_idx]).y,
      -1,
      -1)) < 0) goto site_coast;
  if (nearest_colony_distance != 1) goto site_coast;
  site_ok = 0;
site_coast:
  work = (/* @casm order=rtl */ find_best_adjacent_terrain(
      Unit[unit_idx].x,
      (Unit[unit_idx]).y));
  if (/* @casm form=or */ work == 0) goto site_coast_test;
  {
    uint8_t nibble = (uint8_t)screen_read_c_nibble(best_adjacent_x, best_adjacent_y);
    /* @casm form=dec */ --nibble;
    if (nibble != 0) goto site_not_coastal;
  }
  work = 1;
  /* @casm branch=short pad=nop */ goto site_coast_test;
site_not_coastal:
  /* @casm form=sub-zero */ work = 0;
site_coast_test:
  if (/* @casm form=or */ work == 0) {
    site_ok = work;
  }
  if (site_ok != 0) goto site_scan;
  /* @casm branch=near */ goto expert_tip;
site_scan:
  best_cargo = -1;
  /* @casm form=sub-zero */ work = 0;
  good_tiles = work;
  i = work;
  /* @casm branch=short pad=nop */ goto site_test_tile;
resource_2:
  if (best_cargo >= 0) goto site_next_tile;
  best_cargo = 0;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_3:
  best_cargo = 3;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_4:
  best_cargo = 2;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_5:
  best_cargo = 1;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_8:
  best_cargo = 4;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_10:
  if (best_cargo >= 0) goto site_next_tile;
  best_cargo = 5;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_12:
  best_cargo = 7;
  /* @casm branch=short pad=nop */ goto site_next_tile;
resource_6:
  best_cargo = 6;
  /* @casm branch=short pad=nop */ goto site_next_tile;
site_dispatch_resource:
  /* Borland biases this dense table by two with DEC AX; DEC AX. */
  /* @casm form=dec */ --work;
  /* @casm switch=dense form=switch-head pad=nop */
  switch (work) {
    case 2 - 1: goto resource_2;
    case 3 - 1: goto resource_3;
    case 4 - 1: goto resource_4;
    case 5 - 1: goto resource_5;
    case 6 - 1: goto resource_6;
    case 8 - 1: goto resource_8;
    case 9 - 1: goto resource_8;
    case 10 - 1: goto resource_10;
    case 12 - 1: goto resource_12;
    case 13 - 1: goto resource_6;
    default: goto site_next_tile;
  }
site_next_tile:
  /* @casm form=inc */ ++i;
site_test_tile:
  if (i >= 9) goto site_colony;
  {
    /* @casm loc=bx */ int16_t index = i;
    work = (/* @casm order=rtl */ get_terrain_type_ex(nx = (int16_t)(int8_t)x_offsets[index] + ux, ny = (int16_t)(int8_t)y_offsets[index] + uy));
  }
  {
    /* @casm loc=bx form=dir-r */ int16_t terrain_offset = work;
    terrain = terrain_offset;
    terrain_offset <<= 4;
    if (terrain_has_yield_by_offset[terrain_offset] == 0) goto site_resource;
  }
  /* @casm form=inc */ ++good_tiles;
site_resource:
  work = get_tile_resource_type(nx, ny);
  resource = work;
  /* @casm form=inc */ ++work;
  if (work == 0) goto site_next_tile;
  work = resource;
  /* @casm branch=short pad=nop */ goto site_dispatch_resource;
site_colony:
  work = find_colony_at_tile(ux, uy);
  if (/* @casm form=or */ work <= 0) goto site_report;
  if (ovl01_region_tile_counts[work] >= 7) goto site_report;
  /* @casm form=inc */ ++good_tiles;
site_report:
  if (best_cargo < 0) goto expert_tip;
  if (good_tiles < 5) goto expert_tip;
  (/* @casm order=rtl */ draw_related_18628(0, cargo_name_table[best_cargo]));
  ovl_23_thunk_0652(0x8e9, 3);
  ovl01_tutorial_flags_6 |= 64;
  /* @casm branch=near */ goto done;
expert_tip:
  if ((ovl01_tutorial_flags_7 & 8) == 0) goto expert_unit;
  /* @casm branch=near */ goto road_tip;
expert_unit:
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
    if (unit_type_by_offset[offset] == 0) goto expert_profession;
    /* @casm branch=near */ goto road_tip;
expert_profession:
    if (unit_profession_by_offset[offset] == 28) goto expert_scan;
    if (unit_profession_by_offset[offset] != 25) goto road_tip;
  }
expert_scan:
  /* @casm form=sub-zero */ work = 0;
  site_ok = work;
  i = work;
  goto expert_test;
expert_check:
  if (((uint8_t)colony_flag_byte_get(nation, i + 4) & 0x20) != 0) {
    site_ok = 1;
  }
  /* @casm form=inc */ ++i;
expert_test:
  if (i < 8) goto expert_check;
  if (site_ok == 0) goto road_tip;
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
    work = (int16_t)(int8_t)unit_profession_by_offset[offset];
  }
  profession = work;
  if (work == 28) {
    profession = 19;
  }
  (/* @casm order=rtl */ draw_related_18628(0, Ovl01ProfessionName[profession].name_id));
  ovl_23_thunk_0652(0x8f3, 5);
  ovl01_tutorial_flags_7 |= 8;
  /* @casm branch=near pad=nop */ goto done;
road_tip:
  if ((ovl01_tutorial_flags_7 & 16) == 0) goto road_unit;
  /* @casm branch=near */ goto clear_tip;
road_unit:
  if (Unit[unit_idx].type == 2) goto road_colony;
  /* @casm branch=near */ goto clear_tip;
road_colony:
  if (/* @casm form=or */ find_nearest_colony(ux, uy, -1, -1) < 0) goto clear_tip;
  if (nearest_colony_distance != 1) goto clear_tip;
  {
    uint8_t owner = (uint8_t)nation;
    /* @casm loc=bx */ uint8_t *colony = ovl01_selected_colony;
    if (/* @casm form=dir-rm */ colony[26] != owner) goto clear_tip;
  }
  if (((uint8_t)screen_read_b(ux, uy) & 0x0a) != 0) goto clear_tip;
  work = get_terrain_type_ex(ux, uy);
  terrain = work;
  if (work < 8) goto road_terrain_2;
  if (work < 16) goto road_report;
road_terrain_2:
  if (work < 16) goto road_terrain_3;
  if (work < 24) goto road_report;
road_terrain_3:
  if (work == 27) goto road_report;
  if (work != 28) goto clear_tip;
road_report:
  ovl_23_thunk_0652(0x8fd, 3);
  ovl01_tutorial_flags_7 |= 16;
  /* @casm branch=near pad=nop3 */ goto done;
clear_tip:
  if ((ovl01_tutorial_flags_7 & 32) == 0) goto clear_unit;
  /* @casm branch=near */ goto final_tip;
clear_unit:
  if (Unit[unit_idx].type == 2) goto clear_colony;
  /* @casm branch=near */ goto final_tip;
clear_colony:
  if (/* @casm form=or */ find_nearest_colony(ux, uy, -1, -1) >= 0) goto clear_distance;
  /* @casm branch=near */ goto final_tip;
clear_distance:
  if (nearest_colony_distance == 1) goto clear_owner;
  /* @casm branch=near */ goto final_tip;
clear_owner:
  {
    uint8_t owner = (uint8_t)nation;
    /* @casm loc=bx */ uint8_t *colony = ovl01_selected_colony;
    if (/* @casm form=dir-rm */ colony[26] == owner) goto clear_screen;
  }
  /* @casm branch=near */ goto final_tip;
clear_screen:
  if (((uint8_t)screen_read_b(ux, uy) & 0x40) == 0) goto clear_terrain;
  /* @casm branch=near */ goto final_tip;
clear_terrain:
  work = get_terrain_type_ex(ux, uy);
  terrain = work;
  if (work < 8) goto clear_terrain_2;
  if (work < 16) goto clear_forest;
clear_terrain_2:
  if (work < 16) goto clear_not_forest;
  if (work >= 24) goto clear_not_forest;
clear_forest:
  clear_ok = 1;
  /* @casm branch=short pad=nop */ goto clear_ring;
clear_not_forest:
  clear_ok = 0;
clear_ring:
  forest_count = 0;
  work = ((uint16_t)(uint8_t)terrain & 7);
  if (work < 2) goto clear_bad_kind;
  if (work <= 5) goto clear_turn;
clear_bad_kind:
  clear_ok = 0;
clear_turn:
  if ((int16_t)turn < 16) {
    clear_ok = 0;
  }
  i = 0;
clear_scan_tile:
  {
    /* @casm loc=bx */ int16_t index = i;
    /* @casm loc=si init=uninit */ uint8_t *colony;
    /* @casm loc=cx init=uninit */ uint16_t coord;
    /* @casm loc=cl init=uninit */ uint8_t coord_lane;
    work = (int16_t)(int8_t)y_offsets[index];
    colony = ovl01_selected_colony;
    coord = colony[1];
    work += coord;
    work = (/* @casm order=rtl */ get_terrain_type_ex(
        nx = (int16_t)(int8_t)x_offsets[index] + (/* @casm form=reuse-zero */ (coord = (coord_lane = colony[0]))),
        ny = work));
  }
  if (work < 2) goto clear_tile_forest;
  if (work > 5) goto clear_tile_forest;
  clear_ok = 0;
clear_tile_forest:
  if (work < 8) goto clear_tile_forest_2;
  if (work < 16) goto clear_count_forest;
clear_tile_forest_2:
  if (work < 16) goto clear_next_tile;
  if (work >= 24) goto clear_next_tile;
clear_count_forest:
  /* @casm form=inc */ ++forest_count;
clear_next_tile:
  /* @casm form=inc */ ++i;
  if (i < 8) goto clear_scan_tile;
  if (forest_count < 2) {
    clear_ok = 0;
  }
  if (clear_ok != 0) goto clear_report;
  if (terrain < 2) goto final_tip;
  if (terrain > 5) goto final_tip;
clear_report:
  ovl_23_thunk_0652(0x907, 3);
  ovl01_tutorial_flags_7 |= 32;
  goto done;
final_tip:
  if ((ovl01_tutorial_flags_0 & 0x80) != 0) goto done;
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
    if (unit_type_by_offset[offset] != 0) goto done;
    if (unit_profession_by_offset[offset] != 27) goto done;
  }
  ovl_23_thunk_0652(0x912, 4);
  ovl01_tutorial_flags_0 |= 0x80;
done:
  return;
}
/* The original caller masks the complete AX result of screen_read_d. */
/* @casm-stub addr=0x181F:0x074A cc=far-caller */
extern uint16_t ovl01_screen_read_word(int16_t x, int16_t y);

/* @casm-func addr=0x0722 seg=0x0000 size=92 cc=far-caller locals="int16_t tile_x, int16_t tile_y" label=ovl_01_thunk_0F48 */
void ovl01_routine_0f48(void) {
  int16_t tile_x;
  int16_t tile_y;
  int16_t coordinate;
  coordinate = viewport_left;
  tile_x = coordinate;
  goto next_column;
next_row:
  /* @casm form=inc */ ++tile_y;
test_row:
  coordinate = tile_y;
  if (viewport_bottom < coordinate) goto advance_column;
  (/* @casm order=rtl */ ovl_30_thunk_112C__far_191F_012C(tile_x, tile_y, (ovl01_screen_read_word(tile_x, coordinate) & 15), 15));
  goto next_row;
advance_column:
  /* @casm form=inc */ ++tile_x;
next_column:
  coordinate = tile_x;
  if (viewport_right < coordinate) goto done;
  coordinate = viewport_top;
  tile_y = coordinate;
  goto test_row;
done:
  wait_for_input_event();
  (/* @casm form=reset-sp */ ovl_21_thunk_0E1C(1));
  return;
}
/* @casm-mem addr=0x98B0 */
extern int8_t ovl01_debug_marker_x[];
/* @casm-mem addr=0x98B1 */
extern int8_t ovl01_debug_marker_y[];
/* @casm-mem addr=0x98B2 */
extern int8_t ovl01_debug_marker_color[];
/* @casm-mem addr=0x98B3 */
extern int8_t ovl01_debug_marker_value[];
/* @casm-mem addr=0x9870 */
extern uint8_t ovl01_nation_region_table[];
/* @casm-mem addr=0x95F2 */
extern uint8_t ovl01_region_flags[];
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t ovl01_draw_colored_text_far(uint8_t __far *text, int16_t x, int16_t y, uint16_t color);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern void ovl01_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* @casm-func addr=0x077E seg=0x0000 size=333 cc=far-caller save-regs=si locals="uint8_t text[80], int16_t index, int16_t nation" label=ovl_01_thunk_0FC0 pad-after=1 */
void ovl01_routine_0fc0(void) {
  uint8_t text[80];
  int16_t index;
  int16_t nation;
  nation = ovl01_view_nation_word;
  index = 0;
next_marker:
  {
    /* Debug markers: [4][64] records of {x, y, color, value}. */
    /* @casm loc=bx */ int16_t record = nation;
    record <<= 6;
    record += index;
    record <<= 2;
    if (ovl01_debug_marker_color[record] == -1) goto skip_marker;
    (/* @casm order=rtl */ ovl_30_thunk_112C__far_191F_012C(ovl01_debug_marker_x[record], ovl01_debug_marker_y[record], ovl01_debug_marker_value[record], /* @casm form=inc */ (ovl01_debug_marker_color[record] + 1)));
  }
skip_marker:
  /* @casm form=inc */ ++index;
  if (index < 64) goto next_marker;
  wait_for_input_event();
  ovl_21_thunk_0E1C(1);
  index = 1;
next_region:
  text[0] = 0;
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text, index));
  ovl_dispatch_58(text);
  ovl_dispatch_5E(text);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text, ovl01_region_tile_counts[index]));
  ovl_dispatch_60(text);
  ovl_dispatch_50(text);
  {
    /* @casm loc=si */ int16_t row = nation;
    row <<= 4;
    {
      /* @casm loc=bx */ int16_t col = index;
      (/* @casm order=rtl */ append_int_to_buf((uint8_t __far *)text, ovl01_nation_region_table[row + col]));
    }
  }
  ovl_dispatch_50(text);
  (/* @casm order=rtl */ append_padded_int_to_buf((uint8_t __far *)text, ovl01_region_flags[index]));
  {
#ifdef __CASM__
    int16_t y;
    /* @casm loc=cx */ int16_t index_copy;
#endif
    /* y = index * 7 + 10 in Borland's mov cx,ax shift-add sequence; the no-op
      cast keeps the CX copy reading AX instead of reloading index. */
#ifdef __CASM__
    (/* @casm order=rtl */ ovl01_draw_colored_text_far((uint8_t __far *)text, 5,
        (((((index_copy = (y = (int16_t)(uint16_t)index)) << 1) + index_copy) << 1) + index_copy) + 10, 15));
#else
    ovl01_draw_colored_text_far((uint8_t *)text, 5, index * 7 + 10, 15);
#endif
  }
  /* @casm form=inc */ ++index;
  if (index >= 15) goto done;
  /* @casm branch=near */ goto next_region;
done:
  ovl01_restore_clip(0, 0, 0, 200, 320, 0);
  wait_for_input_event();
  ovl_21_thunk_0E1C(1);
  return;
}
/* @casm-mem addr=0x0922 */
extern uint8_t debug_section_922[];
/* @casm-mem addr=0x091D */
extern uint8_t debug_file_91d[];
/* Same dialog entry as ovl_23_thunk_0998, with operands in setup order. */
/* @casm-stub addr=0x181F:0x0998 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ovl01_debug_dialog(uint8_t *section, uint8_t *file, uint16_t variant);

/* @casm-func addr=0x08CC seg=0x0000 size=53 cc=far-caller no-prologue label=ovl_01_thunk_1024 pad-after=1 */
void ovl01_report_debug_counts(void) {
  ovl01_options_lo &= 0xf4;
  {
    int16_t count = unit_count;
    advance_turn_inner_18B9E(0, (int32_t)count);
  }
  {
    int16_t count = colony_count;
    advance_turn_inner_18B9E(1, (int32_t)count);
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *section = debug_section_922;
    /* @casm loc=ax form=lea */ uint8_t *file = debug_file_91d;
    /* @casm loc=dx form=sub-zero */ uint16_t variant = 0;
    ovl01_debug_dialog(section, file, variant);
  }
  return;
}

/* @casm-func addr=0x0902 seg=0x0000 size=518 cc=far-caller no-prologue label=ovl_01_thunk_106C */
void ovl01_configure_unit_menu_items(void) {
  unit_selection_mode = 1;
  if ((int16_t)active_unit >= 0) {
    (/* @casm order=rtl */ ovl_21_thunk_09BA(
        unit_x_by_offset[(active_unit * UNIT_STRIDE)],
        unit_y_by_offset[(active_unit * UNIT_STRIDE)],
        1,
        1,
        1));
  }
  menu_enable_all_items(menu_dialog_offset, menu_dialog_segment);
  menu_show_all_items(menu_dialog_offset, menu_dialog_segment);
  menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x301, 1);
  menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x330, 1);
  menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x302, 1);
  menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x304, 1);
  menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x310, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x331, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x303, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x310, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x311, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x312, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x313, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x314, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x315, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x316, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x317, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x323, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x320, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x321, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x322, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0xff, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x100, 1);
  return;
}

/* @casm-func addr=0x0B08 seg=0x0000 size=44 cc=far-caller label=ovl_01_thunk_10C0 */
void ovl01_routine_10c0(int16_t unit_index, int16_t owner_flag_address, int16_t type_flag_address) {
  /* @casm frame=bp-r ret=leave */
  if (/* @casm form=or */ (/* @casm form=reset-sp */ get_colony_owner_status(unit_index)) < 0) goto test_type;
  {
#ifdef __CASM__
    /* @casm loc=bx */ int16_t *output = (int16_t *)owner_flag_address;
#else
    int16_t *output = (int16_t *)(uintptr_t)(uint16_t)owner_flag_address;
#endif
    *output = 1;
  }
test_type:
  if (Unit[unit_index].type != 2) goto done;
  {
#ifdef __CASM__
    /* @casm loc=bx */ int16_t *output = (int16_t *)type_flag_address;
#else
    int16_t *output = (int16_t *)(uintptr_t)(uint16_t)type_flag_address;
#endif
    *output = 1;
  }
done:
  return;
}
/* @casm-stub addr=0x3CE8 seg=0x0000 cc=far-caller */
extern void ovl01_routine_10c0_veneer(int16_t unit_index, int16_t *owner_flag, int16_t *type_flag);

/* Update menu availability for the selected unit and tile. */
/* @casm-func addr=0x0B34 seg=0x0000 size=797 cc=far-caller locals="int16_t type_flag, uint8_t terrain, int16_t ux, int16_t uy, int16_t owner_flag, int16_t unit_idx" label=ovl_01_thunk_10E4 pad-after=1 */
void ovl01_routine_10e4(void) {
  int16_t type_flag;
  uint8_t terrain;
  int16_t ux;
  int16_t uy;
  int16_t owner_flag;
  int16_t unit_idx;
  unit_idx = active_unit;
  /* @casm branch=near */ if (unit_selection_mode != 0) goto done;
  menu_enable_all_items(menu_dialog_offset, menu_dialog_segment);
  menu_show_all_items(menu_dialog_offset, menu_dialog_segment);
  {
    int16_t record_offset = unit_idx * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[record_offset];
    /* @casm loc=cx */ uint16_t y;
    ux = x;
    /* @casm form=sub-zero */ y = unit_y_by_offset[record_offset];
    uy = y;
    terrain = get_terrain_type_ex(x, y);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    owner_flag = zero;
    type_flag = zero;
  }
  if (/* @casm form=or */ get_colony_owner_status(unit_idx) >= 0)
    (/* @casm form=far order=rtl */ ovl01_routine_10c0_veneer(unit_idx, &owner_flag, &type_flag));
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x317, 1);
  if (owner_flag == 0) {
    menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x310, 1);
    (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x311, 1));
    /* @casm pad=nop */ goto check_type;
  }
  if (/* @casm form=or */ find_colony_at_coords_validated(ux, uy) >= 0) {
    (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x310, 1));
    goto check_type;
  }
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x311, 1);
  if (Unit[unit_idx].profession != 27) goto check_type;
  (/* @casm form=shared-call order=rtl */ menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x310, 1));
check_type:
  if (type_flag == 0) {
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x312, 1);
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x313, 1);
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x314, 1);
  }
  if ((terrain >= 8 && terrain < 16) || (terrain >= 16 && terrain < 24)) {
    (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x313, 1));
    /* @casm pad=nop */ goto check_coast;
  }
  (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x312, 1));
check_coast:
  if (terrain == 27 || terrain == 28) {
    menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x313, 1);
    menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x312, 1);
  }
  {
    int16_t record_offset = active_unit * UNIT_STRIDE;
    if (unit_type_by_offset[record_offset] < UNIT_TYPE_SHIP_MIN) goto land_unit;
    if (unit_type_by_offset[record_offset] > UNIT_TYPE_SHIP_MAX) goto land_unit;
  }
  if (terrain != 26)
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x323, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x321, 1);
  (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x302, 1));
  /* @casm pad=nop */ goto check_village;
land_unit:
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x323, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x320, 1);
  (/* @casm form=shared-call order=rtl */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x303, 1));
check_village:
  {
    int16_t record_offset = active_unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t unit_type = unit_type_by_offset[record_offset];
    /* @casm loc=bx form=sub-zero */ uint16_t type_offset = unit_type;
    /* @casm form=shift-add */ type_offset *= 14;
    if (pop_score_table[type_offset] == 0) goto hide_all;
  }
  if (/* @casm form=or */ get_indian_nation_at_tile(ux, uy) < 0) {
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x315, 1);
    menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x316, 1);
  }
  if (Unit[active_unit].holds_occupied != 0) goto done;
  (/* @casm form=keep-sp */ menu_set_item_disabled(menu_dialog_offset, menu_dialog_segment, 0x331, 1));
  return;
hide_all:
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x315, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x316, 1);
  menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x322, 1);
  (/* @casm form=reset-sp */ menu_set_item_hidden(menu_dialog_offset, menu_dialog_segment, 0x331, 1));
done:
  return;
}

/* Advance to the next unit, executing any pending automatic order. */
/* @casm-func addr=0x0E52 seg=0x0000 size=320 cc=far-caller locals="int16_t order_done, int16_t recenter_view" label=ovl_01_thunk_0F9C */
int16_t ovl01_routine_0f9c(int16_t force_next) {
  int16_t order_done;
  int16_t recenter_view;
  order_done = 0;
  {
    /* recenter_view = (unit_selection_mode != 0), via Borland's borrow mask. */
    int16_t selecting = -(int16_t)(/* @casm form=imm8 */ (uint16_t)unit_selection_mode < 1);
    /* @casm form=inc */ ++selecting;
    recenter_view = selecting;
  }
  if ((int16_t)active_unit >= 0) {
    ovl01_unit_flash_enabled = 0;
    calc_unit_explore_and_reveal(active_unit);
    (/* @casm order=rtl */ ovl_21_thunk_09BA(
        unit_x_by_offset[(active_unit * UNIT_STRIDE)],
        unit_y_by_offset[(active_unit * UNIT_STRIDE)],
        1,
        1,
        1));
    ovl01_unit_flash_enabled = 1;
  }
  {
    int16_t unit = active_unit;
    if (/* @casm form=or */ check_unit_is_attackable() == 0) goto advance_unit;
  }
  if (force_next == 0) goto update_view;
advance_unit:
  recall_unit_to_tile(find_next_visible_unit(active_unit));
  {
    int16_t order = Unit[active_unit].order;
    /* @casm switch=dec-chain form=switch-head */ switch (order) {
      case 5: case 6: case 8: case 9: goto order_finished;
    }
  }
  recenter_view = 1;
  goto update_view;
order_finished:
  recenter_view = 0;
  order_done = 1;
update_view:
  if ((int16_t)active_unit < 0) goto no_active_unit;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    unit_selection_mode = zero;
    ovl01_end_of_turn_flag = zero;
    if (order_done != zero) goto refresh_menu;
  }
  if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d(
      unit_x_by_offset[(active_unit * UNIT_STRIDE)],
      unit_y_by_offset[(active_unit * UNIT_STRIDE)])) == 0) goto refresh_menu;
  (/* @casm order=rtl */ set_viewport_target(
      unit_x_by_offset[(active_unit * UNIT_STRIDE)],
      unit_y_by_offset[(active_unit * UNIT_STRIDE)]));
  if (recenter_view == 0) goto refresh_menu;
  check_viewport_scroll(viewport_target_x, viewport_target_y, viewport_target_x, viewport_target_y, 0);
refresh_menu:
  ovl01_routine_10e4_veneer();
  goto tutorial;
no_active_unit:
  ovl01_end_of_turn_flag = 1;
  ovl01_configure_unit_menu_items_veneer();
  if (ovl01_had_active_unit_this_turn == 0) goto tutorial;
  if ((ovl01_options_hi & 8) != 0) goto tutorial;
  turn_processing = 0;
tutorial:
  if ((int16_t)active_unit < 0) goto done;
  if ((ovl01_options_lo & 0x80) == 0) goto done;
  ovl01_show_unit_tutorial_near();
done:
  return order_done;
}

/* @casm-func addr=0x0F92 seg=0x0000 size=72 cc=far-caller label=ovl_01_thunk_1054 */
void ovl01_set_viewport_scroll_mode(int16_t requested_mode) {
  /* @casm frame=bp-r ret=leave */
  int16_t mode = requested_mode;
  if (/* @casm form=or */ mode < 0) {
    mode -= mode;
  }
  requested_mode = mode;
  if (mode > 3) {
    mode = 3;
  }
  requested_mode = mode;
  ovl01_zoom_level = mode;
  ovl01_call_calculate_viewport_geometry_191f();
  if (/* @casm form=or */ (/* @casm form=reset-sp */ check_viewport_scroll(viewport_target_x, viewport_target_y, viewport_target_x, viewport_target_y, 0)) == 0) {
    /* @casm form=reset-sp */ ovl_21_thunk_0E1C(1);
  }
  return;
}

/* @casm-func addr=0x0FDA seg=0x0000 size=10 cc=far-caller no-prologue label=ovl_01_thunk_1060 */
void ovl01_routine_1060(void) {
  ovl01_routine_0f9c_veneer(1);
  return;
}

/* @casm-func addr=0x0FE4 seg=0x0000 size=13 cc=far-caller no-prologue label=ovl_01_thunk_109C */
void ovl01_refresh_active_unit_budget(void) {
  update_unit_field_02(active_unit);
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0FF2 seg=0x0000 size=11 cc=far-caller no-prologue */
void ovl01_clear_active_unit_order(void) {
  Unit[active_unit].order = OVL01_ORDER_NONE;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-mem addr=0x0928 */
extern uint8_t overboard_key[];
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,dx,ax */
extern uint32_t ovl01_load_dialog_1182(uint8_t *section, uint16_t variant, uint8_t *key);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern uint32_t ovl01_append_choice_1176(uint32_t dialog, uint8_t far *text, int16_t identifier);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl01_run_dialog_116A(uint32_t dialog);
/* @casm-stub addr=0x181F:0x016E cc=far-caller */
extern void ovl01_append_unit_fmt(uint8_t *buf, int16_t fmt_id);
/* @casm-stub addr=0x181F:0x0AEC cc=far-callee */
extern void ovl01_sorted_list_reindex(int16_t unit_idx, int16_t choice);

/* @casm-stub addr=0x0C0C:0x0006 cc=far-caller */
extern int32_t get_timer_count_32(void);
/* @casm-func addr=0x0FFE seg=0x0000 size=264 cc=far-caller locals="uint8_t buf[80], uint32_t dialog, int16_t qty, int16_t choice, int16_t idx, int16_t cargo, int16_t unit_idx" label=ovl_01_thunk_10B4 */
void ovl01_routine_10b4(void) {
  uint8_t buf[80];
  /* @casm wide=stack */ uint32_t dialog;
  int16_t qty;
  int16_t choice;
  int16_t idx;
  int16_t cargo;
  int16_t unit_idx;
  {
    int16_t u = active_unit;
    unit_idx = u;
    if (Unit[u].holds_occupied == 0) {
      /* @casm branch=near */ goto done;
    }
  }
  {
    /* @casm loc=dx form=sub-zero */ uint16_t zero = 0;
    status_message_index = zero;
    /* @casm wide=dx:ax */ uint32_t dlg = /* @casm order=rtl */ ovl01_load_dialog_1182(
      /* @casm form=lea */ city_search_section,
      zero,
      /* @casm form=lea */ overboard_key);
    dialog = dlg;
    if (/* @casm form=or */ dlg == 0) {
      /* @casm branch=near */ goto done;
    }
  }
  (/* @casm order=rtl */ ovl01_append_choice_1176(dialog, find_nth_string_in_buf(ovl01_str_id_cancel), 99));
  idx = 0;
  goto check_loop;
loop:
  cargo = get_sorted_pos(unit_idx, idx);
  buf[0] = 0;
  {
    int16_t q = get_nibble(unit_idx, idx);
    qty = q;
#ifndef __CASM__
    (void)qty;
#endif
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)buf, q));
  }
  ovl_dispatch_50(buf);
  (/* @casm order=rtl */ ovl01_append_unit_fmt(buf, cargo_name_table[cargo]));
  (/* @casm order=rtl */ ovl01_append_choice_1176(dialog, (uint8_t far *)buf, /* @casm form=inc */ idx + 1));
  /* @casm form=inc */ ++idx;
check_loop:
  {
    int16_t holds = Unit[unit_idx].holds_occupied;
    if (holds > idx) goto loop;
  }
  {
    int16_t picked = ovl01_run_dialog_116A(dialog);
    choice = picked;
    if (/* @casm form=or */ picked <= 0) goto done;
    if (picked == 99) goto done;
  }
  /* @casm form=dec */ --choice;
  ovl01_sorted_list_reindex(unit_idx, choice);
done:
  status_message_index = -1;
  return;
}

/* @casm-func addr=0x1106 seg=0x0000 size=11 cc=far-caller no-prologue label=ovl_01_thunk_0F00 pad-after=1 */
void ovl01_mark_active_unit_waiting(void) {
  Unit[active_unit].order = OVL01_ORDER_WAIT;
  return;
}

/* Fortify the active unit, confirming if nearby native land makes this an act of war. */
/* @casm-func addr=0x1112 seg=0x0000 size=299 cc=far-caller locals="int16_t nx, int16_t ny, int16_t dir, int16_t reserved_08, int16_t ux, int16_t warning_tribe, int16_t uy, int16_t nearby_tribe, int16_t unit_idx, int16_t owner_nation" save-regs=si label=ovl_01_thunk_0F0C pad-after=1 */
void ovl01_routine_0f0c(void) {
  int16_t nx;
  int16_t ny;
  int16_t dir;
  int16_t reserved_08;
  int16_t ux;
  int16_t warning_tribe;
  int16_t uy;
  int16_t nearby_tribe;
  int16_t unit_idx;
  int16_t owner_nation;
  int16_t tribe;
  {
    int16_t unit = active_unit;
    unit_idx = unit;
    int16_t offset = unit * UNIT_STRIDE;
    uint16_t nation = ((uint16_t)unit_field_1[offset] & NATION_INDEX_MASK);
    owner_nation = nation;
    /* @casm loc=ax form=sub-zero */ uint16_t coord = unit_x_by_offset[offset];
    ux = coord;
    coord = unit_y_by_offset[offset];
    uy = coord;
    int16_t missing = -1;
    nearby_tribe = missing;
    warning_tribe = missing;
    if (unit_type_by_offset[offset] < UNIT_TYPE_SHIP_MIN) goto search_neighbors;
    if (unit_type_by_offset[offset] > UNIT_TYPE_SHIP_MAX) goto search_neighbors;
    /* @casm branch=near */ goto finish_order;
  }
search_neighbors:
  dir = 0;
  /* @casm branch=short pad=nop */ goto test_neighbor;
check_tribe:
  if (((uint8_t)colony_flag_byte_get(owner_nation, tribe) & 64) != 0) goto use_tribe;
advance_neighbor:
  /* @casm form=inc */ ++dir;
test_neighbor:
  if ((int16_t)dir >= 8) goto end_search;
  {
    /* @casm loc=bx */ int16_t index = dir;
    if (/* @casm form=or */ (/* @casm order=rtl */ check_bounds_2d(nx = (int16_t)(int8_t)x_offsets[index] + ux, ny = (int16_t)(int8_t)y_offsets[index] + uy)) == 0) goto advance_neighbor;
  }
  if (/* @casm form=or */ check_tile_is_ocean(nx, ny) != 0) goto advance_neighbor;
  tribe = get_indian_nation_at_tile(nx, ny);
  nearby_tribe = tribe;
  if (/* @casm form=or */ tribe < 0) goto advance_neighbor;
  if (tribe != owner_nation) goto check_tribe;
  goto advance_neighbor;
use_tribe:
  {
    int16_t found = nearby_tribe;
    warning_tribe = found;
  }
end_search:
  if ((int16_t)warning_tribe < 0) goto finish_order;
  (/* @casm order=rtl */ ovl_23_thunk_0438(0, get_type_value_a_cached(warning_tribe)));
  if (ovl01_status_text_dialog(0x932, 1) != 2) goto done;
  {
    /* @casm loc=si form=imul */ int16_t offset = warning_tribe * 316;
    /* @casm loc=bx */ int16_t nation = owner_nation;
    tribe_policy_bytes[offset + nation] |= 2;
    colony_flag_and_clear(nation, warning_tribe, 64);
  }
finish_order:
  decode_sound_flags(88);
  {
    int16_t offset = unit_idx * UNIT_STRIDE;
    unit_order_by_offset[offset] = OVL01_ORDER_FORTIFY;
    unit_cycle_by_offset[offset] = 0;
  }
  update_unit_field_02(unit_idx);
done:
  return;
}
/* @casm-mem addr=0x0944 */
extern uint8_t indianforest_key[];
/* @casm-mem addr=0x0951 */
extern uint8_t indianforest_msg_951[];
/* @casm-mem addr=0x0964 */
extern uint8_t indianroad_key[];
/* @casm-mem addr=0x096F */
extern uint8_t indianroad_msg_96f[];
/* @casm-mem addr=0x2D0A */
extern int32_t ovl01_mouse_press_tick;
/* @casm-mem addr=0x314D */
extern uint8_t unit_target_x_by_offset[];
/* @casm-mem addr=0x314E */
extern uint8_t unit_target_y_by_offset[];
/* @casm-mem addr=0x832C */
extern int16_t ovl01_viewport_origin_y;
/* @casm-mem addr=0x832E */
extern int16_t ds_832e_word;
/* @casm-mem addr=0x853E */
extern int16_t ds_853e_word;
/* @casm-mem addr=0x8540 */
extern int16_t ds_8540_word;
/* @casm-mem addr=0x8D4E */
extern uint8_t *current_colony_row_ptr_u8;
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint32_t ovl01_load_dialog_1182_bx_ax_dx(uint8_t *section, uint8_t *key, uint16_t variant);
/* @casm-stub addr=0x181F:0x0A92 cc=far-caller */
extern int32_t get_colony_treasury_32(int16_t nation);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void ovl01_disable_dialog_choice_11B6(uint16_t dlg_lo, uint16_t dlg_hi, int16_t choice_id, int16_t disabled);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl01_run_dialog_116A_w(uint16_t dlg_lo, uint16_t dlg_hi);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl01_free_dialog_11A8(uint16_t dlg_lo, uint16_t dlg_hi);
/* @casm-stub addr=0x181F:0x0AF6 cc=far-caller */
extern void colony_field_set_negated_32(int16_t nation, int32_t amount);

/* Clear forest; offer to purchase a native land claim when applicable. */
/* @casm-func addr=0x123E seg=0x0000 size=533 cc=far-caller locals="int16_t choice, uint16_t dialog_hi, uint16_t dialog_lo, int16_t col, int16_t cost, int16_t dist, int16_t ux, int16_t uy, int16_t terrain, int16_t pad14, int16_t unit_idx" label=ovl_01_thunk_100C pad-after=1 */
void ovl01_routine_100c(void) {
  int16_t choice;
  uint16_t dialog_hi;
  uint16_t dialog_lo;
  int16_t col;
  int16_t cost;
  int16_t dist;
  int16_t ux;
  int16_t uy;
  int16_t terrain;
  int16_t pad14;
  int16_t unit_idx;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t z = 0;
    dialog_hi = z;
    dialog_lo = z;
  }
  {
    int16_t u = active_unit;
    unit_idx = u;
    int16_t uoff = u * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[uoff];
    ux = x;
    /* @casm loc=cx form=sub-zero */ uint16_t y = unit_y_by_offset[uoff];
    uy = y;
    col = find_colony_at_tile(x, y);
  }
  terrain = get_terrain_type_ex(ux, uy);
  if (((uint8_t)screen_read_b(ux, uy) & 0x40) != 0) {
    (/* @casm form=keep-sp */ ovl_23_thunk_0652(0x93d, 3));
    return;
  }
  if (/* @casm form=or */ get_indian_nation_at_tile(ux, uy) < 0) goto check_land_claim;
  /* @casm branch=near */ goto start_clearing;
check_land_claim:
  if (/* @casm form=or */ ovl_11_thunk_0D84(ux, uy, -1, col) >= 0) goto check_claim_distance;
  /* @casm branch=near */ goto start_clearing;
check_claim_distance:
  dist = colony_ship_type_get(current_colony_id);
  {
    int16_t nd = nearest_colony_distance;
    if (dist >= nd) goto check_claim_flag;
    /* @casm branch=near */ goto start_clearing;
  }
check_claim_flag:
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, ovl01_active_nation_word) & 0x40) != 0) goto check_land_owned;
  /* @casm branch=near */ goto start_clearing;
check_land_owned:
  if (((uint8_t)screen_read_b(ux, uy) & 0x10) == 0) goto check_forest_terrain;
  /* @casm branch=near */ goto start_clearing;
check_forest_terrain:
  if (terrain < 8) goto check_upper_terrain;
  if (terrain < 16) goto price_claim;
check_upper_terrain:
  if (terrain >= 16) goto check_terrain_limit;
  /* @casm branch=near */ goto start_clearing;
check_terrain_limit:
  if (terrain < 24) goto price_claim;
  /* @casm branch=near */ goto start_clearing;
price_claim:
  (/* @casm order=rtl */ draw_related_18628(0, get_type_value_b_cached(current_colony_id_plus4)));
  {
    int16_t amt = ovl_11_thunk_0D78(ovl01_current_village_index, ovl01_active_nation_word, ux, uy);
    cost = amt;
    if (/* @casm form=or */ amt > 0) goto report_price;
    /* @casm branch=near */ goto start_clearing;
report_price:
    report_tile_coordinate(1, (int32_t)amt);
  }
  {
    /* @casm wide=dx:ax */ uint32_t dlg = /* @casm form=sub-zero */ ovl01_load_dialog_1182_bx_ax_dx(
      /* @casm form=lea */ city_search_section,
      /* @casm form=lea */ indianforest_key,
      0);
    dialog_lo = (uint16_t)dlg;
    dialog_hi = (uint16_t)(dlg >> 16);
    if (/* @casm form=or */ dlg != 0) goto check_treasury;
    /* @casm branch=near */ goto done;
  }
check_treasury:
  {
    /* @casm wide=dx:ax */ int32_t treas = get_colony_treasury_32(ovl01_active_nation_word);
    /* @casm loc=cx */ uint16_t treas_lo = (uint16_t)treas;
    int16_t c16 = cost;
    /* @casm wide=bx:cx */ int32_t treas_bc = casm_make32((uint16_t)(treas >> 16), treas_lo);
    /* @casm wide=dx:ax */ int32_t cost32 = (int32_t)c16;
    if (treas_bc >= cost32) goto run_purchase_dialog;
  }
  ovl01_disable_dialog_choice_11B6(dialog_lo, dialog_hi, 2, 1);
run_purchase_dialog:
  {
    int16_t cid = current_colony_id;
    ovl01_dialog_tribe_context = cid;
  }
  choice = ovl01_run_dialog_116A_w(dialog_lo, dialog_hi);
  ovl01_free_dialog_11A8(dialog_lo, dialog_hi);
  if (choice == 1) {
    Unit[unit_idx].order = OVL01_ORDER_NONE;
    (/* @casm form=reset-sp */ update_unit_field_02(unit_idx));
    /* @casm pad=nop */ return;
  }
  if (choice != 2) goto start_clearing;
  set_map_layer_bit(ux, uy, 16, 1);
  /* @casm form=inc */ ++current_colony_row_ptr_u8[5];
  (/* @casm order=rtl */ colony_field_set_negated_32(ovl01_active_nation_word, (int32_t)cost));
  ovl_23_thunk_119C__far_191F_019C(indianforest_msg_951, current_colony_id);
start_clearing:
  Unit[unit_idx].order = OVL01_ORDER_CLEAR_FOREST;
  (/* @casm form=reset-sp */ ovl_08_thunk_11C2__far_191F_01C2(unit_idx));
done:
  return;
}

/* Build a road, with the same native land purchase checks. */
/* @casm-func addr=0x1454 seg=0x0000 size=489 cc=far-caller locals="int16_t choice, uint16_t dialog_hi, uint16_t dialog_lo, int16_t col, int16_t cost, int16_t dist, int16_t ux, int16_t uy, int16_t trade_val, int16_t unit_idx" label=ovl_01_thunk_1114 pad-after=1 */
void ovl01_routine_1114(void) {
  int16_t choice;
  uint16_t dialog_hi;
  uint16_t dialog_lo;
  int16_t col;
  int16_t cost;
  int16_t dist;
  int16_t ux;
  int16_t uy;
  int16_t trade_val;
  int16_t unit_idx;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t z = 0;
    dialog_hi = z;
    dialog_lo = z;
  }
  {
    int16_t u = active_unit;
    unit_idx = u;
    int16_t uoff = u * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[uoff];
    ux = x;
    /* @casm loc=cx form=sub-zero */ uint16_t y = unit_y_by_offset[uoff];
    uy = y;
    col = find_colony_at_tile(x, y);
  }
  if (((uint8_t)screen_read_b(ux, uy) & 0x0a) != 0) {
    (/* @casm form=keep-sp */ ovl_23_thunk_0652(0x95d, 3));
    /* @casm pad=nop */ return;
  }
  if (/* @casm form=or */ get_indian_nation_at_tile(ux, uy) < 0) goto check_land_claim;
  /* @casm branch=near */ goto start_road;
check_land_claim:
  {
    int16_t tv = ovl_11_thunk_0D84(ux, uy, -1, col);
    trade_val = tv;
    if (/* @casm form=or */ tv >= 0) goto check_claim_distance;
    /* @casm branch=near */ goto start_road;
  }
check_claim_distance:
  dist = colony_ship_type_get(current_colony_id);
  {
    int16_t nd = nearest_colony_distance;
    if (dist >= nd) goto check_claim_flag;
    /* @casm branch=near */ goto start_road;
  }
check_claim_flag:
  if (((uint8_t)colony_flag_byte_get(current_colony_id_plus4, ovl01_active_nation_word) & 0x40) != 0) goto check_land_owned;
  /* @casm branch=near */ goto start_road;
check_land_owned:
  if (((uint8_t)screen_read_b(ux, uy) & 0x10) == 0) goto price_claim;
  /* @casm branch=near */ goto start_road;
price_claim:
  (/* @casm order=rtl */ draw_related_18628(0, get_type_value_b_cached(current_colony_id_plus4)));
  {
    int16_t amt = ovl_11_thunk_0D78(trade_val, ovl01_active_nation_word, ux, uy);
    cost = amt;
    if (/* @casm form=or */ amt > 0) goto report_price;
    /* @casm branch=near */ goto start_road;
report_price:
    report_tile_coordinate(1, (int32_t)amt);
  }
  {
    /* @casm wide=dx:ax */ uint32_t dlg = /* @casm form=sub-zero */ ovl01_load_dialog_1182_bx_ax_dx(
      /* @casm form=lea */ city_search_section,
      /* @casm form=lea */ indianroad_key,
      0);
    dialog_lo = (uint16_t)dlg;
    dialog_hi = (uint16_t)(dlg >> 16);
    if (/* @casm form=or */ dlg != 0) goto check_treasury;
    /* @casm branch=near */ goto done;
  }
check_treasury:
  {
    /* @casm wide=dx:ax */ int32_t treas = get_colony_treasury_32(ovl01_active_nation_word);
    /* @casm loc=cx */ uint16_t treas_lo = (uint16_t)treas;
    int16_t c16 = cost;
    /* @casm wide=bx:cx */ int32_t treas_bc = casm_make32((uint16_t)(treas >> 16), treas_lo);
    /* @casm wide=dx:ax */ int32_t cost32 = (int32_t)c16;
    if (treas_bc >= cost32) goto run_purchase_dialog;
  }
  ovl01_disable_dialog_choice_11B6(dialog_lo, dialog_hi, 2, 1);
run_purchase_dialog:
  {
    int16_t cid = current_colony_id;
    ovl01_dialog_tribe_context = cid;
  }
  choice = ovl01_run_dialog_116A_w(dialog_lo, dialog_hi);
  ovl01_free_dialog_11A8(dialog_lo, dialog_hi);
  if (choice == 1) {
    Unit[unit_idx].order = OVL01_ORDER_NONE;
    (/* @casm form=reset-sp */ update_unit_field_02(unit_idx));
    /* @casm pad=nop */ return;
  }
  if (choice != 2) goto start_road;
  /* @casm form=inc */ ++current_colony_row_ptr_u8[5];
  (/* @casm order=rtl */ colony_field_set_negated_32(ovl01_active_nation_word, (int32_t)cost));
  set_map_layer_bit(ux, uy, 16, 1);
  ovl_23_thunk_119C__far_191F_019C(indianroad_msg_96f, current_colony_id);
start_road:
  Unit[unit_idx].order = OVL01_ORDER_BUILD_ROAD;
  (/* @casm form=reset-sp */ ovl_08_thunk_1216__far_191F_0216(unit_idx));
done:
  return;
}

/* @casm-func addr=0x163E seg=0x0000 size=36 cc=far-caller no-prologue label=ovl_01_thunk_0FB4 */
void ovl01_routine_0fb4(void) {
  if ((ovl01_options_lo & 1) != 0) {
    (/* @casm form=lea */ turn_overlay_dialog(dialog_key_europenotleave_97b));
    /* @casm pad=nop */ return;
  }
  ovl_08_thunk_1208__far_191F_0208();
  show_unit_info_a(active_unit);
  return;
}
/* @casm-stub addr=0x191F:0x01EC cc=far-caller */
extern int16_t ovl01_try_join_colony_11EC(int16_t colony, int16_t unit_index);

/* Validate the site and begin founding a colony. */
/* @casm-func addr=0x1662 seg=0x0000 size=678 cc=far-caller save-regs=si locals="int16_t pad_02, int16_t pad_04, int16_t good_tiles, int16_t i, int16_t builder, int16_t pad_0c, int16_t special_terrain, int16_t nx, int16_t ny, int16_t terrain, int16_t colony, int16_t unit_idx" label=ovl_01_thunk_0FE4 */
void ovl01_routine_0fe4(void) {
  int16_t pad_02;
  int16_t pad_04;
  int16_t good_tiles;
  int16_t i;
  int16_t builder;
  int16_t pad_0c;
  int16_t special_terrain;
  int16_t nx;
  int16_t ny;
  int16_t terrain;
  int16_t colony;
  int16_t unit_idx;
  int16_t work;
  {
    int16_t unit = active_unit;
    unit_idx = unit;
    {
      int16_t offset = unit * UNIT_STRIDE;
      /* @casm loc=ax form=sub-zero */ uint16_t uy = unit_y_by_offset[offset];
      colony = (/* @casm order=rtl */ find_colony_at_coords_validated(unit_x_by_offset[offset], uy));
    }
  }
  work = unit_idx;
  builder = work;
  if ((ovl01_options_lo & 1) == 0) goto check_count;
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_0652(0x98a, 1));
reject:
  return;
check_count:
  if ((int16_t)colony_count >= 48) goto at_limit;
  {
    int16_t offset = work * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t owner_byte = unit_field_1[offset];
    /* @casm loc=bx */ uint16_t nation = ((uint16_t)owner_byte & 15);
    if (wagon_train_limit_by_nation[nation] < 38) goto have_room;
  }
at_limit:
  if (colony >= 0) goto have_room;
  /* @casm branch=near */ goto too_many;
have_room:
  if (colony < 0) goto new_site;
  /* @casm branch=near */ goto join_colony;
new_site:
  {
    int16_t offset = work * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t uy = unit_y_by_offset[offset];
    if (/* @casm form=or */ (/* @casm order=rtl */ check_tile_is_ocean(unit_x_by_offset[offset], uy)) == 0) goto not_ocean;
  }
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_0652(0x99b, 0));
  goto reject;
not_ocean:
  if (/* @casm form=or */ (/* @casm order=rtl */ find_nearest_colony(
      Unit[unit_idx].x,
      (Unit[unit_idx]).y,
      -1,
      -1)) < 0) goto check_mountain;
  if (nearest_colony_distance != 1) goto check_mountain;
  {
    int16_t name_offset = selected_colony_offset;
    /* @casm form=inc */ ++name_offset;
    /* @casm form=inc */ ++name_offset;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), name_offset));
  }
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_0652(0x9a5, 5));
  goto reject;
check_mountain:
  if ((/* @casm order=rtl */ get_terrain_type_ex(
      Unit[unit_idx].x,
      (Unit[unit_idx]).y)) != 27) goto scan;
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_0652(0x9ad, 3));
  /* @casm pad=nop */ goto reject;
scan:
  /* @casm form=sub-zero */ work = 0;
  good_tiles = work;
  special_terrain = work;
  i = work;
  /* @casm branch=near */ goto test_tile;
  /* unit_idx doubles as the cursor over units stacked on each neighbor tile. */
check_unit:
  if (Unit[unit_idx].order != OVL01_ORDER_BUILD_COLONY) goto next_unit;
  (/* @casm form=shared-call order=rtl */ ovl_23_thunk_0652(0x9b9, 3));
  /* @casm pad=nop */ goto reject;
next_unit:
  work = get_unit_prev_idx(unit_idx);
store_unit:
  unit_idx = work;
  if (/* @casm form=or */ work >= 0) goto check_unit;
  work = active_unit;
  unit_idx = work;
  work = get_terrain_type_ex(nx, ny);
  terrain = work;
  if (work == TERRAIN_OCEAN) goto tile_resource;
  if (work == TERRAIN_HIGH_SEAS) goto tile_resource;
  /* @casm form=dec */ --work;
  if (work == 0) goto tile_resource;
  if (terrain == 24) goto tile_resource;
  if (/* @casm form=or */ get_european_at_tile(nx, ny) >= 0) goto tile_resource;
  /* @casm form=inc */ ++good_tiles;
tile_resource:
  work = get_tile_resource_type(nx, ny);
  /* @casm form=inc */ ++work;
  if (work != 0) {
    /* @casm form=inc */ ++good_tiles;
  }
  if (terrain < 8) goto tile_class_2;
  if (terrain < 16) goto set_special;
tile_class_2:
  if (terrain < 16) goto next_tile;
  if (terrain >= 24) goto next_tile;
set_special:
  special_terrain = 1;
next_tile:
  /* @casm form=inc */ ++i;
test_tile:
  if (i >= 9) goto scan_done;
  {
    /* @casm loc=bx */ int16_t index = i;
    int16_t delta = (int16_t)(int8_t)x_offsets[index];
    /* @casm loc=si form=imul */ int16_t offset = unit_idx * UNIT_STRIDE;
    /* @casm loc=cx form=sub-zero */ uint16_t tx = unit_x_by_offset[offset];
    /* @casm loc=dx init=uninit */ uint16_t ty;
    tx += delta;
    nx = tx;
    delta = (int16_t)(int8_t)y_offsets[index];
    /* @casm form=sub-zero */ ty = unit_y_by_offset[offset];
    ty += delta;
    ny = ty;
    work = find_unit_at_tile(tx, ty);
  }
  /* @casm branch=near pad=nop */ goto store_unit;
scan_done:
  work = (/* @casm order=rtl */ find_best_adjacent_terrain(
      Unit[unit_idx].x,
      (Unit[unit_idx]).y));
  if (/* @casm form=or */ work == 0) goto coast_test;
  {
    uint8_t nibble = (uint8_t)screen_read_c_nibble(best_adjacent_x, best_adjacent_y);
    /* @casm form=dec */ --nibble;
    if (nibble != 0) goto not_coastal;
  }
  work = 1;
  /* @casm branch=short pad=nop */ goto coast_test;
not_coastal:
  /* @casm form=sub-zero */ work = 0;
coast_test:
  if (/* @casm form=or */ work != 0) goto check_difficulty;
  if (ovl01_status_text_dialog(0x9c6, 3) == 2) goto check_difficulty;
  /* @casm branch=near */ goto done;
check_difficulty:
  if ((uint8_t)difficulty >= 2) goto confirm;
  if (good_tiles >= 4) goto check_special;
  if (ovl01_status_text_dialog(0x9cd, 3) != 2) goto done;
check_special:
  if (special_terrain != 0) goto confirm;
  if (ovl01_status_text_dialog(0x9d9, 3) != 2) goto done;
confirm:
  Unit[unit_idx].order = OVL01_ORDER_BUILD_COLONY;
  (/* @casm form=shared-call order=rtl */ ovl_08_thunk_11FA__far_191F_01FA(unit_idx));
finish:
  /* @casm pad=nop */ return;
join_colony:
  {
    uint8_t nation = active_nation;
    int16_t offset = colony * 202;
    if (/* @casm form=dir-rm */ colony_nation_by_offset[offset] != nation) goto done;
  }
  if (/* @casm form=or */ ovl01_try_join_colony_11EC(colony, builder) != 0) goto done;
  (/* @casm form=shared-call order=rtl */ ovl_21_thunk_0E1C(1));
  /* @casm pad=nop */ goto finish;
too_many:
  (/* @casm form=lea */ turn_overlay_dialog(dialog_key_toomanycolonies_9e5));
done:
  return;
}

/* @casm-func addr=0x1908 seg=0x0000 size=73 cc=far-caller locals="uint16_t reserved_before[31], int16_t unit_index, uint16_t reserved_after[2]" label=ovl_01_thunk_0F84 pad-after=1 */
void ovl01_routine_0f84(void) {
  /* Preserve the unused words in the original BP frame. */
  uint16_t reserved_before[31];
  int16_t unit_index;
  uint16_t reserved_after[2];

  int16_t unit = active_unit;
  unit_index = unit;
  {
    int16_t offset = unit * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[offset];
    /* @casm loc=cx form=sub-zero */ uint16_t y = unit_y_by_offset[offset];
    int16_t colony = find_colony_at_coords_validated(x, y);
    if (/* @casm form=or */ colony < 0) goto done;
    select_colony(colony);
  }
  {
    int16_t result = ovl_08_thunk_11DE__far_191F_01DE(unit_index);
    if (/* @casm form=or */ result != 0) goto done;
    (/* @casm form=reset-sp */ turn_overlay_init_display(1, result));
  }
done:
  return;
}

/* @casm-func addr=0x1952 seg=0x0000 size=75 cc=far-caller locals="uint16_t reserved_before[18], int16_t unit_index, uint16_t reserved_after[1]" label=ovl_01_thunk_103C pad-after=1 */
void ovl01_routine_103c(void) {
  /* Preserve the unused words in the original BP frame. */
  uint16_t reserved_before[18];
  int16_t unit_index;
  uint16_t reserved_after[1];

  int16_t unit = active_unit;
  unit_index = unit;
  {
    int16_t offset = unit * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t x = unit_x_by_offset[offset];
    /* @casm loc=cx form=sub-zero */ uint16_t y = unit_y_by_offset[offset];
    int16_t colony = find_colony_at_coords_validated(x, y);
    if (/* @casm form=or */ colony < 0) goto done;
    select_colony(colony);
  }
  {
    int16_t result = ovl_08_thunk_11D0__far_191F_01D0(unit_index, 0);
    if (/* @casm form=or */ result != 0) goto done;
    (/* @casm form=reset-sp */ turn_overlay_init_display(1, result));
  }
done:
  return;
}

/* @casm-func addr=0x199E seg=0x0000 size=444 cc=far-caller locals="int16_t target_index, int16_t unit, int16_t visitor" label=ovl_01_thunk_10D8 */
void ovl01_routine_10d8(void) {
  int16_t target_index;
  int16_t unit;
  int16_t visitor;
  int16_t work;
  visitor = read_visitor_nibble_hi(viewport_target_x, viewport_target_y);
  if ((ovl01_options_hi & 32) != 0) goto disband_unit;
  work = ovl01_view_nation_word;
  if (/* @casm form=dir-rm */ visitor == work) goto disband_unit;
  /* @casm branch=near */ goto done;
disband_unit:
  work = find_unit_at_tile(viewport_target_x, viewport_target_y);
  unit = work;
  if (unit_selection_mode == 0) {
    work = active_unit;
    unit = work;
  }
  if (/* @casm form=or */ work >= 0) goto unit_found;
  /* @casm branch=near */ goto disband_colony;
unit_found:
  {
    int16_t offset = work * UNIT_STRIDE;
    if (unit_type_by_offset[offset] < UNIT_TYPE_SHIP_MIN) goto confirm_disband;
    if (unit_type_by_offset[offset] > UNIT_TYPE_SHIP_MAX) goto confirm_disband;
  }
  disband_excess_sea_units(work);
  target_index = get_unit_type_capability(unit, 2);
  move_and_continue_unit(unit, viewport_target_x, viewport_target_y);
  if (target_index <= 1) goto confirm_disband;
  (/* @casm form=keep-sp */ ovl_23_thunk_0652(0x9f5, 0));
  /* @casm pad=nop */ return;
confirm_disband:
  {
    int16_t offset = unit * UNIT_STRIDE;
    /* @casm loc=bl */ uint8_t unit_type = unit_type_by_offset[offset];
    /* @casm loc=bx form=sub-zero */ uint16_t type_index = unit_type;
    (/* @casm order=rtl */ draw_related_18628(0, /* @casm form=shift-add */ Ovl01UnitTypeDesc[type_index].name_id));
  }
  work = (/* @casm form=lea */ turn_overlay_dialog(dialog_key_suredisband_a01));
  /* @casm form=dec */ --work;
  if (work == 0) goto remove_target_unit;
  /* @casm branch=near */ goto done;
remove_target_unit:
  remove_unit(unit);
  ovl_21_thunk_0E1C(1);
  work = active_unit;
  if (/* @casm form=dir-rm */ unit <= work) goto adjust_active;
  /* @casm branch=near */ goto done;
adjust_active:
  /* @casm flags=reuse */ if (unit < work) {
    /* @casm form=dec */ --active_unit;
  }
  work = active_unit;
  if (/* @casm form=dir-rm */ (int16_t)unit_count <= work) {
    recall_unit_to_tile(0);
  }
  if ((int16_t)unit_count < 1) {
    ovl01_configure_unit_menu_items_veneer();
    /* @casm pad=nop */ return;
  }
  if (unit_selection_mode == 0) goto recenter_view;
  /* @casm branch=near */ goto done;
recenter_view:
  (/* @casm order=rtl form=keep-sp */ update_viewport_position(
      unit_x_by_offset[(active_unit * UNIT_STRIDE)],
      unit_y_by_offset[(active_unit * UNIT_STRIDE)],
      1));
  /* @casm pad=nop */ return;
disband_colony:
  if ((ovl01_options_hi & 32) == 0) goto done;
  work = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
  target_index = work;
  if (/* @casm form=or */ work < 0) goto disband_village;
  ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), work * 202 + 0x5D48));
  work = (/* @casm form=lea */ turn_overlay_dialog(dialog_key_suredisband_a0d));
  /* @casm form=dec */ --work;
  if (work != 0) goto done;
  ovl_03_thunk_1254__far_191F_0254(target_index);
  (/* @casm form=keep-sp */ ovl_21_thunk_0E1C(1));
  return;
disband_village:
  work = ovl_11_thunk_09F0(viewport_target_x, viewport_target_y);
  if (/* @casm form=or */ work < 0) goto done;
  ovl_12_thunk_1248__far_191F_0248(work);
  (/* @casm form=reset-sp */ ovl_21_thunk_0E1C(1));
done:
  return;
}
/* @casm-struct size=76 note="Ovl23 list dialog fields initialised by the stack-selection popup." */
struct Ovl01ListDialog {
#ifndef __CASM__
  uint8_t reserved_00[10];
#endif
  /* @casm-field offset=0x0A size=2 type=uint16 */ uint16_t flags;
#ifndef __CASM__
  uint8_t reserved_0c[58];
#endif
  /* @casm-field offset=0x46 size=2 type=uint16 */ uint16_t selected;
#ifndef __CASM__
  uint8_t reserved_48[2];
#endif
  /* @casm-field offset=0x4A size=2 type=uint16 */ uint16_t mode;
};
/* @casm-mem addr=0x8D0A */
extern int16_t nation_adjective_ids[];
/* @casm-stub addr=0x191F:0x023C cc=far-caller */
extern struct Ovl01ListDialog far *ovl01_create_list_dialog(uint16_t pool_bytes, uint16_t font_offset, uint16_t font_segment);
/* @casm-stub addr=0x191F:0x0230 cc=far-caller */
extern void ovl01_list_dialog_add(struct Ovl01ListDialog far *dialog, uint16_t font_offset, uint16_t font_segment, int16_t unit_index, uint8_t far *label, int16_t item_number);
/* @casm-stub addr=0x191F:0x0224 cc=far-caller */
extern void ovl01_list_dialog_finish(struct Ovl01ListDialog far *dialog, uint16_t font_offset, uint16_t font_segment, int16_t style);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl01_list_dialog_run(struct Ovl01ListDialog far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl01_list_dialog_free(struct Ovl01ListDialog far *dialog);

/* Offer a selection dialog for units on the requested map tile. */
/* @casm-func addr=0x1B5A seg=0x0000 size=673 cc=far-caller save-regs=si locals="uint8_t label[80], int16_t listed, int16_t name_id, int16_t top_unit, int16_t result, struct Ovl01ListDialog far *dialog, int16_t choice, int16_t unit, int16_t item_number, int16_t pad_64" label=ovl_01_thunk_0F90 pad-after=1 */
int16_t ovl01_routine_0f90(int16_t tile_x, int16_t tile_y) {
  uint8_t label[80];
  int16_t listed;
  int16_t name_id;
  int16_t top_unit;
  int16_t result;
  struct Ovl01ListDialog far *dialog;
  int16_t choice;
  int16_t unit;
  int16_t item_number;
  int16_t pad_64;
  int16_t work;
  /* @casm loc=si */ int16_t unit_offset;
  result = 1;
  listed = 0;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t zero = 0;
#ifdef __CASM__
    (/* @casm order=rtl */ dialog = (struct Ovl01ListDialog far *)casm_make32(zero, zero));
#else
    dialog = NULL;
#endif
  }
  work = find_unit_at_tile(tile_x, tile_y);
  top_unit = work;
  if (/* @casm form=or */ work >= 0) goto check_owner;
  /* @casm branch=near */ goto release;
check_owner:
  {
    int16_t offset = work * UNIT_STRIDE;
    uint8_t owner = unit_field_1[offset];
    owner &= 15;
    if (owner == (uint8_t)ovl01_active_nation_word) goto select_stack;
  }
  /* @casm branch=near */ goto release;
select_stack:
  promote_unit_in_stack(top_unit, 0);
  work = find_unit_list_tail(top_unit);
  top_unit = work;
  {
    int16_t offset = work * UNIT_STRIDE;
#ifdef __CASM__
    if (Ovl01UnitRow[offset].prev_unit_idx >= 0) goto build_list;
#else
    if (((struct Ovl01UnitRow *)(Ovl01UnitRow + offset))->prev_unit_idx >= 0) goto build_list;
#endif
    unit_offset = offset;
  }
  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) goto activate_single;
  if (unit_order_by_offset[unit_offset] == OVL01_ORDER_NONE) goto build_list;
activate_single:
  {
    int16_t offset = top_unit * UNIT_STRIDE;
    unit_order_by_offset[offset] = OVL01_ORDER_NONE;
  }
  work = top_unit;
  unit = work;
  /* @casm branch=near */ goto activate_unit;
build_list:
  {
    /* @casm wide=dx:ax */ struct Ovl01ListDialog far *created = ovl01_create_list_dialog(0x800, ovl01_dialog_theme_ptr_lo, ovl01_dialog_theme_ptr_hi);
    dialog = created;
    if (/* @casm form=or */ created != 0) goto init_dialog;
  }
  /* @casm branch=near */ goto release;
init_dialog:
  /* @casm seg=es */ dialog->selected = 0;
  work = 2;
  /* @casm seg=reuse */ dialog->mode = work;
  work |= 0x80;
  dialog->flags |= work;
  work = top_unit;
  unit = work;
  item_number = 1;
add_unit:
  {
    int16_t offset = work * UNIT_STRIDE;
    work = offset;
    {
      /* @casm loc=bl */ uint8_t owner = unit_field_1[offset];
      /* @casm loc=bx */ uint16_t nation_word = owner & 15;
      nation_word <<= 1;
      unit_offset = work;
      (/* @casm order=rtl */ crt_far_strcpy((uint8_t far *)label, (/* @casm stage=after-push */ find_nth_string_in_buf(*(int16_t *)((uint8_t *)nation_adjective_ids + nation_word)))));
    }
  }
  ovl_dispatch_50(label);
  {
    /* @casm loc=bl */ uint8_t unit_type = unit_type_by_offset[unit_offset];
    /* @casm loc=bx form=sub-zero */ uint16_t type_index = unit_type;
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)label, find_nth_string_in_buf(/* @casm form=shift-add */ Ovl01UnitTypeDesc[type_index].name_id)));
  }
  if (/* @casm form=or */ get_colony_owner_status(unit) < 0) goto add_item;
  crt_strcat(label, ovl01_str_open_paren);
  {
    uint8_t status = (uint8_t)get_colony_owner_status(unit);
    if (/* @casm form=dir-rm */ unit_profession_by_offset[unit_offset] == status) goto name_specialist;
  }
  if (unit_profession_by_offset[unit_offset] != 28) goto name_profession;
  work = ovl01_str_id_free_colonist;
  goto append_name;
name_profession:
  {
    int16_t offset = unit * UNIT_STRIDE;
    work = (int16_t)(int8_t)unit_profession_by_offset[offset];
  }
  work = Ovl01ProfessionName[work].name_id;
  goto append_name;
name_specialist:
  work = ovl01_str_id_specialist;
append_name:
  name_id = work;
#ifndef __CASM__
  (void)name_id;
#endif
  (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)label, find_nth_string_in_buf(work)));
  crt_strcat(label, ovl01_str_close_paren);
add_item:
  (/* @casm order=rtl */ ovl01_list_dialog_add(dialog, ovl01_unit_sprite_sheet_lo, ovl01_unit_sprite_sheet_hi, unit, (uint8_t far *)label, item_number++));
  work = get_unit_prev_idx(unit);
  unit = work;
  /* @casm form=inc */ ++listed;
  if (/* @casm form=or */ work < 0) goto run_list;
  if (listed >= 10) goto run_list;
  /* @casm branch=near */ goto add_unit;
run_list:
  ovl01_list_dialog_finish(dialog, ovl01_unit_sprite_sheet_lo, ovl01_unit_sprite_sheet_hi, 19);
  work = ovl01_list_dialog_run(dialog);
  choice = work;
  if (work < 1) goto release;
  work = top_unit;
  unit = work;
  /* @casm branch=short pad=nop */ goto test_choice;
next_choice:
  work = get_unit_prev_idx(unit);
  unit = work;
  /* @casm form=dec */ --choice;
test_choice:
  if (choice > 1) goto next_choice;
activate_unit:
  if ((int16_t)active_unit >= 0) {
    ovl01_unit_flash_enabled = 0;
    (/* @casm order=rtl */ ovl_21_thunk_09BA(
        unit_x_by_offset[(active_unit * UNIT_STRIDE)],
        unit_y_by_offset[(active_unit * UNIT_STRIDE)],
        1,
        1,
        1));
    ovl01_unit_flash_enabled = 1;
  }
  recall_unit_to_tile(unit);
  if ((int16_t)active_unit >= 0) {
    unit_order_by_offset[(active_unit * UNIT_STRIDE)] = OVL01_ORDER_NONE;
  }
  ovl01_routine_0f9c_veneer(0);
  result = 0;
release:
  if (/* @casm order=rtl */ dialog != 0) {
    ovl01_list_dialog_free(dialog);
  }
  return result;
}

/* @casm-func addr=0x1DFC seg=0x0000 size=106 cc=far-caller save-regs=si locals="int16_t reserved_frame_word, int16_t unit_index" label=ovl_01_thunk_10FC */
void ovl01_routine_10fc(void) {
  int16_t reserved_frame_word;
  int16_t unit_index;
  int16_t selected_unit;
  int16_t colony;
  colony = (/* @casm order=rtl */ ovl_18_thunk_12F8__far_191F_02F8((unit_index = (selected_unit = active_unit)), -1, 1, 0));
  if (colony != 999) goto check_result;
  if ((ovl01_options_lo & 1) != 0) {
    (/* @casm form=lea */ turn_overlay_dialog(dialog_key_europenotleave_a1e));
    return;
  }
  ovl_08_thunk_12EA__far_191F_02EA(unit_index);
  return;
check_result:
  if (/* @casm form=or */ colony < 0) goto done;
  select_colony(colony);
  {
    int16_t offset = unit_index * UNIT_STRIDE;
    unit_order_by_offset[offset] = OVL01_ORDER_MOVE_TO;
    {
#ifdef __CASM__
      /* @casm loc=si */ uint8_t *position = (uint8_t *)selected_colony_offset;
#else
      uint8_t *position = (uint8_t *)(uintptr_t)(uint16_t)selected_colony_offset;
#endif
      uint8_t coordinate;
      coordinate = position[0];
      unit_target_x_by_offset[offset] = coordinate;
      coordinate = position[1];
      unit_target_y_by_offset[offset] = coordinate;
    }
  }
done:
  return;
}

/* Assign the active unit to a trade route. */
/* @casm-func addr=0x1E66 seg=0x0000 size=208 cc=far-caller locals="int16_t route_stop, int16_t route_index, int16_t unit_index, int16_t route_class" label=ovl_01_thunk_0EF4 */
void ovl01_routine_0ef4(void) {
  int16_t route_stop;
  int16_t route_index;
  int16_t unit_index;
  int16_t route_class;
  if (trade_route_count == 0) {
    (/* @casm form=reset-sp */ ovl_23_thunk_0652(0xa2d, 0));
    /* @casm pad=nop */ return;
  }
  {
    int16_t unit = active_unit;
    unit_index = unit;
    {
      int16_t offset = unit * UNIT_STRIDE;
      if (unit_type_by_offset[offset] < UNIT_TYPE_SHIP_MIN) goto land;
      if (unit_type_by_offset[offset] > UNIT_TYPE_SHIP_MAX) goto land;
    }
  }
  route_class = 2;
  goto select_route;
land:
  route_class = 1;
select_route:
  {
    int16_t route = (/* @casm order=rtl */ ovl_18_thunk_12DC__far_191F_02DC(route_class, get_unit_field15_lo(unit_index), ovl01_key_pick_route));
    route_index = route;
    if (/* @casm form=or */ route < 0) goto done;
  }
  if (get_unit_field15_lo(unit_index) != route_index) {
    set_unit_field15_lo(unit_index, route_index);
    set_unit_field15_hi(unit_index, 0);
  }
  route_stop = get_unit_field15_hi(unit_index);
  ovl_18_thunk_12CE__far_191F_02CE(route_index);
  {
    int16_t stop = ovl_18_thunk_12C0__far_191F_02C0(route_stop);
    if (/* @casm form=or */ stop < 0) goto done;
    set_unit_field15_hi(unit_index, stop);
  }
  Unit[unit_index].order = OVL01_ORDER_TRADE_ROUTE;
  (/* @casm form=reset-sp */ ovl_08_thunk_12B2__far_191F_02B2(unit_index, 1));
done:
  return;
}
/* @casm-stub addr=0x191F:0x02A4 cc=far-caller reg-args=ax */
extern void ovl01_render_terrain_mode(int16_t nation);
/* @casm-mem addr=0x27ED */
extern uint8_t ovl01_ctype_flags[];

/* @casm-func addr=0x1F36 seg=0x0000 size=155 cc=far-caller locals="int16_t display_mode, int16_t key_code, int16_t reserved_frame_word" label=ovl_01_thunk_0F60 pad-after=1 */
void ovl01_routine_0f60(void) {
  int16_t display_mode;
  int16_t key_code;
  int16_t reserved_frame_word;
  int16_t nation;
  display_mode = 0;
  /* @casm branch=short pad=nop */ goto next_mode;
own_nation:
  nation = ovl01_view_nation_word;
render:
  ovl01_render_terrain_mode(nation);
  ovl_21_thunk_1296__far_191F_0296();
  ovl_21_thunk_1288__far_191F_0288();
  /* @casm form=inc */ ++display_mode;
next_mode:
  if (display_mode > 3) goto read_event;
  {
    int16_t mode = display_mode;
    terrain_display_mode = mode;
  }
  if (ovl01_debug_reveal_all == 0) goto own_nation;
  nation = -1;
  /* @casm branch=short pad=nop */ goto render;
read_event:
  terrain_display_mode = 0;
  {
    int16_t event = wait_for_input_event();
    /* @casm loc=bx form=dir-r */ int16_t key = event;
    key_code = key;
    if ((ovl01_ctype_flags[key] & 2) == 0) goto test_key;
    {
      /* @casm loc=ax form=lea */ int16_t scan = key + (-32);
      key_code = scan;
    }
  }
test_key:
  if (key_code != 72) goto done;
  display_mode = 2;
  goto previous_mode;
own_nation_reverse:
  nation = ovl01_view_nation_word;
render_reverse:
  ovl01_render_terrain_mode(nation);
  ovl_21_thunk_1296__far_191F_0296();
  ovl_21_thunk_1288__far_191F_0288();
  /* @casm form=dec */ --display_mode;
previous_mode:
  if (display_mode < 0) goto done;
  {
    int16_t mode = display_mode;
    terrain_display_mode = mode;
  }
  if (ovl01_debug_reveal_all == 0) goto own_nation_reverse;
  nation = -1;
  /* @casm branch=short pad=nop */ goto render_reverse;
done:
  (/* @casm form=reset-sp */ ovl_21_thunk_0E1C(1));
  return;
}
/* @casm-mem addr=0x9CB0 */
extern int32_t debug_memory_arena;
/* @casm-mem addr=0x0896 */
extern uint8_t __far *debug_dialog_ptr;
/* @casm-mem addr=0x9CB4 */
extern int32_t debug_memory_dialog;
/* @casm-mem addr=0x9CBC */
extern int32_t debug_memory_stack;
/* @casm-mem addr=0x0A4A */
extern uint8_t debug_memory_section[];
/* @casm-mem addr=0x0A43 */
extern uint8_t debug_memory_file[];

/* @casm-func addr=0x1FD2 seg=0x0000 size=86 cc=far-caller no-prologue label=ovl_01_thunk_0FD8 */
void ovl01_routine_0fd8(void) {
  debug_memory_arena = ovl_31_thunk_127A__far_191F_027A();
  debug_memory_dialog = *(int32_t __far *)(debug_dialog_ptr + 0x4a);
  {
    int16_t heap = crt_sbrk_helper();
    ovl01_debug_memory_heap_lo = heap;
    ovl01_debug_memory_heap_hi = 0;
  }
  debug_memory_stack = (int32_t)(int16_t)stack_measure_usage();
  {
    int16_t work = ovl01_heap_mark_27b2;
    ovl01_debug_memory_work_lo = work;
    ovl01_debug_memory_work_hi = 0;
  }
  {
    /* @casm loc=bx form=lea */ uint8_t *section = debug_memory_section;
    /* @casm loc=ax form=lea */ uint8_t *file = debug_memory_file;
    /* @casm loc=dx form=sub-zero */ uint16_t variant = 0;
    ovl01_debug_dialog(section, file, variant);
  }
  return;
}

/* Find a visible colony by name and center the viewport on it. */
/* @casm-func addr=0x2028 seg=0x0000 size=205 cc=far-caller locals="int16_t colony_idx, int16_t matching_colony" label=ovl_01_thunk_1000 pad-after=1 */
void ovl01_routine_1000(void) {
  int16_t colony_idx;
  int16_t matching_colony;
  matching_colony = -1;
  {
    int16_t found = /* @casm stage=after-push */ ovl01_read_city_search(/* @casm form=lea */ city_search_section, /* @casm form=lea */ city_search_key, /* @casm form=lea */ city_search_text, 23);
    /* @casm branch=near */ if (/* @casm form=or */ found != 0) goto done;
    colony_idx = found;
  }
  goto test_search;
next_colony:
  {
    int16_t count = colony_count;
    if (colony_idx >= count) goto found_colony;
  }
  select_colony(colony_idx);
  {
    uint8_t *name = ovl01_selected_colony;
    /* @casm form=inc */ ++name;
    /* @casm form=inc */ ++name;
    if (/* @casm form=or */ crt_stricmp(ovl01_dialog_input_buf, name) != 0) goto advance_colony;
  }
  if ((int16_t)ovl01_view_nation_word >= 4) goto accept_colony;
  {
    /* @casm loc=bx */ uint8_t *colony = ovl01_selected_colony;
    /* @casm loc=ax form=sub-zero */ uint16_t terrain = (uint8_t)(/* @casm order=rtl */ ovl01_screen_read_word((uint16_t)colony[0], (uint16_t)colony[1]));
    /* @casm loc=cl */ uint8_t nation = view_nation;
    uint16_t mask = 16;
    mask <<= nation;
    if ((mask & terrain) != 0) goto accept_colony;
  }
  if (ovl01_debug_reveal_all == 0) goto advance_colony;
accept_colony:
  {
    int16_t index = colony_idx;
    matching_colony = index;
  }
advance_colony:
  /* @casm form=inc */ ++colony_idx;
test_search:
  if ((int16_t)matching_colony < 0) goto next_colony;
found_colony:
  if ((int16_t)matching_colony >= 0) {
    ovl01_configure_unit_menu_items_veneer();
    {
      (/* @casm stage=after-push order=rtl form=keep-sp */ update_viewport_position((uint16_t)ovl01_selected_colony[0], (uint16_t)ovl01_selected_colony[1], 0));
    }
    return;
  }
  draw_display_viewport_inner_18606(0, (uint8_t __far *)ovl01_dialog_input_buf);
  (/* @casm form=lea */ turn_overlay_dialog(dialog_key_nocity_a5a));
done:
  return;
}
/* @casm-mem addr=0x0372 */
extern uint16_t ovl01_palette_cycling_disabled;
/* @casm-stub addr=0x191F:0x0262 cc=far-caller reg-args=ax,dx */
extern void ovl01_set_option_bit(uint16_t index, uint16_t enabled);
/* @casm-stub addr=0x181F:0x03F4 cc=far-callee */
extern void ovl01_upload_vga_palette_callee(uint16_t lo, uint16_t hi);

/* Present and apply the game options dialog. */
/* @casm-func addr=0x20F6 seg=0x0000 size=323 cc=far-caller no-prologue label=ovl_01_thunk_1090 pad-after=1 */
void ovl01_routine_1090(void) {
  ovl_23_thunk_126E__far_191F_026E();
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x8000;
    ovl01_set_option_bit(1, v);
  }
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x4000;
    ovl01_set_option_bit(2, v);
  }
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x1000;
    ovl01_set_option_bit(3, v);
  }
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x0800;
    ovl01_set_option_bit(4, v);
  }
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x0400;
    ovl01_set_option_bit(5, v);
  }
  {
    uint16_t v = ((uint16_t)ovl01_options_hi << 8) & 0x0200;
    ovl01_set_option_bit(6, v);
  }
  {
    uint16_t m = ((uint16_t)ovl01_options_hi << 8) & 0x0100;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(7, v);
  }
  {
    /* @casm loc=dl */ uint8_t b = ovl01_options_lo;
    uint16_t v = (uint16_t)b & 0x0080;
    ovl01_set_option_bit(8, v);
  }
  turn_overlay_dialog(/* @casm form=lea */ dialog_key_gameoptions_a61);
  game_options &= 0x207f;
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(1) != 0) {
    ovl01_options_hi |= 0x80;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(2) != 0) {
    ovl01_options_hi |= 64;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(3) != 0) {
    ovl01_options_hi |= 16;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(4) != 0) {
    ovl01_options_hi |= 8;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(5) != 0) {
    ovl01_options_hi |= 4;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(6) != 0) {
    ovl01_options_hi |= 2;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(7) == 0) {
    ovl01_options_hi |= 1;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(8) != 0) {
    ovl01_options_lo |= 0x80;
  }
  {
    uint16_t m = ((uint16_t)ovl01_options_hi << 8) & 0x0100;
    uint16_t v = (m < 1);
    ovl01_palette_cycling_disabled = v;
    if (/* @casm form=or */ v != 0) goto done;
  }
  ovl01_upload_vga_palette_callee(0xfc00, 0xa000);
done:
  return;
}

/* Present and apply the colony options dialog. */
/* @casm-func addr=0x223A seg=0x0000 size=403 cc=far-caller no-prologue label=ovl_01_thunk_1108 pad-after=1 */
void ovl01_routine_1108(void) {
  ovl_23_thunk_126E__far_191F_026E();
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0002;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(1, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0001;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(2, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0080;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(3, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0040;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(4, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0020;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(5, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0010;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(6, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0008;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(7, v);
  }
  {
    uint16_t m = (uint16_t)ovl01_colony_options_lo & 0x0004;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(8, v);
  }
  {
    uint16_t m = ((uint16_t)ovl01_colony_options_hi << 8) & 0x0100;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(9, v);
  }
  {
    uint16_t m = ((uint16_t)ovl01_colony_options_hi << 8) & 0x0200;
    uint16_t v = (m < 1);
    ovl01_set_option_bit(10, v);
  }
  turn_overlay_dialog(/* @casm form=lea */ dialog_key_colonyoptions_a6d);
  ovl01_colony_options_word &= 0xfc00;
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(1) == 0) {
    ovl01_colony_options_lo |= 2;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(2) == 0) {
    ovl01_colony_options_lo |= 1;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(3) == 0) {
    ovl01_colony_options_lo |= 0x80;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(4) == 0) {
    ovl01_colony_options_lo |= 64;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(5) == 0) {
    ovl01_colony_options_lo |= 32;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(6) == 0) {
    ovl01_colony_options_lo |= 16;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(7) == 0) {
    ovl01_colony_options_lo |= 8;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(8) == 0) {
    ovl01_colony_options_lo |= 4;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(9) == 0) {
    ovl01_colony_options_hi |= 1;
  }
  if (/* @casm form=or */ ovl_23_thunk_1306__far_191F_0306(10) == 0) {
    ovl01_colony_options_hi |= 2;
  }
  return;
}

/* @casm-func addr=0x23CE seg=0x0000 size=150 cc=far-caller no-prologue label=ovl_01_thunk_0F24 */
void ovl01_routine_0f24(void) {
  int16_t option;
  ovl_23_thunk_126E__far_191F_026E();
  {
    int16_t index = 1;
    int16_t value = audio_paused;
    ovl_23_thunk_1262__far_191F_0262(index, value);
  }
  {
    int16_t index = 2;
    int16_t value = audio_enabled;
    ovl_23_thunk_1262__far_191F_0262(index, value);
  }
  {
    int16_t index = 3;
    int16_t value = ovl01_audio_option_3;
    ovl_23_thunk_1262__far_191F_0262(index, value);
  }
  (/* @casm form=lea */ turn_overlay_dialog(dialog_key_soundoptions_a7b));
  audio_paused = ovl_23_thunk_1306__far_191F_0306(1);
  audio_enabled = ovl_23_thunk_1306__far_191F_0306(2);
  option = ovl_23_thunk_1306__far_191F_0306(3);
  ovl01_audio_option_3 = option;
  ovl01_tutorial_flags_6 &= 0xf1;
  if (audio_paused != 0) {
    ovl01_tutorial_flags_6 |= 2;
  }
  if (audio_enabled != 0) {
    ovl01_tutorial_flags_6 |= 4;
  }
  if (/* @casm form=or */ option != 0) {
    ovl01_tutorial_flags_6 |= 8;
  }
  if (audio_enabled == 0) goto lock;
  if (audio_paused == 0) goto lock;
  if (/* @casm form=or */ option != 0) goto done;
lock:
#ifdef __CASM__
  atexit_push_or_dispatch(1);
#else
  ovl30_atexit_push_or_dispatch(1);
#endif
done:
  return;
}
/* @casm-mem addr=0x0A88 */
extern uint8_t pickmusic_key[];
/* @casm-mem addr=0x0A92 */
extern uint8_t music_key_a92[];
/* @casm-mem addr=0x0AA3 */
extern uint8_t music_key_aa3[];
/* @casm-mem addr=0x0AB0 */
extern uint8_t music_key_ab0[];
/* @casm-stub addr=0x191F:0x033C cc=far-caller */
extern void ovl01_select_dialog_choice_133C(uint16_t dlg_lo, uint16_t dlg_hi, int16_t choice_id, int16_t flag);

/* Select the current music track or a track from a regional group. */
/* @casm-func addr=0x2464 seg=0x0000 size=551 cc=far-caller locals="int16_t choice, uint16_t dlg_hi, uint16_t dlg_lo, int16_t next_track" label=ovl_01_thunk_0F54 pad-after=1 */
void ovl01_routine_0f54(void) {
  int16_t choice;
  uint16_t dlg_hi;
  uint16_t dlg_lo;
  int16_t next_track;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t z = 0;
    choice = z;
    next_track = z;
    dlg_hi = z;
    dlg_lo = z;
  }
  /* @casm switch=dense pad=nop */ switch (music_track) {
    case 32: choice = 1; /* @casm branch=near */ break;
    case 33: choice = 2; /* @casm branch=near */ break;
    case 34: choice = 3; /* @casm branch=near */ break;
    case 35: choice = 4; /* @casm branch=near */ break;
    case 36: choice = 5; /* @casm branch=near */ break;
    case 37: choice = 6; /* @casm branch=near */ break;
    case 38: choice = 7; /* @casm branch=near */ break;
    case 39: choice = 8; /* @casm branch=near */ break;
    case 57: choice = 9; /* @casm branch=short pad=nop */ break;
    case 56: choice = 10; /* @casm branch=short pad=nop */ break;
    case 58: choice = 11; /* @casm branch=short pad=nop */ break;
    case 59: choice = 12; /* @casm branch=short pad=nop */ break;
    case 40: case 41: case 42: case 43: case 44: case 45:
      choice = 13; /* @casm branch=short pad=nop */ break;
    case 46: case 47: case 48: case 49:
      choice = 14; /* @casm branch=short pad=nop */ break;
    case 50: case 51: case 53: case 54:
      choice = 15; /* @casm branch=short pad=nop */ break;
  }
  {
    /* @casm wide=dx:ax */ uint32_t dlg = ovl01_load_dialog_1182_bx_ax_dx(
      /* @casm form=lea */ city_search_section,
      /* @casm form=lea */ pickmusic_key,
      choice);
    dlg_lo = (uint16_t)dlg;
    dlg_hi = (uint16_t)(dlg >> 16);
    if (/* @casm form=or */ dlg != 0) goto preselect_track;
    /* @casm branch=near */ goto done;
preselect_track:
    if (choice == 0) goto run_music_dialog;
    ovl01_select_dialog_choice_133C((uint16_t)dlg, dlg_hi, choice, 1);
  }
run_music_dialog:
  choice = ovl01_run_dialog_116A_w(dlg_lo, dlg_hi);
  ovl01_free_dialog_11A8(dlg_lo, dlg_hi);
  {
    /* @casm loc=ax form=sub-zero */ uint16_t z = 0;
    dlg_hi = z;
    dlg_lo = z;
    if (choice > (int16_t)z) goto choose_track;
    /* @casm branch=near */ goto done;
  }
choose_track:
  {
    int16_t track_val;
    /* @casm switch=dense pad=nop */ switch (choice) {
      case 1: next_track = 32; /* @casm branch=near */ break;
      case 2: next_track = 33; /* @casm branch=near */ break;
      case 3: next_track = 34; /* @casm branch=near */ break;
      case 4: next_track = 35; /* @casm branch=near */ break;
      case 5: next_track = 36; /* @casm branch=near */ break;
      case 6: next_track = 37; /* @casm branch=near */ break;
      case 7: next_track = 38; /* @casm branch=near */ break;
      case 8: next_track = 39; /* @casm branch=near */ break;
      case 9: next_track = 57; /* @casm branch=near */ break;
      case 10: next_track = 56; /* @casm branch=near */ break;
      case 11: next_track = 58; /* @casm branch=near */ break;
      case 12: next_track = 59; /* @casm branch=short pad=nop */ break;
      case 13:
        track_val = /* @casm form=lea */ turn_overlay_dialog(music_key_a92);
        choice = track_val;
        if (/* @casm form=or */ track_val == 0) break;
        track_val += 0x28;
store_track:
        next_track = track_val;
        break;
      case 14:
        track_val = /* @casm form=lea */ turn_overlay_dialog(music_key_aa3);
        choice = track_val;
        if (/* @casm form=or */ track_val == 0) break;
        track_val += 0x2d;
        /* @casm branch=short pad=nop */ goto store_track;
      case 15:
        track_val = /* @casm form=lea */ turn_overlay_dialog(music_key_ab0);
        choice = track_val;
        if (track_val > 2) {
          /* @casm form=inc */ ++track_val;
          choice = track_val;
        }
        if (/* @casm form=or */ track_val == 0) break;
        track_val += 0x31;
        goto store_track;
    }
  }
  if (next_track == 0) goto done;
  {
    int16_t trk = next_track;
    music_track = trk;
    decode_sound_flags(trk);
  }
done:
  return;
}
/* @casm-mem addr=0x0AC3 */
extern uint8_t debug_options_section[];
/* @casm-mem addr=0x0ABB */
extern uint8_t debug_options_file[];

/* @casm-func addr=0x268C seg=0x0000 size=105 cc=far-caller locals="int16_t option_index" label=ovl_01_thunk_0F18 pad-after=1 */
void ovl01_routine_0f18(void) {
  int16_t option_index;
  ovl_23_thunk_126E__far_191F_026E();
  option_index = 0;
set_choice:
  {
    int16_t choice = option_index;
    /* @casm loc=cx form=dir-r */ uint16_t shift = choice;
    /* @casm form=inc */ ++choice;
    {
      /* @casm loc=cl */ uint8_t low = (uint8_t)shift;
      /* @casm loc=cx form=sub-zero */ uint16_t widened = low;
      uint16_t mask = 1;
      mask <<= widened;
      mask &= ovl01_debug_option_mask;
      ovl_23_thunk_1262__far_191F_0262(choice, mask);
    }
  }
  /* @casm form=inc */ ++option_index;
  if (option_index < 7) goto set_choice;
  {
    /* @casm loc=bx form=lea */ uint8_t *section = debug_options_section;
    /* @casm loc=ax form=lea */ uint8_t *file = debug_options_file;
    /* @casm loc=dx form=sub-zero */ uint16_t variant = 0;
    ovl01_debug_dialog(section, file, variant);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    ovl01_debug_option_mask = zero;
    option_index = zero;
  }
  goto test_choice;
get_choice:
  {
    /* @casm loc=ax */ int16_t choice = option_index;
    /* @casm form=inc */ ++choice;
    {
      /* @casm loc=ax */ uint16_t result = ovl_23_thunk_1306__far_191F_0306(choice);
      /* @casm loc=ax */ uint16_t enabled = -(int16_t)(result < 1);
      /* @casm form=inc */ ++enabled;
      {
        /* @casm loc=cl */ uint8_t shift = (uint8_t)option_index;
        enabled <<= shift;
        ovl01_debug_option_mask |= enabled;
      }
    }
  }
  /* @casm form=inc */ ++option_index;
test_choice:
  if (option_index < 7) goto get_choice;
  return;
}
/* @casm-mem addr=0x0AC9 */
extern uint8_t ovl01_key_retire_confirm[];
/* @casm-mem addr=0x0AD0 */
extern uint8_t ovl01_key_quit_confirm[];
/* @casm-mem addr=0x0AD4 */
extern uint8_t ovl01_key_europe_war_block[];
/* @casm-mem addr=0x0AE3 */
extern uint8_t ovl01_debug_europe_file[];
/* @casm-mem addr=0x0AED */
extern uint8_t ovl01_debug_europe_section[];
/* @casm-mem addr=0x0AF3 */
extern uint8_t ovl01_debug_report_file[];
/* @casm-mem addr=0x0AFD */
extern uint8_t ovl01_debug_report_section[];
/* @casm-mem addr=0x0B03 */
extern uint8_t ovl01_debug_indep_file[];
/* @casm-mem addr=0x0B0A */
extern uint8_t ovl01_debug_indep_section[];
/* @casm-mem addr=0x0B10 */
extern uint8_t ovl01_debug_unit_war_file[];
/* @casm-mem addr=0x0B18 */
extern uint8_t ovl01_debug_unit_war_section[];
/* @casm-mem addr=0x0B1E */
extern uint8_t ovl01_debug_unit_file[];
/* @casm-mem addr=0x0B25 */
extern uint8_t ovl01_debug_unit_section[];
/* @casm-mem addr=0x0B2B */
extern uint8_t ovl01_debug_ship_file[];
/* @casm-mem addr=0x0B31 */
extern uint8_t ovl01_debug_ship_section[];
/* @casm-mem addr=0x0B37 */
extern uint8_t ovl01_debug_owner_file[];
/* @casm-mem addr=0x0B3F */
extern uint8_t ovl01_debug_owner_section[];
/* @casm-mem addr=0x0B45 */
extern uint8_t ovl01_debug_owner_war_file[];
/* @casm-mem addr=0x0B4E */
extern uint8_t ovl01_debug_owner_war_section[];
/* @casm-mem addr=0x0B54 */
extern uint8_t ovl01_debug_reveal_file[];
/* @casm-mem addr=0x0B5C */
extern uint8_t ovl01_debug_reveal_section[];
/* @casm-mem addr=0x0B62 */
extern uint8_t ovl01_debug_human_file[];
/* @casm-mem addr=0x0B6B */
extern uint8_t ovl01_debug_human_section[];
/* @casm-mem addr=0x0B71 */
extern uint8_t ovl01_debug_ai_only_file[];
/* @casm-mem addr=0x0B79 */
extern uint8_t ovl01_debug_ai_only_section[];
/* @casm-mem addr=0x0B7F */
extern uint8_t ovl01_debug_sound_file[];
/* @casm-mem addr=0x0B85 */
extern uint8_t ovl01_debug_sound_section[];
/* @casm-mem addr=0x539C */
extern int16_t ovl01_unit_count;
/* @casm-mem addr=0x8D50 */
extern int16_t ovl01_current_colony_plus4;
/* @casm-mem addr=0x314A */
extern uint8_t unit_colony_by_offset[];
/* @casm-mem addr=0x5AD9 */
extern uint8_t tribe_flags_by_offset[];
/* @casm-mem addr=0x543F */
extern uint8_t player_is_ai_by_offset[];
/* @casm-stub addr=0x181F:0x095C cc=far-caller */
extern int16_t ovl01_create_unit(int16_t unit_type, int16_t owner, int16_t x, int16_t y);
/* @casm-stub addr=0x181F:0x0614 cc=far-caller */
extern int16_t ovl01_find_nearest_colony(int16_t x, int16_t y, int16_t nation, int16_t region);
/* @casm-stub addr=0x181F:0x0D84 cc=far-caller */
extern int16_t ovl01_find_colony_site(int16_t x, int16_t y, int16_t nation, int16_t colony);
/* @casm-stub addr=0x181F:0x05FA cc=far-caller */
extern void ovl01_select_europe_screen(int16_t nation, int16_t mode);
/* @casm-stub addr=0x191F:0x0436 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ovl01_confirm_dialog_1436(uint8_t *section, uint8_t *file, int16_t initial);
/* @casm-stub addr=0x181F:0x0A1A cc=far-caller */
extern int16_t ovl01_type_value_a(int16_t type_index);
/* @casm-stub addr=0x191F:0x023C cc=far-caller */
extern uint32_t ovl01_create_dialog_123C(int16_t flags, uint16_t buf_lo, uint16_t buf_hi);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ovl01_append_choice_1176_w(uint16_t dlg_lo, uint16_t dlg_hi, uint32_t text, int16_t identifier);
/* @casm-stub addr=0x181F:0x0022 cc=far-caller */
extern uint32_t ovl01_find_nth_string(int16_t index);
/* @casm-stub addr=0x3C34 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0ef4_veneer(void);
/* @casm-stub addr=0x3C39 seg=0x0000 cc=far-caller */
extern void ovl01_mark_active_unit_waiting_veneer(void);
/* @casm-stub addr=0x3C3E seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f0c_veneer(void);
/* @casm-stub addr=0x3C43 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f18_veneer(void);
/* @casm-stub addr=0x3C52 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f48_veneer(void);
/* @casm-stub addr=0x3C5C seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f60_veneer(void);
/* @casm-stub addr=0x3C66 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f84_veneer(void);
/* @casm-stub addr=0x3C7A seg=0x0000 cc=far-caller */
extern void ovl01_routine_0fb4_veneer(void);
/* @casm-stub addr=0x3C7F seg=0x0000 cc=far-caller */
extern void ovl01_routine_0fc0_veneer(void);
/* @casm-stub addr=0x3C89 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0fd8_veneer(void);
/* @casm-stub addr=0x3C8E seg=0x0000 cc=far-caller */
extern void ovl01_routine_0fe4_veneer(void);
/* @casm-stub addr=0x3C98 seg=0x0000 cc=far-caller */
extern void ovl01_routine_1000_veneer(void);
/* @casm-stub addr=0x3C9D seg=0x0000 cc=far-caller */
extern void ovl01_routine_100c_veneer(void);
/* @casm-stub addr=0x3CA7 seg=0x0000 cc=far-caller */
extern void ovl01_report_debug_counts_veneer(void);
/* @casm-stub addr=0x3CB1 seg=0x0000 cc=far-caller */
extern void ovl01_routine_103c_veneer(void);
/* @casm-stub addr=0x3CBB seg=0x0000 cc=far-caller */
extern void ovl01_set_viewport_scroll_mode_veneer(int16_t mode);
/* @casm-stub addr=0x3CC0 seg=0x0000 cc=far-caller */
extern void ovl01_routine_1060_veneer(void);
/* @casm-stub addr=0x3CD9 seg=0x0000 cc=far-caller */
extern void ovl01_refresh_active_unit_budget_veneer(void);
/* @casm-stub addr=0x3CE3 seg=0x0000 cc=far-caller */
extern void ovl01_routine_10b4_veneer(void);
/* @casm-stub addr=0x3CF2 seg=0x0000 cc=far-caller */
extern void ovl01_routine_10d8_veneer(void);
/* @casm-stub addr=0x3D01 seg=0x0000 cc=far-caller */
extern void ovl01_routine_10fc_veneer(void);
/* @casm-stub addr=0x3D0B seg=0x0000 cc=far-caller */
extern void ovl01_routine_1114_veneer(void);

/* Dispatch the map menu command, including debug commands. */
/* @casm-func addr=0x26F6 seg=0x0000 size=2374 cc=far-caller locals="int16_t choice, int16_t report_result, uint16_t dlg_hi, uint16_t dlg_lo, int16_t player, int16_t unit_type, int16_t pad_0e, int16_t pad_10, int16_t tribe, int16_t terrain, int16_t owner, int16_t site, int16_t new_unit, int16_t nation, int16_t tribe_count" label=ovl_01_thunk_0F78 */
void ovl01_routine_0f78(int16_t command_id) {
  int16_t choice;
  int16_t report_result;
  uint16_t dlg_hi;
  uint16_t dlg_lo;
  int16_t player;
  /* @casm loc=stack init=uninit */ int16_t unit_type;
  int16_t pad_0e;
  int16_t pad_10;
  int16_t tribe;
  int16_t terrain;
  int16_t owner;
  int16_t site;
  int16_t new_unit;
  int16_t nation;
  int16_t tribe_count;
  /* @casm loc=ax */ int16_t work;
  /* @casm loc=bx */ uint8_t *dlg_section;
  /* @casm loc=ax */ uint8_t *dlg_file;
  uint16_t dlg_variant;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t z = 0;
    dlg_hi = z;
    dlg_lo = z;
  }
  work = command_id;
  if (work == 0x1A) goto cmd_save_game;
  /* @casm flags=reuse branch=near */ if (work > 26) goto dispatch_high;
  /* @casm form=dec */ --work;
  if (work == 0) goto cmd_game_options;
  /* @casm form=dec */ --work;
  if (work == 0) goto cmd_colony_options;
  /* @casm form=dec */ --work;
  if (work == 0) goto cmd_sound_options;
  /* @casm form=dec */ --work;
  if (work == 0) goto cmd_music_options;
  /* @casm branch=near */ goto done;
cmd_game_options:
  ovl01_routine_1090_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_colony_options:
  ovl01_routine_1108_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_sound_options:
  ovl01_routine_0f24_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_music_options:
  ovl01_routine_0f54_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_save_game:
  ovl_26_thunk_132E__far_191F_032E();
  /* @casm branch=near */ goto done;
cmd_load_game:
  work = (int16_t)ovl_26_thunk_1320__far_191F_0320();
  report_result = work;
#ifndef __CASM__
  (void)report_result;
#endif
  /* @casm branch=near */ if (/* @casm form=or */ work == 0) goto redraw;
  /* @casm form=dec */ --work;
confirm_end_session:
  /* @casm form=dec */ --work;
  if (work == 0) goto end_session;
  /* @casm branch=near */ goto done;
end_session:
  session_active = 0;
  /* @casm branch=near pad=nop */ goto done;
cmd_request_independence:
  ovl_06_thunk_1312__far_191F_0312();
  /* @casm branch=near */ goto done;
cmd_retire:
  /* @casm form=lea */ dlg_section = city_search_section;
  /* @casm form=lea */ dlg_file = ovl01_key_retire_confirm;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm form=dec */ --work;
  if (work == 0) goto retire_confirmed;
  /* @casm branch=near */ goto done;
retire_confirmed:
  if ((ovl01_options_lo & 16) != 0) goto end_session;
  advance_turn_inner_18764();
  /* @casm branch=short pad=nop */ goto end_session;
cmd_quit:
  /* @casm form=lea */ dlg_section = city_search_section;
  /* @casm form=lea */ dlg_file = ovl01_key_quit_confirm;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm branch=short pad=nop */ goto confirm_end_session;
cmd_recenter_selection:
  if (unit_selection_mode != 0) goto cmd_next_selection;
cmd_recenter_view:
  update_viewport_position(viewport_target_x, viewport_target_y, 1);
  /* @casm branch=near */ goto done;
cmd_next_selection:
  (/* @casm form=shared-call order=rtl */ ovl01_routine_0f9c_veneer(0));
  /* @casm branch=near pad=nop */ goto done;
cmd_configure_menu:
  ovl01_configure_unit_menu_items_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_europe_screen:
  if ((ovl01_options_lo & 1) == 0) goto cmd_europe_choose;
  if (ovl01_debug_reveal_all != 0) goto cmd_europe_choose;
  turn_overlay_dialog(/* @casm form=lea */ ovl01_key_europe_war_block);
  /* @casm branch=near */ goto done;
cmd_europe_choose:
  if (ovl01_debug_reveal_all == 0) goto cmd_europe_current_view;
  status_message_index = 4;
  dlg_variant = ovl01_view_nation_word;
  /* @casm form=inc */ ++dlg_variant;
  /* @casm form=lea */ dlg_section = ovl01_debug_europe_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_europe_file;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  choice = work;
  /* @casm branch=near */ if (/* @casm form=or */ work <= 0) goto done;
  (/* @casm form=shared-call order=rtl */ ovl01_select_europe_screen(/* @casm form=dec */ --work, -1));
report_shown:
  /* @casm branch=near */ goto done;
cmd_europe_current_view:
  if (ovl01_debug_reveal_nation < 0) goto cmd_europe_active_nation;
  (/* @casm form=shared-call order=rtl */ ovl01_select_europe_screen(ovl01_debug_reveal_nation, -1));
  /* @casm branch=short pad=nop */ goto report_shown;
cmd_europe_active_nation:
  (/* @casm form=shared-call order=rtl */ ovl01_select_europe_screen(ovl01_active_nation_word, -1));
  goto report_shown;
cmd_find_colony:
  ovl01_routine_1000_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_zoom_out:
  work = ovl01_zoom_level;
  /* @casm form=dec */ --work;
set_scroll:
  (/* @casm form=shared-call order=rtl */ ovl01_set_viewport_scroll_mode_veneer(work));
  /* @casm branch=near */ goto done;
cmd_zoom_in:
  work = ovl01_zoom_level;
  /* @casm form=inc */ ++work;
  goto set_scroll;
cmd_select_zoom:
  work = 41;
  work -= command_id;
  goto set_scroll;
cmd_terrain_view:
  ovl01_routine_0f60_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_choose_unit:
  (/* @casm form=shared-call order=rtl */ ovl01_routine_0f90_veneer(viewport_target_x, viewport_target_y));
  goto report_shown;
cmd_fortify:
  ovl01_routine_0f0c_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_wait:
  ovl01_mark_active_unit_waiting_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_load_cargo:
  ovl01_routine_0f84_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_unload_cargo:
  ovl01_routine_103c_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_force_next_unit:
  ovl01_routine_1060_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_refresh_movement:
  ovl01_refresh_active_unit_budget_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_jettison_cargo:
  ovl01_routine_10b4_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_disband_unit:
  ovl01_routine_10d8_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_found_colony:
  ovl01_routine_0fe4_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_clear_forest:
  ovl01_routine_100c_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_build_road:
  ovl01_routine_1114_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_depart_for_europe:
  ovl01_routine_0fb4_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_move_to_colony:
  ovl01_routine_10fc_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_assign_trade_route:
  ovl01_routine_0ef4_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_terrain_info:
  if (ovl01_view_nation_word >= 4) goto show_terrain;
  {
    /* @casm loc=ax form=sub-zero */ uint16_t tile = (uint8_t)ovl01_screen_read_word(viewport_target_x, viewport_target_y);
    /* @casm loc=cl */ uint8_t shift = (uint8_t)ovl01_view_nation_word;
    uint16_t mask = 16;
    mask <<= shift;
    if ((mask & tile) != 0) goto show_terrain;
  }
  /* @casm branch=near */ if (ovl01_debug_reveal_all == 0) goto done;
show_terrain:
  (/* @casm form=shared-call */ ovl_22_thunk_1428__far_191F_0428(terrain = get_terrain_type_ex(viewport_target_x, viewport_target_y)));
  /* @casm branch=near */ goto redraw;
cmd_nation_report:
  work = ovl01_view_nation_word;
  nation = work;
  if (ovl01_debug_reveal_all != 0) {
    status_message_index = 5;
    dlg_variant = work;
    /* @casm form=inc */ ++dlg_variant;
    /* @casm form=lea */ dlg_section = ovl01_debug_report_section;
    /* @casm form=lea */ dlg_file = ovl01_debug_report_file;
    work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
    choice = work;
    /* @casm form=dec */ --work;
    nation = work;
  }
  /* @casm branch=near */ if (nation < 0) goto done;
  if (command_id == 72) ovl_05_thunk_141A__far_191F_041A(nation);
  if (command_id == 65) ovl_05_thunk_140C__far_191F_040C(nation);
  if (command_id == 66) ovl_05_thunk_13FE__far_191F_03FE(nation);
  if (command_id == 67) ovl_05_thunk_13F0__far_191F_03F0(nation);
  if (command_id == 68) ovl_05_thunk_13E2__far_191F_03E2(nation);
  if (command_id == 69) ovl_05_thunk_13D4__far_191F_03D4(nation);
  if (command_id == 70) ovl_05_thunk_13C6__far_191F_03C6(nation);
  if (command_id == 71) ovl_05_thunk_13B8__far_191F_03B8(nation);
  if (command_id != 73) goto redraw;
  if ((ovl01_options_hi & 32) == 0) goto cmd_show_report_summary;
  advance_turn_inner_18764();
  /* @casm branch=short pad=nop */ goto redraw;
cmd_show_report_summary:
  (/* @casm form=shared-call order=rtl */ ovl_05_thunk_13AA__far_191F_03AA(1));
  /* @casm branch=short pad=nop */ goto redraw;
cmd_create_trade_route:
  ovl_18_thunk_139C__far_191F_039C();
  /* @casm branch=near */ goto done;
cmd_edit_trade_route:
  (/* @casm form=shared-call order=rtl */ ovl_18_thunk_138E__far_191F_038E(-1));
  /* @casm branch=near */ goto done;
cmd_delete_trade_route:
  ovl_18_thunk_1380__far_191F_0380();
  /* @casm branch=near */ goto done;
cmd_encyclopedia:
  work = command_id;
  work -= 112;
  (/* @casm form=shared-call order=rtl */ ovl_22_thunk_1372__far_191F_0372(work));
redraw:
  init_display_and_redraw();
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_independence:
  if (ovl01_rebel_percent_word < 75) goto cmd_independence_clamp;
  if ((ovl01_tutorial_flags_1 & 128) == 0) goto cmd_independence_options;
cmd_independence_clamp:
  ovl01_rebel_percent_word = 75;
  /* @casm branch=near */ if (display_lookup_secondary_index >= 0) goto done;
  ovl_06_thunk_1364__far_191F_0364();
  /* @casm branch=near */ goto done;
cmd_independence_options:
  if ((ovl01_options_lo & 1) != 0) goto cmd_independence_intervention;
  ovl_06_thunk_1356__far_191F_0356();
  /* @casm branch=near pad=nop */ goto done;
cmd_independence_intervention:
  if ((ovl01_options_lo & 2) != 0) goto cmd_independence_debug_dialog;
  ovl_06_thunk_1348__far_191F_0348();
  /* @casm branch=near pad=nop */ goto done;
cmd_independence_debug_dialog:
  ovl01_options_lo |= 32;
  /* @casm form=lea */ dlg_section = ovl01_debug_indep_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_indep_file;
  /* @casm form=sub-zero */ dlg_variant = 0;
  ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_create_unit:
  /* @casm branch=near */ if (ovl01_unit_count >= COL_PATCH_MAX_UNITS) goto done;
  work = ovl01_active_nation_word;
  owner = work;
  new_unit = -1;
create_menu:
  status_message_index = 1;
  if ((ovl01_options_lo & 1) == 0) goto create_menu_basic;
  /* @casm form=lea */ dlg_section = ovl01_debug_unit_war_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_unit_war_file;
  /* @casm branch=short pad=nop */ goto create_menu_show;
create_menu_basic:
  /* @casm form=lea */ dlg_section = ovl01_debug_unit_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_unit_file;
create_menu_show:
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  choice = work;
  /* @casm branch=near pad=nop */ goto create_dispatch;
create_1:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(0, owner, viewport_target_x, viewport_target_y));
create_done:
  /* @casm branch=near pad=nop */ goto create_after;
create_2:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(2, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_3:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(1, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_4:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(3, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_5:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(5, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_6:
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(11, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_7:
  new_unit = ovl01_create_unit(12, owner, viewport_target_x, viewport_target_y);
  {
    /* @casm loc=ax */ int16_t colony = ovl01_find_nearest_colony(viewport_target_x, viewport_target_y, owner, -1);
    int16_t offset = new_unit * UNIT_STRIDE;
    unit_colony_by_offset[offset] = (uint8_t)colony;
  }
  /* @casm branch=near */ goto create_after;
create_8:
  work = ovl01_create_unit(10, owner, viewport_target_x, viewport_target_y);
  new_unit = work;
  {
    int16_t offset = work * UNIT_STRIDE;
    unit_profession_by_offset[offset] = 1;
  }
  /* @casm branch=near pad=nop */ goto create_after;
create_9:
  {
    /* @casm loc=dx form=sub-zero */ uint16_t zero = 0;
    status_message_index = zero;
    /* @casm form=lea */ dlg_section = ovl01_debug_ship_section;
    /* @casm form=lea */ dlg_file = ovl01_debug_ship_file;
    work = ovl01_debug_dialog(dlg_section, dlg_file, zero);
  }
  choice = work;
  /* @casm branch=near */ if (/* @casm form=or */ work <= 0) goto create_after;
  new_unit = (/* @casm form=shared-call-anchor order=rtl */ ovl01_create_unit(work + 12, owner, viewport_target_x, viewport_target_y));
  /* @casm branch=near pad=nop */ goto create_done;
create_10:
  if ((ovl01_options_lo & 1) != 0) goto create_10_native;
  work = ovl01_find_colony_site(viewport_target_x, viewport_target_y, -1, -1);
  site = work;
#ifndef __CASM__
  (void)site;
#endif
  /* @casm branch=near */ if (/* @casm form=or */ work < 0) goto create_after;
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(choice + 9, ovl01_current_colony_plus4, viewport_target_x, viewport_target_y));
  /* @casm branch=short pad=nop */ goto create_done;
create_10_native:
  if (choice < 12) goto create_10_primary;
  work = display_lookup_secondary_index;
  /* @casm branch=short pad=nop */ goto create_10_owner;
create_10_primary:
  work = display_lookup_primary_index;
create_10_owner:
  owner = work;
  if (choice == 10) unit_type = 9;
  if (choice == 11) unit_type = 7;
  if (choice == 12) unit_type = 6;
  if (choice == 13) unit_type = 8;
  new_unit = (/* @casm form=shared-call order=rtl */ ovl01_create_unit(unit_type, work, viewport_target_x, viewport_target_y));
  /* @casm branch=near pad=nop */ goto create_done;
create_14:
  status_message_index = 2;
  if ((ovl01_options_lo & 1) != 0) goto create_14_native;
  /* @casm form=lea */ dlg_section = ovl01_debug_owner_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_owner_file;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm form=dec */ --work;
  owner = work;
  if (/* @casm form=or */ work >= 0) goto create_after;
  work = ovl01_active_nation_word;
create_14_owner:
  owner = work;
  goto create_after;
create_14_native:
  /* @casm form=lea */ dlg_section = ovl01_debug_owner_war_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_owner_war_file;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm form=dec */ --work;
  owner = work;
  /* @casm form=dec */ --work;
  if (work == 0) goto create_14_secondary;
  work = display_lookup_primary_index;
  /* @casm branch=short pad=nop */ goto create_14_owner;
create_14_secondary:
  work = display_lookup_secondary_index;
  /* @casm branch=short pad=nop */ goto create_14_owner;
create_dispatch:
  /* @casm switch=dense */ switch (work) {
    case 1: goto create_1;
    case 2: goto create_2;
    case 3: goto create_3;
    case 4: goto create_4;
    case 5: goto create_5;
    case 6: goto create_6;
    case 7: goto create_7;
    case 8: goto create_8;
    case 9: goto create_9;
    case 10: goto create_10;
    case 11: goto create_10;
    case 12: goto create_10;
    case 13: goto create_10;
    case 14: goto create_14;
    default: goto create_after;
  }
create_after:
  /* @casm branch=near */ if (choice == 14) goto create_menu;
  /* @casm branch=near */ if (new_unit < 0) goto refresh;
  {
    int16_t offset = new_unit * UNIT_STRIDE;
    unit_field_1[offset] |= 240;
  }
  /* @casm branch=near */ goto refresh;
cmd_debug_options:
  ovl01_routine_0f18_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_add_tribe:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    tribe_count = zero;
    tribe = zero;
  }
  goto count_test;
count_tribe:
  {
    int16_t offset = tribe * 78;
    if ((tribe_flags_by_offset[offset] & 128) == 0) goto count_next;
  }
  /* @casm form=inc */ ++tribe_count;
count_next:
  /* @casm form=inc */ ++tribe;
count_test:
  if (tribe < 8) goto count_tribe;
  /* @casm branch=near */ if (tribe_count >= 8) goto refresh;
  {
    /* @casm wide=dx:ax */ uint32_t dlg = ovl01_create_dialog_123C(0x800, ovl01_dialog_theme_ptr_lo, ovl01_dialog_theme_ptr_hi);
    dlg_lo = (uint16_t)dlg;
    dlg_hi = (uint16_t)(dlg >> 16);
    /* @casm branch=near */ if (/* @casm form=or */ dlg == 0) goto refresh;
  }
  tribe = 0;
add_tribe:
  {
    int16_t offset = tribe * 78;
    if ((tribe_flags_by_offset[offset] & 128) != 0) goto add_next;
  }
  (/* @casm order=rtl */ ovl01_append_choice_1176_w(dlg_lo, dlg_hi,
      ovl01_find_nth_string(ovl01_type_value_a(tribe + 4)), /* @casm form=inc */ tribe + 1));
add_next:
  /* @casm form=inc */ ++tribe;
  if (tribe < 8) goto add_tribe;
  choice = ovl01_run_dialog_116A_w(dlg_lo, dlg_hi);
  ovl01_free_dialog_11A8(dlg_lo, dlg_hi);
  /* @casm branch=near */ if (choice <= 0) goto refresh;
  {
    /* @casm loc=ax */ int16_t index = choice;
    /* @casm form=dec */ --index;
    ovl_12_thunk_1442__far_191F_0442(index);
  }
  /* @casm branch=near */ goto refresh;
cmd_debug_reveal:
  if (ovl01_debug_reveal_all != 0) goto cmd_reveal_six_choices;
  if (ovl01_debug_reveal_nation < 0) goto cmd_reveal_five_choices;
cmd_reveal_six_choices:
  owner = 6;
  /* @casm branch=short pad=nop */ goto cmd_reveal_dialog;
cmd_reveal_five_choices:
  owner = 5;
cmd_reveal_dialog:
  status_message_index = 3;
  /* @casm form=lea */ dlg_section = ovl01_debug_reveal_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_reveal_file;
  dlg_variant = owner;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  choice = work;
  if (work == 5) {
    work = 1;
  } else {
    /* @casm form=sub-zero */ work = 0;
  }
  ovl01_debug_reveal_all = work;
  if (choice >= 5) {
    work = -1;
  } else {
    work = choice;
    /* @casm form=dec */ --work;
  }
  ovl01_debug_reveal_nation = work;
  if (ovl01_debug_reveal_all != 0) {
    ovl01_options_hi &= 127;
  }
  if (/* @casm form=or */ work < 0) goto refresh;
  /* @casm branch=short pad=nop */ goto set_view;
cmd_debug_human_player:
  status_message_index = 3;
  /* @casm form=lea */ dlg_section = ovl01_debug_human_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_human_file;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  choice = work;
  /* @casm branch=near */ if (/* @casm form=or */ work == 0) goto done;
  /* @casm form=dec */ --work;
  choice = work;
  player = 0;
  /* @casm loop=bottom-test */ do {
    int16_t offset = player * 52;
    player_is_ai_by_offset[offset] = 1;
    /* @casm form=inc */ ++player;
  } while (player < 4);
  if (choice >= 4) goto cmd_ai_only_dialog;
  {
    int16_t offset = choice * 52;
    player_is_ai_by_offset[offset] = 0;
  }
  work = choice;
  display_lookup_primary_index = work;
  ovl01_active_nation_word = work;
set_view:
  ovl01_view_nation_word = work;
refresh:
  (/* @casm form=shared-call order=rtl */ set_related_1900C(1));
  /* @casm branch=near */ goto done;
cmd_ai_only_dialog:
  /* @casm form=lea */ dlg_section = ovl01_debug_ai_only_section;
  /* @casm form=lea */ dlg_file = ovl01_debug_ai_only_file;
  /* @casm form=sub-zero */ dlg_variant = 0;
  work = ovl01_debug_dialog(dlg_section, dlg_file, dlg_variant);
  /* @casm form=dec */ --work;
  if (work == 0) goto cmd_ai_only_confirmed;
  /* @casm branch=near */ goto done;
cmd_ai_only_confirmed:
  ovl01_quit_to_title_flag = 1;
  /* @casm branch=near */ goto done;
cmd_debug_sound:
  {
    int16_t initial;
    /* @casm form=lea */ dlg_section = ovl01_debug_sound_section;
    /* @casm form=lea */ dlg_file = ovl01_debug_sound_file;
    initial = 1;
    work = ovl01_confirm_dialog_1436(dlg_section, dlg_file, initial);
  }
  /* @casm branch=near */ if (/* @casm form=or */ work != 0) goto done;
  decode_sound_flags(ovl01_debug_sound_id);
  /* @casm branch=near */ goto done;
cmd_debug_memory:
  ovl01_routine_0fd8_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_markers:
  ovl01_routine_0fc0_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_tile_regions:
  ovl01_routine_0f48_veneer();
  /* @casm branch=near pad=nop */ goto done;
cmd_debug_counts:
  ovl01_report_debug_counts_veneer();
  /* @casm branch=near pad=nop */ goto done;
dispatch_high:
  /* @casm branch=near */ if (work == 0x300) goto cmd_choose_unit;
  /* @casm flags=reuse branch=near */ if (work > 0x300) goto dispatch_3xx;
  /* @casm switch=dense branch=near */ switch (work) {
    case 0x1b: goto cmd_load_game;
    case 0x1c: goto cmd_request_independence;
    case 0x1e: goto cmd_retire;
    case 0x1f: goto cmd_quit;
    case 0x20: goto cmd_recenter_selection;
    case 0x21: goto cmd_configure_menu;
    case 0x22: goto cmd_europe_screen;
    case 0x23: goto cmd_find_colony;
    case 0x24: goto cmd_zoom_out;
    case 0x25: goto cmd_zoom_in;
    case 0x26: goto cmd_select_zoom;
    case 0x27: goto cmd_select_zoom;
    case 0x28: goto cmd_select_zoom;
    case 0x29: goto cmd_select_zoom;
    case 0x2a: goto cmd_terrain_view;
    case 0x2b: goto cmd_recenter_view;
    case 0x40: goto cmd_terrain_info;
    case 0x41: goto cmd_nation_report;
    case 0x42: goto cmd_nation_report;
    case 0x43: goto cmd_nation_report;
    case 0x44: goto cmd_nation_report;
    case 0x45: goto cmd_nation_report;
    case 0x46: goto cmd_nation_report;
    case 0x47: goto cmd_nation_report;
    case 0x48: goto cmd_nation_report;
    case 0x49: goto cmd_nation_report;
    case 0x50: goto cmd_edit_trade_route;
    case 0x51: goto cmd_create_trade_route;
    case 0x52: goto cmd_delete_trade_route;
    case 0x62: goto cmd_debug_create_unit;
    case 0x63: goto cmd_debug_options;
    case 0x65: goto cmd_debug_reveal;
    case 0x66: goto cmd_debug_human_player;
    case 0x67: goto cmd_debug_add_tribe;
    case 0x68: goto cmd_debug_independence;
    case 0x69: goto cmd_debug_sound;
    case 0x6a: goto cmd_debug_memory;
    case 0x6b: goto cmd_debug_markers;
    case 0x6c: goto cmd_debug_tile_regions;
    case 0x6f: goto cmd_debug_counts;
    case 0x70: goto cmd_encyclopedia;
    case 0x71: goto cmd_encyclopedia;
    case 0x72: goto cmd_encyclopedia;
    case 0x73: goto cmd_encyclopedia;
    case 0x74: goto cmd_encyclopedia;
    case 0x75: goto cmd_encyclopedia;
    case 0x76: goto cmd_encyclopedia;
    case 0x77: goto cmd_encyclopedia;
    default: goto done;
  }
dispatch_3xx:
  /* @casm switch=dense */ switch (work) {
    case 0x301: goto cmd_force_next_unit;
    case 0x302: goto cmd_fortify;
    case 0x303: goto cmd_fortify;
    case 0x304: goto cmd_wait;
    case 0x310: goto cmd_found_colony;
    case 0x311: goto cmd_found_colony;
    case 0x312: goto cmd_clear_forest;
    case 0x313: goto cmd_clear_forest;
    case 0x314: goto cmd_build_road;
    case 0x315: goto cmd_load_cargo;
    case 0x316: goto cmd_unload_cargo;
    case 0x320: goto cmd_move_to_colony;
    case 0x321: goto cmd_move_to_colony;
    case 0x322: goto cmd_assign_trade_route;
    case 0x323: goto cmd_depart_for_europe;
    case 0x330: goto cmd_refresh_movement;
    case 0x331: goto cmd_jettison_cargo;
    case 0x332: goto cmd_disband_unit;
    default: goto done;
  }
done:
  ovl01_routine_10e4_veneer();
  return;
}
/* @casm-stub addr=0x191F:0x045C cc=far-caller */
extern void menu_set_item_45c(uint16_t dialog_offset, uint16_t dialog_segment, uint16_t item_id, int16_t flag);

/* Handle scrolling, movement keys, and the hidden debug menu sequence. */
/* @casm-func addr=0x303C seg=0x0000 size=689 cc=far-caller locals="int16_t move_dir, int16_t cheat_advanced, int16_t handled" label=ovl_01_thunk_0FF0 pad-after=1 */
int16_t ovl01_routine_0ff0(void) {
  int16_t move_dir;
  int16_t cheat_advanced;
  int16_t handled;
  /* @casm loc=ax */ int16_t key;
  /* @casm loc=ax */ int16_t scroll_value;
  /* @casm loc=cx */ int16_t scroll_bound;
  handled = 1;
  move_dir = -1;
  cheat_advanced = 0;
  key = ovl01_last_key;
  {
    if (key == 0x111) goto toggle_menu;
    /* @casm flags=reuse branch=near */ if (key > 0x111) goto high_keys;
    /* @casm branch=near */ if (key == 0x33) goto scroll_down_page;
    /* @casm flags=reuse branch=near */ if (key > 0x33) goto mid_keys;
    /* @casm branch=near */ if (key == 0x32) goto scroll_down;
    /* @casm flags=reuse branch=near */ if ((uint16_t)key > 0x32) goto not_handled;
    {
      uint8_t low = (uint8_t)key;
      /* @casm branch=near */ if ((low -= 0x11) == 0) goto confirm_exit;
      /* @casm branch=near */ if ((low -= 7) == 0) goto confirm_exit;
      if ((low -= 3) == 0) goto confirm_exit;
      /* @casm branch=near */ if ((low -= 0x16) == 0) goto scroll_right_page;
    }
    /* @casm branch=near pad=nop2 */ goto not_handled;
  }
toggle_menu:
  {
    /* @casm loc=ax */ int16_t flag = (int16_t)(ovl01_options_hi << 8) & 0x2000;
    if (flag == 0) goto check_sequence;
toggle_apply:
    (/* @casm form=shared-call-anchor anchor=first order=rtl */ menu_set_item_45c(menu_dialog_offset, menu_dialog_segment, /* @casm form=imm8 */ 6, flag));
  }
  setup_display_buffer(1);
  ovl01_options_hi ^= 0x20;
  /* @casm branch=near */ goto done;
check_sequence:
  if (ovl01_cheat_key_stage != 0) goto check_second;
  /* @casm form=share-tail */ if (ovl01_last_key == 0x111) goto advance_sequence;
  /* @casm branch=short pad=nop */ goto done;
check_second:
  if (ovl01_cheat_key_stage != 1) goto check_toggle_key;
  if (ovl01_last_key == 0x117) goto advance_sequence;
  /* @casm branch=near */ goto done;
advance_sequence:
  /* @casm form=inc */ ++ovl01_cheat_key_stage;
  cheat_advanced = 1;
  /* @casm branch=near */ goto done;
check_toggle_key:
  /* @casm branch=near */ if (ovl01_last_key != 0x131) goto done;
  {
    int16_t flag = (int16_t)(ovl01_options_hi << 8) & 0x2000;
    (/* @casm form=shared-call order=rtl */ menu_set_item_45c(menu_dialog_offset, menu_dialog_segment, /* @casm form=imm8 */ 6, flag));
  }
  setup_display_buffer(1);
  ovl01_options_hi ^= 0x20;
  /* @casm branch=near */ goto done;
confirm_exit:
  {
    int16_t answer = (/* @casm form=lea */ turn_overlay_dialog(dialog_key_dosyes_b8b));
    /* @casm branch=near */ if ((/* @casm form=dec */ --answer) != 0) goto done;
  }
  session_active = 0;
  /* @casm branch=near */ goto done;
scroll_up:
{
  /* @casm form=dec */ --ovl01_scroll_y_tile;
  scroll_value = ovl01_scroll_y_tile;
  if (/* @casm form=or */ scroll_value < 0) scroll_value -= scroll_value;
  (/* @casm form=shared-call-anchor anchor=first order=rtl */ update_viewport_position(ovl01_scroll_x_tile, ovl01_scroll_y_tile = scroll_value, 1));
}
/* @casm branch=near */ goto done;
scroll_down:
{
  scroll_value = map_size_y;
  /* @casm form=dec */ --scroll_value;
  /* @casm form=inc */ ++ovl01_scroll_y_tile;
  if (scroll_value > ovl01_scroll_y_tile) scroll_value = ovl01_scroll_y_tile;
  (/* @casm form=shared-call pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile, ovl01_scroll_y_tile = scroll_value, 1));
}
/* @casm branch=near */ goto done;
scroll_left:
{
  /* @casm form=dec */ --ovl01_scroll_x_tile;
  scroll_value = ovl01_scroll_x_tile;
  if (/* @casm form=or */ scroll_value < 0) scroll_value -= scroll_value;
  (/* @casm form=shared-call-anchor pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile = scroll_value, ovl01_scroll_y_tile, 1));
}
/* @casm branch=near */ goto done;
scroll_right:
{
  scroll_value = map_size_x;
  /* @casm form=dec */ --scroll_value;
  /* @casm form=inc */ ++ovl01_scroll_x_tile;
  if (scroll_value > ovl01_scroll_x_tile) scroll_value = ovl01_scroll_x_tile;
  (/* @casm form=shared-call pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile = scroll_value, ovl01_scroll_y_tile, 1));
}
/* @casm branch=near */ goto done;
scroll_up_page:
{
  scroll_value = ovl01_scroll_page_step;
  ovl01_scroll_y_tile -= scroll_value;
  scroll_value = ovl01_scroll_y_tile;
  if (/* @casm form=or */ scroll_value < 0) scroll_value -= scroll_value;
  (/* @casm form=shared-call pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile, ovl01_scroll_y_tile = scroll_value, 1));
}
 goto done;
scroll_down_page:
{
  scroll_value = ovl01_scroll_page_step;
  ovl01_scroll_y_tile += scroll_value;
  scroll_value = ovl01_scroll_y_tile;
  scroll_bound = map_size_y;
  /* @casm form=dec */ --scroll_bound;
  if (scroll_value > scroll_bound) scroll_value = scroll_bound;
  (/* @casm form=shared-call order=rtl */ update_viewport_position(ovl01_scroll_x_tile, ovl01_scroll_y_tile = scroll_value, 1));
}
 goto done;
scroll_left_page:
{
  scroll_value = ovl01_scroll_page_step;
  ovl01_scroll_x_tile -= scroll_value;
  scroll_value = ovl01_scroll_x_tile;
  if (/* @casm form=or */ scroll_value < 0) scroll_value -= scroll_value;
  (/* @casm form=shared-call pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile = scroll_value, ovl01_scroll_y_tile, 1));
}
 goto done;
scroll_right_page:
{
  scroll_value = ovl01_scroll_page_step;
  ovl01_scroll_x_tile += scroll_value;
  scroll_value = ovl01_scroll_x_tile;
  scroll_bound = map_size_x;
  /* @casm form=dec */ --scroll_bound;
  if (scroll_value > scroll_bound) scroll_value = scroll_bound;
  (/* @casm form=shared-call pad=nop order=rtl */ update_viewport_position(ovl01_scroll_x_tile = scroll_value, ovl01_scroll_y_tile, 1));
}
 goto done;
dir_0:
  move_dir = 0;
  goto done;
dir_4:
  move_dir = 4;
  goto done;
dir_6:
  move_dir = 6;
  goto done;
dir_2:
  move_dir = 2;
  goto done;
dir_1:
  move_dir = 1;
  goto done;
dir_3:
  move_dir = 3;
  goto done;
dir_7:
  move_dir = 7;
  /* @casm branch=near */ goto done;
dir_5:
  move_dir = 5;
  /* @casm branch=near */ goto done;
mid_keys:
  {
    if (key == 0x37) goto scroll_left_page;
    /* @casm flags=reuse branch=short */ if (key > 0x37) goto mid_high;
    /* @casm branch=near */ if ((key -= 0x34) == 0) goto scroll_left;
    /* @casm branch=near */ if ((/* @casm form=dec */ key -= 2) == 0) goto scroll_right;
  }
not_handled:
  handled = 0;
  /* @casm pad=nop */ goto done;
mid_high:
  {
    /* @casm branch=near */ if ((key -= 0x38) == 0) goto scroll_up;
    /* @casm branch=near */ if ((/* @casm form=dec */ --key) == 0) goto scroll_up_page;
    /* @casm branch=near */ if ((key -= 0xd7) == 0) goto confirm_exit;
  }
  goto not_handled;
high_keys:
  {
    if (key == 0x148) goto dir_0;
    /* @casm flags=reuse branch=short */ if (key > 0x148) goto dense_keys;
    /* @casm branch=near */ if ((key -= 0x117) == 0) goto toggle_menu;
    /* @casm branch=near */ if ((key -= 0xe) == 0) goto toggle_menu;
    /* @casm branch=near */ if ((key -= 8) == 0) goto confirm_exit;
    /* @casm branch=near */ if ((key -= 4) == 0) goto toggle_menu;
    if ((key -= 0x16) == 0) goto dir_7;
  }
  goto not_handled;
dense_keys:
  /* @casm switch=dense */ switch (key) {
    case 0x149: goto dir_1;
    case KEY_LEFT: goto dir_6;
    case KEY_RIGHT: goto dir_2;
    case 0x14f: goto dir_5;
    case KEY_DOWN: goto dir_4;
    case 0x151: goto dir_3;
    default: goto not_handled;
  }
done:
  if (cheat_advanced == 0) {
    ovl01_cheat_key_stage = 0;
  }
  if (move_dir < 0) goto finish;
  if (unit_selection_mode == 0) {
    ovl_07_thunk_144E__far_191F_044E(x_offsets[move_dir], y_offsets[move_dir]);
  } else {
    scroll_viewport_by_direction(move_dir);
  }
  handled = 1;
finish:
  ovl01_routine_10e4_veneer();
  return handled;
}

/* @casm-func addr=0x32EE seg=0x0000 size=86 cc=far-caller locals="int16_t colony_idx, int16_t handled" label=ovl_01_thunk_0F30 */
int16_t ovl01_routine_0f30(void) {
  int16_t colony_idx;
  int16_t handled;
  handled = 1;
  {
    int16_t selector = ovl01_last_key;
    if ((selector -= 13) != 0) goto not_colony;
  }
  {
    int16_t colony = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
    colony_idx = colony;
    if (/* @casm form=or */ colony < 0) goto done;
    int16_t offset = colony * COLONY_STRIDE;
    uint8_t nation = view_nation;
    if (/* @casm form=dir-rm */ colony_nation_by_offset[offset] == nation) goto open_colony;
    if (ovl01_debug_reveal_all == 0) goto done;
  }
open_colony:
  (/* @casm form=keep-sp */ ovl_02_thunk_0608(colony_idx));
  return handled;
not_colony:
  handled = 0;
done:
  return handled;
}

/* @casm-func addr=0x3344 seg=0x0000 size=138 cc=far-caller locals="int16_t colony_idx, int16_t handled" label=ovl_01_thunk_0FA8 */
int16_t ovl01_routine_0fa8(void) {
  int16_t colony_idx;
  int16_t handled;
  handled = 1;
  {
    int16_t selector = ovl01_last_key;
    if ((selector -= 13) == 0) goto select_colony;
    if ((selector -= 19) != 0) goto not_handled;
  }
  if (ovl01_end_of_turn_flag == 0) goto select_unit;
end_turn:
  turn_processing = 0;
  return handled;
select_unit:
  ovl01_routine_0f9c_veneer(0);
  if (unit_selection_mode != 1) goto done;
  goto end_turn;
select_colony:
  {
    int16_t colony = find_colony_at_coords_validated(viewport_target_x, viewport_target_y);
    colony_idx = colony;
    if (/* @casm form=or */ colony < 0) goto no_colony;
    int16_t offset = colony * COLONY_STRIDE;
    uint8_t nation = view_nation;
    if (/* @casm form=dir-rm */ colony_nation_by_offset[offset] == nation) goto open_colony;
    if (ovl01_debug_reveal_all == 0) goto no_colony;
  }
open_colony:
  (/* @casm form=keep-sp */ ovl_02_thunk_0608(colony_idx));
  /* @casm pad=nop */ return handled;
no_colony:
  if (ovl01_end_of_turn_flag == 0) {
    goto done;
  }
  /* @casm branch=short pad=nop */ goto end_turn;
not_handled:
  handled = 0;
done:
  return handled;
}

/* Classify the mouse position as map, minimap, sidebar, or outside. */
/* @casm-func addr=0x33CE seg=0x0000 size=116 cc=far-caller locals="int16_t mouse_region" label=ovl_01_thunk_1048 */
int16_t ovl01_routine_1048(void) {
  int16_t mouse_region = 0;
  if ((int16_t)mouse_x < 0) goto check_minimap;
  if ((int16_t)mouse_y < 8) goto check_minimap;
  {
    int16_t right_edge = ovl01_map_pixel_width;
    if (mouse_x >= right_edge) goto check_minimap;
  }
  {
    int16_t bottom_edge = ovl01_map_pixel_height;
    bottom_edge += 8;
    if (bottom_edge <= mouse_y) goto check_minimap;
  }
  mouse_region = 1;
check_minimap:
  if ((int16_t)mouse_x < 0xfc) goto check_sidebar;
  if ((int16_t)mouse_y < 9) goto check_sidebar;
  if ((int16_t)mouse_x >= 0x134) goto check_sidebar;
  if ((int16_t)mouse_y >= 48) goto check_sidebar;
  mouse_region = 2;
check_sidebar:
  if (/* @casm form=or */ check_rect_contains_07E8(0xf1, 50, 79, 0x96) != 0) {
    mouse_region = 3;
  }
  return mouse_region;
}

/* @casm-func addr=0x3442 seg=0x0000 size=21 cc=far-caller label=ovl_01_thunk_1084 pad-after=1 */
void ovl01_routine_1084(int16_t cursor_id) {
  render_cursor_to_buffer(cursor_id, ovl01_cursor_sprite_lo, ovl01_cursor_sprite_hi);
  return;
}

/* @casm-func addr=0x3458 seg=0x0000 size=10 cc=far-caller no-prologue label=ovl_01_thunk_10A8 */
void ovl01_routine_10a8(void) {
  ovl01_routine_1084_veneer(1);
  return;
}

/* Process map mouse clicks and drag movement. */
/* @casm-func addr=0x3462 seg=0x0000 size=643 cc=far-caller locals="int16_t delta_x, int32_t now, int16_t delta_y, int16_t tile_x, int16_t tile_column, int16_t tile_y, int16_t pad_10, int16_t pad_12, int16_t pixel_y, int16_t colony, int16_t unit, int16_t handled, int16_t pad_1c, int16_t pad_1e" label=ovl_01_thunk_10CC pad-after=1 */
int16_t ovl01_routine_10cc(void) {
  int16_t delta_x;
  int32_t now;
  int16_t delta_y;
  int16_t tile_x;
  int16_t tile_column;
  int16_t tile_y;
  int16_t pad_10;
  int16_t pad_12;
  int16_t pixel_y;
  int16_t colony;
  int16_t unit;
  int16_t handled;
  int16_t pad_1c;
  int16_t pad_1e;
  int16_t work;
  handled = 0;
  work = ovl01_mouse_press_region;
  if (/* @casm form=dir-rm */ ovl01_mouse_hover_region == work) goto poll_mouse;
  /* @casm branch=near */ goto done;
poll_mouse:
  {
    /* @casm wide=dx:ax */ int32_t tick = get_timer_count_indirect();
    now = tick;
    if (mouse_new_press == 0) goto check_event;
    ovl01_drag_move_active = 0;
    ovl01_mouse_press_tick = tick;
  }
  ovl01_routine_10a8_veneer();
check_event:
  if (mouse_any_event != 0) goto check_menu;
  /* @casm branch=near */ goto finish;
check_menu:
  if (unit_selection_mode != 0) goto check_hold;
  if (mouse_button_selector == 0) goto check_hold;
  if (ovl01_drag_move_active != 0) goto check_hold;
  ovl01_configure_unit_menu_items_veneer();
check_hold:
  if (unit_selection_mode != 0) goto map_tile;
  {
    /* @casm wide=dx:ax */ int32_t held = now - ovl01_mouse_press_tick;
    if (/* @casm form=or */ held <= 20) goto map_tile;
  }
  ovl01_drag_move_active = 1;
  ovl01_routine_1084_veneer(2);
map_tile:
  work = mouse_y;
  work -= 8;
  pixel_y = work;
  work = mouse_x;
  {
    /* @casm loc=cl */ uint8_t zoom_shift = ovl01_tile_shift;
    /* @casm loc=bx */ int16_t tile_size = 16;
    tile_size >>= zoom_shift;
    work = work / tile_size;
    tile_column = work;
    work = pixel_y;
    work = work / tile_size;
  }
  {
    /* @casm loc=cx */ int16_t column = tile_column;
    column -= ovl01_viewport_origin_x;
    column += viewport_left;
    tile_x = column;
    work -= ovl01_viewport_origin_y;
    work += ds_832e_word;
    tile_y = work;
    if (unit_selection_mode != 1) goto check_click;
    if (column != ds_8540_word) goto move_cursor;
    if (work == ds_853e_word) goto check_click;
  }
move_cursor:
  if (ovl01_cursor_visible != 0) {
    render_viewport_cursor();
  }
  set_viewport_target(tile_x, tile_y);
  render_viewport_cursor();
  ovl_09_thunk_055E(1, 0);
check_click:
  if (mouse_click_event != 0) goto check_drag;
  /* @casm branch=near */ goto check_release;
check_drag:
  if (ovl01_drag_move_active != 0) goto drag_unit;
  /* @casm branch=near */ goto check_release;
drag_unit:
  handled = 1;
  work = active_unit;
  unit = work;
  {
    int16_t offset = work * UNIT_STRIDE;
    /* @casm loc=ax form=sub-zero */ uint16_t coord = unit_x_by_offset[offset];
    coord -= tile_x;
    coord = -coord;
    delta_x = coord;
    /* @casm form=sub-zero */ coord = unit_y_by_offset[offset];
    coord -= tile_y;
    coord = -coord;
    delta_y = coord;
  }
  ovl01_routine_10a8_veneer();
  if (delta_x <= 0) goto abs_x_negative;
  work = delta_x;
  /* @casm branch=short pad=nop */ goto abs_x_test;
abs_x_negative:
  work = delta_x;
  /* @casm form=not-inc */ work = -work;
abs_x_test:
  if (work > 1) goto set_goto;
  if (delta_y > 0) {
    work = delta_y;
  } else {
    work = delta_y;
    /* @casm form=not-inc */ work = -work;
  }
  if (work > 1) goto set_goto;
  if (delta_x != 0) goto step_unit;
  if (delta_y == 0) goto set_goto;
step_unit:
  if (delta_y <= 0) goto sign_y_nonpositive;
  work = 1;
  goto sign_y_done;
sign_y_nonpositive:
  if (delta_y < 0) goto sign_y_negative;
  /* @casm form=sub-zero */ work = 0;
  goto sign_y_done;
sign_y_negative:
  work = -1;
sign_y_done:
  (/* @casm order=rtl */ ovl_07_thunk_144E__far_191F_044E(
      /* `work - work` (== 0, work = AX just pushed) yields the original `sub ax,ax` arm. */
      /* @casm pad=nop */ (delta_x > 0 ? 1 : ((/* @casm form=imm8 */ delta_x >= 0) ? (work - work) : -1)),
      work));
  goto check_release;
set_goto:
  {
    int16_t offset = unit * UNIT_STRIDE;
    unit_order_by_offset[offset] = OVL01_ORDER_MOVE_TO;
    {
      uint8_t coordinate;
      coordinate = (uint8_t)tile_x;
      unit_target_x_by_offset[offset] = coordinate;
      coordinate = (uint8_t)tile_y;
      unit_target_y_by_offset[offset] = coordinate;
    }
  }
check_release:
  if (mouse_click_event != 0) goto check_release_drag;
  /* @casm branch=near */ goto finish;
check_release_drag:
  if (ovl01_drag_move_active == 0) goto release_click;
  /* @casm branch=near */ goto finish;
release_click:
  work = ((uint16_t)unit_selection_mode < 1);
  if (work == ovl01_cursor_visible) {
    render_viewport_cursor();
  }
  if (mouse_button_selector != 0) goto center_view;
  work = find_colony_at_coords_validated(tile_x, tile_y);
  colony = work;
  if (/* @casm form=or */ work < 0) goto select_unit;
  {
    int16_t offset = work * 202;
    uint8_t nation = view_nation;
    if (/* @casm form=dir-rm */ colony_nation_by_offset[offset] == nation) goto open_colony;
  }
  if (ovl01_debug_reveal_all == 0) goto select_unit;
open_colony:
  ovl_02_thunk_0608(colony);
  goto mark_handled;
select_unit:
  work = find_unit_at_tile(tile_x, tile_y);
  if (/* @casm form=or */ work < 0) goto center_view;
  {
    int16_t offset = work * UNIT_STRIDE;
    uint8_t owner = unit_field_1[offset];
    owner &= 15;
    if (owner != view_nation) goto center_view;
  }
  ovl01_routine_0f90_veneer(tile_x, tile_y);
mark_handled:
  handled = 1;
center_view:
  if (handled != 0) goto finish;
  update_viewport_position(tile_x, tile_y, 1);
finish:
  ovl01_routine_10e4_veneer();
done:
  return handled;
}

/* Translate minimap coordinates into a viewport location. */
/* @casm-func addr=0x36E6 seg=0x0000 size=107 cc=far-caller locals="int16_t view_x, int16_t view_y, int16_t reserved_frame_06, int16_t reserved_frame_08" label=ovl_01_thunk_0FCC pad-after=1 */
void ovl01_routine_0fcc(void) {
  int16_t view_x;
  int16_t view_y;
  int16_t reserved_frame_06;
  int16_t reserved_frame_08;
  if (mouse_click_event == 0) goto done;
  {
    int16_t row = mouse_y;
    row -= 9;
    row += ovl01_minimap_origin_y;
    view_y = row;
  }
  {
    int16_t max_x = map_size_x;
    /* @casm form=dec */ --max_x;
    /* @casm form=dec */ --max_x;
    view_x = (int16_t)(/* @casm order=rtl */ clamp_value((mouse_x - 252) + ovl01_minimap_origin_x, 1, max_x));
  }
  {
    int16_t max_y = map_size_y;
    /* @casm form=dec */ --max_y;
    /* @casm form=dec */ --max_y;
    view_y = (int16_t)(/* @casm order=rtl */ clamp_value(view_y, 1, max_y));
  }
  {
    int16_t old_x = ovl01_scroll_x_tile;
    if (view_x != old_x) goto move;
  }
  {
    int16_t old_y = ovl01_scroll_y_tile;
    if (view_y == old_y) goto done;
  }
move:
  (/* @casm form=reset-sp */ update_viewport_position(view_x, view_y, 1));
done:
  return;
}

/* @casm-func addr=0x3752 seg=0x0000 size=96 cc=far-caller locals="int16_t click_processed" label=ovl_01_thunk_1030 */
int16_t ovl01_routine_1030(void) {
  int16_t click_processed = 0;
  int16_t last_cursor = ovl01_mouse_press_region;
  if (/* @casm form=dir-rm */ ovl01_mouse_hover_region != last_cursor) goto done;
  if (mouse_click_event == 0) goto done;
  click_processed = 1;
  if (ovl01_cursor_visible != 0) {
    render_viewport_cursor();
  }
  if (ovl01_end_of_turn_flag == 0) goto choose;
  turn_processing = 0;
  /* @casm branch=short pad=nop */ goto done;
choose:
  if (unit_selection_mode != 1) goto configure;
  ovl01_routine_0f9c_veneer(0);
  goto done;
configure:
  ovl01_configure_unit_menu_items_veneer();
done:
  if (click_processed != 0) {
    render_viewport_cursor();
  }
  return click_processed;
}

/* @casm-func addr=0x37B2 seg=0x0000 size=80 cc=far-caller locals="int16_t click_result" label=ovl_01_thunk_1078 */
void ovl01_routine_1078(void) {
  int16_t click_result = 0;
  int16_t cursor_mode;
  cursor_mode = (ovl01_routine_1048_veneer());
  ovl01_mouse_hover_region = cursor_mode;
  if (mouse_new_press != 0) {
    ovl01_mouse_press_region = cursor_mode;
  }
  if (mouse_any_event == 0) goto finish;
  cursor_mode = ovl01_mouse_press_region;
  goto dispatch;
handle_unit:
  cursor_mode = (ovl01_routine_10cc_veneer());
store_result:
  click_result = cursor_mode;
  int16_t handler_value = click_result;
  return;
handle_scroll:
  ovl01_routine_0fcc_veneer();
  int16_t scroll_result = click_result;
  /* @casm pad=nop */ return;
handle_click:
  cursor_mode = (ovl01_routine_1030_veneer());
  goto store_result;
dispatch:
  /* @casm switch=dec-chain */ switch (cursor_mode) {
  case 1: goto handle_unit;
  case 2: goto handle_scroll;
  case 3: goto handle_click;
  default: goto finish;
  }
finish:
#ifdef __CASM__
  int16_t result = click_result;
#else
  ;
#endif
  return;
}
/* @casm-struct size=78 note="Ovl10Dialog view: selected command and the first menu group far pointer." */
struct Ovl01MenuDialog {
  /* @casm-field offset=0x00 size=2 type=uint16 */ uint16_t selection;
#ifndef __CASM__
  uint8_t reserved_02[54];
#endif
  /* @casm-field offset=0x38 size=2 type=uint16 */ uint16_t first_group_offset;
  /* @casm-field offset=0x3A size=2 type=uint16 */ uint16_t first_group_segment;
#ifndef __CASM__
  uint8_t reserved_3c[18];
#endif
};
/* @casm-mem addr=0x0896 */
extern struct Ovl01MenuDialog far *menu_dialog;
/* @casm-stub addr=0x191F:0x0472 cc=far-callee */
extern void ovl01_open_menu_group(uint16_t group_offset, uint16_t group_segment);
/* Ovl10 menu entry points (see ovl_10_thunk_147E/148A/1496); the dialog far pointer is passed as offset, segment. */
/* @casm-stub addr=0x191F:0x047E cc=far-callee reg-args=ax */
extern int16_t ovl01_menu_poll(int16_t activate, uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x191F:0x048A cc=far-callee reg-args=ax */
extern int16_t ovl01_menu_hotkey(uint16_t key, uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-stub addr=0x191F:0x0496 cc=far-callee reg-args=ax */
extern int16_t ovl01_menu_scan_key(uint16_t scan_code, uint16_t dialog_offset, uint16_t dialog_segment);
/* @casm-mem addr=0x97E8 */
extern int32_t current_tick;
/* @casm-mem addr=0x97EC */
extern int32_t cursor_blink_deadline;
/* Borland clears AX before these resident calls; model it as an explicit register argument. */
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void ovl01_poll_mouse_input(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void ovl01_wait_for_mouse_release(int16_t mode, uint16_t button_state);
/* @casm-stub addr=0x3C61 seg=0x0000 cc=far-caller */
extern void ovl01_routine_0f78_veneer(int16_t command_id);
/* @casm-stub addr=0x3C4D seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_0f30_veneer(void);
/* @casm-stub addr=0x3CCA seg=0x0000 cc=far-caller */
extern int16_t ovl01_routine_1078_veneer(void);

/* Poll keyboard and mouse events in map-selection mode. */
/* @casm-func addr=0x3802 seg=0x0000 size=739 cc=far-caller locals="int16_t has_key, int16_t done, int16_t alt_was_held, int16_t alt_now" label=ovl_01_thunk_10F0 pad-after=1 */
void ovl01_routine_10f0(void) {
  int16_t has_key;
  int16_t done;
  int16_t alt_was_held;
  int16_t alt_now;
  int16_t work;
  /* @casm wide=dx:ax init=uninit */ int32_t tick;
  done = 0;
  if (unit_selection_mode == 0) {
    ovl01_had_active_unit_this_turn = 1;
  }
  tick = get_timer_count_indirect();
  tick += 20;
  cursor_blink_deadline = tick;
  ovl01_cursor_visible = ((uint16_t)unit_selection_mode < 1);
  render_viewport_cursor();
  set_music_driver();
  {
    /* @casm loc=bx */ uint16_t bios_address = 0x40;
    dos_set_es(bios_address);
    bios_address = 0x17;
    work = ((uint16_t)dos_es_load8(bios_address) & 8);
    alt_was_held = work;
  }
poll:
#ifdef __EMSCRIPTEN__
  {
    extern int dos_hal_should_autosave(void);
    extern int16_t save_game_to_slot(int16_t slot);
    if (dos_hal_should_autosave()) {
      save_game_to_slot(8);
    }
  }
#endif
  select_music_for_state();
  current_tick = get_timer_count_indirect();
  /* @casm form=sub-zero */ ovl01_poll_mouse_input(0);
  work = keyboard_buffer_has_key();
  has_key = work;
  if (/* @casm form=or */ work != 0) goto refresh_deadline;
  if (/* @casm form=or */ ovl01_menu_poll(work, menu_dialog_offset, menu_dialog_segment) == 0) goto check_deadline;
refresh_deadline:
  if (ovl01_cursor_visible != 0) {
    tick = current_tick;
  } else {
    tick = current_tick;
    tick += 20;
  }
  cursor_blink_deadline = tick;
check_deadline:
  tick = current_tick;
  if (cursor_blink_deadline > tick) goto read_alt;
  render_viewport_cursor();
  tick = current_tick;
  tick += 20;
  cursor_blink_deadline = tick;
read_alt:
  {
    /* @casm loc=bx */ uint16_t bios_address = 0x40;
    dos_set_es(bios_address);
    bios_address = 0x17;
    work = ((uint16_t)dos_es_load8(bios_address) & 8);
    alt_now = work;
  }
  if (has_key != 0) goto handle_key;
  /* @casm branch=near */ goto check_menu;
handle_key:
  work = read_key();
  ovl01_last_key = work;
  /* @casm form=sub-zero */ work = 0;
  ovl01_key_handled = work;
  ovl01_alt_tap_armed = work;
  if (ovl01_last_key == 100) {
    ovl01_key_handled = 1;
  }
  if (/* @casm form=dir-rm */ ovl01_key_handled != work) goto try_dialog_key;
  if (ovl01_last_key >= 0xff) goto try_dialog_key;
  {
    /* @casm loc=bx */ int16_t key = ovl01_last_key;
    if ((ovl01_ctype_flags[key] & 2) == 0) goto try_dialog_key;
  }
  ovl01_last_key -= 32;
try_dialog_key:
  if (/* @casm form=dir-rm */ ovl01_key_handled == work) {
    ovl01_key_handled = (/* @casm order=ltr */ ovl01_menu_scan_key(ovl01_last_key, menu_dialog_offset, menu_dialog_segment));
  }
  if (ovl01_key_handled == 0) {
    ovl01_key_handled = (/* @casm order=ltr */ ovl01_menu_hotkey(ovl01_last_key, menu_dialog_offset, menu_dialog_segment));
  }
  if (ovl01_key_handled == 0) {
    ovl01_key_handled = (ovl01_routine_0ff0_veneer());
  }
  if (ovl01_key_handled != 0) goto key_done;
  if (unit_selection_mode == 0) {
    work = (ovl01_routine_0f30_veneer());
  } else {
    work = (ovl01_routine_0fa8_veneer());
  }
  ovl01_key_handled = work;
key_done:
  tick = get_timer_count_indirect();
  tick += 20;
  cursor_blink_deadline = tick;
  done = 1;
check_menu:
  if (has_key != 0) goto check_selection;
  {
    /* ES:BX = menu_dialog (les); test dialog->selection, then pass ES:BX back to the poller. */
    /* @casm loc=bx */ uint16_t dialog = menu_dialog_offset;
    dos_set_es(menu_dialog_segment);
    if (dos_es_load16(dialog) != 0) goto check_selection;
    (/* @casm order=rtl */ ovl01_menu_poll(1, dialog, dos_get_es()));
  }
  if ((/* @casm seg=es */ menu_dialog->selection) != 0) goto check_selection;
  done |= (ovl01_routine_1078_veneer());
check_selection:
  if ((/* @casm seg=es */ menu_dialog->selection) != 0) {
    done = 1;
    ovl01_routine_0f78_veneer(menu_dialog->selection);
  }
  /* @casm form=sub-zero */ work = 0;
  ovl01_wait_for_mouse_release(work, session_active);
  if (mouse_click_event != 0) goto clear_pending;
  if (mouse_any_event != 0) goto check_session;
clear_pending:
  if (ovl01_drag_move_active == 0) goto check_session;
  ovl01_drag_move_active = 0;
  ovl01_routine_10a8_veneer();
check_session:
  if (session_active == 0) goto session_state;
  work = poll_timer_deadline();
  if (/* @casm form=or */ work != 0) goto redraw;
  if (/* @casm form=dir-rm */ mouse_input_changed == work) goto session_state;
  if ((int16_t)mouse_y >= 7) goto session_state;
redraw:
  display_and_wait(0);
  setup_display_buffer(1);
session_state:
  if (session_active == 0) goto loop_test;
  if (ovl01_alt_tap_armed == 0) goto track_alt;
  if (alt_now != 0) goto track_alt;
  if (done != 0) goto track_alt;
  if (alt_was_held == 0) goto open_menu;
  alt_was_held = 0;
  ovl01_alt_tap_armed = alt_now;
  /* @casm branch=short pad=nop */ goto loop_test;
open_menu:
  done = 1;
  {
    /* ES:BX = menu_dialog (les); push dialog->first_group_segment, then first_group_offset. */
    /* @casm loc=bx */ uint16_t dialog = menu_dialog_offset;
    dos_set_es(menu_dialog_segment);
    ovl01_open_menu_group(dos_es_load16(dialog + 0x38), dos_es_load16(dialog + 0x3a));
  }
  goto loop_test;
track_alt:
  if (alt_was_held == 0) goto alt_released;
  if (alt_now == 0) goto alt_released;
  alt_was_held = 1;
  /* @casm branch=short pad=nop */ goto arm_alt;
alt_released:
  alt_was_held = 0;
arm_alt:
  if (alt_now == 0) goto disarm_alt;
  if (has_key != 0) goto disarm_alt;
  ovl01_alt_tap_armed = 1;
  /* @casm branch=short pad=nop */ goto loop_test;
disarm_alt:
  ovl01_alt_tap_armed = 0;
loop_test:
  if (done != 0) goto finish;
  /* @casm branch=near */ goto poll;
finish:
  ovl01_alt_tap_armed = 0;
  if (session_active == 0) goto out;
  if (ovl01_drag_move_active != 0) {
    ovl01_drag_move_active = 0;
    ovl01_routine_10a8_veneer();
  }
  select_music_for_state();
out:
  return;
}

/* Dispatch the pending order of the active unit. */
/* @casm-func addr=0x3AE6 seg=0x0000 size=130 cc=far-caller no-prologue label=ovl_01_thunk_1018 */
void ovl01_dispatch_active_unit_order(void) {
  /* @casm frame=none */
  int16_t order = Unit[active_unit].order;
  /* @casm branch=short pad=nop */ goto dispatch_order;
order_clear_forest:
  (/* @casm form=shared-call */ ovl_08_thunk_11C2__far_191F_01C2(active_unit));
order_done:
  /* @casm pad=nop */ return;
order_build_road:
  (/* @casm form=shared-call */ ovl_08_thunk_1216__far_191F_0216(active_unit));
  /* @casm pad=nop */ goto order_done;
order_move_to:
  (/* @casm form=shared-call */ ovl_08_thunk_14BA__far_191F_04BA(active_unit));
  /* @casm pad=nop */ goto order_done;
order_build_colony:
  (/* @casm form=shared-call */ ovl_08_thunk_11FA__far_191F_01FA(active_unit));
  /* @casm pad=nop */ goto order_done;
order_trade_route:
  ovl_08_thunk_12B2__far_191F_02B2(active_unit, 0);
  /* @casm pad=nop */ return;
order_fortify:
  (/* @casm form=shared-call */ ovl_08_thunk_14AC__far_191F_04AC(active_unit));
  /* @casm pad=nop */ goto order_done;
order_default:
  ovl01_routine_10f0_veneer();
  /* @casm pad=nop */ return;
dispatch_order:
  /* Borland biases this dense table by two with DEC AX; DEC AX. */
  /* @casm form=dec */ --order;
  /* @casm form=dec */ --order;
  /* @casm switch=dense form=switch-head pad=nop */
  switch (order) {
    case OVL01_ORDER_TRADE_ROUTE - OVL01_ORDER_TRADE_ROUTE: goto order_trade_route;
    case OVL01_ORDER_MOVE_TO - OVL01_ORDER_TRADE_ROUTE: goto order_move_to;
    case OVL01_ORDER_FORTIFY - OVL01_ORDER_TRADE_ROUTE: goto order_fortify;
    case OVL01_ORDER_BUILD_COLONY - OVL01_ORDER_TRADE_ROUTE: goto order_build_colony;
    case OVL01_ORDER_CLEAR_FOREST - OVL01_ORDER_TRADE_ROUTE: goto order_clear_forest;
    case OVL01_ORDER_BUILD_ROAD - OVL01_ORDER_TRADE_ROUTE: goto order_build_road;
    default: goto order_default;
  }
}

/* Run unit selection and map input until the turn or session ends. */
/* @casm-func addr=0x3B68 seg=0x0000 size=204 cc=far-caller locals="int16_t auto_order, int32_t timer_start" label=ovl_01_thunk_062C */
void ovl01_run_turn_selection(void) {
  int16_t auto_order;
  int32_t timer_start;
  {
    int16_t one = 1;
    turn_processing = one;
    set_related_1900C(one);
  }
  active_unit = -1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    ovl01_had_active_unit_this_turn = zero;
    ovl01_routine_0f9c_veneer(zero);
  }
  flush_keyboard_buffer();
select_next_action:
  auto_order = 0;
  if (unit_selection_mode != 0) goto process_selection;
  {
    int16_t unit = active_unit;
    if (/* @casm form=or */ check_unit_is_attackable() != 0) goto process_selection;
  }
  timer_start = get_timer_count_32();
  {
    int16_t res = ovl01_routine_0f9c_veneer(0);
    auto_order = res;
    if (/* @casm form=or */ res != 0) goto process_selection;
  }
  for (;;) {
    /* @casm wide=dx:ax */ int32_t now = get_timer_count_32();
    /* @casm wide=bx:cx */ int32_t deadline = timer_start + 30;
    if (now >= deadline) {
      break;
    }
  }
  flush_keyboard_buffer();
  if ((ovl01_options_lo & 0x80) != 0) {
    ovl01_show_unit_tutorial_near();
  }
process_selection:
  if (turn_processing == 0) goto test_turn_active;
  if (auto_order == 0) {
    ovl_09_thunk_055E(1, 0);
  }
  if (unit_selection_mode == 0) {
    ovl01_dispatch_active_unit_order_veneer();
  } else {
    ovl01_routine_10f0_veneer();
  }
test_turn_active:
  if (session_active == 0) goto done;
  if (turn_processing == 0) goto done;
  if (ovl01_quit_to_title_flag != 0) goto done;
  /* @casm branch=near */ goto select_next_action;
done:
  return;
}
/* @casm-thunk target=0x181F:0x0EF4 label=veneer_assign_route_181f */
/* @casm-thunk target=0x181F:0x0F00 label=veneer_wait_order_181f */
/* @casm-thunk target=0x181F:0x0F0C label=veneer_fortify_181f */
/* @casm-thunk target=0x181F:0x0F18 label=veneer_debug_options_181f */
/* @casm-thunk target=0x181F:0x0F24 label=veneer_sound_options_181f */
/* @casm-thunk target=0x181F:0x0F30 label=veneer_open_colony_on_enter_181f */
/* @casm-thunk target=0x181F:0x0F48 label=veneer_draw_tile_region_labels_181f */
/* @casm-thunk target=0x181F:0x0F54 label=veneer_music_options_181f */
/* @casm-thunk target=0x181F:0x0F60 label=veneer_terrain_display_181f */
/* @casm-thunk target=0x181F:0x0F78 label=veneer_menu_command_181f */
/* @casm-thunk target=0x181F:0x0F84 label=veneer_colony_load_181f */
/* @casm-thunk target=0x181F:0x0F90 label=veneer_choose_unit_181f */
/* @casm-thunk target=0x181F:0x0F9C label=veneer_select_next_unit_181f */
/* @casm-thunk target=0x181F:0x0FA8 label=veneer_handle_enter_or_space_181f */
/* @casm-thunk target=0x181F:0x0FB4 label=veneer_depart_for_europe_181f */
/* @casm-thunk target=0x181F:0x0FC0 label=veneer_render_debug_counts_181f */
/* @casm-thunk target=0x181F:0x0FCC label=veneer_minimap_click_181f */
/* @casm-thunk target=0x181F:0x0FD8 label=veneer_debug_memory_181f */
/* @casm-thunk target=0x181F:0x0FE4 label=veneer_found_colony_181f */
/* @casm-thunk target=0x181F:0x0FF0 label=veneer_handle_map_key_181f */
/* @casm-thunk target=0x191F:0x0000 label=veneer_find_colony_191f */
/* @casm-thunk target=0x191F:0x000C label=veneer_clear_forest_191f */
/* @casm-thunk target=0x191F:0x0018 label=veneer_dispatch_order_191f */
/* @casm-thunk target=0x191F:0x0024 label=veneer_report_debug_counts_191f */
/* @casm-thunk target=0x191F:0x0030 label=veneer_mouse_click_191f */
/* @casm-thunk target=0x191F:0x003C label=veneer_colony_unload_191f */
/* @casm-thunk target=0x191F:0x0048 label=veneer_mouse_region_191f */
/* @casm-thunk target=0x191F:0x0054 label=veneer_scroll_mode_191f */
/* @casm-thunk target=0x191F:0x0060 label=veneer_force_next_unit_191f */
/* @casm-thunk target=0x191F:0x006C label=veneer_configure_unit_menu_191f */
/* @casm-thunk target=0x191F:0x0078 label=veneer_mouse_region_click_191f */
/* @casm-thunk target=0x191F:0x0084 label=veneer_cursor_sprite_191f */
/* @casm-thunk target=0x191F:0x0090 label=veneer_game_options_191f */
/* @casm-thunk target=0x191F:0x009C label=veneer_refresh_unit_budget_191f */
/* @casm-thunk target=0x191F:0x00A8 label=veneer_reset_cursor_191f */
/* @casm-thunk target=0x191F:0x00B4 label=veneer_jettison_cargo_191f */
/* @casm-thunk target=0x191F:0x00C0 label=veneer_unit_type_flags_191f */
/* @casm-thunk target=0x191F:0x00CC label=veneer_map_mouse_input_191f */
/* @casm-thunk target=0x191F:0x00D8 label=veneer_disband_unit_191f */
/* @casm-thunk target=0x191F:0x00E4 label=veneer_update_menu_items_191f */
/* @casm-thunk target=0x191F:0x00F0 label=veneer_map_input_loop_191f */
/* @casm-thunk target=0x191F:0x00FC label=veneer_move_to_colony_191f */
/* @casm-thunk target=0x191F:0x0108 label=veneer_colony_options_191f */
/* @casm-thunk target=0x191F:0x0114 label=veneer_build_road_191f */
