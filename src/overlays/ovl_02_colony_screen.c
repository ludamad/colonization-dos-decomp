/* VROOMM overlay 02 — Colony screen rendering, worker management, cargo transfers,
 * production/build panels, and the interactive colony event loop.
 * Original executable payload offset 0x25900 (29,184 bytes).
 * Whole-function C99 with byte-exact DOS code generation through CASM annotations.
 * Function order and annotation-local layout follow the original executable.
 * Reserved frame words retain their BP offsets even when not used by host C.
 * Remaining CASM hints and shared-tail labels preserve DOS instruction selection. */
#ifdef __CASM__
#include "overlay_stubs.casm"
#else
#include "overlay_stubs.h"
#endif
#include "../defs/casm_idioms.h"
#include "../defs/col_patches.h"

/* Dialog layouts and DOS overlay imports. */
struct Ovl02WorkerChoiceDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
  uint8_t reserved_0b[23];
  int16_t choice_padding;
};
struct Ovl02WarehouseTypeName {
  int16_t name_id;
  uint8_t pad[12];
};
struct Ovl02UnitTypeName {
  int16_t name_id;
  uint8_t pad[12];
};
struct Ovl02UnitOptionsDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
};
struct Ovl02BuildChoiceDialog {
  uint8_t reserved_00[10];
  uint8_t flags;
};

/* @casm-stub addr=0x181F:0x0772 cc=far-callee reg-args=ax,dx,bx note="Same register and stack ABI as ovl_29_thunk_0772; this wrapper forwards its final AX." */
extern int16_t ovl02_update_colony_dialog(int16_t saved_ax, int16_t saved_dx, int16_t saved_bx, int16_t arg_06, int16_t arg_08, int16_t arg_0a, int16_t arg_0c);
/* @casm-stub addr=0x7074 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_toggle_colony_option(void);
/* @casm-stub addr=0x709C seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_select_cargo_unit(void);
/* @casm-stub addr=0x70A6 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_worker_shadow(int16_t worker_slot);
/* @casm-stub addr=0x70B0 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_render_colony_display_list(void);
/* @casm-stub addr=0x70D3 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_rect_outline(int16_t cargo_kind, int16_t outline_color);
/* @casm-stub addr=0x70E2 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_handle_colony_screen_action(int16_t key_code);
/* @casm-stub addr=0x70E7 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_build_panel_image(int16_t restore_panel, int16_t alternate_selection);
/* @casm-stub addr=0x70F1 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_clear_colony_cursor(void);
/* @casm-stub addr=0x70F6 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_assign_worker_to_colony_tile(void);
/* @casm-stub addr=0x7128 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_colony_purchase_offer(void);
/* @casm-stub addr=0x7141 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_unit_options(void);
/* @casm-stub addr=0x714B seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_hit_test_colony_build_panel(void);
/* @casm-stub addr=0x7169 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_select_colony_ship(void);
/* @casm-stub addr=0x7178 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_refresh_colony_census_deadlines(void);
/* @casm-stub addr=0x7182 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_handle_colony_worker_choices(int16_t restrict_to_nonfield_jobs);
/* @casm-stub addr=0x718C seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_colony_flag_dialog(void);
/* @casm-stub addr=0x7196 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_hit_test_colony_image(void);
/* @casm-stub addr=0x719B seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_poll_colony_census_deadline(void);
/* @casm-stub addr=0x71A0 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_render_build_item_detail(void);
/* @casm-stub addr=0x71B4 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_ship_options(void);
/* @casm-stub addr=0x71BE seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_consume_colony_worker_food(void);
/* @casm-stub addr=0x71C3 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_blit_colony_rectangle(int16_t x, int16_t y, int16_t width, int16_t flags);
/* @casm-stub addr=0x71EB seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_measure_nearby_unit_strength(int16_t strongest_owner_out, int16_t friendly_strength_out, int16_t opposing_strength_out);
/* @casm-stub addr=0x71F0 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_select_colony_cargo_quantity(void);
/* @casm-stub addr=0x71F5 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_colony_indexed_notice(int16_t message_index, int16_t unused_context, int16_t alternate_prefix);
/* @casm-mem addr=0x9CC8 */
extern uint16_t ovl02_ds_9cc8_word;
/* @casm-stub addr=0x71B9 seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_append_indexed_message(int16_t message_index);
/* @casm-stub addr=0x71AA seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_show_timed_text(int16_t repaint, int16_t duration, int16_t flags);
/* @casm-stub addr=0x7114 seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_refresh_colony(int16_t refresh_mode);
/* @casm-stub addr=0x7191 seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_show_colony_dialog(void);
/* @casm-stub addr=0x70EC seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_choose_colony_tile(void);
/* @casm-mem addr=0x0070 */
extern int16_t ovl02_ds_0070_word;
/* @casm-mem addr=0x017C */
extern int16_t ovl02_ds_017c_word;
/* @casm-mem addr=0x017E */
extern int16_t ovl02_ds_017e_word;
/* @casm-mem addr=0x024B */
extern uint8_t ovl02_ds_024b_byte;
/* @casm-mem addr=0x032E */
extern int16_t ovl02_ds_032e_word;
/* @casm-mem addr=0x0330 */
extern int16_t ovl02_ds_0330_word;
/* @casm-mem addr=0x0332 */
extern int16_t ovl02_ds_0332_word;
/* @casm-mem addr=0x0334 */
extern int16_t ovl02_ds_0334_word;
/* @casm-mem addr=0x0336 */
extern uint8_t ovl02_colony_option;
/* @casm-mem addr=0x0337 */
extern uint8_t ovl02_message_choice;
/* @casm-mem addr=0x0338 */
extern uint8_t ovl02_ds_0338_byte;
/* @casm-mem addr=0x033A */
extern uint8_t ovl02_ds_033a_byte;
/* @casm-mem addr=0x0342 */
extern int16_t ovl02_ds_0342_word;
/* @casm-mem addr=0x0344 */
extern int16_t ovl02_ds_0344_word;
/* @casm-mem addr=0x0346 */
extern int16_t ovl02_build_refresh;
/* @casm-mem addr=0x0348 */
extern int16_t ovl02_ds_0348_word;
/* @casm-mem addr=0x034A */
extern int16_t ovl02_ds_034a_word;
/* @casm-mem addr=0x034E */
extern int16_t ovl02_ds_034e_word;
/* @casm-mem addr=0x035C */
extern int16_t ovl02_ds_035c_word;
/* @casm-mem addr=0x0828 */
extern uint8_t ovl02_ds_0828_byte;
/* @casm-mem addr=0x0835 */
extern uint8_t ovl02_ds_0835_byte;
/* @casm-mem addr=0x083E */
extern int16_t ovl02_ds_083e_word;
/* @casm-mem addr=0x0840 */
extern int16_t ovl02_ds_0840_word;
/* @casm-mem addr=0x0890 */
extern int16_t ovl02_ds_0890_word;
/* @casm-mem addr=0x089E */
extern int16_t ovl02_ds_089e_word;
/* @casm-mem addr=0x08A0 */
extern int16_t ovl02_ds_08a0_word;
/* @casm-mem addr=0x0B98 */
extern int16_t ovl02_ds_0b98_word;
/* @casm-mem addr=0x0B9A */
extern uint8_t ovl02_ds_0b9a_byte;
/* @casm-mem addr=0x0B9B */
extern uint8_t ovl02_ds_0b9b_byte;
/* @casm-mem addr=0x0B9C */
extern uint8_t ovl02_ds_0b9c_byte;
/* @casm-mem addr=0x0B9D */
extern uint8_t ovl02_ds_0b9d_byte;
/* @casm-mem addr=0x0B9E */
extern uint8_t ovl02_ds_0b9e_byte;
/* @casm-mem addr=0x0B9F */
extern uint8_t ovl02_ds_0b9f_byte;
/* @casm-mem addr=0x0BB8 */
extern int16_t ovl02_message_context_pending;
/* @casm-mem addr=0x0D04 */
extern int16_t ovl02_ds_0d04_word;
/* @casm-mem addr=0x1F5C */
extern int16_t ovl02_ds_1f5c_word;
/* @casm-mem addr=0x1F66 */
extern int16_t ovl02_ds_1f66_word;
/* @casm-mem addr=0x1F68 */
extern int16_t ovl02_ds_1f68_word;
/* @casm-mem addr=0x5380 */
extern uint8_t ovl02_ds_5380_byte;
/* @casm-mem addr=0x5382 */
extern uint8_t ovl02_ds_5382_byte;
/* @casm-mem addr=0x5383 */
extern uint8_t ovl02_ds_5383_byte;
/* @casm-mem addr=0x5386 */
extern uint8_t ovl02_ds_5386_byte;
/* @casm-mem addr=0x5387 */
extern uint8_t ovl02_ds_5387_byte;
/* @casm-mem addr=0x53C2 */
extern int16_t ovl02_ds_53c2_word;
/* @casm-mem addr=0x8542 */
extern int16_t ovl02_selected_colony_offset;
/* @casm-mem addr=0x8D54 */
extern int16_t ovl02_panel_mode;
/* @casm-mem addr=0x8D56 */
extern int16_t ovl02_ds_8d56_word;
/* @casm-mem addr=0x8D58 */
extern int16_t ovl02_ds_8d58_word;
/* @casm-mem addr=0x8D5A */
extern int16_t ovl02_ds_8d5a_word;
/* @casm-mem addr=0x8D5C */
extern int16_t ovl02_ds_8d5c_word;
/* @casm-mem addr=0x8D5E */
extern int16_t ovl02_ds_8d5e_word;
/* @casm-mem addr=0x8D60 */
extern int16_t ovl02_ds_8d60_word;
/* @casm-mem addr=0x8D7C */
extern uint8_t ovl02_ds_8d7c_byte;
/* @casm-mem addr=0x8D7E */
extern uint8_t ovl02_ds_8d7e_byte;
/* @casm-mem addr=0x8D7E */
extern int16_t ovl02_ds_8d7e_word;
/* @casm-mem addr=0x9CB0 */
extern int16_t ovl02_ds_9cb0_word;
/* @casm-mem addr=0x9CB2 */
extern int16_t ovl02_ds_9cb2_word;
/* @casm-mem addr=0x9CB4 */
extern int16_t ovl02_ds_9cb4_word;
/* @casm-mem addr=0x9CB6 */
extern int16_t ovl02_ds_9cb6_word;
/* @casm-mem addr=0x9CCE */
extern int16_t ovl02_message_context_a;
/* @casm-mem addr=0x9CD0 */
extern int16_t ovl02_message_context_b;
/* @casm-mem addr=0xA88A */
extern uint8_t ovl02_ds_a88a_byte;
/* @casm-mem addr=0xA88B */
extern uint8_t ovl02_ds_a88b_byte;
/* @casm-mem addr=0xA88C */
extern uint8_t ovl02_ds_a88c_byte;
/* @casm-mem addr=0xA88D */
extern uint8_t ovl02_ds_a88d_byte;
/* @casm-mem addr=0xA88E */
extern uint8_t ovl02_ds_a88e_byte;
/* @casm-mem addr=0xA88F */
extern uint8_t ovl02_ds_a88f_byte;
/* @casm-mem addr=0xA890 */
extern uint8_t ovl02_ds_a890_byte;
/* @casm-mem addr=0x0C8D */
extern uint8_t ovl02_data_0c8d[];
/* @casm-mem addr=0x0C99 */
extern uint8_t ovl02_data_0c99[];
/* @casm-mem addr=0x0CD6 */
extern uint8_t ovl02_data_0cd6[];
/* @casm-mem addr=0x0D3D */
extern uint8_t ovl02_data_0d3d[];
/* @casm-mem addr=0x0D47 */
extern uint8_t ovl02_data_0d47[];
/* @casm-mem addr=0x9820 */
extern uint8_t ovl02_data_9820[];
/* @casm-mem addr=0x083A */
extern int16_t ovl02_word_083a;
/* @casm-mem addr=0x083C */
extern int16_t ovl02_word_083c;
/* @casm-mem addr=0x2DAC */
extern int16_t ovl02_word_2dac;
/* @casm-mem addr=0x2DAE */
extern int16_t ovl02_word_2dae;
/* @casm-mem addr=0x839E */
extern int16_t ovl02_word_839e;
/* @casm-mem addr=0x83A0 */
extern int16_t ovl02_word_83a0;
/* @casm-mem addr=0x83A2 */
extern int16_t ovl02_word_83a2;
/* @casm-mem addr=0x83A4 */
extern int16_t ovl02_word_83a4;
/* @casm-mem addr=0x939A */
extern int16_t ovl02_word_939a;
/* @casm-mem addr=0x93A6 */
extern int16_t ovl02_word_93a6;
/* @casm-mem addr=0x93AA */
extern int16_t ovl02_word_93aa;
/* @casm-mem addr=0x93A8 */
extern int16_t ovl02_word_93a8;
/* @casm-stub addr=0x181F:0x016E cc=far-caller note="Typed view of the resident dispatch target append_unit_type_format." */
extern void ovl02_append_formatted_unit_type(uint8_t *buffer, uint16_t format_id);
/* @casm-mem addr=0x2DE8 */
extern int16_t ovl02_word_2de8;
/* @casm-mem addr=0x2DF8 */
extern int16_t ovl02_word_2df8;
/* @casm-mem addr=0x2E10 */
extern int16_t ovl02_word_2e10;
/* @casm-mem addr=0x2E2E */
extern int16_t ovl02_word_2e2e;
/* @casm-mem addr=0x2E38 */
extern int16_t ovl02_word_2e38;
/* @casm-mem addr=0x2E60 */
extern int16_t ovl02_word_2e60;
/* @casm-mem addr=0x2EB8 */
extern int16_t ovl02_word_2eb8;
/* @casm-mem addr=0x93AE */
extern int16_t ovl02_word_93ae;
/* @casm-mem addr=0x97DC */
extern int16_t ovl02_word_97dc;
/* @casm-mem addr=0x97E0 */
extern int16_t ovl02_word_97e0;
/* @casm-mem addr=0x0260 */
extern int8_t ovl02_sprite_table_0260[];
/* @casm-mem addr=0x0840 */
extern uint16_t ovl02_ds_0840_u16;
/* @casm-mem addr=0x0842 */
extern int16_t ovl02_ds_0842_word;
/* @casm-mem addr=0x0844 */
extern int16_t ovl02_ds_0844_word;
/* @casm-mem addr=0x087C */
extern uint8_t ovl02_str_game_087c[];
/* @casm-mem addr=0x089E address-space=far */
extern uint8_t *ovl02_font_metrics_89e;
/* @casm-mem addr=0x0D30 */
extern uint8_t ovl02_str_renamecolony_0d30[];
/* @casm-mem addr=0x2DA8 */
extern int16_t ovl02_word_2da8;
/* @casm-mem addr=0x2DAA */
extern int16_t ovl02_word_2daa;
/* @casm-mem addr=0x93B2 */
extern int16_t ovl02_unit_type_text_ids[];
/* @casm-mem addr=0x97C0 */
extern int16_t ovl02_notice_text_ids[];
/* @casm-mem addr=0x083E address-space=far */
extern uint8_t *ovl02_far_083e_bytes;
/* @casm-mem addr=0x8D5A */
extern uint32_t ovl02_timer_8d5a;
/* @casm-mem addr=0x93A4 */
extern int16_t ovl02_word_93a4;
/* @casm-stub addr=0x707E seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_tile_panel(int16_t show_image);
/* @casm-stub addr=0x7083 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_panel_image(int16_t restore);
/* @casm-stub addr=0x70A1 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_work_tiles(int16_t restore);
/* @casm-stub addr=0x70DD seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_populate_colony_display_list(int16_t flush_screen);
/* @casm-stub addr=0x70FB seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_build_and_units(int16_t restore);
/* @casm-stub addr=0x7119 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_render_colony_stock_display(int16_t restore);
/* @casm-stub addr=0x711E seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_text_grid(int16_t text_index, int16_t x, int16_t y, int16_t style);
/* @casm-stub addr=0x71E6 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_format_colony_status_text(int16_t repaint);
/* @casm-stub addr=0x181F:0x00CE cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl02_draw_rect_outline_call(int16_t left, int16_t top, int16_t right, uint8_t color, int16_t bottom, int16_t surf_h, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x181F:0x00E2 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl02_restore_clip(int16_t x, int16_t y, int16_t left, int16_t height, int16_t width, int16_t top);
/* @casm-stub addr=0x181F:0x0114 cc=far-callee */
extern int16_t ovl02_measure_string(uint8_t far *text);
/* @casm-stub addr=0x181F:0x0444 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl02_blit_rect(int16_t x, int16_t y, int16_t width, int16_t height, int16_t dest_height, int16_t dest_stride, int16_t dest_offset, int16_t dest_segment, int16_t src_height, int16_t src_stride, int16_t src_offset, int16_t src_segment);
/* @casm-mem addr=0x3147 */
extern uint8_t ovl02_unit_owner_flags_3147[];
/* @casm-mem addr=0x8DC8 */
extern int16_t ovl02_table_8dc8[];
/* @casm-mem addr=0x8E32 */
extern int16_t ovl02_table_8e32[];
/* @casm-mem addr=0x8E5A */
extern int16_t ovl02_table_8e5a[];
/* @casm-mem addr=0x8D5E */
extern int32_t ovl02_timer_8d5e;
/* @casm-mem addr=0x0224 */
extern uint8_t ovl02_table_0224[];
/* @casm-mem addr=0x022A */
extern uint8_t ovl02_table_022a[];
/* @casm-mem addr=0x0337 */
extern uint8_t ovl02_byte_0337;
/* @casm-mem addr=0x0339 */
extern uint8_t ovl02_byte_0339;
/* @casm-mem addr=0x033E */
extern int16_t ovl02_word_033e;
/* @casm-mem addr=0x8D62 */
extern uint8_t ovl02_table_8d62[];
/* @casm-mem addr=0x8F87 */
extern int8_t ovl02_table_8f87[];
/* @casm-mem addr=0x8F88 */
extern int8_t ovl02_table_8f88[];
/* @casm-stub addr=0x7079 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_sprite_grid(int16_t a, int16_t b, int16_t c);
/* @casm-stub addr=0x70CE seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_sprite_shadow(int16_t a, int16_t b);
/* @casm-stub addr=0x717D seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_dispatch_mouse_event(void);
/* @casm-stub addr=0x71C3 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_blit_colony_rectangle_thunk(int16_t a, int16_t b, int16_t c, int16_t d);
/* @casm-stub addr=0x71C8 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_colony_slot_score(int16_t a, int16_t b, int16_t c, int16_t d);
/* @casm-stub addr=0x712D seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_show_and_refresh_colony_panel(void);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern int16_t ovl02_draw_sprite_clipped_call(int16_t sprite, int16_t *buffer_desc, int16_t x_pos, int16_t y_pos, int16_t dest_off, int16_t dest_seg);
/* @casm-stub addr=0x191F:0x0120 cc=far-callee reg-args=dx,bx,ax */
extern int16_t ovl02_prompt_rename_call(uint8_t *value, uint8_t *section, uint8_t *key, uint16_t extra);
/* @casm-stub addr=0x7150 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_format_build_item_detail(void);
/* @casm-stub addr=0x0D1D:0x0DAE cc=far-caller */
extern void ovl02_memset(int16_t *dst, int16_t val, int16_t len);
/* @casm-stub addr=0x191F:0x0870 cc=far-callee reg-args=ax */
extern void ovl02_sorted_insert_bytes(int16_t count, uint8_t far *vals, uint8_t far *idx);
/* @casm-stub addr=0x181F:0x0A7E cc=far-caller */
extern void ovl02_set_state_nibble(int16_t idx, int16_t val);
/* @casm-stub addr=0x181F:0x0204 cc=far-callee reg-args=ax */
extern int16_t ovl02_calc_string_pixel_width(int16_t flags, uint8_t far *str, int16_t font_off, int16_t font_seg);
/* @casm-stub addr=0x181F:0x01F0 cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_set_font_colors(int16_t c0, int16_t c1, int16_t c2, int16_t c3);
/* @casm-stub addr=0x181F:0x01FA cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_render_font_string(int16_t x, int16_t y, int16_t *surf, int16_t mode, uint8_t far *str, int16_t font_off, int16_t font_seg);
/* @casm-mem addr=0x0230 */
extern int8_t ovl02_table_0230[];
/* @casm-mem addr=0x0236 */
extern int8_t ovl02_table_0236[];
/* @casm-mem addr=0x089E */
extern int16_t ovl02_word_089e;
/* @casm-mem addr=0x08A0 */
extern int16_t ovl02_word_08a0;
/* @casm-mem addr=0x2EAE */
extern uint16_t ovl02_word_2eae;
/* @casm-mem addr=0x2EB0 */
extern uint16_t ovl02_word_2eb0;
/* @casm-mem addr=0x8EA6 */
extern uint8_t ovl02_table_8ea6[];
/* @casm-mem addr=0x8F82 */
extern uint8_t ovl02_table_8f82[];
/* @casm-mem addr=0x2E0A */
extern int16_t ovl02_word_2e0a;
/* @casm-mem addr=0x2DB4 */
extern int16_t ovl02_word_2db4;
/* @casm-mem addr=0x2DB6 */
extern int16_t ovl02_word_2db6;
/* @casm-mem addr=0x0BA7 */
extern uint8_t ovl02_comma_0ba7[];
/* @casm-mem addr=0x0BA9 */
extern uint8_t ovl02_comma_0ba9[];
/* @casm-mem addr=0x0BAB */
extern uint8_t ovl02_comma_0bab[];
/* @casm-stub addr=0x181F:0x01E6 cc=far-caller */
extern void ovl02_append_terrain_name(uint8_t *text, int16_t terrain);
/* @casm-mem addr=0x0174 */
extern int16_t ovl02_ds_0174_word;
/* @casm-mem addr=0x0176 */
extern int16_t ovl02_ds_0176_word;
/* @casm-stub addr=0x191F:0x08A4 cc=far-caller reg-args=dx,ax */
extern void ovl02_tier_thunk_08a4(int16_t tier, int16_t nation);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=dx,ax,bx */
extern int16_t ovl02_draw_sprite_clipped_xfirst(int16_t x_pos, int16_t sprite, int16_t *buffer_desc, int16_t y_pos, int16_t dest_off, int16_t dest_seg);
/* @casm-stub addr=0x181F:0x024A cc=far-callee reg-args=bx,dx,ax */
extern void ovl02_wt_render_unit_tile_parts(uint16_t tile_sprite, uint16_t y_offset, uint16_t sprite_index, uint16_t flags);
/* @casm-mem addr=0x5236 */
extern uint8_t ovl02_wt_table_5236[];
/* @casm-mem addr=0x8D9E */
extern int8_t ovl02_tile_grid_8d9e[];
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void ovl02_draw_sprite_clipped_farptr(int16_t sprite, int16_t *buffer_desc, int16_t x_pos, int16_t y_pos, uint8_t far *dest);
/* @casm-mem addr=0x543F */
extern uint8_t ovl02_player_control_543f[];
/* @casm-mem addr=0x9870 */
extern uint8_t ovl02_colony_rank_table_9870[];
/* @casm-mem addr=0x9800 */
extern int16_t ovl02_season_text_ids[];
/* @casm-mem addr=0x93A0 */
extern int16_t ovl02_word_93a0;
/* @casm-stub addr=0x181F:0x00B0 cc=far-caller */
extern void ovl02_render_text_dialog_far(int16_t repaint, uint8_t far *text);
/* @casm-stub addr=0x181F:0x0240 cc=far-callee reg-args=ax,dx,bx */
extern int16_t ovl02_layout_spacing(int16_t sprite, int16_t count, int16_t max_count, int16_t pad, int16_t *out_a, int16_t *out_b, int16_t span, int16_t span2, int16_t y, int16_t *x);
/* @casm-stub addr=0x7146 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_count_visible_colony_owners_c(int16_t kind, int16_t *out_index, int16_t *out_color, int16_t *out_extra);
/* @casm-stub addr=0x7155 seg=0x0000 cc=far-caller */
extern void ovl02_call_draw_colony_occupation_list_c(int16_t occupation, int16_t x, int16_t y, int16_t zone);
/* @casm-stub addr=0x70B5 seg=0x0000 cc=far-caller */
extern void ovl02_call_draw_colony_owner_list_c(int16_t x, int16_t y, int16_t count);
/* @casm-stub addr=0x181F:0x0236 cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_draw_scrollbar_c(int16_t sprite_index, int16_t track_size, int16_t total_count, int16_t flags, int16_t start_position, int16_t min_width, int16_t max_width, int16_t row, int16_t cursor_position);
/* @casm-stub addr=0x7123 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_owner_scroll_list(int16_t cargo_building, int16_t x, int16_t y, int16_t sprite);
/* @casm-stub addr=0x71E1 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_colony_sprite(int16_t x, int16_t y, int16_t sprite);
/* @casm-stub addr=0x70BF seg=0x0000 cc=far-caller */
extern void ovl02_call_lookup_colony_text(int16_t text_id, int16_t *out_width, int16_t *out_height);
/* @casm-stub addr=0x191F:0x08BC cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_draw_hline_call(int16_t first_x, int16_t last_x, int16_t row, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x191F:0x08B2 cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_draw_vline_call(int16_t column, int16_t first_y, int16_t last_y, uint8_t color, int16_t width, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x181F:0x00BA cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_fill_rect_call(int16_t x, int16_t y, int16_t fill_width, uint8_t color, int16_t height, int16_t surface_height, int16_t stride, int16_t buf_off, int16_t buf_seg);
/* @casm-stub addr=0x181F:0x013C cc=far-caller */
extern int16_t ovl02_draw_colored_text_call(uint8_t far *text, int16_t x, int16_t y, int16_t color);
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void ovl02_center_text(uint8_t far *text, int16_t x, int16_t width, int16_t y, int16_t color);
/* @casm-stub addr=0x7164 seg=0x0000 cc=far-caller */
extern void ovl02_call_build_buttons(void);
/* @casm-mem addr=0x2DD0 */
extern int16_t ovl02_word_2dd0;
/* @casm-mem addr=0x083E */
extern uint8_t far *ovl02_unit_sheet_083e;
/* @casm-stub addr=0x181F:0x0100 cc=far-caller */
extern void ovl02_draw_centered_text_far(uint8_t far *text, int16_t x, int16_t width, int16_t row, int16_t color);
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
#ifdef __CASM__
/* @casm-mem addr=0x9E14 address-space=far */
extern uint8_t *ovl02_selected_route_bytes;
#else
#define ovl02_selected_route_bytes ((uint8_t *)(void *)dos_make_far_ptr(CASM_DS_U16(0x9E16), CASM_DS_U16(0x9E14)))
#endif
#ifndef __CASM__
int16_t ovl02_autowire_trade_routes_for_colony(int16_t only_colony);
int16_t ovl02_autowire_trade_routes(void);
#endif
#endif
/* @casm-stub addr=0x70D8 seg=0x0000 cc=far-caller */
extern void ovl02_call_unit_slot_rect_70d8(int16_t slot, int16_t *x_out, int16_t *y_out, int16_t *w_out, int16_t *h_out);
/* @casm-stub addr=0x181F:0x02F8 cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_draw_sprite_scaled_call(int16_t sprite, int16_t x_pos, int16_t *buffer_desc, int16_t scale_pct, int16_t y_pos, int16_t dest_off, int16_t dest_seg);
/* @casm-stub addr=0x181F:0x02BC cc=far-callee reg-args=ax,dx,bx */
extern void ovl02_render_unit_tile_call(int16_t unit_ref, int16_t render_flags, int16_t sprite_x, int16_t scale_pct, int16_t surface_width, int16_t y_pos);
/* @casm-stub addr=0x181F:0x0254 cc=far-callee reg-args=ax,bx,dx */
extern void ovl02_draw_sprite_clipped_far(int16_t sprite, int16_t *buffer_desc, int16_t x_pos, int16_t y_pos, uint8_t far *dest);
/* @casm-mem addr=0x2F5E */
extern int16_t ovl02_word_2f5e;
/* @casm-mem addr=0x083E */
extern uint8_t far *ovl02_sprite_sheet_083e;
/* @casm-stub addr=0x181F:0x0E9A cc=far-callee reg-args=ax,dx */
extern void ovl02_format_number_call(int16_t value, int16_t digit_count, uint8_t far *buffer);
/* @casm-stub addr=0x715A seg=0x0000 cc=far-caller */
extern void ovl02_call_maintain_sorted_colony_nibbles(void);
/* @casm-stub addr=0x71CD seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_render_colony_tier(void);
/* @casm-stub addr=0x7187 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_refresh_colony_panel_image(void);
/* @casm-mem addr=0x0BAD */
extern uint8_t ovl02_dialog_key_tutorial16[11];
/* @casm-stub addr=0x7100 seg=0x0000 cc=far-caller */
extern int16_t ovl02_check_rank_action_call(int16_t rank, int16_t occupation);
/* @casm-stub addr=0x191F:0x0182 cc=far-caller reg-args=bx,ax,dx */
extern uint8_t __far *ovl02_cra_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void ovl02_cra_set_item_state(uint8_t __far *dialog, int16_t item, int16_t state);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl02_cra_run_dialog(uint8_t __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl02_cra_free_dialog(uint8_t __far *dialog);
/* @casm-stub addr=0x181F:0x0AF6 cc=far-caller */
extern void ovl02_cra_spend_treasury(int16_t nation, int32_t amount);
/* @casm-mem addr=0x8EA2 */
extern uint8_t ovl02_cra_prof_names_8ea2[];
/* @casm-mem addr=0x2DC0 */
extern uint16_t ovl02_cra_name_res_2dc0;
/* @casm-mem addr=0x9D12 */
extern uint8_t ovl02_dialog_str_1_9d12[];
/* @casm-mem addr=0x8D4C */
extern int16_t ovl02_cra_village_8d4c;
/* @casm-mem addr=0x0C82 */
extern uint8_t ovl02_str_indianland_0c82[];
/* @casm-mem addr=0x0BBA */
extern uint8_t ovl02_str_0bba[];
/* @casm-mem addr=0x0BC7 */
extern uint8_t ovl02_str_0bc7[];
/* @casm-mem addr=0x0BD5 */
extern uint8_t ovl02_str_0bd5[];
/* @casm-mem addr=0x0BDF */
extern uint8_t ovl02_str_0bdf[];
/* @casm-mem addr=0x0BE9 */
extern uint8_t ovl02_str_0be9[];
/* @casm-mem addr=0x0BEE */
extern uint8_t ovl02_str_0bee[];
/* @casm-mem addr=0x0BF6 */
extern uint8_t ovl02_str_0bf6[];
/* @casm-mem addr=0x0BF8 */
extern uint8_t ovl02_str_0bf8[];
/* @casm-mem addr=0x0C01 */
extern uint8_t ovl02_str_0c01[];
/* @casm-mem addr=0x0C09 */
extern uint8_t ovl02_str_0c09[];
/* @casm-mem addr=0x0C11 */
extern uint8_t ovl02_str_0c11[];
/* @casm-mem addr=0x0C1A */
extern uint8_t ovl02_str_0c1a[];
/* @casm-mem addr=0x0C20 */
extern uint8_t ovl02_str_0c20[];
/* @casm-mem addr=0x0C29 */
extern uint8_t ovl02_str_0c29[];
/* @casm-mem addr=0x0C31 */
extern uint8_t ovl02_str_0c31[];
/* @casm-mem addr=0x0C3B */
extern uint8_t ovl02_str_0c3b[];
/* @casm-mem addr=0x0C47 */
extern uint8_t ovl02_str_0c47[];
/* @casm-mem addr=0x0C56 */
extern uint8_t ovl02_str_0c56[];
/* @casm-mem addr=0x0C5F */
extern uint8_t ovl02_str_0c5f[];
/* @casm-mem addr=0x0C68 */
extern uint8_t ovl02_str_0c68[];
/* @casm-mem addr=0x0C74 */
extern uint8_t ovl02_str_0c74[];
/* @casm-mem addr=0x0C7C */
extern uint8_t ovl02_str_0c7c[];
/* @casm-mem addr=0x0CA3 */
extern uint8_t ovl02_str_pipe_0ca3[];
/* @casm-mem addr=0x0CA8 */
extern uint8_t ovl02_str_plus_0ca8[];
/* @casm-mem addr=0x0CAC */
extern uint8_t ovl02_str_slash_0cac[];
/* @casm-mem addr=0x0CAE */
extern uint8_t ovl02_str_lobotomize_0cae[];
/* @casm-mem addr=0x2E12 */
extern int16_t ovl02_word_2e12;
/* @casm-mem addr=0x3159 */
extern uint8_t ovl02_unit_tools_3159[];
/* @casm-mem addr=0x8809 */
extern int8_t ovl02_nation_tax_8809[];
/* @casm-mem addr=0x8EA2 */
extern uint8_t ovl02_profession_name_8ea2[];
/* @casm-stub addr=0x191F:0x023C cc=far-caller */
extern struct Ovl02WorkerChoiceDialog __far *ovl02_wc_create_dialog(uint16_t arena_size, int16_t font_lo, int16_t font_hi);
/* @casm-stub addr=0x191F:0x08D2 cc=far-caller */
extern void ovl02_wc_set_width(struct Ovl02WorkerChoiceDialog __far *dialog, uint16_t value);
/* @casm-stub addr=0x191F:0x08C6 cc=far-caller */
extern void ovl02_wc_set_title(struct Ovl02WorkerChoiceDialog __far *dialog, uint8_t __far *text);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ovl02_wc_add_item(struct Ovl02WorkerChoiceDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x033C cc=far-caller */
extern void ovl02_wc_mark_item(struct Ovl02WorkerChoiceDialog __far *dialog, int16_t id, int16_t on);
/* @casm-stub addr=0x191F:0x01B6 cc=far-caller */
extern void ovl02_wc_disable_item(struct Ovl02WorkerChoiceDialog __far *dialog, int16_t id, int16_t on);
/* @casm-stub addr=0x191F:0x08EC cc=far-caller */
extern void ovl02_wc_select_item(struct Ovl02WorkerChoiceDialog __far *dialog, int16_t id);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl02_wc_run_dialog(struct Ovl02WorkerChoiceDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl02_wc_free_dialog(struct Ovl02WorkerChoiceDialog __far *dialog);
/* @casm-stub addr=0x181F:0x0D44 cc=far-caller */
extern void ovl02_wc_assign_tile(int16_t row, int16_t col, uint8_t colonist_slot);
/* @casm-stub addr=0x191F:0x08DE cc=far-caller */
extern void ovl02_wc_set_profession(int16_t profession_id);
/* @casm-stub addr=0x191F:0x08D2 cc=far-caller */
extern void ovl02_wc_set_width_es(uint16_t dialog_off, uint16_t dialog_seg, uint16_t value);
/* @casm-mem addr=0x0CB9 */
extern uint8_t ovl02_str_custom_0cb9[];
/* @casm-mem addr=0x023C */
extern int8_t ovl02_table_023c[];
/* @casm-mem addr=0x0242 */
extern int8_t ovl02_table_0242[];
/* @casm-mem addr=0x0248 */
extern int8_t ovl02_table_0248[];
/* @casm-stub addr=0x71AF seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_format_colony_detail_text(int16_t a, int16_t b, int16_t c, int16_t d);
/* @casm-mem addr=0x8DF0 */
extern uint8_t ovl02_tile_grid_8df0[];
/* @casm-stub addr=0x7097 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_set_colony_message_context(int16_t x, int16_t y);
/* @casm-stub addr=0x70AB seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_choose_colony_rank_action(int16_t slot, int16_t mode);
/* @casm-stub addr=0x710A seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_format_colony_tile_text(int16_t tile);
/* @casm-stub addr=0x191F:0x0428 cc=far-caller */
extern void ovl02_show_terrain_info_call(int16_t terrain_type);
/* @casm-stub addr=0x181F:0x0D44 cc=far-caller */
extern void ovl02_assign_colonist_call(int16_t row, int16_t col, uint8_t colonist_slot);
/* @casm-stub addr=0x71DC seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_measure_sprite_grid(int16_t scale, int16_t index, int16_t *out_width, int16_t *out_height, int16_t *out_area);
/* @casm-stub addr=0x71AA seg=0x0000 cc=far-caller */
extern int16_t ovl02_show_timed_text_32(int16_t repaint, int32_t duration);
/* @casm-mem addr=0x0CC0 */
extern uint8_t ovl02_str_0cc0[];
/* @casm-mem addr=0x0CC2 */
extern uint8_t ovl02_str_0cc2[];
/* @casm-mem addr=0x0CC4 */
extern uint8_t ovl02_str_howmuch1_0cc4[];
/* @casm-stub addr=0x191F:0x0436 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ovl02_ask_capacity_amount(uint8_t *section, uint8_t *file, int16_t initial);
/* @casm-stub addr=0x181F:0x006A cc=far-caller */
extern void ovl02_print_far_text_twice(uint8_t far *text);
/* @casm-mem addr=0x0CCD */
extern uint8_t ovl02_str_howmuch2_0ccd[];
/* @casm-mem addr=0x5230 */
extern struct Ovl02WarehouseTypeName ovl02_warehouse_type_names[];
/* @casm-stub addr=0x71D7 seg=0x0000 cc=far-caller */
extern int16_t ovl02_dispatch_show_colony_message(int16_t message_index, int16_t duration, int16_t flags);
/* @casm-stub addr=0x191F:0x0436 cc=far-caller reg-args=bx,ax,dx */
extern int16_t ovl02_ask_amount_dialog(uint8_t *section, uint8_t *file, int16_t initial);
/* @casm-mem addr=0x0CE4 */
extern uint8_t ovl02_str_howmuch3_0ce4[];
/* @casm-mem addr=0x5230 */
extern struct Ovl02UnitTypeName ovl02_unit_type_names[];
/* @casm-mem addr=0x314C */
extern uint8_t ovl02_unit_order_314c[];
/* @casm-mem addr=0x0CED */
extern uint8_t ovl02_str_colonyunit_0ced[];
/* @casm-mem addr=0x0CF8 */
extern uint8_t ovl02_str_shipoptions_0cf8[];
/* @casm-stub addr=0x181F:0x00D8 cc=far-caller */
extern void ovl02_append_treasury_text(uint8_t far *buffer, int32_t value);
/* @casm-stub addr=0x716E seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_distribute_colony_cargo(int16_t a, int16_t b, int16_t c, int16_t d);
/* @casm-mem addr=0x0D06 */
extern uint8_t ovl02_str_colonyunit_0d06[];
/* @casm-mem addr=0x0D11 */
extern uint8_t ovl02_str_unitoptions_0d11[];
/* @casm-mem addr=0x8EA4 note="Profession format table, 8-byte records; word +0 is the append format id." */
extern uint8_t ovl02_profession_fmt_8ea4[];
/* @casm-stub addr=0x191F:0x08C6 cc=far-caller */
extern void ovl02_uo_add_text(struct Ovl02UnitOptionsDialog __far *dialog, uint8_t __far *text);
/* @casm-stub addr=0x191F:0x0182 cc=far-callee reg-args=bx,ax,dx */
extern struct Ovl02UnitOptionsDialog __far *ovl02_uo_open_dialog(uint8_t *section, uint8_t *key, int16_t mode);
/* @casm-stub addr=0x191F:0x0230 cc=far-caller */
extern void ovl02_uo_add_sprite(struct Ovl02UnitOptionsDialog __far *dialog, uint16_t sprite_off, uint16_t sprite_seg, int16_t sprite, int16_t label_off, int16_t label_seg, int16_t flags);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ovl02_uo_add_item(struct Ovl02UnitOptionsDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl02_uo_run_dialog(struct Ovl02UnitOptionsDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl02_uo_free_dialog(struct Ovl02UnitOptionsDialog __far *dialog);
/* @casm-stub addr=0x191F:0x091C cc=far-caller */
extern uint8_t *ovl02_uo_read_option_line(void);
/* @casm-stub addr=0x191F:0x0910 cc=far-caller */
extern void ovl02_uo_copy_option_text(uint8_t *text, uint8_t *output);
/* @casm-stub addr=0x191F:0x0928 cc=far-caller */
extern int16_t ovl02_uo_open_resource(uint8_t *file, uint8_t *record);
/* @casm-mem addr=0x0D1D */
extern uint8_t ovl02_str_separator_0d1d[];
/* @casm-stub addr=0x191F:0x0176 cc=far-callee */
extern void ovl02_show_dialog_text_tail(uint8_t far *dialog, uint8_t far *text, int16_t identifier);
/* @casm-stub addr=0x181F:0x0D4E cc=far-caller */
extern uint8_t far *ovl02_get_unit_name_call(int16_t unit_type);
/* @casm-stub addr=0x191F:0x023C cc=far-caller */
extern struct Ovl02BuildChoiceDialog __far *ovl02_bc_create_dialog(uint16_t arena_size, int16_t font_lo, int16_t font_hi);
/* @casm-stub addr=0x191F:0x08C6 cc=far-caller */
extern void ovl02_bc_set_title(struct Ovl02BuildChoiceDialog __far *dialog, uint8_t __far *text);
/* @casm-stub addr=0x191F:0x0176 cc=far-caller */
extern void ovl02_bc_add_item(struct Ovl02BuildChoiceDialog __far *dialog, uint8_t __far *text, int16_t id);
/* @casm-stub addr=0x191F:0x08EC cc=far-caller */
extern void ovl02_bc_select_item(struct Ovl02BuildChoiceDialog __far *dialog, int16_t id);
/* @casm-stub addr=0x191F:0x033C cc=far-caller */
extern void ovl02_bc_set_item_state(struct Ovl02BuildChoiceDialog __far *dialog, int16_t id, int16_t state);
/* @casm-stub addr=0x191F:0x016A cc=far-callee */
extern int16_t ovl02_bc_run_dialog(struct Ovl02BuildChoiceDialog __far *dialog);
/* @casm-stub addr=0x191F:0x01A8 cc=far-callee */
extern void ovl02_bc_free_dialog(struct Ovl02BuildChoiceDialog __far *dialog);
/* @casm-stub addr=0x7132 seg=0x0000 cc=far-caller */
extern void ovl02_call_add_build_choice(struct Ovl02BuildChoiceDialog __far *dialog, int16_t build_id);
/* @casm-mem addr=0x8862 */
extern int8_t ovl02_nation_field_5a_8862[];
/* @casm-mem addr=0x9CD2 */
extern uint8_t ovl02_purchase_item_name_9cd2[];
/* @casm-mem addr=0x0D22 */
extern uint8_t ovl02_str_buyme1_0d22[];
/* @casm-mem addr=0x0D29 */
extern uint8_t ovl02_str_buyme0_0d29[];
/* @casm-stub addr=0x181F:0x0A92 cc=far-caller */
extern int32_t ovl02_get_colony_treasury_call(int16_t nation);
/* @casm-stub addr=0x181F:0x0652 cc=far-caller */
extern int16_t ovl02_status_text_call(uint8_t *text, int16_t mode);
/* @casm-stub addr=0x181F:0x0AF6 cc=far-caller */
extern void ovl02_colony_field_set_negated_call(int16_t nation, int32_t amount);
/* @casm-mem addr=0x93A2 */
extern int16_t ovl02_word_93a2;
/* @casm-stub addr=0x7164 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_draw_build_panel_buttons(void);
/* @casm-stub addr=0x7173 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_choose_colony_build_item(void);
/* @casm-stub addr=0x70C9 seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_handle_warehouse_capacity_notice(int16_t a, int16_t b, int16_t c);
/* @casm-stub addr=0x708D seg=0x0000 cc=far-caller */
extern int16_t ovl02_call_format_colony_production_text(int16_t a);
/* @casm-stub addr=0x710F seg=0x0000 cc=far-caller */
extern void ovl02_call_find_colony_cargo_tile(void);
/* @casm-stub addr=0x71A5 seg=0x0000 cc=far-caller */
extern void ovl02_call_handle_colony_tile_assignment(void);
/* @casm-stub addr=0x71D2 seg=0x0000 cc=far-caller */
extern void ovl02_call_select_colony_worker_from_list(void);
/* @casm-stub addr=0x7105 seg=0x0000 cc=far-caller */
extern void ovl02_call_hit_test_build_selection(void);
/* @casm-stub addr=0x7088 seg=0x0000 cc=far-caller */
extern void ovl02_call_dispatch_colony_option(void);
/* @casm-stub addr=0x70BA seg=0x0000 cc=far-caller */
extern void ovl02_call_handle_colony_unit_selection(void);
/* @casm-stub addr=0x70C4 seg=0x0000 cc=far-caller */
extern void ovl02_call_hit_test_colony_rect(void);
/* @casm-stub addr=0x713C seg=0x0000 cc=far-caller */
extern void ovl02_call_copy_colony_text(void);
/* @casm-stub addr=0x715F seg=0x0000 cc=far-caller */
extern void ovl02_call_invalidate_build_on_click(void);
/* @casm-mem addr=0x5384 */
extern uint8_t ovl02_byte_5384;
/* @casm-mem addr=0x8832 */
extern uint8_t ovl02_action_treasury_bytes[];
/* @casm-stub addr=0x7137 seg=0x0000 cc=far-caller */
extern int16_t ovl02_action_draw_tiles(void);
/* @casm-mem addr=0x2F7B note="Per-terrain 16-byte rows; byte [owner] is nonzero when that owner claims the terrain." */
extern uint8_t ovl02_terrain_owner_2f7b[];
/* @casm-stub addr=0x7092 seg=0x0000 cc=far-caller */
extern void ovl02_call_open_colony_action(void);
/* @casm-stub addr=0x7137 seg=0x0000 cc=far-caller */
extern void ovl02_call_toggle_selection_highlight(void);
/* @casm-stub addr=0x6C46 seg=0x0000 cc=near-caller */
extern void ovl02_call_refresh_changed_panels(void);
/* @casm-stub addr=0x181F:0x0466 cc=far-caller reg-args=ax */
extern void ovl02_rs_poll_mouse(int16_t mode);
/* @casm-stub addr=0x181F:0x045C cc=far-caller reg-args=ax,dx */
extern void ovl02_rs_wait_mouse_release(int16_t mode, int16_t button_state);
/* @casm-stub addr=0x181F:0x0D30 cc=far-caller */
extern void ovl02_rs_find_tile_by_cargo(int16_t cargo, int16_t *out_x, int16_t *out_y);


/* --- Colony status, nearby units, and colonist ordering --- */

/* @casm-func addr=0x0000 seg=0x0000 size=285 cc=far-caller save-regs=si locals="int16_t capability, int16_t friendly_strength, int16_t direction, int16_t reserved_08, int16_t reserved_0a, int16_t strongest_owner, int16_t net_strength, int16_t unit_index, int16_t owner, int16_t opposing_strength, int16_t strongest_unit" label=ovl_02_thunk_184C */
int16_t ovl02_measure_nearby_unit_strength(int16_t strongest_owner_out, int16_t friendly_strength_out, int16_t opposing_strength_out) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t capability;
  /* @casm init=uninit */ int16_t friendly_strength;
  /* @casm init=uninit */ int16_t direction;
  /* @casm init=uninit */ int16_t strongest_owner;
  /* @casm init=uninit */ int16_t net_strength;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm init=uninit */ int16_t owner;
  /* @casm init=uninit */ int16_t opposing_strength;
  /* @casm init=uninit */ int16_t strongest_unit;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->x);
  other_value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->y);
  value = find_unit_at_tile(value, other_value);
  unit_index = value;
  if (/* @casm form=or */ value >= 0) {
    value = get_unit_type_capability(value, 10);
    friendly_strength = value;
  } else {
    friendly_strength = 0;
  }
  strongest_owner = (int16_t)0xffff;
  value -= value;
  opposing_strength = value;
  strongest_unit = value;
  direction = value;
  /* @casm pad=nop */ goto scan_neighbor;
check_foreign_owner_flags:
  value = /* @casm order=rtl */ colony_flag_byte_get(/* @casm form=sub-zero */ (int16_t)(uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation), owner);
  if (((uint8_t)value & 64) == 0) goto accumulate_opposing_strength;
next_neighbor:
  /* @casm form=inc */ ++direction;
scan_neighbor:
  if (direction >= 8) goto calculate_net_strength;
  record_offset = direction;
  value = (int8_t)(y_offsets[record_offset]);
  saved_offset = ovl02_selected_colony_offset;
  count = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->y);
  value += count;
  other_value = value;
  value = (int8_t)(x_offsets[record_offset]);
  count = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->x);
  value += count;
  value = find_or_report_unit_at_tile(value, other_value);
  unit_index = value;
  if (/* @casm form=or */ value < 0) goto next_neighbor;
  record_offset = value * 0x1c;
  value = ((uint16_t)ovl02_unit_owner_flags_3147[(uint16_t)record_offset] & 15);
  owner = value;
  if (value >= 4) goto next_neighbor;
  value = get_unit_type_capability(unit_index, 10);
  capability = value;
  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
  if (value != owner) goto check_foreign_owner_flags;
  value = capability;
  friendly_strength += value;
  /* @casm pad=nop2 */ goto next_neighbor;
accumulate_opposing_strength:
  value = capability;
  opposing_strength += value;
  if (strongest_unit > value) goto next_neighbor;
  strongest_unit = value;
  value = owner;
  strongest_owner = value;
  /* @casm branch=near pad=nop */ goto next_neighbor;
calculate_net_strength:
  value = opposing_strength;
  value -= friendly_strength;
  if (value < 0) {
    value -= value;
  }
  net_strength = value;
  if (strongest_owner_out != 0) {
    value = strongest_owner;
    record_offset = strongest_owner_out;
    *(int16_t *)(uintptr_t)(uint16_t)record_offset = value;
  }
  if (friendly_strength_out != 0) {
    value = friendly_strength;
    record_offset = friendly_strength_out;
    *(int16_t *)(uintptr_t)(uint16_t)record_offset = value;
  }
  if (opposing_strength_out != 0) {
    value = opposing_strength;
    record_offset = opposing_strength_out;
    *(int16_t *)(uintptr_t)(uint16_t)record_offset = value;
  }
  value = net_strength;
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x011E seg=0x0000 size=531 cc=far-caller save-regs=si locals="int16_t counted_status, int16_t player_value, int16_t player_category, int16_t result, int16_t occupation_count, int16_t colonist_index, int16_t colony_status, int16_t status_counts[25]" label=ovl_02_thunk_1618 */
int16_t ovl02_compare_colony_status(int16_t player, int16_t status) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t counted_status;
  /* @casm init=uninit */ int16_t player_value;
  /* @casm init=uninit */ int16_t player_category;
  /* @casm init=uninit */ int16_t result;
  /* @casm init=uninit */ int16_t occupation_count;
  /* @casm init=uninit */ int16_t colonist_index;
  /* @casm init=uninit */ int16_t colony_status;
  /* @casm init=uninit */ int16_t status_counts[25];
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  result = 0;
  value = get_colony_status_at_rank(player);
  colony_status = value;
  value = get_player_field_40(player);
  player_value = value;
  value = status;
  /* @casm branch=near */ if (colony_status == value) goto return_reason;
  value = get_player_category(player, value);
  player_category = value;
  if (value != 2) goto check_population_limit;
  value = get_colony_flag_bit_cur(0);
  if (/* @casm form=or */ value == 0) goto check_threat;
  record_offset = ovl02_selected_colony_offset;
  if ((int8_t)(((struct Colony *)(uintptr_t)record_offset)->population) > 3) goto check_threat;
  result = 21;
  value = result;
  return value;
check_threat:
  if (status == 21) goto check_last_colonist;
  if (status == 23) goto check_last_colonist;
  value = (ovl02_call_measure_nearby_unit_strength(0, 0, 0));
  if (/* @casm form=or */ value == 0) goto check_last_colonist;
  result = 20;
  value = result;
  return value;
check_last_colonist:
  record_offset = ovl02_selected_colony_offset;
  if (((struct Colony *)(uintptr_t)record_offset)->population != 1) goto check_population_limit;
  result = 3;
  value = result;
  /* @casm pad=nop */ return value;
check_population_limit:
  if (player_category != 3) goto check_required_building;
  record_offset = ovl02_selected_colony_offset;
  if ((int8_t)(((struct Colony *)(uintptr_t)record_offset)->population) < 32) goto check_required_building;
  result = 4;
  value = result;
  /* @casm pad=nop */ return value;
check_required_building:
  if (status != 8) goto check_occupation_capacity;
  value = get_colony_flag_bit_cur(6);
  if (/* @casm form=or */ value != 0) goto check_occupation_capacity;
  result = 13;
  value = result;
  /* @casm pad=nop */ return value;
check_occupation_capacity:
  /* @casm branch=near */ if (status != 18) goto count_other_colonists;
  value = count_colonists_by_occupation(18);
  occupation_count = value;
  value = get_colony_flag_bit_cur(14);
  if (/* @casm form=or */ value == 0) goto check_second_tier;
  if (occupation_count < 3) goto check_profession_requirement;
  result = 7;
  /* @casm branch=near */ goto return_reason;
check_second_tier:
  value = get_colony_flag_bit_cur(13);
  if (/* @casm form=or */ value == 0) goto check_first_tier;
  if (occupation_count < 2) goto check_profession_requirement;
  result = 8;
  /* @casm branch=near */ goto return_reason;
check_first_tier:
  value = get_colony_flag_bit_cur(12);
  if (/* @casm form=or */ value == 0) goto check_profession_requirement;
  if (occupation_count < 1) goto check_profession_requirement;
  result = 9;
  /* @casm branch=near */ goto return_reason;
check_profession_requirement:
  if (player_value == 28) {
    player_value = 25;
  }
  record_offset = player_value;
  record_offset <<= 3;
  if (*(int16_t *)(ovl02_table_8ea6 + (uint16_t)record_offset) <= 3) goto check_third_tier_required;
  result = 16;
  /* @casm branch=near */ goto return_reason;
check_third_tier_required:
  record_offset = player_value;
  record_offset <<= 3;
  if (*(int16_t *)(ovl02_table_8ea6 + (uint16_t)record_offset) != 3) goto check_second_tier_required;
  value = get_colony_flag_bit_cur(14);
  if (/* @casm form=or */ value != 0) goto check_second_tier_required;
  result = 18;
  /* @casm pad=nop2 */ goto return_reason;
check_second_tier_required:
  record_offset = player_value;
  record_offset <<= 3;
  if (*(int16_t *)(ovl02_table_8ea6 + (uint16_t)record_offset) != 2) goto count_other_colonists;
  value = get_colony_flag_bit_cur(13);
  if (/* @casm form=or */ value != 0) goto count_other_colonists;
  result = 17;
  goto return_reason;
count_other_colonists:
  (/* @casm order=rtl */ ovl02_memset(status_counts, 0, 50));
  colonist_index = 0;
  /* @casm pad=nop */ goto check_colonist_count;
count_colonist_status:
  value = player;
  if (colonist_index != value) {
    value = get_colony_status_at_rank(colonist_index);
    saved_offset = value;
    counted_status = saved_offset;
    /* @casm form=inc */ ++status_counts[saved_offset];
  }
  /* @casm form=inc */ ++colonist_index;
check_colonist_count:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > colonist_index) goto count_colonist_status;
  saved_offset = status;
  if (status_counts[saved_offset] < 3) goto return_reason;
  if (status > 9) {
    result = 22;
  }
return_reason:
  value = result;
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0332 seg=0x0000 size=258 cc=far-caller save-regs=di,si locals="uint8_t tile_assignment_byte[2], uint8_t original_state_nibbles[32], uint8_t new_slot_by_old[32], int16_t colonist_index, uint8_t sort_keys[32], uint8_t original_slot_data[32], uint8_t old_slot_by_new[32]" label=ovl_02_thunk_16F0 */
void ovl02_maintain_sorted_colony_nibbles(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ uint8_t tile_assignment_byte[2];
  /* @casm init=uninit */ uint8_t original_state_nibbles[32];
  /* @casm init=uninit */ uint8_t new_slot_by_old[32];
  /* @casm init=uninit */ int16_t colonist_index;
  /* @casm init=uninit */ uint8_t sort_keys[32];
  /* @casm init=uninit */ uint8_t original_slot_data[32];
  /* @casm init=uninit */ uint8_t old_slot_by_new[32];
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=si init=uninit */ int16_t saved_offset;
  /* @casm loc=di init=uninit */ int16_t saved_value;

  record_offset = ovl02_selected_colony_offset;
  /* @casm branch=near */ if ((int8_t)(((struct Colony *)(uintptr_t)record_offset)->population) < 2) goto done;
  colonist_index = 0;
  goto check_capture_count;
capture_slot_data:
  {
    /* @casm loc=al */ uint8_t b = (uint8_t)colonist_index;
    saved_offset = colonist_index;
    old_slot_by_new[saved_offset] = b;
    b = ((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x40))[(uint16_t)saved_offset];
    original_slot_data[saved_offset] = b;
  }
  value = get_state_nibble(saved_offset);
  {
    /* @casm loc=al */ uint8_t lo = (uint8_t)value;
    original_state_nibbles[saved_offset] = lo;
  }
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm loc=al */ uint8_t b = ((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x20))[(uint16_t)saved_offset];
    sort_keys[saved_offset] = b;
  }
  /* @casm form=inc */ ++colonist_index;
check_capture_count:
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > colonist_index) goto capture_slot_data;
  (/* @casm order=rtl */ ovl02_sorted_insert_bytes((int8_t)(((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->population), (uint8_t far *)sort_keys, (uint8_t far *)old_slot_by_new));
  colonist_index = 0;
  goto check_mapping_count;
invert_slot_mapping:
  {
    /* @casm loc=al */ uint8_t b = (uint8_t)colonist_index;
    saved_offset = colonist_index;
    {
      /* @casm loc=cl */ uint8_t c = old_slot_by_new[saved_offset];
      count = c;
    }
    saved_value = count;
    new_slot_by_old[saved_value] = b;
  }
  /* @casm form=inc */ ++colonist_index;
check_mapping_count:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > colonist_index) goto invert_slot_mapping;
  colonist_index = 0;
  goto check_restore_count;
restore_sorted_data:
  saved_offset = colonist_index;
  {
    /* @casm loc=al */ uint8_t b = original_slot_data[saved_offset];
    {
      /* @casm loc=cl */ uint8_t c = new_slot_by_old[saved_offset];
      count = c;
    }
    saved_value = count;
    ((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x40))[(uint16_t)saved_value] = b;
    b = sort_keys[saved_offset];
    ((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x20))[(uint16_t)saved_offset] = b;
  }
  value = original_state_nibbles[saved_offset];
  ovl02_set_state_nibble(saved_value, value);
  /* @casm form=inc */ ++colonist_index;
check_restore_count:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > colonist_index) goto restore_sorted_data;
  saved_offset = production_query_colonist_slot;
  value = new_slot_by_old[saved_offset];
  production_query_colonist_slot = value;
  colonist_index = 0;
remap_tile_assignment:
  record_offset = ovl02_selected_colony_offset;
  saved_offset = colonist_index;
  {
    /* @casm loc=al */ int8_t b = (int8_t)((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x70))[(uint16_t)saved_offset];
    tile_assignment_byte[0] = (uint8_t)b;
    if (/* @casm form=or */ b < 0) goto next_tile_assignment;
    value = b;
    saved_value = value;
    b = (int8_t)new_slot_by_old[saved_value];
    ((uint8_t *)(uintptr_t)((uint16_t)record_offset + 0x70))[(uint16_t)saved_offset] = (uint8_t)b;
  }
next_tile_assignment:
  /* @casm form=inc */ ++colonist_index;
  if (colonist_index < 20) goto remap_tile_assignment;
done:
  return;
}
/* @casm-func addr=0x0434 seg=0x0000 size=380 cc=far-caller save-regs=di,si locals="int16_t group_size, int16_t group_index, int16_t group_counts[5], int16_t group_position, int16_t index, int16_t building_group, int16_t group_start, int16_t candidate_tile, int16_t tile_by_building_group[15], int16_t building_group_index" label=ovl_02_thunk_15E8 */
void ovl02_choose_random_colony_tiles(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t group_size;
  /* @casm init=uninit */ int16_t group_index;
  /* @casm init=uninit */ int16_t group_counts[5];
  /* @casm init=uninit */ int16_t group_position;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t building_group;
  /* @casm init=uninit */ int16_t group_start;
  /* @casm init=uninit */ int16_t candidate_tile;
  /* @casm init=uninit */ int16_t tile_by_building_group[15];
  /* @casm init=uninit */ int16_t building_group_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=si init=uninit */ int16_t saved_offset;
  /* @casm loc=di init=uninit */ int16_t saved_value;

  get_colony_random_tile();
  index = 0;
  do {
    {
      /* @casm loc=al */ uint8_t neg1 = 0xff;
      record_offset = index;
      building_cargo_map[(uint16_t)record_offset] = neg1;
      cargo_building_map[(uint16_t)record_offset] = neg1;
    }
    saved_offset = record_offset;
    tile_by_building_group[saved_offset] = (int16_t)0xffff;
    /* @casm form=inc */ ++index;
  } while (index < 15);
  index = 0;
  do {
    saved_offset = index;
    group_counts[saved_offset] = 0;
    /* @casm form=inc */ ++index;
  } while (index < 5);
  index = 0;
  goto check_group_count;
next_group_entry:
  /* @casm form=inc */ ++group_index;
fill_group_entry:
  record_offset = index;
  value = (uint8_t)ovl02_table_0224[(uint16_t)record_offset];
  if (value <= group_index) goto next_group;
  {
    /* @casm loc=bl */ uint8_t rlo = (uint8_t)record_offset;
    record_offset = rlo;
  }
  saved_offset = index;
  value = (uint8_t)ovl02_table_022a[(uint16_t)saved_offset];
  saved_offset = value;
  value = record_offset;
  record_offset = group_index;
  {
    /* @casm loc=al */ uint8_t lo = (uint8_t)value;
    ((uint8_t *)(uintptr_t)((uint16_t)record_offset + (uint16_t)0x8d62))[(uint16_t)saved_offset] = lo;
  }
  /* @casm pad=nop */ goto next_group_entry;
next_group:
  /* @casm form=inc */ ++index;
check_group_count:
  if (index >= 5) goto randomize_tiles;
  group_index = 0;
  goto fill_group_entry;
randomize_tiles:
  index = 0;
assign_random_tile:
  record_offset = index;
  record_offset = (uint8_t)ovl02_table_8d62[(uint16_t)record_offset];
  group_position = record_offset;
  value = (uint8_t)ovl02_table_022a[(uint16_t)record_offset];
  group_start = value;
  value = (uint8_t)ovl02_table_0224[(uint16_t)record_offset];
  group_size = value;
  do {
    value = group_size;
    /* @casm form=dec */ --value;
    value = random_in_range(0, value);
    value += group_start;
    candidate_tile = value;
    record_offset = value;
  } while ((int8_t)(building_cargo_map[(uint16_t)record_offset]) >= 0);
  {
    /* @casm loc=al */ uint8_t cur = (uint8_t)index;
    building_cargo_map[(uint16_t)record_offset] = cur;
  }
  /* @casm form=inc */ ++index;
  if (index < 15) goto assign_random_tile;
  index = 0;
  do {
    record_offset = index;
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 2;
    value = (int8_t)ovl02_table_8f88[(uint16_t)record_offset];
    saved_offset = value;
    building_group_index = saved_offset;
    if (tile_by_building_group[saved_offset] < 0) {
      value = (int8_t)ovl02_table_8f87[(uint16_t)record_offset];
      saved_value = value;
      building_group = saved_value;
      value = group_counts[saved_value];
      /* @casm form=inc */ ++group_counts[saved_value];
      group_position = value;
      record_offset = building_group;
      value = (uint8_t)ovl02_table_022a[(uint16_t)record_offset];
      group_position += value;
      value = group_position;
      tile_by_building_group[saved_offset] = value;
    }
    /* @casm form=inc */ ++index;
  } while (index < 42);
  index = 0;
scan_existing_building:
  value = get_colony_flag_bit_cur(index);
  if (/* @casm form=or */ value != 0) goto map_existing_building;
  if (index != value) goto next_building;
map_existing_building:
  record_offset = index;
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 2;
  value = (int8_t)ovl02_table_8f88[(uint16_t)record_offset];
  saved_offset = value;
  building_group_index = saved_offset;
  value = tile_by_building_group[saved_offset];
  group_position = value;
  record_offset = value;
  value = (int8_t)(building_cargo_map[(uint16_t)record_offset]);
  record_offset = value;
  {
    /* @casm loc=al */ uint8_t cur = (uint8_t)index;
    cargo_building_map[(uint16_t)record_offset] = cur;
  }
next_building:
  /* @casm form=inc */ ++index;
  if (index < 42) goto scan_existing_building;
  return;
}

/* --- Text dialogs, tile labels, and map-tile rendering --- */

/* @casm-func addr=0x05B0 seg=0x0000 size=5 cc=far-caller no-prologue label=ovl_02_thunk_1510 */
int16_t ovl02_open_colony_action(void) {
  /* @casm frame=none save=none */
  return (ovl02_dispatch_choose_colony_tile());
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x05B6 seg=0x0000 size=56 cc=far-caller no-prologue label=ovl_02_thunk_1774 */
int16_t ovl02_show_colony_dialog(void) {
  /* @casm frame=none save=none */
  /* @casm loc=ax */ int16_t result = ovl_27_thunk_187A__far_191F_087A(
      2976, ovl02_word_839e, ovl02_word_83a0, ovl02_word_83a2, ovl02_word_83a4, 1);
  if (/* @casm form=or */ result != 0) {
    result = ovl02_update_colony_dialog(-83, 2, 44, 0, 0, 0, 0);
  }
  return result;
}
/* @casm-func addr=0x05EE seg=0x0000 size=308 cc=far-caller locals="uint8_t text[80], int16_t box_x, int16_t box_y, int16_t tile_width, int16_t tile_height, int16_t box_width, int16_t box_height, int16_t text_width_minus_one" label=ovl_02_thunk_17BC */
void ovl02_format_colony_detail_text(int16_t building_id, int16_t tile_left, int16_t tile_top, int16_t tile_kind) {
  /* @casm frame=enter */
  /* @casm init=uninit */ uint8_t text[80];
  /* @casm init=uninit */ int16_t box_x;
  /* @casm init=uninit */ int16_t box_y;
  /* @casm init=uninit */ int16_t tile_width;
  /* @casm init=uninit */ int16_t tile_height;
  /* @casm init=uninit */ int16_t box_width;
  /* @casm init=uninit */ int16_t box_height;
  /* @casm init=uninit */ int16_t text_width_minus_one;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;

  record_offset = tile_kind;
  value = ovl02_table_0230[(uint16_t)record_offset];
  tile_width = value;
  value = ovl02_table_0236[(uint16_t)record_offset];
  tile_height = value;
  text[0] = 0;
  if (building_id < 0) goto append_empty_detail;
  value = get_colony_flag_bit_cur(building_id);
  if (/* @casm form=or */ value != 0) {
    record_offset = building_id;
    value = record_offset;
    record_offset <<= 1;
    record_offset += value;
    record_offset <<= 2;
    (/* @casm order=rtl */ ovl02_append_formatted_unit_type(text, *(uint16_t *)(ovl02_table_8f82 + (uint16_t)record_offset)));
  }
  if (tile_kind != 3) goto measure_detail;
  ovl_dispatch_50(text);
  (/* @casm form=shared-call */ ovl02_append_formatted_unit_type(text, ovl02_word_2eb0));
  goto measure_detail;
append_empty_detail:
  (/* @casm form=shared-call */ ovl02_append_formatted_unit_type(text, ovl02_word_2eae));
measure_detail:
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    value = (/* @casm order=rtl */ ovl02_calc_string_pixel_width(zero, (uint8_t far *)text, ovl02_word_089e, ovl02_word_08a0));
  }
  /* @casm form=dec */ --value;
  text_width_minus_one = value;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  box_width = value;
  box_height = 7;
  value >>= 1;
  count = tile_width;
  count >>= 1;
  count -= value;
  count += tile_left;
  box_x = count;
  value = tile_top;
  box_y = value;
  if (tile_kind == 2) goto center_label_vertically;
  if (tile_kind == 4) goto center_label_vertically;
  if (building_id >= 0) goto clamp_label_position;
center_label_vertically:
  value = tile_height;
  value >>= 1;
  count = box_height;
  count >>= 1;
  value -= count;
  box_y += value;
clamp_label_position:
  value = 0xc7;
  value -= box_width;
  value = clamp_value(box_x, 0, value);
  box_x = value;
  (/* @casm stage=before-push */ fill_rect_solid(value, box_y, box_width, 0, box_height, screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae));
  {
    /* @casm loc=ax */ int16_t c0 = (int16_t)0xffff;
    /* @casm loc=dx */ int16_t c1 = 15;
    (/* @casm order=rtl */ ovl02_set_font_colors(c0, c1, c1, 15));
  }
  {
    /* @casm loc=dx init=uninit */ int16_t y1;
    value = box_x;
    /* @casm form=inc */ ++value;
    y1 = box_y;
    /* @casm form=inc */ ++y1;
    (/* @casm order=rtl form=lea */ ovl02_render_font_string(value, y1, &ovl02_word_2da8, 0, (uint8_t far *)text, ovl02_word_089e, ovl02_word_08a0));
  }
  return;
}
/* @casm-func addr=0x0722 seg=0x0000 size=288 cc=far-caller save-regs=si locals="uint8_t text[80], int16_t reserved_52, int16_t baseline_y, int16_t box_x, int16_t label_row, int16_t reserved_5a, int16_t center, int16_t reserved_5e, int16_t box_width, int16_t box_height, int16_t text_width_minus_one" label=ovl_02_thunk_1504 */
void ovl02_format_colony_production_text(int16_t cargo) {
  /* @casm frame=enter save=si */
  uint8_t text[80];
  int16_t reserved_52, baseline_y, box_x, label_row, reserved_5a, center, reserved_5e, box_width, box_height, text_width_minus_one;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=cx */ int16_t width;
  /* @casm loc=si */ int16_t saved;
  /* @casm loc=dx */ int16_t row;

  text[0] = 0;
  record = cargo;
  record <<= 1;
  saved = record;
  (/* @casm order=rtl stage=after-push */ ovl02_append_formatted_unit_type(text, *(int16_t *)((uint8_t *)ovl02_notice_text_ids + record)));
  ovl_dispatch_50(text);
  ovl_dispatch_5E(text);
  record = ovl02_selected_colony_offset;
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text, ((struct Colony *)((uintptr_t)record + saved))->stock[0]));
  ovl_dispatch_50(text);
  ovl02_append_formatted_unit_type(text, ovl02_word_2e2e);
  ovl_dispatch_60(text);
  reserved_52 = 1;
  baseline_y = 0xb5;
  value = cargo * 19;
  value += 10;
  center = value;
width_call:
  saved = value;
  {
    /* @casm loc=cx */ uint8_t *buffer;
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    value = (/* @casm order=rtl stage=after-push */ ovl02_calc_string_pixel_width(zero, (uint8_t far *)(far_uintptr_t)dos_make_far_ptr(dos_get_ss(), (uintptr_t)(buffer = text)), ovl02_word_089e, ovl02_word_08a0));
  }
  /* @casm form=dec */ --value;
  text_width_minus_one = value;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  box_width = value;
  width = value;
  value -= 0x131;
  value = -value;
  {
    int16_t limit = value;
    /* @casm loc=ax */ int16_t keep = width;
    width >>= 1;
    /* @casm loc=si */ int16_t saved_width = keep;
    value = (/* @casm order=rtl stage=after-push */ clamp_value((saved -= width), 0, limit));
    saved = saved_width;
  }
  box_x = value;
rect_call:
  row = 0xc1;
  label_row = row;
  record = saved;
  (/* @casm stage=after-push order=rtl */ ovl02_fill_rect_call(box_x, row, record, 0, box_height=(/* @casm loc=ax */ 7), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  ovl02_set_font_colors(-1, 15, 15, 15);
  value = box_x;
  /* @casm form=inc */ ++value;
  (/* @casm order=rtl stage=after-push */ ovl02_render_font_string(value, 0xc2, (/* @casm form=lea */ &ovl02_word_2da8), 0, (uint8_t far *)text, ovl02_word_089e, ovl02_word_08a0));
}
/* @casm-func addr=0x0842 seg=0x0000 size=507 cc=far-caller save-regs=di,si locals="uint8_t text[80], int16_t tile_x, int16_t center_x, int16_t tile_y, int16_t row, int16_t map_x, int16_t map_y, int16_t box_x, int16_t box_y, int16_t terrain, int16_t reserved_64, int16_t reserved_66, int16_t reserved_68, int16_t box_width, int16_t box_height, int16_t text_width_minus_one" label=ovl_02_thunk_1630 */
void ovl02_format_colony_tile_text(int16_t packed) {
  /* @casm frame=enter save=di,si */
  uint8_t text[80];
  int16_t tile_x, center_x, tile_y, row, map_x, map_y, box_x, box_y, terrain, reserved_64, reserved_66, reserved_68, box_width, box_height, text_width_minus_one;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=cx */ int16_t width;
  /* @casm loc=dx */ int16_t other;
  /* @casm loc=si */ int16_t saved;
  /* @casm loc=di */ int16_t saved_width;
  /* @casm branch=near */ if (packed < 0) goto done;
  value = packed;
  value >>= 3;
  tile_y = value;
  record = value;
  saved = packed;
  saved &= 7;
  tile_x = saved;
  value = saved;
  saved <<= 2;
  saved += value;
  /* @casm branch=near */ if ((ovl02_tile_grid_8df0[record + saved] & 0x10) != 0) goto done;
  record = ovl02_selected_colony_offset;
  /* @casm form=sub-zero */ value = (uint8_t)((struct Colony *)(uintptr_t)record)->y;
  value += tile_y;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  map_y = value;
  /* @casm loc=ax */ int16_t y_arg = value;
  text[0] = 0;
  /* @casm form=sub-zero */ value = (uint8_t)((struct Colony *)(uintptr_t)record)->x;
  value += tile_x;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  map_x = value;
  value = (/* @casm order=rtl */ get_terrain_type_ex(value, y_arg));
  terrain = value;
  if (value != 25) goto ordinary_terrain;
  {
    /* @casm loc=al */ uint8_t nibble = screen_read_c_nibble(map_x, map_y);
    /* @casm form=dec */ --nibble;
    if (nibble == 0) goto ordinary_terrain;
  }
  (/* @casm form=shared-call */ ovl02_append_formatted_unit_type(text, ovl02_word_2e0a));
  goto terrain_done;
ordinary_terrain:
  (/* @casm form=shared-call anchor=here */ ovl02_append_terrain_name(text, terrain));
terrain_done:
  value = screen_read_a(map_x, map_y);
  if ((((uint8_t)value & 64)) == 0) goto improvement;
  crt_strcat(text, ovl02_comma_0ba7);
  value = screen_read_a(map_x, map_y);
  if (((uint8_t)value & 0x80) == 0) goto other_improvement;
  (/* @casm order=rtl form=shared-call */ ovl02_append_formatted_unit_type(text, ovl02_word_2db4));
  goto improvement;
other_improvement:
  (/* @casm order=rtl form=shared-call anchor=here */ ovl02_append_formatted_unit_type(text, ovl02_word_2db6));
improvement: ;
  /* @casm loc=al */ uint8_t flags = screen_read_b(map_x, map_y);
  if ((flags & 10) != 0) goto append_improvement;
  if (map_x != 2) goto road;
  if (map_y != 2) goto road;
append_improvement:
  crt_strcat(text, ovl02_comma_0ba9);
  ovl02_append_formatted_unit_type(text, ovl02_word_2df8);
road:
  flags = screen_read_b(map_x, map_y);
  if ((flags & 64) != 0) {
    crt_strcat(text, ovl02_comma_0bab);
    ovl02_append_formatted_unit_type(text, ovl02_word_2e60);
  }
  value = tile_y * 24;
  value += 8;
  row = value;
width_call:
  saved = value;
  {
    /* @casm loc=cx */ uint8_t *buffer;
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    value = (/* @casm order=rtl stage=after-push */ ovl02_calc_string_pixel_width(zero, (uint8_t far *)(far_uintptr_t)dos_make_far_ptr(dos_get_ss(), (uintptr_t)(buffer = text)), ovl02_word_089e, ovl02_word_08a0));
  }
  /* @casm form=dec */ --value;
  text_width_minus_one = value;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  box_width = value;
  box_y = saved;
  width = value;
  value -= 0x140;
  value = -value;
  {
    int16_t limit = value;
    /* @casm loc=ax */ int16_t keep = width;
    saved_width = keep;
    width >>= 1;
    other = tile_x * 24;
    other += 212;
    center_x = other;
    value = (/* @casm order=rtl stage=after-push */ clamp_value((other -= width), 200, limit));
  }
  box_x = value;
rect_call:
  other = saved;
  record = saved_width;
  (/* @casm order=rtl stage=after-push */ ovl02_fill_rect_call(box_x, other, record, 0, box_height=(/* @casm loc=ax */ 7), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  ovl02_set_font_colors(-1, 15, 15, 15);
  value = box_x;
  /* @casm form=inc */ ++value;
  /* @casm loc=dx */ int16_t y1 = /* @casm form=lea */ (saved + 1);
  (/* @casm order=rtl stage=after-push form=lea */ ovl02_render_font_string(value, y1, &ovl02_word_2da8, 0, (uint8_t far *)text, ovl02_word_089e, ovl02_word_08a0));
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x0A3E seg=0x0000 size=54 cc=far-caller label=ovl_02_thunk_17EC */
int16_t ovl02_blit_colony_rectangle(int16_t x, int16_t y, int16_t width, int16_t flags) {
  /* @casm frame=bp-r save=none */
  return (/* @casm order=rtl */ ovl02_blit_rect(x, y, width, flags, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae, ovl02_word_839e, ovl02_word_83a0, ovl02_word_83a2, ovl02_word_83a4));
}
/* @casm-func addr=0x0A74 seg=0x0000 size=308 cc=far-caller save-regs=si locals="int16_t tile_index, int16_t terrain_threshold, int16_t tile_sprite, int16_t map_x, int16_t map_y, int16_t reserved_0c, int16_t reserved_0e" label=ovl_02_thunk_1804 */
void ovl02_render_colony_tier(void) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t tile_index;
  /* @casm init=uninit */ int16_t terrain_threshold;
  /* @casm init=uninit */ int16_t tile_sprite;
  /* @casm init=uninit */ int16_t map_x;
  /* @casm init=uninit */ int16_t map_y;
  /* @casm init=uninit */ int16_t reserved_0c;
  /* @casm init=uninit */ int16_t reserved_0e;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->x);
  ovl02_ds_017c_word = value;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->y);
  ovl02_ds_017e_word = value;
  value = get_max_production_tier();
  other_value = value;
  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
  ovl02_tier_thunk_08a4(other_value, value);
  ovl_21_thunk_1896__far_191F_0896();
  ovl_21_thunk_1888__far_191F_0888();
  (/* @casm order=rtl */ copy_buffer_with_tone_adjust(ovl02_word_839e, ovl02_word_83a0, ovl02_word_83a2, ovl02_word_83a4,
      ovl02_word_839e, ovl02_word_83a0, ovl02_word_83a2, ovl02_word_83a4, 0, 0, 0xc8, 8, 80, 80));
  value = get_max_production_tier();
  record_offset = value;
  value = (uint8_t)(colony_work_slot_count_by_tier[record_offset]);
  terrain_threshold = value;
  tile_index = 0;
  /* @casm branch=near */ goto check_tile_count;
render_terrain_tile:
  {
  /* @casm loc=ax init=uninit */ int16_t xv;
  record_offset = value;
  count = value;
  value = (int8_t)(colony_y_coords[record_offset]);
  saved_offset = ovl02_selected_colony_offset;
  other_value = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->y);
  value += other_value;
  value = (/* @casm order=rtl */ check_bounds_2d((map_x = ((xv = (int8_t)colony_x_coords[record_offset]) + (count = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->x)))), (map_y = value)));
  }
  if (/* @casm form=or */ value == 0) goto next_tile;
  record_offset = ovl02_selected_colony_offset;
  if ((uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation) >= 4) goto read_map_resource;
  value = (/* @casm order=rtl */ screen_read_d(map_x, map_y));
  value = (uint16_t)(uint8_t)value;
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm loc=cl */ uint8_t sh = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    other_value = 16;
    other_value <<= sh;
  }
  if ((other_value & value) == 0) goto next_tile;
read_map_resource:
  value = (/* @casm order=rtl */ get_tile_resource_type(map_x, map_y));
  tile_sprite = value;
  /* @casm form=inc */ ++value;
  /* @casm flags=reuse */ if (value == 0) goto next_tile;
  {
  /* @casm loc=ax init=uninit */ int16_t xv;
  record_offset = tile_index;
  value = (int16_t)((int8_t)0x18 * (int8_t)colony_y_coords[record_offset]);
  value += 60;
  (/* @casm form=lea */ ovl02_draw_sprite_clipped_xfirst((/* @casm loc=dx form=imul */ (xv = (int8_t)colony_x_coords[record_offset]) * 0x18) + 0xfc, tile_sprite + 90, &ovl02_word_839e, value, ovl02_ds_0174_word, ovl02_ds_0176_word));
  }
next_tile:
  /* @casm form=inc */ ++tile_index;
check_tile_count:
  value = tile_index;
  /* @casm branch=near */ if (terrain_threshold > value) goto render_terrain_tile;
}
/* @casm-func addr=0x0BA8 seg=0x0000 size=1062 cc=far-caller locals="int16_t production_sprite, int16_t tile_flags, int16_t map_x, int16_t tile_left, int16_t map_y, int16_t tile_top, int16_t production_amount, int16_t cargo_type, int16_t tile_column, int16_t tile_row, int16_t production_sprite_width, int16_t worker_status, int16_t tile_width, int16_t tile_height, int16_t map_unit, int16_t worker_slot" label=ovl_02_thunk_1534 */
void ovl02_draw_colony_work_tiles(int16_t restore) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t production_sprite;
  /* @casm init=uninit */ int16_t tile_flags;
  /* @casm init=uninit */ int16_t map_x;
  /* @casm init=uninit */ int16_t tile_left;
  /* @casm init=uninit */ int16_t map_y;
  /* @casm init=uninit */ int16_t tile_top;
  /* @casm init=uninit */ int16_t production_amount;
  /* @casm init=uninit */ int16_t cargo_type;
  /* @casm init=uninit */ int16_t tile_column;
  /* @casm init=uninit */ int16_t tile_row;
  /* @casm init=uninit */ int16_t production_sprite_width;
  /* @casm init=uninit */ int16_t worker_status;
  /* @casm init=uninit */ int16_t tile_width;
  /* @casm init=uninit */ int16_t tile_height;
  /* @casm init=uninit */ int16_t map_unit;
  /* @casm init=uninit */ int16_t worker_slot;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  value = (uint8_t)ovl02_colony_option;
  ovl02_ds_0070_word = value;
  value = 24;
  tile_width = value;
  tile_height = value;
  (/* @casm order=rtl */ blit_tile_with_overlay_b(ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae, (tile_column = 0xc8), 8, 120, 120, ((uint16_t)(uint8_t)ovl02_ds_0835_byte)));
  (ovl02_call_blit_colony_rectangle(224, 32, 72, 72));
  draw_rect_outline(199, 7, 320, 0, 128, screen_height, screen_width, ovl02_word_2dac, ovl02_word_2dae);
  draw_rect_outline(0xdf, 31, 0x128, 0, 104, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  tile_row = 0;
  /* @casm branch=near */ goto check_tile_row;
draw_tile_content:
  saved_offset = tile_column;
  value = saved_offset;
  saved_offset <<= 2;
  saved_offset += value;
  record_offset = tile_row;
  value = (uint16_t)ovl02_tile_grid_8df0[record_offset + saved_offset];
  tile_flags = value;
  if ((((uint8_t)value & 64)) != 0) {
    {
      /* @casm loc=ax */ int16_t left = tile_left;
      (/* @casm order=rtl */ ovl02_draw_rect_outline_call(left, tile_top, left + 23, 12, ((tile_top + 23)), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
    }
  }
  if (tile_flags != 0) goto check_map_unit;
  saved_offset = tile_column;
  value = saved_offset;
  saved_offset <<= 2;
  saved_offset += value;
  record_offset = tile_row;
  if (ovl02_tile_grid_8d9e[record_offset + saved_offset] >= 0) {
    other_value = tile_left;
    other_value += 8;
    value = 0x6d;
    (/* @casm stage=after-push order=rtl */ ovl02_draw_sprite_clipped_call(value, (/* @casm form=lea */ &ovl02_word_2da8), other_value, ((tile_top + 4)), ovl02_ds_083e_word, ovl02_ds_0840_word));
  }
check_map_unit:
  if ((((uint8_t)tile_flags & 0x80)) == 0) goto draw_food_overlay;
  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->y);
  value += tile_row;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  map_y = value;
  other_value = value;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->x);
  value += tile_column;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  map_x = value;
  value = find_or_report_unit_at_tile(value, other_value);
  goto check_unit_link;
scan_unit_chain:
  record_offset = map_unit * 0x1c;
  record_offset = (uint8_t)(colony_owner_index[record_offset]);
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  if (ovl02_wt_table_5236[record_offset] > 1) goto draw_map_unit;
  value = map_unit;
  value = get_unit_next_link(value);
check_unit_link:
  map_unit = value;
  if (/* @casm form=or */ value >= 0) goto scan_unit_chain;
draw_map_unit:
  if (map_unit >= 0) {
    record_offset = tile_left;
    record_offset += 4;
    value = map_unit;
    other_value = 0xe0;
    (/* @casm stage=after-push order=rtl */ render_unit_tile(record_offset, other_value, value, 100, 16, ((tile_top + 4))));
  }
draw_food_overlay:
  if ((((uint8_t)tile_flags & 8)) == 0) goto calculate_production;
  other_value = (uint16_t)(uint8_t)planning_food_baseline;
  record_offset = other_value;
  value = 23;
  (/* @casm stage=after-push order=rtl */ draw_scrollbar(value, other_value, record_offset, 0, 0, 16, 24, tile_top, tile_left));
  if ((int8_t)(planning_best_cargo) >= 0) {
    {
      /* @casm loc=dx */ int16_t track = (int8_t)(planning_best_cargo_score);
      /* @casm loc=bx */ int16_t total = track;
      (/* @casm order=rtl */ draw_scrollbar((int8_t)(planning_best_cargo) + 23, track, total, 0, 0, 16, 24, ((tile_top + 13)), tile_left));
    }
  }
calculate_production:
  value = (/* @casm order=rtl */ compute_field_production(tile_column, tile_row, &cargo_type, 1));
  production_amount = value;
  value = cargo_type;
  value += 23;
  production_sprite = value;
  value = (int8_t)(/* @casm order=rtl */ get_colony_field_70(tile_column, tile_row));
  worker_slot = value;
  value = get_colony_status_at_rank(value);
  worker_status = value;
  if (value == 8) {
    production_sprite = 58;
  }
  if (production_amount <= 0) goto draw_empty_production;
  {
    /* @casm loc=ax */ int16_t width = (production_amount > 2) ? 16 : 24;
    (/* @casm order=rtl */ draw_scrollbar(production_sprite, production_amount, production_amount, 0, 0, width, 24, tile_top, tile_left));
  }
  /* @casm pad=nop */ goto draw_worker_indicator;
draw_empty_production:
  if (cargo_type < 0) goto draw_worker_indicator;
  saved_offset = cargo_type;
  value = saved_offset;
  saved_offset <<= 1;
  saved_offset += value;
  saved_offset <<= 2;
  record_offset = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16((uint16_t)(record_offset + saved_offset + 0x152));
  production_sprite_width = value;
  {
    /* @casm loc=dx */ int16_t sprite_x = 16;
    sprite_x -= value;
    sprite_x >>= 1;
    sprite_x += tile_left;
    (/* @casm order=rtl */ ovl02_draw_sprite_clipped_call(production_sprite, (/* @casm form=lea */ &ovl02_word_2da8), sprite_x, (count = (/* @casm form=inc */ (tile_top + 1))), record_offset, dos_get_es()));
  }
  value = 65;
  /* @casm form=lea */ record_offset = (int16_t)(uintptr_t)&ovl02_word_2da8;
  other_value = tile_left;
  (/* @casm stage=after-push order=rtl */ ovl02_draw_sprite_clipped_call(value, (int16_t *)(uintptr_t)record_offset, other_value, tile_top, ovl02_ds_083e_word, ovl02_ds_0840_word));
draw_worker_indicator:
  if (cargo_type >= 0) {
    (/* @casm order=rtl */ ovl02_wt_render_unit_tile_parts(tile_top + 6, tile_left + 12, consume_food_for_unit(worker_slot), 3));
  }
  if (ovl02_ds_0b98_word == 0) goto check_worker_selection;
next_tile_column:
  /* @casm form=inc */ ++tile_column;
check_tile_column:
  /* @casm branch=near */ if (tile_column >= 5) goto next_tile_row;
  value = tile_column * 0x18;
  value += 0xc8;
  tile_left = value;
  value = tile_row * 0x18;
  value += 8;
  tile_top = value;
  if (tile_column == 0) goto next_tile_column;
  if (tile_row == 0) goto next_tile_column;
  if (tile_column == 4) goto next_tile_column;
  /* @casm branch=near */ if (tile_row != 4) goto draw_tile_content;
  /* @casm pad=nop */ goto next_tile_column;
check_worker_selection:
  value = (int8_t)(/* @casm order=rtl */ get_colony_field_70(tile_column, tile_row));
  worker_slot = value;
  if (/* @casm form=dir-rm */ production_query_colonist_slot != value) goto check_drag_mode;
  if (mouse_previous_buttons == 0) goto highlight_selected_worker;
  if (ovl02_panel_mode == 0) goto check_drag_mode;
highlight_selected_worker:
  {
    /* @casm loc=ax */ int16_t left = tile_left;
    (/* @casm order=rtl */ ovl02_draw_rect_outline_call(left, tile_top, left + 23, 10, ((tile_top + 23)), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
check_drag_mode:
  if (ovl02_ds_0334_word != 0) goto check_drag_selection;
  if (mouse_previous_buttons == 0) goto check_drag_source;
check_drag_selection:
  if (ovl02_ds_032e_word == 0) goto highlight_target_tile;
check_drag_source:
  /* @casm branch=near */ if (mouse_previous_buttons == 0) goto next_tile_column;
  /* @casm branch=near */ if (ovl02_panel_mode != 0) goto next_tile_column;
  /* @casm branch=near */ if ((uint8_t)(/* @casm order=rtl */ get_colony_field_70(ovl02_ds_0330_word, ovl02_ds_0332_word)) != ovl02_ds_8d7e_byte) goto next_tile_column;
highlight_target_tile:
  value = ovl02_ds_0330_word;
  /* @casm branch=near */ if (tile_column != value) goto next_tile_column;
  value = ovl02_ds_0332_word;
  /* @casm branch=near */ if (tile_row != value) goto next_tile_column;
  {
    /* @casm loc=ax */ int16_t left = tile_left;
    (/* @casm order=rtl */ ovl02_draw_rect_outline_call(left, tile_top, left + 23, 15, ((tile_top + 23)), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  /* @casm branch=near pad=nop */ goto next_tile_column;
next_tile_row:
  /* @casm form=inc */ ++tile_row;
check_tile_row:
  if (tile_row >= 5) goto finish_tiles;
  tile_column = 0;
  /* @casm branch=near pad=nop */ goto check_tile_column;
finish_tiles:
  ovl02_ds_0070_word = 0;
  if (restore != 0) {
    value = 0xc8;
    other_value = 8;
    record_offset = value;
    (/* @casm stage=after-push order=rtl */ ovl02_restore_clip(value, other_value, record_offset, 120, 120, 8));
  }
  return;
  (void)&production_sprite_width;
}

/* --- Colony overview, worker lists, and production totals --- */

#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
static int16_t ovl02_top_btn_hover = 0;

static void ovl02_draw_one_top_btn(int16_t x, int16_t w, const char *label, uint8_t hi, uint8_t lo, uint8_t fill, int16_t fg) {
  uint8_t buf[12];
  int16_t i = 0;
  while (label[i] && i < 11) { buf[i] = (uint8_t)label[i]; ++i; }
  buf[i] = 0;
  /* 8px tall 3D beveled button (y=0..7) so bottom bevel sits cleanly above the y=8 divider */
  ovl02_fill_rect_call(x, 0, w, hi, 1, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_fill_rect_call(x, 0, 1, hi, 8, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_fill_rect_call(x, 7, w, lo, 1, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_fill_rect_call((int16_t)(x + w - 1), 0, 1, lo, 8, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_fill_rect_call((int16_t)(x + 1), 1, (int16_t)(w - 2), fill, 6, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_set_font_colors(-1, fg, fg, fg);
  ovl02_render_font_string((int16_t)(x + 4), 1, &ovl02_word_2da8, 0, (uint8_t far *)buf, ovl02_word_089e, ovl02_word_08a0);
}

static void ovl02_draw_top_buttons(int16_t hover) {
  /* AUTO button: x=238..269 (32px wide, y=0..7, beveled gold; bright white on hover) */
  ovl02_draw_one_top_btn(238, 32, "AUTO",
      (uint8_t)(hover == 1 ? 15 : 14),
      (uint8_t)(hover == 1 ? 14 : 6),
      (uint8_t)(hover == 1 ? 6 : 0),
      hover == 1 ? 15 : 14);
  /* ROUTES button: x=273..317 (45px wide, y=0..7, beveled green; bright white on hover) */
  ovl02_draw_one_top_btn(273, 45, "ROUTES",
      (uint8_t)(hover == 2 ? 15 : 10),
      (uint8_t)(hover == 2 ? 10 : 6),
      (uint8_t)(hover == 2 ? 6 : 0),
      hover == 2 ? 15 : 10);
  /* Blit the top-right button strip (x=238..317, y=0..7) directly to VGA front buffer */
  load_and_draw_image(238, 238, 0, 8, 80, 0);
}
#endif

/* @casm-func addr=0x0FCE seg=0x0000 size=483 cc=far-caller save-regs=si locals="uint8_t text[80], int16_t found_colony, int16_t index" label=ovl_02_thunk_1840 */
void ovl02_format_colony_status_text(int16_t repaint) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ uint8_t text[80];
  /* @casm init=uninit */ int16_t found_colony;
  /* @casm init=uninit */ int16_t index;
  {
    /* @casm loc=bx */ struct Colony *colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    /* @casm loc=ax */ uint16_t nation;
    /* @casm loc=bx */ uint16_t base;
    if (colony->nation >= 4) goto check_panel;
    nation = colony->nation;
    base = (nation * 0x34);
    /* @casm form=dir-rm branch=near */ if (ovl02_player_control_543f[base] == 0) goto plain_name;
  }
check_panel:
  /* @casm branch=near */ if (ovl02_ds_0b98_word != 0) goto plain_name;
  /* @casm branch=near */ if (ovl02_ds_0828_byte != 0) goto plain_name;
  text[0] = 0;
  {
    /* @casm loc=bx */ uint8_t *colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
    (/* @casm order=rtl */ append_padded_int_to_buf((uint8_t far *)text, colony[0x1b]));
  }
  ovl_dispatch_50(text);
  index = 0;
  goto test_index;
append_stock:
  {
    /* @casm loc=bx */ int8_t *colony = (int8_t *)(uintptr_t)ovl02_selected_colony_offset;
    /* @casm loc=si */ int16_t si_index = index;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text, *(colony + si_index + 0x8c)));
  }
next_index:
  ovl_dispatch_50(text);
  /* @casm form=inc */ ++index;
test_index:
  if (index >= 4) goto after_stock;
  if (index != 1) goto append_stock;
  {
    /* @casm loc=bx */ int8_t *colony = (int8_t *)(uintptr_t)ovl02_selected_colony_offset;
    /* @casm loc=bx */ int16_t id = colony[0x8d];
    (/* @casm order=rtl */ ovl02_append_formatted_unit_type(text, ovl02_notice_text_ids[id]));
  }
  goto next_index;
after_stock:
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(text, ovl02_word_2e38));
  ovl_dispatch_50(text);
  {
    /* @casm loc=bx */ struct Colony *colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    /* @casm loc=ax */ int16_t found;
    /* @casm loc=cx */ uint8_t *buffer;
    found = (/* @casm order=rtl */ find_colony_at_tile(colony->x, colony->y));
    found_colony = found;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)(buffer = text)), found));
  }
  ovl_dispatch_55(text);
  {
    /* @casm loc=si */ int16_t si_index = found_colony;
    /* @casm loc=bx */ struct Colony *colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    /* @casm loc=bx */ uint16_t row = colony->nation;
    row <<= 4;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text, ovl02_colony_rank_table_9870[row + si_index]));
  }
  /* @casm pad=nop */ goto show_dialog;
plain_name:
  (/* @casm order=rtl */ crt_strcpy(text, (uint8_t *)(uintptr_t)(/* @casm form=inc */ (ovl02_selected_colony_offset + 2))));
  ovl_dispatch_58(text);
  ovl_dispatch_50(text);
  {
    /* @casm loc=bx */ int16_t season = autumn;
    (/* @casm order=rtl */ ovl02_append_formatted_unit_type(text, ovl02_season_text_ids[season]));
  }
  ovl_dispatch_52(text);
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)text, year));
  ovl_dispatch_58(text);
show_dialog:
  {
    /* @casm wide=dx:ax */ uint8_t far *source = /* @casm order=rtl */ find_nth_string_in_buf(ovl02_word_93a0);
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)text, source));
  }
  ovl_dispatch_50(text);
  {
    /* @casm loc=bx */ struct Colony *colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    (/* @casm order=rtl */ call_chain_63F4_01E8(colony->nation, text));
  }
  (/* @casm order=rtl */ ovl02_render_text_dialog_far(repaint, (uint8_t far *)text));
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
  ovl02_draw_top_buttons(ovl02_top_btn_hover);
#endif
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x11B2 seg=0x0000 size=282 cc=far-caller locals="int16_t drawn, int16_t selected, int16_t out_b, int16_t sprite, int16_t rank, int16_t group, int16_t status, int16_t out_a, int16_t step, int16_t unit" label=ovl_02_thunk_1564 */
void ovl02_draw_colony_owner_list(int16_t x, int16_t y, int16_t count) {
  /* @casm frame=enter save=none */
  int16_t drawn, selected, out_b, sprite, rank, group, status, out_a, step, unit;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=dx */ int16_t top;
  drawn = 0;
  group = 3;
  /* @casm loc=ax */ int16_t span = (int8_t)ovl02_ds_024b_byte;
  step = (/* @casm order=rtl */ ovl02_layout_spacing(0x67, count, count, 2, &out_a, &out_b, span, span, y, &x));
  record = ovl02_selected_colony_offset;
  /* @casm form=sub-zero */ value = (uint8_t)((struct Colony *)(uintptr_t)record)->x;
  /* @casm form=sub-zero */ top = (uint8_t)((struct Colony *)(uintptr_t)record)->y;
  value = find_unit_at_tile(value, top);
  /* @casm pad=nop */ goto test;
default_selection:
  value = production_query_colonist_slot;
selection:
  selected = value;
  value = rank;
  if (selected != value) goto advance;
  record = sprite;
  value = record;
  record <<= 1;
  record += value;
  record <<= 2;
  record += ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16(record + 64);
  value += y;
  {
    int16_t bottom = value;
    value = x;
    record = dos_es_load16(record + 62);
    record += value;
    /* @casm form=dec */ --value;
    /* @casm form=inc */ ++record;
    /* @casm form=inc */ ++record;
    top = y;
    /* @casm form=inc */ ++top;
    (/* @casm order=rtl stage=after-push */ ovl02_draw_rect_outline_call(value, top, record, 10, bottom, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
advance:
  value = step;
  x += value;
next:
  value = unit;
  value = get_unit_prev_idx(value);
test:
  unit = value;
  if (/* @casm form=or */ value < 0) goto done;
  value = colony_owner_is_alive(value);
  if (/* @casm form=or */ value == 0) goto next;
  value = census_alive_count;
  /* @casm form=inc */ ++drawn;
  if (drawn > value) goto next;
  status = get_colony_owner_status(unit);
  value = find_colony_by_player_rank(unit);
  rank = value;
  value = consume_food_for_unit(value);
  sprite = value;
  (/* @casm order=rtl stage=before-push */ render_unit_tile_parts(x, y, value, 7));
  /* @casm branch=near */ if (mouse_previous_buttons == 0) goto default_selection;
  /* @casm branch=near */ if (ovl02_panel_mode != 0) goto default_selection;
  value = ovl02_ds_8d7e_word;
  /* @casm branch=near pad=nop */ goto selection;
done:
  return;
}
/* @casm-func addr=0x12CC seg=0x0000 size=246 cc=far-caller locals="int16_t selected, int16_t out_b, int16_t count, int16_t sprite, int16_t rank, int16_t out_a, int16_t step" label=ovl_02_thunk_16E4 */
void ovl02_draw_colony_occupation_list(int16_t occupation, int16_t x, int16_t y, int16_t zone) {
  /* @casm frame=enter save=none */
  int16_t selected, out_b, count, sprite, rank, out_a, step;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=dx */ int16_t top;
  count = count_colonists_by_occupation(occupation);
  /* @casm loc=ax */ int16_t span;
  record = zone;
  span = ovl02_table_0248[record];
  step = (/* @casm order=rtl */ ovl02_layout_spacing(occupation + 82, count, count, 2, &out_a, &out_b, span, span, y, &x));
  rank = 0;
  /* @casm pad=nop */ goto test;
default_selection:
  value = production_query_colonist_slot;
selection:
  selected = value;
  if (rank != value) goto advance;
  record = sprite;
  value = record;
  record <<= 1;
  record += value;
  record <<= 2;
  record += ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16(record + 64);
  value += y;
  /* @casm form=inc */ ++value;
  {
    int16_t bottom = value;
    value = x;
    record = dos_es_load16(record + 62);
    record += value;
    /* @casm form=dec */ --value;
    /* @casm form=inc */ ++record;
    /* @casm form=inc */ ++record;
    top = y;
    /* @casm form=inc */ ++top;
    /* @casm form=inc */ ++top;
    (/* @casm order=rtl stage=after-push */ ovl02_draw_rect_outline_call(value, top, record, 10, bottom, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
advance:
  value = step;
  x += value;
next:
  /* @casm form=inc */ ++rank;
test:
  record = ovl02_selected_colony_offset;
  value = (int8_t)((struct Colony *)(uintptr_t)record)->population;
  if (value <= rank) goto done;
  value = get_colony_status_at_rank(rank);
  if (value != occupation) goto next;
  value = consume_food_for_unit(rank);
  sprite = value;
  (/* @casm stage=before-push order=rtl */ ovl02_wt_render_unit_tile_parts((/* @casm form=inc */ (y + 1)), x, value, 7));
  /* @casm branch=near */ if (mouse_previous_buttons == 0) goto default_selection;
  /* @casm branch=near */ if (ovl02_panel_mode != 0) goto default_selection;
  value = ovl02_ds_8d7e_word;
  /* @casm branch=near */ goto selection;
done:
  return;
}
/* @casm-func addr=0x13C2 seg=0x0000 size=273 cc=far-caller locals="int16_t total, int16_t color, int16_t owner_index, int16_t unused_08, int16_t extra, int16_t group" label=ovl_02_thunk_16C0 */
int16_t ovl02_count_visible_colony_owners(int16_t kind, int16_t *out_index, int16_t *out_color, int16_t *out_extra) {
  /* @casm frame=enter save=none */
  int16_t total;
  int16_t color;
  int16_t owner_index;
  int16_t unused_08;
  int16_t extra;
  int16_t group;
  /* @casm loc=ax */ int16_t value;
  owner_index = -1;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    total = zero;
    color = zero;
    extra = zero;
  }
  if (kind == 19) goto planning;
  if (kind != 20) goto not_planning;
planning:
  /* @casm form=sub-zero */ total = (uint8_t)planning_bonus_accumulator;
  color = 63;
  /* @casm branch=near */ goto store;
not_planning:
  if (kind != 17) goto other;
  total = prod_delta_table[8];
  color = 31;
  /* @casm branch=near */ goto store;
other:
  value = get_byte_02CA(kind);
  group = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto store;
  if (/* @casm form=or */ count_colonies_with_alive_owners(kind) < 0) goto store;
  value = group;
  /* @casm pad=nop */ goto dispatch;
case_owner:
  value = group;
  owner_index = value;
  value += 23;
  color = value;
  goto after_switch;
case_13:
  owner_index = 16;
  color = 55;
  goto after_switch;
case_16:
  owner_index = 17;
  color = 57;
  goto after_switch;
case_17:
  owner_index = 18;
  color = 63;
  goto after_switch;
dispatch:
  /* @casm switch=dense form=switch-head */
  switch (value) {
    case 9: case 10: case 11: case 12: case 14: case 15: goto case_owner;
    case 13: goto case_13;
    case 16: goto case_16;
    case 17: goto case_17;
    default: goto after_switch;
  }
after_switch:
  if (owner_index > 0) {
    total = prod_delta_table[owner_index];
  }
  if (group == 17) {
    {
      /* @casm loc=ax form=sub-zero */ uint16_t bonus = planning_bonus_accumulator;
      total -= bonus;
    }
  }
store:
  if (out_index != 0) {
    value = owner_index;
    *out_index = value;
  }
  if (out_color != 0) {
    value = color;
    *out_color = value;
  }
  if (out_extra != 0) {
    value = extra;
    *out_extra = value;
  }
  return total;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x14D4 seg=0x0000 size=541 cc=far-caller locals="int16_t scroll_start, int16_t visible_count, uint8_t number_text[80], int16_t label_y_offset, int16_t text_color, int16_t owner_count, int16_t display_amount, int16_t owner_sprite, int16_t occupation, int16_t owner_index" label=ovl_02_thunk_166C */
void ovl02_draw_colony_owner_scroll_list(int16_t cargo_building, int16_t x, int16_t y, int16_t sprite) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t scroll_start;
  /* @casm init=uninit */ int16_t visible_count;
  /* @casm init=uninit */ uint8_t number_text[80];
  /* @casm init=uninit */ int16_t label_y_offset;
  /* @casm init=uninit */ int16_t text_color;
  /* @casm init=uninit */ int16_t owner_count;
  /* @casm init=uninit */ int16_t display_amount;
  /* @casm init=uninit */ int16_t owner_sprite;
  /* @casm init=uninit */ int16_t occupation;
  /* @casm init=uninit */ int16_t owner_index;
  /* @casm loc=ax init=uninit */ int16_t value;

  label_y_offset = 0;
  ovl02_ds_0070_word = (uint8_t)ovl02_colony_option;
  value = cargo_building;
  /* @casm form=inc */ ++value;
  text_color = value;
  if (cargo_building != 0) goto check_15;
  if (/* @casm form=or */ get_colony_flag_bit_cur(0) == 0) {
    text_color = 17;
  }
check_15:
  if (cargo_building == 15) goto docks;
  if (cargo_building != 17) goto draw;
docks:
  if (/* @casm form=or */ get_colony_flag_bit_cur(15) == 0) goto docks_47;
  if (/* @casm form=or */ get_colony_flag_bit_cur(17) == 0) goto draw;
  text_color = 48;
  goto draw;
docks_47:
  text_color = 47;
draw:
  (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(text_color, &ovl02_word_2da8, x, y, ovl02_ds_0842_word, ovl02_ds_0844_word));
  occupation = get_byte_02CA(cargo_building);
  if (cargo_building != 15) goto check_occ;
  if (/* @casm form=or */ get_colony_flag_bit_cur(17) != 0) {
    cargo_building = 17;
  }
check_occ:
  if (occupation >= 0) goto has_occ;
  if (cargo_building == 19) goto has_occ;
  if (cargo_building == 20) goto has_occ;
  /* @casm branch=near */ if (cargo_building != 17) goto tail;
has_occ:
  owner_count = count_colonies_with_alive_owners(cargo_building);
  value = (/* @casm form=far order=rtl */ ovl02_call_count_visible_colony_owners_c(cargo_building, &owner_index, &owner_sprite, &scroll_start));
  visible_count = value;
  if (cargo_building == 17) {
    label_y_offset = 9;
  }
  if (/* @casm form=or */ value != 0) {
    {
      /* @casm loc=ax */ int16_t width = (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x25a]);
      (/* @casm order=rtl stage=after-push */ ovl02_draw_scrollbar_c(owner_sprite, visible_count, visible_count, 0, scroll_start,
        width, width,
        (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x254]) + y + label_y_offset,
        (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x24e]) + x));
    }
  }
  if (owner_count == 0) goto tail;
  /* @casm flags=reuse */ if (owner_count <= 0) goto owners;
  follow_chain_to_end(cargo_building);
  (/* @casm form=far order=rtl */ ovl02_call_draw_colony_occupation_list_c(occupation,
    (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x23c]) + x,
    (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x242]) + y, sprite));
  /* @casm pad=nop */ goto tail;
owners:
  if (/* @casm form=or */ follow_chain_to_end(cargo_building) == 0) {
    (/* @casm form=far order=rtl */ ovl02_call_draw_colony_owner_list_c(
      (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x23c]) + x,
      (int8_t)(((uint8_t *)(uintptr_t)sprite)[0x242]) + y, -owner_count));
  }
tail:
  if (cargo_building != 17) goto tier;
  if (/* @casm form=or */ get_colony_flag_bit_cur(15) != 0) {
    cargo_building = 15;
  }
tier:
  display_amount = 0;
  if (cargo_building != 15) {
    goto check_30;
  }
  /* @casm form=sub-zero */ display_amount = (uint8_t)(((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->storage_capacity_tier);
check_30:
  if (cargo_building != 30) {
    goto check_tier;
  }
  /* @casm form=sub-zero */ display_amount = (uint8_t)(((uint8_t *)(uintptr_t)ovl02_selected_colony_offset)[0x96]);
check_tier:
  if (display_amount > 1) {
    (/* @casm order=rtl */ crt_format_word_into_buffer(display_amount, number_text, 10));
    (/* @casm order=rtl */ ovl02_draw_colored_text_call((uint8_t far *)number_text,
      (/* @casm form=dec */ (((int8_t)(((uint8_t *)(uintptr_t)sprite)[0x230]) >> 1) + x - 1)),
      ((int8_t)(((uint8_t *)(uintptr_t)sprite)[0x236]) >> 1) + y - 3, 15));
  }
  ovl02_ds_0070_word = 0;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x16F2 seg=0x0000 size=41 cc=far-caller locals="int16_t reserved_02" label=ovl_02_thunk_1834 */
void ovl02_draw_colony_sprite(int16_t x, int16_t y, int16_t sprite_id) {
  /* @casm frame=enter save=none */
  /* @casm loc=bx */ int16_t record_offset = sprite_id;
  /* @casm loc=ax */ int16_t sprite = ovl02_sprite_table_0260[record_offset];
  if (/* @casm form=or */ sprite != 0) {
    (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(sprite, &ovl02_word_2da8, x, y, ovl02_ds_0842_word, ovl02_ds_0844_word));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x171C seg=0x0000 size=180 cc=far-caller save-regs=si locals="int16_t reserved_02, int16_t reserved_04, int16_t reserved_06, int16_t tile_index, int16_t reserved_0a" label=ovl_02_thunk_14E0 */
int16_t ovl02_draw_colony_tile_panel(int16_t show_image) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t tile_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  draw_rect_outline(-1, 7, 199, 0, 128, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  value = blit_tile_with_overlay_a(ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae, 0, 8, 199, 120, 7);
  tile_index = 0;
  goto loop_test;
draw_empty:
  value = (ovl02_call_draw_colony_sprite(saved_offset, count, other_value));
next_slot:
  /* @casm form=inc */ ++tile_index;
loop_test:
  if (tile_index >= 15) goto done;
  record_offset = tile_index;
  record_offset <<= 2;
  value = dos_ds_load16((uint16_t)(record_offset + 0x266));
  count = dos_ds_load16((uint16_t)(record_offset + 0x268));
  count += 8;
  record_offset = tile_index;
  /* @casm form=sub-zero */ other_value = (uint8_t)ovl02_table_8d62[(uint16_t)record_offset];
  saved_offset = value;
  value = (int8_t)(cargo_building_map[record_offset]);
  if (/* @casm form=or */ value < 0) goto draw_empty;
  value = (ovl02_call_draw_colony_owner_scroll_list(value, saved_offset, count, other_value));
  /* @casm pad=nop */ goto next_slot;
done:
  if (show_image != 0) {
    value = ovl02_restore_clip(0, 8, 0, 120, 199, 8);
  }
  return value;
}
/* @casm-func addr=0x17D0 seg=0x0000 size=1278 cc=far-caller save-regs=di,si locals="int16_t fish_used, uint8_t text[80], int16_t debt, int16_t surplus, int16_t fish_left, int16_t gap, int16_t x, int16_t tory_count, int16_t y, int16_t threshold, int16_t border, int16_t sprite, int16_t people, int16_t step, int16_t unused_6c, int16_t rank, int16_t rebel_pct, int16_t occupation, int16_t label_x, int16_t unused_76, int16_t rebel_count, int16_t tory_pct, int16_t text_color, int16_t total_width" label=ovl_02_thunk_15C4 */
void ovl02_populate_colony_display_list(int16_t flush_screen) {
  /* @casm frame=enter save=di,si */
  int16_t fish_used;
  uint8_t text[80];
  int16_t debt, surplus, fish_left, gap, x, tory_count, y, threshold;
  int16_t border;
  int16_t sprite, people, step, unused_6c, rank, rebel_pct, occupation, label_x, unused_76, rebel_count, tory_pct, text_color, total_width;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=cx */ int16_t count;
  /* @casm loc=dx */ int16_t other;
  /* @casm loc=si */ int16_t index;
  /* @casm loc=di */ int16_t divisor;

  ovl02_call_blit_colony_rectangle(0, 130, 120, 48);
  record = ovl02_selected_colony_offset;
  value = (int8_t)((struct Colony *)(uintptr_t)record)->population;
  value += census_alive_count;
  people = value;
  x = 1;
  y = 143;
  /* @casm form=sub-zero */ value = 0;
  total_width = value;
  rank = value;
  /* @casm pad=nop */ goto width_test;
width_next:
  occupation = get_colony_status_at_rank(value);
  value = consume_food_for_unit(rank);
  sprite = value;
  index = value;
  index <<= 1;
  index += value;
  index <<= 2;
  record = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16(record + index + 62);
  total_width += value;
  /* @casm form=inc */ ++rank;
width_test:
  value = rank;
  if (people > value) goto width_next;
  ovl02_ds_a890_byte = 2;
  gap = 4;
  if (census_alive_count != 0) goto gap_test;
  gap = 0;
  /* @casm pad=nop */ goto gap_test;
reduce_gap:
  /* @casm form=dec */ --ovl02_ds_a890_byte;
gap_test:
  value = (int8_t)ovl02_ds_a890_byte;
  count = people;
  /* @casm form=dec */ --count;
  value *= count;
  value += gap;
  value += total_width;
  if (value >= 96) goto reduce_gap;
  /* @casm form=inc */ ++x;
  /* @casm form=dec */ --y;
  /* @casm form=sub-zero */ value = 0;
  debt = value;
  rank = value;
  /* @casm branch=near */ goto people_test;
color_normal:
  border = 10;
check_focus:
  if (ovl02_ds_032e_word != 1) goto check_mouse;
  if (ovl02_ds_0334_word != 0) goto check_mouse;
  if (mouse_any_event == 0) goto check_selected;
check_mouse:
  if (mouse_previous_buttons == 0) goto outline;
  if (ovl02_panel_mode == 0) goto check_selected;
outline:
  record = sprite;
  value = record;
  record <<= 1;
  record += value;
  record <<= 2;
  record += ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  {
    value = dos_es_load16(record + 64);
    value += y;
    /* @casm loc=dx */ int16_t bottom = value;
    value = x;
    record = dos_es_load16(record + 62);
    record += value;
    /* @casm form=dec */ --value;
    other = y;
    /* @casm form=inc */ ++other;
    (/* @casm order=rtl stage=after-push */ ovl02_draw_rect_outline_call(value, other, record, (uint8_t)border, bottom, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
check_selected:
  value = rank;
  /* @casm form=dir-rm */ if (ovl02_ds_8d7e_word != value) goto advance;
  if (mouse_previous_buttons == 0) goto advance;
  if (ovl02_ds_032e_word != 1) goto advance;
  if (ovl02_panel_mode != 0) goto advance;
  record = sprite;
  value = record;
  record <<= 1;
  record += value;
  record <<= 2;
  record += ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  {
    value = dos_es_load16(record + 64);
    value += y;
    /* @casm loc=dx */ int16_t bottom = value;
    value = x;
    record = dos_es_load16(record + 62);
    record += value;
    /* @casm form=dec */ --value;
    other = y;
    /* @casm form=inc */ ++other;
    (/* @casm order=rtl stage=after-push */ ovl02_draw_rect_outline_call(value, other, record, 15, bottom, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
advance:
  value = (int8_t)ovl02_ds_a890_byte;
  index = sprite;
  count = index;
  index <<= 1;
  index += count;
  index <<= 2;
  record = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value += dos_es_load16(record + index + 62);
  step = value;
  if (value < 1) {
    /* @casm form=dec */ --value;
    value = -value;
    debt += value;
  }
  value = step;
  if (value < 1) value = 1;
  step = value;
  goto debt_test;
repay:
  if (debt <= 0) goto next_rank;
  /* @casm form=dec */ --step;
  /* @casm form=dec */ --debt;
debt_test:
  if (step > 1) goto repay;
next_rank:
  value = step;
  x += value;
  record = ovl02_selected_colony_offset;
  value = (int8_t)((struct Colony *)(uintptr_t)record)->population;
  value -= rank;
  /* @casm form=dec */ --value;
  if (value == 0) x += 4;
  /* @casm form=inc */ ++rank;
people_test:
  value = rank;
  if (people <= value) goto summary;
  occupation = get_colony_status_at_rank(value);
  value = consume_food_for_unit(rank);
  sprite = value;
sprite_draw:
  (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(value, &ovl02_word_2da8, x, y, ovl02_ds_083e_word, ovl02_ds_0840_word));
  /* @casm branch=near */ if (ovl02_ds_0b98_word != 0) goto advance;
  value = rank;
  /* @casm form=dir-rm branch=near */ if (production_query_colonist_slot != value) goto check_selected;
  /* @casm branch=near */ if (ovl02_ds_032e_word != 1) goto color_normal;
  /* @casm branch=near */ if (mouse_previous_buttons != 0) goto color_normal;
  border = 15;
  /* @casm branch=near */ goto check_focus;
summary:
  value = (uint8_t)ovl02_colony_option;
  ovl02_ds_0070_word = value;
  y = 163;
  clear_pen_color();
  if (overflow_table[0] != 0) goto overflow;
  value = (uint8_t)field_fishing_yield;
  count = value;
  if (value > cap_table[0]) value = cap_table[0];
  fish_used = value;
  count -= value;
  if (count < 0) { /* @casm form=sub-zero */ count = 0; }
  fish_left = count;
  record = cap_table[0];
  other = record;
  record -= value;
  value = 0x4017;
  append_display_entry(value, record, other);
  other = prod_delta_table[0];
  other -= cap_table[0];
  surplus = other;
  record = other;
  record -= fish_left;
  value = 0x4017;
  goto append_last;
overflow:
  other = prod_delta_table[0];
  record = other;
  value = (uint8_t)field_fishing_yield;
  record -= value;
  value = 0x4017;
  append_display_entry(value, record, other);
  if (overflow_table[0] == 0) goto crosses;
  value = (int16_t)0x8017;
  other = overflow_table[0];
  /* @casm form=sub-zero */ record = 0;
append_last:
  append_display_entry(value, record, other);
crosses:
  if (prod_delta_table[17] != 0) append_display_entry(57, /* @casm form=sub-zero */ 0, prod_delta_table[17]);
  if (prod_delta_table[18] != 0) append_display_entry(63, /* @casm form=sub-zero */ 0, prod_delta_table[18]);
  render_scrollbar_list(2, y, 118, 4);
  value = calc_colony_rebel_percent();
  rebel_pct = value;
  value -= 100;
  value = -value;
  tory_pct = value;
  record = ovl02_selected_colony_offset;
  count = value;
  value = (int8_t)((struct Colony *)(uintptr_t)record)->population;
  index = value;
  other = index;
  value = count;
  count = other;
  value *= count;
  value += 50;
  divisor = 100;
  value = value / divisor;
  tory_count = value;
  count -= value;
  rebel_count = count;
  y = 132;
  value = (uint8_t)difficulty;
  value -= 10;
  value = -value;
  threshold = value;
  if ((uint8_t)((struct Colony *)(uintptr_t)record)->nation >= 4) goto ai_threshold;
  value = (uint8_t)((struct Colony *)(uintptr_t)record)->nation;
  record = value * 52;
  /* @casm form=dir-rm */ if (ovl02_player_control_543f[record] == 0) goto choose_color;
ai_threshold:
  threshold = 50;
choose_color:
  text_color = 15;
  value = tory_count;
  if (threshold <= value) text_color = 4;
  if ((threshold << 1) <= tory_count) text_color = 12;
  /* @casm branch=near */ if (rebel_pct == 0) goto tory_label;
  (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(0x7c, &ovl02_word_2da8, 2, y, ovl02_ds_083e_word, ovl02_ds_0840_word));
  record = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16(record + 0x60e);
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  x = value;
  crt_format_word_into_buffer(rebel_pct, text, 10);
  ovl_dispatch_5C(text);
  ovl_dispatch_50(text);
  ovl_dispatch_5E(text);
  append_int_to_buf((uint8_t far *)text, rebel_count);
  ovl_dispatch_60(text);
  (/* @casm order=rtl */ ovl02_draw_colored_text_call((uint8_t far *)text, x, (/* @casm form=inc */ (y + 1)), text_color));
tory_label:
  /* @casm branch=near */ if (tory_pct == 0) goto finish;
  crt_format_word_into_buffer(tory_pct, text, 10);
  ovl_dispatch_5C(text);
  ovl_dispatch_50(text);
  ovl_dispatch_5E(text);
  append_int_to_buf((uint8_t far *)text, tory_count);
  ovl_dispatch_60(text);
  value = 117;
  record = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value -= dos_es_load16(record + 0x61a);
  x = value;
width_call:
  index = value;
  {
    /* @casm loc=cx */ int16_t y1;
    (/* @casm order=rtl stage=before-push */ ovl02_draw_colored_text_call((uint8_t far *)(far_uintptr_t)dos_make_far_ptr(dos_get_ss(), (uintptr_t)text),
      (label_x = ((index -= (/* @casm order=rtl stage=after-push */ ovl02_calc_string_pixel_width(/* @casm form=sub-zero */ 0, (uint8_t far *)text, ovl02_word_089e, ovl02_word_08a0))))),
      (y1 = (/* @casm form=inc */ (y+1))), text_color));
  }
  (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(0x7d, &ovl02_word_2da8, x, y, ovl02_ds_083e_word, ovl02_ds_0840_word));
finish:
  ovl02_ds_0070_word = 0;
  if (flush_screen != 0) ovl02_restore_clip(0, 130, 0, 48, 120, 130);
}
/* @casm-func addr=0x1CCE seg=0x0000 size=376 cc=far-caller save-regs=si locals="int16_t item_count, int16_t list_y, int16_t row_index, int16_t reserved_08" label=ovl_02_thunk_1558 */
int16_t ovl02_render_colony_display_list(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t item_count;
  /* @casm init=uninit */ int16_t list_y;
  /* @casm init=uninit */ int16_t row_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  value = (uint8_t)(ovl02_colony_option);
  ovl02_ds_0070_word = value;
  list_y = 0x86;
  clear_pen_color();
  row_index = 0;
draw_summary_row:
  value = row_index;
  record_offset = value;
  record_offset <<= 1;
  if (*(int16_t *)((uint8_t *)ovl02_table_8dc8 + (uint16_t)record_offset) == 0) goto next_summary_row;
  if (value == 5) goto next_summary_row;
  if (/* @casm form=or */ value != 0) {
    value += 23;
    count = record_offset;
    record_offset = *(int16_t *)((uint8_t *)ovl02_table_8e32 + (uint16_t)record_offset);
    saved_offset = count;
    other_value = *(int16_t *)((uint8_t *)ovl02_table_8dc8 + (uint16_t)saved_offset);
    other_value += record_offset;
    append_display_entry(value, record_offset, other_value);
  }
next_summary_row:
  /* @casm form=inc */ ++row_index;
  if (row_index <= 7) goto draw_summary_row;
  value = render_scrollbar_list(0xd5, list_y, 89, 2);
  list_y += 14;
  clear_pen_color();
  row_index = 8;
collect_cargo_row:
  item_count = 0;
  record_offset = row_index;
  if ((int8_t)(profession_cargo_map[record_offset]) >= 0) {
    value = (int8_t)(profession_cargo_map[record_offset]);
    record_offset = value;
    record_offset <<= 1;
    value = *(int16_t *)((uint8_t *)ovl02_table_8e5a + (uint16_t)record_offset);
    item_count = value;
  }
  record_offset = row_index;
  record_offset <<= 1;
  if (*(int16_t *)((uint8_t *)ovl02_table_8dc8 + (uint16_t)record_offset) != 0) goto read_cargo_amount;
  if (item_count == 0) goto next_cargo_row;
read_cargo_amount:
  value = row_index;
  record_offset = value;
  record_offset <<= 1;
  value += 23;
  other_value = *(int16_t *)((uint8_t *)ovl02_table_8dc8 + (uint16_t)record_offset);
  if (other_value < item_count) {
    other_value = item_count;
  }
  record_offset = item_count;
  append_display_entry(value, record_offset, other_value);
next_cargo_row:
  /* @casm form=inc */ ++row_index;
  if (row_index <= 15) goto collect_cargo_row;
  value = render_scrollbar_list(0xd5, list_y, 89, 2);
  list_y += 14;
  clear_pen_color();
  value = prod_delta_table[5];
  if ((uint16_t)(cap_table[5]) >= (uint16_t)(value)) goto append_food_delta;
  if (cap_table[5] != 0) {
    value = 28;
    other_value = cap_table[5];
    /* @casm form=sub-zero */ record_offset = 0;
    append_display_entry(value, record_offset, other_value);
  }
  other_value = prod_delta_table[5];
  other_value -= cap_table[5];
  value = 28;
  goto append_special_food_entry;
append_food_delta:
  if (/* @casm form=or */ value != 0) {
    other_value = value;
    value = 28;
    /* @casm form=sub-zero */ record_offset = 0;
    append_display_entry(value, record_offset, other_value);
  }
  if (overflow_table[5] == 0) goto check_unit_production;
  value = (int16_t)0x801c;
  other_value = overflow_table[5];
append_special_food_entry:
  /* @casm form=sub-zero */ record_offset = 0;
  append_display_entry(value, record_offset, other_value);
check_unit_production:
  value = unit_prod_table[5];
  if (/* @casm form=dir-rm */ prod_delta_table[16] != value) {
    other_value = prod_delta_table[16];
    other_value -= value;
    value = 55;
    /* @casm form=sub-zero */ record_offset = 0;
    append_display_entry(value, record_offset, other_value);
  }
  if (unit_prod_table[5] != 0) {
    value = (int16_t)0x8037;
    other_value = unit_prod_table[5];
    /* @casm form=sub-zero */ record_offset = 0;
    append_display_entry(value, record_offset, other_value);
  }
  value = render_scrollbar_list(0xd5, list_y, 89, 4);
  ovl02_ds_0070_word = 0;
  return value;
}
/* @casm-func addr=0x1E46 seg=0x0000 size=526 cc=far-caller locals="uint8_t far *name, int16_t tools, int16_t y_adjust, int16_t width, int16_t unused_0c, int16_t height, int16_t column, uint8_t title[80], int16_t start_x, int16_t row_y, int16_t unit_num, int16_t row, int16_t cost, int16_t step, int16_t draw_x, int16_t draw_y, int16_t unit, int16_t columns, int16_t color" label=ovl_02_thunk_16D8 */
void ovl02_format_build_item_detail(void) {
  /* @casm frame=enter save=none */
  /* @casm wide=stack */ uint8_t far *name;
  int16_t tools, y_adjust, width, unused_0c, height, column;
  uint8_t title[80];
  int16_t start_x, row_y, unit_num, row, cost, step, draw_x, draw_y, unit, columns;
  int16_t color;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ int16_t record;
  /* @casm loc=dx */ int16_t other;
  if (ovl02_ds_0b98_word == 0) goto default_title;
  title[0] = 0;
  cost = (/* @casm order=rtl */ get_unit_cost_and_moves((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production, &tools));
  name = ovl02_get_unit_name_call((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production);
  if (name != 0) (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)title, name));
  (/* @casm order=rtl form=shared-call */ ovl02_draw_centered_text_far((uint8_t far *)title, 211, 91, 132, 57));
  /* @casm pad=nop */ goto start;
default_title:
  (/* @casm order=rtl form=shared-call */ ovl02_draw_centered_text_far(find_nth_string_in_buf(ovl02_word_939a), 211, 91, 132, 57));
start:
  row_y = 158;
  value = 213;
  start_x = value;
  draw_x = value;
  step = 18;
  columns = 5;
  value = 16;
  width = value;
  height = value;
  /* @casm form=sub-zero */ value = 0;
  column = value;
  row = value;
  unit_num = value;
  y_adjust = value;
  record = ovl02_selected_colony_offset;
  /* @casm form=sub-zero */ value = (uint8_t)((struct Colony *)(uintptr_t)record)->x;
  /* @casm form=sub-zero */ other = (uint8_t)((struct Colony *)(uintptr_t)record)->y;
  value = find_unit_at_tile(value, other);
  unused_0c = value;
  /* @casm branch=near pad=nop */ goto test;
small_sprite:
  {
    (/* @casm order=rtl stage=after-push form=lea */ ovl02_draw_sprite_scaled_call(get_unit_cargo_sprite(unit), (width >> 1) + draw_x, &ovl02_word_2da8, 35, (/* @casm form=dec */ (height + draw_y - 1)), ovl02_ds_083e_word, ovl02_ds_0840_word));
  }
selection:
  value = census_threshold;
  if (unit_num != value) goto advance;
  color = 10;
  if (mouse_previous_buttons == 0) goto other_mode;
  if (ovl02_panel_mode == 4) {
    color = 15;
  }
other_mode:
  if (ovl02_ds_032e_word != 3) goto check_color;
  if (ovl02_ds_0334_word != 0) {
    color = 15;
  }
check_color:
  if (color == 0) goto advance;
  if (ovl02_ds_0b98_word == 0) {
    value = draw_x;
    record = width;
    record += value;
    /* @casm form=dec */ --value;
    other = row_y;
    other -= y_adjust;
    /* @casm form=dec */ --other;
    (/* @casm order=rtl stage=after-push */ ovl02_draw_rect_outline_call(value, other, record, (uint8_t)color, height + row_y, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
advance:
  value = step;
  draw_x += value;
  value = columns;
  /* @casm form=inc */ ++column;
  if (column < value) goto next_num;
  column = 0;
  /* @casm form=inc */ ++row;
  /* @casm branch=near */ if (row >= 3) goto done;
  if (row == 1) {
    row_y = 152;
  } else {
    row_y = 144;
  }
  draw_x = 213;
  columns = 17;
  width = 3;
  value = 5;
  step = value;
  height = value;
  y_adjust = 1;
next_num:
  /* @casm form=inc */ ++unit_num;
next:
  value = unit;
  value = get_unit_prev_idx(value);
test:
  unit = value;
  if (/* @casm form=or */ value < 0) goto done;
  record = value * 28;
  record = (uint8_t)colony_owner_index[record];
  value = record;
  record <<= 1;
  record += value;
  record <<= 1;
  record += value;
  record <<= 1;
  if (pop_score_table[record] != 0) goto next;
  value = row_y;
  draw_y = value;
  /* @casm branch=near */ if (row != 0) goto small_sprite;
  (/* @casm order=rtl */ ovl02_render_unit_tile_call(unit, 0, draw_x, 100, 16, value));
  /* @casm branch=near */ goto selection;
done:
  return;
}

/* --- Panel geometry, buttons, and ship/cargo rendering --- */

/* @casm-func addr=0x2054 seg=0x0000 size=56 cc=far-caller locals="int16_t text_width, int16_t reserved_04" label=ovl_02_thunk_157C */
void ovl02_lookup_colony_text(int16_t text_id, int16_t *width_out, int16_t *height_out) {
  /* @casm frame=enter save=none */
  int16_t text_width;
  /* @casm wide=dx:ax */ uint8_t far *text = find_nth_string_in_buf(text_id);
  text_width = ovl02_measure_string(text);
  /* @casm loc=ax */ int16_t height = (uint8_t)/* @casm seg=es */ ovl02_font_metrics_89e[0];
  /* @casm form=dec */ --height;
  /* @casm loc=cx */ int16_t width = text_width;
  width += 6;
  *width_out = width;
  height += 4;
  *height_out = height;
  return;
}
/* @casm-func addr=0x208C seg=0x0000 size=334 cc=far-caller save-regs=di,si locals="uint8_t bottom_right_color, uint8_t text_color, int16_t fill_color, int16_t box_width, int16_t box_height, uint8_t top_left_color, int16_t text_x, int16_t text_y" label=ovl_02_thunk_1660 */
void ovl02_draw_colony_text_grid(int16_t text_index, int16_t x, int16_t y, uint8_t style) {
  /* @casm frame=enter save=di,si */
  /* @casm init=uninit */ uint8_t bottom_right_color;
  /* @casm init=uninit */ uint8_t text_color;
  /* @casm init=uninit */ int16_t fill_color;
  /* @casm init=uninit */ int16_t box_width;
  /* @casm init=uninit */ int16_t box_height;
  /* @casm init=uninit */ uint8_t top_left_color;
  /* @casm init=uninit */ int16_t text_x;
  /* @casm init=uninit */ int16_t text_y;
  /* @casm loc=si init=uninit */ int16_t left;
  /* @casm loc=di init=uninit */ int16_t top;

  {
    /* @casm loc=ax */ int16_t bit = style & 1;
    if (bit != 0) goto light;
  }
  text_color = 15;
  fill_color = -1;
  top_left_color = 0x39;
  bottom_right_color = 0x30;
  /* @casm pad=nop */ goto framed;
light:
  text_color = 0;
  fill_color = 15;
  top_left_color = 0x30;
  bottom_right_color = 0x39;
framed:
  {
    /* @casm loc=ax init=uninit */ int16_t *height_out;
    /* @casm loc=cx init=uninit */ int16_t *width_out;
    (/* @casm form=far order=rtl */ ovl02_call_lookup_colony_text(text_index, width_out = &box_width, height_out = &box_height));
  }
  /* @casm loc=ax */ int16_t t = x;
  t += 3;
  text_x = t;
  t = y;
  /* @casm form=inc */ ++t;
  /* @casm form=inc */ ++t;
  text_y = t;
  {
    /* @casm loc=ax */ int16_t x0 = x;
    /* @casm loc=dx */ int16_t x1 = x0;
    /* @casm loc=bx */ int16_t y1;
    x1 += box_width;
    y1 = y;
    y1 += box_height;
    /* @casm form=dec */ --y1;
    /* @casm form=dec */ --x1;
    left = x0;
    (/* @casm stage=after-push */ ovl02_draw_hline_call(x0, x1, y1, bottom_right_color, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  {
    /* @casm loc=ax */ int16_t x1 = x;
    /* @casm loc=bx */ int16_t y1;
    /* @casm loc=dx */ int16_t y0;
    x1 += box_width;
    /* @casm form=dec */ --x1;
    y1 = y;
    y1 += box_height;
    /* @casm form=lea */ y1 = y1 + -1;
    y0 = y;
    top = y0;
    (/* @casm stage=after-push */ ovl02_draw_vline_call(x1, y0, y1, bottom_right_color, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  {
    /* @casm loc=bx */ int16_t y0 = top;
    /* @casm loc=ax */ int16_t x0 = left;
    /* @casm loc=dx */ int16_t x1 = x;
    x1 += box_width;
    /* @casm form=dec */ --x1;
    (/* @casm stage=after-push */ ovl02_draw_hline_call(x0, x1, y0, top_left_color, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  {
    /* @casm loc=ax */ int16_t x0 = left;
    /* @casm loc=bx */ int16_t y1 = y;
    /* @casm loc=dx */ int16_t y0;
    y1 += box_height;
    /* @casm form=dec */ --y1;
    y0 = top;
    (/* @casm stage=after-push */ ovl02_draw_vline_call(x0, y0, y1, top_left_color, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  if (fill_color >= 0) {
    /* @casm loc=ax */ int16_t x0 = x;
    /* @casm loc=bx */ int16_t w;
    /* @casm loc=dx */ int16_t y0;
    /* @casm form=inc */ ++x0;
    w = box_width;
    /* @casm form=dec */ --w;
    /* @casm form=dec */ --w;
    y0 = y;
    /* @casm form=inc */ ++y0;
    (/* @casm stage=after-push */ ovl02_fill_rect_call(x0, y0, w, (uint8_t)fill_color, (/* @casm form=dec */ (box_height - 2)), ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  (/* @casm order=rtl */ ovl02_draw_colored_text_call(find_nth_string_in_buf(text_index), text_x, text_y, text_color));
}
/* @casm-func addr=0x21DA seg=0x0000 size=136 cc=far-caller locals="int16_t highlight" label=ovl_02_thunk_1708 */
void ovl02_routine_21da(void) {
  /* @casm frame=enter */
  int16_t highlight;
  /* @casm loc=ax */ int16_t flag;
  highlight = -1;
  if (mouse_previous_buttons != 0 && ovl02_panel_mode == 4) {
    highlight = ovl02_ds_0342_word;
  }
  ovl02_call_blit_colony_rectangle(216, 138, 30, 9);
  ovl02_call_blit_colony_rectangle(270, 138, 30, 9);
  if ((int8_t)(((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production) >= 0) {
    (/* @casm order=rtl */ ovl02_call_draw_colony_text_grid(ovl02_word_93a2, 216, 138, ((uint16_t)highlight < 1) & 1));
  }
  if (highlight != 1) goto not_selected;
  flag = 1;
  goto have_flag;
not_selected:
  /* @casm form=sub-zero */ flag = 0;
have_flag:
  (/* @casm form=reset-sp order=rtl */ ovl02_call_draw_colony_text_grid(ovl02_word_93a4, 270, 138, flag & 1));
}
/* @casm-func addr=0x2262 seg=0x0000 size=84 cc=far-caller no-prologue label=ovl_02_thunk_175C */
void ovl02_refresh_colony_panel_image(void) {
  /* @casm frame=none save=none */
  if (mouse_previous_buttons == 0) goto redraw;
  if (ovl02_panel_mode == 4) goto done;
redraw:
  (ovl02_call_blit_colony_rectangle(0x10e, 0x8a, 30, 9));
  /* @casm loc=ax */ int16_t flag = ((uint16_t)ovl02_ds_0334_word < 1);
  flag &= 1;
  flag |= 2;
  (ovl02_call_draw_colony_text_grid(ovl02_word_93a4, 0x10e, 0x8a, flag));
  (/* @casm order=rtl */ ovl02_restore_clip(0x10e, 0x8a, 0x10e, 9, 30, 0x8a));
done:
  return;
}
/* @casm-func addr=0x22B6 seg=0x0000 size=461 cc=far-caller locals="uint8_t far *name, int16_t tools, int16_t panel_width, int16_t max_per_row, int16_t height, uint8_t text[80], int16_t x, int16_t y, int16_t remaining, int16_t cost, int16_t row, int16_t rows, int16_t max_rows, int16_t filled, int16_t sprite_width, int16_t row_height, int16_t per_row, int16_t color" label=ovl_02_thunk_1798 */
void ovl02_render_build_item_detail(void) {
  /* @casm frame=enter save=none */
  uint8_t far *name;
  int16_t tools, panel_width, max_per_row, height;
  uint8_t text[80];
  int16_t x, y, remaining, cost, row, rows, max_rows, filled, sprite_width, row_height, per_row, color;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint16_t record;
  /* @casm loc=cx */ int16_t divisor;
  text[0] = 0;
  cost = (/* @casm order=rtl */ get_unit_cost_and_moves((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production, &tools));
  name = ovl02_get_unit_name_call((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production);
  if (name != 0) {
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)text, name));
  }
  (/* @casm order=rtl */ ovl02_center_text((uint8_t far *)text, 211, 91, 132, 57));
  ovl02_call_build_buttons();
  value = 90;
  record = ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  divisor = dos_es_load16(record + 0x2d2);
  sprite_width = divisor;
  /* @casm form=inc */ ++divisor;
  value = value / divisor;
  max_per_row = value;
  max_rows = 4;
  divisor = dos_es_load16(record + 0x2d4);
  divisor >>= 1;
  row_height = divisor;
  per_row = value;
  divisor = value;
  value = cost;
  /* @casm form=dec */ --value;
  record = value;
  value = value / divisor;
  /* @casm form=inc */ ++value;
  rows = value;
  if (value > 4) {
    rows = 4;
    value = (int16_t)record;
    /* The original sign-mask idiom wraps at INT16_MIN. */
    /* @casm loc=dx */ int16_t sign = value >> 15;
    value ^= sign;
    value = (int16_t)((uint16_t)value - (uint16_t)sign);
    value >>= 2;
    value ^= sign;
    value = (int16_t)((uint16_t)value - (uint16_t)sign);
    /* @casm form=inc */ ++value;
    per_row = value;
  }
  record = ovl02_selected_colony_offset;
  remaining = ((struct Colony *)(uintptr_t)record)->hammers;
  panel_width = 91;
  value = row_height;
  value *= rows;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  height = value;
  if (rows == 8) height = 48;
  x = 212;
  y = 146;
  row = 0;
  /* @casm pad=nop */ goto test;
draw:
  record = remaining;
  if ((int16_t)record > per_row) record = per_row;
  filled = record;
  (/* @casm order=rtl stage=after-push */ ovl02_draw_scrollbar_c(55, per_row, record, 1, 0, 0, 89, y, x));
  value = filled;
  remaining -= value;
  value = row_height;
  y += value;
  /* @casm form=inc */ ++row;
test:
  value = rows;
  if (row < value) goto draw;
  /* @casm branch=near */ if (tools == 0) goto done;
  text[0] = 0;
  ovl_dispatch_5E(text);
  ovl02_append_formatted_unit_type(text, ovl02_word_2e10);
  ovl_dispatch_50(text);
  append_int_to_buf((uint8_t far *)text, tools);
  ovl_dispatch_50(text);
  ovl02_append_formatted_unit_type(text, ovl02_word_97dc);
  ovl_dispatch_60(text);
  value = tools;
  record = ovl02_selected_colony_offset;
  if (((struct Colony *)(uintptr_t)record)->stock[14] >= value) {
    value = 7;
    /* @casm pad=nop */ goto draw_color;
  }
  value = 15;
draw_color:
  color = value;
  (/* @casm order=rtl form=reset-sp */ ovl02_center_text((uint8_t far *)text, 211, 91, 170, value));
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2484 seg=0x0000 size=46 cc=far-caller label=ovl_02_thunk_15B8 */
int16_t ovl02_get_colony_slot_rectangle(int16_t index, int16_t *x_out, int16_t *y_out, int16_t *width_out, int16_t *height_out) {
  /* @casm frame=bp-r save=none */
  /* @casm loc=ax */ int16_t x_position = index;
  /* @casm loc=cx */ int16_t index_copy = x_position;
  x_position <<= 1;
  x_position += index_copy;
  x_position <<= 2;
  x_position += 127;
  *x_out = x_position;
  *y_out = 165;
  *width_out = 10;
  *height_out = 22;
  return x_position;
}
/* @casm-func addr=0x24B2 seg=0x0000 size=921 cc=far-caller save-regs=si locals="uint8_t ship_name[80], int16_t sprite_width, int16_t cargo_quantity, int16_t sprite_height, int16_t column_index, int16_t cargo_x, int16_t row_y, int16_t ship_row, int16_t cargo_sprite_width, int16_t slot_index, int16_t cargo_sprite_base, int16_t cargo_width, int16_t cargo_height, int16_t cargo_kind, int16_t ship_x, int16_t ship_y, int16_t unit_index, uint8_t outline_color, int16_t ships_per_row" label=ovl_02_thunk_160C */
void ovl02_draw_colony_build_and_units(int16_t restore) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ uint8_t ship_name[80];
  /* @casm init=uninit */ int16_t sprite_width;
  /* @casm init=uninit */ int16_t cargo_quantity;
  /* @casm init=uninit */ int16_t sprite_height;
  /* @casm init=uninit */ int16_t column_index;
  /* @casm init=uninit */ int16_t cargo_x;
  /* @casm init=uninit */ int16_t row_y;
  /* @casm init=uninit */ int16_t ship_row;
  /* @casm init=uninit */ int16_t cargo_sprite_width;
  /* @casm init=uninit */ int16_t slot_index;
  /* @casm init=uninit */ int16_t cargo_sprite_base;
  /* @casm init=uninit */ int16_t cargo_width;
  /* @casm init=uninit */ int16_t cargo_height;
  /* @casm init=uninit */ int16_t cargo_kind;
  /* @casm init=uninit */ int16_t ship_x;
  /* @casm init=uninit */ int16_t ship_y;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm init=uninit */ uint8_t outline_color;
  /* @casm init=uninit */ int16_t ships_per_row;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  (ovl02_call_blit_colony_rectangle(121, 130, 84, 48));
  if (scored_unit_count != 0) goto units;
  (/* @casm order=rtl */ ovl02_draw_centered_text_far(find_nth_string_in_buf(ovl02_word_2dd0), 121, 84, 0x84, 57));
  slot_index = 0;
  goto empty_test;
empty_next:
  /* @casm form=inc */ ++slot_index;
empty_test:
  /* @casm branch=near */ if (slot_index >= 6) goto finish;
  {
    /* @casm loc=cx */ int16_t *x_ref;
    (/* @casm order=rtl */ ovl02_call_unit_slot_rect_70d8(slot_index, x_ref = &cargo_x, &row_y, &cargo_width, &cargo_height));
  }
  (/* @casm order=rtl form=lea */ ovl02_draw_sprite_clipped_call(0x7b, &ovl02_word_2da8, cargo_x, row_y, ovl02_ds_083e_word, ovl02_ds_0840_word));
  goto empty_next;
units:
  ship_name[0] = 0;
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(ship_name, ovl02_word_2de8));
  ovl_dispatch_55(ship_name);
  value = find_nth_unit_at_colony(production_cache_scratch_a);
  unit_index = value;
  record_offset = value * 0x1c;
  record_offset = (uint8_t)(colony_owner_index[record_offset]);
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  {
    /* @casm wide=dx:ax */ uint8_t far *source = /* @casm order=rtl */ find_nth_string_in_buf(*(uint16_t *)(uintptr_t)(record_offset + 0x5230));
    (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)ship_name, source));
  }
  (/* @casm order=rtl */ ovl02_draw_centered_text_far((uint8_t far *)ship_name, 121, 84, 0x84, 57));
  row_y = 0x93;
  value = 0x82;
  cargo_x = value;
  ship_x = value;
  ships_per_row = 4;
  value = 16;
  sprite_width = value;
  sprite_height = value;
  /* @casm form=sub-zero */ value = 0;
  column_index = value;
  ship_row = value;
  slot_index = value;
  /* @casm branch=near pad=nop */ goto units_test;
scaled:
  {
    /* @casm loc=bx */ int16_t type_off;
    /* @casm loc=ax */ int16_t sprite;
    /* @casm loc=dx */ int16_t x_pos;
    type_off = unit_index * 0x1c;
    type_off = (uint8_t)(colony_owner_index[type_off]);
    sprite = type_off;
    type_off <<= 1;
    type_off += sprite;
    type_off <<= 1;
    type_off += sprite;
    type_off <<= 1;
    sprite = *(uint8_t *)(uintptr_t)(type_off + 0x5232);
    x_pos = sprite_width;
    x_pos >>= 1;
    x_pos += ship_x;
    (/* @casm order=rtl form=lea stage=after-push */ ovl02_draw_sprite_scaled_call(sprite, x_pos, &ovl02_word_2da8, 25, (/* @casm form=dec */ (ship_y + sprite_height - 1)), ovl02_ds_083e_word, ovl02_ds_0840_word));
  }
highlight:
  value = production_cache_scratch_a;
  if (slot_index == value) goto pick_color;
  value = production_cache_scratch_b;
  if (slot_index != value) goto advance;
pick_color:
  outline_color = 0;
  value = production_cache_scratch_a;
  if (slot_index == value) {
    outline_color = 10;
  }
  if (mouse_previous_buttons == 0) goto check_mode;
  if (ovl02_panel_mode != 8) goto check_mode;
  if (ovl02_ds_a88b_byte == 0) {
    outline_color = 15;
  }
check_mode:
  if (ovl02_ds_032e_word != 2) goto check_color;
  if (ovl02_ds_0334_word == 0) goto check_color;
  value = production_cache_scratch_b;
  if (slot_index == value) {
    outline_color = 15;
  }
check_color:
  if (outline_color == 0) goto advance;
  if (ovl02_ds_0b98_word == 0) {
    {
      value = ship_x;
      record_offset = value;
      record_offset += sprite_width;
      /* @casm form=dec */ --value;
      other_value = ship_y;
      /* @casm form=dec */ --other_value;
      (/* @casm stage=after-push order=rtl */ ovl02_draw_rect_outline_call(value, other_value, record_offset, outline_color, ship_y + sprite_height,
        ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
    }
  }
advance:
  value = ((-(int16_t)((uint16_t)ship_row < 1)) & 13) + 5;
  ship_x += value;
  value = ships_per_row;
  /* @casm form=inc */ ++column_index;
  if (column_index < value) goto units_next;
  column_index = 0;
  /* @casm form=inc */ ++ship_row;
  if (ship_row <= 1) goto next_row;
units_done:
  value = find_nth_unit_at_colony(production_cache_scratch_a);
  unit_index = value;
  slot_index = 0;
  /* @casm branch=near pad=nop */ goto cargo_test;
next_row:
  ship_x = 0x7c;
  row_y = 0x8b;
  ships_per_row = 16;
  sprite_width = 3;
  sprite_height = 4;
units_next:
  /* @casm form=inc */ ++slot_index;
units_test:
  value = scored_unit_count;
  if (slot_index >= value) goto units_done;
  value = find_nth_unit_at_colony(slot_index);
  unit_index = value;
  value = row_y;
  ship_y = value;
  record_offset = unit_index * 0x1c;
  if ((uint8_t)(colony_owner_index[record_offset]) < 13) goto pick_draw;
  if ((uint8_t)(colony_owner_index[record_offset]) > 18) goto pick_draw;
  if (ship_row != 0) goto pick_draw;
  /* @casm form=dec */ --value;
  ship_y = value;
  if (slot_index == 0) {
    goto pick_draw;
  }
  /* @casm form=dec */ --value;
  ship_y = value;
pick_draw:
  /* @casm branch=near */ if (ship_row != 0) goto scaled;
  {
    /* @casm loc=ax */ int16_t unit_ref;
    unit_ref = unit_index;
    /* @casm form=sub-zero */ other_value = 0;
    record_offset = ship_x;
    (/* @casm stage=after-push order=rtl */ ovl02_render_unit_tile_call(unit_ref, other_value, record_offset, 100, 16, ship_y));
  }
  /* @casm branch=near */ goto highlight;
cargo_39:
  saved_offset = 39;
cargo_draw:
  cargo_sprite_base = saved_offset;
  saved_offset += cargo_kind;
  count = saved_offset;
  value = count;
  saved_offset <<= 1;
  saved_offset += value;
  saved_offset <<= 2;
  {
    /* @casm loc=bx */ uint16_t sheet = ovl02_ds_083e_word;
    /* @casm loc=ax */ int16_t width;
    /* @casm loc=ax */ int16_t half_w;
    /* @casm loc=dx */ int16_t x_pos;
    /* @casm loc=ax */ int16_t sprite;
    dos_set_es(ovl02_ds_0840_word);
    width = dos_es_load16(sheet + saved_offset + 62);
    cargo_sprite_width = width;
  cargo_push:
    half_w = width;
    half_w >>= 1;
    x_pos = cargo_width;
    /* @casm form=dec */ --x_pos;
    x_pos >>= 1;
    x_pos -= half_w;
    x_pos += cargo_x;
    /* @casm form=inc */ ++x_pos;
    sprite = count;
    (/* @casm form=shared-call order=rtl stage=after-push */ ovl02_draw_sprite_clipped_call(sprite, (/* @casm form=lea */ &ovl02_word_2da8), x_pos, row_y, sheet, dos_get_es()));
  }
  goto cargo_next;
cargo_empty:
  (/* @casm form=shared-call anchor=here order=rtl */ ovl02_draw_sprite_clipped_call(0x7b, (/* @casm form=lea */ &ovl02_word_2da8), cargo_x, row_y, ovl02_ds_083e_word, ovl02_ds_0840_word));
cargo_next:
  /* @casm form=inc */ ++slot_index;
cargo_test:
  if (slot_index >= 6) goto finish;
  {
    /* @casm loc=cx */ int16_t *y_ref;
    /* @casm loc=dx */ int16_t *x_ref;
    (/* @casm order=rtl */ ovl02_call_unit_slot_rect_70d8(slot_index, x_ref = &cargo_x, y_ref = &row_y, &cargo_width, &cargo_height));
  }
  record_offset = unit_index * 0x1c;
  record_offset = (uint8_t)(colony_owner_index[record_offset]);
  value = record_offset;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  record_offset += value;
  record_offset <<= 1;
  value = (uint8_t)(pop_score_table[record_offset]);
  if (value <= slot_index) goto cargo_empty;
  value = get_sorted_pos(unit_index, slot_index);
  cargo_kind = value;
  value = get_nibble(unit_index, slot_index);
  cargo_quantity = value;
  if (cargo_kind < 0) goto cargo_next;
  /* @casm branch=near */ if (value < 0x64) goto cargo_39;
  saved_offset = 23;
  /* @casm branch=near */ goto cargo_draw;
finish:
  if (restore != 0) {
    (/* @casm order=rtl */ ovl02_restore_clip(0x79, 0x82, 0x79, 48, 84, 0x82));
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x284C seg=0x0000 size=82 cc=far-caller label=ovl_02_thunk_14EC */
void ovl02_draw_colony_panel_image(int16_t restore) {
  /* @casm frame=bp-r save=none */
  (/* @casm form=reset-sp */ ovl02_call_blit_colony_rectangle(0xd3, 0x82, 91, 48));
  /* @casm loc=ax */ int16_t choice = (uint8_t)ovl02_message_choice;
  goto dispatch;
case_0:
  (ovl02_call_render_colony_display_list());
  goto after_switch;
case_1:
  (ovl02_call_format_build_item_detail());
  goto after_switch;
case_2:
  (ovl02_call_render_build_item_detail());
  goto after_switch;
dispatch:
  if (/* @casm form=or */ choice == 0) goto case_0;
  /* @casm form=dec */ --choice;
  if (/* @casm flags=reuse */ choice == 0) goto case_1;
  /* @casm form=dec */ --choice;
  if (/* @casm flags=reuse */ choice == 0) goto case_2;
after_switch:
  if (restore != 0) {
    (/* @casm order=rtl */ ovl02_restore_clip(0xd3, 0x82, 0xd3, 48, 91, 0x82));
  }
  return;
}
/* @casm-func addr=0x289E seg=0x0000 size=55 cc=far-caller locals="int16_t reserved_02, int16_t reserved_04" label=ovl_02_thunk_15AC */
int16_t ovl02_draw_colony_rect_outline(int16_t cargo_kind, int16_t outline_color) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t reserved_02;
  /* @casm init=uninit */ int16_t reserved_04;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t right;
  /* @casm loc=dx init=uninit */ int16_t top;
  /* @casm loc=cl init=uninit */ uint8_t color;
  value = cargo_kind * 0x13;
  /* @casm form=inc */ ++value;
  if (ovl02_ds_0b98_word == 0) {
    right = value;
    right += 18;
    /* @casm form=dec */ --value;
    top = 0xb3;
    value = (/* @casm stage=after-push order=rtl */ ovl02_draw_rect_outline_call(value, top, right, (color = (uint8_t)outline_color), 0xc7,
        ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x28D6 seg=0x0000 size=598 cc=far-caller save-regs=si locals="int16_t amount_color, int16_t text_width, int16_t digit_color, uint8_t stock_text[80], uint8_t number_text[20], int16_t label_color, int16_t column_x, int16_t hundreds, int16_t sprite_y, int16_t reserved_74, int16_t remainder, int16_t text_x, int16_t reserved_7a, int16_t text_y, int16_t cargo_index, int16_t cargo_sprite_x" label=ovl_02_thunk_1654 */
void ovl02_render_colony_stock_display(int16_t restore) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t amount_color;
  /* @casm init=uninit */ int16_t text_width;
  /* @casm init=uninit */ int16_t digit_color;
  uint8_t stock_text[80];
  uint8_t number_text[20];
  /* @casm init=uninit */ int16_t label_color;
  /* @casm init=uninit */ int16_t column_x;
  /* @casm init=uninit */ int16_t hundreds;
  /* @casm init=uninit */ int16_t sprite_y;
  /* @casm init=uninit */ int16_t reserved_74;
  /* @casm init=uninit */ int16_t remainder;
  /* @casm init=uninit */ int16_t text_x;
  /* @casm init=uninit */ int16_t reserved_7a;
  /* @casm init=uninit */ int16_t text_y;
  /* @casm init=uninit */ int16_t cargo_index;
  /* @casm init=uninit */ int16_t cargo_sprite_x;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other;
  /* @casm loc=si init=uninit */ int16_t index;

  (/* @casm form=far order=rtl */ ovl02_call_blit_colony_rectangle_thunk(0, 0xb3, 0x140, 21));
  column_x = 1;
  sprite_y = 0xb5;
  cargo_index = 0;
  /* @casm pad=nop */ goto next_check;
no_hundreds:
  (/* @casm order=rtl */ crt_format_word_into_buffer(remainder, stock_text, 10));
  text_x = (/* @casm form=shared-call anchor=here order=rtl */ ovl02_draw_colored_text_call((uint8_t far *)stock_text, /* @casm form=inc */ (text_x + 1), text_y, digit_color));
step:
  column_x += 19;
  /* @casm form=inc */ ++cargo_index;
next_check:
  /* @casm branch=near */ if (cargo_index >= 16) goto outlines;
  {
    /* @casm loc=ax */ int16_t sprite = cargo_index;
    /* @casm loc=si */ int16_t frame_off = sprite;
    /* @casm loc=cx */ int16_t half_width = sprite;
    /* @casm loc=dx */ int16_t sprite_x;
    frame_off <<= 1;
    frame_off += half_width;
    frame_off <<= 2;
    sprite += 23;
    sprite_x = column_x;
    half_width = *(int16_t far *)(ovl02_sprite_sheet_083e + frame_off + 0x152);
    half_width >>= 1;
    sprite_x -= half_width;
    sprite_x += 9;
    cargo_sprite_x = sprite_x;
    (/* @casm order=rtl form=lea stage=after-push */ ovl02_draw_sprite_clipped_call(sprite, &ovl02_word_2da8, sprite_x, sprite_y, ovl02_ds_083e_word, ovl02_ds_0840_word));
  }
  stock_text[0] = 0;
  index = cargo_index;
  index <<= 1;
  record = ovl02_selected_colony_offset;
  (/* @casm order=rtl */ crt_format_word_into_buffer(((struct Colony *)((uint8_t *)(uintptr_t)record + index))->stock[0], number_text, 10));
  crt_strcat(stock_text, number_text);
  text_y = 0xc2;
  {
    /* @casm loc=ax form=sub-zero */ int16_t zero = 0;
    value = (/* @casm order=rtl */ ovl02_calc_string_pixel_width(zero, (uint8_t far *)stock_text, ovl02_word_089e, ovl02_word_08a0));
  }
  /* @casm form=inc */ ++value;
  text_width = value;
  value >>= 1;
  value -= column_x;
  value = -value;
  value += 9;
  text_x = value;
  label_color = 15;
  record = ovl02_selected_colony_offset;
  value = ((struct Colony *)((uint8_t *)(uintptr_t)record + index))->stock[0];
  count = 100;
  record = value;
  hundreds = value / count;
  value = record;
  remainder = value % count;
  amount_color = 0x94;
  digit_color = 61;
  if (/* @casm form=or */ get_colony_flag_bit_cur(18) == 0) goto flags_done;
  if (/* @casm form=or */ get_player_flag_bit(cargo_index) != 0) {
    digit_color = 10;
  }
flags_done:
  if (cargo_index == 0) goto difficulty_done;
  value = get_difficulty_multiplier();
  index = cargo_index;
  index <<= 1;
  record = ovl02_selected_colony_offset;
  if (((struct Colony *)((uint8_t *)(uintptr_t)record + index))->stock[0] <= value) goto difficulty_done;
  amount_color = 12;
  digit_color = 4;
difficulty_done:
  /* @casm branch=near */ if (hundreds <= 0) goto no_hundreds;
  (/* @casm order=rtl */ crt_format_word_into_buffer(hundreds, stock_text, 10));
  text_x = (/* @casm order=rtl */ ovl02_draw_colored_text_call((uint8_t far *)stock_text, /* @casm form=inc */ (text_x + 1), text_y, amount_color));
  stock_text[0] = 0;
  (/* @casm order=rtl */ ovl02_format_number_call(remainder, 2, (uint8_t far *)stock_text));
  text_x = (/* @casm form=shared-call order=rtl */ ovl02_draw_colored_text_call((uint8_t far *)stock_text, text_x, text_y, digit_color));
  /* @casm branch=near pad=nop */ goto step;
outlines:
  cargo_index = 0;
next_outline:
  value = (uint8_t)ovl02_ds_033a_byte;
  if (value != cargo_index) goto outline_done;
  (/* @casm form=far order=rtl */ ovl02_call_draw_colony_rect_outline(value, 10));
  if (mouse_previous_buttons == 0) goto check_drag;
  if (ovl02_panel_mode == 5) {
    (/* @casm form=far order=rtl */ ovl02_call_draw_colony_rect_outline(cargo_index, 14));
  }
check_drag:
  if (ovl02_ds_032e_word != 4) goto outline_done;
  if (ovl02_ds_0334_word == 0) goto outline_done;
  if (ovl02_ds_0b9d_byte == 0) {
    (/* @casm form=far order=rtl */ ovl02_call_draw_colony_rect_outline(cargo_index, 14));
  }
outline_done:
  /* @casm form=inc */ ++cargo_index;
  if (cargo_index < 16) goto next_outline;
  (/* @casm order=rtl */ ovl02_draw_colored_text_call(find_nth_string_in_buf(ovl02_word_2f5e), 0x132, 0xb3, 15));
  if (restore != 0) {
    (/* @casm order=rtl */ ovl02_restore_clip(0, 0xb3, 0, 21, 0x140, 0xb3));
  }
  return;
}

/* --- Sprite-grid layout and panel refresh --- */

/* @casm-func addr=0x2B2C seg=0x0000 size=57 cc=far-caller save-regs=si label=ovl_02_thunk_1828 */
int16_t ovl02_routine_2b2c(int16_t scale, int16_t index, int16_t *out_width, int16_t *out_height, int16_t *out_area) {
  /* @casm frame=bp save=si */
  /* @casm loc=bx */ uint16_t record = index;
  /* @casm loc=ax */ int16_t value = record;
  /* @casm loc=si */ int16_t *width_out;
  record <<= 1;
  record += value;
  record <<= 2;
  record += ovl02_ds_083e_word;
  dos_set_es(ovl02_ds_0840_word);
  value = dos_es_load16(record + 62);
  width_out = out_width;
  *width_out = value;
  value = dos_es_load16(record + 64);
  *out_height = value;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  value *= scale;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  *out_area = value;
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2B66 seg=0x0000 size=214 cc=far-caller locals="int16_t panel_right, int16_t sprite_x, int16_t sprite_y, int16_t sprite_index, int16_t panel_height, int16_t layout_extra" label=ovl_02_thunk_14D4 */
void ovl02_draw_colony_sprite_grid(int16_t selected, int16_t count, int16_t first_sprite) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t panel_right;
  /* @casm init=uninit */ int16_t sprite_x;
  /* @casm init=uninit */ int16_t sprite_y;
  /* @casm init=uninit */ int16_t sprite_index;
  /* @casm init=uninit */ int16_t panel_height;
  /* @casm init=uninit */ int16_t layout_extra;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t right;
  /* @casm loc=cx init=uninit */ int16_t count_reg;
  /* @casm loc=dx init=uninit */ int16_t top;

  (/* @casm form=far order=rtl */ ovl02_call_measure_sprite_grid(count, first_sprite, &panel_right, &panel_height, &layout_extra));
  sprite_index = 0;
  goto test;
normal:
  {
    /* @casm loc=ax */ int16_t left;
    left = sprite_x;
    right = panel_right;
    right += left;
    /* @casm form=inc */ ++left;
    top = sprite_y;
    /* @casm form=inc */ ++top;
    (/* @casm stage=after-push order=rtl */ ovl02_draw_rect_outline_call(left, top, right, 63, value + panel_height,
      ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  (/* @casm form=shared-call order=rtl */ ovl02_draw_sprite_clipped_call(first_sprite + sprite_index, (/* @casm form=lea */ &ovl02_word_2da8), sprite_x, sprite_y, ovl02_ds_083e_word, ovl02_ds_0840_word));
  /* @casm form=inc */ ++sprite_index;
test:
  value = sprite_index;
  if (count <= value) goto done;
  sprite_x = 0x12f;
  count_reg = panel_height;
  /* @casm form=inc */ ++count_reg;
  /* @casm form=inc */ ++count_reg;
  value *= count_reg;
  value += 0x84;
  sprite_y = value;
  count_reg = sprite_index;
  if (selected != count_reg) goto normal;
  {
    /* @casm loc=ax */ int16_t left;
    top = sprite_y;
    right = panel_right;
    right += 0x12e;
    left = 0x12f;
    (/* @casm stage=after-push order=rtl */ ovl02_draw_rect_outline_call(left, top, right, 63, (/* @casm form=dec */ (value + panel_height - 1)),
      ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae));
  }
  (/* @casm form=shared-call order=rtl anchor=first */ ovl02_draw_sprite_clipped_call(first_sprite + sprite_index, (/* @casm form=lea */ &ovl02_word_2da8), 0x130, (/* @casm form=inc */ (sprite_y + 1)), ovl02_ds_083e_word, ovl02_ds_0840_word));
  /* @casm form=inc */ ++sprite_index;
  /* @casm pad=nop */ goto test;
done:
  return;
}
/* @casm-func addr=0x2C3C seg=0x0000 size=85 cc=far-caller locals="int16_t reserved_02" label=ovl_02_thunk_15DC */
void ovl02_draw_build_panel_image(int16_t restore_panel, int16_t alternate_selection) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t reserved_02;
  (/* @casm order=rtl */ ovl02_call_blit_colony_rectangle_thunk(0x12f, 0x84, 17, 45));
  if (ovl02_ds_0b98_word != 0) goto check_panel_restore;
  (/* @casm order=rtl */ ovl02_call_draw_colony_sprite_grid(/* @casm pad=nop */ ((alternate_selection != 0) ? ovl02_byte_0339 : ovl02_byte_0337), 3, 68));
check_panel_restore:
  if (restore_panel != 0) {
    {
      /* @casm loc=ax */ int16_t source_x = 0x12f;
      /* @casm loc=dx */ int16_t source_row = 0x84;
      /* @casm loc=bx */ int16_t destination_x = source_x;
      (/* @casm order=rtl stage=after-push */ load_and_draw_image(destination_x, source_x, source_row, 45, 17, 0x84));
    }
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2C92 seg=0x0000 size=124 cc=far-caller label=ovl_02_thunk_1648 */
void ovl02_initialize_colony_panel(int16_t restore_view) {
  /* @casm frame=bp save=none */
  init_colony_state_full();
  (ovl02_call_maintain_sorted_colony_nibbles());
  (ovl02_call_render_colony_tier());
  (/* @casm form=reset-sp */ ovl02_call_blit_colony_rectangle(0, 0, 320, 200));
  (/* @casm form=reset-sp */ ovl02_call_format_colony_status_text(0));
  (/* @casm form=reset-sp */ ovl02_call_draw_colony_work_tiles(0));
  (/* @casm form=reset-sp */ ovl02_call_populate_colony_display_list(0));
  (/* @casm form=reset-sp */ ovl02_call_render_colony_stock_display(0));
  (/* @casm form=reset-sp */ ovl02_call_draw_build_panel_image(0, 0));
  (/* @casm form=reset-sp */ ovl02_call_draw_colony_build_and_units(0));
  (/* @casm form=reset-sp */ ovl02_call_draw_colony_panel_image(0));
  (/* @casm form=reset-sp */ ovl02_call_draw_colony_tile_panel(0));
  if (restore_view != 0) {
    /* @casm loc=bx form=sub-zero */ int16_t left = 0;
    (/* @casm form=sub-zero */ ovl02_restore_clip(0, 0, left, 200, 320, 0));
  }
}
/* @casm-func addr=0x2D0E seg=0x0000 size=14 cc=far-caller no-prologue label=ovl_02_thunk_1684 */
int16_t ovl02_show_and_refresh_colony_panel(void) {
  /* @casm frame=none save=none */
  (ovl02_dispatch_show_colony_dialog());
  return (ovl02_dispatch_refresh_colony(1));
}
/* @casm-func addr=0x2D1C seg=0x0000 size=116 cc=far-caller no-prologue label=ovl_02_thunk_169C */
void ovl02_routine_2d1c(void) {
  /* @casm frame=none save=none */
  /* @casm loc=ax */ int16_t mode;
  ovl02_ds_0334_word = ((uint16_t)ovl02_ds_0334_word < 1);
  mode = ovl02_ds_032e_word;
  /* @casm pad=nop */ goto dispatch;
case_1:
  (/* @casm form=shared-call order=rtl */ ovl02_call_populate_colony_display_list(1));
  goto join;
join:
  /* @casm pad=nop */ goto check_option;
case_0:
  if (ovl02_ds_0b9f_byte != 0) goto check_option;
  (/* @casm form=shared-call order=rtl */ ovl02_call_draw_colony_work_tiles(1));
  /* @casm pad=nop */ goto join;
case_4:
  if (ovl02_ds_0b9d_byte != 0) goto check_option;
  (/* @casm form=shared-call order=rtl */ ovl02_call_render_colony_stock_display(1));
  /* @casm pad=nop */ goto join;
case_3:
  (/* @casm form=shared-call order=rtl */ ovl02_call_draw_colony_panel_image(1));
  goto join;
case_2:
  (/* @casm form=shared-call order=rtl */ ovl02_call_draw_colony_build_and_units(1));
  goto join;
dispatch:
  if (/* @casm form=or */ mode == 0) goto case_0;
  /* @casm form=dec */ --mode;
  if (/* @casm flags=reuse */ mode == 0) goto case_1;
  /* @casm form=dec */ --mode;
  if (/* @casm flags=reuse */ mode == 0) goto case_2;
  /* @casm form=dec */ --mode;
  if (/* @casm flags=reuse */ mode == 0) goto case_3;
  /* @casm form=dec */ --mode;
  if (/* @casm flags=reuse */ mode == 0) goto case_4;
check_option:
  if (ovl02_message_choice != 2) goto done;
  if ((((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->production_bonus_flags & 0x80) != 0) {
    (ovl02_call_refresh_colony_panel_image());
  }
done:
  return;
}
/* @casm-func addr=0x2D90 seg=0x0000 size=153 cc=far-caller no-prologue label=ovl_02_thunk_1738 */
void ovl02_refresh_colony_census_deadlines(void) {
  /* @casm frame=none save=none */
  ovl02_ds_0334_word = 1;
  run_census_and_plan();
  ovl02_call_populate_colony_display_list(1);
  ovl02_call_draw_colony_tile_panel(1);
  ovl02_call_draw_colony_work_tiles(1);
  ovl02_call_draw_colony_panel_image(1);
  ovl02_call_draw_colony_build_and_units(1);
  ovl02_call_render_colony_stock_display(1);
  ovl02_call_format_colony_status_text(1);
  if ((ovl02_ds_5382_byte & 0x80) != 0 && (ovl02_ds_5380_byte & 16) == 0 &&
      (overflow_table[0] != 0 || unit_prod_table[0] != 0)) {
    (/* @casm form=lea */ turn_overlay_dialog(ovl02_dialog_key_tutorial16));
    ovl02_ds_5380_byte |= 16;
  }
  {
    /* @casm wide=dx:ax */ uint32_t deadline = get_timer_count_indirect();
    deadline += 20;
    ovl02_timer_8d5a = deadline;
    deadline = get_timer_count_indirect();
    deadline += 8;
    ovl02_timer_8d5e = deadline;
  }
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2E2A seg=0x0000 size=104 cc=far-caller no-prologue label=ovl_02_thunk_178C */
void ovl02_poll_colony_census_deadline(void) {
  /* @casm frame=none save=none */
  ovl02_ds_0334_word = 1;
  run_census_and_plan();
  (ovl02_call_populate_colony_display_list(1));
  (ovl02_call_draw_colony_tile_panel(1));
  (ovl02_call_draw_colony_work_tiles(1));
  (ovl02_call_draw_build_panel_image(1, 0));
  (ovl02_call_draw_colony_panel_image(1));
  (ovl02_call_draw_colony_build_and_units(1));
  (ovl02_call_render_colony_stock_display(1));
  (ovl02_call_format_colony_status_text(1));
  /* @casm wide=dx:ax */ uint32_t t = get_timer_count_indirect();
  t += (uint32_t)20;
  ovl02_timer_8d5a = t;
  return;
}

/* --- Timed messages and worker assignment dialogs --- */

/* @casm-func addr=0x2E92 seg=0x0000 size=32 cc=far-caller label=ovl_02_thunk_17B0 */
int16_t ovl02_show_timed_text(int16_t repaint, int16_t duration, int16_t flags) {
  /* @casm frame=bp-r save=none */
  (/* @casm form=reset-sp */ init_timer_deadline_body(repaint, duration, flags));
  return render_text_dialog(1, 0, 0);
}
/* @casm-func addr=0x2EB2 seg=0x0000 size=19 cc=far-caller label=ovl_02_thunk_17D4 */
int16_t ovl02_append_indexed_message(int16_t message_index) {
  /* @casm frame=bp-r save=none */
  return (/* @casm order=rtl */ call_chain_0062_020E(ovl02_unit_type_text_ids[message_index]));
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2EC6 seg=0x0000 size=35 cc=far-caller label=ovl_02_thunk_181C */
int16_t ovl02_show_colony_message(int16_t message_index, int16_t duration, int16_t flags) {
  /* @casm frame=bp-r save=none */
  (/* @casm form=reset-sp */ display_and_wait(1));
  (/* @casm form=reset-sp */ ovl02_dispatch_append_indexed_message(message_index));
  return (ovl02_dispatch_show_timed_text(3, duration, flags));
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2EEA seg=0x0000 size=60 cc=far-caller label=ovl_02_thunk_1864 */
int16_t ovl02_show_colony_indexed_notice(int16_t message_index, int16_t unused_context, int16_t alternate_prefix) {
  /* @casm frame=bp-r save=none */
  (/* @casm form=reset-sp */ display_and_wait(1));
  if (alternate_prefix == 0) goto append_notice_prefix;
  (/* @casm form=shared-call-keep-sp order=rtl */ ovl02_dispatch_append_indexed_message(15));
  goto append_notice_text;
append_notice_prefix:
  (/* @casm form=shared-call-keep-sp order=rtl */ ovl02_dispatch_append_indexed_message(16));
append_notice_text:
  (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[message_index]));
  return (ovl02_dispatch_show_timed_text(1, 0, 0));
}
/* @casm-func addr=0x2F26 seg=0x0000 size=23 cc=far-caller label=ovl_02_thunk_151C */
int16_t ovl02_set_colony_message_context(int16_t context_a, int16_t context_b) {
  /* @casm frame=bp-r save=none */
  /* @casm loc=ax */ int16_t context_value;
  ovl02_message_context_pending = 1;
  context_value = context_a;
  ovl02_message_context_a = context_value;
  context_value = context_b;
  ovl02_message_context_b = context_value;
  return context_value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x2F3E seg=0x0000 size=1357 cc=far-caller save-regs=di,si locals="uint8_t message[80], int16_t dialog_choice, int16_t success, uint8_t __far *dialog, int16_t land_price, int16_t target_x, int16_t old_status, int16_t target_y, int16_t reason_code, int16_t assigned_slot, int16_t display_unit_type, int16_t target_tile, int16_t profession" label=ovl_02_thunk_154C */
int16_t ovl02_choose_colony_rank_action(int16_t colonist_slot, int16_t new_status) {
  /* @casm frame=enter save=di,si */
  uint8_t message[80];
  /* @casm init=uninit */ int16_t dialog_choice;
  /* @casm init=uninit */ int16_t success;
  /* @casm init=uninit */ uint8_t __far *dialog;
  /* @casm init=uninit */ int16_t land_price;
  /* @casm init=uninit */ int16_t target_x;
  /* @casm init=uninit */ int16_t old_status;
  /* @casm init=uninit */ int16_t target_y;
  /* @casm init=uninit */ int16_t reason_code;
  /* @casm init=uninit */ int16_t assigned_slot;
  /* @casm init=uninit */ int16_t display_unit_type;
  /* @casm init=uninit */ int16_t target_tile;
  /* @casm init=uninit */ int16_t profession;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=si init=uninit */ int16_t saved_offset;
  /* @casm wide=dx:ax init=uninit */ uint8_t __far *name;

  success = 1;
  old_status = get_colony_status_at_rank(colonist_slot);
  profession = get_player_field_40(colonist_slot);
  value = new_status;
  display_unit_type = value;
  if (value == 23) {
    display_unit_type = 21;
  }
  value = (ovl02_check_rank_action_call(colonist_slot, value));
  reason_code = value;
  /* @casm branch=near */ goto dispatch;
case_21:
  (/* @casm form=shared-call anchor=here order=rtl */ advance_turn_inner_18842(ovl02_str_0bba, 5));
  goto after_switch;
case_22:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0bc7, 5));
  /* @casm pad=nop */ goto after_switch;
case_2:
  { /* @casm loc=bx form=lea */ uint8_t *text = ovl02_str_0bd5; (/* @casm form=shared-call anchor=here */ ovl_23_thunk_03FE(text)); }
  goto after_switch;
case_1:
  { /* @casm loc=bx form=lea */ uint8_t *text = ovl02_str_0bdf; (/* @casm form=shared-call */ ovl_23_thunk_03FE(text)); }
  goto after_switch;
case_4:
  value = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), value));
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0be9, 5));
  goto after_switch;
case_3:
  value = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  crt_copy_far_string((uint8_t __far *)ovl02_purchase_item_name_9cd2, dos_make_far_ptr(dos_get_ds(), value));
  crt_strcpy(message, ovl02_str_0bee);
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm loc=bx form=sub-zero */ uint16_t nation = ((struct Colony *)(uintptr_t)record_offset)->nation;
    if (wagon_train_limit_by_nation[nation] >= 2) goto show_buffer;
  }
  if ((int16_t)year > 1575) {
    (/* @casm form=shared-call order=rtl */ crt_strcat(message, ovl02_str_0bf6));
  }
show_buffer:
  value = (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(message, 5));
test_result:
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (/* @casm flags=reuse */ value != 0) goto after_switch;
clear_result:
  reason_code = 0;
  /* @casm pad=nop */ goto after_switch;
case_5:
  value = get_player_field_40(colonist_slot);
  profession = value;
  if (value != 28) goto prof_name;
  name = (/* @casm form=shared-call order=rtl */ find_nth_string_in_buf(ovl02_cra_name_res_2dc0));
  /* @casm pad=nop */ goto have_name;
prof_name:
  name = (/* @casm form=shared-call order=rtl */ find_nth_string_in_buf(UnitTypeTable[value].base_name_resource_index));
have_name:
  crt_copy_far_string((uint8_t __far *)message, name);
  crt_strupr(message);
  crt_copy_far_string((uint8_t __far *)ovl02_purchase_item_name_9cd2, (uint8_t __far *)message);
  name = (/* @casm order=rtl */ find_nth_string_in_buf(UnitTypeTable[display_unit_type].base_name_resource_index));
  crt_copy_far_string((uint8_t __far *)message, name);
  crt_strupr(message);
  crt_copy_far_string((uint8_t __far *)ovl02_dialog_str_1_9d12, (uint8_t __far *)message);
  value = (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0bf8, 5));
  /* @casm pad=nop */ goto test_result;
case_6:
  name = (/* @casm order=rtl */ find_nth_string_in_buf(UnitTypeTable[display_unit_type].base_name_resource_index));
  crt_copy_far_string((uint8_t __far *)message, name);
  crt_strupr(message);
  crt_copy_far_string((uint8_t __far *)ovl02_purchase_item_name_9cd2, (uint8_t __far *)message);
  crt_strcpy(message, ovl02_str_0c01);
  if (reason_code == 14) {
    crt_strcpy(message, ovl02_str_0c09);
  }
  /* @casm branch=near */ if (reason_code != 15) goto show_buffer;
  (/* @casm form=shared-call order=rtl */ crt_strcpy(message, ovl02_str_0c11));
  goto show_buffer;
case_7:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c1a, 5));
  goto after_switch;
case_8:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c20, 5));
  goto after_switch;
case_9:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c29, 5));
  goto after_switch;
case_16:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c31, 5));
  goto after_switch;
case_17:
  record_offset = get_player_field_40(colonist_slot);
  profession = record_offset;
  record_offset <<= 3;
  (/* @casm order=rtl */ draw_related_18628(0, *(uint16_t *)((uint8_t *)ovl02_cra_prof_names_8ea2 + record_offset)));
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c3b, 5));
  /* @casm pad=nop */ goto after_switch;
case_18:
  record_offset = get_player_field_40(colonist_slot);
  profession = record_offset;
  record_offset <<= 3;
  (/* @casm order=rtl */ draw_related_18628(0, *(uint16_t *)((uint8_t *)ovl02_cra_prof_names_8ea2 + record_offset)));
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c47, 5));
  /* @casm pad=nop */ goto after_switch;
case_12:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c56, 5));
  goto after_switch;
case_11:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c5f, 5));
  goto after_switch;
case_10:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c68, 5));
  goto after_switch;
case_13:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c74, 0));
  goto after_switch;
case_20:
  (/* @casm form=shared-call order=rtl */ advance_turn_inner_18842(ovl02_str_0c7c, 1));
  goto after_switch;
dispatch:
  /* @casm switch=dense form=switch-head */
  switch (value) {
    case 1: goto case_1;
    case 2: goto case_2;
    case 3: goto case_3;
    case 4: goto case_4;
    case 5: goto case_5;
    case 6: goto case_6;
    case 7: goto case_7;
    case 8: goto case_8;
    case 9: goto case_9;
    case 10: goto case_10;
    case 11: goto case_11;
    case 12: goto case_12;
    case 13: goto case_13;
    case 14: goto case_6;
    case 15: goto case_6;
    case 16: goto case_16;
    case 17: goto case_17;
    case 18: goto case_18;
    case 20: goto case_20;
    case 21: goto case_21;
    case 22: goto case_22;
    default: goto after_switch;
  }
after_switch:
  /* @casm branch=near */ if (reason_code != 0) goto done;
  /* @casm branch=near */ if (ovl02_message_context_pending == 0) goto assign;
  saved_offset = ovl02_message_context_a;
  value = saved_offset;
  saved_offset <<= 2;
  saved_offset += value;
  record_offset = ovl02_message_context_b;
  value = tile_owner_grid_a[record_offset + saved_offset];
  target_tile = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto assign;
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm loc=cx form=sub-zero */ uint16_t nation = ((struct Colony *)(uintptr_t)record_offset)->nation;
    value = colony_flag_byte_get(value, nation);
  }
  /* @casm branch=near */ if (((uint8_t)value & 64) == 0) goto assign;
  draw_related_18628(0, get_type_value_b_cached(target_tile));
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm form=sub-zero */ value = ((struct Colony *)(uintptr_t)record_offset)->y;
    value += ovl02_message_context_b;
    /* @casm form=dec */ --value;
    /* @casm form=dec */ --value;
    target_y = value;
tile_display:
    {
    /* @casm loc=ax init=uninit */ int16_t tile_x;
    (/* @casm order=rtl */ ovl_11_thunk_0D84((target_x = (tile_x = (/* @casm form=dec */ ((/* @casm form=dec */ ((int16_t)(((struct Colony *)(uintptr_t)record_offset)->x) + ovl02_message_context_a - 1)) - 1)))), value, -1, -1));
    }
  }
  value = target_tile;
  value -= 4;
  colony_set_current(value);
  value = (/* @casm order=rtl */ assign_colonist_inner_18F68(ovl02_cra_village_8d4c, ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation, target_x, target_y));
  land_price = value;
  {
    /* @casm wide=dx:ax */ int32_t price = (int32_t)value;
    /* @casm loc=si */ uint16_t saved_lo = (uint16_t)price;
    /* @casm loc=di */ uint16_t saved_hi = (uint16_t)(price >> 16);
    (/* @casm stage=after-push */ report_tile_coordinate(1, price));
    value = current_colony_id;
    ovl02_ds_1f5c_word = value;
    {
      /* @casm loc=bx form=lea */ uint8_t *sec = ovl02_str_game_087c;
      /* @casm loc=ax form=lea */ uint8_t *key = ovl02_str_indianland_0c82;
      /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
      uint8_t __far *dlg = ovl02_cra_open_dialog(sec, key, zero);
      dialog = dlg;
      if (/* @casm form=or */ dlg != 0) goto have_dialog;
      /* @casm branch=near */ goto assign;
    }
have_dialog:
    record_offset = ovl02_selected_colony_offset;
    if ((int32_t)(((uint32_t)saved_hi << 16) | saved_lo) <= (int32_t)get_colony_treasury(((struct Colony *)(uintptr_t)record_offset)->nation)) goto run_dialog;
  }
  ovl02_cra_set_item_state(dialog, 2, 1);
run_dialog:
  dialog_choice = ovl02_cra_run_dialog(dialog);
  ovl02_cra_free_dialog(dialog);
  /* @casm branch=near */ if (dialog_choice == 1) goto done;
  if (dialog_choice == 2) {
    record_offset = ovl02_selected_colony_offset;
    (/* @casm order=rtl */ ovl02_cra_spend_treasury(((struct Colony *)(uintptr_t)record_offset)->nation, (int32_t)land_price));
    record_offset = current_colony_row_ptr;
    /* @casm form=inc */ ++*((uint8_t *)(uintptr_t)record_offset + 5);
    saved_offset = ovl02_message_context_a;
    value = saved_offset;
    saved_offset <<= 2;
    saved_offset += value;
    record_offset = ovl02_message_context_b;
    tile_owner_grid_a[record_offset + saved_offset] = -1;
    set_colony_tile_terrain(ovl02_message_context_a, record_offset, 1);
    ovl_23_thunk_119C__far_191F_019C(ovl02_data_0c8d, current_colony_id);
  }
assign:
  if (new_status < 9) goto assign_slot;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > colonist_slot) {
    value = clear_tile_for_cargo(colonist_slot);
  }
assign_slot:
  value = assign_colonist_to_slot(colonist_slot, new_status);
  assigned_slot = value;
  if (new_status == 24) goto check_prof;
  if (new_status != 16) goto tutorial;
check_prof:
  value = new_status;
  if (profession == value) {
    value = 0x8024;
    decode_sound_flags(value);
  }
tutorial:
  if ((ovl02_ds_5382_byte & 0x80) == 0) goto rank_word;
  if ((ovl02_ds_5387_byte & 4) != 0) goto rank_word;
  record_offset = ovl02_selected_colony_offset;
  if ((int8_t)(((struct Colony *)(uintptr_t)record_offset)->population) < 3) goto rank_word;
  value = get_colony_flag_bit_cur(0);
  if (/* @casm form=or */ value == 0) {
    value = ovl02_selected_colony_offset;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), value));
    advance_turn_inner_18842(ovl02_data_0c99, 1);
    ovl02_ds_5387_byte |= 4;
  }
rank_word:
  if (old_status >= 19) {
    value = assigned_slot;
    ovl02_ds_034e_word = value;
  } else {
    if (new_status >= 19) {
      ovl02_ds_034e_word = 0xffff;
    }
  }
  value = assigned_slot;
  production_query_colonist_slot = value;
  ovl02_ds_8d7e_word = value;
  record_offset = ovl02_selected_colony_offset;
  if (((struct Colony *)(uintptr_t)record_offset)->population != 0) goto clear_failed;
  ovl02_build_refresh = 0;
clear_failed:
  success = 0;
done:
  ovl02_message_context_pending = 0;
  value = success;
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x348C seg=0x0000 size=2841 cc=far-caller save-regs=si locals="int16_t reserved_02, int16_t page_index, int16_t old_occupation, int16_t choice_count, int16_t reserved_0a, int16_t availability, uint8_t choice_text[80], int16_t dialog_choice, int16_t page_count, uint32_t dialog_handle, uint8_t equipment_cost[16], int16_t equipment_refund[16], int16_t reserved_96, int16_t reserved_98, int16_t reserved_9a, int16_t reserved_9c, int16_t reserved_9e, int16_t reserved_a0, int16_t cargo_yields[19], int16_t show_current, int16_t tools_amount, int16_t new_occupation, int16_t special_occupation, int16_t field_cargo, int16_t choices_per_page, int16_t profession_type, int16_t font_hi, int16_t font_lo, int16_t field_yields[9], int16_t has_field_tile, int16_t worker_profession, int16_t choices_to_skip, int16_t restore_selection, int16_t field_x, int16_t alternate_profession, int16_t first_occupation, int16_t reserved_fa, int16_t reserved_fc, int16_t reserved_fe, int16_t reserved_100, int16_t reserved_102, int16_t reserved_104, int16_t production_yields[19], int16_t skip_field_yields, int16_t field_y, int16_t occupation_index, int16_t choices_remaining, int16_t choice_occupation, int16_t equipment_count, int16_t equipment_index, int16_t equipment_slots[3], int16_t equipment_kind, int16_t page_occupation, int16_t occupation_count, int16_t has_special_equipment, int16_t reserved_148" label=ovl_02_thunk_1750 */
void ovl02_handle_colony_worker_choices(int16_t restrict_to_nonfield_jobs) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t reserved_02;
  /* @casm init=uninit */ int16_t page_index;
  /* @casm init=uninit */ int16_t old_occupation;
  /* @casm init=uninit */ int16_t choice_count;
  /* @casm init=uninit */ int16_t reserved_0a;
  /* @casm init=uninit */ int16_t availability;
  /* @casm init=uninit */ uint8_t choice_text[80];
  /* @casm init=uninit */ int16_t dialog_choice;
  /* @casm init=uninit */ int16_t page_count;
  /* @casm init=uninit */ struct Ovl02WorkerChoiceDialog __far *dialog_handle;
  /* @casm init=uninit */ uint8_t equipment_cost[16];
  /* @casm init=uninit */ int16_t equipment_refund[16];
  /* @casm init=uninit */ int16_t reserved_96;
  /* @casm init=uninit */ int16_t reserved_98;
  /* @casm init=uninit */ int16_t reserved_9a;
  /* @casm init=uninit */ int16_t reserved_9c;
  /* @casm init=uninit */ int16_t reserved_9e;
  /* @casm init=uninit */ int16_t reserved_a0;
  /* @casm init=uninit */ int16_t cargo_yields[19];
  /* @casm init=uninit */ int16_t show_current;
  /* @casm init=uninit */ int16_t tools_amount;
  /* @casm init=uninit */ int16_t new_occupation;
  /* @casm init=uninit */ int16_t special_occupation;
  /* @casm init=uninit */ int16_t field_cargo;
  /* @casm init=uninit */ int16_t choices_per_page;
  /* @casm init=uninit */ int16_t profession_type;
  /* @casm init=uninit */ int16_t font_hi;
  /* @casm init=uninit */ int16_t font_lo;
  /* @casm init=uninit */ int16_t field_yields[9];
  /* @casm init=uninit */ int16_t has_field_tile;
  /* @casm init=uninit */ int16_t worker_profession;
  /* @casm init=uninit */ int16_t choices_to_skip;
  /* @casm init=uninit */ int16_t restore_selection;
  /* @casm init=uninit */ int16_t field_x;
  /* @casm init=uninit */ int16_t alternate_profession;
  /* @casm init=uninit */ int16_t first_occupation;
  /* @casm init=uninit */ int16_t reserved_fa;
  /* @casm init=uninit */ int16_t reserved_fc;
  /* @casm init=uninit */ int16_t reserved_fe;
  /* @casm init=uninit */ int16_t reserved_100;
  /* @casm init=uninit */ int16_t reserved_102;
  /* @casm init=uninit */ int16_t reserved_104;
  /* @casm init=uninit */ int16_t production_yields[19];
  /* @casm init=uninit */ int16_t skip_field_yields;
  /* @casm init=uninit */ int16_t field_y;
  /* @casm init=uninit */ int16_t occupation_index;
  /* @casm init=uninit */ int16_t choices_remaining;
  /* @casm init=uninit */ int16_t choice_occupation;
  /* @casm init=uninit */ int16_t equipment_count;
  /* @casm init=uninit */ int16_t equipment_index;
  /* @casm init=uninit */ int16_t equipment_slots[3];
  /* @casm init=uninit */ int16_t equipment_kind;
  /* @casm init=uninit */ int16_t page_occupation;
  /* @casm init=uninit */ int16_t occupation_count;
  /* @casm init=uninit */ int16_t has_special_equipment;
  /* @casm init=uninit */ int16_t reserved_148;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  /* @casm form=sub-zero */ value = 0;
  skip_field_yields = value;
  has_field_tile = value;
  restore_selection = value;
check_selected_population:
  record_offset = ovl02_selected_colony_offset;
  {
    /* @casm loc=al */ uint8_t pop = ((struct Colony *)(uintptr_t)record_offset)->population;
    /* @casm loc=cl form=wide-copy */ uint8_t pc = pop;
    value = (int8_t)pop;
    if (value > production_query_colonist_slot) goto check_current_choice;
    if ((int8_t)pc < 32) goto check_current_choice;
  }
  value = 1;
  restrict_to_nonfield_jobs = value;
  skip_field_yields = value;
check_current_choice:
  show_current = 1;
  value = unit_type_check_c(get_player_field_40(production_query_colonist_slot));
  if (/* @casm form=or */ value == 0) {
    show_current = value;
  }
  ovl02_ds_0334_word = 0;
  (ovl02_call_toggle_selection_highlight());
  if (restrict_to_nonfield_jobs == 0) goto all_occupations;
  first_occupation = 19;
  occupation_count = 6;
  /* @casm pad=nop */ goto read_old_occupation;
all_occupations:
  first_occupation = 0;
  occupation_count = 25;
read_old_occupation:
  value = get_colony_status_at_rank(production_query_colonist_slot);
  old_occupation = value;
  if (value != 18) goto no_worker_profession;
  value = 1;
  /* @casm pad=nop */ goto store_worker_profession;
no_worker_profession:
  value -= value;
store_worker_profession:
  worker_profession = value;
  crt_memset_and_labs((uint8_t *)equipment_refund, 0, 32);
  value = fill_production_slots(equipment_slots, old_occupation);
  equipment_count = value;
  occupation_index = 0;
  /* @casm pad=nop */ goto check_equipment_count;
collect_equipment_refund:
  saved_offset = occupation_index;
  if (equipment_slots[saved_offset] != 0) {
    saved_offset = occupation_index;
    saved_offset = equipment_slots[saved_offset];
    equipment_refund[saved_offset] += 50;
  }
next_equipment:
  /* @casm form=inc */ ++occupation_index;
check_equipment_count:
  value = equipment_count;
  if (occupation_index >= value) goto initialize_equipment_costs;
  saved_offset = occupation_index;
  if (equipment_slots[saved_offset] != 14) goto collect_equipment_refund;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value -= production_query_colonist_slot;
  value = -value;
  value = find_nth_alive_colony_owner(value);
  equipment_kind = value;
  record_offset = value * 0x1c;
  value = ovl02_unit_tools_3159[record_offset];
  equipment_refund[14] += value;
  goto next_equipment;
initialize_equipment_costs:
  occupation_index = 0;
  do {
    saved_offset = occupation_index;
    saved_offset <<= 1;
    value = *(int16_t *)((uint8_t *)equipment_refund + saved_offset);
    record_offset = ovl02_selected_colony_offset;
    *(int16_t *)((uint8_t *)(uintptr_t)record_offset + saved_offset + 0x9a) += value;
    /* @casm form=inc */ ++occupation_index;
  } while (occupation_index < 16);
  crt_memset_and_labs(equipment_cost, 0, 16);
  value = /* @casm order=rtl */ clamp_value(((tools_amount = value = ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->stock[14] / 20) * 20), 20, 100);
  equipment_cost[14] = (uint8_t)value;
  {
    /* @casm loc=al */ uint8_t fifty = 50;
    equipment_cost[8] = fifty;
    equipment_cost[15] = fifty;
  }
  if (restrict_to_nonfield_jobs == 0) goto count_occupation_choices;
  value = first_occupation;
  if (old_occupation < value) {
    /* @casm form=inc */ ++choice_count;
  }
count_occupation_choices:
  choice_count = 0;
  value = first_occupation;
  occupation_index = value;
  /* @casm pad=nop */ goto check_choice_range;
check_occupation_available:
  value = check_can_produce(occupation_index);
  if (/* @casm form=or */ value != 0) goto count_choice;
  value = old_occupation;
  if (occupation_index != value) goto next_choice;
count_choice:
  /* @casm form=inc */ ++choice_count;
next_choice:
  /* @casm form=inc */ ++occupation_index;
check_choice_range:
  value = occupation_count;
  value += first_occupation;
  if (value > occupation_index) goto check_occupation_available;
  has_special_equipment = 0;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value > production_query_colonist_slot) goto prepare_yield_preview;
  if (old_occupation == 21) goto check_special_worker;
  if (old_occupation != 23) goto prepare_yield_preview;
check_special_worker:
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value -= production_query_colonist_slot;
  value = -value;
  value = find_nth_alive_colony_owner(value);
  equipment_kind = value;
  record_offset = value * 0x1c;
  if (colony_owner_index[record_offset] == 9) goto set_special_equipment;
  if (colony_owner_index[record_offset] != 7) goto prepare_yield_preview;
set_special_equipment:
  has_special_equipment = 1;
prepare_yield_preview:
  ovl02_ds_035c_word = 1;
  special_occupation = (int16_t)0xffff;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  if (value <= production_query_colonist_slot) {
    value -= production_query_colonist_slot;
    value = -value;
    value = find_nth_alive_colony_owner(value);
    equipment_kind = value;
    value = count_units_in_linked_list(value);
    special_occupation = value;
  }
  /* @casm branch=near */ if (skip_field_yields != 0) goto restore_field_tile;
find_worker_field:
  value = (/* @casm order=rtl */ find_tile_by_cargo_type(production_query_colonist_slot, (int16_t)(uintptr_t)&field_x, (int16_t)(uintptr_t)&field_y));
  if (/* @casm form=or */ value == 0) goto initialize_production_preview;
  has_field_tile = 1;
  occupation_index = 0;
  do {
    value = assign_colonist_to_slot(production_query_colonist_slot, occupation_index);
    production_query_colonist_slot = value;
    value = (/* @casm order=rtl */ compute_field_production(field_x, field_y, &field_cargo, 0));
    saved_offset = occupation_index;
    field_yields[saved_offset] = value;
    /* @casm form=inc */ ++occupation_index;
  } while (occupation_index <= 8);
initialize_production_preview:
  occupation_index = 0;
  /* @casm branch=near */ goto check_preview_occupation;
preview_field_cargo:
  value = occupation_index;
  saved_offset = value;
  cargo_yields[saved_offset] = value;
reassign_preview_tile:
  value = reassign_colony_tiles(production_query_colonist_slot, occupation_index);
  if (/* @casm form=or */ value == 0) goto save_preview_yield;
  saved_offset = occupation_index;
  production_yields[saved_offset] = 0;
  /* @casm branch=near pad=nop */ goto next_preview_occupation;
save_preview_yield:
  value = worker_assignment_best_yield;
  saved_offset = occupation_index;
  production_yields[saved_offset] = value;
  /* @casm branch=near */ goto next_preview_occupation;
preview_indoor_yield:
  saved_offset = occupation_index;
  saved_offset <<= 1;
  value = (/* @casm order=rtl */ calc_cargo_production_score(production_query_colonist_slot, (int16_t)(uintptr_t)((uint8_t *)cargo_yields + saved_offset)));
  *(int16_t *)((uint8_t *)production_yields + saved_offset) = value;
  /* @casm branch=near */ if (occupation_index != 17) goto next_preview_occupation;
check_food_bonus:
  value = (/* @casm order=rtl */ get_nation_bit_flag(((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation, 15));
  if (/* @casm form=or */ value != 0) {
    value = *(int16_t *)((uint8_t *)production_yields + saved_offset);
    value >>= 1;
    *(int16_t *)((uint8_t *)production_yields + saved_offset) += value;
  }
  value = (/* @casm order=rtl */ get_nation_bit_flag(((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation, 17));
  if (/* @casm form=or */ value != 0) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    record_offset = value * 0x13c;
    value = ovl02_nation_tax_8809[record_offset];
    saved_offset = occupation_index;
    saved_offset <<= 1;
    value = (int16_t)((int32_t)value * *(int16_t *)((uint8_t *)production_yields + saved_offset + 0));
    count = 0x64;
    value = value / count;
    *(int16_t *)((uint8_t *)production_yields + saved_offset) += value;
  }
  value = get_colony_flag_bit_cur(20);
  if (/* @casm form=or */ value == 0) goto check_food_building_19;
  saved_offset = occupation_index;
  saved_offset <<= 1;
  *(int16_t *)((uint8_t *)production_yields + saved_offset) <<= (int16_t)1;
  /* @casm pad=nop */ goto next_preview_occupation;
check_food_building_19:
  value = get_colony_flag_bit_cur(19);
  if (/* @casm form=or */ value != 0) {
    saved_offset = occupation_index;
    saved_offset <<= 1;
    value = *(int16_t *)((uint8_t *)production_yields + saved_offset);
    value >>= 1;
    *(int16_t *)((uint8_t *)production_yields + saved_offset) += value;
  }
next_preview_occupation:
  /* @casm form=inc */ ++occupation_index;
check_preview_occupation:
  if (occupation_index >= 19) goto restore_field_tile;
  clear_tile_for_cargo(production_query_colonist_slot);
  value = assign_colonist_to_slot(production_query_colonist_slot, occupation_index);
  production_query_colonist_slot = value;
  /* @casm branch=near */ if (occupation_index >= 9) goto preview_indoor_yield;
check_field_occupation:
  /* @casm branch=near */ if (occupation_index < 8) goto preview_field_cargo;
clear_preview_cargo:
  saved_offset = occupation_index;
  cargo_yields[saved_offset] = 0;
  /* @casm branch=near pad=nop */ goto reassign_preview_tile;
restore_field_tile:
  if (has_field_tile != 0) {
    ovl02_wc_assign_tile(field_x, field_y, (uint8_t)production_query_colonist_slot);
  }
  if (old_occupation == 20) {
    value = equipment_refund[14];
    record_offset = ovl02_selected_colony_offset;
    ((struct Colony *)(uintptr_t)record_offset)->stock[14] -= value;
    equipment_refund[14] = 0;
  }
  value = assign_colonist_to_slot(production_query_colonist_slot, old_occupation);
  production_query_colonist_slot = value;
  page_index = 0;
  page_count = 1;
  choices_per_page = 25;
  value = ovl02_ds_089e_word;
  other_value = ovl02_ds_08a0_word;
  font_lo = value;
  font_hi = other_value;
  if (choice_count <= 13) goto create_choice_dialog;
  if (choice_count > 16) {
    page_count = 2;
    choices_per_page = 16;
  }
create_choice_dialog:
  {
    struct Ovl02WorkerChoiceDialog __far *dlg = ovl02_wc_create_dialog(0x800, font_lo, font_hi);
    dialog_handle = dlg;
    if (/* @casm form=or */ dlg != 0) goto initialize_choice_dialog;
  }
  /* @casm branch=near */ goto release_dialog;
initialize_choice_dialog:
  {
    /* @casm loc=bx */ uint16_t off = (uint16_t)(far_uintptr_t)dialog_handle;
    dos_set_es((uint16_t)((far_uintptr_t)dialog_handle >> 16));
    dos_es_store8((uint16_t)(off + 10), dos_es_load8((uint16_t)(off + 10)) | 1);
    dos_es_store16((uint16_t)(off + 34), 8);
    (/* @casm order=rtl */ ovl02_wc_set_width_es(off, dos_get_es(), 0xbe));
  }
  choice_text[0] = 0;
  ovl02_append_formatted_unit_type(choice_text, ovl02_word_93ae);
  value = get_player_field_40(production_query_colonist_slot);
  profession_type = value;
  ovl_dispatch_50(choice_text);
  if (profession_type == 28) {
    profession_type = 19;
  }
  record_offset = profession_type;
  record_offset <<= 3;
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(choice_text, *(int16_t *)(ovl02_profession_fmt_8ea4 + record_offset)));
  value = get_colony_status_at_rank(production_query_colonist_slot);
  alternate_profession = value;
  if (value == profession_type) goto finish_choice_title;
  if (value != 19) {
    {
      /* @casm loc=cx */ uint8_t *text = choice_text;
      ovl_dispatch_5E(text);
    }
    record_offset = alternate_profession;
    record_offset <<= 3;
    (/* @casm order=rtl */ ovl02_append_formatted_unit_type(choice_text, *(int16_t *)(ovl02_profession_name_8ea2 + record_offset)));
    ovl_dispatch_60(choice_text);
  }
finish_choice_title:
  ovl_dispatch_55(choice_text);
  ovl02_wc_set_title(dialog_handle, (uint8_t __far *)choice_text);
  value = page_index;
  value = value * choices_per_page;
  choices_to_skip = value;
  value = first_occupation;
  page_occupation = value;
  goto check_skip_count;
skip_unavailable_choice:
  value = old_occupation;
  if (page_occupation == value) goto advance_skip_choice;
  /* @casm form=inc */ ++page_occupation;
check_skip_choice:
  value = check_can_produce(page_occupation);
  if (/* @casm form=or */ value == 0) goto skip_unavailable_choice;
advance_skip_choice:
  /* @casm form=inc */ ++page_occupation;
  /* @casm form=dec */ --choices_to_skip;
check_skip_count:
  if (choices_to_skip > 0) goto check_skip_choice;
  goto check_page_choice;
seek_available_choice:
  value = old_occupation;
  if (page_occupation == value) goto begin_page_choices;
  /* @casm form=inc */ ++page_occupation;
check_page_choice:
  value = check_can_produce(page_occupation);
  if (/* @casm form=or */ value == 0) goto seek_available_choice;
begin_page_choices:
  value = page_occupation;
  occupation_index = value;
  value = choices_per_page;
  choices_remaining = value;
  if (page_count <= 1) goto add_current_choice;
  if (page_index > 0) {
    (/* @casm order=rtl */ ovl02_wc_add_item(dialog_handle, find_nth_string_in_buf(ovl02_word_93aa), 98));
  }
add_current_choice:
  if (show_current == 0) goto select_current_occupation;
  if (page_index != 0) goto select_current_occupation;
  if (restrict_to_nonfield_jobs == 0) {
    (/* @casm order=rtl */ ovl02_wc_add_item(dialog_handle, find_nth_string_in_buf(ovl02_word_2e12), 97));
  }
select_current_occupation:
  if (restrict_to_nonfield_jobs == 0) goto check_choice_availability;
  if (page_index != 0) goto check_choice_availability;
  value = first_occupation;
  if (old_occupation >= value) goto check_choice_availability;
  choice_text[0] = 0;
  record_offset = old_occupation;
  record_offset <<= 3;
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(choice_text, *(int16_t *)(ovl02_profession_name_8ea2 + record_offset)));
  value = old_occupation;
  /* @casm form=inc */ ++value;
  saved_offset = value;
  {
    /* @casm loc=cx */ uint8_t *text = choice_text;
    (/* @casm order=rtl stage=after-push */ ovl02_wc_add_item(dialog_handle, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)text), value));
  }
  value = old_occupation;
  if (choice_occupation == value) {
    ovl02_wc_mark_item(dialog_handle, saved_offset, 1);
  }
  value = old_occupation;
  /* @casm form=inc */ ++value;
  ovl02_wc_select_item(dialog_handle, value);
check_choice_availability:
  value = check_can_produce(occupation_index);
  availability = value;
  value = old_occupation;
  if (occupation_index == value) {
    availability = (int16_t)0xfffe;
  }
  /* @casm branch=near */ if (availability == 0) goto next_dialog_occupation;
format_choice_text:
  choice_text[0] = 0;
  record_offset = occupation_index;
  record_offset <<= 3;
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(choice_text, *(int16_t *)(ovl02_profession_name_8ea2 + record_offset)));
  crt_strcat(choice_text, ovl02_str_pipe_0ca3);
  /* @casm branch=near */ if (occupation_index >= 19) goto list_equipment_requirements;
append_yield_text:
  if (occupation_index == 18) goto list_equipment_requirements;
  crt_strcat(choice_text, ovl02_str_plus_0ca8);
  if (has_field_tile == 0) goto append_indoor_yield;
  if (occupation_index <= 8) {
    saved_offset = occupation_index;
    (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)choice_text, field_yields[saved_offset]));
    crt_strcat(choice_text, ovl02_str_slash_0cac);
  }
append_indoor_yield:
  saved_offset = occupation_index;
  saved_offset <<= 1;
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)choice_text, *(int16_t *)((uint8_t *)production_yields + saved_offset)));
  ovl_dispatch_50(choice_text);
  record_offset = *(int16_t *)((uint8_t *)cargo_yields + saved_offset);
  (/* @casm order=rtl */ ovl02_append_formatted_unit_type(choice_text, ovl02_notice_text_ids[record_offset]));
list_equipment_requirements:
  value = fill_production_slots(equipment_slots, occupation_index);
  equipment_count = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto add_choice_item;
check_equipment_change:
  value = old_occupation;
  /* @casm branch=near */ if (occupation_index == value) goto add_choice_item;
initialize_equipment_list:
  equipment_index = 0;
  /* @casm pad=nop */ goto check_equipment_list;
append_equipment_requirement:
  ovl_dispatch_50(choice_text);
  ovl_dispatch_5E(choice_text);
  saved_offset = equipment_index;
  saved_offset = equipment_slots[saved_offset];
  /* @casm form=sub-zero */ value = equipment_cost[saved_offset];
  tools_amount = value;
  (/* @casm order=rtl */ append_int_to_buf((uint8_t far *)choice_text, value));
  ovl_dispatch_50(choice_text);
  saved_offset <<= 1;
  (/* @casm order=rtl */ crt_far_strcat((uint8_t far *)choice_text, find_nth_string_in_buf(*(int16_t *)((uint8_t *)ovl02_notice_text_ids + saved_offset))));
  ovl_dispatch_60(choice_text);
  /* @casm form=inc */ ++equipment_index;
check_equipment_list:
  value = equipment_count;
  if (equipment_index < value) goto append_equipment_requirement;
add_choice_item:
  value = occupation_index;
  /* @casm form=inc */ ++value;
  saved_offset = value;
  {
    /* @casm loc=cx */ uint8_t *text = choice_text;
    (/* @casm order=rtl stage=after-push */ ovl02_wc_add_item(dialog_handle, (uint8_t __far *)dos_make_far_ptr(dos_get_ss(), (uint16_t)(uintptr_t)text), value));
  }
  value = get_player_field_40(production_query_colonist_slot);
  choice_occupation = value;
  /* @casm branch=short */ if (availability == -1) goto disable_choice_item;
  /* @casm branch=near */ goto check_matching_choice;
disable_choice_item:
  (/* @casm form=shared-call-keep-sp order=rtl */ ovl02_wc_disable_item(dialog_handle, saved_offset, 1));
mark_current_occupation:
  value = old_occupation;
  if (occupation_index == value) {
    value = occupation_index;
    /* @casm form=inc */ ++value;
    ovl02_wc_select_item(dialog_handle, value);
  }
  /* @casm form=dec */ --choices_remaining;
next_dialog_occupation:
  /* @casm form=inc */ ++occupation_index;
  if (choices_remaining <= 0) goto add_next_page;
  /* @casm branch=near */ if (occupation_index < 25) goto check_choice_availability;
add_next_page:
  if (page_count <= 1) goto run_choice_dialog;
  if (page_index == 0) {
    (/* @casm order=rtl */ ovl02_wc_add_item(dialog_handle, find_nth_string_in_buf(ovl02_word_93aa), 98));
  }
run_choice_dialog:
  ovl02_ds_1f66_word = 1;
  dialog_choice = ovl02_wc_run_dialog(dialog_handle);
  ovl02_wc_free_dialog(dialog_handle);
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog_handle = (struct Ovl02WorkerChoiceDialog __far *)dos_make_far_ptr(z, z)));
  }
  if (dialog_choice == 98) {
    value = 1;
    value -= page_index;
    page_index = value;
  }
  if (ovl02_ds_1f68_word == 0) goto check_next_page;
  if (dialog_choice == 97) {
    dialog_choice = 98;
  }
check_next_page:
  /* @casm branch=near */ if (dialog_choice == 98) goto create_choice_dialog;
check_dialog_preview:
  if (ovl02_ds_1f68_word == 0) goto restore_actual_equipment;
  ovl02_ds_1f68_word = 0;
  if (dialog_choice <= 0) goto restore_actual_equipment;
  occupation_index = 0;
  do {
    saved_offset = occupation_index;
    saved_offset <<= 1;
    value = *(int16_t *)((uint8_t *)equipment_refund + saved_offset);
    record_offset = ovl02_selected_colony_offset;
    *(int16_t *)((uint8_t *)(uintptr_t)record_offset + saved_offset + 0x9a) -= value;
    /* @casm form=inc */ ++occupation_index;
  } while (occupation_index < 16);
  value = dialog_choice;
  /* @casm form=dec */ --value;
  ovl02_wc_set_profession(value);
  (ovl02_call_show_and_refresh_colony_panel());
  /* @casm branch=near */ goto check_selected_population;
check_matching_choice:
  if (occupation_index == value) goto emphasize_choice;
  /* @casm branch=near */ if (occupation_index != 23) goto mark_current_occupation;
check_alternate_choice:
  /* @casm branch=near */ if (value != 21) goto mark_current_occupation;
emphasize_choice:
  value = occupation_index;
  /* @casm form=inc */ ++value;
  (/* @casm form=shared-call-keep-sp order=rtl */ ovl02_wc_mark_item(dialog_handle, value, 1));
  /* @casm branch=near */ goto mark_current_occupation;
restore_actual_equipment:
  occupation_index = 0;
  do {
    saved_offset = occupation_index;
    saved_offset <<= 1;
    value = *(int16_t *)((uint8_t *)equipment_refund + saved_offset);
    record_offset = ovl02_selected_colony_offset;
    *(int16_t *)((uint8_t *)(uintptr_t)record_offset + saved_offset + 0x9a) -= value;
    /* @casm form=inc */ ++occupation_index;
  } while (occupation_index < 16);
  ovl02_ds_035c_word = 0;
  if (dialog_choice != 97) goto apply_dialog_choice;
  record_offset = choice_occupation;
  record_offset <<= 3;
  (/* @casm order=rtl */ report_tile_owner_value(0, *(int16_t *)(ovl02_profession_fmt_8ea4 + record_offset)));
  value = advance_turn_inner_18842(ovl02_str_lobotomize_0cae, 5);
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) {
    set_player_field_40(production_query_colonist_slot, 28);
  }
  value = old_occupation;
  new_occupation = value;
  /* @casm pad=nop */ goto check_special_equipment_update;
apply_dialog_choice:
  if (dialog_choice <= 0) goto cancel_dialog_choice;
  value = dialog_choice;
  /* @casm form=dec */ --value;
  new_occupation = value;
  value = (ovl02_call_choose_colony_rank_action(production_query_colonist_slot, value));
  if (/* @casm form=or */ value != 0) goto check_special_equipment_update;
  if (old_occupation < 9) goto check_special_equipment_update;
  if (new_occupation >= 9) goto check_special_equipment_update;
  reassign_colony_tiles(production_query_colonist_slot, new_occupation);
  /* @casm pad=nop */ goto check_special_equipment_update;
cancel_dialog_choice:
  value = old_occupation;
  new_occupation = value;
  value = assign_colonist_to_slot(production_query_colonist_slot, value);
  production_query_colonist_slot = value;
check_special_equipment_update:
  if (has_special_equipment == 0) goto refresh_worker_display;
  if (new_occupation == 21) goto update_special_worker;
  if (new_occupation != 23) goto refresh_worker_display;
update_special_worker:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value -= production_query_colonist_slot;
  value = -value;
  value = find_nth_alive_colony_owner(value);
  equipment_kind = value;
  if (new_occupation == 21) {
    record_offset = value * 0x1c;
    colony_owner_index[record_offset] = 9;
  } else {
    record_offset = value * 0x1c;
    colony_owner_index[record_offset] = 7;
  }
refresh_worker_display:
  (ovl02_call_refresh_colony_census_deadlines());
  if (restore_selection == 0) goto check_new_occupation;
  value = production_query_colonist_slot;
  ovl02_ds_034e_word = value;
  /* @casm pad=nop */ goto release_dialog;
check_new_occupation:
  if (new_occupation >= 19) {
    ovl02_ds_034e_word = (int16_t)0xffff;
  }
release_dialog:
  ovl02_ds_035c_word = 0;
  if (/* @casm form=or */ dialog_handle != 0) {
    ovl02_wc_free_dialog(dialog_handle);
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* --- Hit testing, worker selection, and tile assignment --- */

/* @casm-func addr=0x3FA6 seg=0x0000 size=249 cc=far-caller no-prologue save-regs=si label=ovl_02_thunk_1600 */
void ovl02_assign_worker_to_colony_tile(void) {
  /* @casm frame=none save=si */
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record;
  /* @casm loc=si init=uninit */ int16_t index;
  index = ovl02_ds_0330_word;
  value = index;
  index <<= 2;
  index += value;
  record = ovl02_ds_0332_word;
  /* @casm branch=near */ if (ovl02_tile_grid_8df0[record + index] != 0) goto refresh;
  /* @casm branch=near */ if ((uint8_t)(/* @casm form=inc */ (uint8_t)get_colony_field_70(value, record) + 1) != 0) goto occupied;
  (ovl02_call_set_colony_message_context(ovl02_ds_0330_word, ovl02_ds_0332_word));
  value = get_colony_status_at_rank(production_query_colonist_slot);
  if (value >= 9) goto near_coast;
  if (/* @casm form=or */ value == 0) goto near_coast;
  if (value != 8) goto use_status;
near_coast:
  record = ovl02_selected_colony_offset;
  {
    /* @casm loc=ax */ int16_t tile_x;
    /* @casm loc=ax */ int16_t tile_y;
    value = (/* @casm order=rtl */ check_tile_is_ocean((/* @casm form=dec */ ((tile_x = (uint8_t)((struct Colony *)(uintptr_t)record)->x) + ovl02_ds_0330_word - 2)), (/* @casm form=dec */ ((tile_y = (uint8_t)((struct Colony *)(uintptr_t)record)->y) + ovl02_ds_0332_word - 2))));
  }
  if (/* @casm form=or */ value == 0) goto land_mode;
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, 8));
  /* @casm pad=nop */ goto placed;
land_mode:
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, 0));
  goto placed;
use_status:
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, value));
placed:
  value = -(int16_t)((uint16_t)value < 1);
  value = -value;
  if (/* @casm form=or */ value == 0) goto refresh;
  clear_tile_for_cargo(production_query_colonist_slot);
  (/* @casm order=rtl */ ovl02_assign_colonist_call(ovl02_ds_0330_word, ovl02_ds_0332_word, ovl02_ds_8d7c_byte));
  /* @casm pad=nop */ goto refresh;
occupied:
  if ((uint8_t)get_colony_field_70(ovl02_ds_0330_word, ovl02_ds_0332_word) != ovl02_ds_8d7c_byte) {
    production_query_colonist_slot = (int8_t)get_colony_field_70(ovl02_ds_0330_word, ovl02_ds_0332_word);
  } else {
    (ovl02_call_handle_colony_worker_choices(0));
  }
refresh:
  (ovl02_call_refresh_colony_census_deadlines());
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x40A0 seg=0x0000 size=287 cc=far-caller locals="int16_t hit_region" label=ovl_02_thunk_16CC */
int16_t ovl02_hit_test_colony_build_panel(void) {
  /* @casm frame=enter save=none */
  int16_t hit_region;
  hit_region = 20;
  if (/* @casm form=or */ check_rect_contains_07E8(200, 8, 120, 120) == 0) goto rect_1;
  hit_region = 1;
  return hit_region;
rect_1:
  if (/* @casm form=or */ check_rect_contains_07E8(305, 179, 15, 21) == 0) goto rect_2;
  hit_region = 9;
  return hit_region;
rect_2:
  if (/* @casm form=or */ check_rect_contains_07E8(0, 130, 120, 48) == 0) goto rect_3;
  hit_region = 0;
  /* @casm pad=nop */ return hit_region;
rect_3:
  if (/* @casm form=or */ check_rect_contains_07E8(0, 8, 199, 120) == 0) goto rect_4;
  hit_region = 2;
  /* @casm pad=nop */ return hit_region;
rect_4:
  if (/* @casm form=or */ check_rect_contains_07E8(303, 132, 17, 45) == 0) goto rect_5;
  hit_region = 3;
  return hit_region;
rect_5:
  if (/* @casm form=or */ check_rect_contains_07E8(0, 179, 305, 21) == 0) goto rect_6;
  hit_region = 5;
  /* @casm pad=nop */ goto done;
rect_6:
  if (/* @casm form=or */ check_rect_contains_07E8(211, 130, 91, 48) == 0) goto rect_7;
  hit_region = 4;
  /* @casm pad=nop */ goto done;
rect_7:
  if (/* @casm form=or */ check_rect_contains_07E8(121, 130, 84, 48) != 0) {
    hit_region = 8;
  } else {
    if (/* @casm form=or */ check_rect_contains_07E8(0, 0, 320, 7) != 0) {
      hit_region = 10;
    }
  }
done:
  return hit_region;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x41C0 seg=0x0000 size=196 cc=far-caller save-regs=si locals="int16_t selected_worker, int16_t deficit, int16_t worker_row_right, int16_t worker_sprite, int16_t worker_count, int16_t worker_food, int16_t worker_slot, int16_t finished" label=ovl_02_thunk_17E0 */
int16_t ovl02_consume_colony_worker_food(void) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t selected_worker;
  /* @casm init=uninit */ int16_t deficit;
  /* @casm init=uninit */ int16_t worker_row_right;
  /* @casm init=uninit */ int16_t worker_sprite;
  /* @casm init=uninit */ int16_t worker_count;
  /* @casm init=uninit */ int16_t worker_food;
  /* @casm init=uninit */ int16_t worker_slot;
  /* @casm init=uninit */ int16_t finished;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value += census_alive_count;
  worker_count = value;
  /* @casm form=dec */ --value;
  selected_worker = value;
  worker_row_right = 2;
  /* @casm form=sub-zero */ value = 0;
  finished = value;
  deficit = value;
  worker_slot = value;
  goto check_slot;
drain_deficit:
  if (deficit <= 0) goto apply_amount;
  /* @casm form=dec */ --worker_food;
  /* @casm form=dec */ --deficit;
check_amount:
  if (worker_food > 1) goto drain_deficit;
apply_amount:
  value = worker_food;
  worker_row_right += value;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value -= worker_slot;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) {
    worker_row_right += 4;
  }
  value = mouse_x;
  if (worker_row_right > value) {
    value = worker_slot;
    selected_worker = value;
    finished = 1;
  }
  /* @casm form=inc */ ++worker_slot;
check_slot:
  if (finished != 0) goto done;
  value = worker_count;
  if (worker_slot >= value) goto done;
  worker_sprite = consume_food_for_unit(worker_slot);
  value = (int8_t)(ovl02_ds_a890_byte);
  saved_offset = worker_sprite;
  count = saved_offset;
  saved_offset <<= 1;
  saved_offset += count;
  saved_offset <<= 2;
  record_offset = ovl02_ds_083e_word; dos_set_es(ovl02_ds_0840_word); value += (int16_t)dos_es_load16((uint16_t)(record_offset + saved_offset + 62));
  worker_food = value;
  if (value < 1) {
    /* @casm form=dec */ --value;
    value = -value;
    deficit += value;
  }
  value = worker_food;
  if (value < 1) {
    value = 1;
  }
  worker_food = value;
  /* @casm branch=near pad=nop */ goto check_amount;
done:
  value = selected_worker;
  return value;
}
/* @casm-func addr=0x4284 seg=0x0000 size=57 cc=far-caller label=ovl_02_thunk_1540 */
int16_t ovl02_draw_worker_shadow(int16_t worker_slot) {
  /* @casm frame=bp save=none */
  /* @casm loc=ax init=uninit */ int16_t value;
  (/* @casm order=rtl */ render_sprite_with_shadow(consume_food_for_unit(worker_slot), 1, ovl02_ds_083e_word, ovl02_ds_0840_word));
  ovl02_ds_0344_word = 1;
  ovl02_panel_mode = 6;
  value = worker_slot;
  production_query_colonist_slot = value;
  ovl02_ds_8d7e_word = value;
  value = (ovl02_call_refresh_colony_census_deadlines());
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x42BE seg=0x0000 size=51 cc=far-caller locals="int16_t reserved_02" label=ovl_02_thunk_15A0 */
void ovl02_draw_colony_sprite_shadow(int16_t cargo_kind, int16_t quantity) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t reserved_02;
  (/* @casm order=rtl */ render_sprite_with_shadow((/* @casm pad=nop */ (quantity >= 0x64) ? 23 : 39) + cargo_kind, /* @casm form=sub-zero */ 0, ovl02_ds_083e_word, ovl02_ds_0840_word));
  ovl02_ds_0344_word = 1;
  ovl02_panel_mode = 7;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x42F2 seg=0x0000 size=30 cc=far-caller no-prologue label=ovl_02_thunk_15F4 */
void ovl02_clear_colony_cursor(void) {
  /* @casm frame=none save=none */
  if (ovl02_ds_0344_word != 0) {
    render_cursor_to_buffer(1, ovl02_word_083a, ovl02_word_083c);
    ovl02_ds_0344_word = 0;
  }
  return;
}
/* @casm-func addr=0x4310 seg=0x0000 size=275 cc=far-caller locals="int16_t tile_x, int16_t tile_y, int16_t occupation, int16_t tile_found" label=ovl_02_thunk_163C */
void ovl02_find_colony_cargo_tile(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t tile_x;
  /* @casm init=uninit */ int16_t tile_y;
  /* @casm init=uninit */ int16_t occupation;
  /* @casm init=uninit */ int16_t tile_found;
  /* @casm loc=ax init=uninit */ int16_t value;

  value = ovl02_call_consume_colony_worker_food();
  tile_found = value;
  if (ovl02_panel_mode != 6) goto check_current_target;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (ovl02_ds_8d56_word == 0) goto done;
  (/* @casm form=keep-sp */ ovl02_call_handle_colony_worker_choices(0));
  /* @casm pad=nop */ return;
check_current_target:
  if (/* @casm form=dir-rm */ ovl02_ds_8d7e_word != value) goto set_tile_target;
  if (ovl02_ds_032e_word == 1) goto check_dragging;
set_tile_target:
  ovl02_ds_032e_word = 1;
  ovl02_ds_8d7e_word = value;
  {
    /* @casm loc=cx init=uninit */ int16_t p4;
    /* @casm loc=dx init=uninit */ int16_t p2;
    value = /* @casm order=rtl */ find_tile_by_cargo_type(value, (p2 = (int16_t)(uintptr_t)&tile_x), (p4 = (int16_t)(uintptr_t)&tile_y));
  }
  if (/* @casm form=or */ value != 0) {
    value = tile_x;
    ovl02_ds_0330_word = value;
    value = tile_y;
    ovl02_ds_0332_word = value;
  }
  (ovl02_call_refresh_colony_census_deadlines());
  if (mouse_new_press == 0) {
    ovl02_ds_8d58_word = 0;
  }
check_dragging:
  if (mouse_previous_buttons == 0) goto check_click;
  if (mouse_button_selector != 0) goto check_click;
  if (ovl02_ds_8d58_word == 0) goto check_click;
  {
    /* @casm wide=dx:ax */ int32_t t = (int32_t)get_timer_count_indirect();
    if (t < ovl02_timer_8d5e) goto check_click;
  }
  (ovl02_call_draw_worker_shadow(ovl02_ds_8d7e_word));
check_click:
  if (mouse_click_event == 0) goto done;
  value = ovl02_call_hit_test_colony_build_panel();
  if (/* @casm form=or */ value != 0) goto done;
  value = production_query_colonist_slot;
  if (/* @casm form=dir-rm */ ovl02_ds_8d7e_word == value) goto open_worker_choices;
  value = ovl02_ds_8d7e_word;
  production_query_colonist_slot = value;
  /* @casm pad=nop */ goto refresh_after_choice;
open_worker_choices:
  if (mouse_button_selector == 0) {
    (ovl02_call_handle_colony_worker_choices(0));
  }
refresh_after_choice:
  (ovl02_call_refresh_colony_census_deadlines());
  if (mouse_button_selector == 0) goto done;
  value = get_player_field_40(production_query_colonist_slot);
  occupation = value;
  if (value == 28) {
    occupation = 19;
  }
  ovl_22_thunk_18DE__far_191F_08DE(occupation);
  (ovl02_call_show_and_refresh_colony_panel());
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
#ifdef NATIVE39_BUILD
extern void (*g_ovl23_hover_tip_cb)(int16_t choice_id);
static int16_t ovl02_last_auto_tip = -1;

static void ovl02_draw_auto_menu_tip(int16_t choice_id) {
  static const char *const k_tips[10] = {
    "Hover any option for details. Click to toggle, then OK.",
    "Auto-Build: queues next logical building when finished.",
    "Auto-Assign: places specialists & balances food/output.",
    "Spoilage Guard: shifts surplus workers before overflow.",
    "Factory Reserve: keeps raw stock for active factories.",
    "Raw Feeder: sends sugar, tobacco, cotton, furs to Hub.",
    "Factory Hub: turns raw goods into rum/cigars/cloth/coats.",
    "Export Port: collects finished goods & ships to Europe.",
    "Optimize Now: immediately assigns idle specialists here.",
    "Apply All: copies the 4 automation toggles to all colonies."
  };
  const char *msg;
  uint8_t buf[68];
  int16_t i = 0;
  if (choice_id < 0 || choice_id > 9) choice_id = 0;
  if (choice_id == ovl02_last_auto_tip) return;
  ovl02_last_auto_tip = choice_id;
  msg = k_tips[choice_id];
  while (msg[i] && i < 66) { buf[i] = (uint8_t)msg[i]; ++i; }
  buf[i] = 0;
  ovl02_fill_rect_call(0, 190, 320, 14, 1, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_fill_rect_call(0, 191, 320, 0, 9, ovl02_word_2da8, ovl02_word_2daa, ovl02_word_2dac, ovl02_word_2dae);
  ovl02_set_font_colors(-1, 14, 14, 14);
  ovl02_render_font_string(4, 192, &ovl02_word_2da8, 0, (uint8_t far *)buf, ovl02_word_089e, ovl02_word_08a0);
  load_and_draw_image(0, 0, 190, 10, 320, 190);
}

static void ovl02_dlg_copy_ds(const char *s) {
  int16_t i = 0;
  while (s[i] && i < 95) {
    ovl02_purchase_item_name_9cd2[i] = (uint8_t)s[i];
    ++i;
  }
  ovl02_purchase_item_name_9cd2[i] = 0;
}

static void ovl02_dlg_add_line(struct Ovl02UnitOptionsDialog __far *dlg, const char *s) {
  ovl02_dlg_copy_ds(s);
  ovl02_uo_add_text(dlg, (uint8_t __far *)ovl02_purchase_item_name_9cd2);
}

static void ovl02_dlg_add_choice(struct Ovl02UnitOptionsDialog __far *dlg, const char *s, int16_t id) {
  ovl02_dlg_copy_ds(s);
  ovl02_uo_add_item(dlg, (uint8_t __far *)ovl02_purchase_item_name_9cd2, id);
}

static int16_t ovl02_append_num(char *dst, int16_t pos, int16_t val) {
  if (val < 0) val = 0;
  if (val >= 100) dst[pos++] = (char)('0' + ((val / 100) % 10));
  if (val >= 10) dst[pos++] = (char)('0' + ((val / 10) % 10));
  dst[pos++] = (char)('0' + (val % 10));
  dst[pos] = 0;
  return pos;
}

static int16_t ovl02_append_str(char *dst, int16_t pos, const char *s) {
  while (*s && pos < 92) dst[pos++] = *s++;
  dst[pos] = 0;
  return pos;
}

static void ovl02_show_routes_result(int16_t wired, int16_t idle_transports) {
  struct Ovl02UnitOptionsDialog __far *dlg = ovl02_uo_open_dialog(ovl02_str_game_087c, ovl02_str_colonyunit_0d06, 0);
  char line[96];
  int16_t p;
  if (dlg == 0) return;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x04)) = 0;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x58)) = 0;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x5A)) = 0;
  ovl02_dlg_add_line(dlg, "^{Auto Trade Routes}");
  p = 0;
  if (wired > 0) {
    p = ovl02_append_str(line, p, "Created ");
    p = ovl02_append_num(line, p, wired);
    p = ovl02_append_str(line, p, (wired == 1) ? " new route (" : " new routes (");
    p = ovl02_append_num(line, p, (int16_t)trade_route_count);
    p = ovl02_append_str(line, p, " total).");
  } else {
    p = ovl02_append_str(line, p, "All empire routes already wired (");
    p = ovl02_append_num(line, p, (int16_t)trade_route_count);
    p = ovl02_append_str(line, p, " total).");
  }
  ovl02_dlg_add_line(dlg, line);
  if (idle_transports == 0) {
    ovl02_dlg_add_line(dlg, "Tip: Build or free a Ship/Wagon to run routes.");
  } else {
    ovl02_dlg_add_line(dlg, "Idle Ships/Wagons are auto-assigned to routes.");
  }
  ovl02_dlg_add_choice(dlg, "OK", 1);
  ovl02_uo_run_dialog(dlg);
  ovl02_uo_free_dialog(dlg);
}

static int16_t ovl02_selected_colony_index(void) {
  int16_t ci;
  struct Colony *cur = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  for (ci = 0; ci < (int16_t)colony_count; ++ci) {
    if (&Colony[ci] == cur) return ci;
  }
  return -1;
}

static int16_t ovl02_run_routes_menu(void) {
  struct Colony *cur = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  int16_t cur_idx = ovl02_selected_colony_index();
  uint8_t nation = cur->nation;
  int16_t own_cols = 0;
  int16_t is_coastal = ((cur->production_bonus_flags & 0x40) != 0) ? 1 : 0;
  int16_t has_ch = ((cur->buildings[2] & 0x04) != 0) ? 1 : 0;
  int16_t has_coastal = 0;
  uint8_t cur_role = (uint8_t)(((uint8_t *)cur)[0x8F] & 0x30);
  int16_t ci, u;
  int16_t idle_transports = 0;
  struct Ovl02UnitOptionsDialog __far *dlg;
  int16_t choice;
  char line[96];
  int16_t p;

  for (ci = 0; ci < (int16_t)colony_count; ++ci) {
    if (Colony[ci].nation != nation) continue;
    ++own_cols;
    if ((Colony[ci].production_bonus_flags & 0x40) != 0) has_coastal = 1;
  }
  for (u = 0; u < (int16_t)unit_count; ++u) {
    if ((Unit[u].owner & 0x0F) == nation && (Unit[u].type == 12 || (Unit[u].type >= 13 && Unit[u].type <= 15))) {
      ++idle_transports;
    }
  }

  dlg = ovl02_uo_open_dialog(ovl02_str_game_087c, ovl02_str_colonyunit_0d06, 0);
  if (dlg == 0) return 0;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x04)) = 0;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x58)) = 0;
  *((uint16_t __far *)((uint8_t __far *)dlg + 0x5A)) = 0;

  ovl02_dlg_add_line(dlg, "^{Auto Trade Routes}");
  p = 0;
  p = ovl02_append_str(line, p, "Routes: ");
  p = ovl02_append_num(line, p, (int16_t)trade_route_count);
  p = ovl02_append_str(line, p, "/64  |  Colonies: ");
  p = ovl02_append_num(line, p, own_cols);
  p = ovl02_append_str(line, p, "  |  Role: ");
  if (cur_role == 0x10) p = ovl02_append_str(line, p, "Feeder");
  else if (cur_role == 0x20) p = ovl02_append_str(line, p, "Factory Hub");
  else if (cur_role == 0x30) p = ovl02_append_str(line, p, "Export Port");
  else p = ovl02_append_str(line, p, "None");
  ovl02_dlg_add_line(dlg, line);

  if (own_cols <= 1 && !is_coastal) {
    ovl02_dlg_add_line(dlg, "Cannot auto-create trade routes yet:");
    ovl02_dlg_add_line(dlg, "You only have 1 inland colony. Found a 2nd");
    ovl02_dlg_add_line(dlg, "colony or a coastal port to start trading.");
    ovl02_dlg_add_choice(dlg, "OK", 1);
    ovl02_uo_run_dialog(dlg);
    ovl02_uo_free_dialog(dlg);
    return 0;
  }

  if (own_cols == 1 && is_coastal) {
    ovl02_dlg_add_line(dlg, "1 coastal colony: can auto-ship goods to Europe.");
  } else {
    ovl02_dlg_add_line(dlg, "Feeder -> Factory Hub -> Export Port (Custom House/Eur).");
  }

  ovl02_dlg_add_choice(dlg, "Auto-setup route for THIS colony", 1);
  if (own_cols >= 2) {
    ovl02_dlg_add_choice(dlg, "Set THIS colony: Feeder (sends raw goods)", 2);
    ovl02_dlg_add_choice(dlg, "Set THIS colony: Factory Hub (makes goods)", 3);
  }
  if (is_coastal || has_ch) {
    ovl02_dlg_add_choice(dlg, "Set THIS colony: Export Port (Custom House/Eur)", 4);
  }
  if (own_cols >= 2) {
    ovl02_dlg_add_choice(dlg, "Auto-setup routes for ALL colonies", 5);
  }
  ovl02_dlg_add_choice(dlg, "Cancel", 6);

  choice = ovl02_uo_run_dialog(dlg);
  ovl02_uo_free_dialog(dlg);

  if (choice == 1) {
    /* Set a sensible role for THIS colony only if unassigned, then wire THIS colony's route */
    if (cur_role == 0) {
      int16_t has_port = 0;
      for (ci = 0; ci < (int16_t)colony_count; ++ci) {
        if (Colony[ci].nation == nation && ((((uint8_t *)&Colony[ci])[0x8F] & 0x30) == 0x30)) {
          has_port = 1;
          break;
        }
      }
      uint8_t f = g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu];
      uint8_t role_bits = ((is_coastal || has_ch) && (!has_port || own_cols == 1)) ? 0x30 : 0x10;
      g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu] = (uint8_t)((f & ~0x30) | 0x40 | role_bits);
    }
    ovl02_show_routes_result(ovl02_autowire_trade_routes_for_colony(cur_idx), idle_transports);
    return 0;
  }
  if (choice == 2 || choice == 3 || choice == 4) {
    uint8_t role_bits = (choice == 2) ? 0x10 : (choice == 3 ? 0x20 : 0x30);
    uint8_t f = g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu];
    g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu] = (uint8_t)((f & ~0x30) | 0x40 | role_bits);
    ovl02_show_routes_result(ovl02_autowire_trade_routes_for_colony(cur_idx), idle_transports);
    return 0;
  }
  if (choice == 5) {
    /* General proportional role auto-assignment for unassigned colonies:
     *   - Every Custom House colony -> Export Port
     *   - ~1 coastal Export Port per 10 colonies (at least 1 if coastal)
     *   - ~1 Factory Hub per 4 colonies (when >= 3 colonies), picking largest colonies
     *   - Remaining unassigned colonies -> Feeder */
    int16_t port_cnt = 0, hub_cnt = 0;
    int16_t target_ports = has_coastal ? (int16_t)((own_cols + 9) / 10) : 0;
    int16_t target_hubs = (own_cols >= 3) ? (int16_t)((own_cols + 3) / 4) : 0;
    for (ci = 0; ci < (int16_t)colony_count; ++ci) {
      uint8_t r;
      if (Colony[ci].nation != nation) continue;
      r = (uint8_t)(((uint8_t *)&Colony[ci])[0x8F] & 0x30);
      if (r == 0x30) ++port_cnt;
      else if (r == 0x20) ++hub_cnt;
      else if (r == 0 && (Colony[ci].buildings[2] & 0x04) != 0) {
        uint8_t f = ((uint8_t *)&Colony[ci])[0x8F];
        ((uint8_t *)&Colony[ci])[0x8F] = (uint8_t)((f & ~0x30) | 0x40 | 0x30);
        ++port_cnt;
      }
    }
    while (port_cnt < target_ports) {
      int16_t best_port = -1, best_port_score = -1;
      for (ci = 0; ci < (int16_t)colony_count; ++ci) {
        int16_t score;
        if (Colony[ci].nation != nation) continue;
        if ((((uint8_t *)&Colony[ci])[0x8F] & 0x30) != 0) continue;
        if ((Colony[ci].production_bonus_flags & 0x40) == 0) continue;
        score = (int16_t)Colony[ci].population + ((Colony[ci].buildings[2] & 0x04) ? 100 : 0);
        if (score > best_port_score) {
          best_port_score = score;
          best_port = ci;
        }
      }
      if (best_port < 0) break;
      {
        uint8_t f = ((uint8_t *)&Colony[best_port])[0x8F];
        ((uint8_t *)&Colony[best_port])[0x8F] = (uint8_t)((f & ~0x30) | 0x40 | 0x30);
        ++port_cnt;
      }
    }
    while (hub_cnt < target_hubs) {
      int16_t best_hub = -1, best_hub_pop = -1;
      for (ci = 0; ci < (int16_t)colony_count; ++ci) {
        if (Colony[ci].nation != nation) continue;
        if ((((uint8_t *)&Colony[ci])[0x8F] & 0x30) != 0) continue;
        if ((int16_t)Colony[ci].population > best_hub_pop) {
          best_hub_pop = (int16_t)Colony[ci].population;
          best_hub = ci;
        }
      }
      if (best_hub < 0) break;
      {
        uint8_t f = ((uint8_t *)&Colony[best_hub])[0x8F];
        ((uint8_t *)&Colony[best_hub])[0x8F] = (uint8_t)((f & ~0x30) | 0x40 | 0x20);
        ++hub_cnt;
      }
    }
    for (ci = 0; ci < (int16_t)colony_count; ++ci) {
      uint8_t f;
      if (Colony[ci].nation != nation) continue;
      f = ((uint8_t *)&Colony[ci])[0x8F];
      if ((f & 0x30) == 0) {
        if (port_cnt == 0 && hub_cnt == 0) {
          ((uint8_t *)&Colony[ci])[0x8F] = (uint8_t)((f & ~0x30) | 0x40 | 0x20);
          ++hub_cnt;
        } else {
          ((uint8_t *)&Colony[ci])[0x8F] = (uint8_t)((f & ~0x30) | 0x40 | 0x10);
        }
      }
    }
    ovl02_show_routes_result(ovl02_autowire_trade_routes_for_colony(-1), idle_transports);
    return 0;
  }
  return 0;
}
#endif

/* @casm-func addr=0x4424 seg=0x0000 size=176 cc=far-caller save-regs=si locals="uint32_t dialog, int16_t index" label=ovl_02_thunk_1768 */
void ovl02_show_colony_flag_dialog(void) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ struct Ovl02UnitOptionsDialog __far *dialog;
  /* @casm init=uninit */ int16_t index;
  /* @casm loc=si */ int16_t id;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
  if (ovl02_ds_034e_word == -2) {
    dialog = ovl02_uo_open_dialog(ovl02_str_game_087c, ovl02_str_custom_0cb9, 0);
    if (dialog == 0) goto finish;
    /* Replace @CUSTOM prompt with native "Colony {Automation} Menu" header! */
    *((uint16_t __far *)((uint8_t __far *)dialog + 0x04)) = 0;
    *((uint16_t __far *)((uint8_t __far *)dialog + 0x58)) = 0;
    *((uint16_t __far *)((uint8_t __far *)dialog + 0x5A)) = 0;
    ovl02_purchase_item_name_9cd2[0]='C';ovl02_purchase_item_name_9cd2[1]='o';ovl02_purchase_item_name_9cd2[2]='l';ovl02_purchase_item_name_9cd2[3]='o';ovl02_purchase_item_name_9cd2[4]='n';ovl02_purchase_item_name_9cd2[5]='y';
    ovl02_purchase_item_name_9cd2[6]=' ';ovl02_purchase_item_name_9cd2[7]='{';ovl02_purchase_item_name_9cd2[8]='A';ovl02_purchase_item_name_9cd2[9]='u';ovl02_purchase_item_name_9cd2[10]='t';ovl02_purchase_item_name_9cd2[11]='o';ovl02_purchase_item_name_9cd2[12]='m';ovl02_purchase_item_name_9cd2[13]='a';ovl02_purchase_item_name_9cd2[14]='t';ovl02_purchase_item_name_9cd2[15]='i';ovl02_purchase_item_name_9cd2[16]='o';ovl02_purchase_item_name_9cd2[17]='n';ovl02_purchase_item_name_9cd2[18]='}';
    ovl02_purchase_item_name_9cd2[19]=' ';ovl02_purchase_item_name_9cd2[20]='M';ovl02_purchase_item_name_9cd2[21]='e';ovl02_purchase_item_name_9cd2[22]='n';ovl02_purchase_item_name_9cd2[23]='u';ovl02_purchase_item_name_9cd2[24]=0;
    ovl02_uo_add_text(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2);
    index = g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu];
    if ((index & 0x40) == 0) {
      index = (int16_t)(0x40 | (index & 0x30));
    }

    /* 1: Auto-Build Queue */
    ovl02_purchase_item_name_9cd2[0]='A';ovl02_purchase_item_name_9cd2[1]='u';ovl02_purchase_item_name_9cd2[2]='t';ovl02_purchase_item_name_9cd2[3]='o';ovl02_purchase_item_name_9cd2[4]='-';ovl02_purchase_item_name_9cd2[5]='B';ovl02_purchase_item_name_9cd2[6]='u';ovl02_purchase_item_name_9cd2[7]='i';ovl02_purchase_item_name_9cd2[8]='l';ovl02_purchase_item_name_9cd2[9]='d';
    ovl02_purchase_item_name_9cd2[10]=' ';ovl02_purchase_item_name_9cd2[11]='Q';ovl02_purchase_item_name_9cd2[12]='u';ovl02_purchase_item_name_9cd2[13]='e';ovl02_purchase_item_name_9cd2[14]='u';ovl02_purchase_item_name_9cd2[15]='e';ovl02_purchase_item_name_9cd2[16]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 1);
    ovl_23_thunk_1262__far_191F_0262(1, (index & 0x01) != 0 ? 1 : 0);

    /* 2: Auto-Assign Workers */
    ovl02_purchase_item_name_9cd2[0]='A';ovl02_purchase_item_name_9cd2[1]='u';ovl02_purchase_item_name_9cd2[2]='t';ovl02_purchase_item_name_9cd2[3]='o';ovl02_purchase_item_name_9cd2[4]='-';ovl02_purchase_item_name_9cd2[5]='A';ovl02_purchase_item_name_9cd2[6]='s';ovl02_purchase_item_name_9cd2[7]='s';ovl02_purchase_item_name_9cd2[8]='i';ovl02_purchase_item_name_9cd2[9]='g';ovl02_purchase_item_name_9cd2[10]='n';
    ovl02_purchase_item_name_9cd2[11]=' ';ovl02_purchase_item_name_9cd2[12]='W';ovl02_purchase_item_name_9cd2[13]='o';ovl02_purchase_item_name_9cd2[14]='r';ovl02_purchase_item_name_9cd2[15]='k';ovl02_purchase_item_name_9cd2[16]='e';ovl02_purchase_item_name_9cd2[17]='r';ovl02_purchase_item_name_9cd2[18]='s';ovl02_purchase_item_name_9cd2[19]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 2);
    ovl_23_thunk_1262__far_191F_0262(2, (index & 0x02) != 0 ? 1 : 0);

    /* 3: Spoilage Guard */
    ovl02_purchase_item_name_9cd2[0]='S';ovl02_purchase_item_name_9cd2[1]='p';ovl02_purchase_item_name_9cd2[2]='o';ovl02_purchase_item_name_9cd2[3]='i';ovl02_purchase_item_name_9cd2[4]='l';ovl02_purchase_item_name_9cd2[5]='a';ovl02_purchase_item_name_9cd2[6]='g';ovl02_purchase_item_name_9cd2[7]='e';
    ovl02_purchase_item_name_9cd2[8]=' ';ovl02_purchase_item_name_9cd2[9]='G';ovl02_purchase_item_name_9cd2[10]='u';ovl02_purchase_item_name_9cd2[11]='a';ovl02_purchase_item_name_9cd2[12]='r';ovl02_purchase_item_name_9cd2[13]='d';ovl02_purchase_item_name_9cd2[14]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 3);
    ovl_23_thunk_1262__far_191F_0262(3, (index & 0x04) != 0 ? 1 : 0);

    /* 4: Factory Reserve */
    ovl02_purchase_item_name_9cd2[0]='F';ovl02_purchase_item_name_9cd2[1]='a';ovl02_purchase_item_name_9cd2[2]='c';ovl02_purchase_item_name_9cd2[3]='t';ovl02_purchase_item_name_9cd2[4]='o';ovl02_purchase_item_name_9cd2[5]='r';ovl02_purchase_item_name_9cd2[6]='y';
    ovl02_purchase_item_name_9cd2[7]=' ';ovl02_purchase_item_name_9cd2[8]='R';ovl02_purchase_item_name_9cd2[9]='e';ovl02_purchase_item_name_9cd2[10]='s';ovl02_purchase_item_name_9cd2[11]='e';ovl02_purchase_item_name_9cd2[12]='r';ovl02_purchase_item_name_9cd2[13]='v';ovl02_purchase_item_name_9cd2[14]='e';ovl02_purchase_item_name_9cd2[15]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 4);
    ovl_23_thunk_1262__far_191F_0262(4, (index & 0x08) != 0 ? 1 : 0);

    /* 5: Role: Raw Feeder */
    ovl02_purchase_item_name_9cd2[0]='R';ovl02_purchase_item_name_9cd2[1]='o';ovl02_purchase_item_name_9cd2[2]='l';ovl02_purchase_item_name_9cd2[3]='e';ovl02_purchase_item_name_9cd2[4]=':';ovl02_purchase_item_name_9cd2[5]=' ';
    ovl02_purchase_item_name_9cd2[6]='R';ovl02_purchase_item_name_9cd2[7]='a';ovl02_purchase_item_name_9cd2[8]='w';ovl02_purchase_item_name_9cd2[9]=' ';ovl02_purchase_item_name_9cd2[10]='F';ovl02_purchase_item_name_9cd2[11]='e';ovl02_purchase_item_name_9cd2[12]='e';ovl02_purchase_item_name_9cd2[13]='d';ovl02_purchase_item_name_9cd2[14]='e';ovl02_purchase_item_name_9cd2[15]='r';ovl02_purchase_item_name_9cd2[16]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 5);
    ovl_23_thunk_1262__far_191F_0262(5, (index & 0x30) == 0x10 ? 1 : 0);

    /* 6: Role: Factory Hub */
    ovl02_purchase_item_name_9cd2[0]='R';ovl02_purchase_item_name_9cd2[1]='o';ovl02_purchase_item_name_9cd2[2]='l';ovl02_purchase_item_name_9cd2[3]='e';ovl02_purchase_item_name_9cd2[4]=':';ovl02_purchase_item_name_9cd2[5]=' ';
    ovl02_purchase_item_name_9cd2[6]='F';ovl02_purchase_item_name_9cd2[7]='a';ovl02_purchase_item_name_9cd2[8]='c';ovl02_purchase_item_name_9cd2[9]='t';ovl02_purchase_item_name_9cd2[10]='o';ovl02_purchase_item_name_9cd2[11]='r';ovl02_purchase_item_name_9cd2[12]='y';ovl02_purchase_item_name_9cd2[13]=' ';ovl02_purchase_item_name_9cd2[14]='H';ovl02_purchase_item_name_9cd2[15]='u';ovl02_purchase_item_name_9cd2[16]='b';ovl02_purchase_item_name_9cd2[17]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 6);
    ovl_23_thunk_1262__far_191F_0262(6, (index & 0x30) == 0x20 ? 1 : 0);

    /* 7: Role: Export Port */
    ovl02_purchase_item_name_9cd2[0]='R';ovl02_purchase_item_name_9cd2[1]='o';ovl02_purchase_item_name_9cd2[2]='l';ovl02_purchase_item_name_9cd2[3]='e';ovl02_purchase_item_name_9cd2[4]=':';ovl02_purchase_item_name_9cd2[5]=' ';
    ovl02_purchase_item_name_9cd2[6]='E';ovl02_purchase_item_name_9cd2[7]='x';ovl02_purchase_item_name_9cd2[8]='p';ovl02_purchase_item_name_9cd2[9]='o';ovl02_purchase_item_name_9cd2[10]='r';ovl02_purchase_item_name_9cd2[11]='t';ovl02_purchase_item_name_9cd2[12]=' ';ovl02_purchase_item_name_9cd2[13]='P';ovl02_purchase_item_name_9cd2[14]='o';ovl02_purchase_item_name_9cd2[15]='r';ovl02_purchase_item_name_9cd2[16]='t';ovl02_purchase_item_name_9cd2[17]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 7);
    ovl_23_thunk_1262__far_191F_0262(7, (index & 0x30) == 0x30 ? 1 : 0);

    /* 8: Optimize Workers Now */
    ovl02_purchase_item_name_9cd2[0]='O';ovl02_purchase_item_name_9cd2[1]='p';ovl02_purchase_item_name_9cd2[2]='t';ovl02_purchase_item_name_9cd2[3]='i';ovl02_purchase_item_name_9cd2[4]='m';ovl02_purchase_item_name_9cd2[5]='i';ovl02_purchase_item_name_9cd2[6]='z';ovl02_purchase_item_name_9cd2[7]='e';
    ovl02_purchase_item_name_9cd2[8]=' ';ovl02_purchase_item_name_9cd2[9]='W';ovl02_purchase_item_name_9cd2[10]='o';ovl02_purchase_item_name_9cd2[11]='r';ovl02_purchase_item_name_9cd2[12]='k';ovl02_purchase_item_name_9cd2[13]='e';ovl02_purchase_item_name_9cd2[14]='r';ovl02_purchase_item_name_9cd2[15]='s';ovl02_purchase_item_name_9cd2[16]=' ';ovl02_purchase_item_name_9cd2[17]='N';ovl02_purchase_item_name_9cd2[18]='o';ovl02_purchase_item_name_9cd2[19]='w';ovl02_purchase_item_name_9cd2[20]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 8);
    ovl_23_thunk_1262__far_191F_0262(8, 0);

    /* 9: Apply to All Colonies */
    ovl02_purchase_item_name_9cd2[0]='A';ovl02_purchase_item_name_9cd2[1]='p';ovl02_purchase_item_name_9cd2[2]='p';ovl02_purchase_item_name_9cd2[3]='l';ovl02_purchase_item_name_9cd2[4]='y';ovl02_purchase_item_name_9cd2[5]=' ';
    ovl02_purchase_item_name_9cd2[6]='t';ovl02_purchase_item_name_9cd2[7]='o';ovl02_purchase_item_name_9cd2[8]=' ';ovl02_purchase_item_name_9cd2[9]='A';ovl02_purchase_item_name_9cd2[10]='l';ovl02_purchase_item_name_9cd2[11]='l';ovl02_purchase_item_name_9cd2[12]=' ';
    ovl02_purchase_item_name_9cd2[13]='C';ovl02_purchase_item_name_9cd2[14]='o';ovl02_purchase_item_name_9cd2[15]='l';ovl02_purchase_item_name_9cd2[16]='o';ovl02_purchase_item_name_9cd2[17]='n';ovl02_purchase_item_name_9cd2[18]='i';ovl02_purchase_item_name_9cd2[19]='e';ovl02_purchase_item_name_9cd2[20]='s';ovl02_purchase_item_name_9cd2[21]=0;
    ovl02_uo_add_item(dialog, (uint8_t __far *)ovl02_purchase_item_name_9cd2, 9);
    ovl_23_thunk_1262__far_191F_0262(9, 0);

#ifdef NATIVE39_BUILD
    ovl02_last_auto_tip = -1;
    g_ovl23_hover_tip_cb = ovl02_draw_auto_menu_tip;
#endif
    ovl02_uo_run_dialog(dialog);
#ifdef NATIVE39_BUILD
    g_ovl23_hover_tip_cb = 0;
#endif
    index = 0x40;
    if (ovl_23_thunk_1306__far_191F_0306(1) != 0) index |= 0x01;
    if (ovl_23_thunk_1306__far_191F_0306(2) != 0) index |= 0x02;
    if (ovl_23_thunk_1306__far_191F_0306(3) != 0) index |= 0x04;
    if (ovl_23_thunk_1306__far_191F_0306(4) != 0) index |= 0x08;
    if (ovl_23_thunk_1306__far_191F_0306(7) != 0) {
      index |= 0x30;
    } else if (ovl_23_thunk_1306__far_191F_0306(6) != 0) {
      index |= 0x20;
    } else if (ovl_23_thunk_1306__far_191F_0306(5) != 0) {
      index |= 0x10;
    }
    g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu] = (uint8_t)index;
    if (ovl_23_thunk_1306__far_191F_0306(8) != 0) {
      for (index = 0; index < (int16_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->population; ++index) {
        id = ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->profession[index];
        if (id >= 9 && id <= 17 &&
            ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[index] != (uint8_t)id) {
          if (count_colonists_by_occupation(id) < 3) {
            if (((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[index] <= 8) {
              clear_tile_for_cargo(index);
            }
            ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[index] = (uint8_t)id;
          }
        }
      }
    }
    if (ovl_23_thunk_1306__far_191F_0306(9) != 0) {
      id = ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation;
      for (index = 0; index < (int16_t)colony_count; ++index) {
        if (Colony[index].nation == (uint8_t)id) {
          ((uint8_t *)&Colony[index])[0x8F] = (uint8_t)((((uint8_t *)&Colony[index])[0x8F] & 0x30) | (uint8_t)(0x40 | (g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu] & 0x0F)));
        }
      }
    }
    goto finish;
  }
#endif
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = ovl02_str_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *key = ovl02_str_custom_0cb9;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct Ovl02UnitOptionsDialog __far *dlg = ovl02_uo_open_dialog(sec, key, zero);
    dialog = dlg;
    /* @casm branch=short */ if (/* @casm form=or */ dlg == 0) goto finish;
  }
  index = 0;
  do {
    {
      /* @casm loc=ax */ int16_t next = index;
      /* @casm form=inc */ ++next;
      (/* @casm order=rtl */ ovl02_uo_add_item(dialog, (/* @casm stage=after-push */ find_nth_string_in_buf(ovl02_notice_text_ids[index])), (id = next)));
    }
    ovl_23_thunk_1262__far_191F_0262(id, get_player_flag_bit(index));
    /* @casm form=inc */ ++index;
  } while (index < 16);
  ovl02_uo_run_dialog(dialog);
  index = 0;
  do {
    {
      /* @casm loc=ax */ int16_t next = index;
      /* @casm form=inc */ ++next;
      (/* @casm order=rtl */ set_player_flag_bit(index, ovl_23_thunk_1306__far_191F_0306(next)));
    }
    /* @casm form=inc */ ++index;
  } while (index < 16);
finish:
  ovl02_call_poll_colony_census_deadline();
  {
    /* @casm loc=ax */ uint16_t high = (uint16_t)((far_uintptr_t)dialog >> 16);
    high |= (uint16_t)(far_uintptr_t)dialog;
    if (high == 0) goto done;
  }
  ovl02_uo_free_dialog(dialog);
done:
  return;
}
/* @casm-func addr=0x44D4 seg=0x0000 size=744 cc=far-caller save-regs=di,si locals="int16_t building_id, int16_t panel_x, int16_t panel_y, int16_t worker_slot, int16_t worker_count, int16_t building_slot, int16_t worker_index, int16_t occupation, int16_t panel_sprite" label=ovl_02_thunk_1810 */
void ovl02_select_colony_worker_from_list(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t building_id;
  /* @casm init=uninit */ int16_t panel_x;
  /* @casm init=uninit */ int16_t panel_y;
  /* @casm init=uninit */ int16_t worker_slot;
  /* @casm init=uninit */ int16_t worker_count;
  /* @casm init=uninit */ int16_t building_slot;
  /* @casm init=uninit */ int16_t worker_index;
  /* @casm init=uninit */ int16_t occupation;
  /* @casm init=uninit */ int16_t panel_sprite;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ int16_t saved_offset;
  /* @casm loc=di init=uninit */ int16_t saved_value;

  value = -1;
  building_id = value;
  worker_index = value;
  value = ovl02_call_hit_test_colony_build_panel();
  /* @casm branch=near */ if (value != 2) goto done;
  building_slot = 0;
  /* @casm branch=near pad=nop */ goto loop_test;
check_building_occupation:
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_slot;
  value = get_byte_02CA(value);
  occupation = value;
  /* @casm branch=near */ if (/* @casm form=or */ value < 0) goto next_slot;
  value = count_colonies_with_alive_owners(building_id);
  if (/* @casm form=or */ value > 0) {
    value = count_colonies_with_alive_owners(building_id);
  } else {
    value = count_colonies_with_alive_owners(building_id);
    /* @casm form=not-inc */ value = -value;
  }
  worker_count = value;
  record_offset = panel_sprite;
  {
    value = (/* @casm stage=after-push order=rtl */ scrollbar_hit_test(occupation + 82, worker_count, worker_count, 2,
      ovl02_table_0248[record_offset], ovl02_table_0248[record_offset],
      ovl02_table_0242[record_offset] + panel_y,
      ovl02_table_023c[record_offset] + panel_x));
  }
  worker_index = value;
  value = follow_chain_to_end(building_id);
  if (/* @casm form=or */ value != 0) goto check_worker_hit;
  if (worker_index < value) goto next_slot;
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value += worker_index;
  /* @casm pad=nop */ goto store_worker_slot;
check_worker_hit:
  if (worker_index < 0) goto next_slot;
  value = find_nth_colonist_by_occupation(occupation, worker_index);
store_worker_slot:
  worker_slot = value;
next_slot:
  /* @casm form=inc */ ++building_slot;
loop_test:
  /* @casm branch=near */ if (building_slot >= 15) goto after_loop;
  /* @casm branch=near */ if (building_id >= 0) goto after_loop;
  record_offset = building_slot;
  record_offset <<= 2;
  value = dos_ds_load16((uint16_t)(record_offset + 0x266));
  panel_x = value;
  count = dos_ds_load16((uint16_t)(record_offset + 0x268));
  count += 8;
  panel_y = count;
  record_offset = building_slot;
  /* @casm form=sub-zero */ other_value = (uint8_t)ovl02_table_8d62[(uint16_t)record_offset];
  panel_sprite = other_value;
  saved_offset = other_value;
  saved_value = value;
rect_args:
  value = (/* @casm order=rtl */ check_rect_contains_07E8(saved_value, count, ovl02_table_0230[saved_offset], ovl02_table_0236[saved_offset]));
  if (/* @casm form=or */ value == 0) goto next_slot;
  record_offset = building_slot;
  value = (int8_t)(cargo_building_map[record_offset]);
  building_id = value;
  /* @casm branch=near */ if (mouse_any_event != 0) goto check_building_occupation;
  {
    uint8_t lane = (uint8_t)value;
    ovl02_ds_0b9b_byte = 1;
    /* @casm branch=near */ if (lane == ovl02_ds_0b9a_byte) goto done;
    ovl02_ds_0b9a_byte = lane;
  }
  (ovl02_call_draw_colony_tile_panel(0));
  (ovl02_call_format_colony_detail_text(building_id, panel_x, panel_y, panel_sprite));
  {
    /* @casm loc=ax form=sub-zero */ int16_t a0 = 0;
    /* @casm loc=dx */ int16_t d8 = 8;
    /* @casm loc=bx form=sub-zero */ int16_t b0 = 0;
    load_and_draw_image(b0, a0, d8, 0x78, 0xc7, 8);
  }
  return;
after_loop:
  /* @casm branch=near */ if (building_id < 0) goto done;
  if (ovl02_panel_mode != 6) goto check_worker_drag;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (occupation < 0) goto done;
  /* @casm branch=near */ if (occupation != 21) goto assign_worker_occupation;
  value = get_colony_status_at_rank(production_query_colonist_slot);
  /* @casm branch=near */ if (value >= 19) goto done;
open_nonfield_choices:
  (ovl02_call_handle_colony_worker_choices(1));
  /* @casm pad=nop */ return;
check_worker_drag:
  if (mouse_previous_buttons == 0) goto check_click;
  if (worker_index < 0) goto check_click;
  value = worker_slot;
  if (/* @casm form=dir-rm */ ovl02_ds_8d7e_word == value) goto check_drag_preview;
  ovl02_ds_032e_word = 1;
  ovl02_ds_8d7e_word = value;
  if (mouse_new_press == 0) {
    ovl02_ds_8d58_word = 0;
  }
  (ovl02_call_refresh_colony_census_deadlines());
  goto check_click;
check_drag_preview:
  if (ovl02_ds_8d58_word == 0) goto check_click;
  if (mouse_button_selector != 0) goto check_click;
  {
    /* @casm wide=dx:ax */ int32_t now = get_timer_count_indirect();
    /* @casm loc=dx */ int16_t now_hi = (int16_t)(now >> 16);
    if (now_hi < ovl02_ds_8d60_word) goto check_click;
    if (/* @casm flags=reuse */ now_hi > ovl02_ds_8d60_word) goto draw_drag_shadow;
    if ((uint16_t)(int16_t)now < (uint16_t)ovl02_ds_8d5e_word) goto check_click;
  }
draw_drag_shadow:
  (ovl02_call_draw_worker_shadow(worker_slot));
check_click:
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  if (worker_index < 0) goto check_building_help;
  value = worker_slot;
  if (/* @casm form=dir-rm */ production_query_colonist_slot != value) {
    production_query_colonist_slot = value;
    ovl02_ds_8d7e_word = value;
    (ovl02_call_refresh_colony_census_deadlines());
  } else {
    if (mouse_button_selector == 0) {
      (ovl02_call_handle_colony_worker_choices(0));
    }
  }
  if (mouse_button_selector == 0) goto done;
  value = get_player_field_40(production_query_colonist_slot);
  occupation = value;
  if (value == 28) {
    occupation = 19;
  }
  (/* @casm form=shared-call anchor=first */ ovl_22_thunk_18DE__far_191F_08DE(occupation));
  (ovl02_call_show_and_refresh_colony_panel());
  /* @casm pad=nop */ return;
check_building_help:
  if (mouse_button_selector == 0) goto check_assignable_occupation;
  (/* @casm form=shared-call */ ovl_22_thunk_1902__far_191F_0902(building_id));
  (ovl02_call_show_and_refresh_colony_panel());
  /* @casm pad=nop */ return;
check_assignable_occupation:
  if (occupation < 0) goto check_colony_flag_dialog;
  /* @casm branch=near */ if (occupation == 21) goto open_nonfield_choices;
assign_worker_occupation:
  (ovl02_call_choose_colony_rank_action(production_query_colonist_slot, occupation));
  (ovl02_call_refresh_colony_census_deadlines());
  /* @casm pad=nop */ return;
check_colony_flag_dialog:
  value = follow_chain_to_end(building_id);
  if (value == 18) {
    (ovl02_call_show_colony_flag_dialog());
  }
done:
  return;
}
/* @casm-func addr=0x47BC seg=0x0000 size=607 cc=far-caller save-regs=si locals="int16_t action_code, int16_t reserved_04, int16_t reserved_06, int16_t tile_pixel_x, int16_t target_column, int16_t reserved_0c, int16_t target_coordinate, int16_t reserved_10, int16_t reserved_12" label=ovl_02_thunk_17A4 */
void ovl02_handle_colony_tile_assignment(void) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t action_code;
  /* @casm init=uninit */ int16_t reserved_04;
  /* @casm init=uninit */ int16_t reserved_06;
  /* @casm init=uninit */ int16_t tile_pixel_x;
  /* @casm init=uninit */ int16_t target_column;
  /* @casm init=uninit */ int16_t reserved_0c;
  /* @casm init=uninit */ int16_t target_coordinate;
  /* @casm init=uninit */ int16_t reserved_10;
  /* @casm init=uninit */ int16_t reserved_12;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=si init=uninit */ int16_t index;

  value = mouse_y;
  value -= 8;
  if (value > 0x77) {
    value = 0x77;
  }
  tile_pixel_x = value;
  value = mouse_x;
  value -= 0xc8;
  if (value > 0x77) {
    value = 0x77;
  }
  count = 24;
  target_column = value / count;
  value = tile_pixel_x / count;
  target_coordinate = value;
  /* @casm branch=near */ if (target_column == 0) goto done;
  /* @casm branch=near */ if (/* @casm form=or */ value == 0) goto done;
  /* @casm branch=near */ if (target_column == 4) goto done;
  /* @casm branch=near */ if (value == 4) goto done;
  /* @casm branch=near */ if (ovl02_panel_mode != 6) goto hover;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (/* @casm form=or */ (int8_t)get_colony_field_70(target_column, value) >= 0) goto done;
  index = target_column;
  value = index;
  index <<= 2;
  index += value;
  record = target_coordinate;
  /* @casm branch=near */ if (ovl02_tile_grid_8df0[record + index] != 0) goto done;
  ovl02_ds_0330_word = value;
  ovl02_ds_0332_word = record;
  (ovl02_call_set_colony_message_context(value, record));
  value = get_colony_status_at_rank(production_query_colonist_slot);
  if (value >= 9) goto near_coast;
  if (value == 8) goto near_coast;
  if (/* @casm form=or */ value != 0) goto use_status;
near_coast:
  record = ovl02_selected_colony_offset;
  {
    /* @casm loc=ax */ int16_t tile_x;
    /* @casm loc=ax */ int16_t tile_y;
    tile_x = (uint8_t)((struct Colony *)(uintptr_t)record)->x;
    tile_x += ovl02_ds_0330_word;
    /* @casm form=dec */ --tile_x;
    /* @casm form=dec */ --tile_x;
    target_column = tile_x;
    tile_y = (uint8_t)((struct Colony *)(uintptr_t)record)->y;
    tile_y += ovl02_ds_0332_word;
    /* @casm form=dec */ --tile_y;
    /* @casm form=dec */ --tile_y;
    target_coordinate = tile_y;
    value = (/* @casm order=rtl */ check_tile_is_ocean(tile_x, tile_y));
  }
  if (/* @casm form=or */ value == 0) goto land_mode;
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, 8));
  goto placed;
land_mode:
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, 0));
  goto placed;
use_status:
  value = (/* @casm form=shared-call order=rtl */ ovl02_call_choose_colony_rank_action(production_query_colonist_slot, value));
placed:
  value = (uint16_t)((uint16_t)value < 1);
  if (/* @casm form=or */ value != 0) {
    clear_tile_for_cargo(production_query_colonist_slot);
    (/* @casm order=rtl */ ovl02_assign_colonist_call(ovl02_ds_0330_word, ovl02_ds_0332_word, ovl02_ds_8d7c_byte));
  }
  (ovl02_call_refresh_colony_census_deadlines());
  return;
hover:
  if (mouse_any_event != 0) goto drag;
  ovl02_ds_0b9f_byte = 1;
  value <<= 3;
  value += target_column;
  action_code = value;
  {
    /* @casm loc=al */ uint8_t tile_index = (uint8_t)value;
    /* @casm branch=near */ if (tile_index == ovl02_ds_0b9e_byte) goto done;
    ovl02_ds_0b9e_byte = tile_index;
  }
  (ovl02_call_draw_colony_work_tiles(0));
  (ovl02_call_format_colony_tile_text(action_code));
  (/* @casm order=rtl */ ovl02_restore_clip(0xc8, 8, 0xc8, 120, 120, 8));
  return;
drag:
  value = ovl02_ds_0330_word;
  if (target_column != value) goto moved;
  value = ovl02_ds_0332_word;
  if (target_coordinate != value) goto moved;
  if (ovl02_ds_032e_word == 0) goto check_hold;
moved:
  ovl02_ds_032e_word = 0;
  value = target_column;
  ovl02_ds_0330_word = value;
  value = target_coordinate;
  ovl02_ds_0332_word = value;
  if (mouse_new_press == 0) {
    ovl02_ds_8d58_word = 0;
  }
  (ovl02_call_refresh_colony_census_deadlines());
check_hold:
  if (mouse_previous_buttons == 0) goto check_click;
  if (mouse_button_selector != 0) goto check_click;
  if (ovl02_ds_8d58_word == 0) goto check_click;
  {
    /* @casm wide=dx:ax */ int32_t now = get_timer_count_indirect();
    /* @casm loc=dx */ int16_t now_hi = (int16_t)(now >> 16);
    if (now_hi < ovl02_ds_8d60_word) goto check_click;
    if (/* @casm flags=reuse */ now_hi > ovl02_ds_8d60_word) goto hold_due;
    if ((uint16_t)(int16_t)now < (uint16_t)ovl02_ds_8d5e_word) goto check_click;
  }
hold_due:
  {
    /* @casm loc=al */ int8_t field = get_colony_field_70(target_column, target_coordinate);
    if (/* @casm form=or */ field < 0) goto check_click;
    (ovl02_call_draw_worker_shadow((int16_t)field));
  }
check_click:
  if (mouse_click_event == 0) goto done;
  value = (ovl02_call_hit_test_colony_build_panel());
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value != 0) goto done;
  if (mouse_button_selector != 0) goto pick_tile;
  (ovl02_call_assign_worker_to_colony_tile());
  /* @casm pad=nop */ return;
pick_tile:
  index = target_column;
  value = index;
  index <<= 2;
  index += value;
  record = target_coordinate;
  if (ovl02_tile_grid_8df0[record + index] == 0x10) goto done;
  record = ovl02_selected_colony_offset;
  {
    /* @casm loc=ax */ int16_t delta_x;
    /* @casm loc=ax */ int16_t delta_y;
    delta_x = (uint8_t)((struct Colony *)(uintptr_t)record)->x;
    /* @casm form=dec */ --delta_x;
    /* @casm form=dec */ --delta_x;
    target_column += delta_x;
    delta_y = (uint8_t)((struct Colony *)(uintptr_t)record)->y;
    /* @casm form=dec */ --delta_y;
    /* @casm form=dec */ --delta_y;
    target_coordinate += delta_y;
    ovl02_show_terrain_info_call((/* @casm order=rtl */ get_terrain_type_ex(target_column, target_coordinate)));
  }
  (ovl02_call_show_and_refresh_colony_panel());
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* --- Cargo hit testing, transfers, and unit options --- */

/* @casm-func addr=0x4A1C seg=0x0000 size=325 cc=far-caller locals="int16_t current_ptr, int16_t item_width, int16_t item_count, int16_t initial_hit, int16_t item_left, int16_t saved_ptr, int16_t item_top, int16_t hit_index, int16_t item_height, int16_t layout_scale, int16_t item_area, int16_t item_index" label=ovl_02_thunk_1624 */
void ovl02_hit_test_build_selection(void) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t current_ptr;
  /* @casm init=uninit */ int16_t item_width;
  /* @casm init=uninit */ int16_t item_count;
  /* @casm init=uninit */ int16_t initial_hit;
  /* @casm init=uninit */ int16_t item_left;
  /* @casm init=uninit */ int16_t saved_ptr;
  /* @casm init=uninit */ int16_t item_top;
  /* @casm init=uninit */ int16_t hit_index;
  /* @casm init=uninit */ int16_t item_height;
  /* @casm init=uninit */ int16_t layout_scale;
  /* @casm init=uninit */ int16_t item_area;
  /* @casm init=uninit */ int16_t item_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ uint8_t *record;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=al init=uninit */ uint8_t byte_value;

  value = (int16_t)0xffff;
  initial_hit = value;
  hit_index = value;
  current_ptr = 0x339;
  saved_ptr = 0x337;
  (/* @casm order=rtl */ ovl02_call_measure_sprite_grid(item_count = 3, layout_scale = 68,
      &item_width, &item_height, &item_area));
  value = check_rect_contains_07E8(0x12f, 0x84, 17, 45);
  if (/* @casm form=or */ value == 0) goto check_input;
  value -= value;
  initial_hit = value;
  item_index = value;
  goto test_hit;
scan_item:
  value = item_index;
  if (item_count <= value) goto check_input;
  count = item_height;
  /* @casm form=inc */ ++count;
  /* @casm form=inc */ ++count;
  value *= count;
  value += 0x84;
  item_top = value;
  value = (/* @casm order=rtl */ check_rect_contains_07E8(item_left = 0x12f, value, item_width, item_height));
  if (/* @casm form=or */ value != 0) {
    value = item_index;
    hit_index = value;
  }
  /* @casm form=inc */ ++item_index;
test_hit:
  if (hit_index < 0) goto scan_item;
check_input:
  if (mouse_new_press != 0) goto store_selection;
  if ((int8_t)ovl02_ds_a88a_byte >= 0) goto check_any_event;
store_selection:
  byte_value = (uint8_t)initial_hit;
  ovl02_ds_a88a_byte = byte_value;
  if (current_ptr != 0) {
    record = (uint8_t *)(uintptr_t)saved_ptr;
    byte_value = *record;
    record = (uint8_t *)(uintptr_t)current_ptr;
    *record = byte_value;
  }
check_any_event:
  if (mouse_any_event == 0) goto check_click;
  value = (int8_t)ovl02_ds_a88a_byte;
  if (value != initial_hit) goto check_click;
  if (hit_index < 0) goto check_click;
  byte_value = (uint8_t)hit_index;
  record = (uint8_t *)(uintptr_t)current_ptr;
  if (/* @casm form=dir-rm */ *record != byte_value) {
    *record = byte_value;
    value = (ovl02_call_draw_build_panel_image(1, 1));
  }
check_click:
  if (mouse_click_event == 0) goto done;
  value = (int8_t)ovl02_ds_a88a_byte;
  if (value != initial_hit) goto check_refresh;
  if (hit_index < 0) goto check_refresh;
  record = (uint8_t *)(uintptr_t)current_ptr;
  byte_value = *record;
  record = (uint8_t *)(uintptr_t)saved_ptr;
  if (/* @casm form=dir-rm */ *record == byte_value) goto restore_saved;
  if (initial_hit == 0) {
    byte_value = *record;
    ovl02_ds_0338_byte = byte_value;
  }
  record = (uint8_t *)(uintptr_t)current_ptr;
  byte_value = *record;
  /* @casm pad=nop */ goto store_saved;
restore_saved:
  byte_value = ovl02_ds_0338_byte;
store_saved:
  record = (uint8_t *)(uintptr_t)saved_ptr;
  *record = byte_value;
check_refresh:
  if (ovl02_build_refresh == 0) goto done;
  if (ovl02_ds_032e_word != 3) goto poll;
  if (ovl02_message_choice != 1) {
    ovl02_ds_032e_word = 1;
  }
poll:
  value = (ovl02_call_poll_colony_census_deadline());
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x4B62 seg=0x0000 size=579 cc=far-caller save-regs=si locals="int16_t amount, int16_t transferred, int16_t result, int16_t clamped" label=ovl_02_thunk_17F8 */
int16_t ovl02_show_colony_slot_score(int16_t unit, int16_t cargo, int16_t do_transfer, int16_t ask_amount) {
  /* @casm frame=enter save=si */
  int16_t amount;
  int16_t transferred;
  int16_t result;
  int16_t clamped;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *colony;
  /* @casm loc=si */ uint16_t cargo_off;
  result = 1;
  cargo_off = (uint16_t)(cargo << 1);
  colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
  if (*(int16_t *)(colony + cargo_off + 0x9a) >= 1) goto have_stock;
  display_and_wait(1);
  (ovl02_dispatch_append_indexed_message(6));
  (/* @casm order=rtl */ call_chain_0062_020E(*(int16_t *)((uint8_t *)ovl02_notice_text_ids + cargo_off)));
  (ovl02_dispatch_append_indexed_message(7));
show_text:
  (ovl02_show_timed_text_32(3, (int32_t)(-(mouse_previous_buttons < 1u) & 0x78)));
  ovl02_panel_mode = 20;
  return result;
have_stock:
  if (ovl02_ds_0890_word == 0) goto check_mode;
  if (scored_unit_count != 0) goto check_mode;
  display_and_wait(1);
  (ovl02_dispatch_append_indexed_message(5));
  (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[cargo]));
  truncate_overlay_string_tail();
  ovl02_print_far_text_twice((uint8_t far *)ovl02_str_0cc0);
  /* @casm pad=nop */ goto show_text;
check_mode:
  /* @casm branch=near */ if (do_transfer == 0) goto clear_result;
  value = (/* @casm order=rtl */ calc_colony_slot_score(unit, cargo, &amount));
  if (/* @casm form=or */ value != 0) goto have_score;
  display_and_wait(1);
  (ovl02_dispatch_append_indexed_message(4));
  (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[cargo]));
  truncate_overlay_string_tail();
  ovl02_print_far_text_twice((uint8_t far *)ovl02_str_0cc2);
  (ovl02_dispatch_show_timed_text(3, 120, 0));
  /* @casm pad=nop */ return result;
have_score:
  value = amount;
  if (value > 100) {
    value = 100;
  }
  amount = value;
  cargo_off = (uint16_t)(cargo << 1);
  colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
  value = *(int16_t *)(colony + cargo_off + 0x9a);
  if (value > amount) {
    value = amount;
  }
  amount = value;
  if (ask_amount == 0) goto transfer;
  (/* @casm order=rtl */ draw_related_18628(0, *(int16_t *)((uint8_t *)ovl02_notice_text_ids + cargo_off)));
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(1, /* @casm form=shift-add */ ovl02_warehouse_type_names[utw].name_id));
  }
  report_tile_coordinate(0, (int32_t)amount);
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ovl02_str_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *file = ovl02_str_howmuch1_0cc4;
    value = ovl02_ask_capacity_amount(section, file, amount);
  }
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto done;
  value = clamp_value(ovl02_ds_9cc8_word, value, amount);
  clamped = value;
  if (value > amount) {
    value = amount;
  }
  amount = value;
  /* @casm branch=near */ if (/* @casm form=or */ value <= 0) goto done;
transfer:
  transferred = transfer_cargo_to_unit(unit, cargo, value);
  display_and_wait(1);
  format_and_print_int(nibble_table_base);
  (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[cargo]));
  (ovl02_dispatch_append_indexed_message(2));
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ call_chain_0062_020E(/* @casm form=shift-add */ ovl02_warehouse_type_names[utw].name_id));
  }
  (ovl02_dispatch_show_timed_text(1, 120, 0));
  if (ovl02_ds_0890_word != 0) {
    (ovl02_call_poll_colony_census_deadline());
  }
clear_result:
  result = 0;
done:
  return result;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x4DA6 seg=0x0000 size=582 cc=far-caller save-regs=si locals="int16_t limit, int16_t reserved_04, int16_t result, int16_t moved, int16_t leftover, int16_t slot_pos, int16_t clamped" label=ovl_02_thunk_1594 */
int16_t ovl02_handle_warehouse_capacity_notice(int16_t unit, int16_t cargo, int16_t ask_amount) {
  /* @casm frame=enter save=si */
  int16_t limit;
  int16_t reserved_04;
  int16_t result;
  int16_t moved;
  int16_t leftover;
  int16_t slot_pos;
  int16_t clamped;
  /* @casm loc=ax */ int16_t value;
  /* @casm loc=bx */ uint8_t *colony;
  /* @casm loc=si */ uint16_t cargo_off;
  result = 1;
  leftover = 0;
  value = find_scored_unit_by_id(unit, cargo);
  slot_pos = value;
  if (/* @casm form=or */ value >= 0) goto have_slot;
  /* @casm branch=near */ if (ovl02_ds_0890_word == 0) goto done;
  display_and_wait(1);
  (ovl02_dispatch_append_indexed_message(9));
  (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[cargo]));
  (ovl02_dispatch_append_indexed_message(10));
  (ovl02_dispatch_show_timed_text(3, 120, 0));
  return result;
have_slot:
  /* @casm branch=near */ if (ask_amount == 0) goto check_capacity;
  (/* @casm order=rtl */ draw_related_18628(0, ovl02_notice_text_ids[cargo]));
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(1, /* @casm form=shift-add */ ovl02_warehouse_type_names[utw].name_id));
  }
  value = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  ovl_23_thunk_0416(2, dos_make_far_ptr(dos_get_ds(), value));
  report_tile_coordinate(0, (int32_t)nibble_table_base);
  {
    /* @casm loc=bx form=lea */ uint8_t *section = ovl02_str_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *file = ovl02_str_howmuch2_0ccd;
    value = ovl02_ask_capacity_amount(section, file, nibble_table_base);
  }
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto done;
  clamped = clamp_value(ovl02_ds_9cc8_word, value, nibble_table_base);
  value = nibble_table_base;
  value -= clamped;
  leftover = value;
  value = clamped;
  if (value > nibble_table_base) {
    value = nibble_table_base;
  }
  nibble_table_base = value;
  /* @casm branch=near */ if (clamped <= 0) goto done;
check_capacity:
  limit = get_difficulty_multiplier();
  cargo_off = (uint16_t)(cargo << 1);
  colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
  value = *(int16_t *)(colony + cargo_off + 0x9a);
  value += nibble_table_base;
  if (value <= limit) goto transfer;
  if (cargo == 0) goto transfer;
  if (ovl02_ds_0890_word == 0) goto transfer;
  {
    /* @casm loc=ax form=lea */ uint16_t name_off = (uint16_t)(uintptr_t)colony + 2;
    ovl_23_thunk_0416(0, dos_make_far_ptr(dos_get_ds(), name_off));
  }
  (/* @casm order=rtl */ draw_related_18628(1, *(int16_t *)((uint8_t *)ovl02_notice_text_ids + cargo_off)));
  colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
  report_tile_coordinate(0, (int32_t)*(int16_t *)(colony + cargo_off + 0x9a));
  report_tile_coordinate(1, (int32_t)limit);
  report_tile_coordinate(2, (int32_t)nibble_table_base);
  value = advance_turn_inner_18842(ovl02_data_0cd6, 5);
  /* @casm branch=near */ if (value != 2) goto done;
transfer:
  value = nibble_table_base;
  moved = value;
  sorted_list_reindex(unit, slot_pos);
  value = moved;
  cargo_off = (uint16_t)(cargo << 1);
  colony = (uint8_t *)(uintptr_t)ovl02_selected_colony_offset;
  *(int16_t *)(colony + cargo_off + 0x9a) += value;
  distribute_cargo_to_unit(unit, cargo, leftover);
  value = moved;
  nibble_table_base = value;
  display_and_wait(1);
  format_and_print_int(nibble_table_base);
  (/* @casm order=rtl */ call_chain_0062_020E(*(int16_t *)((uint8_t *)ovl02_notice_text_ids + cargo_off)));
  (ovl02_dispatch_append_indexed_message(2));
  value = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  ovl02_print_far_text_twice(dos_make_far_ptr(dos_get_ds(), value));
  (ovl02_dispatch_show_timed_text(1, 120, 0));
  if (ovl02_ds_0890_word != 0) {
    (ovl02_call_poll_colony_census_deadline());
  }
  result = 0;
done:
  return result;
}
/* @casm-func addr=0x4FEC seg=0x0000 size=512 cc=far-caller locals="int16_t amount, int16_t result, int16_t clamped, int16_t sorted_pos" label=ovl_02_thunk_1720 */
int16_t ovl02_distribute_colony_cargo(int16_t source_unit, int16_t target_unit, int16_t cargo_base, int16_t ask_amount) {
  /* @casm frame=enter save=none */
  int16_t amount;
  int16_t result;
  int16_t clamped;
  int16_t sorted_pos;
  /* @casm loc=ax */ int16_t value;
  result = 1;
  sorted_pos = get_sorted_pos(source_unit, cargo_base);
  value = (/* @casm order=rtl */ calc_colony_slot_score(target_unit, sorted_pos, &amount));
  if (/* @casm form=or */ value != 0) goto have_score;
  (/* @casm order=rtl form=shared-call */ ovl02_dispatch_show_colony_message(4, 120, value));
fail_return:
  /* @casm pad=nop */ return result;
have_score:
  value = amount;
  if (value > 100) {
    value = 100;
  }
  amount = value;
  if ((int16_t)get_nibble(source_unit, cargo_base) <= amount) {
    amount = get_nibble(source_unit, cargo_base);
  }
  /* @casm branch=near */ if (ask_amount == 0) goto reindex;
  {
    /* @casm loc=bx */ int16_t pos = get_sorted_pos(source_unit, cargo_base);
    sorted_pos = pos;
    (/* @casm order=rtl */ draw_related_18628(0, ovl02_notice_text_ids[pos]));
  }
  {
    /* @casm loc=bx form=imul */ int16_t rec = source_unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(1, /* @casm form=shift-add */ ovl02_unit_type_names[utw].name_id));
  }
  {
    /* @casm loc=bx form=imul */ int16_t rec = target_unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ draw_related_18628(2, /* @casm form=shift-add */ ovl02_unit_type_names[utw].name_id));
  }
  report_tile_coordinate(0, (int32_t)amount);
  value = (/* @casm form=lea */ ovl02_ask_amount_dialog(ovl02_str_game_087c, ovl02_str_howmuch3_0ce4, amount));
  /* @casm branch=near */ if (/* @casm form=or */ value != 0) goto done;
  clamped = clamp_value(ovl02_ds_9cc8_word, value, amount);
  value = amount;
  if (value > clamped) {
    value = clamped;
  }
  amount = value;
  /* @casm branch=near */ if (/* @casm form=or */ value <= 0) goto done;
reindex:
  value = sorted_list_reindex(source_unit, cargo_base);
  sorted_pos = value;
  if (/* @casm form=or */ value >= 0) goto transfer;
  (/* @casm order=rtl form=shared-call */ ovl02_dispatch_show_colony_message(11, 120, 0));
  /* @casm pad=nop */ goto fail_return;
transfer:
  value = nibble_table_base;
  if (amount < value) {
    value -= amount;
    distribute_cargo_to_unit(source_unit, sorted_pos, value);
    value = amount;
    nibble_table_base = value;
  }
  distribute_cargo_to_unit(target_unit, sorted_pos, value);
  {
    /* @casm loc=bx form=imul */ int16_t rec = target_unit * 28;
    if (ovl02_unit_order_314c[rec] != 2) ovl02_unit_order_314c[rec] = 0;
  }
  display_and_wait(1);
  format_and_print_int(nibble_table_base);
  {
    /* @casm loc=bx */ int16_t pos = sorted_pos;
    (/* @casm order=rtl */ call_chain_0062_020E(ovl02_notice_text_ids[pos]));
  }
  (ovl02_dispatch_append_indexed_message(2));
  {
    /* @casm loc=bx form=imul */ int16_t rec = target_unit * 28;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    (/* @casm order=rtl */ call_chain_0062_020E(/* @casm form=shift-add */ ovl02_unit_type_names[utw].name_id));
  }
  (ovl02_dispatch_show_timed_text(1, 120, 0));
  (ovl02_call_poll_colony_census_deadline());
  result = 0;
done:
  return result;
}
/* @casm-func addr=0x51EC seg=0x0000 size=674 cc=far-caller save-regs=di,si locals="uint8_t buf[80], int16_t pos, int16_t choice, uint32_t dialog, int16_t text_ptr, int16_t enabled, int16_t index, int16_t unit, int32_t amount" label=ovl_02_thunk_17C8 */
void ovl02_show_ship_options(void) {
  /* @casm frame=enter save=di,si */
  uint8_t buf[80];
  /* @casm init=uninit */ int16_t pos;
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ struct Ovl02UnitOptionsDialog __far *dialog;
  /* @casm init=uninit */ int16_t text_ptr;
  /* @casm init=uninit */ int16_t enabled;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t unit;
  /* @casm init=uninit */ int32_t amount;
  /* @casm loc=si */ int16_t unit_off;
  /* @casm loc=di */ uint8_t *type_ptr;
  /* @casm loc=ax init=uninit */ int16_t value;
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02UnitOptionsDialog __far *)dos_make_far_ptr(z, z)));
  }
  {
    /* @casm loc=ax */ int16_t found = find_nth_unit_at_colony(production_cache_scratch_a);
    unit = found;
    /* @casm branch=near */ if (/* @casm form=or */ found < 0) goto done;
  }
  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {
    active_unit = unit;
  }
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    /* @casm loc=ax form=lea */ uint8_t *tp = &colony_owner_index[rec];
    /* @casm loc=si */ uint8_t *tps = tp;
    /* @casm loc=cx */ int16_t rec_copy = rec;
    /* @casm loc=bl */ uint8_t ut = *tps;
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    /* @casm loc=dx */ uint16_t ut_once = utw;
    utw <<= 1;
    utw += ut_once;
    utw <<= 1;
    utw += ut_once;
    utw <<= 1;
    type_ptr = tps;
    unit_off = rec_copy;
    (/* @casm order=rtl stage=after-push */ draw_related_18628(0, *(int16_t *)((uint8_t *)ovl02_unit_type_names + utw)));
  }
  buf[0] = 0;
  if (*type_ptr == 10) {
    {
      /* @casm loc=ax */ uint16_t cargo = (uint8_t)unit_field_15[unit_off];
      /* @casm loc=cx */ uint16_t hundred = 100;
      amount = (int32_t)((uint32_t)cargo * (uint32_t)hundred);
    }
    ovl_dispatch_50(buf);
    ovl_dispatch_5E(buf);
    ovl02_append_treasury_text((uint8_t __far *)buf, amount);
    ovl_dispatch_60(buf);
  }
  ovl_23_thunk_0416(1, (uint8_t __far *)buf);
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = ovl02_str_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *key = ovl02_str_colonyunit_0ced;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct Ovl02UnitOptionsDialog __far *dlg = ovl02_uo_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto done;
  }
have_dialog:
  dialog->flags |= 3;
  {
    /* @casm loc=ax */ int16_t status = ovl02_uo_open_resource(ovl02_str_game_087c, ovl02_str_shipoptions_0cf8);
    /* @casm branch=near */ if (/* @casm form=or */ status != 0) goto done;
    (/* @casm order=rtl */ ovl02_uo_add_sprite(dialog, ovl02_ds_083e_word, ovl02_ds_0840_word, unit, status, status, status));
  }
  index = 1;
  /* @casm branch=near */ goto loop_test;
case_1:
  if (production_cache_scratch_a > 0) goto set_one;
set_zero:
  /* @casm form=sub-zero */ value = 0;
store:
  enabled = value;
  goto check_enabled;
case_2:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    value = -(int16_t)(ovl02_unit_order_314c[rec] < 1);
    /* @casm form=inc */ ++value;
    goto store;
  }
case_3:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    if (ovl02_unit_order_314c[rec] == 1) goto set_zero;
  }
set_one:
  value = 1;
  goto store;
case_4:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    if (ovl02_unit_order_314c[rec] == 5) goto clear_enabled;
    if (ovl02_unit_order_314c[rec] == 6) goto clear_enabled;
    if (colony_owner_index[rec] == 12) goto clear_enabled;
  }
case_6:
  enabled = 1;
  goto check_enabled;
clear_enabled:
  enabled = 0;
  /* @casm pad=nop */ goto check_enabled;
case_5:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    value = (uint8_t)sorted_list_count[rec];
    goto store;
  }
dispatch:
  /* @casm switch=dense */
  switch (value) {
    case 1: goto case_1;
    case 2: goto case_2;
    case 3: goto case_3;
    case 4: goto case_4;
    case 5: goto case_5;
    case 6: goto case_6;
    default: goto check_enabled;
  }
check_enabled:
  if (enabled != 0) {
    (/* @casm order=rtl */ ovl02_uo_add_item(dialog, (uint8_t __far *)buf, index));
  }
  /* @casm form=inc */ ++index;
loop_test:
  if (index > 6) goto run_dialog;
  (/* @casm order=rtl */ ovl02_uo_copy_option_text((uint8_t *)(uintptr_t)(text_ptr = (int16_t)(uintptr_t)ovl02_uo_read_option_line()), buf));
  value = index;
  /* @casm pad=nop */ goto dispatch;
run_dialog:
  choice = ovl02_uo_run_dialog(dialog);
  ovl02_uo_free_dialog(dialog);
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02UnitOptionsDialog __far *)dos_make_far_ptr(z, z)));
  }
  /* @casm branch=near */ if (choice < 1) goto done;
  /* @casm branch=near */ if (choice >= 6) goto done;
  value = choice;
  goto dispatch2;
act_1:
  place_unit_at_own_coords(unit);
  colony_iteration_cursor = unit;
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    production_cache_scratch_b = z;
    production_cache_scratch_a = z;
  }
  /* @casm pad=nop */ goto done;
act_2:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    ovl02_unit_order_314c[rec] = 0;
  }
  /* @casm pad=nop */ goto done;
act_3:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    ovl02_unit_order_314c[rec] = 1;
  }
  /* @casm pad=nop */ goto done;
act_4:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    ovl02_unit_order_314c[rec] = 5;
  }
  /* @casm pad=nop */ goto done;
act_5:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    if (sorted_list_count[rec] == 0) goto done;
  }
  value = (/* @casm order=rtl */ ovl02_call_handle_warehouse_capacity_notice(unit, (pos = get_sorted_pos(unit, 0)), 0));
  value |= (int16_t)value;
  goto chain_last;
dispatch2:
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto act_1;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto act_2;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto act_3;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto act_4;
  /* @casm form=dec */ --value;
chain_last:
  if (/* @casm flags=reuse */ value == 0) goto act_5;
done:
  if (/* @casm form=or */ dialog != 0) {
    ovl02_uo_free_dialog(dialog);
  }
  return;
}

/* --- Ship selection and cargo interaction --- */

/* @casm-func addr=0x548E seg=0x0000 size=331 cc=far-caller locals="int16_t source_unit, int16_t target_unit, int16_t reserved_06, int16_t is_upper_row, int16_t target_index" label=ovl_02_thunk_1714 */
void ovl02_select_colony_ship(void) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t source_unit;
  /* @casm init=uninit */ int16_t target_unit;
  /* @casm init=uninit */ int16_t reserved_06;
  /* @casm init=uninit */ int16_t is_upper_row;
  /* @casm init=uninit */ int16_t target_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=bx init=uninit */ int16_t record_offset;

  if (mouse_y >= 0x93) goto lower_row;
  is_upper_row = 1;
  /* @casm pad=nop */ goto have_row;
lower_row:
  is_upper_row = 0;
have_row:
  if (is_upper_row == 0) {
    value = /* @casm order=rtl */ clamp_value(mouse_x - 0x82, 0, 71);
    count = 18;
    value = value / count;
  } else {
    value = /* @casm order=rtl */ clamp_value(mouse_x - 0x7c, 0, 78);
    /* @casm form=inc */ ++value;
    count = 5;
    value = value / count;
    value += 4;
  }
  target_index = value;
  value = scored_unit_count;
  /* @casm form=dec */ --value;
  if (value > target_index) {
    value = target_index;
  }
  target_index = value;
  if (ovl02_panel_mode != 7) goto not_cargo_mode;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  if (ovl02_ds_a88c_byte == 0) {
    source_unit = find_nth_unit_at_colony(production_cache_scratch_a);
    target_unit = find_nth_unit_at_colony(target_index);
    value = read_keyboard_shift_state();
    (/* @casm form=shared-call order=rtl */ ovl02_call_distribute_colony_cargo(source_unit, target_unit, (uint8_t)ovl02_ds_a88f_byte, value));
  } else {
    source_unit = find_nth_unit_at_colony(value);
    value = read_keyboard_shift_state();
    (/* @casm form=shared-call order=rtl */ ovl02_call_show_colony_slot_score(source_unit, (uint8_t)ovl02_ds_a88d_byte, 1, value));
  }
  return;
not_cargo_mode:
  if (mouse_new_press != 0) {
    ovl02_ds_0d04_word = production_cache_scratch_a;
  }
  if (mouse_any_event != 0) {
    ovl02_ds_032e_word = 2;
    value = target_index;
    production_cache_scratch_b = value;
    production_cache_scratch_a = value;
    (ovl02_call_poll_colony_census_deadline());
  }
  if (mouse_click_event == 0) goto done;
  if (mouse_button_selector != 0) goto right_click;
  value = production_cache_scratch_a;
  if (/* @casm form=dir-rm */ ovl02_ds_0d04_word != value) goto done;
  (ovl02_call_show_ship_options());
  return;
right_click:
  if (scored_unit_count != 0) {
    value = find_nth_unit_at_colony(production_cache_scratch_a);
    record_offset = value * 0x1c;
    value = (uint8_t)(colony_owner_index[record_offset]);
    ovl_22_thunk_1942__far_191F_0942(value);
    (ovl02_call_show_and_refresh_colony_panel());
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x55DA seg=0x0000 size=243 cc=far-caller save-regs=si locals="int16_t reserved_02, int16_t cargo_slot, int16_t target_slot, int16_t unit_index" label=ovl_02_thunk_1858 */
void ovl02_select_colony_cargo_quantity(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t cargo_slot;
  /* @casm init=uninit */ int16_t target_slot;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=si init=uninit */ int16_t saved_offset;

  /* @casm branch=near */ if (scored_unit_count == 0) goto done;
  value = /* @casm order=rtl */ clamp_value(mouse_x - 0x7f, 0, 71);
  count = 12;
  value = value / count;
  cargo_slot = value;
  saved_offset = value;
  value = /* @casm order=rtl */ find_nth_unit_at_colony(ovl02_word_033e);
  unit_index = value;
  value = get_sorted_pos(value, saved_offset);
  target_slot = value;
  if (ovl02_panel_mode != 7) goto check_cargo_press;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (ovl02_ds_a88c_byte != 1) goto done;
  {
    /* @casm loc=ax */ int16_t shift = read_keyboard_shift_state();
    (/* @casm form=keep-sp order=rtl */ ovl02_call_show_colony_slot_score(unit_index, (uint8_t)ovl02_ds_a88d_byte, 1, shift));
  }
  /* @casm pad=nop */ return;
check_cargo_press:
  if (mouse_new_press == 0) goto check_cargo_click;
  if (/* @casm form=or */ value < 0) goto check_cargo_click;
  if (mouse_button_selector != 0) goto check_cargo_click;
  (ovl02_call_show_colony_indexed_notice(value, 0, 0));
  ovl02_ds_a88c_byte = 0;
  {
    /* @casm loc=al */ uint8_t b6 = (uint8_t)target_slot;
    ovl02_ds_a88d_byte = b6;
  }
  {
    /* @casm loc=al */ uint8_t b4 = (uint8_t)cargo_slot;
    ovl02_ds_a88f_byte = b4;
  }
  {
    /* @casm loc=al */ uint8_t nib = (uint8_t)get_nibble(unit_index, cargo_slot);
    ovl02_ds_a88e_byte = nib;
    value = nib;
  }
  (ovl02_call_draw_colony_sprite_shadow(target_slot, value));
check_cargo_click:
  if (mouse_click_event == 0) goto done;
  if (target_slot < 0) goto done;
  if (mouse_button_selector != 0) {
    ovl_22_thunk_1934__far_191F_0934(target_slot);
    (ovl02_call_show_and_refresh_colony_panel());
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x56CE seg=0x0000 size=119 cc=far-caller locals="uint8_t hit_local" label=ovl_02_thunk_1588 */
void ovl02_hit_test_colony_rect(void) {
  /* @casm frame=enter save=none */
  uint8_t hit_local;
  if (mouse_any_event == 0) goto check_rect;
  if (ovl02_ds_032e_word != 2) {
    ovl02_ds_032e_word = 2;
    (ovl02_call_poll_colony_census_deadline());
  }
check_rect:
  if (/* @casm form=or */ check_rect_contains_07E8(127, 0xa5, 72, 22) == 0) goto not_in_rect;
  hit_local = 1;
  /* @casm pad=nop */ goto check_press;
not_in_rect:
  hit_local = 0;
check_press:
  if (mouse_new_press != 0) goto store_choice;
  if (ovl02_panel_mode != 7) goto load_choice;
store_choice: ;
  /* @casm loc=al */ uint8_t hit = hit_local;
  ovl02_ds_a88b_byte = hit;
load_choice: ;
  /* @casm loc=ax */ int16_t choice = (uint8_t)ovl02_ds_a88b_byte;
  /* @casm pad=nop */ goto dispatch;
case_0:
  (ovl02_call_select_colony_ship());
  return;
case_1: ;
  /* @casm loc=al */ uint8_t cur_hit = hit_local;
  if (/* @casm form=dir-rm */ ovl02_ds_a88b_byte != cur_hit) goto done;
  (ovl02_call_select_colony_cargo_quantity());
  /* @casm pad=nop */ return;
dispatch:
  if (/* @casm form=or */ choice == 0) goto case_0;
  /* @casm form=dec */ --choice;
  if (/* @casm flags=reuse */ choice == 0) goto case_1;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x5746 seg=0x0000 size=602 cc=far-caller save-regs=si locals="uint8_t buf[80], int16_t choice, uint32_t dialog, int16_t text_ptr, int16_t enabled, int16_t index, int16_t profession, int16_t unit" label=ovl_02_thunk_16B4 */
void ovl02_show_unit_options(void) {
  /* @casm frame=enter save=si */
  uint8_t buf[80];
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ struct Ovl02UnitOptionsDialog __far *dialog;
  /* @casm init=uninit */ int16_t text_ptr;
  /* @casm init=uninit */ int16_t enabled;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t profession;
  /* @casm init=uninit */ int16_t unit;
  /* @casm loc=si */ int16_t unit_off;
  /* @casm loc=ax init=uninit */ int16_t value;
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02UnitOptionsDialog __far *)dos_make_far_ptr(z, z)));
  }
  {
    /* @casm loc=ax */ int16_t found = find_nth_cargo_unit_in_chain(colony_iteration_cursor, census_threshold);
    unit = found;
    /* @casm branch=near */ if (/* @casm form=or */ found < 0) goto done;
  }
  if (/* @casm form=or */ check_unit_can_be_damaged() != 0) {
    active_unit = unit;
  }
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    /* @casm loc=ax */ int16_t rec_copy = rec;
    /* @casm loc=bl */ uint8_t ut = colony_owner_index[rec];
    /* @casm loc=bx form=sub-zero */ uint16_t utw = ut;
    /* @casm loc=cx */ uint16_t ut_once = utw;
    utw <<= 1;
    utw += ut_once;
    utw <<= 1;
    utw += ut_once;
    utw <<= 1;
    unit_off = rec_copy;
    (/* @casm order=rtl stage=after-push */ draw_related_18628(0, *(int16_t *)((uint8_t *)ovl02_unit_type_names + utw)));
  }
  buf[0] = 0;
  if (/* @casm form=or */ colony_owner_is_alive(unit) == 0) goto have_name;
  {
    /* @casm loc=ax */ int16_t prof = (int8_t)unit_field_15[unit_off];
    profession = prof;
    if (prof == 28) goto have_name;
  }
  ovl_dispatch_50(buf);
  ovl_dispatch_5E(buf);
  {
    /* @casm loc=ax */ int16_t prof = (int8_t)unit_field_15[unit_off];
    /* @casm loc=bx */ int16_t pi = prof;
    pi <<= 3;
    (/* @casm order=rtl */ ovl02_append_formatted_unit_type(buf, *(int16_t *)(ovl02_profession_fmt_8ea4 + pi)));
  }
  ovl_dispatch_60(buf);
have_name:
  ovl_23_thunk_0416(1, (uint8_t __far *)buf);
  {
    /* @casm loc=bx form=lea */ uint8_t *sec = ovl02_str_game_087c;
    /* @casm loc=ax form=lea */ uint8_t *key = ovl02_str_colonyunit_0d06;
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    struct Ovl02UnitOptionsDialog __far *dlg = ovl02_uo_open_dialog(sec, key, zero);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto done;
  }
have_dialog:
  dialog->flags |= 3;
  {
    /* @casm loc=ax */ int16_t status = ovl02_uo_open_resource(ovl02_str_game_087c, ovl02_str_unitoptions_0d11);
    /* @casm branch=near */ if (/* @casm form=or */ status != 0) goto done;
    (/* @casm order=rtl */ ovl02_uo_add_sprite(dialog, ovl02_ds_083e_word, ovl02_ds_0840_word, unit, status, status, status));
  }
  index = 1;
  /* @casm pad=nop */ goto loop_test;
case_1:
  {
    /* @casm loc=ax */ int16_t cursor = colony_iteration_cursor;
    if (/* @casm form=dir-rm */ unit != cursor) goto set_one;
  }
set_zero:
  /* @casm form=sub-zero */ value = 0;
store:
  enabled = value;
check_enabled:
  if (enabled != 0) {
    (/* @casm order=rtl */ ovl02_uo_add_item(dialog, (uint8_t __far *)buf, index));
  }
  /* @casm form=inc */ ++index;
loop_test:
  if (index > 5) goto run_dialog;
  (/* @casm order=rtl */ ovl02_uo_copy_option_text((uint8_t *)(uintptr_t)(text_ptr = (int16_t)(uintptr_t)ovl02_uo_read_option_line()), buf));
  {
    /* @casm loc=ax */ int16_t sel = index;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto case_1;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto case_2;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto case_3;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto case_4;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto case_5;
    /* @casm pad=nop */ goto check_enabled;
  }
case_2:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    value = -(int16_t)(ovl02_unit_order_314c[rec] < 1);
    /* @casm form=inc */ ++value;
    goto store;
  }
case_3:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    if (ovl02_unit_order_314c[rec] == 1) goto set_zero;
  }
set_one:
  value = 1;
  goto store;
case_4:
  {
    /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
    if (ovl02_unit_order_314c[rec] == 5) goto clear_enabled;
    if (ovl02_unit_order_314c[rec] == 6) goto clear_enabled;
  }
case_5:
  enabled = 1;
  /* @casm branch=near */ goto check_enabled;
clear_enabled:
  enabled = 0;
  /* @casm branch=near */ goto check_enabled;
run_dialog:
  choice = ovl02_uo_run_dialog(dialog);
  ovl02_uo_free_dialog(dialog);
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02UnitOptionsDialog __far *)dos_make_far_ptr(z, z)));
  }
  if (choice < 1) goto done;
  if (choice >= 5) goto done;
  {
    /* @casm loc=ax */ int16_t action = choice;
    goto dispatch;
act_1:
    place_unit_at_own_coords(unit);
    colony_iteration_cursor = unit;
    census_threshold = 0;
    /* @casm pad=nop */ goto done;
act_2:
    {
      /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
      ovl02_unit_order_314c[rec] = 0;
    }
    /* @casm pad=nop */ goto done;
act_3:
    {
      /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
      ovl02_unit_order_314c[rec] = 1;
    }
    /* @casm pad=nop */ goto done;
act_4:
    {
      /* @casm loc=bx form=imul */ int16_t rec = unit * 28;
      ovl02_unit_order_314c[rec] = 5;
    }
    decode_sound_flags(88);
    /* @casm pad=nop */ goto done;
dispatch:
    /* @casm form=dec */ --action;
    if (/* @casm flags=reuse */ action == 0) goto act_1;
    /* @casm form=dec */ --action;
    if (/* @casm flags=reuse */ action == 0) goto act_2;
    /* @casm form=dec */ --action;
    if (/* @casm flags=reuse */ action == 0) goto act_3;
    /* @casm form=dec */ --action;
    if (/* @casm flags=reuse */ action == 0) goto act_4;
  }
done:
  if (/* @casm form=or */ dialog != 0) {
    ovl02_uo_free_dialog(dialog);
  }
  return;
}
/* @casm-func addr=0x59A0 seg=0x0000 size=199 cc=far-caller locals="int16_t reserved_02, int16_t cargo_row, int16_t reserved_06, int16_t unit_index" label=ovl_02_thunk_1528 */
void ovl02_select_cargo_unit(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t cargo_row;
  /* @casm init=uninit */ int16_t unit_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;

  if (mouse_y < 0x9e) goto check_lower_cargo_row;
  value = /* @casm order=rtl */ clamp_value(mouse_x - 0xd5, (cargo_row = 0), 89);
  count = 18;
  value = value / count;
  /* @casm pad=nop */ goto clamp_cargo_index;
check_lower_cargo_row:
  if (mouse_y < 0x98) goto select_lower_cargo_row;
  cargo_row = 1;
  /* @casm pad=nop */ goto calculate_cargo_index;
select_lower_cargo_row:
  cargo_row = 2;
calculate_cargo_index:
  value = /* @casm order=rtl */ clamp_value(mouse_x - 0xd5, 0, 83);
  /* @casm form=inc */ ++value;
  count = 5;
  value = value / count;
  count = cargo_row * 0x11;
  value += count;
  value -= 12;
clamp_cargo_index:
  unit_index = value;
  value = census_flag_c;
  /* @casm form=dec */ --value;
  if (value > unit_index) {
    value = unit_index;
  }
  if (mouse_any_event == 0) goto done;
  ovl02_ds_032e_word = 3;
  census_threshold = value;
  if (mouse_click_event == 0) goto refresh_cargo_display;
  if (mouse_button_selector != 0) goto update_cargo_selection;
  (ovl02_call_show_unit_options());
  /* @casm pad=nop */ goto refresh_cargo_display;
update_cargo_selection:
  if (census_alive_count != 0) {
    value = colony_iteration_cursor;
    other_value = census_threshold;
    value = find_nth_cargo_unit_in_chain(value, other_value);
    record_offset = value * 0x1c;
    value = (uint8_t)(colony_owner_index[record_offset]);
    ovl_22_thunk_1942__far_191F_0942(value);
    (ovl02_call_show_and_refresh_colony_panel());
  }
refresh_cargo_display:
  (ovl02_call_refresh_colony_census_deadlines());
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* Tail-call view of ovl_23_thunk_1176 (really cdecl far-caller): both call sites
 * sit directly before LEAVE, which discards the 10 argument bytes, so the
 * original omits `add sp`. Declared far-callee only to model that elided cleanup
 * (CASM gap: form=shared-call and form=reset-sp cannot both attach to one call). */

/* --- Build-item details, construction choices, and purchases --- */

/* @casm-func addr=0x5A68 seg=0x0000 size=361 cc=far-caller locals="int16_t tools_cost, int16_t missing_hammers, uint8_t unit_text[80], int16_t unit_category, int16_t hammer_cost, int16_t dialog_item" label=ovl_02_thunk_1690 */
void ovl02_format_cargo_unit_details(uint8_t far *dialog, int16_t unit_type) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t tools_cost;
  /* @casm init=uninit */ int16_t missing_hammers;
  uint8_t unit_text[80];
  /* @casm init=uninit */ int16_t unit_category;
  /* @casm init=uninit */ int16_t hammer_cost;
  /* @casm init=uninit */ int16_t dialog_item;
  /* @casm loc=ax */ int16_t value = unit_type;

  /* @casm form=inc */ ++value;
  /* @casm form=inc */ ++value;
  dialog_item = value;
  if (unit_type != -1) goto known;
  (/* @casm form=shared-call order=rtl */ ovl02_show_dialog_text_tail(dialog, find_nth_string_in_buf(ovl02_word_93a8), value));
  /* @casm pad=nop */ return;
known:
  {
    unit_category = classify_unit_type(unit_type, 0);
    hammer_cost = get_unit_cost_and_moves(unit_type, &tools_cost);
    (/* @casm order=rtl */ crt_far_strcpy((void far *)unit_text, ovl02_get_unit_name_call(unit_type)));
    crt_strupr(unit_text);
    ovl_dispatch_50(unit_text);
    crt_strcat(unit_text, ovl02_str_separator_0d1d);
    ovl_dispatch_5E(unit_text);
    value = hammer_cost;
    {
      /* @casm loc=bx */ struct Colony *colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
      value -= (int16_t)colony->hammers;
      if (value >= 0) goto have_cost;
      value -= value;
    }
  have_cost:
    missing_hammers = value;
    if (unit_category != 1) goto not_special;
    if (/* @casm form=or */ get_colony_flag_bit_cur(unit_type) == 0) goto not_special;
    ovl02_append_formatted_unit_type(unit_text, ovl02_word_2eb8);
    tools_cost = 0;
    /* @casm pad=nop */ goto finish;
  not_special:
    append_int_to_buf((void far *)unit_text, missing_hammers);
    ovl_dispatch_50(unit_text);
    ovl02_append_formatted_unit_type(unit_text, ovl02_word_97e0);
  finish:
    ovl_dispatch_60(unit_text);
    if (tools_cost != 0) {
      ovl_dispatch_5E(unit_text);
      append_int_to_buf((void far *)unit_text, tools_cost);
      ovl_dispatch_50(unit_text);
      ovl02_append_formatted_unit_type(unit_text, ovl02_word_97dc);
      ovl_dispatch_60(unit_text);
    }
    (/* @casm form=shared-call order=rtl */ ovl02_show_dialog_text_tail(dialog, (void far *)unit_text, dialog_item));
  }
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x5BD2 seg=0x0000 size=625 cc=far-caller locals="int16_t page, int16_t choice, int16_t has_current, int16_t page_limit, uint32_t dialog, int16_t kind, int16_t again, int16_t total, int16_t per_page, int16_t font_hi, int16_t font_lo, int16_t index, int16_t first, int16_t build_id" label=ovl_02_thunk_172C */
void ovl02_choose_colony_build_item(void) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t page;
  /* @casm init=uninit */ int16_t choice;
  /* @casm init=uninit */ int16_t has_current;
  /* @casm init=uninit */ int16_t page_limit;
  /* @casm init=uninit */ struct Ovl02BuildChoiceDialog __far *dialog;
  /* @casm init=uninit */ int16_t kind;
  /* @casm init=uninit */ int16_t again;
  /* @casm init=uninit */ int16_t total;
  /* @casm init=uninit */ int16_t per_page;
  /* @casm init=uninit */ int16_t font_hi;
  /* @casm init=uninit */ int16_t font_lo;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit */ int16_t first;
  /* @casm init=uninit */ int16_t build_id;
  /* @casm loc=ax init=uninit */ int16_t cur;
  {
    /* @casm loc=ax */ int16_t one = 1;
    page_limit = one;
    again = one;
  }
  has_current = 0;
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02BuildChoiceDialog __far *)dos_make_far_ptr(z, z)));
  }
  {
    /* @casm loc=ax */ int16_t n = count_available_unit_types();
    total = n;
    per_page = n;
    {
      /* @casm loc=cx */ int16_t lo = ovl02_word_089e;
      /* @casm loc=dx */ int16_t hi = ovl02_word_08a0;
      font_lo = lo;
      font_hi = hi;
    }
    if (n <= 14) goto first_page;
    if (n <= 22) goto first_page;
    page_limit = 2;
    per_page = 16;
  }
first_page:
  page = 0;
restart:
  {
    struct Ovl02BuildChoiceDialog __far *dlg = ovl02_bc_create_dialog(0x800, font_lo, font_hi);
    dialog = dlg;
    if (/* @casm form=or */ dlg != 0) goto have_dialog;
    /* @casm branch=near */ goto done;
  }
have_dialog:
  dialog->flags |= 1;
  (/* @casm order=rtl */ ovl02_bc_set_title(dialog, find_nth_string_in_buf(ovl02_word_93a6)));
  if (page > 0) {
    (/* @casm order=rtl */ ovl02_bc_add_item(dialog, find_nth_string_in_buf(ovl02_word_93aa), 0x62));
  }
  first = per_page * page;
  index = 0;
  goto test_item;
next_item:
  {
    /* @casm loc=ax */ int16_t id = find_nth_active_colony(cur + first);
    build_id = id;
    if (id < -1) goto skip_item;
    (/* @casm form=far order=rtl */ ovl02_call_add_build_choice(dialog, id));
  }
  {
    /* @casm loc=bx */ struct Colony *colony = current_colony;
    /* @casm loc=ax */ int16_t current = (int8_t)colony->building_in_production;
    if (current != build_id) goto skip_item;
    /* @casm form=inc */ ++current;
    /* @casm form=inc */ ++current;
    (/* @casm order=rtl */ ovl02_bc_select_item(dialog, current));
  }
  {
    /* @casm loc=ax */ int16_t item = build_id;
    /* @casm form=inc */ ++item;
    /* @casm form=inc */ ++item;
    (/* @casm order=rtl */ ovl02_bc_set_item_state(dialog, item, 1));
  }
  has_current = 1;
skip_item:
  /* @casm form=inc */ ++index;
test_item:
  cur = index;
  if (/* @casm form=dir-rm */ per_page > cur) goto next_item;
  {
    /* @casm loc=ax */ int16_t last = page_limit;
    /* @casm form=dec */ --last;
    if (last <= page) goto check_current;
  }
  (/* @casm order=rtl */ ovl02_bc_add_item(dialog, find_nth_string_in_buf(ovl02_word_93aa), 0x63));
  if (has_current == 0) {
    (/* @casm order=rtl */ ovl02_bc_select_item(dialog, 0x65));
    (/* @casm order=rtl */ ovl02_bc_set_item_state(dialog, 0x65, 1));
    has_current = 1;
  }
check_current:
  if (has_current != 0) goto run;
  if (page != 0) {
    (/* @casm order=rtl */ ovl02_bc_select_item(dialog, 0x64));
    (/* @casm order=rtl */ ovl02_bc_set_item_state(dialog, 0x64, 1));
  }
run:
  ovl02_ds_1f66_word = 1;
  choice = ovl02_bc_run_dialog(dialog);
  if (/* @casm form=or */ dialog != 0) {
    ovl02_bc_free_dialog(dialog);
  }
  {
    /* @casm loc=ax form=sub-zero */ int16_t z = 0;
    (/* @casm order=rtl */ (dialog = (struct Ovl02BuildChoiceDialog __far *)dos_make_far_ptr(z, z)));
  }
  {
    /* @casm loc=ax */ int16_t sel = choice;
    sel -= 0x62;
    if (/* @casm flags=reuse */ sel == 0) goto prev_page;
    /* @casm form=dec */ --sel;
    if (/* @casm flags=reuse */ sel == 0) goto next_page;
  }
  again = 0;
  if (choice <= 0) goto check_again;
  if (ovl02_ds_1f68_word == 0) goto select_build;
  {
    /* @casm loc=cx */ int16_t type_id;
    /* @casm loc=ax */ int16_t k = (/* @casm order=rtl */ classify_unit_type(type_id = (/* @casm form=dec */ choice - 2), &build_id));
    kind = k;
    /* @casm form=dec */ --k;
    if (/* @casm flags=reuse */ k != 0) goto check_unit;
  }
  (/* @casm form=shared-call */ ovl_22_thunk_1902__far_191F_0902(build_id));
  /* @casm pad=nop */ goto refresh;
prev_page:
  /* @casm form=dec */ --page;
  /* @casm pad=nop */ goto check_again;
next_page:
  /* @casm form=inc */ ++page;
  /* @casm pad=nop */ goto check_again;
check_unit:
  if (kind == 2) {
    (/* @casm form=shared-call */ ovl_22_thunk_1942__far_191F_0942(build_id));
  }
refresh:
  (ovl02_call_show_and_refresh_colony_panel());
  /* @casm branch=near */ goto restart;
select_build:
  {
    /* @casm loc=al */ uint8_t picked = (uint8_t)choice;
    picked -= 2;
    {
      /* @casm loc=bx */ struct Colony *colony = current_colony;
      colony->building_in_production = picked;
      colony->production_bonus_flags &= 0x7f;
    }
  }
check_again:
  if (again == 0) goto done;
  /* @casm branch=near */ goto restart;
done:
  if (/* @casm form=or */ dialog != 0) {
    ovl02_bc_free_dialog(dialog);
  }
  (ovl02_call_poll_colony_census_deadline());
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x5E44 seg=0x0000 size=386 cc=far-caller save-regs=di,si locals="int16_t tools_cost, int16_t dialog_choice, int16_t missing_hammers, int16_t purchase_price, int16_t hammer_difference, int16_t unit_category, int16_t hammer_cost, int16_t missing_tools, int16_t unit_class" label=ovl_02_thunk_1678 */
void ovl02_show_colony_purchase_offer(void) {
  /* @casm frame=enter save=di,si */
  /* @casm init=uninit */ int16_t tools_cost;
  /* @casm init=uninit */ int16_t dialog_choice;
  /* @casm init=uninit */ int16_t missing_hammers;
  /* @casm init=uninit */ int16_t purchase_price;
  /* @casm init=uninit */ int16_t hammer_difference;
  /* @casm init=uninit */ int16_t unit_category;
  /* @casm init=uninit */ int16_t hammer_cost;
  /* @casm init=uninit */ int16_t missing_tools;
  /* @casm init=uninit */ int16_t unit_class;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ struct Colony *colony;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=si init=uninit */ int16_t price_lo;
  /* @casm loc=di init=uninit */ int16_t price_hi;

  unit_category = /* @casm order=rtl */ classify_unit_type((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production, &unit_class);
  hammer_cost = /* @casm order=rtl */ get_unit_cost_and_moves((int8_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->building_in_production, &tools_cost);
  value = tools_cost;
  colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  value -= colony->stock[14];
  if (value < 0) {
    value -= value;
  }
  missing_tools = value;
  /* @casm branch=near */ if (unit_category == 0) goto done;
  value = hammer_cost;
  value -= colony->hammers;
  if (value < 0) {
    value -= value;
  }
  missing_hammers = value;
  if (/* @casm form=or */ value > 0) goto priced;
  /* @casm branch=near */ if (missing_tools == 0) goto done;
priced:
  count = value;
  value <<= 1;
  value += count;
  value <<= 2;
  value += count;
  purchase_price = value;
  if (missing_tools != 0) {
    {
      /* @casm loc=cx form=sub-zero */ uint16_t nation = colony->nation;
      /* @casm loc=bx */ int16_t nation_offset;
      nation_offset = nation * 0x13c;
      value = ovl02_nation_field_5a_8862[nation_offset];
      value += 4;
      value *= missing_tools;
      value += purchase_price;
      purchase_price = value;
    }
  }
  colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  if (colony->hammers != 0) goto keep_price;
  purchase_price <<= 1;
keep_price:
  (/* @casm order=rtl */ crt_far_strcpy((void far *)ovl02_purchase_item_name_9cd2, ovl02_get_unit_name_call((int8_t)colony->building_in_production)));
  {
    /* @casm wide=dx:ax */ int32_t price = (int32_t)purchase_price;
    ovl02_ds_9cb0_word = (int16_t)price;
    ovl02_ds_9cb2_word = (int16_t)(price >> 16);
    colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    {
      /* @casm loc=cx form=sub-zero */ uint16_t nation = colony->nation;
      price_lo = (int16_t)price;
      price_hi = (int16_t)(price >> 16);
      {
        /* @casm wide=dx:ax */ int32_t treasury = (/* @casm order=rtl */ ovl02_get_colony_treasury_call(nation));
        ovl02_ds_9cb4_word = (int16_t)treasury;
        ovl02_ds_9cb6_word = (int16_t)(treasury >> 16);
      }
    }
  }
  colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  {
    /* @casm wide=dx:ax */ int32_t treasury = ovl02_get_colony_treasury_call((uint8_t)colony->nation);
    /* @casm loc=dx */ int16_t treasury_hi = (int16_t)(treasury >> 16);
    if (treasury_hi < price_hi) goto cannot_afford;
    if (treasury_hi > price_hi) goto can_afford;
    if ((uint16_t)(int16_t)treasury < (uint16_t)price_lo) goto cannot_afford;
  }
can_afford:
  dialog_choice = ovl02_status_text_call(ovl02_str_buyme1_0d22, 5);
  goto answered;
cannot_afford:
  ovl02_status_text_call(ovl02_str_buyme0_0d29, 5);
  dialog_choice = 0;
answered:
  if (dialog_choice != 2) goto done;
  value = hammer_cost;
  colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  value -= colony->hammers;
  hammer_difference = value;
  if (/* @casm form=or */ value > 0) {
    *(int16_t *)((uint8_t *)colony + 0x98) += value; /* Colony+0x98: untyped word just below stock[] */
  }
  value = hammer_cost;
  colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
  colony->hammers = value;
  (/* @casm order=rtl */ ovl02_colony_field_set_negated_call((uint8_t)colony->nation, (int32_t)purchase_price));
  if (tools_cost != 0) {
    value = missing_tools;
    colony = (struct Colony *)(uintptr_t)ovl02_selected_colony_offset;
    colony->stock[14] += value;
  }
  (ovl02_call_poll_colony_census_deadline());
done:
  return;
}
/* @casm-func addr=0x5FC6 seg=0x0000 size=215 cc=far-caller locals="int16_t box_x, int16_t box_y, int16_t box_width, int16_t box_height, int16_t hit_region" label=ovl_02_thunk_1780 */
int16_t ovl02_hit_test_colony_image(void) {
  /* @casm frame=enter */
  /* @casm init=uninit */ int16_t box_x;
  /* @casm init=uninit */ int16_t box_y;
  /* @casm init=uninit */ int16_t box_width;
  /* @casm init=uninit */ int16_t box_height;
  /* @casm init=uninit */ int16_t hit_region;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ int16_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t *width_ptr;

  value = ovl02_ds_0342_word;
  hit_region = value;
  ovl02_ds_0342_word = 0xffff;
  record_offset = ovl02_selected_colony_offset;
  if ((int8_t)(((struct Colony *)(uintptr_t)record_offset)->building_in_production) < 0) goto check_second;
  (/* @casm order=rtl form=far */ ovl02_call_lookup_colony_text(ovl02_word_93a2, (width_ptr = &box_width), &box_height));
  value = (/* @casm order=rtl */ check_rect_contains_07E8(box_x = 0xd8, box_y = 0x8a, box_width, box_height));
  if (/* @casm form=or */ value != 0) {
    ovl02_ds_0342_word = 0;
  }
check_second:
  (/* @casm order=rtl form=far */ ovl02_call_lookup_colony_text(ovl02_word_93a4, (width_ptr = &box_width), &box_height));
  value = (/* @casm order=rtl */ check_rect_contains_07E8(box_x = 0x10e, box_y = 0x8a, box_width, box_height));
  if (/* @casm form=or */ value != 0) {
    ovl02_ds_0342_word = 1;
  }
  value = hit_region;
  if (/* @casm form=dir-rm */ ovl02_ds_0342_word != value) goto redraw;
  if (mouse_input_changed == 0) goto check_click;
redraw:
  (ovl02_call_draw_build_panel_buttons());
  value = ovl02_restore_clip(0xd3, 0x82, 0xd3, 48, 91, 0x82);
check_click:
  if (mouse_click_event == 0) goto done;
  value = ovl02_ds_0342_word;
  /* @casm pad=nop */ goto dispatch;
case_0:
  return (ovl02_call_show_colony_purchase_offer());
case_1:
  return (ovl02_call_choose_colony_build_item());
dispatch:
  if (/* @casm form=or */ value == 0) goto case_0;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value == 0) goto case_1;
done:
  return value;
}
/* @casm-pad bytes=1 byte=0x90 */

/* --- Colony option dispatch and keyboard/mouse interaction --- */

/* @casm-func addr=0x609E seg=0x0000 size=24 cc=far-caller no-prologue label=ovl_02_thunk_14C8 */
void ovl02_toggle_colony_option(void) {
  /* @casm frame=none save=none */
  if (mouse_click_event != 0) {
    { /* @casm loc=al */ uint8_t m = (uint8_t)(-(int16_t)((uint8_t)ovl02_colony_option < 1)); ovl02_colony_option = (uint8_t)-m; }
    (ovl02_call_refresh_colony_census_deadlines());
  }
  return;
}
/* @casm-func addr=0x60B6 seg=0x0000 size=37 cc=far-caller no-prologue label=ovl_02_thunk_14F8 */
void ovl02_dispatch_colony_option(void) {
  /* @casm frame=none save=none */
  /* @casm loc=ax */ int16_t choice = (uint8_t)ovl02_message_choice;
  /* @casm pad=nop */ goto dispatch;
case_2:
  (ovl02_call_hit_test_colony_image());
  /* @casm pad=nop */ return;
case_1:
  (ovl02_call_select_cargo_unit());
  /* @casm pad=nop */ return;
case_0:
  (ovl02_call_toggle_colony_option());
  /* @casm pad=nop */ return;
dispatch:
  if (/* @casm form=or */ choice == 0) goto case_0;
  /* @casm form=dec */ --choice;
  if (/* @casm flags=reuse */ choice == 0) goto case_1;
  /* @casm form=dec */ --choice;
  if (/* @casm flags=reuse */ choice == 0) goto case_2;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x60DC seg=0x0000 size=335 cc=far-caller save-regs=si locals="int16_t reserved_02, int16_t selected_unit, int16_t target_index" label=ovl_02_thunk_1570 */
void ovl02_handle_colony_unit_selection(void) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t selected_unit;
  /* @casm init=uninit */ int16_t target_index;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=cx init=uninit */ int16_t count;

  if (ovl02_panel_mode != 7) goto pick_slot;
  /* @casm branch=near */ if (mouse_click_event == 0) goto done;
  /* @casm branch=near */ if (ovl02_ds_a88c_byte != 0) goto done;
  selected_unit = find_nth_unit_at_colony(production_cache_scratch_a);
  value = read_keyboard_shift_state();
  (/* @casm form=far order=rtl */ ovl02_call_handle_warehouse_capacity_notice(selected_unit, (uint8_t)ovl02_ds_a88d_byte, value));
  return;
pick_slot:
  value = /* @casm order=rtl */ clamp_value(mouse_x, 0, 0x131);
  count = 19;
  value = value / count;
  target_index = value;
  /* @casm branch=near */ if (value >= 16) goto done;
  if (mouse_any_event != 0) goto hover;
  ovl02_ds_0b9d_byte = 1;
  {
    /* @casm loc=al */ uint8_t slot_byte = (uint8_t)target_index;
    /* @casm branch=near */ if (/* @casm form=dir-rm */ ovl02_ds_0b9c_byte == slot_byte) goto done;
    ovl02_ds_0b9c_byte = slot_byte;
  }
  (ovl02_call_render_colony_stock_display(0));
  (ovl02_call_format_colony_production_text(target_index));
  {
    /* @casm loc=ax form=sub-zero */ int16_t clip_x = 0;
    /* @casm loc=dx */ int16_t clip_y = 0xb3;
    /* @casm loc=bx form=sub-zero */ int16_t clip_left = 0;
    (/* @casm stage=after-push */ ovl02_restore_clip(clip_x, clip_y, clip_left, 0x15, 0x131, 0xb3));
  }
  /* @casm pad=nop */ return;
hover:
  if (ovl02_ds_032e_word != 4) goto set_hover;
  {
    /* @casm loc=al */ uint8_t slot_byte = (uint8_t)target_index;
    if (/* @casm form=dir-rm */ ovl02_ds_033a_byte == slot_byte) goto hovered;
  }
set_hover:
  ovl02_ds_032e_word = 4;
  {
    /* @casm loc=al */ uint8_t slot_byte = (uint8_t)target_index;
    ovl02_ds_033a_byte = slot_byte;
  }
  (ovl02_call_poll_colony_census_deadline());
hovered:
  if (mouse_button_selector == 0) goto left_click;
  if (mouse_click_event == 0) goto done;
  ovl_22_thunk_1934__far_191F_0934(target_index);
  (ovl02_call_show_and_refresh_colony_panel());
  return;
left_click:
  value = (/* @casm form=far order=rtl */ ovl02_call_show_colony_slot_score(find_nth_unit_at_colony(production_cache_scratch_a), target_index, 0, 0));
  if (/* @casm form=or */ value != 0) goto done;
  (ovl02_call_show_colony_indexed_notice(target_index, value, 1));
  ovl02_ds_a88c_byte = 1;
  {
    /* @casm loc=al */ uint8_t slot_byte = (uint8_t)target_index;
    ovl02_ds_a88d_byte = slot_byte;
  }
  {
    /* @casm loc=si */ int16_t index = target_index;
    /* @casm loc=bx */ int16_t record;
    index <<= 1;
    record = ovl02_selected_colony_offset;
    value = dos_ds_load16((uint16_t)(record + index + 0x9a));
  }
  if (value > 0x64) {
    value = 0x64;
  }
  {
    /* @casm loc=al */ uint8_t amount = (uint8_t)value;
    ovl02_ds_a88e_byte = amount;
    (ovl02_call_draw_colony_sprite_shadow(target_index, amount));
  }
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x622C seg=0x0000 size=72 cc=far-caller no-prologue label=ovl_02_thunk_16A8 */
void ovl02_copy_colony_text(void) {
  /* @casm frame=none save=none */
  if (ovl02_panel_mode != 10) goto done;
  if (mouse_click_event == 0) goto done;
  /* @casm loc=dx */ int16_t colony_name = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++colony_name;
  /* @casm form=inc */ ++colony_name;
  (/* @casm order=rtl stage=after-push */ ovl02_prompt_rename_call((uint8_t *)(uintptr_t)colony_name, /* @casm form=lea */ ovl02_str_game_087c, /* @casm form=lea */ ovl02_str_renamecolony_0d30, 23));
  if (/* @casm form=or */ crt_memcpy_near(ovl02_data_9820) != 0) {
    /* @casm loc=ax */ int16_t colony_dst = ovl02_selected_colony_offset;
    /* @casm form=inc */ ++colony_dst;
    /* @casm form=inc */ ++colony_dst;
    (/* @casm order=rtl stage=after-push */ crt_strcpy((uint8_t *)(uintptr_t)colony_dst, ovl02_data_9820));
    (ovl02_call_poll_colony_census_deadline());
  }
done:
  return;
}
/* @casm-func addr=0x6274 seg=0x0000 size=21 cc=far-caller no-prologue label=ovl_02_thunk_16FC */
void ovl02_invalidate_build_on_click(void) {
  /* @casm frame=none save=none */
  if (ovl02_panel_mode == 9 && mouse_click_event != 0)
      ovl02_build_refresh = 0;
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x628A seg=0x0000 size=232 cc=far-caller locals="int16_t action_code" label=ovl_02_thunk_1744 */
void ovl02_routine_628a(void) {
  /* @casm frame=enter save=none */
  /* @casm init=uninit */ int16_t action_code;
  if (mouse_new_press != 0) goto refresh;
  if (mouse_any_event != 0) goto have_mode;
refresh:
  {
    /* @casm loc=ax */ int16_t m = ovl02_call_hit_test_colony_build_panel();
    ovl02_panel_mode = m;
    ovl02_ds_8d56_word = m;
  }
have_mode:
  {
    /* @casm loc=ax */ int16_t v = ovl02_panel_mode;
    action_code = v;
    if (v == 6) goto poll;
    if (v != 7) goto check_mouse;
  }
poll:
  {
    /* @casm loc=ax */ int16_t v = ovl02_call_hit_test_colony_build_panel();
    action_code = v;
    if (v == 8) goto is8;
    if (/* @casm flags=reuse */ (uint16_t)v > 8) goto set20;
    {
      /* @casm loc=al */ uint8_t lo = (uint8_t)v;
      if (/* @casm form=or */ (int8_t)lo < 0) goto set20;
      lo -= 2;
      if (/* @casm flags=reuse */ (int8_t)lo <= 0) goto le2;
      lo -= 3;
      if (/* @casm flags=reuse */ lo == 0) goto is8;
      goto set20;
    }
  }
le2:
  if (ovl02_panel_mode == 6) goto check_mouse;
set20:
  action_code = 20;
check_mouse:
  if (mouse_any_event != 0) goto dispatch;
  if (action_code != 2) goto check5;
test_bit:
  if ((ovl02_byte_5384 & 2) == 0) goto dispatch;
early_return:
  return;
is8:
  /* @casm form=share-tail */ if (ovl02_panel_mode == 7) goto check_mouse;
  /* @casm pad=nop */ goto set20;
dispatch:
  {
    /* @casm loc=ax */ int16_t sel = action_code;
    /* @casm pad=nop */ goto switch_head;
check5:
    if (action_code == 5) goto test_one;
    if (action_code != 1) goto done;
test_one:
    /* @casm form=share-tail */ if ((ovl02_byte_5384 & 1) == 0) goto dispatch;
    /* @casm pad=nop */ goto early_return;
case_0:
    ovl02_call_find_colony_cargo_tile();
    goto done;
case_1:
    ovl02_call_handle_colony_tile_assignment();
    goto done;
case_2:
    ovl02_call_select_colony_worker_from_list();
    goto done;
case_3:
    ovl02_call_hit_test_build_selection();
    goto done;
case_5:
    ovl02_call_handle_colony_unit_selection();
    goto done;
case_4:
    ovl02_call_dispatch_colony_option();
    return;
case_8:
    ovl02_call_hit_test_colony_rect();
    return;
case_10:
    ovl02_call_copy_colony_text();
    return;
case_9:
    ovl02_call_invalidate_build_on_click();
    return;
switch_head:
    /* @casm switch=dense form=switch-head pad=nop */
    switch (sel) {
      case 0: goto case_0;
      case 1: goto case_1;
      case 2: goto case_2;
      case 3: goto case_3;
      case 4: goto case_4;
      case 5: goto case_5;
      case 8: goto case_8;
      case 9: goto case_9;
      case 10: goto case_10;
      default: goto done;
    }
  }
done:
  return;
}
/* The event loop discards AX; the original leaves the last temporary there.
 * Retain the original 24-byte frame and order of dispatch branches. */

/* --- Keyboard actions by active colony panel --- */

/* @casm-func addr=0x6372 seg=0x0000 size=2259 cc=far-caller save-regs=si locals="int16_t reserved_02, int16_t reserved_04, int16_t reserved_06, int16_t sprite_offset, int16_t reserved_0a, int16_t cargo_slot, int16_t refresh_needed, int16_t occupation, int16_t reserved_12, int16_t tile_dx, int16_t selected_index, int16_t tile_dy" label=ovl_02_thunk_15D0 */
void ovl02_handle_colony_screen_action(int16_t key_code) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t reserved_02;
  /* @casm init=uninit */ int16_t reserved_04;
  /* @casm init=uninit */ int16_t reserved_06;
  /* @casm init=uninit */ int16_t sprite_offset;
  /* @casm init=uninit */ int16_t reserved_0a;
  /* @casm init=uninit */ int16_t cargo_slot;
  /* @casm init=uninit */ int16_t refresh_needed;
  /* @casm init=uninit */ int16_t occupation;
  /* @casm init=uninit */ int16_t reserved_12;
  /* @casm init=uninit */ int16_t tile_dx;
  /* @casm init=uninit */ int16_t selected_index;
  /* @casm init=uninit */ int16_t tile_dy;
  /* @casm loc=ax init=uninit */ int16_t value;
  /* @casm loc=bx init=uninit */ uintptr_t record_offset;
  /* @casm loc=cx init=uninit */ int16_t count;
  /* @casm loc=dx init=uninit */ int16_t other_value;
  /* @casm loc=si init=uninit */ uintptr_t saved_offset;
  /* @casm loc=al init=uninit */ uint8_t low;

  refresh_needed = 1;
  value = key_code;
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
  if (value == 0x67 || value == 0x41) {
    /* 'g' or 'A': Open the native interactive Colony Automation Menu (ovl_23 checkboxes)! */
    ovl02_ds_034e_word = -2;
    ovl02_call_show_colony_flag_dialog();
    ovl02_ds_034e_word = -1;
    ovl02_dispatch_refresh_colony(1);
    return;
  }
  if (value == 0x61 || value == 0x71 || value == 0x77 || (value == 0x73 && ovl02_ds_032e_word != 2) || value == 0x72 || value == 0x68) {
    uint8_t cfg = g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu];
    if ((cfg & 0x40) == 0) {
      cfg = (uint8_t)(0x40 | (cfg & 0x30));
    }
    if (value == 0x61) {
      if ((cfg & 0x0F) != 0) {
        cfg = (uint8_t)(cfg & (uint8_t)~0x0F);
      } else {
        cfg = (uint8_t)(cfg | 0x0F);
      }
    } else if (value == 0x71) {
      cfg = (uint8_t)(cfg ^ 0x01);
    } else if (value == 0x77) {
      cfg = (uint8_t)(cfg ^ 0x02);
    } else if (value == 0x73) {
      cfg = (uint8_t)(cfg ^ 0x04);
    } else if (value == 0x72) {
      cfg = (uint8_t)(cfg ^ 0x08);
    } else if (value == 0x68) {
      uint8_t next_role = (uint8_t)((((cfg >> 4) + 1) & 3) << 4);
      cfg = (uint8_t)((cfg & (uint8_t)~0x30) | next_role);
    }
    g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu] = cfg;
    ovl02_call_format_colony_status_text(1);
    return;
  }
  if (value == 0x6F) {
    /* 'o': Instant specialist auto-assign right inside the Colony Screen! */
    cargo_slot = (int16_t)((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->population;
    for (selected_index = 0; selected_index < cargo_slot; ++selected_index) {
      occupation = ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->profession[selected_index];
      if (occupation >= 9 && occupation <= 17 &&
          ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[selected_index] != (uint8_t)occupation) {
        if (count_colonists_by_occupation(occupation) < 3) {
          if (((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[selected_index] <= 8) {
            clear_tile_for_cargo(selected_index);
          }
          ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->occupation[selected_index] = (uint8_t)occupation;
        }
      }
    }
    ovl02_dispatch_refresh_colony(1);
    return;
  }
  if (value == 0x6B) {
    /* 'k': Sync this colony's B/W/S/R policy to ALL owned colonies (preserving each colony's role). */
    tile_dx = g_dos_ds[(uint16_t)ovl02_selected_colony_offset + 0x8Fu];
    if ((tile_dx & 0x40) == 0) {
      tile_dx = 0x40;
    } else {
      tile_dx = (int16_t)(0x40 | (tile_dx & 0x0F));
    }
    tile_dy = ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation;
    for (selected_index = 0; selected_index < (int16_t)colony_count; ++selected_index) {
      if (Colony[selected_index].nation == (uint8_t)tile_dy) {
        ((uint8_t *)&Colony[selected_index])[0x8F] = (uint8_t)((((uint8_t *)&Colony[selected_index])[0x8F] & 0x30) | (uint8_t)tile_dx);
      }
    }
    ovl02_call_format_colony_status_text(1);
    return;
  }
  if (value == 0x74 && (ovl02_ds_5383_byte & 32) == 0) {
    /* 't': Idempotent non-destructive trade-route network auto-wiring from colony roles! */
    ovl02_autowire_trade_routes();
    ovl02_call_format_colony_status_text(1);
    return;
  }
#endif
  /* @casm branch=near */ if (value == 78) goto toggle_colony_option;
  if (value <= 78) goto dispatch_upper_keys;
  /* @casm branch=near */ goto dispatch_lower_keys;
dispatch_upper_keys:
  /* @casm branch=near */ if (value == 77) goto cycle_message_choice;
  if ((uint16_t)value <= 77) goto dispatch_low_keys;
  /* @casm branch=near */ goto clear_refresh_request;
dispatch_low_keys:
  low = (uint8_t)value;
  /* @casm branch=near */ if (low == 45) goto unload_ship_cargo;
  if ((int8_t)low <= 45) goto check_tab_and_navigation;
  /* @casm branch=near */ goto dispatch_number_key;
check_tab_and_navigation:
  low -= 9;
  /* @casm branch=near */ if (low == 0) goto cycle_panel;
  low -= 0x12;
  if (low == 0) goto reset_refresh_flags;
  low -= 0x10;
  /* @casm branch=near */ if (low == 0) goto check_load_ship;
  /* @casm branch=near */ goto clear_refresh_request;
reset_refresh_flags:
  /* @casm form=sub-zero */ value = 0;
  ovl02_build_refresh = value;
  refresh_needed = value;
/* Run developer-key handlers when the debug flag is set. */
check_developer_keys:
  /* @casm branch=near */ if (((ovl02_ds_5383_byte & 32)) == 0) goto check_refresh_request;

dispatch_developer_keys:
  value = key_code;
  /* @casm branch=near */ if (value == 0x74) goto add_debug_colonist;
  if ((uint16_t)value <= 0x74) goto dispatch_special_low_keys;
  /* @casm branch=near */ goto check_refresh_request;
dispatch_special_low_keys:
  low = (uint8_t)value;
  /* @casm branch=near */ if (low == 83) goto reset_worker_profession;
  if ((int8_t)low <= 83) goto dispatch_special_actions;
  /* @casm branch=near */ goto dispatch_worker_letter_key;
dispatch_special_actions:
  low -= 0x20;
  /* @casm branch=near */ if (low == 0) goto open_colony_details;
  /* @casm form=dec */ --low;
  /* @casm branch=near */ if (low == 0) goto clear_cargo_slots;
  low -= 3;
  /* @casm branch=near */ if (low == 0) goto adjust_treasury;
  /* @casm form=dec */ --low;
  /* @casm branch=near */ if (low == 0) goto increase_stock;
  /* @casm branch=near pad=nop */ goto check_refresh_request;

/* F1: use the current panel to choose a Colopedia topic. */
show_selected_help:
  value = ovl02_ds_032e_word;
  if (/* @casm form=or */ value == 0) goto show_tile_help;
  /* @casm form=dec */ --value;
  if (value == 0) goto show_worker_help;
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value == 0) goto show_ship_help;
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value == 0) goto show_cargo_unit_help;
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value == 0) goto show_cargo_help;
  goto close_help;
show_tile_help:
  value = ovl02_ds_0332_word;
  record_offset = value;
  saved_offset = ovl02_ds_0330_word;
  sprite_offset = saved_offset;
  count = saved_offset;
  saved_offset <<= 2;
  saved_offset += count;
  if (ovl02_tile_grid_8df0[record_offset + saved_offset] != 0x10) {
    saved_offset = ovl02_selected_colony_offset;
    count = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->x);
    count += sprite_offset;
    /* @casm form=dec */ --count;
    /* @casm form=dec */ --count;
    sprite_offset = count;
    other_value = (uint8_t)(((struct Colony *)(uintptr_t)saved_offset)->y);
    value += other_value;
    /* @casm form=dec */ --value;
    /* @casm form=dec */ --value;
    value = get_terrain_type_ex(count, value);
    (/* @casm form=shared-call anchor=first */ ovl02_show_terrain_info_call(value));
  }
close_help:
  value = (ovl02_call_show_and_refresh_colony_panel());
  /* @casm branch=near pad=nop */ goto clear_refresh_request;
show_worker_help:
  value = get_player_field_40(production_query_colonist_slot);
  occupation = value;
  if (value == 28) {
    occupation = 19;
  }
  (/* @casm form=shared-call */ ovl_22_thunk_18DE__far_191F_08DE(occupation));
  /* @casm pad=nop */ goto close_help;
show_ship_help:
  if (scored_unit_count == 0) goto close_help;
  value = find_nth_unit_at_colony(production_cache_scratch_a);
  /* @casm pad=nop */ goto show_unit_type_help;
show_cargo_unit_help:
  if (census_alive_count == 0) goto close_help;
  value = colony_iteration_cursor;
  other_value = census_threshold;
  value = find_nth_cargo_unit_in_chain(value, other_value);
show_unit_type_help:
  selected_index = value;
  record_offset = value * 0x1c;
  value = (uint8_t)(colony_owner_index[record_offset]);
  (/* @casm form=shared-call */ ovl_22_thunk_1942__far_191F_0942(value));
  /* @casm pad=nop */ goto close_help;
show_cargo_help:
  value = (uint8_t)ovl02_ds_033a_byte;
  (/* @casm form=shared-call */ ovl_22_thunk_1934__far_191F_0934(value));
  /* @casm pad=nop */ goto close_help;
/* F2-F10: nation reports, then restore the selected colony. */
dispatch_function_keys:
  value = current_colony_flag_id;
  selected_index = value;
  if (key_code == 0x13c) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_140C__far_191F_040C(value);
  }
  if (key_code == 0x13d) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13FE__far_191F_03FE(value);
  }
  if (key_code == 0x13e) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13F0__far_191F_03F0(value);
  }
  if (key_code == 0x13f) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13E2__far_191F_03E2(value);
  }
  if (key_code == 0x140) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13D4__far_191F_03D4(value);
  }
  if (key_code == 0x141) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13C6__far_191F_03C6(value);
  }
  if (key_code == 0x142) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_13B8__far_191F_03B8(value);
  }
  if (key_code == 0x143) {
    record_offset = ovl02_selected_colony_offset;
    value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
    ovl_05_thunk_141A__far_191F_041A(value);

  }
  if (key_code != 0x144) goto reselect_colony;
  if (((ovl02_ds_5383_byte & 32)) == 0) goto show_turn_report;
  turn_overlay_process_independence_war();
  /* @casm pad=nop */ goto reselect_colony;
show_turn_report:
  ovl_05_thunk_13AA__far_191F_03AA(1);
reselect_colony:
  value = select_colony(selected_index);
  value = (ovl02_dispatch_refresh_colony(1));
  /* @casm branch=near pad=nop */ goto check_developer_keys;

/* Tab cycles active panels, skipping unavailable focus modes. */
cycle_panel:
  value = 5;
  value = (/* @casm order=rtl */ validate_range(/* @casm form=inc */ (ovl02_ds_032e_word + 1), value));
  ovl02_ds_032e_word = value;
  if (value != 2) goto check_census_panel;
  if (scored_unit_count == 0) {
    /* @casm form=inc */ ++ovl02_ds_032e_word;
  }
check_census_panel:
  if (ovl02_ds_032e_word != 3) goto refresh_census;
  if (ovl02_message_choice != 1) goto skip_empty_census;
  if (census_flag_c != 0) goto refresh_census;
skip_empty_census:
  /* @casm form=inc */ ++ovl02_ds_032e_word;

refresh_census:
  value = (ovl02_call_refresh_colony_census_deadlines());
  /* @casm branch=near */ goto check_developer_keys;
ship_action_l:
  /* @casm branch=near */ if (scored_unit_count == 0) goto check_developer_keys;
  value = ovl_08_thunk_11DE__far_191F_01DE(find_nth_unit_at_colony(production_cache_scratch_a));
poll_census:
  value = (ovl02_call_poll_colony_census_deadline());
  /* @casm branch=near */ goto check_developer_keys;

/* Cycle message panel and retain its selected mode. */
cycle_message_choice:
  value = (uint8_t)ovl02_message_choice;
  /* @casm form=inc */ ++value;
  count = 3;
  other_value = value % count;
  /* @casm loc=dl */ uint8_t rem = (uint8_t)other_value;
  ovl02_ds_0338_byte = rem;
  ovl02_message_choice = rem;
  if (/* @casm form=dir-rm */ ovl02_ds_032e_word != count) goto poll_census;
  if (rem == 1) goto poll_census;
switch_to_worker_panel:
  ovl02_ds_032e_word = 1;
  /* @casm pad=nop */ goto poll_census;
toggle_colony_option:
  { /* @casm loc=al */ uint8_t m = (uint8_t)(-(int16_t)((uint8_t)ovl02_colony_option < 1)); ovl02_colony_option = (uint8_t)-m; }
  goto refresh_census;
ship_action_u:
  /* @casm branch=near */ if (scored_unit_count == 0) goto check_developer_keys;
  value = (/* @casm order=rtl */ ovl_08_thunk_11D0__far_191F_01D0(find_nth_unit_at_colony(production_cache_scratch_a), 0));
  /* @casm pad=nop */ goto poll_census;

/* Cargo unload/load hotkeys share the missing-ship notice. */
unload_ship_cargo:
  if (scored_unit_count == 0) goto show_no_ship_message;
  value = (key_code == 95) ? 1 : (/* @casm form=sub-zero */ 0);
  value = (/* @casm form=shared-call anchor=first order=rtl */ ovl02_call_handle_warehouse_capacity_notice(find_nth_unit_at_colony(production_cache_scratch_a), (uint8_t)ovl02_ds_033a_byte, value));
  /* @casm branch=near */ goto check_developer_keys;
check_load_ship:
  if (scored_unit_count != 0) goto load_ship_cargo;
show_no_ship_message:
  value = (/* @casm form=shared-call order=rtl */ ovl02_dispatch_show_colony_message(5,120,0));
  /* @casm branch=near pad=nop */ goto check_developer_keys;
load_ship_cargo:
  value = (/* @casm pad=nop */ (key_code == 43) ? 1 : (/* @casm form=sub-zero */ 0));
  value = (/* @casm order=rtl */ ovl02_call_show_colony_slot_score(find_nth_unit_at_colony(production_cache_scratch_a), (uint8_t)ovl02_ds_033a_byte,1,value));
  /* @casm branch=near */ goto check_developer_keys;
/* Number keys select the message panel. */
select_cargo_key:
  low = (uint8_t)key_code;
  low -= 49;
  ovl02_ds_0338_byte = low;
  ovl02_message_choice = low;
  /* @casm branch=near */ if (ovl02_ds_032e_word != 3) goto poll_census;
  /* @casm form=dec */ --low;
  /* @casm form=share-tail branch=near */ if (low == 0) goto poll_census;
  goto switch_to_worker_panel;
select_build_panel:
  if (ovl02_message_choice == 2) goto dispatch_build_key;
  ovl02_message_choice = 2;
  if (ovl02_ds_032e_word == 3) {
    ovl02_ds_032e_word = 1;

  }
  value = (ovl02_call_poll_colony_census_deadline());
dispatch_build_key:
  if (key_code == 66) goto show_purchase_offer;
  if (key_code != 98) goto choose_build_item;
show_purchase_offer:
  value = (ovl02_call_show_colony_purchase_offer());
  /* @casm branch=near */ goto check_developer_keys;
choose_build_item:
  value = (ovl02_call_choose_colony_build_item());
  /* @casm branch=near pad=nop */ goto check_developer_keys;
/* Dense uppercase-key dispatch after the unsigned AX bound. */
dispatch_number_key:
  low -= 49;
  /* @casm switch=dense form=switch-head pad=nop */
  switch (low) {
    case 0: case 1: case 2: goto select_cargo_key;
    case 12: goto check_load_ship;
    case 17: case 18: goto select_build_panel;
    case 27: goto ship_action_l;
    default: goto clear_refresh_request;
  }
dispatch_lower_keys:
  /* @casm branch=near */ if (value == 0x6d) goto cycle_message_choice;
  if (value > 0x6d) goto dispatch_high_keys;
  /* @casm branch=near */ if (value == 0x6c) goto ship_action_l;
  if ((uint16_t)value > 0x6c) goto clear_refresh_request;
  low = (uint8_t)value;
  /* @casm branch=near */ if (low == 95) goto unload_ship_cargo;
  if ((int8_t)low > 95) goto dispatch_build_shortcuts;
  low -= 0x55;
  /* @casm branch=near */ if (low == 0) goto ship_action_u;
clear_refresh_request:
  refresh_needed = 0;
  /* @casm branch=near */ goto check_developer_keys;
dispatch_build_shortcuts:
  low -= 0x62;
  if (/* @casm flags=reuse */ (int8_t)low < 0) goto clear_refresh_request;
  /* @casm form=dec */ --low;
  /* @casm branch=near flags=reuse */ if ((int8_t)low <= 0) goto select_build_panel;
  /* @casm pad=nop */ goto clear_refresh_request;
dispatch_high_keys:
  /* @casm branch=near */ if (value == 0x75) goto ship_action_u;
  if (value > 0x75) goto dispatch_extended_keys;
  value -= 0x6e;
  /* @casm branch=near */ if (value == 0) goto toggle_colony_option;
  goto clear_refresh_request;
dispatch_extended_keys:
  value -= 0x13b;
  /* @casm branch=near */ if (value == 0) goto show_selected_help;
  /* @casm form=dec */ --value;
  if (/* @casm flags=reuse */ value < 0) goto clear_refresh_request;
  value -= 8;
  /* @casm branch=near flags=reuse */ if (value <= 0) goto dispatch_function_keys;
  /* @casm pad=nop */ goto clear_refresh_request;

/* Developer shortcuts: alter population, treasury, stock, or buildings. */
add_debug_colonist:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  selected_index = value;
  /* @casm form=inc */ ++((struct Colony *)(uintptr_t)record_offset)->population;
  value = assign_colonist_to_slot(selected_index,0);
  (/* @casm form=shared-call anchor=first order=rtl */ set_player_field_40(selected_index,28));
refresh_colony:
  value = (ovl02_dispatch_refresh_colony(1));
/* Refresh the message panel and dispatch by active focus. */
check_refresh_request:
  if (refresh_needed != 0) {
    value = (ovl02_call_poll_colony_census_deadline());
  }
  /* @casm branch=near */ if (ovl02_ds_032e_word != 1) goto dispatch_tile_panel;
  value = key_code;
  value -= 13;
  /* @casm branch=near */ if (value == 0) goto open_worker_choices;
  value -= 0x13e;
  /* @casm branch=near */ if (value == 0) goto select_previous_worker;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value == 0) goto select_next_worker;
  return;

reset_worker_profession:
  (/* @casm form=shared-call order=rtl */ set_player_field_40(production_query_colonist_slot,get_colony_status_at_rank(production_query_colonist_slot)));
  /* @casm pad=nop */ goto refresh_colony;
adjust_treasury:
  record_offset = ovl02_selected_colony_offset;
  value = (uint8_t)(((struct Colony *)(uintptr_t)record_offset)->nation);
  record_offset = value * 0x13c;
  *(uint32_t *)(ovl02_action_treasury_bytes + record_offset) += 1000u;
poll_after_stock_action:
  value = (ovl02_call_poll_colony_census_deadline());
  goto check_refresh_request;
increase_stock:
  value = (uint8_t)(ovl02_ds_033a_byte);
  saved_offset = value;
  saved_offset <<= 1;
  record_offset = ovl02_selected_colony_offset;
  ((struct Colony *)((uint8_t *)(uintptr_t)record_offset + saved_offset))->stock[0] += 100;
  goto poll_after_stock_action;
decrease_stock:
  value = (uint8_t)(ovl02_ds_033a_byte);
  saved_offset = value;
  saved_offset <<= 1;
  record_offset = ovl02_selected_colony_offset;
  value = ((struct Colony *)((uint8_t *)(uintptr_t)record_offset + saved_offset))->stock[0];
  value -= 0x64;
  if (value < 0) {
    /* @casm form=sub-zero */ value = 0;
  }
  ((struct Colony *)((uint8_t *)(uintptr_t)record_offset + saved_offset))->stock[0] = value;
  goto poll_after_stock_action;
clear_cargo_slots:
  cargo_slot = 0;
clear_cargo_slot:
  record_offset = ovl02_selected_colony_offset;
  saved_offset = cargo_slot;
  ((uint8_t *)(uintptr_t)(record_offset + 0x84))[saved_offset] = 0xff;
  /* @casm form=inc */ ++cargo_slot;
  if (cargo_slot < 6) goto clear_cargo_slot;

  set_game_flag_bit(16,0);
  set_game_flag_bit(31,0);
  set_game_flag_bit(11,0);
  set_game_flag_bit(10,0);
  set_game_flag_bit(30,0);
  record_offset = ovl02_selected_colony_offset;
  /* @casm form=inc */ ++((struct Colony *)(uintptr_t)record_offset)->storage_capacity_tier;
  /* @casm form=inc */ ++((uint8_t *)(uintptr_t)record_offset)[0x96];
  value = (ovl02_dispatch_choose_colony_tile());
  /* @casm branch=near pad=nop */ goto refresh_colony;
open_colony_details:
  ovl_03_thunk_1950__far_191F_0950(current_colony_flag_id);
  /* @casm branch=near pad=nop */ goto refresh_colony;
dispatch_worker_letter_key:
  low -= 0x54;
  /* @casm branch=near */ if (low == 0) goto add_debug_colonist;
  low -= 10;
  /* @casm branch=near */ if (low == 0) goto decrease_stock;
  low -= 21;
  /* @casm branch=near */ if (low == 0) goto reset_worker_profession;
  /* @casm branch=near */ goto check_refresh_request;

select_previous_worker:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value += census_alive_count;
  value = (/* @casm form=shared-call anchor=first order=rtl */ validate_range(/* @casm form=dec */ (production_query_colonist_slot - 1), value));
store_worker_selection:
  production_query_colonist_slot = value;
  value = (ovl02_call_refresh_colony_census_deadlines());
  return;
select_next_worker:
  record_offset = ovl02_selected_colony_offset;
  value = (int8_t)(((struct Colony *)(uintptr_t)record_offset)->population);
  value += census_alive_count;
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (production_query_colonist_slot + 1), value));
  /* @casm pad=nop */ goto store_worker_selection;
open_worker_choices:
  value = (ovl02_call_handle_colony_worker_choices(0));
  return;
dispatch_tile_panel:
  /* @casm branch=near */ if (ovl02_ds_032e_word != 0) goto dispatch_stock_panel;

/* Tile cursor movement and worker assignment. */
reset_tile_direction:
  /* @casm form=sub-zero */ value = 0;
  tile_dy = value;
  tile_dx = value;
  value = key_code;
  if (value == 0x14b) goto move_tile_left;
  if (value <= 0x14b) goto dispatch_tile_key;
  /* @casm branch=near */ goto dispatch_tile_arrow;
dispatch_tile_key:
  value -= 13;
  /* @casm branch=near */ if (value == 0) goto assign_worker_to_tile;
  value -= 0x13a;
  if (value == 0) goto move_tile_up_left;
  /* @casm form=dec */ --value;
  if (value == 0) goto move_tile_up;
  /* @casm form=dec */ --value;
  if (value == 0) goto move_tile_up_right;
  goto apply_tile_direction;
move_tile_left:
  tile_dx = 0xffff;
apply_tile_direction:
  if (tile_dx != 0) goto move_tile_column;
  /* @casm branch=near */ if (tile_dy == 0) goto done;

move_tile_column:
  value = (/* @casm order=rtl */ validate_range(/* @casm form=dec */ (tile_dx + ovl02_ds_0330_word - 1),3));
  /* @casm form=inc */ ++value;
  ovl02_ds_0330_word = value;
  value = (/* @casm order=rtl */ validate_range(/* @casm form=dec */ (tile_dy + ovl02_ds_0332_word - 1),3));
  /* @casm form=inc */ ++value;
  ovl02_ds_0332_word = value;
  ovl02_ds_0334_word = 0;
  value = (ovl02_action_draw_tiles());
  /* @casm pad=nop */ return;
move_tile_right:
  tile_dx = 1;
  /* @casm pad=nop */ goto apply_tile_direction;
move_tile_up_right:
  tile_dx = 1;
move_tile_up:
  tile_dy = 0xffff;
  goto apply_tile_direction;
move_tile_down_right:
  value = 1;
move_tile_diagonal:
  tile_dx = value;
  tile_dy = value;
  /* @casm pad=nop */ goto apply_tile_direction;
move_tile_up_left:
  value = 0xffff;
  /* @casm pad=nop */ goto move_tile_diagonal;
move_tile_down_left:
  tile_dx = 0xffff;
move_tile_down:
  tile_dy = 1;
  goto apply_tile_direction;
assign_worker_to_tile:
  value = (ovl02_call_assign_worker_to_colony_tile());
  /* @casm pad=nop branch=near */ goto apply_tile_direction;
dispatch_tile_arrow:
  value -= 0x14d;
  if (value == 0) goto move_tile_right;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value == 0) goto move_tile_down_left;
  /* @casm form=dec */ --value;
  if (value == 0) goto move_tile_down;
  /* @casm form=dec */ --value;
  if (value == 0) goto move_tile_down_right;
  /* @casm branch=near */ goto apply_tile_direction;
/* Warehouse focus: move through the sixteen cargo slots. */
dispatch_stock_panel:
  if (ovl02_ds_032e_word != 4) goto dispatch_ship_panel;
  value = key_code;
  value -= 0x148;
  if (value == 0) goto previous_stock_kind;
  value -= 3;
  if (value == 0) goto previous_stock_kind;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value == 0) goto next_stock_kind;
  value -= 3;
  if (value == 0) goto next_stock_kind;
  /* @casm branch=near */ goto done;
previous_stock_kind:
  value = (/* @casm form=shared-call anchor=first order=rtl */ validate_range(/* @casm form=dec */ ((uint8_t)ovl02_ds_033a_byte - 1),16));
store_stock_kind:
  ovl02_ds_033a_byte = (uint8_t)value;
refresh_and_return:
  value = (ovl02_call_poll_colony_census_deadline());
  /* @casm pad=nop */ return;
next_stock_kind:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ ((uint8_t)ovl02_ds_033a_byte + 1),16));
  goto store_stock_kind;
dispatch_ship_panel:
  /* @casm branch=near */ if (ovl02_ds_032e_word != 2) goto dispatch_census_panel;

/* Ship focus: open the selected ship or navigate the ship grid. */
dispatch_ship_key:
  value = key_code;
  /* @casm branch=near */ if (value == 0x73) goto open_ship_options;
  if (value <= 0x73) goto dispatch_ship_low_key;
  /* @casm branch=near */ goto dispatch_ship_arrow;
dispatch_ship_low_key:
  if (value == 83) goto open_ship_options;
  if ((uint16_t)value > 83) goto refresh_and_return;
  low = (uint8_t)value;
  low -= 13;
  if (low == 0) goto open_ship_options;
  low -= 19;
  if (low == 0) goto open_ship_options;
  /* @casm pad=nop3 */ goto refresh_and_return;
move_ship_down:
  if (production_cache_scratch_b >= 4) goto wrap_ship_row;
advance_ship_row:
  production_cache_scratch_b += 4;
  goto clamp_ship_index;
wrap_ship_row:
  if (production_cache_scratch_b < 8) goto retreat_ship_row;
  production_cache_scratch_b = 0;

clamp_ship_index:
  value = (/* @casm form=shared-call anchor=first order=rtl */ validate_range(production_cache_scratch_b, scored_unit_count));
store_ship_selection:
  production_cache_scratch_b = value;
  production_cache_scratch_a = value;
  /* @casm pad=nop */ goto refresh_and_return;
move_ship_up:
  if (production_cache_scratch_b < 8) goto check_previous_ship_row;
  production_cache_scratch_b = 3;
  /* @casm pad=nop */ goto clamp_ship_index;
check_previous_ship_row:
  if (production_cache_scratch_b < 4) goto advance_ship_row;
retreat_ship_row:
  production_cache_scratch_b -= 4;
  goto clamp_ship_index;

previous_ship:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=dec */ (production_cache_scratch_b - 1), scored_unit_count));
  goto store_ship_selection;
next_ship:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (production_cache_scratch_b + 1), scored_unit_count));
  /* @casm pad=nop */ goto store_ship_selection;
open_ship_options:
  value = production_cache_scratch_b;
  production_cache_scratch_a = value;
  value = (ovl02_call_show_ship_options());
  /* @casm pad=nop branch=near */ goto refresh_and_return;
dispatch_ship_arrow:
  value -= 0x148;
  if (value == 0) goto move_ship_down;
  value -= 3;
  if (value == 0) goto previous_ship;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value == 0) goto next_ship;
  value -= 3;
  if (value == 0) goto move_ship_up;
  /* @casm branch=near */ goto refresh_and_return;
dispatch_census_panel:
  /* @casm branch=near */ if (ovl02_ds_032e_word != 3) goto done;
check_census_choice:
  value = (uint8_t)(ovl02_message_choice);
  /* @casm branch=near */ goto check_unit_list_choice;

/* Cargo-unit focus: move through the census list or open its options. */
dispatch_census_key:
  value = key_code;
  value -= 13;
  /* @casm branch=near */ if (value == 0) goto open_census_unit_options;
  value -= 0x13b;
  if (value == 0) goto move_census_down;
  value -= 3;
  if (value == 0) goto previous_census_unit;
  /* @casm form=dec */ --value;
  /* @casm form=dec */ --value;
  if (value == 0) goto next_census_unit;
  value -= 3;
  if (value == 0) goto move_census_up;
  /* @casm branch=near pad=nop */ goto refresh_and_return;
move_census_down:
  if ((int16_t)census_threshold >= 5) goto check_lower_census_row;
  census_threshold += 5;
  goto clamp_census_index;
check_lower_census_row:
  if ((int16_t)census_threshold < 22) {
    census_threshold += 17;
  } else {
    census_threshold = 4;
  }
clamp_census_index:
  value = (/* @casm form=shared-call anchor=first order=rtl */ validate_range(census_threshold,census_flag_c));
store_census_selection:
  census_threshold = value;
  /* @casm branch=near */ goto refresh_and_return;
move_census_up:
  if ((int16_t)census_threshold < 22) goto check_upper_census_row;
  census_threshold -= 17;
  goto clamp_census_index;
check_upper_census_row:
  if ((int16_t)census_threshold < 5) goto wrap_census_up;
  census_threshold = 0;
  /* @casm pad=nop */ goto clamp_census_index;
wrap_census_up:
  census_threshold = 22;
  goto clamp_census_index;
previous_census_unit:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=dec */ (census_threshold - 1),census_flag_c));
  goto store_census_selection;
next_census_unit:
  value = (/* @casm form=shared-call order=rtl */ validate_range(/* @casm form=inc */ (census_threshold + 1),census_flag_c));
  /* @casm pad=nop */ goto store_census_selection;
open_census_unit_options:
  value = (ovl02_call_show_unit_options());
  /* @casm pad=nop branch=near */ goto refresh_and_return;
check_unit_list_choice:
  /* @casm form=dec */ --value;
  /* @casm branch=near */ if (value == 0) goto dispatch_census_key;
done:
  return;
}
/* @casm-pad bytes=1 byte=0x90 */

/* --- Panel invalidation and colony screen event loop --- */

/* @casm-func addr=0x6C46 seg=0x0000 size=141 cc=near-caller locals="uint8_t pending_third_notice[2], uint8_t pending_first_notice[2], uint8_t pending_second_notice[2]" label=loc_6C46 */
void ovl02_routine_6c46(int16_t unused_context) {
  /* @casm frame=enter */
  /* @casm init=uninit */ uint8_t pending_third_notice[2];
  /* @casm init=uninit */ uint8_t pending_first_notice[2];
  /* @casm init=uninit */ uint8_t pending_second_notice[2];

  pending_first_notice[0] = ovl02_ds_0b9b_byte;
  pending_second_notice[0] = ovl02_ds_0b9d_byte;
  pending_third_notice[0] = ovl02_ds_0b9f_byte;
  {
    /* @casm loc=al form=sub-zero */ uint8_t zero = 0;
    ovl02_ds_0b9b_byte = zero;
    ovl02_ds_0b9d_byte = zero;
    ovl02_ds_0b9f_byte = zero;
  }
  (ovl02_call_dispatch_mouse_event());
  if (ovl02_ds_0b9b_byte != 0) goto check_second_notice;
  if (pending_first_notice[0] != 0) {
    (ovl02_call_draw_colony_tile_panel(1));
  }
check_second_notice:
  if (ovl02_ds_0b9d_byte != 0) goto check_third_notice;
  if (pending_second_notice[0] != 0) {
    (ovl02_call_render_colony_stock_display(1));
  }
check_third_notice:
  if (ovl02_ds_0b9f_byte != 0) goto reset_first_notice;
  if (pending_third_notice[0] != 0) {
    (ovl02_call_draw_colony_work_tiles(1));
  }
reset_first_notice:
  if (ovl02_ds_0b9b_byte == 0) {
    ovl02_ds_0b9a_byte = 0xfe;
  }
  if (ovl02_ds_0b9d_byte == 0) {
    ovl02_ds_0b9c_byte = 0xfe;
  }
  if (ovl02_ds_0b9f_byte == 0) {
    ovl02_ds_0b9e_byte = 0xfe;
  }
  return;
}
/* @casm-pad bytes=1 byte=0x90 */
/* @casm-func addr=0x6CD4 seg=0x0000 size=927 cc=far-caller save-regs=si locals="int16_t rival_slot, int16_t has_native, int16_t index, uint32_t start_time, int16_t tile_x, int16_t tile_y, int16_t terrain, int16_t status, int16_t owner_slot, uint32_t now, int16_t key" label=ovl_02_thunk_0608 */
void ovl02_run_colony_screen(int16_t colony) {
  /* @casm frame=enter save=si */
  /* @casm init=uninit */ int16_t rival_slot;
  /* @casm init=uninit */ int16_t has_native;
  /* @casm init=uninit */ int16_t index;
  /* @casm init=uninit wide=stack */ uint32_t start_time;
  /* @casm init=uninit */ int16_t tile_x;
  /* @casm init=uninit */ int16_t tile_y;
  /* @casm init=uninit */ int16_t terrain;
  /* @casm init=uninit */ int16_t status;
  /* @casm init=uninit */ int16_t owner_slot;
  /* @casm init=uninit wide=stack */ uint32_t now;
  /* @casm init=uninit */ int16_t key;
  /* @casm loc=ax init=uninit */ int16_t value;
  ovl_21_thunk_195E__far_191F_095E();
  display_and_wait(0);
  set_quad_2CCA(0, 0, 320, 7);
  select_colony(colony);
  production_query_colonist_slot = 0;
  update_colony_tile_owners();
  ovl02_ds_0890_word = 1;
  (ovl02_dispatch_show_colony_dialog());
  if (ovl02_ds_034a_word >= 0) {
    set_game_flag_bit(ovl02_ds_034a_word, 0);
  }
  (ovl02_call_open_colony_action());
  (ovl02_dispatch_refresh_colony(1));
  if (ovl02_ds_034a_word >= 0) {
    set_game_flag_bit(ovl02_ds_034a_word, 1);
    (ovl02_call_open_colony_action());
    (ovl02_dispatch_refresh_colony(0));
    decode_sound_flags(84);
    copy_screen_to_vga(8);
  }
  if (ovl02_ds_0b98_word == 0) goto check_rival;
  wait_for_input_event();
  /* @casm branch=near */ goto finish;
check_rival:
  /* @casm branch=near */ if ((ovl02_ds_5382_byte & 0x80) == 0) goto check_native;
  /* @casm branch=near */ if ((ovl02_ds_5386_byte & 0x80) != 0) goto check_native;
  value = get_colony_status_at_rank(0);
  status = value;
  if (value != 13) goto scan_rival;
  owner_slot = 16;
  rival_slot = 0;
  goto show_rival;
scan_rival:
  owner_slot = value;
  {
    /* @casm loc=dx form=sub-zero */ int16_t zero = 0;
    /* @casm loc=cx */ int16_t *px;
    (/* @casm order=rtl */ ovl02_rs_find_tile_by_cargo(rival_slot = zero, px = &tile_x, &tile_y));
  }
  {
    /* @casm loc=bx */ struct Colony *c = current_colony;
    /* @casm form=sub-zero */ value = c->x;
    /* @casm form=dec */ --value;
    /* @casm form=dec */ --value;
    tile_x += value;
    /* @casm form=sub-zero */ value = c->y;
    /* @casm form=dec */ --value;
    /* @casm form=dec */ --value;
    tile_y += value;
  }
  terrain = get_terrain_type_ex(tile_x, tile_y);
  index = 0;
scan_owner:
  {
    /* @casm loc=si */ int16_t row = terrain;
    /* @casm loc=bx */ int16_t owner;
    row <<= 4;
    owner = index;
    if (ovl02_terrain_owner_2f7b[owner + row] == 0) goto next_owner;
    if (owner == status) goto next_owner;
    rival_slot = owner;
  }
next_owner:
  /* @casm form=inc */ ++index;
  if (index < 8) goto scan_owner;
show_rival:
  (/* @casm order=rtl */ draw_related_18628(0, ovl02_notice_text_ids[owner_slot]));
  (/* @casm order=rtl */ draw_related_18628(1, ovl02_notice_text_ids[rival_slot]));
  advance_turn_inner_18842(ovl02_data_0d3d, 5);
  ovl02_ds_5386_byte |= 0x80;
check_native:
  if ((ovl02_ds_5382_byte & 0x80) == 0) goto start_loop;
  if ((ovl02_ds_5387_byte & 0x80) != 0) goto start_loop;
  has_native = 0;
  {
    /* @casm loc=bx */ struct Colony *c = current_colony;
    /* @casm loc=dx */ int16_t y;
    /* @casm form=sub-zero */ value = c->x;
    /* @casm form=sub-zero */ y = c->y;
    value = find_or_report_unit_at_tile(value, y);
  }
  goto test_unit;
check_unit:
  {
    /* @casm loc=bx form=imul */ int16_t rec = value * 28;
    if (colony_owner_index[rec] < 13) goto next_unit;
    if (colony_owner_index[rec] > 18) goto next_unit;
    has_native = 1;
  }
next_unit:
  value = get_unit_next_link(value);
test_unit:
  index = value;
  if (/* @casm form=or */ value >= 0) goto check_unit;
  if (has_native != 0) {
    value = ovl02_selected_colony_offset;
    /* @casm form=inc */ ++value;
    /* @casm form=inc */ ++value;
    draw_display_viewport_inner_18606(0, dos_make_far_ptr(dos_get_ds(), value));
    advance_turn_inner_18842(ovl02_data_0d47, 5);
    ovl02_ds_5387_byte |= 0x80;
  }
start_loop:
  ovl02_build_refresh = 1;
  {
    /* @casm wide=dx:ax */ uint32_t t = get_timer_count_indirect();
    t += (uint32_t)20;
    ovl02_timer_8d5a = t;
  }
  set_music_driver();
  if (ovl02_ds_0828_byte == 0) goto event_loop;
  start_time = get_timer_count_indirect();
intro_loop:
  select_music_for_state();
  (/* @casm form=sub-zero */ ovl02_rs_poll_mouse(0));
  if (mouse_click_event != 0) goto intro_skip;
  if (/* @casm form=or */ check_key_pressed() == 0) goto intro_wait;
intro_skip:
  drain_AE7_queue();
  notify_tile_event(5);
  /* @casm form=sub-zero */ value = 0;
  ovl02_build_refresh = value;
  ovl02_ds_53c2_word = value;
intro_wait:
  {
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    ovl02_rs_wait_mouse_release(mode, ovl02_build_refresh);
  }
  {
    /* @casm wide=dx:ax */ uint32_t t = get_timer_count_indirect();
    now = t;
    t -= start_time;
    if (/* @casm form=or */ (int32_t)t < 600) goto intro_next;
  }
  ovl02_build_refresh = 0;
intro_next:
  if (ovl02_build_refresh != 0) goto intro_loop;
  /* @casm branch=near pad=nop2 */ goto leave_screen;
event_loop:
  select_music_for_state();
  (/* @casm form=sub-zero */ ovl02_rs_poll_mouse(0));
  {
    /* @casm wide=dx:ax */ uint32_t t = get_timer_count_indirect();
    now = t;
    if (mouse_new_press == 0) goto check_deadline;
    t += (uint32_t)8;
    ovl02_timer_8d5e = t;
    ovl02_ds_8d58_word = 1;
  }
check_deadline:
  {
    /* @casm wide=dx:ax */ uint32_t deadline = ovl02_timer_8d5a;
    if ((int32_t)now < (int32_t)deadline) goto check_key;
  }
  (ovl02_call_toggle_selection_highlight());
  {
    /* @casm wide=dx:ax */ uint32_t t = now;
    t += (uint32_t)20;
    ovl02_timer_8d5a = t;
  }
check_key:
  if (/* @casm form=or */ check_key_pressed() == 0) goto check_cursor;
  key = read_key();
  if (ovl02_ds_0334_word != 0) {
    (ovl02_call_toggle_selection_highlight());
  }
  (ovl02_call_handle_colony_screen_action(key));
check_cursor:
  if (ovl02_ds_0344_word == 0) goto check_press;
  if (mouse_previous_buttons == 0) {
    (ovl02_call_clear_colony_cursor());
  }
check_press:
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
  {
    int16_t nh = 0;
    if (mouse_y >= 0 && mouse_y <= 8) {
      if (mouse_x >= 273 && mouse_x <= 317) nh = 2;
      else if (mouse_x >= 238 && mouse_x <= 269) nh = 1;
    }
    if (nh != ovl02_top_btn_hover) {
      ovl02_top_btn_hover = nh;
      ovl02_draw_top_buttons(nh);
    }
    if (mouse_new_press != 0 && nh != 0) {
      if (nh == 2) {
#ifdef NATIVE39_BUILD
        if (ovl02_run_routes_menu() != 0) {
          ovl02_ds_034e_word = -2;
          ovl02_call_show_colony_flag_dialog();
          ovl02_ds_034e_word = -1;
        }
#else
        ovl02_autowire_trade_routes();
#endif
        ovl02_dispatch_refresh_colony(1);
      } else {
        ovl02_ds_034e_word = -2;
        ovl02_call_show_colony_flag_dialog();
        ovl02_ds_034e_word = -1;
        ovl02_dispatch_refresh_colony(1);
      }
      ovl02_draw_top_buttons(ovl02_top_btn_hover);
      while (mouse_button_state != 0) {
        (/* @casm form=sub-zero */ ovl02_rs_poll_mouse(0));
      }
      goto event_loop;
    }
  }
#endif
  if (mouse_new_press != 0) {
    display_and_wait(0);
    (ovl02_call_format_colony_status_text(1));
  }
  if (/* @casm form=or */ poll_timer_deadline() != 0) {
    (ovl02_call_format_colony_status_text(1));
  }
  ovl02_call_refresh_changed_panels();
  {
    /* @casm loc=ax form=sub-zero */ int16_t mode = 0;
    ovl02_rs_wait_mouse_release(mode, ovl02_build_refresh);
  }
  /* @casm branch=near */ if (ovl02_build_refresh != 0) goto event_loop;
leave_screen:
  (ovl02_call_clear_colony_cursor());
  display_and_wait(0);
  if (ovl02_ds_0348_word != 0) {
    ovl_03_thunk_1254__far_191F_0254(current_colony_flag_id);
  }
finish:
  ovl02_ds_034e_word = -1;
  ovl02_ds_0070_word = 0;
  ovl_21_thunk_196C__far_191F_096C();
  ovl02_ds_0890_word = 0;
  init_display_and_redraw();
}
/* @casm-pad bytes=1 byte=0x90 */

/* --- Original far-dispatch thunk table (stable ABI labels) --- */

/* @casm-thunk target=0x191f:0x4c8 label=loc_7074 */
/* @casm-thunk target=0x191f:0x4d4 label=loc_7079 */
/* @casm-thunk target=0x191f:0x4e0 label=loc_707E */
/* @casm-thunk target=0x191f:0x4ec label=loc_7083 */
/* @casm-thunk target=0x191f:0x4f8 label=loc_7088 */
/* @casm-thunk target=0x191f:0x504 label=loc_708D */
/* @casm-thunk target=0x191f:0x510 label=loc_7092 */
/* @casm-thunk target=0x191f:0x51c label=loc_7097 */
/* @casm-thunk target=0x191f:0x528 label=loc_709C */
/* @casm-thunk target=0x191f:0x534 label=loc_70A1 */
/* @casm-thunk target=0x191f:0x540 label=loc_70A6 */
/* @casm-thunk target=0x191f:0x54c label=loc_70AB */
/* @casm-thunk target=0x191f:0x558 label=loc_70B0 */
/* @casm-thunk target=0x191f:0x564 label=loc_70B5 */
/* @casm-thunk target=0x191f:0x570 label=loc_70BA */
/* @casm-thunk target=0x191f:0x57c label=loc_70BF */
/* @casm-thunk target=0x191f:0x588 label=loc_70C4 */
/* @casm-thunk target=0x191f:0x594 label=loc_70C9 */
/* @casm-thunk target=0x191f:0x5a0 label=loc_70CE */
/* @casm-thunk target=0x191f:0x5ac label=loc_70D3 */
/* @casm-thunk target=0x191f:0x5b8 label=loc_70D8 */
/* @casm-thunk target=0x191f:0x5c4 label=loc_70DD */
/* @casm-thunk target=0x191f:0x5d0 label=loc_70E2 */
/* @casm-thunk target=0x191f:0x5dc label=loc_70E7 */
/* @casm-thunk target=0x191f:0x5e8 label=loc_70EC */
/* @casm-thunk target=0x191f:0x5f4 label=loc_70F1 */
/* @casm-thunk target=0x191f:0x600 label=loc_70F6 */
/* @casm-thunk target=0x191f:0x60c label=loc_70FB */
/* @casm-thunk target=0x191f:0x618 label=loc_7100 */
/* @casm-thunk target=0x191f:0x624 label=loc_7105 */
/* @casm-thunk target=0x191f:0x630 label=loc_710A */
/* @casm-thunk target=0x191f:0x63c label=loc_710F */
/* @casm-thunk target=0x191f:0x648 label=loc_7114 */
/* @casm-thunk target=0x191f:0x654 label=loc_7119 */
/* @casm-thunk target=0x191f:0x660 label=loc_711E */
/* @casm-thunk target=0x191f:0x66c label=loc_7123 */
/* @casm-thunk target=0x191f:0x678 label=loc_7128 */
/* @casm-thunk target=0x191f:0x684 label=loc_712D */
/* @casm-thunk target=0x191f:0x690 label=loc_7132 */
/* @casm-thunk target=0x191f:0x69c label=loc_7137 */
/* @casm-thunk target=0x191f:0x6a8 label=loc_713C */
/* @casm-thunk target=0x191f:0x6b4 label=loc_7141 */
/* @casm-thunk target=0x191f:0x6c0 label=loc_7146 */
/* @casm-thunk target=0x191f:0x6cc label=loc_714B */
/* @casm-thunk target=0x191f:0x6d8 label=loc_7150 */
/* @casm-thunk target=0x191f:0x6e4 label=loc_7155 */
/* @casm-thunk target=0x191f:0x6f0 label=loc_715A */
/* @casm-thunk target=0x191f:0x6fc label=loc_715F */
/* @casm-thunk target=0x191f:0x708 label=loc_7164 */
/* @casm-thunk target=0x191f:0x714 label=loc_7169 */
/* @casm-thunk target=0x191f:0x720 label=loc_716E */
/* @casm-thunk target=0x191f:0x72c label=loc_7173 */
/* @casm-thunk target=0x191f:0x738 label=loc_7178 */
/* @casm-thunk target=0x191f:0x744 label=loc_717D */
/* @casm-thunk target=0x191f:0x750 label=loc_7182 */
/* @casm-thunk target=0x191f:0x75c label=loc_7187 */
/* @casm-thunk target=0x191f:0x768 label=loc_718C */
/* @casm-thunk target=0x191f:0x774 label=loc_7191 */
/* @casm-thunk target=0x191f:0x780 label=loc_7196 */
/* @casm-thunk target=0x191f:0x78c label=loc_719B */
/* @casm-thunk target=0x191f:0x798 label=loc_71A0 */
/* @casm-thunk target=0x191f:0x7a4 label=loc_71A5 */
/* @casm-thunk target=0x191f:0x7b0 label=loc_71AA */
/* @casm-thunk target=0x191f:0x7bc label=loc_71AF */
/* @casm-thunk target=0x191f:0x7c8 label=loc_71B4 */
/* @casm-thunk target=0x191f:0x7d4 label=loc_71B9 */
/* @casm-thunk target=0x191f:0x7e0 label=loc_71BE */
/* @casm-thunk target=0x191f:0x7ec label=loc_71C3 */
/* @casm-thunk target=0x191f:0x7f8 label=loc_71C8 */
/* @casm-thunk target=0x191f:0x804 label=loc_71CD */
/* @casm-thunk target=0x191f:0x810 label=loc_71D2 */
/* @casm-thunk target=0x191f:0x81c label=loc_71D7 */
/* @casm-thunk target=0x191f:0x828 label=loc_71DC */
/* @casm-thunk target=0x191f:0x834 label=loc_71E1 */
/* @casm-thunk target=0x191f:0x840 label=loc_71E6 */
/* @casm-thunk target=0x191f:0x84c label=loc_71EB */
/* @casm-thunk target=0x191f:0x858 label=loc_71F0 */
/* @casm-thunk target=0x191f:0x864 label=loc_71F5 */
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_EMPIRE) || defined(COL_PATCH_COLONY_AUTO_SETTINGS)
#ifndef __CASM__
#if defined(COL_PATCH_ALL) || defined(COL_PATCH_LIMITS) || defined(COL_PATCH_EXPANDED_UNIT_LIMIT)
#define OVL02_ROUTE_MAX_COUNT 64
#else
#define OVL02_ROUTE_MAX_COUNT 12
#endif
#else
#define OVL02_ROUTE_MAX_COUNT 12
#endif

static int16_t ovl02_is_auto_route_name(const uint8_t *name) {
  int16_t i;
  for (i = 0; i < 24 && name[i] != 0; ++i) {
    if (name[i] == ':') {
      if ((name[i + 1] == 'F' && name[i + 2] == 'e' && name[i + 3] == 'e' && name[i + 4] == 'd') ||
          (name[i + 1] == 'H' && name[i + 2] == 'u' && name[i + 3] == 'b') ||
          (name[i + 1] == 'P' && name[i + 2] == 'o' && name[i + 3] == 'r' && name[i + 4] == 't')) {
        return 1;
      }
    }
  }
  return 0;
}

static void ovl02_push_cargo_unique(uint8_t *list, int16_t *n, uint8_t cargo) {
  int16_t i;
  if (*n >= 6) return;
  for (i = 0; i < *n; ++i) {
    if (list[i] == cargo) return;
  }
  list[(*n)++] = cargo;
}

int16_t ovl02_autowire_trade_routes_for_colony(int16_t only_colony) {
  int16_t wired_count = 0;
  int16_t pass;
  int16_t ci;
  int16_t cj;
  int16_t best_dst;
  int16_t best_dist;
  int16_t best_cross_sea;
  int16_t is_sea_route;
  int16_t dx;
  int16_t dy;
  int16_t dist;
  int16_t r;
  int16_t rid;
  int16_t reuse_rid;
  int16_t n_cargo;
  int16_t k;
  int16_t u;
  int16_t has_unit;
  int16_t has_any_hub = 0;
  uint8_t nation = (only_colony >= 0 && only_colony < (int16_t)colony_count)
      ? Colony[only_colony].nation
      : ((struct Colony *)(uintptr_t)ovl02_selected_colony_offset)->nation;
  uint8_t role_i;
  uint8_t role_j;
  uint8_t reg_i;
  uint8_t reg_j;

  for (ci = 0; ci < (int16_t)colony_count; ++ci) {
    if (Colony[ci].nation == nation && ((((uint8_t *)&Colony[ci])[0x8F] & 0x30) == 0x20)) {
      has_any_hub = 1;
      break;
    }
  }

  for (pass = 0; pass < 3; ++pass) {
    for (ci = 0; ci < (int16_t)colony_count; ++ci) {
      if (only_colony >= 0 && ci != only_colony) continue;
      if (Colony[ci].nation != nation) continue;
      role_i = (uint8_t)(((uint8_t *)&Colony[ci])[0x8F] & 0x30);
      if (pass == 0 && role_i != 0x10) continue;
      if (pass == 1 && role_i != 0x20) continue;
      if (pass == 2 && role_i != 0x30) continue;

      reg_i = (uint8_t)(screen_read_c_nibble(Colony[ci].x, Colony[ci].y) & 0x0Fu);
      best_dst = -2;
      best_cross_sea = 0;
      if (pass == 2) {
        /* If this Export Port has a Custom House, ensure export allow-bits are configured
         * (only when still 0 so player customizations are always respected) and skip
         * creating a redundant ship route to Europe. */
        if ((Colony[ci].buildings[2] & 0x04) != 0) {
          if (Colony[ci].aux_flags_8a == 0) {
            uint16_t mask = (uint16_t)((1u << 7) | (1u << 9) | (1u << 10) | (1u << 11) | (1u << 12));
            int16_t has_factory_worker = 0;
            for (u = 0; u < (int16_t)Colony[ci].population; ++u) {
              if (Colony[ci].occupation[u] >= 9 && Colony[ci].occupation[u] <= 12) {
                has_factory_worker = 1;
                break;
              }
            }
            if (!has_factory_worker && !has_any_hub) {
              mask |= (uint16_t)((1u << 1) | (1u << 2) | (1u << 3) | (1u << 4));
            }
            Colony[ci].aux_flags_8a = mask;
          }
          continue;
        }
        if ((Colony[ci].production_bonus_flags & 0x40) == 0) continue;
        best_dst = 999; /* ROUTE_EUROPE_DESTINATION */
        best_cross_sea = 1;
      } else {
        best_dist = 32767;
        for (cj = 0; cj < (int16_t)colony_count; ++cj) {
          int16_t cross_sea;
          if (cj == ci || Colony[cj].nation != nation) continue;
          role_j = (uint8_t)(((uint8_t *)&Colony[cj])[0x8F] & 0x30);
          if (pass == 0) {
            if (role_j != 0x20 && role_j != 0x30) continue;
          } else {
            if (role_j != 0x30) continue;
          }
          reg_j = (uint8_t)(screen_read_c_nibble(Colony[cj].x, Colony[cj].y) & 0x0Fu);
          cross_sea = (reg_i != 0 && reg_j != 0 && reg_i != reg_j) ? 1 : 0;
          if (cross_sea) {
            /* Cross-island links require both colonies to be coastal (Ship route). */
            if ((Colony[ci].production_bonus_flags & 0x40) == 0 ||
                (Colony[cj].production_bonus_flags & 0x40) == 0) {
              continue;
            }
          }
          dx = (int16_t)Colony[cj].x - (int16_t)Colony[ci].x;
          dy = (int16_t)Colony[cj].y - (int16_t)Colony[ci].y;
          if (dx < 0) dx = (int16_t)(-dx);
          if (dy < 0) dy = (int16_t)(-dy);
          dist = (int16_t)(dx + dy);
          if (cross_sea) dist = (int16_t)(dist + 40);
          if (pass == 0 && role_j == 0x30) dist = (int16_t)(dist + 6);
          if (pass == 1 && (Colony[cj].buildings[2] & 0x04) != 0) dist = (int16_t)(dist - 8);
          if (dist < best_dist) {
            best_dist = dist;
            best_dst = cj;
            best_cross_sea = cross_sea;
          }
        }
      }
      if (best_dst < 0) continue;
      is_sea_route = (pass == 2 || best_cross_sea != 0) ? 1 : 0;

      /* Check if a matching route from ci -> best_dst already exists (preserve manual routes),
       * or if a stale auto-generated route from ci can be updated in place after a role change. */
      rid = -1;
      reuse_rid = -1;
      for (r = 0; r < (int16_t)trade_route_count; ++r) {
        ovl_18_thunk_12CE__far_191F_02CE(r);
        if (ovl02_selected_route_bytes[33] >= 2) {
          int16_t s0 = *((int16_t __far *)(ovl02_selected_route_bytes + 34));
          int16_t s1 = *((int16_t __far *)(ovl02_selected_route_bytes + 44));
          if (s0 == ci && s1 == best_dst && ovl02_selected_route_bytes[32] == (uint8_t)is_sea_route) {
            rid = r;
            break;
          }
          if (s0 == ci && reuse_rid < 0 && ovl02_is_auto_route_name(ovl02_selected_route_bytes)) {
            reuse_rid = r;
          }
        }
      }

      if (rid < 0 && (reuse_rid >= 0 || (int16_t)trade_route_count < OVL02_ROUTE_MAX_COUNT)) {
        int16_t is_new = (reuse_rid < 0) ? 1 : 0;
        n_cargo = 0;
        if (pass == 0) {
          for (k = 1; k <= 6 && n_cargo < 6; ++k) {
            has_unit = 0;
            for (u = 0; u < (int16_t)Colony[ci].population; ++u) {
              if (Colony[ci].occupation[u] == (uint8_t)k) { has_unit = 1; break; }
            }
            if (has_unit != 0 || Colony[ci].stock[k] >= 10) {
              ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, (uint8_t)k);
            }
          }
          if (n_cargo == 0) {
            for (k = 1; k <= 6; ++k) {
              ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, (uint8_t)k);
            }
          }
        } else if (pass == 1) {
          /* Hub -> Port: Silver(7), Rum(9), Cigars(10), Cloth(11), Coats(12), Tools(14) */
          static const uint8_t k_hub_goods[6] = { 7, 9, 10, 11, 12, 14 };
          for (k = 0; k < 6; ++k) {
            ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, k_hub_goods[k]);
          }
        } else {
          /* Port -> Europe: finished goods & Silver first; in early/raw empires without a Hub
           * (or with surplus raw cash crops not consumed locally), also ship Sugar/Tobacco/Cotton/Furs! */
          static const uint8_t k_eur_mfg[6] = { 7, 9, 10, 11, 12, 14 };
          if (has_any_hub) {
            for (k = 0; k < 6; ++k) {
              ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, k_eur_mfg[k]);
            }
          } else {
            /* Include any manufactured/silver goods present */
            for (k = 0; k < 6; ++k) {
              uint8_t g = k_eur_mfg[k];
              if (Colony[ci].stock[g] >= 10) {
                ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, g);
              }
            }
            /* Include raw cash crops (Sugar=1, Tobacco=2, Cotton=3, Furs=4) not consumed by a local factory */
            for (k = 1; k <= 4; ++k) {
              int16_t consumed = 0;
              for (u = 0; u < (int16_t)Colony[ci].population; ++u) {
                if (Colony[ci].occupation[u] == (uint8_t)(k + 8)) { consumed = 1; break; }
              }
              if (!consumed) {
                ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, (uint8_t)k);
              }
            }
            /* Fill remaining slots with standard manufactured/silver exports */
            for (k = 0; k < 6; ++k) {
              ovl02_push_cargo_unique(ovl02_purchase_item_name_9cd2, &n_cargo, k_eur_mfg[k]);
            }
          }
        }

        rid = is_new ? (int16_t)trade_route_count : reuse_rid;
        ovl_18_thunk_12CE__far_191F_02CE(rid);
        /* If updating a stale auto-route in place, unassign any transport incompatible with new sea/land type */
        if (!is_new) {
          for (u = 0; u < (int16_t)unit_count; ++u) {
            if ((Unit[u].owner & 0x0F) == nation && Unit[u].order == 2 && get_unit_field15_lo(u) == rid) {
              int16_t u_is_sea = (Unit[u].type >= 13 && Unit[u].type <= 15) ? 1 : 0;
              if (u_is_sea != is_sea_route) {
                Unit[u].order = 0;
              } else {
                set_unit_field15_hi(u, 0);
              }
            }
          }
        }
        for (k = 0; k < 74; ++k) {
          ovl02_selected_route_bytes[k] = 0;
        }
        /* Build readable route name: "<ColPrefix>:Feed-Hub" etc. */
        k = 0;
        for (u = 0; u < 5 && ((uint8_t *)&Colony[ci])[2 + u] != 0; ++u) {
          ovl02_selected_route_bytes[k] = ((uint8_t *)&Colony[ci])[2 + u];
          ++k;
        }
        ovl02_selected_route_bytes[k] = ':'; ++k;
        if (pass == 0) {
          ovl02_selected_route_bytes[k]='F'; ++k; ovl02_selected_route_bytes[k]='e'; ++k; ovl02_selected_route_bytes[k]='e'; ++k; ovl02_selected_route_bytes[k]='d'; ++k;
          ovl02_selected_route_bytes[k]='-'; ++k;
          ovl02_selected_route_bytes[k]='H'; ++k; ovl02_selected_route_bytes[k]='u'; ++k; ovl02_selected_route_bytes[k]='b'; ++k;
        } else if (pass == 1) {
          ovl02_selected_route_bytes[k]='H'; ++k; ovl02_selected_route_bytes[k]='u'; ++k; ovl02_selected_route_bytes[k]='b'; ++k;
          ovl02_selected_route_bytes[k]='-'; ++k;
          ovl02_selected_route_bytes[k]='P'; ++k; ovl02_selected_route_bytes[k]='o'; ++k; ovl02_selected_route_bytes[k]='r'; ++k; ovl02_selected_route_bytes[k]='t'; ++k;
        } else {
          ovl02_selected_route_bytes[k]='P'; ++k; ovl02_selected_route_bytes[k]='o'; ++k; ovl02_selected_route_bytes[k]='r'; ++k; ovl02_selected_route_bytes[k]='t'; ++k;
          ovl02_selected_route_bytes[k]='-'; ++k;
          ovl02_selected_route_bytes[k]='E'; ++k; ovl02_selected_route_bytes[k]='u'; ++k; ovl02_selected_route_bytes[k]='r'; ++k;
        }
        ovl02_selected_route_bytes[k] = 0;
        ovl02_selected_route_bytes[32] = (uint8_t)is_sea_route;
        ovl02_selected_route_bytes[33] = 2;

        /* Stop 0: ci, LOAD n_cargo */
        *((int16_t __far *)(ovl02_selected_route_bytes + 34)) = ci;
        ovl02_selected_route_bytes[36] = (uint8_t)(n_cargo << 4);
        /* Stop 1: best_dst, UNLOAD n_cargo */
        *((int16_t __far *)(ovl02_selected_route_bytes + 44)) = best_dst;
        ovl02_selected_route_bytes[46] = (uint8_t)n_cargo;

        for (k = 0; k < n_cargo; ++k) {
          uint8_t cval = (uint8_t)(ovl02_purchase_item_name_9cd2[k] & 0x0F);
          int16_t b_off = k >> 1;
          if ((k & 1) == 0) {
            ovl02_selected_route_bytes[37 + b_off] = (uint8_t)((ovl02_selected_route_bytes[37 + b_off] & 0xF0) | cval);
            ovl02_selected_route_bytes[50 + b_off] = (uint8_t)((ovl02_selected_route_bytes[50 + b_off] & 0xF0) | cval);
          } else {
            ovl02_selected_route_bytes[37 + b_off] = (uint8_t)((ovl02_selected_route_bytes[37 + b_off] & 0x0F) | (uint8_t)(cval << 4));
            ovl02_selected_route_bytes[50 + b_off] = (uint8_t)((ovl02_selected_route_bytes[50 + b_off] & 0x0F) | (uint8_t)(cval << 4));
          }
        }
        if (is_new) ++trade_route_count;
        ++wired_count;
      }

      /* Assign the best idle Wagon Train (nearest on same landmass) or Merchant Ship
       * (nearest, preferring Galleon/Merchantman for Europe and Caravel for island hops). */
      if (rid >= 0) {
        has_unit = 0;
        for (u = 0; u < (int16_t)unit_count; ++u) {
          if ((Unit[u].owner & 0x0F) == nation && Unit[u].order == 2 && get_unit_field15_lo(u) == rid) {
            has_unit = 1;
            break;
          }
        }
        if (has_unit == 0) {
          int16_t best_u = -1;
          int16_t best_score = 32767;
          for (u = 0; u < (int16_t)unit_count; ++u) {
            int16_t udx, udy, score;
            if ((Unit[u].owner & 0x0F) != nation || Unit[u].order != 0) continue;
            if (Unit[u].x >= 200 || (Unit[u].flags & 0x80) != 0) continue;
            if (((uint8_t *)&Unit[u])[12] != 0) continue; /* skip loaded transports */
            if (!is_sea_route) {
              if (Unit[u].type != 12) continue;
              if (reg_i != 0 && (uint8_t)(screen_read_c_nibble(Unit[u].x, Unit[u].y) & 0x0Fu) != reg_i) continue;
            } else {
              if (Unit[u].type < 13 || Unit[u].type > 15) continue;
            }
            udx = (int16_t)Unit[u].x - (int16_t)Colony[ci].x;
            udy = (int16_t)Unit[u].y - (int16_t)Colony[ci].y;
            if (udx < 0) udx = (int16_t)(-udx);
            if (udy < 0) udy = (int16_t)(-udy);
            score = (int16_t)(udx + udy);
            if (is_sea_route) {
              if (pass == 2) {
                /* Europe routes: prefer larger holds (Galleon > Merchantman > Caravel) */
                if (Unit[u].type == 15) score = (int16_t)(score - 12);
                else if (Unit[u].type == 14) score = (int16_t)(score - 6);
              } else {
                /* Short cross-island hops: prefer Caravel > Merchantman > Galleon */
                if (Unit[u].type == 13) score = (int16_t)(score - 8);
                else if (Unit[u].type == 14) score = (int16_t)(score - 4);
              }
            }
            if (score < best_score) {
              best_score = score;
              best_u = u;
            }
          }
          if (best_u >= 0) {
            Unit[best_u].order = 2;
            set_unit_field15_lo(best_u, rid);
            set_unit_field15_hi(best_u, 0);
          }
        }
      }
    }
  }
  return wired_count;
}

/* @casm-func addr=0x7200 seg=0x0000 cc=near-caller */
int16_t ovl02_autowire_trade_routes(void) {
  return ovl02_autowire_trade_routes_for_colony(-1);
}
#endif
/* @casm-pad bytes=6 byte=0x00 */
